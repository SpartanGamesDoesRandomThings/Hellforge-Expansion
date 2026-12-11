#pragma once
#include <string>
namespace hfecapture {
// Only fixed diagnostic tokens; never pass arbitrary messages, paths or mod names.
inline bool diagnosticToken(const std::string& s){
    static const char* allowed[]={"accepted","rejected","unavailable","observed","matched","mismatch","released","held","invalid","staged","requested","completed","failed","saved","solo","non-solo","capture enabled","unload","detailed research enabled","basic diagnostics only","sdk_reports_game_base","sdk_reports_external_mod","not_captured","new records","changed names or source","gameplay effect not observed","gameplay reset not observed","local setting matched","local setting mismatch","handler called; downstream effect not observed","record unavailable","not observed","template only","active matched","active mismatch","record matched","record mismatch","reported"};
    for(auto token:allowed)if(s==token)return true;
    return false;
}
}
