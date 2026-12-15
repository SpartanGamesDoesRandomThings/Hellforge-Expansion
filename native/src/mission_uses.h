#pragma once
#include "catalog.h"
namespace mission_uses {
constexpr double unlimited=4294967295.;
inline bool supported(const catalog::Row& row){
    return row.unlimited && row.component=="StratagemDefinition" && row.offset==80 &&
           row.key=="stratagem.max_uses" && row.hd2rKind=="uses";
}
inline double display(double n){return n==unlimited?0:n;}
inline double encode(double n){return n==0?unlimited:n;}
}
