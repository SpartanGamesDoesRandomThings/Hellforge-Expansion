// Only a user-initiated reset may remove a corresponding Local Stats entry.
static bool resetExternalValue(const Field& f,bool startup=false){
    if(!f.native)return true;
    if(!externalValues.count(identity(f)) && !(startup && !sandboxPresets().empty()))return true;
    const auto& r=*f.native;
    auto sandbox=sandboxPresets();
    auto update=[&](const fs::path& path,bool journal){
        std::error_code ec;bool exists=fs::exists(path,ec);if(ec)return false;
        std::string old,why;
        Json doc;doc.kind=Json::Object;
        if(exists){
            if(!hfjson::ReadFile(path.wstring(),&old)||!hfjson::Parse(old,&doc,&why)||doc.kind!=Json::Object)return false;
        }else if(!journal)return true;
        if(journal){
            if(exists && (doc.GetNumber("format")!=1||!doc.Find("changes",Json::Array)))return false;
            doc.At("format")=Json::MakeNumber(1,true);
            auto& list=doc.At("changes");list.kind=Json::Array;
            list.items.erase(std::remove_if(list.items.begin(),list.items.end(),[&](const Json& row){
                return row.GetString("category")==r.category && row.GetString("target")==r.target && row.GetString("key")==r.key;
            }),list.items.end());
            Json remove;remove.kind=Json::Object;remove.At("category")=Json::MakeString(r.category);remove.At("target")=Json::MakeString(r.target);
            remove.At("key")=Json::MakeString(r.key);remove.At("remove")=Json::MakeBool(true);list.items.push_back(std::move(remove));
        }else{
            auto category=doc.Find(r.category);
            auto target=category?category->Find(r.target):nullptr;
            if(!target||!target->Find(r.key))return true;
            target->Erase(r.key);if(target->members.empty())category->Erase(r.target);
            if(category->members.empty())doc.Erase(r.category);
        }
        std::string latest;
        if(exists?(!hfjson::ReadFile(path.wstring(),&latest)||old!=latest):fs::exists(path,ec))return false;
        return hfjson::WriteAtomically(path.wstring(),hfjson::Write(doc));
    };
    if(!sandbox.empty())return update(sandbox.parent_path()/L"changes.json",true);
    if(stockFolder.empty())return false;
    return update(fs::path(stockFolder)/L"mod-stats.json",false) &&
           update(fs::path(stockFolder).parent_path()/L"zz.local.stats"/L"hellforge-stats.json",false);
}
