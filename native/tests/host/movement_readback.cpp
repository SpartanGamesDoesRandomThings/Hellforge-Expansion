#include "../../src/movement_readback.h"
#include "../../src/knockback_policy.h"
#include "../../src/diver_workspace.h"
#include <cassert>
int main(){
    assert(hfe::movementLiveMapped(20,"AvatarComponentData"));
    for(auto name:{"HitReactComponentData","DrownableComponentData","SensorDangerComponentData"}){
        assert(!hfe::movementLiveMapped(20,name));
        assert(hfe::movementLiveMapped(21,name));
        assert(hfe::movementLiveMapped(19,name));
    }
    assert(hfe::suppressedReactionField("extended.diver.push_scale"));
    assert(hfe::suppressedReactionField("extended.diver.massive_enabled"));
    assert(hfe::suppressedReactionField("extended.diver.knock_enabled"));
    assert(hfe::suppressedReactionField("extended.diver.knock_ragdoll"));
    assert(!hfe::suppressedReactionField("extended.diver.massive_gate"));
    assert(!hfe::suppressedReactionField("extended.diver.push_gate"));
    assert(diver_workspace::retiredReaction("extended.diver.push_scale","Helldiver","",""));
    assert(!diver_workspace::retiredReaction("damage.stagger","Liberator","","DamageInfo"));
    assert(!hfe::diverSdkNumber(false,4,4,0));
    assert(!hfe::diverSdkNumber(true,4,0,0));
    assert(hfe::diverSdkNumber(true,4,4,0));
    assert(!hfe::diverSdkNumber(true,4,4,std::numeric_limits<double>::quiet_NaN()));
    assert(!hfe::diverNumbersAgree(0,100));
    assert(hfe::diverNumbersAgree(0,0));
    MovementReadback v;double value=42;uint32_t bits=0;
    assert(!v.available && !v.stockKnown);
    assert(hfe::movementNumber(bits,false,value)&&value==0);
    float depth=-1.5f;std::memcpy(&bits,&depth,4);
    assert(hfe::movementNumber(bits,true,value)&&value==1.5);
    assert(!hfe::movementNumber(bits,false,value));
    v.available=true;v.current=4.5;v.baselineKnown=true;v.baseline=3;
    v.templateKnown=true;v.templateValue=4.5;
    assert(!hfe::movementStock(v,true,false,0,0)&&!v.stockKnown);
    assert(!hfe::movementStock(v,true,true,4.5,3)&&!v.stockKnown);
    assert(hfe::movementStock(v,true,false,4.5,3)&&v.stockKnown&&v.stock==3&&v.current==4.5);
    MovementReadback missing;
    assert(!hfe::movementStock(missing,false,false,0,0)&&!missing.available);
    assert(hfe::movementStock(missing,true,false,0,0)&&!missing.available&&missing.templateKnown&&missing.stockKnown);
    using S=hfe::MovementStatus;
    assert(hfe::movementStatus(missing,0)==S::TemplateOnly);
    MovementReadback shared;shared.available=true;shared.current=30;
    shared.baselineKnown=true;shared.baseline=2;
    MovementReadback local;local.available=true;local.current=2;
    auto sources=hfe::movementSources(local,shared);
    assert(sources.activeRecord&&sources.current==2&&sources.templateValue==30);
    assert(hfe::movementStatus(sources,30)==S::ActiveMismatch);
    assert(hfe::movementStatus(sources,2)==S::ActiveMatched);
    assert(hfe::movementStock(sources,true,false,30,2)&&sources.stock==2&&sources.current==2);
    auto gap=hfe::movementSources({},shared);
    assert(!gap.available&&!gap.activeRecord&&gap.templateKnown&&gap.baselineKnown);
    assert(hfe::movementStatus(gap,30)==S::TemplateOnly);
    assert(hfe::movementStatus({},30)==S::Unavailable);
    assert(hfe::movementStatus(shared,30)==S::RecordMatched);
}
