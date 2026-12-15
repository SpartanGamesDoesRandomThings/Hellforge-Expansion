#pragma once
#include "catalog.h"
#include <set>
namespace vehicle_ui {
inline std::set<std::string> sharedTargets(const catalog::Catalog& catalog,const catalog::Row& row){
    std::set<std::string> targets;
    if(row.link.empty()||!row.object||row.object->category!="vehicles")return targets;
    auto found=catalog.byLink.find(row.link);
    if(found!=catalog.byLink.end())for(const auto* other:found->second){
        if(other->object&&other->object->category=="vehicles"&&other->target!=row.target)
            targets.insert(other->target);
    }
    return targets;
}
}
