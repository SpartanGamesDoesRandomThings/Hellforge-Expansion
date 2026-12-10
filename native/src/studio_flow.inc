// Structural layout uses semantic keys, independent of viewport pixels.
using FlowLists=std::map<std::string,std::vector<std::string>>;
static FlowLists flowOrders;
static unsigned layoutRevision;
template<class T,class Key> static void placeInOrder(const std::string& group,std::vector<T>& values,Key key){
    auto found=flowOrders.find(group);if(found==flowOrders.end())return;
    std::map<std::string,size_t> ranks;
    for(const auto& id:found->second)ranks.emplace(id,ranks.size());
    auto rank=[&](const T& v){auto it=ranks.find(key(v));return it==ranks.end()?ranks.size():it->second;};
    std::stable_sort(values.begin(),values.end(),[&](const auto& a,const auto& b){return rank(a)<rank(b);});
}
[[maybe_unused]] static std::vector<std::string> flowList(const std::string& group,std::vector<std::string> values){
    placeInOrder(group,values,[](const auto& s){return s;});return values;
}
