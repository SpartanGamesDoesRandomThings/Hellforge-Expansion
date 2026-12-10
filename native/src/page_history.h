// Native browser-style page history. No persisted indices across catalog rebuilds.
#pragma once
#include <vector>
#include <cstddef>
namespace page_history {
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
