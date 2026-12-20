#pragma once
#include "TradingPerformancePolicy.h"
#include "HistoryTradeContext.h"
#include <algorithm>
#include <map>
#include <tuple>

namespace mcst {
struct MonthlyChartSeries {
    std::wstring profile,account,currency;
    bool operator<(const MonthlyChartSeries& b)const{return std::tie(profile,account,currency)<std::tie(b.profile,b.account,b.currency);}
    bool operator==(const MonthlyChartSeries& b)const{return profile==b.profile&&account==b.account&&currency==b.currency;}
};
struct MonthlyChartEvent {
    std::vector<std::wstring> row; // profile, account, ISO day, timestamp, instrument, side, quantity, price, reported P/L
    std::wstring currency;
    std::int64_t cents=0;
    bool parsed=false;
    HistoryTradeDetails trade;
};
struct MonthlyChartData {
    std::wstring from,to,error;
    std::vector<std::wstring> months;
    std::vector<MonthlyChartSeries> series;
    std::vector<MonthlyChartEvent> events;
};
inline bool ChartIsoDate(const std::wstring& s){
    if(s.size()!=10||s[4]!=L'-'||s[7]!=L'-')return false;
    for(std::size_t i=0;i<s.size();++i)if(i!=4&&i!=7&&(s[i]<L'0'||s[i]>L'9'))return false;
    int y=std::stoi(s.substr(0,4)),m=std::stoi(s.substr(5,2)),d=std::stoi(s.substr(8,2));
    if(!y||m<1||m>12)return false;
    const int days[]={31,28,31,30,31,30,31,31,30,31,30,31};
    const int limit=days[m-1]+(m==2&&y%4==0&&(y%100!=0||y%400==0)?1:0);
    return d>=1&&d<=limit;
}
inline MonthlyChartData BuildMonthlyChart(const std::vector<std::vector<std::wstring>>& rows,
    const std::wstring& from,const std::wstring& to,const std::wstring& account,const std::wstring& profile,
    const std::vector<std::vector<std::wstring>>& contextRows = {}){
    MonthlyChartData out;out.from=from;out.to=to;
    if(!ChartIsoDate(from)||!ChartIsoDate(to)||from>to){out.error=L"Use valid YYYY-MM-DD dates, From <= To.";return out;}
    int year=std::stoi(from.substr(0,4)),month=std::stoi(from.substr(5,2));
    for(;;){
        auto value=std::to_wstring(year);value=std::wstring(4-value.size(),L'0')+value+L"-"+(month<10?L"0":L"")+std::to_wstring(month);
        if(value>to.substr(0,7))break;
        if(out.months.size()==240){out.months.clear();out.error=L"Choose at most 240 months for the chart. The text report remains available.";return out;}
        out.months.push_back(value);if(value==to.substr(0,7))break;
        if(++month>12){month=1;++year;}
    }
    const auto tradeDetails = ResolveHistoryTradeDetails(contextRows.empty() ? rows : contextRows);
    std::map<MonthlyChartSeries,bool> known;
    std::map<std::pair<std::wstring,std::wstring>,bool> accounts;
    for(const auto& row:rows){
        if(row.size()<9||!ChartIsoDate(row[2])||row[2]<from||row[2]>to||(!account.empty()&&row[1]!=account)||(!profile.empty()&&row[0]!=profile))continue;
        MonthlyChartEvent e;e.row=row;e.parsed=ParseReportedMoney(row[8],e.currency,e.cents);
        const std::vector<std::wstring> identity(row.begin(), row.begin()+9);
        const auto detail = tradeDetails.find(identity);
        if (detail != tradeDetails.end()) e.trade = detail->second;
        const auto key=std::make_pair(row[0],row[1]);accounts.emplace(key,false);
        if(e.parsed){known[{row[0],row[1],e.currency}]=true;accounts[key]=true;}
        out.events.push_back(std::move(e));
    }
    for(const auto& item:accounts)if(!item.second)known[{item.first.first,item.first.second,L""}]=true;
    for(const auto& item:known)out.series.push_back(item.first);
    if(out.series.empty())out.error=L"No stored History rows in this range/account/profile. Missing data is not zero P/L.";
    return out;
}
struct MonthlyChartBucket {
    std::wstring month;
    std::int64_t cents=0;
    std::size_t counted=0,excluded=0,otherCurrency=0;
    bool overflow=false;
    bool HasValue()const{return counted>0&&!overflow;}
    bool Partial()const{return excluded>0;}
};
inline std::vector<MonthlyChartBucket> MonthlyChartBuckets(const MonthlyChartData& data,const MonthlyChartSeries& series){
    std::vector<MonthlyChartBucket> out;std::map<std::wstring,std::size_t> indices;
    for(const auto& month:data.months){indices[month]=out.size();MonthlyChartBucket bucket;bucket.month=month;out.push_back(bucket);}
    for(const auto& e:data.events){
        if(e.row[0]!=series.profile||e.row[1]!=series.account)continue;
        auto i=indices.find(e.row[2].substr(0,7));if(i==indices.end())continue;
        auto& bucket=out[i->second];
        if(!e.parsed){if(HistoryZero(e.row[8])) ++bucket.counted; else ++bucket.excluded;continue;}
        if(e.currency!=series.currency){++bucket.otherCurrency;continue;}
        ++bucket.counted;if(!bucket.overflow&&!AddReportedMoney(bucket.cents,e.cents))bucket.overflow=true;
    }
    return out;
}
struct MonthlyChartBar {
    std::size_t index=0;
    int left=0,right=0,top=0,bottom=0,hitLeft=0,hitRight=0,hitTop=0,hitBottom=0;
};
struct MonthlyChartLayout {
    int left=142,right=0,top=58,bottom=0,zero=0;
    std::int64_t minimum=0,maximum=0;
    std::vector<MonthlyChartBar> bars;
};
inline MonthlyChartLayout LayoutMonthlyChart(const std::vector<MonthlyChartBucket>& buckets,std::size_t start,std::size_t count,int width,int height){
    MonthlyChartLayout out;out.right=width-18;out.bottom=height-62;
    if(width<240||height<160||start>=buckets.size()||count==0)return out;
    const auto end=(std::min)(buckets.size(),start+count);
    for(std::size_t i=0;i<buckets.size();++i)if(buckets[i].HasValue()){out.minimum=(std::min)(out.minimum,buckets[i].cents);out.maximum=(std::max)(out.maximum,buckets[i].cents);}
    if(out.minimum==out.maximum)out.maximum=100;
    const long double lo=static_cast<long double>(out.minimum),hi=static_cast<long double>(out.maximum);
    const auto y=[&](std::int64_t value){const auto p=out.top+(hi-static_cast<long double>(value))*(out.bottom-out.top)/(hi-lo);return (std::max)(out.top,(std::min)(out.bottom,static_cast<int>(p+0.5L)));};
    out.zero=y(0);
    const int n=static_cast<int>(end-start),plot=out.right-out.left;
    for(std::size_t i=start;i<end;++i){
        MonthlyChartBar bar;bar.index=i;const int column=static_cast<int>(i-start);
        bar.hitLeft=out.left+plot*column/n;bar.hitRight=out.left+plot*(column+1)/n;
        const int gap=(std::max)(3,(bar.hitRight-bar.hitLeft)/6);
        bar.left=bar.hitLeft+gap;bar.right=(std::max)(bar.left+2,bar.hitRight-gap);
        const int endY=buckets[i].HasValue()?y(buckets[i].cents):out.zero;
        bar.top=(std::min)(out.zero,endY);bar.bottom=(std::max)(out.zero,endY);
        if(bar.bottom-bar.top<3){bar.top=(std::max)(out.top,out.zero-3);bar.bottom=bar.top+3;}
        bar.hitTop=out.top;bar.hitBottom=out.bottom+24;out.bars.push_back(bar);
    }
    return out;
}
inline int HitMonthlyChart(const MonthlyChartLayout& layout,int x,int y){
    for(const auto& bar:layout.bars)if(x>=bar.hitLeft&&x<bar.hitRight&&y>=bar.hitTop&&y<bar.hitBottom)return static_cast<int>(bar.index);
    return -1;
}
inline std::vector<const MonthlyChartEvent*> MonthlyChartDrillRows(const MonthlyChartData& data,const MonthlyChartSeries& series,const std::wstring& month){
    std::vector<const MonthlyChartEvent*> out;
    for(const auto& e:data.events)if(e.row[0]==series.profile&&e.row[1]==series.account&&e.row[2].substr(0,7)==month)out.push_back(&e);
    return out;
}

// A month detail contains only non-zero amounts in the selected bar's currency.
// Keep the cached snapshot order so reconciliation uses exactly the bar's addition order.
struct MonthlyResultDetails {
    std::vector<const MonthlyChartEvent*> events;
    std::int64_t cents = 0;
    bool available = false;
    bool reconciled = false;
};
inline MonthlyResultDetails MonthlyContributingEvents(const MonthlyChartData& data,
    const MonthlyChartSeries& series, const MonthlyChartBucket& bucket) {
    MonthlyResultDetails out;
    out.available = bucket.HasValue();
    bool valid = true;
    for (const auto* event : MonthlyChartDrillRows(data, series, bucket.month)) {
        if (!event->parsed || event->currency != series.currency || event->cents == 0) {
            continue;
        }
        out.events.push_back(event);
        if (valid && !AddReportedMoney(out.cents, event->cents)) {
            valid = false;
        }
    }
    out.reconciled = out.available && valid && out.cents == bucket.cents;
    return out;
}
inline std::size_t MonthlyYearStart(const std::vector<MonthlyChartBucket>& buckets, std::size_t index) {
    if (buckets.empty()) return 0;
    index = (std::min)(index, buckets.size() - 1);
    const auto year = buckets[index].month.substr(0, 4);
    while (index > 0 && buckets[index - 1].month.substr(0, 4) == year) --index;
    return index;
}
inline std::size_t MonthlyYearCount(const std::vector<MonthlyChartBucket>& buckets, std::size_t start) {
    if (start >= buckets.size()) return 0;
    const auto year = buckets[start].month.substr(0, 4);
    std::size_t end = start;
    while (end < buckets.size() && buckets[end].month.substr(0, 4) == year) ++end;
    return end - start;
}
inline std::size_t PreviousMonthlyYear(const std::vector<MonthlyChartBucket>& buckets, std::size_t start) {
    return start == 0 ? 0 : MonthlyYearStart(buckets, start - 1);
}
inline std::size_t NextMonthlyYear(const std::vector<MonthlyChartBucket>& buckets, std::size_t start) {
    const auto next = start + MonthlyYearCount(buckets, start);
    return next < buckets.size() ? next : start;
}
inline std::wstring MonthlyYearCaption(const std::vector<MonthlyChartBucket>& buckets, std::size_t start) {
    return start < buckets.size() ? buckets[start].month.substr(0, 4) : L"";
}

}
