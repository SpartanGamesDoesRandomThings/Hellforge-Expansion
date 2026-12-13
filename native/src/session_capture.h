// HFE-owned, opt-in local developer diagnostics. No raw process/loader memory or input capture.
#pragma once
#include "json.h"
#include <chrono>
#include <atomic>
#include <cmath>
#include <cstdint>
#include <deque>
#include <mutex>
#include <map>
#include <optional>
#include <string>

namespace hfecapture {
class Journal {
    using Clock=std::chrono::steady_clock;
    using Json=hfjson::Value;
    mutable std::mutex mutex;
    std::deque<Json> events;
    const size_t limit;
    struct FirstSample {std::optional<double> observed, sdkBase; std::string source;};
    std::map<std::string,FirstSample> firstSamples;
    std::atomic<bool> enabled{false};
    bool detailed=true;
    uint64_t sequence=0, dropped=0, revision=0;
    const Clock::time_point start=Clock::now();
    const double started=std::chrono::duration<double>(std::chrono::system_clock::now().time_since_epoch()).count();
    static std::string bounded(const std::string& s){return s.substr(0,512);}
public:
    explicit Journal(size_t capacity=8192):limit(capacity?capacity:1){}
    void enable(bool value){std::lock_guard<std::mutex> lock(mutex);enabled=value;}
    void detail(bool value){std::lock_guard<std::mutex> lock(mutex);if(detailed!=value){detailed=value;++revision;}}
    bool active() const {return enabled.load();}
    uint64_t version() const {std::lock_guard<std::mutex> lock(mutex);return revision;}
    // The first attempted pre-edit sample per identity is never replaced by a later write or reset.
    // It is an effective session observation, not proof of factory stock.
    bool needsPreEdit(const std::string& id) const {
        if(!active())return false;
        std::lock_guard<std::mutex> lock(mutex);
        return enabled&&detailed&&firstSamples.size()<limit&&!firstSamples.count(id);
    }
    void record(const std::string& kind,const std::string& id="",const std::string& label="",
                const std::string& status="",std::optional<double> value={},std::optional<bool> accepted={},
                std::optional<double> observed={},std::optional<double> baseline={},const std::string& baselineSource=""){
        if(!active())return;
        std::lock_guard<std::mutex> lock(mutex);
        if(!enabled)return;
        if(!detailed&&(kind=="tuner_stage"||kind=="tuner_stage_reset"||kind=="content_scan"||kind=="studio_design"||
           ((kind=="tuner_readback"||kind=="reset_readback")&&accepted.value_or(false))))return;
        Json j;j.kind=Json::Object;
        j.At("seq")=Json::MakeNumber(++sequence,true);
        j.At("elapsed_ms")=Json::MakeNumber(std::chrono::duration_cast<std::chrono::milliseconds>(Clock::now()-start).count(),true);
        j.At("kind")=Json::MakeString(bounded(kind));
        if(!id.empty())j.At("id")=Json::MakeString(bounded(id));
        if(!label.empty())j.At("label")=Json::MakeString(bounded(label));
        if(!status.empty())j.At("status")=Json::MakeString(bounded(status));
        if(value&&std::isfinite(*value))j.At("requested_value")=Json::MakeNumber(*value,false);
        if(accepted)j.At("accepted")=Json::MakeBool(*accepted);
        if(observed&&std::isfinite(*observed))j.At("observed_value")=Json::MakeNumber(*observed,false);
        if(baseline&&std::isfinite(*baseline)){
            // Retain the legacy key for existing readers; it is NOT immutable stock.
            j.At("baseline_value")=Json::MakeNumber(*baseline,false);
            j.At("sdk_effective_baseline")=Json::MakeNumber(*baseline,false);
            j.At("sdk_baseline_source")=Json::MakeString(baselineSource.empty()?"unspecified":bounded(baselineSource));
        }
        if(kind=="pre_edit_readback"&&firstSamples.size()<limit)
            firstSamples.try_emplace(id,FirstSample{observed,baseline,baselineSource});
        if(kind=="pre_edit_readback"||kind=="tuner_readback"||kind=="reset_readback"){
            auto first=firstSamples.find(id);
            j.At("first_pre_edit_status")=Json::MakeString(first==firstSamples.end()?"not_captured":
                first->second.observed&&std::isfinite(*first->second.observed)?"observed":"unavailable");
            if(first!=firstSamples.end()){
                const auto& sample=first->second;
                if(sample.observed&&std::isfinite(*sample.observed))
                    j.At("first_pre_edit_effective")=Json::MakeNumber(*sample.observed,false);
                if(sample.sdkBase&&std::isfinite(*sample.sdkBase)){
                    j.At("first_pre_edit_sdk_baseline")=Json::MakeNumber(*sample.sdkBase,false);
                    j.At("first_pre_edit_sdk_source")=Json::MakeString(bounded(sample.source));
                }
            }
        }
        if(events.size()==limit){events.pop_front();++dropped;}
        events.push_back(std::move(j));++revision;
    }
    Json snapshot() const {
        std::lock_guard<std::mutex> lock(mutex);
        Json j;j.kind=Json::Object;
        j.At("schema")=Json::MakeString("hfe.session.events.v2");
        j.At("baseline_policy")=Json::MakeString("baseline_value is a legacy alias of sdk_effective_baseline at readback time; first_pre_edit_effective is the first session observation, not guaranteed factory stock.");
        j.At("first_pre_edit_capacity")=Json::MakeNumber(limit,true);
        j.At("first_pre_edit_identities")=Json::MakeNumber(firstSamples.size(),true);
        j.At("started_unix_seconds")=Json::MakeNumber(started,false);
        j.At("recording_enabled")=Json::MakeBool(enabled.load());
        j.At("detailed")=Json::MakeBool(detailed);
        j.At("total_events")=Json::MakeNumber(sequence,true);
        j.At("dropped_oldest")=Json::MakeNumber(dropped,true);
        auto& list=j.At("events");list.kind=Json::Array;list.items.assign(events.begin(),events.end());
        return j;
    }
};
}
