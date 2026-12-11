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
// Equipment effects are append-only: the original 23 entries remain
// in their existing order and saved selectors retain their meanings.
struct EffectFixture {const char* name;unsigned key,op,count;double values[20];};
constexpr EffectFixture effectFixtures[]={
#include "../../src/effects.inc"
};
void checkEquipmentEffects(){
    static_assert(sizeof(effectFixtures)/sizeof(effectFixtures[0])==27);
    assert(std::string(effectFixtures[21].name)=="extended.diver.effect_movement_speed");
    assert(effectFixtures[21].key==0xCD79A687u && effectFixtures[21].op==2);
    assert(effectFixtures[23].key==0xF6D67313u && effectFixtures[23].op==2);
    assert(effectFixtures[23].count==effectFixtures[21].count);
    for(unsigned i=0;i<effectFixtures[21].count;++i)assert(effectFixtures[21].values[i]==effectFixtures[23].values[i]);
    assert(effectFixtures[24].key==0x93EB16A7u&&effectFixtures[24].op==3&&effectFixtures[24].values[2]==2);
    assert(effectFixtures[25].key==0x8933E7F4u&&effectFixtures[25].op==2&&effectFixtures[25].values[1]==0.05);
    assert(effectFixtures[26].key==0xA68930C2u&&effectFixtures[26].op==2&&effectFixtures[26].values[0]==0);
    std::set<unsigned> keys;
    std::set<std::string> names;
    for(const auto& e:effectFixtures){assert(keys.insert(e.key).second&&names.insert(e.name).second);assert(e.count<=20&&e.count>0);}
}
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
    checkEquipmentEffects();
    // Text exchange preserves known fields and HFE-only values, never applies them.
    hfjson::Value preset,decoded;std::string code,reason;
    assert(hfjson::Parse(R"({"format":"hd2r-editor-preset","version":1,"name":"Fixture","description":"\u2603","fields":[{"key":"sample","value":7}],"hellforgeExpansion":{"local":2.5},"unrelated":"not exported"})",&preset,&reason));
    assert(preset_share::encode(preset,code)&&code.rfind("HFE1:",0)==0);
    assert(preset_share::decode(code,decoded));
    assert(decoded.GetString("description")==preset.GetString("description"));
    assert(decoded.Find("hellforgeExpansion")->GetNumber("local")==2.5);
    assert(decoded.Find("fields")->items.front().GetNumber("value")==7);
    assert(!decoded.Find("unrelated"));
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
