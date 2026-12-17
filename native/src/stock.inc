// Load Expansion definitions and add SDK-registered content.
static catalog::Catalog nativeCatalog;
static std::deque<std::string> strings;
static std::string stockStatus="Expansion catalog has not loaded.";
static const char* keep(std::string s){strings.push_back(std::move(s));return strings.back().c_str();}
static std::map<std::pair<std::string,std::vector<double>>,std::pair<int,int>> referenceLists;
static void stockOptions(const catalog::Row& r,Field& f){
    auto* list=&r.options;
    if(list->empty() && !r.pick.empty()){
        auto it=nativeCatalog.references.find(r.pick);if(it!=nativeCatalog.references.end())list=&it->second;
    }
    const auto defaultId=ammo_ui::factoryId(r);
    const auto defaultName=ammo_ui::namedRound(r);
    const auto existing=std::find_if(list->begin(),list->end(),[&](const auto& o){return o.value==defaultId;});
    const bool ownDefault=defaultId && std::find(r.exclude.begin(),r.exclude.end(),defaultId)==r.exclude.end() &&
        (existing==list->end() || (!defaultName.empty() && existing->label!=defaultName));
    if(ownDefault){
        f.options=(int)options.size();
        for(auto& o:*list)if(std::find(r.exclude.begin(),r.exclude.end(),o.value)==r.exclude.end())
            options.push_back({o.value,o.value==defaultId && !defaultName.empty()?keep(defaultName):o.label.c_str()});
        if(existing==list->end())
            options.push_back({(double)defaultId,keep(defaultName.empty()?"Projectile "+std::to_string(defaultId):defaultName)});
        f.count=(int)options.size()-f.options;
        return;
    }
    bool shared=list!=&r.options;
    auto key=std::make_pair(r.pick,r.exclude);
    if(shared){
        auto cached=referenceLists.find(key);
        if(cached!=referenceLists.end()){f.options=cached->second.first;f.count=cached->second.second;return;}
    }
    f.options=(int)options.size();
    for(auto& o:*list)if(std::find(r.exclude.begin(),r.exclude.end(),o.value)==r.exclude.end())
        options.push_back({o.value,o.label.c_str()});
    f.count=(int)options.size()-f.options;
    if(shared)referenceLists[key]={f.options,f.count};
}
#include "stock_content.inc"
#include "stoker_fuel.h"
#include "mod_content.inc"
#include "spray_profiles.h"
#include "booster_names.inc"
#include "shodan_metadata.h"
#include "shodan_record_controls.h"
#include "shodan_weapon_options.h"
#include "mission_uses.h"
#include "grip_access.h"
static grip_access::Records gripRecords;
static std::set<uint64_t> nativeGrips;
// Source options use the existing HFE SDK ownership layer, not external memory writes.
static bool shodanRead(const char* component,uint64_t ref,unsigned offset,unsigned type,double& base){
    const auto key=shodan_weapon_options::field(component,offset,type);HfLiveValue v{};
    if(offset==196&&type==HF_TYPE_U8&&!strcmp(component,"EquipmentComponentData")&&
       gripRecords.access(api,owner,ref,v,nullptr,false)){
        base=v.base.number;return true;
    }
    if(!api->get_live(owner,ref,&key,&v)||v.base.type!=type||v.now.type!=type||
       !std::isfinite(v.base.number)||!std::isfinite(v.now.number))return false;
    base=v.base.number;return true;
}
static int shodanCompound(const catalog::Row& row,HfLiveValue& out,const double* change,bool reset){
    using namespace shodan_weapon_options;
    const bool holster=row.choice=="shodan_holster";
    const char* c=row.component.c_str();uint32_t stride=0;
    if(!api->component_record(c,row.ref,&stride)||stride!=(holster?232u:1232u))return 0;
    struct Part{HfField field;HfLiveValue prior;};
    std::vector<Part> parts;
    auto get=[&](unsigned off,unsigned type){
        Part p{field(c,off,type),{}};
        if(!api->get_live(owner,row.ref,&p.field,&p.prior)||p.prior.now.type!=type||
           p.prior.base.type!=type||!std::isfinite(p.prior.now.number)||!std::isfinite(p.prior.base.number))return false;
        parts.push_back(p);return true;
    };
    if(holster){
        for(unsigned off=28;off<=52;off+=4)if(!get(off,off==28?HF_TYPE_U32:HF_TYPE_F32))return 0;
        if(parts[0].prior.base.number!=back||(parts[0].prior.now.number!=back&&parts[0].prior.now.number!=hip))return 0;
    }else if(!get(112,HF_TYPE_U8)||!get(132,HF_TYPE_U32)||
       !boolValue(parts[0].prior.base.number)||!boolValue(parts[0].prior.now.number)||
       !validNoise(parts[1].prior.base.number)||!validNoise(parts[1].prior.now.number))return 0;
    out=parts[0].prior;
    if(!change&&!reset)return 1;
    HfSession session{};api->session(owner,&session);
    if(!reset&&session.role!=HF_SESSION_SOLO)return 0;
    const double requested=reset?out.base.number:*change;
    if(holster?(requested!=back&&requested!=hip):!boolValue(requested))return 0;
    static std::map<std::pair<uint64_t,std::string>,double> accepted;
    const auto id=std::make_pair(row.ref,row.choice);const auto previous=accepted.find(id);
    auto values=[&](double target){
        std::vector<double> v{target};
        if(holster){for(unsigned k=1;k<parts.size();++k)v.push_back(target==hip?0:parts[k].prior.base.number);}
        else v.push_back(noiseFor(parts[0].prior.base.number,parts[1].prior.base.number,target));
        return v;
    };
    const bool release=reset||(holster&&requested==back);
    auto wanted=values(requested);auto old=previous==accepted.end()?std::vector<double>{}:values(previous->second);
    unsigned applied=0;
    for(unsigned k=0;k<parts.size();++k){
        HfValue v{parts[k].field.type,wanted[k],0};
        if(!api->set_live(owner,row.ref,&parts[k].field,release?nullptr:&v,0)){
            bool rollback=true;
            while(applied){--applied;HfValue prior{parts[applied].field.type,old.empty()?0:old[applied],0};
                if(!api->set_live(owner,row.ref,&parts[applied].field,old.empty()?nullptr:&prior,0))rollback=false;}
            if(!rollback)api->log(owner,"SHODAN composite rollback failed: %s",row.key.c_str());
            return 0;
        }
        ++applied;
    }
    if(release)accepted.erase(id);else accepted[id]=requested;
    return HF_APPLIES_RESPAWN;
}

static void importStock(const std::wstring& folder){
    std::string why;
    if(!catalog::Load(folder,&nativeCatalog,&why)||nativeCatalog.build!=api->build_id()){
        stockStatus="Expansion catalog unavailable: "+(why.empty()?"game build mismatch":why);nativeCatalog={};return;
    }
    const auto sourceRecordControls=shodan_record_controls::fill(nativeCatalog);
    api->log(owner,"SHODAN record controls added: %u",sourceRecordControls);
    const auto sourceWeaponControls=shodan_weapon_options::fill(nativeCatalog,
        [](const char* component,uint64_t ref,unsigned offset){
            return std::any_of(std::begin(builtinFields),std::end(builtinFields),[&](const auto& row){
                return row.ref==ref&&row.offset==offset&&row.component&&!strcmp(component,row.component);
            });
        },shodanRead);
    api->log(owner,"SHODAN weapon options added: %u",sourceWeaponControls);
    shodan_metadata::enrich(nativeCatalog);
    if(!stoker_fuel::add(nativeCatalog))api->log(owner,"Stoker underbarrel fuel mapping unavailable.");
    if(spray_profiles::addStandard(nativeCatalog)!=3)api->log(owner,"Some standard spray profiles could not be mapped.");
    auto all=AllContent(api);
    std::set<std::string> customNames;
    for(auto& c:all){
        if(!c.name||!*c.name)continue;
        if(c.kind==HF_KIND_EXPLOSION)nativeCatalog.references["explosion"].push_back({(double)c.id,OwnName(c),"","Added by a mod","Mods",{}});
        if(c.kind!=HF_KIND_STRATAGEM&&c.kind!=HF_KIND_ITEM)continue;
        if(!customNames.insert(c.name).second)continue;
        bool added=c.kind==HF_KIND_STRATAGEM?AddStratagemPage(c,all):AddWeaponPage(c,all);
        if(!added)continue;
        auto& object=*nativeCatalog.objects.back();
        attachModMetadata(object,c);
        // Display-name collision must not merge independent mod records or change stable storage IDs.
        auto duplicate=[&](const std::string& name){
            return std::any_of(nativeCatalog.objects.begin(),nativeCatalog.objects.end(),[&](const auto& other){
                return other.get()!=&object&&other->category==object.category&&_stricmp(other->name.c_str(),name.c_str())==0;
            });
        };
        if(duplicate(object.name)){
            auto base=object.name+" ["+(object.modOwner.empty()?"Mod":object.modOwner)+"]";
            object.name=base;unsigned suffix=2;
            while(duplicate(object.name))object.name=base+" "+std::to_string(suffix++);
        }
    }
    refreshModInventory();
    const int start=(int)fields.size();
    for(const auto& nav:nativeCatalog.navs){
        int category=(int)cats.size();
        cats.push_back(keep(nav.label));
        for(auto object:nativeCatalog.Of(nav.id)){
            object->mappedFunctionRound=std::any_of(object->rows.begin(),object->rows.end(),[](const auto* row){
                return row->key.rfind("projectile.programmable.",0)==0 || row->key.rfind("damage.programmable.",0)==0 ||
                       row->key.rfind("projectile.alternate.",0)==0;
            });
            int first=(int)fields.size();
            uint64_t strat=0;bool linked=false;
            const Field* linkModel=nullptr;
            static const Field* model=[](){for(const auto& f:builtinFields)if(f.key && !strcmp(f.key,"extended.StratagemDefinition.linked_type"))return &f;return (const Field*)nullptr;}();
            if(object->registeredCallIn || object->id.rfind("stratagems/",0)==0)linkModel=model;
            for(auto& group:object->page)for(auto& part:group.parts)for(auto r:part.rows){
                Field f{};f.label=r->label.c_str();f.component=r->component.c_str();f.ref=r->ref;
                f.offset=r->offset;f.type=r->type;f.shared=r->shared;f.key=r->key.c_str();f.help=r->note.c_str();
                if(r->component=="DamageInfo"){
                    static const char* armorLabels[]={"Armor penetration · Direct hit","Armor penetration · Shallow angle",
                        "Armor penetration · Steep angle","Armor penetration · Extreme angle"};
                    if(r->offset>=12 && r->offset<=24 && r->offset%4==0)
                        f.label=armorLabels[(r->offset-12)/4];
                }
                f.timing=r->applies.c_str();f.base=r->base;f.native=r;
                f.section=keep(group.title+(part.title.empty()||part.title==group.title?"":" / "+part.title));
                f.low=r->hasMin?r->min:r->type==HF_TYPE_F32?-3.402823466e38:r->type==HF_TYPE_I32?-2147483648.:0;
                f.high=r->hasMax?r->max:r->type==HF_TYPE_F32?3.402823466e38:r->type==HF_TYPE_U8?255:r->type==HF_TYPE_U16?65535:r->type==HF_TYPE_I32?2147483647.:4294967295.;
                if(mission_uses::supported(*r)){
                    f.low=0;
                    f.base=mission_uses::display(f.base);
                }
                stockOptions(*r,f);
                if((object->id=="helldiver/Helldiver" || object->category=="vehicles") && group.title=="Damage Zones")
                    f.label=keep(part.title+" · "+std::string(f.label));
                if(object->id=="stratagems/TD-110 Maelstrom" &&
                   (r->target==object->name+" / slot_3"||r->target==object->name+" / slot_4"))
                    f.help=keep(std::string(f.help)+" Both missile pods use the same mapped factory weapon records; tuning one can affect both. Mount selection is per slot.");
                if(object->id=="stratagems/M-102 Gunner FRV" && !r->mountSlot.empty())
                    f.help=keep(std::string(f.help)+" The factory mount uses the Super Earth FRV gun resource; shared record changes may affect both variants.");
                if(linkModel && r->component=="StratagemDefinition"){
                    if(r->key=="stratagem.cooldown")strat=r->ref;
                    if(r->offset==200 && r->type==HF_TYPE_U32){
                        f.label="Bring an extra stratagem";f.help="Sets the linked stratagem granted with this call-in. Choosing a companion replaces any existing link. Reset restores the original link.";f.low=0;f.high=linkModel->high;
                        f.options=linkModel->options;f.count=linkModel->count;linked=true;
                    }
                }
                fields.push_back(f);
                if(r->key==spray_profiles::referenceKey){
                    Field count{};
                    count.label="Saved spray profile slots";count.component="";
                    count.target=r->target.c_str();count.key=spray_profiles::countKey;
                    count.type=HF_TYPE_U32;count.base=spray_profiles::defaultSlots;count.high=spray_profiles::maxSlots;
                    count.timing="now";
                    count.help="Choose zero to three additional stream profiles and save with Apply. Hidden choices are retained and never replace the factory spray. Live selection is not yet supported. Reset hides all slots.";
                    fields.push_back(count);
                    const int choices=(int)options.size();
                    options.push_back({0,"Empty"});
                    for(const auto& opt:r->options)options.push_back({opt.value,opt.label.c_str()});
                    for(int slot=0;slot<spray_profiles::maxSlots;++slot){
                        Field extra{};extra.label=keep("Saved spray profile "+std::to_string(slot+1));
                        extra.component="";extra.target=r->target.c_str();extra.key=spray_profiles::slotKeys[slot];
                        extra.type=HF_TYPE_U32;extra.high=UINT32_MAX;extra.options=choices;extra.count=1+(int)r->options.size();
                        extra.timing="now";extra.help="Apply saves this additional stream profile without editing factory spray. Live switching is not yet mapped. To edit the factory stream, use its existing profile field and Apply.";
                        fields.push_back(extra);
                    }
                }
            }
            if(strat && linkModel && !linked){
                auto f=*linkModel;f.ref=strat;f.help="Sets the linked stratagem granted with this call-in. Reset restores the original link.";f.label="Bring an extra stratagem";fields.push_back(f);
            }
            // Supply the same HFE slot model for standard projectile guns absent from the legacy table.
            if(object->category=="primary"||object->category=="secondary"){
                static const std::set<std::string> newlyMapped={"AR-11 Arbitrator","AR/GL-21 One-Two","SMG/FLAM-34 Stoker"};
                if(newlyMapped.count(object->name)){
                    static const Field* ammoModel=[]() -> const Field* {
                        for(const auto& f:builtinFields){
                            if(f.key&&!strcmp(f.key,"extended.ammo.third")&&f.count>2)return &f;
                        }
                        return nullptr;
                    }();
                    if(ammoModel){auto f=*ammoModel;f.target=object->name.c_str();fields.push_back(f);}
                }
            }
            if(object->category=="boosters"){
                for(int slot=1;slot<=2;++slot){
                    Field f{};f.label=slot==1?"Added booster 1":"Added booster 2";
                    f.type=HF_TYPE_U32;f.target=object->name.c_str();f.component="";f.key=slot==1?"extended.booster.first":"extended.booster.second";
                    f.help="Adds this booster when the base booster is active in solo play. For Armed Resupply Pods, equip it in the native loadout and add the other booster here so the game loads the turret model.";f.timing="mission";
                    f.options=(int)options.size();f.high=COUNT(boosterNames)-1;
                    for(int id=0;id<COUNT(boosterNames);++id)if(object->name!=boosterNames[id])options.push_back({(double)id,boosterNames[id]});
                    f.count=(int)options.size()-f.options;fields.push_back(f);
                }
            }
            if((int)fields.size()>first)pages.push_back({object->name.c_str(),first,(int)fields.size()-first,category});
        }
    }
    stockStatus=std::to_string(fields.size()-start)+" field entries loaded from the Expansion catalog and registered content.";
}
// Read-only verification through the SDK's supported component-record accessor.
// Never use raw readback as a write destination or as a claimed factory value.
static bool diverRecordNumber(const catalog::Row& r,const HfField& field,double& value){
    uint32_t stride=0;auto address=api->component_record(r.component.c_str(),r.ref,&stride);
    const auto size=field.size;
    if(!address||!size||r.offset>stride||size>stride-r.offset||size>4)return false;
    uint32_t bits=0;if(api->read(address+r.offset,&bits,size))return false;
    switch(r.type){
        case HF_TYPE_F32:{float f;memcpy(&f,&bits,4);value=f;break;}
        case HF_TYPE_I32:{int32_t i;memcpy(&i,&bits,4);value=i;break;}
        case HF_TYPE_U8:case HF_TYPE_U16:case HF_TYPE_U32:value=bits;break;
        default:return false;
    }
    return std::isfinite(value);
}
static int stockAccess(const catalog::Row& r,HfLiveValue& live,const double* change,bool reset){
    const bool write=change||reset;
    if(r.choice=="shodan_holster"||r.choice=="shodan_suppressed")return shodanCompound(r,live,change,reset);
    if(r.key==spray_profiles::referenceKey && write && !reset &&
       (!change||!spray_profiles::validProfile(*change)||!r.OptionOf(*change)))return 0;
    // Reject obsolete character-level passive selectors even if old data reaches this path.
    if(r.choice=="armor"||r.choice=="second")return 0;
    if(r.choice=="aplabel"){
        const catalog::Row* firstEmpty=nullptr;
        for(auto s:r.object->rows){
            if(s->target!=r.target||s->key.rfind("presentation.traits.",0)!=0||s->choice=="aplabel")continue;
            HfLiveValue cur{};if(!stockAccess(*s,cur,nullptr,false))continue;
            if(cur.now.number!=0&&r.OptionOf(cur.now.number))return stockAccess(*s,live,change,reset);
            if(!firstEmpty&&cur.now.number==0)firstEmpty=s;
        }
        live.now.number=0;return !write||reset?1:firstEmpty?stockAccess(*firstEmpty,live,change,false):0;
    }
    if(r.choice=="rowcopy"){
        static std::map<const catalog::Row*,double> selected;
        if(r.options.empty())return 0;
        live.now.number=selected.count(&r)?selected[&r]:r.options.front().value;
        if(!write)return 1;
        double n=reset?r.options.front().value:*change;
        if(!r.OptionOf(n))return 0;
        int ok=api->copy_row(owner,r.component.c_str(),r.ref,n==r.options.front().value?0:(uint64_t)n,r.offset,r.size);
        if(ok)selected[&r]=n;return ok;
    }
    if(r.choice=="pod" && r.type==HF_TYPE_U64 && !r.options.empty()){
        // The native editor tracks the accepted choice. Wide slot reads may be unavailable before a rack spawns.
        static std::map<std::pair<uint64_t,uint32_t>,double> accepted;
        auto id=std::make_pair(r.ref,r.offset);
        HfField field{r.component.c_str(),25480438,(uint16_t)r.offset,8,r.type,0};
        if(!write){
            live.base.number=r.options.front().value;live.now.number=accepted.count(id)?accepted[id]:live.base.number;
            HfLiveValue observed{};if(api->get_live(owner,r.ref,&field,&observed))
                for(const auto& opt:r.options)if(opt.resource==observed.now.u64){live.now.number=opt.value;break;}
            return 1;
        }
        auto opt=reset?&r.options.front():r.OptionOf(*change);if(!opt)return 0;
        bool vanilla=opt==&r.options.front();HfValue pick{HF_TYPE_U64,0,opt->resource};
        int applied=api->set_live(owner,r.ref,&field,vanilla?nullptr:&pick,r.shared?HF_LIVE_SHARED:0);
        if(applied){if(vanilla)accepted.erase(id);else accepted[id]=opt->value;}
        return applied;
    }
    HfValue value{};value.type=r.type;if(change)value.number=*change;
    bool mount=r.choice=="mount"||r.choice=="pod"||r.choice=="podcount";
    if(mount&&change){
        auto opt=r.OptionOf(*change);if(!opt)return 0;
        if(opt==&r.options.front())reset=true;
        if(r.type==HF_TYPE_U64)value.u64=opt->resource;
    }
    unsigned flags=(r.shared?HF_LIVE_SHARED:0);
    if(r.Live()){
        if(r.offset>65535)return 0;
        HfField key{r.component.c_str(),25480438,(uint16_t)r.offset,(uint16_t)(r.type==HF_TYPE_U64?8:r.type==HF_TYPE_U8?1:r.type==HF_TYPE_U16?2:4),r.type,0};
        const bool grip=shodan_weapon_options::grip(r);
        if(grip){
            if(write)gripRecords.sharedRefused=false;
            gripRecords.status="grip_sdk_unavailable";
            if(gripRecords.held.count(r.ref))return gripRecords.access(api,owner,r.ref,live,change,reset);
            if(reset){
                const int released=api->set_live(owner,r.ref,&key,nullptr,flags);
                if(released)nativeGrips.erase(r.ref);
                return released;
            }
        }
        const int loaded=api->get_live(owner,r.ref,&key,&live);
        if(grip&&!loaded&&!nativeGrips.count(r.ref)&&!r.shared)
            return gripRecords.access(api,owner,r.ref,live,change,false);
        if(grip&&loaded)gripRecords.status="grip_sdk_invalid";
        if(mission_uses::supported(r)){
            if(reset)return api->set_live(owner,r.ref,&key,nullptr,flags);
            if(!loaded||live.now.type!=r.type||live.base.type!=r.type)return 0;
            live.now.number=mission_uses::display(live.now.number);
            live.base.number=mission_uses::display(live.base.number);
            if(change){
                if(!std::isfinite(*change)||*change<0||*change>r.max||std::trunc(*change)!=*change)return 0;
                value.number=mission_uses::encode(*change);
            }
        }
        // A successful SDK status alone does not establish a valid passive value.
        // Missing/untagged numeric payloads are not zero-valued bonuses.
        if(r.component=="PassiveModifier" || r.component=="PassiveStat"){
            const bool currentOK=hfe::diverSdkNumber(loaded,r.type,live.now.type,live.now.number);
            const bool baseOK=hfe::diverSdkNumber(loaded,r.type,live.base.type,live.base.number);
            const bool locomotion=r.target=="Oxygenator" &&
                (r.key=="perk.movement_speed" || r.key=="perk.unknown_f6d67313");
            // Release only our own layer, including when the old value cannot be read.
            if(reset)return api->set_live(owner,r.ref,&key,nullptr,flags);
            double observed=0;
            const bool direct=readPassiveNumber(r.component.c_str(),r.ref,r.offset,observed);
            const bool mismatch=direct&&(!currentOK||!hfe::diverNumbersAgree(observed,live.now.number));
            if(mismatch||!currentOK){
                static std::set<std::string> reported;
                if(reported.insert(r.target+" / "+r.key).second)
                    api->log(owner,"Passive readback: %s / %s SDK=%d direct=%d mismatch=%d",
                        r.target.c_str(),r.key.c_str(),loaded,int(direct),int(mismatch));
                if(write||!direct)return 0;
                live.now.type=r.type;live.now.number=observed;
                live.base.number=std::numeric_limits<double>::quiet_NaN();live.mod=nullptr;
                return 1;
            }
            // A zero/zero payload for a nonzero factory field is not sufficient
            // evidence of a genuine current value without a corroborating read.
            if(!direct && r.hasBase && r.base!=0 && live.now.number==0 &&
               (!baseOK||live.base.number==0) && !live.mod)return 0;
            if(!baseOK || (locomotion && live.base.number<=0))
                live.base.number=std::numeric_limits<double>::quiet_NaN();
            if(write && (!change || !std::isfinite(*change) ||
                (locomotion && *change<=0)))return 0;
            if(!write && locomotion && live.now.number==0 && !std::isfinite(live.base.number))return 0;
        }
        if(shodan_weapon_options::isSource(r)){
            if(!loaded||live.now.type!=r.type||live.base.type!=r.type||
               !std::isfinite(live.now.number)||!std::isfinite(live.base.number))return 0;
            if(r.type==HF_TYPE_U8&&r.toggle&&
               (!shodan_weapon_options::boolValue(live.now.number)||!shodan_weapon_options::boolValue(live.base.number)||
                (!reset&&change&&!shodan_weapon_options::boolValue(*change))))return 0;
            if(r.key=="shodan.weapon.sniper_crosshair"&&
               (live.base.number!=3||(!reset&&change&&*change!=0&&*change!=3)))return 0;
        }
        if(r.object && r.object->id=="helldiver/Helldiver" && r.type!=HF_TYPE_U64 && r.choice.empty()){
            const bool currentOK=hfe::diverSdkNumber(loaded,r.type,live.now.type,live.now.number);
            const bool baseOK=hfe::diverSdkNumber(loaded,r.type,live.base.type,live.base.number);
            double observed=0;
            const bool direct=diverRecordNumber(r,key,observed);
            const bool mismatch=direct && (!currentOK||!hfe::diverNumbersAgree(observed,live.now.number));
            // The template health and minimum unit scale cannot legitimately be zero.
            const bool impossible=currentOK && live.now.number==0 && r.hasMin && r.min>0;
            if(!currentOK||!baseOK||mismatch||impossible){
                static std::set<std::string> reported;
                auto reason=r.component+" | "+(!currentOK?"SDK current unavailable":!baseOK?"SDK base unavailable":mismatch?"SDK/record mismatch":"zero below catalog minimum");
                if(reported.insert(reason).second)api->log(owner,"Helldiver readback: %s (SDK status %d, types %u/%u, direct %d)",reason.c_str(),loaded,live.now.type,live.base.type,int(direct));
            }
            // Releasing our own override is safe even when the SDK readback
            // is unavailable. Do not permit a new write against an unverified field.
            if(reset)return api->set_live(owner,r.ref,&key,nullptr,flags);
            if(write && (!currentOK||mismatch||impossible))return 0;
            if(mismatch||!currentOK||impossible){
                if(!direct||(observed==0&&r.hasMin&&r.min>0))return 0;
                live.now.type=r.type;live.now.number=observed;
                live.base.number=std::numeric_limits<double>::quiet_NaN();
                live.mod=nullptr;
                return 1;
            }
            if(!baseOK||(live.base.number==0&&r.hasMin&&r.min>0))live.base.number=std::numeric_limits<double>::quiet_NaN();
        }else if(!loaded)return 0;
        if(r.key=="extended.StratagemDefinition.multiple_vehicle" && r.component=="StratagemDefinition" && r.offset==260){
            auto traits=static_cast<uint32_t>(live.now.number);live.now.number=(traits&HF_TRAIT_VEHICLE)==0;
            if(change)value.number=*change==1?traits&~HF_TRAIT_VEHICLE:traits|HF_TRAIT_VEHICLE;
        }
        if(r.type==HF_TYPE_U64){
            if(!mount)return 0;
            bool found=false;for(auto& o:r.options)if(o.resource==live.now.u64){found=true;live.now.number=o.value;break;}
            if(!found)live.now.number=-1;
        }
        if(!write)return 1;
        const int result=api->set_live(owner,r.ref,&key,reset?nullptr:&value,flags);
        if(grip&&result)nativeGrips.insert(r.ref);
        return result;
    }
    if(r.Stat()){
        HfStat key{r.statKind.c_str(),r.statComponent.c_str(),r.statResource,r.statRecord,r.offset,r.type};
        if(!api->get_stat(owner,&key,&live))return 0;
        return write?api->set_stat(owner,&key,reset?nullptr:&value,flags):1;
    }
    return 0;
}
