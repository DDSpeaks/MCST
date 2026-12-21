#pragma once
#include "OpenPerformancePolicy.h"
#include <sstream>
namespace mcst {
inline bool ParseOrderStops(const std::wstring& data,unsigned long pid,PerformanceRows& result){
    result.clear();
    std::wistringstream in(data);
    std::wstring line;
    if(!std::getline(in,line) || line!=L"ORDERS198 "+std::to_wstring(pid)+L" 25000")return false;
    PerformanceRows rows;
    int previous=-1;
    while(std::getline(in,line)){
        if(line==L"END"){
            if(in.peek()!=std::char_traits<wchar_t>::eof())return false;
            result.swap(rows);return true;
        }
        std::wistringstream fields(line+L"\t#");
        std::wstring index;
        if(!std::getline(fields,index,L'\t') || index.empty() || index.size()>5 ||
           index.find_first_not_of(L"0123456789")!=std::wstring::npos)return false;
        int n=std::stoi(index);
        if(n<=previous || n>=25000)return false;
        previous=n;
        std::vector<std::wstring> row(32);row[7]=L"Stop";
        for(unsigned j:{2u,3u,8u,9u,10u,11u,12u,13u,17u,18u,19u,20u})
            if(!std::getline(fields,row[j],L'\t'))return false;
        if(!std::getline(fields,index) || index!=L"#")return false;
        rows.push_back(std::move(row));
    }
    return false;
}
// Legacy V197 offline replay only.
inline PerformanceRows ParseStopSample(const std::wstring& data, unsigned long pid) {
    std::wistringstream in(data);
    std::wstring line;
    if (!std::getline(in,line) || line!=L"MCST instrument research 1.22.51") return {};
    if (!std::getline(in,line) || line!=L"PID="+std::to_wstring(pid)+L" module_timestamp=1795377623 module_size=3354624") return {};
    while(std::getline(in,line) && line.find(L"TYPE ")!=0) {}
    if(line.find(L"TYPE .?AVCStrategyOrdersPage@ATOnPTracker@@ identities=")!=0 ||
       !std::getline(in,line) || line.find(L"PAGE candidate tab_offset=0x60 ")!=0 ||
       !std::getline(in,line) || line.find(L"GRID candidate page_offset=0x118 ")!=0 ||
       !std::getline(in,line) || line!=L"capacity=25000") return {};
    PerformanceRows rows(24,std::vector<std::wstring>(32));
    for(size_t i=0;i<24;++i) for(size_t j=0;j<32;++j) {
        const auto prefix=L"CELL\t"+std::to_wstring(i)+L"\t"+std::to_wstring(j)+L"\t";
        if(!std::getline(in,line) || line.find(prefix)!=0) return {};
        rows[i][j]=line.substr(prefix.size());
    }
    if(!std::getline(in,line) || line.find(L"TYPE ")!=0) return {};
    return rows;
}
inline bool BridgeEstimateState(const std::wstring& state) {
    const auto token=PerformanceToken(state);
    return token==L"sent" || token==L"working" || token==L"accepted" || token==L"submitted" || token==L"partiallyfilled";
}
inline void ShowStopSample(PositionPerformance& p,const PerformanceRows& rows) {
    if(p.stopKnown || !p.direction || p.quantity<=0 || p.stopStatus==L"Duplicate position key; result withheld") return;
    std::map<std::wstring,std::vector<std::wstring>> candidates;
    std::set<std::wstring> closed;
    bool conflict=false;
    for(const auto& r:rows) {
        if(r.size()!=32 || std::make_tuple(r[17],r[18],r[3])!=p.key) continue;
        const auto state=PerformanceToken(r[12]);
        if(state==L"saved") continue;
        if(state==L"rejected" || state==L"cancelled" || state==L"canceled" || state==L"filled" || state==L"expired") {
            closed.insert(r[19]); continue;
        }
        if(!ClosingAction(p.direction,r[8]) || PerformanceToken(r[7])!=L"stop") continue;
        long double qty=0,filled=0,left=0,price=0;
        if(!BridgeEstimateState(state) ||
           r[19].empty() || r[19]==L"0" || !r[2].empty() || (!r[20].empty() && r[20]!=L"0") ||
           !PerformanceNumber(r[9],qty) || !PerformanceNumber(r[10],filled) || filled<0 ||
           !PerformanceNumber(r[11],left) || left!=p.quantity || qty!=left+filled ||
           !PerformanceNumber(r[13],price) || price<=0) { conflict=true; continue; }
        auto inserted=candidates.emplace(r[19],r);
        if(!inserted.second && inserted.first->second!=r) conflict=true;
    }
    if(conflict || candidates.size()>1 || (!candidates.empty() && closed.count(candidates.begin()->first))) {
        p.stopStatus=L"WARNING: ambiguous Bridge stops"; return;
    }
    if(candidates.empty()) return;
    const auto& r=candidates.begin()->second;
    p.bridgeStopCandidate=true;
    p.stopPriceText=r[13];
    p.stopSource=L"Bridge sample";
    p.stopStatus=L"WARNING: "+r[12]+L" unverified | Bridge #"+r[19];
}

// Estimate on a derived report view (display and stored estimated P/L), never mutate the broker snapshot.
inline void EstimateBridgeStops(OpenPerformanceData& view,const InstrumentTermsMap& terms) {
    for(auto& p:view.positions){
        if(p.stopSource!=L"Bridge sample" || p.stopKnown || !p.currentKnown || p.currency!=view.series.currency ||
           !p.bridgeStopCandidate || !p.direction || p.quantity<=0)continue;
        long double price=0;
        if(!PerformanceNumber(p.stopPriceText,price) || price<=0)continue;
        wchar_t hint=0;
        if(p.stopPriceText.find(L',')!=std::wstring::npos)hint=L',';
        else if(p.stopPriceText.find(L'.')!=std::wstring::npos)hint=L'.';
        EntryDecimal entry;std::wstring currency;
        if(!EntryPriceNumber(p.entryText,currency,entry,hint))continue;
        long double average=static_cast<long double>(entry.magnitude)/entry.scale;
        auto found=terms.find(p.key);
        const bool assumed=found==terms.end();
        InstrumentTerms spec;
        if(assumed){
            if(std::get<0>(p.key)!=L"TradeStation" || p.currency!=L"USD" || p.instrument.empty() ||
                p.instrument.size()>5 || p.instrument.find_first_not_of(L"ABCDEFGHIJKLMNOPQRSTUVWXYZ")!=std::wstring::npos)continue;
            spec=InstrumentTerms(L"USD",1);
        }else spec=found->second;
        if(!currency.empty() && currency!=spec.currency && !(currency==L"$" && spec.currency==L"USD"))continue;
        auto fx=InstrumentConversionFactor(spec,p.currency);
        if(fx<=0 || spec.pointValue<=0 || !PerformanceCents(p.direction*(price-average)*p.quantity*spec.pointValue*fx,p.stop))continue;
        p.stopKnown=true;
        p.stopStatus=(assumed?L"Est. USD x1 assumed | ":L"Est. | ")+p.stopStatus;
        if(view.stop.missing) --view.stop.missing;
        view.stop.Add(p.stop);
    }
}
}
