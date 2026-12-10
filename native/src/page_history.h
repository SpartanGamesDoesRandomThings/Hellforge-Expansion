// Native browser-style page history. No persisted indices across catalog rebuilds.
#pragma once
#include <vector>
#include <cstddef>
#include <string>
#include <map>
namespace page_history {
// Persist a catalog identity, never a mutable page index or display name.
inline bool validKey(const std::string& key){
    return !key.empty() && key.size()<=1023 && key.front()!=' ' && key.back()!=' ' &&
        key.front()!='\"' && key.back()!='\"' && key.find_first_of("\r\n\t") == std::string::npos && key.find('\0')==std::string::npos;
}
// Reject ambiguous IDs instead of navigating to a different object after reindexing.
template<class Entries, class KeyOf>
int uniquePage(const Entries& entries,const std::string& key,KeyOf keyOf){
    if(!validKey(key))return -1;
    int found=-1;
    for(const auto& entry:entries){
        if(keyOf(entry)!=key)continue;
        if(found>=0)return -1;
        found=entry.first;
    }
    return found;
}
class History {
    std::vector<int> items;
    std::size_t cursor=0;
public:
    void clear(){items.clear();cursor=0;}
    void visit(int page){
        if(page<0 || (!items.empty() && items[cursor]==page))return;
        if(!items.empty())items.resize(cursor+1);
        items.push_back(page);
        if(items.size()>128)items.erase(items.begin());
        cursor=items.size()-1;
    }
    bool canBack() const{return !items.empty() && cursor>0;}
    bool canForward() const{return !items.empty() && cursor+1<items.size();}
    int back(){return canBack()?items[--cursor]:-1;}
    int forward(){return canForward()?items[++cursor]:-1;}
};
}
