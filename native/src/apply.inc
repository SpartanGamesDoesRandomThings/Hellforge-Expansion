#include "spray_profiles.h"
#include "spawn_weight.h"
static HfField descriptor(const Field *f){
    return (HfField){f->component,25480438,(uint16_t)f->offset,(uint8_t)(f->type==HF_TYPE_U64?8:f->type==HF_TYPE_U16?2:f->type==HF_TYPE_U8?1:4),(uint8_t)f->type,0};
}
#include "stat_ownership.h"
// Last failed readback by HFE identity. No retries or priority escalation here.
static std::map<std::string,double> blockedScalarRequests;
static bool confirmScalar(const Field&,double,bool);
static bool basicScalar(const Field&);
static bool readScalar(const Field&,HfLiveValue&);
static void rememberScalarBaseline(const Field&,const HfLiveValue&,bool=false,bool=false);
struct ScalarBaseline {
    std::optional<double> factory;
    std::optional<double> resetBase;
    std::optional<double> beforeEdit;
};
static std::map<std::string,ScalarBaseline> scalarBaselines;
static bool applyValue(const Field& f,double v,bool reset,bool* unavailable=nullptr,bool* protectedSpawn=nullptr){
    HfSession session{};api->session(owner,&session);
    if(session.role==HF_SESSION_JOINER && (planetary(f)||f.target||followsHost(session))){
        strcpy(message,"The host controls this setting.");return false;
    }
    if(f.key&&std::string(f.key).rfind("shodan.weapon.",0)==0&&!reset&&session.role!=HF_SESSION_SOLO){
        strcpy(message,"This weapon option requires a solo session.");return false;
    }
    if(f.key&&(std::string(f.key)==spray_profiles::referenceKey||spray_profiles::isSlot(f.key))){
        if(session.role!=HF_SESSION_SOLO){strcpy(message,"Spray profile changes require a solo session.");return false;}
        if(!reset && !(spray_profiles::isSlot(f.key)&&v==0) && !spray_profiles::validProfile(v)){
            strcpy(message,"Invalid spray damage profile.");return false;
        }
    }
    if(f.key&&std::string(f.key)==spray_profiles::countKey && !reset && !spray_profiles::validSlotCount(v)){
        strcpy(message,"Selectable spray slots must be a whole number from zero to three.");return false;
    }
    if(!reset && f.key && f.component && !strcmp(f.component,"PassiveModifier") &&
       ( !strcmp(f.key,"perk.movement_speed") || !strcmp(f.key,"perk.unknown_f6d67313")) &&
       (!std::isfinite(v) || v<=0)){
        strcpy(message,"Movement multipliers must be positive. Reset releases the HFE override.");return false;
    }
    int timing=HF_APPLIES_NOW;
    if(f.key&&!strcmp(f.key,"extended.timer.pause")){
        if(session.role==HF_SESSION_JOINER){strcpy(message,"The host controls the mission timer.");return false;}
        timerWanted=!reset&&v!=0;change_tuning(f.target,f.key,v,reset);
        auto id=identity(f);blockedScalarRequests.erase(id);if(reset)edits.erase(id);else edits[id]=v;
        strcpy(message,timerWanted?"Pause requested for the host mission timer.":"Normal mission timer requested.");return true;
    }
    if(planetary(f)){
        bool effect=!strcmp(f.component,"WarEffect");
        if(!(effect?war::apply:planets::apply)((unsigned)f.ref,f.key,reset?0:(int)v)){
            strcpy(message,"Planet plan unavailable, changed externally, or exceeds the backend limit.");return false;
        }
        if(effect)strcpy(message,"War script saved. A newly created script loads next session; an active script refreshes periodically.");
        else strcpy(message,"Saved to Custom Planets. The war refreshes periodically; existing squads stay in play.");
        if(reset||v==0)edits.erase(identity(f));else edits[identity(f)]=v;return true;
    }
    // Preserve the actual pre-edit base before the SDK's layer changes.
    // This must run even when optional diagnostic capture is disabled.
    if(!reset&&session.role==HF_SESSION_SOLO&&basicScalar(f)){
        HfLiveValue before{};
        const bool readable=readScalar(f,before);
        if(readable)rememberScalarBaseline(f,before,true);
        if(sessionCapture.needsPreEdit(identity(f))){
            if(readable)sessionCapture.record("pre_edit_readback",identity(f),f.label,"observed",{},true,
                before.now.number,before.base.number,before.mod?"sdk_reports_external_mod":"sdk_reports_game_base");
            else sessionCapture.record("pre_edit_readback",identity(f),f.label,"unavailable",{},false);
        }
    }
    if(f.native){
        HfLiveValue live{};timing=stockAccess(*f.native,live,reset?nullptr:&v,reset);
        if(!timing){
            // Capture the loader's reason before another SDK call replaces it.
            if(spawn_weight::defer(f.component,reset,v)&&api->last_log&&
               spawn_weight::protectedZero(api->last_log(owner),f.component,f.ref)){
                if(protectedSpawn)*protectedSpawn=true;
                strcpy(message,"Last eligible spawn protected. Enable an alternative in this family first.");
                sessionCapture.record("spawn_guard",identity(f),f.label,"last_eligible",v,false);
                return false;
            }
            if(unavailable)*unavailable=!stockAccess(*f.native,live,nullptr,false);
            if(f.key&&!strcmp(f.key,"shodan.weapon.one_handed")){
                strcpy(message,unavailable&&*unavailable?"No readable grip record. Equip in solo play and retry.":"Grip edit refused. Check the loader log.");
                return false;
            }
            strcpy(message,"HellForge could not apply this field live. The previous value is preserved.");return false;}
        strcpy(message,timing==HF_APPLIES_RESPAWN?"Accepted for next spawn or equip.":timing==HF_APPLIES_MISSION?"Accepted for next mission.":"Accepted by HellForge.");
    }else if(f.target){
        if(session.role!=HF_SESSION_SOLO){strcpy(message,"This tuner applies in a solo session.");return false;}
        change_tuning(f.target,f.key,v,reset);
        if(!strcmp(f.target,"Helldiver")){
            api->log(owner,"Helldiver request: %s %s %.9g",f.key,reset?"reset":"set",v);
            refreshAppliedFields();
        }
        snprintf(message,sizeof message,"Requested for solo play. %s",!strcmp(f.timing,"respawn")?"Re-equip or respawn for kit changes.":!strcmp(f.timing,"mission")?"Mission generation uses this on its next read.":"The gameplay handler checks the local player during play.");
    }else{
        HfField field=descriptor(&f);HfLiveValue live{};
        if(!api->get_live(owner,f.ref,&field,&live)){if(unavailable)*unavailable=true;strcpy(message,"Record unavailable in this session.");return false;}
        HfValue value{};value.type=f.type;value.number=v;
        if(!reset && f.key&&!strcmp(f.key,"extended.StratagemDefinition.multiple_vehicle")){
            auto traits=static_cast<uint32_t>(live.now.number);value.number=v==1?traits&~HF_TRAIT_VEHICLE:traits|HF_TRAIT_VEHICLE;
        }
        timing=api->set_live(owner,f.ref,&field,reset?nullptr:&value,(f.shared?HF_LIVE_SHARED:0));
        if(!timing){strcpy(message,"HellForge declined this edit.");return false;}
        strcpy(message,timing==HF_APPLIES_MISSION?"Accepted for next mission.":timing==HF_APPLIES_RESPAWN?"Accepted for next spawn or equip.":"Accepted for next game read.");
    }
    // Reset is an HFE ownership operation, never a request to clear another editor's layer.
    // The SDK's base can belong to another mod and its BASE flag targets Local Stats.
    if(reset && basicScalar(f)){
        HfLiveValue after{};
        if(readScalar(f,after)){
            rememberScalarBaseline(f,after,true,true);
            sessionCapture.record("reset_readback",identity(f),f.label,"released",{},true,after.now.number,after.base.number,after.mod?"sdk_reports_external_mod":"sdk_reports_game_base");
            snprintf(message,sizeof message,"HFE override released. Live %.8g; other layers may remain.",after.now.number);
        }else{sessionCapture.record("reset_readback",identity(f),f.label,"unavailable");strcpy(message,"HFE override released; live readback unavailable.");}
    }
    if(reset && f.native && f.timing && !strcmp(f.timing,"boot"))
        strcpy(message,"HFE startup override released. Changes may take effect on next launch; other layers are unchanged.");
    if(!confirmScalar(f,v,reset)){
        // Release a shadowed SDK edit so it cannot unexpectedly take effect later.
        auto old=edits.find(identity(f));const double* prior=old==edits.end()?nullptr:&old->second;
        if(!reset||prior){
            if(f.native&&(prior||(f.key&&!strcmp(f.key,"shodan.weapon.one_handed")))){
                HfLiveValue live{};stockAccess(*f.native,live,prior,!prior);
            }
            else if(f.native&&f.native->Stat()){auto& r=*f.native;HfStat k{r.statKind.c_str(),r.statComponent.c_str(),r.statResource,r.statRecord,r.offset,r.type};api->set_stat(owner,&k,nullptr,0);}
            else{auto k=descriptor(&f);HfValue value{};value.type=f.type;if(prior)value.number=*prior;
                api->set_live(owner,f.ref,&k,prior?&value:nullptr,f.shared?HF_LIVE_SHARED:0);}
        }
        return false;
    }
    if(f.native && f.ref==UINT64_C(0x4D1C334D294DFA97) && f.offset==8 && f.type==HF_TYPE_F32 &&
       f.key && !strcmp(f.key,"unit.scale_min") && f.component && !strcmp(f.component,"UnitComponentData")){
        HfLiveValue effective{};
        if(readScalar(f,effective)){
            queueDiverScale(float(effective.now.number),reset);
            strcpy(message,"Template accepted; live solo model refresh queued. Check Size & geometry status.");
        }else strcpy(message,"Template accepted; live model refresh unavailable without readback.");
    }
    auto id=identity(f);blockedScalarRequests.erase(id);if(reset)edits.erase(id);else edits[id]=v;
    return true;
}
// Loader rank can put an accepted edit underneath another mod's edit.
static bool basicScalar(const Field& f){
    return !f.target&&!planetary(f)&&f.type!=HF_TYPE_U64&&(!f.native||f.native->choice.empty())&&
           (!f.key||!strstr(f.key,"multiple_vehicle"));
}
static bool readScalar(const Field& f,HfLiveValue& v){
    if(f.native)return stockAccess(*f.native,v,nullptr,false)!=0;
    auto key=descriptor(&f);return api->get_live(owner,f.ref,&key,&v)!=0;
}
#include "original_value.h"
static void rememberScalarBaseline(const Field& f,const HfLiveValue& v,bool beforeWrite,bool afterReset){
    if(!basicScalar(f)||(f.native&&f.native->object&&f.native->object->id.rfind("mod/",0)==0))return;
    const auto id=identity(f);
    const bool typedBase=v.base.type==f.type&&std::isfinite(v.base.number);
    const bool typedNow=v.now.type==f.type&&std::isfinite(v.now.number);
    if(!typedBase&&!typedNow)return;
    auto& b=scalarBaselines[id];
    if(typedBase){
        if(!b.factory&&(!v.mod||!*v.mod)&&(!edits.count(id)||afterReset))b.factory=v.base.number;
        // Do not let an edited read replace a known pre-edit baseline.
        if(!b.resetBase||(!edits.count(id)&&beforeWrite)||afterReset)b.resetBase=v.base.number;
    }
    if(typedNow&&afterReset&&!typedBase)b.resetBase=v.now.number;
    if(beforeWrite&&typedNow&&!edits.count(id)&&!b.beforeEdit)b.beforeEdit=v.now.number;
}
// Additional ammo capacity and donors are HFE configuration, not factory weapon stats.
static bool hfeAmmoSetting(const Field& f){
    return f.target && f.key &&
        (!strcmp(f.key,"extended.ammo.slots") || !strcmp(f.key,"extended.ammo.firstExtra") ||
         !strcmp(f.key,"extended.ammo.third") || !strcmp(f.key,"extended.ammo.fourth"));
}
static bool originalValue(const Field& f,double& result,const HfLiveValue* sample=nullptr,bool readable=false){
    if(hfeAmmoSetting(f))return false;
    if(f.native && hfe::catalogOriginal(f.native->hasBase,f.native->base,result))return true;
    MovementReadback movement;
    if(!f.native && read_movement_value(f.target,f.key,movement))return hfe::catalogOriginal(movement.stockKnown,movement.stock,result);
    if(!f.native && f.target && !planetary(f))return hfe::catalogOriginal(true,f.base,result);
    // Catalog entries are primarily mappings. SDK 17 explicitly reports the game's
    // own base when mod is null, excluding live edits and Local Stats. Never use now.
    // Mod-created records and synthetic choices have no trustworthy vanilla fallback.
    if(!basicScalar(f) || (f.native && f.native->object && f.native->object->id.rfind("mod/",0)==0))return false;
    auto remembered=scalarBaselines.find(identity(f));
    if(remembered!=scalarBaselines.end()&&remembered->second.factory){
        result=*remembered->second.factory;return true;
    }
    HfLiveValue read{};
    if(!sample){readable=readScalar(f,read);sample=&read;}
    return hfe::sdkGameOriginal(readable,sample->mod,sample->base.number,result);
}
static std::string originalLabel(const Field& f,const HfLiveValue* sample=nullptr,bool readable=false,
                                 std::optional<double>* baseline=nullptr){
    if(baseline)baseline->reset();
    auto known=[&](double value,std::string label){
        if(baseline&&std::isfinite(value))*baseline=value;
        return label;
    };
    double value=0;
    if(hfeAmmoSetting(f)){
        if(!hfe::catalogOriginal(true,f.base,value))return "HFE default: unknown";
        return known(value,"HFE default: "+hfe::tunerNumber(value));
    }
    MovementReadback movement;
    if(!f.native && read_movement_value(f.target,f.key,movement)){
        if(movement.stockKnown)return known(movement.stock,hfe::originalText(movement.stock));
        if(movement.referenceKnown)return known(movement.reference,"Reference stock: "+hfe::tunerNumber(movement.reference));
        if(movement.baselineKnown)return known(movement.baseline,"Base (observed): "+hfe::tunerNumber(movement.baseline));
        return "Stock: unknown";
    }
    if(originalValue(f,value,sample,readable))return known(value,hfe::originalText(value));
    if(f.native&&f.native->object&&f.native->object->id.rfind("mod/",0)==0){
        if(f.native->hasModDefault)return known(f.native->modDefault,"Mod default: "+hfe::tunerNumber(f.native->modDefault));
        return "Mod default: unknown";
    }
    if(basicScalar(f)){
        // When an external layer owns the reset base, show its numeric value
        // honestly; it is not a factory value.
        auto it=scalarBaselines.find(identity(f));
        if(it!=scalarBaselines.end()&&it->second.resetBase)
            return known(*it->second.resetBase,"Reset base: "+hfe::tunerNumber(*it->second.resetBase));
        if(sample&&readable&&sample->base.type==f.type&&std::isfinite(sample->base.number))
            return known(sample->base.number,"Reset base: "+hfe::tunerNumber(sample->base.number));
        if(it!=scalarBaselines.end()&&it->second.beforeEdit)
            return known(*it->second.beforeEdit,"Before edit: "+hfe::tunerNumber(*it->second.beforeEdit));
    }
    return "Stock: unknown";
}
// Show the stock comparison for an actual difference, including a staged or typed
// value. Do not silently hide missing baseline provenance for an edited row.
static std::string tunerValueLabel(const Field& f,const HfLiveValue& sample,bool readable,const char* adjusted,bool changed=false){
    std::optional<double> baseline;
    auto label=originalLabel(f,&sample,readable,&baseline);
    if(!baseline)return changed?label+"  |  "+adjusted:adjusted;
    if((!readable&&!changed)||!std::isfinite(sample.now.number))return changed?label+"  |  "+adjusted:adjusted;
    if(hfe::sameStat(*baseline,sample.now.number,f.type==HF_TYPE_F32))return adjusted;
    return label+"  |  "+adjusted;
}
static std::string scalarSummary(const Field& f){
    MovementReadback movement;
    if(read_movement_value(f.target,f.key,movement)){
        double requested=0;
        if(read_tuning(f.target,f.key,&requested))
            return std::string("Requested: ")+hfe::tunerNumber(requested)+" | "+hfe::movementStatusText(hfe::movementStatus(movement,requested));
        if(movement.available)return movement.activeRecord?"Active record observed":"Component record observed";
        return movement.templateKnown?"Template only; active record unverified":"Record unavailable";
    }
    if(!basicScalar(f))return {};
    HfLiveValue live{};
    if(!readScalar(f,live))return "Record unavailable";
    if(!std::isfinite(live.base.number)){
        return originalLabel(f,&live,true)+"   Observed "+hfe::tunerNumber(live.now.number)+"   SDK base unavailable";
    }
    auto status="Live "+hfe::tunerNumber(live.now.number)+"   SDK base "+hfe::tunerNumber(live.base.number);
    return originalLabel(f,&live,true)+"   "+status+(live.mod?"  (base from "+std::string(live.mod)+")":"  (loader reports game base)");
}
static bool confirmScalar(const Field& f,double requested,bool reset){
    if(reset || !basicScalar(f))return true;
    HfLiveValue v{};
    if(!readScalar(f,v)){
        sessionCapture.record("tuner_readback",identity(f),f.label,"unavailable",requested);
        if(f.native&&f.key&&!strcmp(f.key,"shodan.weapon.one_handed")){
            blockedScalarRequests[identity(f)]=requested;
            strcpy(message,"Grip readback unavailable. Re-equip and Apply again.");return false;
        }
        if(f.native && f.native->object && f.native->object->id=="helldiver/Helldiver"){
            blockedScalarRequests[identity(f)]=requested;
            api->log(owner,"Helldiver apply unverified: %s requested %.9g; readback unavailable",f.key,requested);
            strcpy(message,"Helldiver edit could not be verified; the previous override will be restored.");return false;
        }
        strcpy(message,"Accepted, but readback is unavailable.");return true;
    }
    double expected=requested;
    if(f.type==HF_TYPE_F32)expected=(double)(float)expected;
    const bool matched=hfe::sameStat(expected,v.now.number,f.type==HF_TYPE_F32);
    sessionCapture.record("tuner_readback",identity(f),f.label,matched?"matched":"mismatch",requested,matched,v.now.number,v.base.number,v.mod?"sdk_reports_external_mod":"sdk_reports_game_base");
    if(f.native && f.native->object && f.native->object->id=="helldiver/Helldiver")
        api->log(owner,"Helldiver apply readback: %s requested %.9g observed %.9g matched=%d",f.key,requested,v.now.number,int(matched));
    if(matched)return true;
    blockedScalarRequests[identity(f)]=requested;
    snprintf(message,sizeof message,"Requested %.8g; live record still reads %.8g. Loader priority, timing or another writer may prevent the override.",expected,v.now.number);
    return false;
}
