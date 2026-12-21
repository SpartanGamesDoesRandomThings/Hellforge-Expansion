#pragma once
#include "shodan_transfer.h"
#include "catalog.h"
#include "hellforge_mod.h"

namespace shodan_transfer {
// A catalog alias is another spelling for the same field, never a secondary shot.
inline const catalog::Row* resolve(const catalog::Catalog& data,const std::string& category,
                                   const std::string& target,const Rule& rule,const Value& value){
    auto row=data.Entry(category,target,rule.key);
    if(!row && rule.alias)row=data.Entry(category,target,rule.alias);
    if(!row || row->component!=rule.component || row->offset!=rule.offset ||
       (rule.entity && row->ref!=value.hash))return nullptr;
    switch(rule.storage){
        case Storage::legacy: break; // Existing rules retain normal Stage validation.
        case Storage::f32: if(row->type!=HF_TYPE_F32)return nullptr; break;
        case Storage::u32: if(row->type!=HF_TYPE_U32)return nullptr; break;
        case Storage::u8:
            if(row->type!=HF_TYPE_U8 || (value.number!=0 && value.number!=1))return nullptr;
            break;
        case Storage::rate:
            if(row->type!=HF_TYPE_F32 || !std::isfinite(value.number) || value.number<=0)return nullptr;
            break;
        case Storage::damage:
            // Zero damage is valid, unlike a zero beam count.
            if(row->type!=HF_TYPE_I32 || value.number<0 || value.number>100000 ||
               std::trunc(value.number)!=value.number)return nullptr;
            break;
        case Storage::i32:
            // SHODAN stores unsigned beam counts and ticks. HFE exposes signed fields.
            if(row->type!=HF_TYPE_I32 || value.number<1)return nullptr;
            break;
    }
    return row;
}
}
