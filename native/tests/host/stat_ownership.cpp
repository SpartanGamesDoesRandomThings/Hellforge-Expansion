#include "../../src/stat_ownership.h"
#include <cassert>
using namespace hfe;
int main(){
    StatEvidence external;
    external.readable=true;external.float32=true;external.live=.5;external.externalFile=.5;
    external.stock=.9;external.sdkBase=.9;
    assert(statState(external)==StatState::ExternalEvidence&&!external.requested);
    external.requested=.5;
    assert(statState(external)==StatState::HfeMatch);
    StatEvidence e;assert(statState(e)==StatState::Unavailable);
    e.readable=true;e.live=80;e.sdkBase=80;assert(statState(e)==StatState::Unknown);
    e.stock=80;assert(statState(e)==StatState::StockMatch);
    e.sdkBaseMod="test.mod";e.sdkBase=150;e.live=150;assert(statState(e)==StatState::ExternalEvidence);
    assert(ownershipPrefix(e).empty());
    assert(conflictNotice(e).find("test.mod")!=std::string::npos);
    e.staged=200;assert(statState(e)==StatState::Pending);
    e.blocked=200;assert(statState(e)==StatState::Conflict);assert(ownershipPrefix(e)=="[!] ");
    e.staged.reset();e.blocked.reset();e.requested=200;e.live=200;
    assert(statState(e)==StatState::HfeMatch&&externalEvidence(e)&&*e.stock==80);
    assert(ownershipPrefix(e).empty());
    e.live=175;assert(statState(e)==StatState::Conflict);
    e.resetPending=true;assert(statState(e)==StatState::ResetPending);
    e.resetPending=false;e.requested.reset();assert(statState(e)==StatState::ExternalEvidence);
    e.stock.reset();assert(evidenceText(e).find("Stock unknown")!=std::string::npos);
    e.sdkBaseMod.clear();e.externalFile=150;e.fileSource="session changes.json";e.live=80;
    assert(statState(e)==StatState::ExternalEvidence);
    assert(conflictNotice(e).find("may not be effective live")!=std::string::npos);
    assert(ownershipPrefix(e).empty());
    e.externalFile.reset();assert(statState(e)==StatState::Unattributed);assert(ownershipPrefix(e)=="[?] ");
    e.sdkBase=80;assert(statState(e)==StatState::Unknown);
    e.requested=.1;e.live=double(float(.1));e.float32=true;assert(statState(e)==StatState::HfeMatch);
}
