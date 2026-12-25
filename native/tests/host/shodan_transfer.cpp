#include "shodan_transfer.h"
#include "stage_field_validation.h"
#include <limits>
#include <cassert>
#include <iostream>
int main(){
    using namespace shodan_transfer;
    for(const char* name:{"one_handed","sway","ergonomics","lock_range","stationary","spin_up","spin_down"})
        assert(rule(name)&&rule(name)->entity);
    assert(std::string(rule("one_handed")->key)=="shodan.weapon.one_handed"&&rule("one_handed")->offset==196);
    assert(!rule("one_handed_extra"));
    // Exercise the same non-mutating validator used by native preset staging and transfer preview.
    struct Field { unsigned type; double low,high; int options,count; };
    struct Choice { double value; };
    constexpr unsigned integerType=1,floatType=2;
    const std::vector<Field> fields={
        {integerType,0,100,0,0},{floatType,-1,1,0,0},
        {integerType,0,5,1,2},{integerType,0,5,3,1},
        {integerType,0,5,-1,1},{integerType,0,5,0,-1}
    };
    const std::vector<Choice> choices={{0},{1},{3}};
    auto allowed=[&](int i,double v){return stage_field::valid(fields,choices,i,v,floatType);};
    assert(allowed(0,0)&&allowed(0,100)&&!allowed(0,100.1)&&!allowed(0,1.5)&&!allowed(0,-1));
    assert(allowed(1,0.25)&&!allowed(1,2)&&!allowed(1,std::numeric_limits<double>::quiet_NaN()));
    assert(!allowed(1,std::numeric_limits<double>::infinity()));
    assert(allowed(2,1)&&allowed(2,3)&&!allowed(2,0)&&!allowed(2,2));
    assert(!allowed(3,3)&&!allowed(4,1)&&!allowed(5,1)&&!allowed(-1,1)&&!allowed(6,1));
    Candidate a,b;
    assert(full("\xEF\xBB\xBF# SHODAN\r\nname Old setup\r\nA8A91EB54892B6B2 damage 123 # rifle\r\ndesc Original\r\nrename A8A91EB54892B6B2 name custom\r\n","full","fallback","Live",a));
    assert(full("name Old setup\nA8A91EB54892B6B2 damage 123\ndesc Original\nrename A8A91EB54892B6B2 name custom\n","full","fallback","Offline",b));
    assert(a.name=="Old setup"&&a.description=="Original"&&fingerprint(a)==fingerprint(b));
    assert(!full("cleared\n","full","fallback","Live",b));
    assert(!full("changes off\nhotkey F7\n","config","fallback","Live",b));
    assert(full("changes off\nA8A91EB54892B6B2 damage 1\n","config","fallback","Live",b));
    auto w=weapons("a8a91eb54892b6b2 1 damage 20\r\nA8A91EB54892B6B2 2 -\r\nA8A91EB54892B6B2 1 rename A8A91EB54892B6B2 name new\r\nA8A91EB54892B6B2 6 damage 2\n","Offline");
    assert(w.size()==2&&w[1].body.empty()&&w[0].body.find("rename")!=std::string::npos);
    const std::string slots="A8A91EB54892B6B2 1 damage 10\nA8A91EB54892B6B2 1 velocity 12\n"
        "A8A91EB54892B6B3 1 damage 14\nA8A91EB54892B6B3 2 damage 20\nA8A91EB54892B6B3 3 -\n";
    auto combined=weaponSlots(slots,"Offline",false);
    assert(combined.size()==2&&combined[0].kind=="slot"&&combined[0].name=="All weapons - slot 1");
    assert(combined[0].body=="A8A91EB54892B6B2 damage 10\nA8A91EB54892B6B2 velocity 12\nA8A91EB54892B6B3 damage 14\n");
    assert(combined[1].body=="A8A91EB54892B6B3 damage 20\n");
    assert(weaponSlots(slots,"Offline",true).size()==3);
    Value v;
    assert(parseValue("A8A91EB54892B6B2 damage 123.25",v)&&v.hash==0xA8A91EB54892B6B2ULL&&v.number==123.25);
    assert(!parseValue("A8A91EB54892B6B2 damage nan",v));
    assert(!parseValue("A8A91EB54892B6B2 damage 12 extra",v));
    assert(!parseValue("A8A91EB54892B6B2 damage 1e999",v));
    assert(!parseValue("A8A91EB54892B6B damage 1",v));
    assert(rule("damage")&&rule("damage")->offset==4&&!rule("heat_cool")&&!rule("item01234567_capacity"));
    assert(rule("mags_start")->entity&&rule("velocity")->offset==32);
    // Offline config stores a rate even though the UI shows elapsed seconds.
    assert(full("changes on\n35A61296619CC47E heat_cool 2.5 # Quasar\n","config","Rates","Offline",b));
    assert(parseValue(b.body.substr(b.body.find('\n')+1),v)&&v.number==2.5);
    assert(savedRule(v.stat)&&savedRule(v.stat)->storage==Storage::rate&&savedRule(v.stat)->offset==128);
    assert(!savedRule("heat_cool_seconds")&&!savedRule("c2_blast_damage")&&!savedRule("expiry_arc_chain"));
    std::cout<<"SHODAN text migration parser checks passed.\n";
}
