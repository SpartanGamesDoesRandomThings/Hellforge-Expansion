#pragma once
#include <string>
namespace hfecapture {
inline bool settingToken(const std::string& s){
    static const char* names[]={"God mode","Global infinite ammo","Allow beacon landings anywhere","First-person view on foot","Pause mission timer","Knockback / ragdoll","Tactical minimap","First-person view","Turn body with camera","All vehicles (experimental)","Arrow key navigation","Trace movement actions"};
    for(auto name:names)if(s==name)return true;
    return false;
}
// The JSON writer pretty-prints; strip whitespace outside quoted strings only
// so each incremental record is a valid, independently parseable JSON line.
inline std::string compactJson(const std::string& input){
    std::string out;out.reserve(input.size());
    bool quoted=false,escaped=false;
    for(char ch:input){
        if(quoted){
            out+=ch;
            if(escaped)escaped=false;
            else if(ch=='\\')escaped=true;
            else if(ch=='"')quoted=false;
        }else if(ch=='"'){quoted=true;out+=ch;}
        else if(ch!=' '&&ch!='\t'&&ch!='\r'&&ch!='\n')out+=ch;
    }
    return out;
}
// Only fixed diagnostic tokens; never pass arbitrary messages, paths or mod names.
inline bool diagnosticToken(const std::string& s){
    static const char* allowed[]={"accepted","rejected","unavailable","observed","matched","mismatch","released","held","invalid","staged","requested","completed","failed","saved","solo","non-solo","capture enabled","unload","detailed research enabled","basic diagnostics only","capture paused","sdk_reports_game_base","sdk_reports_external_mod","not_captured","new records","changed names or source","gameplay effect not observed","gameplay reset not observed","local setting matched","local setting mismatch","handler called; downstream effect not observed","record unavailable","not observed","template only","active matched","active mismatch","record matched","record mismatch","reported",
        "grip_missing","grip_lookup_unavailable","grip_layout","grip_invalid","grip_changed","grip_shared","grip_write",
        "grip_unconfirmed","grip_sdk_unavailable","grip_sdk_invalid","grip_rejected"};
    for(auto token:allowed)if(s==token)return true;
    return false;
}
}
