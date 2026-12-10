#include "diver_workspace.h"
#include "shodan_aliases.h"
static bool containsQuery(const char* text,const std::string& query){
    if(query.empty())return true;
    if(!text)return false;
    for(auto p=text;*p;p++)if(!_strnicmp(p,query.c_str(),query.size()))return true;
    return false;
}
static bool matchesField(const Field& f,const std::string& query){
    if(containsQuery(f.label,query)||containsQuery(f.key,query)||containsQuery(f.component,query)||containsQuery(f.help,query))return true;
    if(containsQuery(diver_workspace::section(f.key?f.key:"",f.native&&f.native->object?f.native->object->id:""),query))return true;
    if(f.ref&&isdigit((unsigned char)query.front())){
        char hex[20];snprintf(hex,sizeof hex,"0x%llx",(unsigned long long)f.ref);
        if(containsQuery(hex,query)||containsQuery(std::to_string(f.ref).c_str(),query))return true;
    }
    if(!f.native)return false;
    auto matches=[&](const std::string& name){return containsQuery(name.c_str(),query);};
    return std::any_of(f.native->also.begin(),f.native->also.end(),matches)||
           std::any_of(f.native->alsoIf.begin(),f.native->alsoIf.end(),matches);
}

static bool matchesItemWords(const std::vector<std::string>& words,const char* name,
                             const char* workspace,const std::string& group,const std::string& id,const char* metadata=""){
    return std::all_of(words.begin(),words.end(),[&](const auto& word){
        return containsQuery(name,word)||containsQuery(workspace,word)||
               containsQuery(group.c_str(),word)||containsQuery(id.c_str(),word)||
               containsQuery(shodan_aliases::forObject(id),word)||containsQuery(metadata,word);
    });
}
static bool matchesGlobalField(const Field& field,const std::vector<std::string>& words){
    return std::all_of(words.begin(),words.end(),[&](const auto& word){
        if(containsQuery(field.label,word)||containsQuery(field.key,word)||containsQuery(field.component,word)||containsQuery(field.help,word))return true;
        if(containsQuery(diver_workspace::section(field.key?field.key:"",field.native&&field.native->object?field.native->object->id:""),word))return true;
        if(!field.ref || !isdigit((unsigned char)word.front()))return false;
        char hex[20];snprintf(hex,sizeof hex,"0x%llx",(unsigned long long)field.ref);
        return !_stricmp(hex,word.c_str()) || std::to_string(field.ref)==word;
    });
}
