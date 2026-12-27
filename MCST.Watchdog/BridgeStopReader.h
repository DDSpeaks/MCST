#pragma once
#include "../MCST.Shared/BridgeStopSample.h"
#include "../MCST.TrackerBridge/MCBridgeClient.h"
#include <atomic>
#include <mutex>
// Dedicated exact-profile read on entry, Refresh and once per minute while displayed.
inline void ReadStopSample(const TrackerStatusSnapshot& s,TrackerBridgeSection& orders,unsigned long timeout) {
    orders.stopSample.clear();orders.stopSampleTick=0;
    static std::mutex guardSample;
    std::lock_guard<std::mutex> hold(guardSample);
    static mcst::PerformanceRows sample, keys;
    static unsigned long pid=0;
    static int version=0;static std::uint32_t imageTimestamp=0;
    static ULONGLONG captured=0,lastAttempt=0;
    const bool exactLegacy=(s.bridgeVersion==198||(s.bridgeVersion==210&&s.trackerCompatibilityMode==L"validated_current"))&&s.atonpTrackerPeTimestamp==1795377623&&s.atonpTrackerImageSize==3354624;
    const bool exactMapped=s.bridgeVersion==210&&s.atonpTrackerPeTimestamp==0x6B2D7A2C&&s.atonpTrackerImageSize==3371008&&s.trackerCompatibilityMode==L"mapped_verified_current";
    if(!s.openPositions.ok || !s.trackerFound || !s.trackerSameProcess || !s.trackerCompatibilityMatched ||
       !s.processId || (!exactLegacy&&!exactMapped) || s.openPositions.rows.empty()) {
        sample.clear();return;
    }
    mcst::PerformanceRows current;
    for(const auto& row:s.openPositions.rows) {
        if(row.size()<8){sample.clear();return;}
        current.emplace_back(row.begin(),row.begin()+6);
    }
    if(pid!=s.processId || version!=s.bridgeVersion || imageTimestamp!=s.atonpTrackerPeTimestamp || keys!=current || GetTickCount64()-captured>=90000) sample.clear();
    if(requestStopSample.exchange(false) || (openPanelActive.load() && GetTickCount64()-lastAttempt>=60000)) {
        lastAttempt=GetTickCount64();
        sample.clear();
        MCBridgeClient bridge;
        std::wstring diag;
        mcbridge::Status status{};
        std::string raw;
        if(!bridge.ConnectToProcess(timeout,s.processId,diag) ||
           !bridge.Request(mcbridge::Command::ReadOrderStops,{},status,raw,diag) ||
           status!=mcbridge::Status::Ok || raw.empty() || raw.size()>2097152) return;
        const int length=static_cast<int>(raw.size());
        std::wstring decoded(raw.size(),L' ');
        const int n=MultiByteToWideChar(CP_UTF8,MB_ERR_INVALID_CHARS,raw.data(),length,decoded.data(),length);
        if(n<=0) return;
        decoded.resize(static_cast<size_t>(n));
        if(decoded.front()==0xfeff) decoded.erase(0,1);
        keys=current;pid=s.processId;version=s.bridgeVersion;imageTimestamp=s.atonpTrackerPeTimestamp;captured=GetTickCount64();
        if(!mcst::ParseOrderStops(decoded,pid,sample)) return;
    }
    orders.stopSample=sample;orders.stopSampleTick=captured;
}
