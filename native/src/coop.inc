// SDK 16 host table. Called on the game thread under editorMutex.
// A row is a versioned identity hash plus a binary64 number. No remote
// addresses, field descriptors, paths or strings enter the editor.
namespace coop {
struct Row { uint32_t version,type; double value; };
static_assert(sizeof(Row)==16 && sizeof(Row)<=HF_SHARE_VALUE_MAX);
static uint64_t keyOf(const std::string& id){
    uint64_t key=14695981039346656037ULL;
    for(unsigned char c:id)key=(key^c)*1099511628211ULL;
    return key;
}
static bool eligible(const Field& f){
    return basicScalar(f) && f.type>=HF_TYPE_U8 && f.type<=HF_TYPE_F32 &&
        (!f.native || f.native->Live() || f.native->Stat()) &&
        (!f.key || (strncmp(f.key,"shodan.weapon.",14)!=0 &&
         std::string(f.key)!=spray_profiles::referenceKey && !spray_profiles::isSlot(f.key)));
}
static bool valid(const Field& f,double v){
    return std::isfinite(v) && v>=f.low && v<=f.high &&
        (f.type==HF_TYPE_F32 || v==trunc(v)) &&
        (!f.count || std::any_of(options.begin()+f.options,options.begin()+f.options+f.count,
            [v](const auto& o){return o.value==v;}));
}
// Temporary writes deliberately bypass the journal, presets and local edits.
static bool write(const Field& f,const double* value){
    HfLiveValue live{};
    if(f.native)return stockAccess(*f.native,live,value,!value)!=0;
    HfField field=descriptor(&f);
    if(value && !api->get_live(owner,f.ref,&field,&live))return false;
    HfValue number{};number.type=f.type;if(value)number.number=*value;
    return api->set_live(owner,f.ref,&field,value?&number:nullptr,f.shared?HF_LIVE_SHARED:0)!=0;
}
static std::map<int,double> borrowed;
static bool tick(const HfSession& session){
    const bool follow=followsHost(session);
    const bool host=session.role==HF_SESSION_HOST;
    if(!follow && !host && borrowed.empty())return true;
    const bool channel=api->size>=offsetof(HfApi,share_row)+sizeof(api->share_row) &&
        api->share_row && api->share_set;
    std::map<uint64_t,Row> rows;
    if(channel && (host||follow)){
        for(uint32_t i=0;i<HF_SHARE_ROWS;i++){
            uint64_t key=0;Row row{};uint32_t bytes=0;
            if(!api->share_row(owner,i,&key,&row,sizeof row,&bytes))break;
            rows[key]=bytes==sizeof row?row:Row{};
        }
    }
    if(follow){
        prepareBrowser();
        // Suspend the local HFE layer even for fields absent on the host.
        // Re-enter normal bounded restore when leaving or changing policy.
        for(auto it=edits.begin();it!=edits.end();){
            auto found=lookup.find(it->first);
            if(found==lookup.end() || !eligible(fields[found->second])){++it;continue;}
            if(!write(fields[found->second],nullptr)){++it;continue;}
            auto saved=desired.find(it->first);
            if(saved!=desired.end())remaining[it->first]=saved->second;
            it=edits.erase(it);
        }
    }
    std::map<int,double> incoming;
    if(follow && !rows.empty()){
        static std::map<uint64_t,int> index;
        static size_t indexed=0;
        if(indexed!=lookup.size()){
            index.clear();indexed=lookup.size();
            for(const auto& item:lookup)if(eligible(fields[item.second])){
                auto entry=index.emplace(keyOf(item.first),item.second);
                if(!entry.second)entry.first->second=-1;
            }
        }
        for(const auto& item:rows){
            auto at=index.find(item.first);
            if(at==index.end()||at->second<0)continue;
            const auto& f=fields[at->second];const auto& row=item.second;
            if(!edits.count(identity(f)) && row.version==1 && row.type==f.type && valid(f,row.value))incoming[at->second]=row.value;
        }
    }
    for(auto it=borrowed.begin();it!=borrowed.end();){
        if(incoming.count(it->first)){++it;continue;}
        if(!write(fields[it->first],nullptr)){++it;continue;}
        it=borrowed.erase(it);
    }
    if(follow){
        for(const auto& item:incoming){
            auto old=borrowed.find(item.first);
            if(old!=borrowed.end() && old->second==item.second)continue;
            if(write(fields[item.first],&item.second))borrowed[item.first]=item.second;
        }
        return false;
    }
    if(!borrowed.empty())return false;
    if(host && channel){
        std::map<uint64_t,Row> outgoing;
        bool overflow=false;
        for(const auto& item:edits){
            auto at=lookup.find(item.first);if(at==lookup.end())continue;
            const auto& f=fields[at->second];
            if(!eligible(f)||!valid(f,item.second))continue;
            if(outgoing.size()>=HF_SHARE_ROWS){overflow=true;break;}
            outgoing.emplace(keyOf(item.first),Row{1,f.type,item.second});
        }
        static bool warned=false;
        if(overflow&&!warned)api->log(owner,"HFE co-op table full. Only the first 512 eligible edits are shared.");
        warned=overflow;
        // Leave room in the loader's 16 KiB outgoing queue for other mods.
        // Unsent and refused operations remain in the diff on the next tick.
        unsigned budget=64;
        for(const auto& item:rows)if(!outgoing.count(item.first)){
            if(!budget)break;
            --budget;
            api->share_set(owner,item.first,nullptr,0);
        }
        for(const auto& item:outgoing){
            if(!budget)break;
            auto old=rows.find(item.first);
            if(old==rows.end()||memcmp(&old->second,&item.second,sizeof(Row))){
                --budget;
                api->share_set(owner,item.first,&item.second,sizeof(Row));
            }
        }
    }
    return true;
}
}
