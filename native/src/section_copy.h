// Copy only unambiguous, typed numeric vehicle fields. Values are staged, never applied here.
#pragma once
#include <map>
#include <set>
#include <string>
#include <tuple>
#include <cmath>
namespace section_copy {
using Key=std::tuple<std::string,std::string,std::string,unsigned,std::string>;
class Clipboard {
    std::map<Key,double> values;
    std::set<Key> duplicate;
public:
    void clear(){values.clear();duplicate.clear();}
    bool empty() const{return values.empty();}
    std::size_t size() const{return values.size();}
    void add(const Key& k,double v){
        if(!std::isfinite(v)||duplicate.count(k))return;
        if(!values.emplace(k,v).second){values.erase(k);duplicate.insert(k);}
    }
    bool get(const Key& k,double lo,double hi,bool integral,double& result) const{
        auto it=values.find(k);
        if(it==values.end()||it->second<lo||it->second>hi||(integral&&std::trunc(it->second)!=it->second))return false;
        result=it->second;return true;
    }
};
}
