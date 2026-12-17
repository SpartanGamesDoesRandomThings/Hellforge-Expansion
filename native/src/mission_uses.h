#pragma once
#include "catalog.h"
#include "hellforge_mod.h"

namespace mission_uses {
constexpr double unlimited=4294967295.0;
// Zero is outside the existing 1..100 range. Eagle charges have different semantics.
inline bool supported(const catalog::Row& r){
    return r.unlimited && r.key=="stratagem.max_uses" && r.component=="StratagemDefinition" &&
           r.offset==80 && r.type==HF_TYPE_U32 && r.hasMin && r.min==1 && r.hasMax && r.max==100;
}
inline double display(double n){return n==unlimited?0:n;}
inline double encode(double n){return n==0?unlimited:n;}
}
