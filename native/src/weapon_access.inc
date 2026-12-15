// The armory slot is absent from the native loader's reviewed trait list.
// Use the bundled public C bridge for aligned single values, only on this build.
#include "weapon_access.h"
static weapon_access::Bridge& weaponBridge(){
    static weapon_access::Bridge bridge;
    if(!bridge.info){
        auto module=GetModuleHandleW(L"hellforge_modloader.dll");
        if(module){
            bridge.info=reinterpret_cast<decltype(bridge.info)>(GetProcAddress(module,"hellforge_lua_info"));
            bridge.acquire=reinterpret_cast<decltype(bridge.acquire)>(GetProcAddress(module,"hellforge_lua_mod"));
            bridge.get=reinterpret_cast<decltype(bridge.get)>(GetProcAddress(module,"hellforge_lua_get"));
            bridge.set=reinterpret_cast<decltype(bridge.set)>(GetProcAddress(module,"hellforge_lua_set"));
            bridge.clear=reinterpret_cast<decltype(bridge.clear)>(GetProcAddress(module,"hellforge_lua_clear"));
        }
    }
    return bridge;
}
static std::map<const catalog::Row*,const char*> equipmentStatus;
static std::set<const catalog::Row*> gripBridgeOwners;
static int weaponAccess(const catalog::Row& row,HfLiveValue& live,const double* change,bool reset){
    const bool slot=row.key=="shodan.weapon.slot";
    auto& reason=equipmentStatus[&row];reason=nullptr;
    if(!row.object||!row.ref||(slot&&row.object->category!="primary"&&row.object->category!="secondary"))return 0;
    const char* component=slot?"LoadoutEntryComponentData":"EquipmentComponentData";
    if(row.component!=component||row.offset!=(slot?4u:196u)||row.type!=(slot?HF_TYPE_U32:HF_TYPE_U8))return 0;
    const bool bridgeOwned=gripBridgeOwners.count(&row)!=0;
    const auto key=shodan_weapon_options::field(component,row.offset,row.type);
    if(!slot&&!bridgeOwned){
        if(reset)return api->set_live(owner,row.ref,&key,nullptr,0);
        const int loaded=api->get_live(owner,row.ref,&key,&live);
        if(loaded&&live.now.type==row.type&&live.base.type==row.type&&
           weapon_access::grip(live.now.number)&&weapon_access::grip(live.base.number)){
            if(!change)return loaded;
            if(!weapon_access::grip(*change))return 0;
            HfValue value{row.type,*change,0};
            return api->set_live(owner,row.ref,&key,&value,0);
        }
    }
    uint32_t stride=0;
    if(!reset&&(!api->component_record(component,row.ref,&stride)||stride!=(slot?32u:232u))){
        reason=stride?"Equipment layout mismatch":"Equipment record not loaded";
        return 0;
    }
    int result=weaponBridge().access(slot,row.ref,row.object->category=="primary"?1:3,live,change,reset,reason);
    if(!slot&&result){
        if(reset)gripBridgeOwners.erase(&row);
        else if(change)gripBridgeOwners.insert(&row);
    }
    return result;
}
