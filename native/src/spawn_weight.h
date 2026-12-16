#pragma once
#include <cstring>
#include <cstdint>
#include <cstdio>
namespace spawn_weight {
inline bool roster(const char* component){
    return component&&(!std::strcmp(component,"EnemyRoster")||!std::strcmp(component,"EnemyRosterLevel11"));
}
inline bool defer(const char* component,bool reset,double value){
    return !reset&&value==0&&roster(component);
}
inline bool protectedZero(const char* line,const char* component,uint64_t ref){
    if(!line||!roster(component))return false;
    char marker[100];
    std::snprintf(marker,sizeof marker,"live edit of %016llx %s.",static_cast<unsigned long long>(ref),component);
    return std::strstr(line,marker)&&std::strstr(line,"last spawn weight");
}
}
