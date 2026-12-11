#pragma once
#include <cstring>
namespace hfe {
inline bool suppressedReactionField(const char* key){
    return key&&(!std::strcmp(key,"extended.diver.push_scale")||
        !std::strcmp(key,"extended.diver.knock_enabled")||
        !std::strcmp(key,"extended.diver.knock_ragdoll")||
        !std::strcmp(key,"extended.diver.massive_enabled"));
}
}
