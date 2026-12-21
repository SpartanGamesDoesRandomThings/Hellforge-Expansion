#include "shodan_transfer_catalog.h"
#include "catalog.h"
#include "journal_merge.h"
#include "preset_share.h"
#include "log_bundle.h"
#include "state.h"
#include <cassert>
#include <cmath>
#include <fstream>
#include <iostream>
#include <limits>
#include <locale>
#include <set>
#include "../../src/record_users.inc"
namespace {
struct CommaDecimal : std::numpunct<char> {
    char do_decimal_point() const override { return ','; }
};
void checkJsonCompatibility(){
    hfjson::Value value;
    std::string why;
    const std::string unicode = "\xF0\x9F\x9A\x80";
    assert(hfjson::Parse("\xEF\xBB\xBF" R"({"name":"\uD83D\uDE80","value":-1.25e+2})", &value, &why));
    assert(value.GetString("name")==unicode && value.GetNumber("value")==-125);
    const auto valid = hfjson::Write(value);
    for (const std::string bad : {
        "+1", "-", ".", "01", "1.", "1e", "1e+", "--1", "1+2",
        R"("\q")", R"("\u12G4")", R"("\u123")",
        R"("\uD800")", R"("\uDC00")", R"("\uD800\u0041")",
        "\"a\nb\"", "{\"x\":01}", "[1,]"
    }){
        assert(!hfjson::Parse(bad,&value,&why));
        assert(hfjson::Write(value)==valid);
    }
    assert(hfjson::Parse(R"("\u0000\/\b\f\n\r\t\\\"")",&value,&why));
    assert(value.text==std::string("\0/\b\f\n\r\t\\\"",9));
    assert(hfjson::Parse("1e9999",&value,&why) && value.AsNumber(17)==17);
    assert(hfjson::Value::MakeNumber(std::numeric_limits<double>::infinity(),false).IsNull());
    assert(hfjson::Value::MakeNumber(std::numeric_limits<double>::quiet_NaN(),false).IsNull());
    const auto old = std::locale::global(std::locale(std::locale::classic(), new CommaDecimal));
    assert(hfjson::Value::MakeNumber(3.75,false).text=="3.75");
    assert(hfjson::Parse("3.75",&value,&why) && value.AsNumber()==3.75);
    const auto huge = hfjson::Value::MakeNumber(1e100,true);
    assert(huge.text.size()==101 && huge.AsNumber()==1e100);
    std::locale::global(old);
    std::cout<<"JSON syntax, Unicode, BOM and locale regression checks passed.\n";
}
}
int main(int argc,char** argv){
    checkJsonCompatibility();
    // Text exchange preserves known fields and HFE-only values, never applies them.
    hfjson::Value preset,decoded;std::string code,reason;
    assert(hfjson::Parse(R"({"format":"hd2r-editor-preset","version":1,"name":"Fixture","description":"\u2603","fields":[{"key":"sample","value":7}],"hellforgeExpansion":{"local":2.5},"unrelated":"not exported"})",&preset,&reason));
    assert(preset_share::encode(preset,code)&&code.rfind("HFE1:",0)==0);
    assert(preset_share::decode(code,decoded));
    assert(decoded.GetString("description")==preset.GetString("description"));
    assert(decoded.Find("hellforgeExpansion")->GetNumber("local")==2.5);
    assert(decoded.Find("fields")->items.front().GetNumber("value")==7);
    assert(!decoded.Find("unrelated"));
    {
        auto archive=decoded;
        archive.At("shodanTransfer").At("body")=hfjson::Value::MakeString("private");
        hfjson::Value updates;
        for(auto key:{"local","nativeEdit","newKey"})updates.At(key)=hfjson::Value::MakeNumber(9,true);
        auto edited=[](const std::string& key){return key=="nativeEdit";};
        preset_share::addNewMappings(archive,updates,edited);
        auto& extra=archive.At("hellforgeExpansion");
        assert(extra.GetNumber("local")==2.5&&!extra.Find("nativeEdit")&&extra.GetNumber("newKey")==9);
        extra.Erase("newKey");
        preset_share::addNewMappings(archive,updates,edited);
        assert(!extra.Find("newKey")&&!preset_share::portable(archive).Find("shodanTransfer"));
        archive.At("fields").items.clear();extra.members.clear();
        std::string shared;
        assert(preset_share::archiveOnly(archive)&&!preset_share::encode(archive,shared));
        archive.Erase("shodanTransfer");
        assert(preset_share::encode(archive,shared));
    }
    const auto validDecoded=hfjson::Write(decoded);
    for(const std::string bad:{"","HFE2:AAAA","HFE1:AB==","HFE1:A===","HFE1:AA=A","HFE1:AAAA=","HFE1:YWJj"}){
        assert(!preset_share::decode(bad,decoded));assert(hfjson::Write(decoded)==validDecoded);
    }
    assert(!preset_share::decode(std::string(preset_share::maxCode+1,'A'),decoded));
    preset.Find("fields")->items.push_back(preset.Find("fields")->items.front());
    assert(!preset_share::encode(preset,code));

    assert(argc==3);
    catalog::Catalog catalog;
    std::string why;
    assert(catalog::Load(hfjson::Wide(argv[1]),&catalog,&why));
    assert(catalog.build=="25480438"&&!catalog.byHd2r.empty()&&!catalog.references.empty());
    std::cout<<"Bundled catalog: "<<catalog.objects.size()<<" objects and "<<catalog.rows.size()<<" source rows\n";
    for(auto& obj:catalog.objects)for(auto row:obj->rows)assert(row&&row->object==obj.get());
    // Exercise transfer against actual weapon and support catalog entries.
    {
        using namespace shodan_transfer;
        auto match=[&](const char* target,const char* stat,uint64_t hash,double number=1){
            Value v;v.hash=hash;v.stat=stat;v.number=number;
            auto spec=savedRule(stat);assert(spec);
            return resolve(catalog,"weapons",target,*spec,v);
        };
        constexpr uint64_t rifle=0xA8A91EB54892B6B2ULL;
        for(auto id:{"recoil_dh","recoil_dv","recoil_ch","recoil_cv","spread_h","spread_v"})
            assert(match("AR-11 Arbitrator",id,rifle));
        assert(!match("AR-11 Arbitrator","spread_h",rifle+1));
        assert(!match("AR-11 Arbitrator","beam_range",rifle));
        assert(!rule("recoil_h")&&!rule("recoil_v")&&!rule("charge_4"));
        constexpr uint64_t trident=0x3C86E871923F3970ULL;
        for(auto id:{"beam_count","beam_ticks","beam_stay","beam_range"})
            assert(match("LAS-13 Trident",id,trident));
        assert(!match("LAS-13 Trident","beam_count",trident,-1));
        for(auto id:{"arc_range","arc_chain","arc_split","arc_rpm"})
            assert(match("ARC-12 Blitzer",id,0x076DD5D4F4360204ULL));
        constexpr uint64_t purifier=0xFB3A19078694708AULL;
        for(auto id:{"charge_1","charge_2","charge_3","charge_limit","charge_explodes",
                     "mul_speed_min","mul_speed_max","mul_damage_min","mul_damage_max",
                     "mul_pen_min","mul_pen_max"})
            assert(match("PLAS-101 Purifier",id,purifier));
        assert(!match("PLAS-101 Purifier","charge_explodes",purifier,2));
        constexpr uint64_t arc=0x96DE9CD50F7306E6ULL;
        for(auto id:{"arc_range","arc_chain","arc_split","mul_range_min","mul_range_max"})
            assert(match("ARC-3 Arc Thrower",id,arc));
        // The same offsets on this weapon describe time, not speed.
        assert(!match("ARC-3 Arc Thrower","mul_speed_min",arc));
        assert(match("LAS-98 Laser Cannon","beam_range",0xD54B9505C0F72873ULL));
        assert(match("AC-8 Autocannon","rounds_capacity2",0xA8CFFB316F0B5C5FULL));
        for(auto id:{"rounds_capacity","rounds_capacity2"})
            assert(match("SG-20 Halt",id,0x4E310B1FE4C52B52ULL));

        constexpr uint64_t crossbow=0xF49227A0630A3F7FULL,gl=0xFE3B29B2CFA63F9BULL;
        constexpr uint64_t spear=0x3828E2051AA9E897ULL,quasar=0x35A61296619CC47EULL;
        for(auto suffix:{"damage","durable","ap_direct","ap_slight","ap_large","ap_extreme",
                         "demolition","stagger","push","inner","outer","shockwave"}){
            auto blast=std::string("blast_")+suffix,expiry=std::string("expiry_")+suffix;
            assert(match("CB-9 Exploding Crossbow",blast.c_str(),crossbow));
            assert(match("GL-52 De-Escalator",blast.c_str(),gl));
            assert(match("S-11 Speargun",expiry.c_str(),spear));
            assert(!match("CB-9 Exploding Crossbow",expiry.c_str(),crossbow));
            assert(!match("S-11 Speargun",blast.c_str(),spear));
        }
        for(auto suffix:{"range","chain","split","damage","durable","ap_direct","ap_slight",
                         "ap_large","ap_extreme","demolition","stagger","push"}){
            auto id=std::string("blast_arc_")+suffix;
            assert(match("GL-52 De-Escalator",id.c_str(),gl));
            assert(!match("ARC-3 Arc Thrower",id.c_str(),arc));
        }
        assert(match("GL-52 De-Escalator","blast_damage",gl,0)->ref!=
               match("GL-52 De-Escalator","blast_arc_damage",gl)->ref);
        assert(!match("GL-52 De-Escalator","blast_damage",gl,-1));
        assert(!match("GL-52 De-Escalator","blast_damage",gl,1.5));
        for(auto id:{"heat_cool","heat_cool_overheated","windup","winddown"}){
            assert(match("LAS-99 Quasar Cannon",id,quasar,2.5));
            assert(!match("LAS-99 Quasar Cannon",id,quasar,0));
            assert(!match("LAS-99 Quasar Cannon",id,quasar+1));
        }
    }
    size_t passiveStock=0;
    for(const auto& obj:catalog.objects)if(obj->category=="perks")
        for(const auto* row:obj->rows)if(row->component=="PassiveModifier"||row->component=="PassiveStat"){
            assert(row->hasBase && std::isfinite(row->base));++passiveStock;
        }
    assert(passiveStock==75);
    auto oxygen=catalog.Entry("perks","Oxygenator","perk.unknown_f6d67313");
    assert(oxygen&&oxygen->label=="Sprint speed multiplier"&&oxygen->base==1.1);
    auto padding=catalog.Entry("perks","Extra Padding","perk.armor_rating");
    assert(padding&&padding->base==1&&padding->max==10);
    auto reloadPerk=catalog.Entry("perks","Gunslinger","perk.stat_15.mul");
    assert(reloadPerk&&reloadPerk->base==1.6&&reloadPerk->applies=="respawn");
    auto add=catalog.Entry("perks","Gunslinger","perk.stat_15.add");
    assert(add&&add->hasBase&&add->base==0);
    indexConsumers(catalog);
    assert(consumers.at({"ProjectileSettings",3}).count("SMG-37 Defender"));
    assert(consumers.at({"ProjectileSettings",288}).count("AR-11 Arbitrator"));
    size_t shared=0,links=0;
    for(const auto& pair:consumers){links+=pair.second.size();if(pair.second.size()>1)++shared;}
    std::cout<<consumers.size()<<" record groups, "<<shared<<" with multiple mapped users, "<<links<<" distinct record/user pairs\n";
    using Json=hfjson::Value;
    Json doc;
    assert(mergeJournal(doc,false,"25480438",{{"health",5000},{"missing-mod",4294967295.}},{}));
    doc.At("custom")=Json::MakeString("preserve");
    doc.At("values").At("unknown-format")=Json::MakeBool(true);
    doc.At("values").At("other-session")=Json::MakeNumber(21,true);
    assert(mergeJournal(doc,true,"25480438",{{"speed",3.75}},{"health","speed"}));
    auto bytes=hfjson::Write(doc);
    assert(!mergeJournal(doc,true,"different",{},{"speed"})&&bytes==hfjson::Write(doc));
    Json reload;
    assert(hfjson::Parse(bytes,&reload,&why));
    auto& values=reload.At("values");
    assert(!values.Find("health")&&values.GetNumber("speed")==3.75);
    assert(values.GetNumber("other-session")==21&&values.GetNumber("missing-mod")==4294967295.);
    assert(values.GetBool("unknown-format")&&reload.GetString("custom")=="preserve");
    double observed=0;
    change_tuning("test weapon","extended.ammo.slots",0,false);
    assert(read_tuning("test weapon","extended.ammo.slots",&observed)&&observed==0);
    change_tuning("test weapon","extended.ammo.slots",0,true);
    assert(!read_tuning("test weapon","extended.ammo.slots",&observed));
    auto zip=logbundle::archive({{"modloader.log","session\n"},{"mod-hfe.field-console.log","loaded\n"},{"expansion-report.json",bytes}});
    std::ofstream file(argv[2],std::ios::binary);file.write(zip.data(),zip.size());assert(file.good());
}
