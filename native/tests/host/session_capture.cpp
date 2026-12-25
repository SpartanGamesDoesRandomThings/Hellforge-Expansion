#include "session_capture.h"
#include "session_export.h"
#include "log_bundle.h"
#include "catalog_inventory.h"
#include "session_privacy.h"
#include "research_audit.h"
#include "desktop_export.h"
#include <map>
#include <cassert>
#include <limits>
int main(){
    assert(hfecapture::diagnosticToken("grip_missing"));
    assert(!hfecapture::diagnosticToken("grip_private_filename"));
    using namespace hfecapture;
    static_assert(!diagnosticsDefault);
    {
        unsigned calls=0;
        auto saved=[&]{++calls;return true;};
        auto failed=[&]{++calls;return false;};
        assert(readyForExport(false,false,saved,saved));
        assert(!readyForExport(false,true,saved,saved));
        assert(calls==0);
        assert(!readyForExport(true,false,failed,saved)&&calls==1);
        assert(!readyForExport(true,false,saved,failed)&&calls==3);
        assert(readyForExport(true,true,saved,saved)&&calls==5);
    }
    assert(!researchEnabled.load()&&!editorOpen.load());
    assert(desktopReportName("research-values.jsonl"));
    assert(desktopReportName("expansion-report.json"));
    assert(!desktopReportName("modloader.log"));
    assert(!desktopReportName("../expansion-report.json"));
    assert(!desktopReportName("player.json"));
    assert(desktopShardName("armor-perks-0.json"));
    assert(!desktopShardName("../armor-perks-0.json"));
    assert(!desktopShardName("armor-perks.json"));
    assert(!desktopShardName("armor-perks-0.log"));
    assert(std::string_view(stockAudit(0.,0.,false))=="stock_match");
    assert(std::string_view(stockAudit(1.1,1.10000002384,false))=="stock_match");
    assert(std::string_view(stockAudit(1.1,0.,false))=="stock_mismatch");
    assert(std::string_view(stockAudit(1.1,{},false))=="base_unavailable");
    assert(std::string_view(stockAudit(1.1,2.,true))=="external_layer_not_factory");
    assert(std::string_view(stockAudit({},2.,false))=="no_declared_stock");
    assert(std::string_view(requestAudit(4.,{}))=="readback_unavailable");
    assert(std::string_view(requestAudit(4.,3.))=="value_mismatch");
    assert(std::string_view(requestAudit(4.,4.))=="value_match");
    AuditBuffer buffer;
    std::string lines;
    for(int n=0;n<16;++n){
        assert(!buffer.full());buffer.append(std::to_string(n));lines+=std::to_string(n)+"\n";
    }
    assert(buffer.full()&&!buffer.flush([](const std::string&){return false;}));
    assert(buffer.data==lines&&buffer.failures==1);
    assert(buffer.flush([&](const std::string& data){return data==lines;}));
    assert(buffer.writes==1&&buffer.data.empty()&&buffer.batches==0);
    buffer.append("last");
    assert(buffer.flush([](const std::string& data){return data=="last\n";}));
    assert(buffer.writes==2);
    AuditCounts audit;
    audit.add(true,true,"stock_match","value_match");
    audit.add(true,false,"base_unavailable","readback_unavailable");
    audit.add(false,false,"no_declared_stock","no_hfe_request");
    audit.add(true,true,"stock_mismatch","value_mismatch");
    assert(audit.checked==4&&audit.observed==2&&audit.unavailable==1&&audit.metadata==1);
    assert(audit.stockMatch==1&&audit.stockMismatch==1&&audit.requestMismatch==1);

    assert(hfecapture::settingToken("Knockback / ragdoll"));
    assert(!hfecapture::settingToken("private@example.com"));
    hfjson::Value line;line.kind=hfjson::Value::Object;line.At("name")=hfjson::Value::MakeString("a b \"c\"");
    auto compact=hfecapture::compactJson(hfjson::Write(line));
    assert(compact.find('\n')==std::string::npos);
    hfjson::Value decoded;std::string parseError;
    assert(hfjson::Parse(compact,&decoded,&parseError)&&decoded.GetString("name")=="a b \"c\"");
    assert(hfecapture::diagnosticToken("sdk_reports_game_base"));
    assert(hfecapture::diagnosticToken("unavailable"));
    assert(!hfecapture::diagnosticToken("C:\\Users\\private\\log.txt"));
    assert(!hfecapture::diagnosticToken("person@example.com"));
    assert(!hfecapture::diagnosticToken("mod-private-user"));

    hfecapture::Journal j(2);
    j.record("ignored");assert(j.version()==0);
    j.enable(true);
    j.record("tuner_apply","id","a \"name\"","accepted",12.5,true);
    j.record("tuner_reset","id","name","rejected",{},false);
    j.record("state","","","mission",std::numeric_limits<double>::infinity());
    auto snap=j.snapshot();assert(snap.GetNumber("total_events")==3);assert(snap.GetNumber("dropped_oldest")==1);
    auto list=snap.Find("events",hfjson::Value::Array);assert(list&&list->items.size()==2);
    assert(list->items[0].GetNumber("seq")==2);assert(!list->items[0].GetBool("accepted",true));
    assert(!list->items[1].Find("requested_value"));
    hfjson::Value parsed;std::string error;assert(hfjson::Parse(hfjson::Write(snap),&parsed,&error));
    j.enable(false);j.record("ignored");j.record("pre_edit_readback","disabled");assert(j.version()==3&&!j.active()&&!j.needsPreEdit("disabled"));
    assert(!j.snapshot().GetBool("recording_enabled"));
    j.enable(true);j.record("tuner_apply","id","label","accepted",7.25,true,7.25,3.);
    auto last=j.snapshot();assert(last.Find("events")->items.back().GetNumber("requested_value")==7.25);
    assert(last.Find("events")->items.back().GetNumber("observed_value")==7.25);
    assert(last.Find("events")->items.back().GetNumber("baseline_value")==3.);
    j.detail(false);auto rev=j.version();j.record("tuner_stage","id");j.record("tuner_readback","id","","matched",1.,true);assert(j.version()==rev);
    j.record("tuner_readback","id","","mismatch",1.,false,2.);assert(j.version()==rev+1);
    // Repeated edits and reset retain the pre-edit observation even when the SDK
    // reports the edited number as its baseline. An unavailable first sample stays unknown.
    hfecapture::Journal baselines(8);baselines.enable(true);
    assert(baselines.needsPreEdit("scale"));
    baselines.record("pre_edit_readback","scale","","observed",{},true,1.,1.,"sdk_reports_game_base");
    assert(!baselines.needsPreEdit("scale"));
    baselines.record("tuner_readback","scale","","matched",1.1,true,1.1,1.1,"sdk_reports_game_base");
    baselines.record("tuner_readback","scale","","matched",6.1,true,6.1,6.1,"sdk_reports_external_mod");
    baselines.record("reset_readback","scale","","released",{},true,1.,1.,"sdk_reports_game_base");
    baselines.record("pre_edit_readback","missing","","unavailable",{},false);
    baselines.record("tuner_readback","missing","","matched",0.,true,0.,0.,"sdk_reports_game_base");
    const auto captured=baselines.snapshot();
    const auto& events=captured.Find("events")->items;
    for(size_t i=0;i<4;++i)assert(events[i].GetNumber("first_pre_edit_effective")==1.);
    assert(events[2].GetNumber("sdk_effective_baseline")==6.1);
    assert(events[2].GetString("sdk_baseline_source")=="sdk_reports_external_mod");
    assert(events.back().GetString("first_pre_edit_status")=="unavailable");
    assert(!events.back().Find("first_pre_edit_effective"));
    assert(events.back().Find("sdk_effective_baseline")&&events.back().GetNumber("sdk_effective_baseline")==0.);
    std::vector<logbundle::File> shards;
    hfecapture::CatalogInventory full(&shards,2);
    hfecapture::CatalogInventory summary;
    for(int i=0;i<5;++i){
        std::string category=i<3?"Helldiver":"Weapons";
        hfjson::Value row;row.kind=hfjson::Value::Object;row.At("id")=hfjson::Value::MakeNumber(i,true);
        full.add(category,i==0,row);summary.add(category,i==0);
    }
    assert(shards.size()==2&&full.flushOne()&&shards.size()==3);
    assert(!full.flushOne()&&!summary.flushOne());
    auto index=full.finish(),counts=summary.finish();
    assert(index.GetNumber("total_rows")==5&&index.GetNumber("exported_rows")==5&&index.GetNumber("omitted_rows")==0);
    assert(index.GetNumber("configured_base_known_rows")==1&&index.GetNumber("configured_base_unknown_rows")==4);
    assert(shards.size()==3);
    size_t exported=0;
    for(const auto& shard:shards){
        hfjson::Value part;assert(hfjson::Parse(shard.body,&part,&error));
        auto rows=part.Find("tuners");assert(rows&&rows->items.size()<=2);exported+=rows->items.size();
    }
    assert(exported==5);
    assert(counts.GetNumber("total_rows")==5&&counts.GetNumber("omitted_rows")==5&&counts.GetNumber("exported_rows")==0);
    assert(counts.GetString("omission_reason")=="summary_only_research_disabled_or_pending");
    assert(logbundle::crc("123456789")==0xcbf43926u&&logbundle::crc("")==0);
#if defined(HFE_DEV_CAPTURE) && HFE_DEV_CAPTURE
    static_assert(hfecapture::development&&hfecapture::eventCapacity==8192&&hfecapture::archiveIntervalMs==60000);
#else
    static_assert(!hfecapture::development&&hfecapture::eventCapacity==2048&&hfecapture::archiveIntervalMs==120000);
#endif
    assert(hfecapture::sessionLogName("modloader.log")&&hfecapture::sessionLogName("mod-hfe.field-console.log"));
    assert(!hfecapture::sessionLogName("../mod-x.log")&&!hfecapture::sessionLogName("mod-x.zip")&&!hfecapture::sessionLogName("mod-a/b.log"));
    namespace fs=std::filesystem;std::map<fs::path,std::string> copies;
    auto bytes=logbundle::archive({{"session-events.json",hfjson::Write(last)}});
    auto write=[&](const fs::path& p,const std::string& content){copies[p]=content;return true;};
    auto result=hfecapture::writeCopies("session","downloads","report.zip",bytes,write);
    assert(result.session&&result.downloads&&copies.at("session/report.zip")==copies.at("downloads/report.zip"));
    result=hfecapture::writeCopies("session",{},"report.zip",bytes,write);assert(result.session&&!result.downloads);
    result=hfecapture::writeCopies("session","downloads","report.zip",bytes,[](const fs::path& p,const std::string&){return p.parent_path()=="downloads";});assert(!result.session&&result.downloads);
}
