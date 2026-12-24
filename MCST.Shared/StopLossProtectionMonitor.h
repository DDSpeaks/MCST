#pragma once
#include "OpenPerformancePolicy.h"
namespace mcst {
struct StopProtectionObservation {
    std::wstring status=L"Unknown", detail;
    long double candidateQuantity=0;
};
// Tracker Orders does not expose broker residency, environment, exchange or filter completeness.
// This is evidence only: never promote a visible candidate to confirmed broker protection.
inline StopProtectionObservation ObserveStopProtection(const PositionPerformance& p,
    const PerformanceRows& orders, bool fresh) {
    StopProtectionObservation out;
    if (!fresh || p.stale || !p.direction || p.quantity<=0) {
        out.detail=L"Position or Orders evidence unavailable/stale"; return out;
    }
    std::map<std::wstring,std::vector<std::wstring>> seen;
    std::set<std::wstring> groups;
    bool pending=false, limit=false, ambiguous=false, wrong=false;
    for (const auto& r:orders) {
        if(r.size()!=10 || std::make_tuple(r[0],r[1],r[2])!=p.key) continue;
        const auto category=PerformanceToken(r[4]), state=PerformanceToken(r[5]);
        if(category!=L"stop" && category!=L"stoploss" && category!=L"stopmarket" && category!=L"stoplimit") continue;
        if(state==L"rejected" || state==L"cancelled" || state==L"canceled" || state==L"filled" || state==L"expired") continue;
        if(!ClosingAction(p.direction,r[3])) {wrong=true;continue;}
        if(category==L"stoplimit") {limit=true;continue;}
        if(state!=L"working" && state!=L"partiallyfilled") {pending=true;continue;}
        long double qty=0; EntryDecimal price; std::wstring currency;
        if(r[8].empty() || !PerformanceNumber(r[6],qty) || qty<=0 || !EntryPriceNumber(r[7],currency,price) || !price.magnitude) {ambiguous=true;continue;}
        auto inserted=seen.emplace(r[8],r);
        if(!inserted.second) {if(inserted.first->second!=r) ambiguous=true;continue;}
        if(!r[9].empty() && r[9]!=L"0" && !groups.insert(r[9]).second) {ambiguous=true;continue;}
        out.candidateQuantity+=qty;
    }
    if(ambiguous) {out.candidateQuantity=0;out.detail=L"Conflicting or incomplete stop evidence";}
    else if(wrong) out.detail=L"Non-closing stop visible; intent not confirmed";
    else if(out.candidateQuantity>p.quantity) out.detail=L"Candidate quantity exceeds position";
    else if(out.candidateQuantity>=p.quantity) out.detail=L"Full visible candidate quantity";
    else if(out.candidateQuantity>0) out.detail=L"Partial visible candidate quantity";
    else if(pending) {out.status=L"Pending / unverified";out.detail=L"No working candidate; submitted/received is not confirmation";}
    else out.detail=L"No working closing stop visible";
    if(limit) out.detail+=L"; stop-limit present";
    out.detail+=L"; broker residency and Orders filter scope unverified";
    return out;
}
}
