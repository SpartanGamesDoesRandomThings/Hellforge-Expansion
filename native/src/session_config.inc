// The sandbox journal is cumulative. Rebuild from the persistent base on every revision so a reset
// can remove a value that was present before the session started.
bool overlayChanges(hfjson::Value& doc,const hfjson::Value& journal)
{
    auto list=journal.Find("changes",hfjson::Value::Array);
    if (!list || journal.GetNumber("format")!=1) return false;
    for (const auto& change:list->items) {
        if (change.GetString("category")!="mod:hellforge.extended") continue;
        auto target=change.GetString("target"),key=change.GetString("key");
        if (target.empty() || key.rfind("extended.",0)!=0) continue;
        auto& group=doc.At("mod:hellforge.extended").At(target);
        if (change.GetBool("remove")) group.Erase(key);
        else if(auto v=change.Find("value",hfjson::Value::Number)) group.At(key)=*v;
    }
    return true;
}
