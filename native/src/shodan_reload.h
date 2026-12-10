// SPDX-License-Identifier: GPL-3.0-only
// SHODAN Stat Editor Offline 4.6.0, SHODAN-HORAI.
// Direct data from MOD.reload_seconds and MOD.reload_scale in app/stat_editor.lua.
// SHA256 3d269abc971ab43f2dc52c566f0b3f485941cb5969c4b73f0eb00f140c8508b3.
// Source: https://github.com/SHODAN-HORAI/SHODAN-Stat-Editor
#pragma once
#include <cstdint>
#include <cstring>
#include <cstdio>
#include <string>
namespace shodan_reload {
struct Reference { std::uint64_t resource; double animationSeconds, fullReloadScale; };
inline constexpr Reference references[]={
    {0x006E44327BB953FEULL,2.75,1.4604},
    {0x02CD7321CD8445F5ULL,2.5,1.0},
    {0x05D8D8C073B9D502ULL,2.5,1.0},
    {0x0F83639AB8C86165ULL,3.5,1.0},
    {0x14D5D4506056C7A4ULL,2.7,1.0},
    {0x1A437158E1B8D2A1ULL,2.0,1.0},
    {0x30061F91AF477F5EULL,3.4,1.0},
    {0x39AB99895147A3BFULL,4.0,1.0},
    {0x3C86E871923F3970ULL,2.9,1.0},
    {0x3F92BA65EF65CCA9ULL,2.35,1.0},
    {0x416D053372C4E433ULL,2.4,1.0},
    {0x4D58C77087B774C5ULL,1.5,1.0},
    {0x4DBD74F49C8FFC13ULL,3.15,1.0},
    {0x4FB0F8C02F55C82BULL,3.25,1.0},
    {0x6CFCC7F8801A0266ULL,3.75,1.0},
    {0x7B06196E90154C88ULL,2.0,1.0},
    {0x84354339522C932DULL,3.0,1.0},
    {0x8645F167B3C813A2ULL,2.25,1.0},
    {0x88F61AFFF48AC8A4ULL,4.0,1.0},
    {0x90DDC374F4E3D756ULL,3.6,2.4275},
    {0x94BD931B5FB4EE95ULL,3.55,1.0},
    {0xA6A735ACCB4A327FULL,5.9,1.0},
    {0xA8A91EB54892B6B2ULL,3.75,1.0},
    {0xA955C4EA6F6D4203ULL,3.33,1.0},
    {0xAA69A60D74A3EC54ULL,1.9,1.0},
    {0xB6AFF2195568767FULL,4.67,1.0},
    {0xB9C209B4F99B5335ULL,2.5,1.6667},
    {0xBC29613666DF696BULL,3.0,1.0},
    {0xC780BCD79547DA0FULL,3.3,1.0704},
    {0xCC786F6491FE7E65ULL,4.9,1.0},
    {0xCDF28BE026BB7D84ULL,4.2,1.0},
    {0xCE063AA33D95A812ULL,3.33,1.0},
    {0xCF8934FF6567A42DULL,2.0,1.0},
    {0xDBB6C961C59FADC1ULL,2.45,1.0},
    {0xDCD1C835407EF7BAULL,4.0,2.6972},
    {0xE6D932BE83729076ULL,6.4,2.3997},
    {0xE8D5F49AD7780E54ULL,5.15,1.0},
    {0xE91F569C2AD8AF01ULL,2.68,1.0},
    {0xEEA5E3CEF1E12C14ULL,2.5,1.0},
    {0xF49227A0630A3F7FULL,3.33,1.0},
    {0xF992CE97577C8A7FULL,3.58,1.0},
    {0xFB3A19078694708AULL,2.5,1.0},
};
inline const Reference* find(std::uint64_t resource){
    for(const auto& r:references)if(r.resource==resource)return &r;
    return nullptr;
}
inline const Reference* field(const char* component, std::uint64_t resource, unsigned offset){
    if(!component || std::strcmp(component,"WeaponReloadComponentData") || offset!=56)return nullptr;
    return find(resource);
}
inline double seconds(const Reference& ref,double raw){
    return raw==0.0?ref.animationSeconds:raw*ref.fullReloadScale;
}
inline std::string describe(const Reference& ref,double raw){
    if(raw<0)return {};
    char out[180];
    if(raw==0)std::snprintf(out,sizeof out,"Animation default: approximately %.3g s (raw value 0).",ref.animationSeconds);
    else if(ref.fullReloadScale!=1.0)std::snprintf(out,sizeof out,"Estimated full reload: %.4g s (raw value %.4g, multiplier %.4g).",seconds(ref,raw),raw,ref.fullReloadScale);
    else std::snprintf(out,sizeof out,"SHODAN reference: default animation approximately %.3g s.",ref.animationSeconds);
    return out;
}
}
