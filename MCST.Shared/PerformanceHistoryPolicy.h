#pragma once
#include "OpenPerformancePolicy.h"
#include "HistoryTradeContext.h"
#include <array>
#include <optional>
#include <algorithm>
#include <set>

namespace mcst {
// Stored samples are in the account's reporting currency. This is not a return
// series: open-position P/L is measured from entry, not rebased at period start.
struct HistoryPoint {
    std::wstring stamp;
    std::int64_t minute = 0;
    std::array<std::optional<std::int64_t>,5> value{};
    std::optional<std::int64_t> open;
    bool sample = false;
};
struct HistoryPeriod {
    std::wstring from, to; // exclusive end
    std::int64_t firstMinute = 0, endMinute = 0;
    std::vector<HistoryPoint> points;
    std::optional<std::int64_t> maximumDrawdown;
    std::size_t fxMissingSamples=0, approximateSamples=0;
    std::size_t sampleCount=0, closedCount=0, excluded=0, foreignClosed=0, dateOnly=0, snapshotFallback=0;
    bool overflow=false;
    std::set<std::wstring> foreignCurrencies;
    std::wstring lastSample;
};
// History uses a normalized day and the original broker timestamp (DD/MM/YYYY,
// MM/DD/YYYY or ISO). Do not reinterpret the date or infer a missing time.
inline std::wstring HistoryEventStamp(const std::wstring& day,const std::wstring& original,bool& dateOnly) {
    const auto timestamp=HistoryClockTimestamp(day,original);
    if(!timestamp.empty()) {
        std::int64_t minute=0;
        if(PerformanceMinute(timestamp,minute)){dateOnly=false;return timestamp;}
    }
    dateOnly=true;return day+L" 23:59";
}
inline bool HistoryMillisecond(const std::wstring& stamp,std::int64_t& coordinate) {
    std::int64_t minute=0;if(!PerformanceMinute(stamp,minute))return false;
    int second=0,millisecond=0;
    if(stamp.size()>16) {
        const auto full=HistoryClockTimestamp(stamp.substr(0,10),stamp);
        if(full.empty())return false;
        second=std::stoi(full.substr(17,2));millisecond=std::stoi(full.substr(20,3));
    }
    coordinate=minute*60000+second*1000+millisecond;return true;
}
inline HistoryPeriod BuildPerformanceHistory(const PerformanceRows& samples, const PerformanceRows& closed,
    const PerformanceSeries& scope, const std::wstring& from, const std::wstring& to, bool /*annual*/)
{
    HistoryPeriod out;out.from=from;out.to=to;
    if(scope.currency.empty()||!PerformanceMinute(from+L" 00:00",out.firstMinute)||
       !PerformanceMinute(to+L" 00:00",out.endMinute)||out.endMinute<=out.firstMinute)return out;
    bool nativeEvidence=false;
    struct Event {std::wstring stamp;PerformanceAmount closed;const std::vector<std::wstring>* sample=nullptr;};
    std::map<std::int64_t,Event> timeline;
    const auto parse=[&](const std::wstring& s)->std::optional<std::int64_t>{
        std::wstring currency;std::int64_t cents=0;
        if(s.empty()||!ParseReportedMoney(s+L" "+scope.currency,currency,cents)||currency!=scope.currency)return {};
        return cents;
    };
    for(const auto& row:closed) {
        if(row.size()<9||row[0]!=scope.profile||row[1]!=scope.account||row[2]<from||row[2]>=to)continue;
        std::wstring currency;std::int64_t cents=0;
        if(!ParseReportedMoney(row[8],currency,cents)) {
            if(!HistoryZero(row[8])){++out.excluded;continue;}
        }else if(currency!=scope.currency){if(cents!=0){++out.foreignClosed;out.foreignCurrencies.insert(currency);}continue;}
        else nativeEvidence=true;
        bool dateOnly=false;const auto stamp=HistoryEventStamp(row[2],row[3],dateOnly);std::int64_t minute=0;
        if(!HistoryMillisecond(stamp,minute)){++out.excluded;continue;}
        if(dateOnly)++out.dateOnly;
        auto& e=timeline[minute];e.stamp=stamp;e.closed.Add(cents);++out.closedCount;

    }
    for(const auto& row:samples) {
        if(row.size()<4)continue;
        std::int64_t minute=0;
        if(!HistoryMillisecond(row[0],minute)||minute<out.firstMinute*60000||minute>=out.endMinute*60000)continue;
        auto& e=timeline[minute];e.stamp=row[0];e.sample=&row;
    }
    // If nonzero closed P/L is foreign and no event explicitly establishes
    // the selected native currency, do not manufacture a zero from bare zero
    // rows or old samples. Explicit native zero amounts remain valid partial
    // subtotals, never converted full-account results.
    const bool foreignOnly=out.foreignClosed&&!nativeEvidence;
    PerformanceAmount cumulative;std::optional<std::int64_t> peak;
    for(const auto& item:timeline) {
        const auto& e=item.second;HistoryPoint p;p.minute=item.first/60000;p.stamp=e.stamp;
        if(e.closed.count){cumulative.count+=e.closed.count;if(e.closed.overflow||!AddReportedMoney(cumulative.cents,e.closed.cents))cumulative.overflow=true;}
        if(!foreignOnly&&cumulative.Available())p.value[0]=cumulative.cents;
        // A reported-event series starts at zero before its first event. This
        // is the known reported subtotal, not proof of complete broker history.
        else if(!foreignOnly&&out.closedCount && !cumulative.overflow) p.value[0]=0;
        if(e.sample) {
            p.sample=true;++out.sampleCount;
            if(e.sample->size()>4&&(*e.sample)[4].find(L"FX_MISSING")!=std::wstring::npos)++out.fxMissingSamples;
            if(e.sample->size()>4&&(*e.sample)[4].find(L"TIME_APPROX")!=std::wstring::npos)++out.approximateSamples;
            out.lastSample=p.stamp;p.open=parse((*e.sample)[1]);
            // Legacy MTD samples can establish an explicit zero before the first
            // reported event. Never use a nonzero MTD value as an annual total.
            if(!foreignOnly&&!p.value[0]&&!cumulative.overflow&&!out.excluded) {
                const auto saved=parse((*e.sample)[3]);
                if(saved && p.stamp.substr(0,7)==from.substr(0,7) && (out.closedCount==0||*saved==0)) {
                    p.value[0]=saved;++out.snapshotFallback;
                }
            }
            if(p.value[0]) {
                const std::optional<std::int64_t> extra[]={p.open,parse((*e.sample)[2])};
                for(int i=0;i<2;++i)if(extra[i]){auto total=*p.value[0];if(AddReportedMoney(total,*extra[i]))p.value[i+1]=total;}
            }
        }
        if(p.value[1]) {
            if(!peak||*p.value[1]>*peak)peak=p.value[1];
            p.value[3]=peak;
            auto decline=*p.value[1];if(*peak!=INT64_MIN&&AddReportedMoney(decline,-*peak)) {
                p.value[4]=decline;if(!out.maximumDrawdown||decline<*out.maximumDrawdown)out.maximumDrawdown=decline;
            }
        }
        out.points.push_back(std::move(p));
    }
    out.overflow=cumulative.overflow;return out;
}
inline bool HistoryPeriodEnded(const HistoryPeriod& period,const std::wstring& today) {
    return today.size()>=10 && !period.to.empty() && period.to<=today.substr(0,10);
}
inline std::optional<std::int64_t> HistorySummaryValue(const HistoryPeriod& period,int curve,const std::wstring& today) {
    if(period.points.empty())return {};
    if(HistoryPeriodEnded(period,today)&&(curve!=0||!period.closedCount))return {};
    if(curve<0 || curve>=5)return {};
    if(curve==0) return period.points.back().value[0];
    // Do not mix the last closed event with an older open observation.
    // A missing value on the newest sample remains missing.
    for(auto it=period.points.rbegin();it!=period.points.rend();++it)
        if(it->sample)return it->value[curve];
    return {};
}
inline std::optional<std::int64_t> HistorySummaryOpen(const HistoryPeriod& period,const std::wstring& today) {
    if(HistoryPeriodEnded(period,today))return {};
    for(auto it=period.points.rbegin();it!=period.points.rend();++it)
        if(it->sample)return it->open;
    return {};
}
struct HistoryAxis {long double lo=0,hi=100,step=25;};
inline HistoryAxis HistoryNiceAxis(long double lo,long double hi) {
    lo=(std::min)(lo,0.0L);hi=(std::max)(hi,0.0L);
    if(hi==lo)hi=100;
    const auto raw=(hi-lo)/5;
    const auto base=std::pow(10.0L,std::floor(std::log10(raw)));
    const auto fraction=raw/base;
    const auto step=(fraction<=1?1:fraction<=2?2:fraction<=5?5:10)*base;
    const auto roundedStep=(std::max)(1.0L,step);
    return {std::floor(lo/roundedStep)*roundedStep,std::ceil(hi/roundedStep)*roundedStep,roundedStep};
}
struct HistoryBox { int x=0,y=0,w=0,h=0; int Right() const { return x+w; } int Bottom() const { return y+h; } };
struct HistoryLayout {
    int width=0, height=0, headerHeight=0;
    bool sideBySide=false;
    HistoryBox broker,account,year,month,refresh,peak,drawdown,print,exportCsv,help;
    std::array<HistoryBox,6> cards{}, captions{};
    HistoryBox annual,monthly,summary,legend;
};
inline HistoryLayout MakeHistoryLayout(int width, int viewportHeight) {
    HistoryLayout l; l.width=(std::max)(360,width);
    const int w=l.width, pad=16, gap=10;
    l.sideBySide=w>=1100;
    l.help={w-pad-62,8,62,28}; l.exportCsv={l.help.x-108,8,100,28}; l.print={l.exportCsv.x-108,8,100,28};
    const int optionsWidth=160;
    if (w>=820) {
        const int right=w-pad-optionsWidth, refreshX=right-96, monthX=refreshX-142, yearX=monthX-90;
        const int accountWidth=(yearX-pad-20)*55/100, brokerWidth=yearX-pad-accountWidth-20;
        l.broker={pad,62,brokerWidth,28}; l.account={pad+brokerWidth+10,62,accountWidth,28};
        l.year={yearX,62,80,28};l.month={monthX,62,132,28};l.refresh={refreshX,62,86,28};
        l.peak={right+4,42,optionsWidth-4,24}; l.drawdown={right+4,66,optionsWidth-4,24};
    } else {
        const int available=w-2*pad-10;
        l.broker={pad,62,available*45/100,28};l.account={l.broker.Right()+10,62,available-l.broker.w,28};
        l.year={pad,120,70,28};l.month={pad+80,120,120,28};l.refresh={pad+210,120,82,28};
        // On very small/high-DPI viewports, controls use one additional row.
        const bool extra=w<500;
        l.peak={extra?pad:w-pad-optionsWidth,extra?154:100,optionsWidth,24};
        l.drawdown={l.peak.x,l.peak.y+24,optionsWidth,24};
    }
    const int firstCard=(std::max)(l.refresh.Bottom(),l.drawdown.Bottom())+12;
    const int columns=l.sideBySide?6:3, cardWidth=(w-2*pad-(columns-1)*gap)/columns;
    for (int i=0;i<6;++i) {
        const int x=pad+(i%columns)*(cardWidth+gap), y=firstCard+(i/columns)*100;
        l.cards[i]={x,y,cardWidth,72}; l.captions[i]={x,y+74,cardWidth,22};
    }
    l.headerHeight=l.captions.back().Bottom()+8;
    const int chartWidth=l.sideBySide?w-2*pad-320-gap:w-2*pad;
    const int targetHeight=l.sideBySide?(std::max)(l.headerHeight+590,viewportHeight):l.headerHeight+1050;
    const int chartHeight=l.sideBySide?(targetHeight-l.headerHeight-54)/2:260;
    l.annual={pad,l.headerHeight+10,chartWidth,chartHeight};
    l.monthly={pad,l.annual.Bottom()+12,chartWidth,chartHeight};
    if (l.sideBySide) {
        l.summary={l.annual.Right()+gap,l.annual.y,320,370};
        l.legend={l.summary.x,l.summary.Bottom()+12,320,(std::max)(240,l.monthly.Bottom()-l.summary.Bottom()-12)};
    } else {
        l.summary={pad,l.monthly.Bottom()+12,chartWidth,370};
        l.legend={pad,l.summary.Bottom()+12,chartWidth,205};
    }
    l.height=(std::max)(viewportHeight,(std::max)(l.monthly.Bottom(),l.legend.Bottom())+32);
    return l;
}
}
