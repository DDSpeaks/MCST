#define NOMINMAX
#include "TradingPerformance.h"
#include "../MCST.TrackerBridge/MCBridgeClient.h"
#include "../MCST.Shared/ReportingCurrencyPolicy.h"
#include "../MCST.Shared/BridgeStopSample.h"
#include "AppConfig.h"
#include "TrackerDateParser.h"
#include <filesystem>
#include <mutex>
#include <map>
#include <sstream>
#include <iomanip>
#include <stdexcept>
#include <cwchar>
#include <cmath>
#include <algorithm>
#include <fstream>
#include <tuple>
#include <chrono>
#include <thread>
#include <condition_variable>
#include "../MCST.Shared/EcbFxPolicy.h"
#include "EcbHttp.h"
#include <commdlg.h>
#include <shellapi.h>
#include "../MCST.Shared/PerformancePrintPolicy.h"
#include "../MCST.Shared/PerformanceHistoryPolicy.h"
#include <commctrl.h>
#include <array>
#include <locale>
#include "../MCST.Shared/OpenPerformancePolicy.h"
#include "../MCST.Shared/StopLossProtectionMonitor.h"
#include "../MCST.Shared/StopResearchPolicy.h"
#include "../MCST.Shared/OpenPositionContinuity.h"
#include "../MCST.Shared/StrategyStopLogPolicy.h"
#include "../MCST.Shared/TradingPerformancePolicy.h"
#include "../MCST.Shared/MonthlyChartPolicy.h"
#include "../MCST.Shared/EntryValuePolicy.h"
#include "../MCST.Shared/MonthlyRowsLayoutPolicy.h"
namespace {
std::mutex guard;
// Changed only under guard, including failed writes that might have partially succeeded.
std::uint64_t historyStorageRevision=0;
HBRUSH monthlyLabelBackground = nullptr;
std::wstring status=L"Waiting for first fresh Tracker snapshot";
struct sqlite3; struct sqlite3_stmt;
struct DB {
 HMODULE dll=nullptr; sqlite3* db=nullptr;
 int (__cdecl *open)(const void*,sqlite3**)=nullptr;
 int (__cdecl *close)(sqlite3*)=nullptr;
 int (__cdecl *exec)(sqlite3*,const char*,int(*)(void*,int,char**,char**),void*,char**)=nullptr;
 int (__cdecl *prepare)(sqlite3*,const char*,int,sqlite3_stmt**,const char**)=nullptr;
 int (__cdecl *bind)(sqlite3_stmt*,int,const void*,int,void(*)(void*))=nullptr;
 int (__cdecl *step)(sqlite3_stmt*)=nullptr;
 int (__cdecl *finalize)(sqlite3_stmt*)=nullptr;
 const void* (__cdecl *column)(sqlite3_stmt*,int)=nullptr;
 template<class T> void load(T& p,const char* n){p=reinterpret_cast<T>(GetProcAddress(dll,n));if(!p)throw std::runtime_error(n);}
 explicit DB(bool fxOnly=false){try{dll=LoadLibraryExW(L"winsqlite3.dll",nullptr,LOAD_LIBRARY_SEARCH_SYSTEM32);if(!dll)throw std::runtime_error("Windows SQLite unavailable");
 load(open,"sqlite3_open16");load(close,"sqlite3_close");load(exec,"sqlite3_exec");load(prepare,"sqlite3_prepare_v2");load(bind,"sqlite3_bind_text16");load(step,"sqlite3_step");load(finalize,"sqlite3_finalize");load(column,"sqlite3_column_text16");
 auto dir=std::filesystem::path(GetApplicationDirectory())/L"TradingData";std::filesystem::create_directories(dir);if(open((dir/(fxOnly?L"EcbReferenceRates.db":L"TradingPerformance.db")).c_str(),&db))throw std::runtime_error("Database open failed");
 if(fxOnly){sql("PRAGMA busy_timeout=1000");return;}
 sql("CREATE TABLE IF NOT EXISTS monthly(profile TEXT, account TEXT, month TEXT, captured TEXT, balance TEXT, equity TEXT, raw TEXT, PRIMARY KEY(profile,account,month)); CREATE TABLE IF NOT EXISTS history(profile TEXT,account TEXT,day TEXT,stamp TEXT,instrument TEXT,position TEXT,quantity TEXT,price TEXT,pl TEXT,occurrence TEXT,PRIMARY KEY(profile,account,stamp,instrument,position,quantity,price,pl,occurrence));");
 sql("CREATE TABLE IF NOT EXISTS performance_samples(profile TEXT,account TEXT,currency TEXT,stamp TEXT,open_pl TEXT,stop_pl TEXT,realized_pl TEXT,source_utc TEXT,PRIMARY KEY(profile,account,currency,stamp));");
 sql("CREATE TABLE IF NOT EXISTS performance_scope_catalog(profile TEXT,account TEXT,currency TEXT,PRIMARY KEY(profile,account,currency));");
 sql("CREATE INDEX IF NOT EXISTS history_day_stamp ON history(day,stamp);");
 sql("CREATE INDEX IF NOT EXISTS history_position_day ON history(profile,account,instrument,day);");
 sql("CREATE TABLE IF NOT EXISTS monthly_latest(profile TEXT,account TEXT,month TEXT,captured TEXT,balance TEXT,equity TEXT,raw TEXT,PRIMARY KEY(profile,account,month)); INSERT OR IGNORE INTO monthly_latest SELECT * FROM monthly;");
 }catch(...){cleanup();throw;}}
 void cleanup(){if(db&&close)close(db);if(dll)FreeLibrary(dll);}
 ~DB(){cleanup();}
 void sql(const char* s){if(exec(db,s,nullptr,nullptr,nullptr))throw std::runtime_error("SQLite statement failed");}
 void insert(const char* s,const std::vector<std::wstring>& vals){sqlite3_stmt* q=nullptr;if(prepare(db,s,-1,&q,nullptr))throw std::runtime_error("SQLite prepare failed");bool ok=true;for(size_t i=0;i<vals.size();++i)if(bind(q,int(i+1),vals[i].c_str(),-1,nullptr))ok=false;if(ok)ok=step(q)==101;finalize(q);if(!ok)throw std::runtime_error("SQLite insert failed");}
 std::vector<std::vector<std::wstring>> query(const char* s,int n,const std::vector<std::wstring>& values={}){sqlite3_stmt* q=nullptr;if(prepare(db,s,-1,&q,nullptr))throw std::runtime_error("SQLite query failed");for(std::size_t i=0;i<values.size();++i)if(bind(q,static_cast<int>(i+1),values[i].c_str(),-1,nullptr)){finalize(q);throw std::runtime_error("SQLite query parameter failed");}std::vector<std::vector<std::wstring>> rows;int rc;while((rc=step(q))==100){std::vector<std::wstring> r;for(int i=0;i<n;++i){auto p=static_cast<const wchar_t*>(column(q,i));r.emplace_back(p?p:L"");}rows.push_back(std::move(r));}finalize(q);if(rc!=101)throw std::runtime_error("SQLite read failed");return rows;}
};
std::wstring date(int y,int m,int d){wchar_t b[32];swprintf_s(b,L"%04d-%02d-%02d",y,m,d);return b;}
std::wstring raw(const std::vector<std::wstring>& r){std::wstring s;for(auto& c:r)s+=std::to_wstring(c.size())+L":"+c;return s;}
std::wstring now(){SYSTEMTIME t{};GetLocalTime(&t);wchar_t b[32];swprintf_s(b,L"%04d-%02d-%02d %02d:%02d:%02d",t.wYear,t.wMonth,t.wDay,t.wHour,t.wMinute,t.wSecond);return b;}
HWND window=nullptr;
std::wstring text(HWND h,int id){wchar_t b[256]{};GetDlgItemTextW(h,id,b,256);return b;}
void PrintClosedReport(HWND owner);
void PrintOpenReport(HWND owner);
// Read the actual owner-data cell, not a truncated ListView text buffer.
void ShowClippedPerformanceCell(HWND panel, const NMITEMACTIVATE& click, const std::wstring& value, bool always=false) {
    if (value.empty() || click.iItem < 0 || click.iSubItem < 0) return;
    HWND list = click.hdr.hwndFrom;
    const int width = ListView_GetColumnWidth(list, click.iSubItem);
    HDC dc = GetDC(list);
    if (!dc) return;
    HFONT font = reinterpret_cast<HFONT>(SendMessageW(list, WM_GETFONT, 0, 0));
    HGDIOBJ old = font ? SelectObject(dc, font) : nullptr;
    SIZE size{};
    const BOOL measured = GetTextExtentPoint32W(dc, value.c_str(), static_cast<int>(value.size()), &size);
    if (old) SelectObject(dc, old);
    ReleaseDC(list, dc);
    if (!always && measured && size.cx + 16 <= width && value.find_first_of(L"\r\n") == std::wstring::npos) return;
    wchar_t title[256]{};
    LVCOLUMNW column{}; column.mask = LVCF_TEXT; column.pszText = title; column.cchTextMax = 256;
    ListView_GetColumn(list, click.iSubItem, &column);
    POINT point = click.ptAction;
    MapWindowPoints(list, panel, &point, 1);
    ShowPerformanceCellDetail(panel, title[0] ? title : L"Cell details", value, point);
}
// Shared report typography: Closed Positions is the reference for all three tabs.
enum class ReportFontRole { Body, Heading, Number, Diagnostic };
HFONT CreateReportFont(int dpi, ReportFontRole role) {
    const int points=role==ReportFontRole::Number?17:role==ReportFontRole::Heading?11:10;
    const int weight=(role==ReportFontRole::Number||role==ReportFontRole::Heading)?FW_SEMIBOLD:FW_NORMAL;
    return CreateFontW(-MulDiv(points,dpi,72),0,0,0,weight,FALSE,FALSE,FALSE,
        DEFAULT_CHARSET,OUT_DEFAULT_PRECIS,CLIP_DEFAULT_PRECIS,CLEARTYPE_QUALITY,DEFAULT_PITCH,
        role==ReportFontRole::Diagnostic?L"Consolas":L"Segoe UI");
}
// Keep the same semibold amount font wherever it fits. The same compact
// semibold fallback is used by all three panels at narrow widths / high DPI.
HFONT ReportCardValueFont(HDC dc,const std::wstring& value,const RECT& bounds,HFONT normal,HFONT compact) {
    const auto previous=SelectObject(dc,normal);SIZE extent{};
    const bool fits=!GetTextExtentPoint32W(dc,value.c_str(),static_cast<int>(value.size()),&extent)||extent.cx<=bounds.right-bounds.left;
    SelectObject(dc,previous);
    return fits?normal:compact;
}
// Inclusive date selectors are converted to the policy's exclusive end date.
std::wstring HistoryNextDay(const std::wstring& day) {
    std::int64_t minute=0;
    if(day.size()!=10||!mcst::PerformanceMinute(day+L" 00:00",minute))return {};
    int y=std::stoi(day.substr(0,4)),m=std::stoi(day.substr(5,2)),d=std::stoi(day.substr(8,2));
    const int days[]={31,28,31,30,31,30,31,31,30,31,30,31};
    if(++d>days[m-1]+(m==2&&y%4==0&&(y%100!=0||y%400==0)?1:0)){d=1;if(++m>12){m=1;++y;}}
    return y<=9999?date(y,m,d):L"";
}
// Resolve a history selection exactly the same way in either tab, including
// initial launch and a removed account. Do not select a different currency
// within a still-available explicit scope.
mcst::PerformanceSeries ResolveHistoryScope(const std::vector<mcst::PerformanceSeries>& choices,const mcst::PerformanceSeries& preferred) {
    if(choices.empty())return {};
    if(std::find(choices.begin(),choices.end(),preferred)!=choices.end())return preferred;
    const auto account=std::find_if(choices.begin(),choices.end(),[&](const auto& c){return c.profile==preferred.profile&&c.account==preferred.account&&!c.currency.empty();});
    if(account!=choices.end())return *account;
    const auto broker=std::find_if(choices.begin(),choices.end(),[&](const auto& c){return c.profile==preferred.profile;});
    const auto& profile=broker==choices.end()?choices.front().profile:broker->profile;
    const auto known=std::find_if(choices.begin(),choices.end(),[&](const auto& c){return c.profile==profile&&!c.currency.empty();});
    if(known!=choices.end())return *known;
    return broker==choices.end()?choices.front():*broker;
}
// Shared UI-thread selection: a failed INI write must not split the two
// month charts into different account/currency scopes during this session.
std::optional<PerformanceHistoryPreferences> sharedHistorySelection;
PerformanceHistoryPreferences ActiveHistoryPreferences() {
    return sharedHistorySelection?*sharedHistorySelection:LoadPerformanceHistoryPreferences();
}
mcst::PerformanceSeries PreferredHistoryScope(const PerformanceHistoryPreferences& prefs) {
    if(!prefs.profile.empty()&&!prefs.account.empty())return {prefs.profile,prefs.account,prefs.currency};
    const auto live=LoadOpenPerformancePreferences();
    return {live.profile,live.account,live.currency};
}
#include "ReportingFx.inl"

// All reporting paths interpret stored native money in the same way. Keep raw
// DB rows intact: their original P/L text is part of the deduplication key.
void NormalizeHistoryMoney(mcst::PerformanceRows& rows,bool convert=true) {
    EnsureReportingSettings();
    for(auto& row:rows)if(row.size()>=9)
        row[8]=convert?ConvertReportMoney(row[8],row[2]):mcst::NormalizeReportedCurrencySymbols(row[8]);
}
std::wstring HistorySampleLocalTimestamp(const std::wstring& stored,const std::wstring& utc,bool& precise) {
    precise=false;
    if(stored.size()!=16||utc.size()<20||utc.back()!=L'Z')return stored;
    auto normalized=utc;normalized[10]=L' ';normalized.pop_back();
    const auto full=mcst::HistoryClockTimestamp(normalized.substr(0,10),normalized);
    std::int64_t coordinate=0,storedMinute=0;
    if(full.empty()||!mcst::HistoryMillisecond(full,coordinate)||!mcst::PerformanceMinute(stored,storedMinute))return stored;
    SYSTEMTIME input{},local{};
    input.wYear=static_cast<unsigned short>(std::stoi(full.substr(0,4)));input.wMonth=static_cast<unsigned short>(std::stoi(full.substr(5,2)));input.wDay=static_cast<unsigned short>(std::stoi(full.substr(8,2)));
    input.wHour=static_cast<unsigned short>(std::stoi(full.substr(11,2)));input.wMinute=static_cast<unsigned short>(std::stoi(full.substr(14,2)));input.wSecond=static_cast<unsigned short>(std::stoi(full.substr(17,2)));input.wMilliseconds=static_cast<unsigned short>(std::stoi(full.substr(20,3)));
    if(!SystemTimeToTzSpecificLocalTimeEx(nullptr,&input,&local))return stored;
    wchar_t result[40]{};swprintf_s(result,L"%04u-%02u-%02u %02u:%02u:%02u.%03u",static_cast<unsigned>(local.wYear),static_cast<unsigned>(local.wMonth),static_cast<unsigned>(local.wDay),static_cast<unsigned>(local.wHour),static_cast<unsigned>(local.wMinute),static_cast<unsigned>(local.wSecond),static_cast<unsigned>(local.wMilliseconds));
    std::int64_t sourceMinute=0;
    if(!mcst::PerformanceMinute(result,sourceMinute)||storedMinute<sourceMinute||storedMinute-sourceMinute>2)return stored;
    precise=true;return result;
}
struct HistoryInputs {mcst::PerformanceRows samples,closed;};
HistoryInputs ReadHistoryInputs(DB& db,const mcst::PerformanceSeries& scope,const std::wstring& from,const std::wstring& to) {
    HistoryInputs inputs;
    EnsureReportingSettings();LoadHistoricalFx(db);
    if(reportingTarget.empty()) {
        inputs.samples=db.query("SELECT stamp,open_pl,stop_pl,realized_pl,source_utc FROM performance_samples WHERE profile=? AND account=? AND currency=? AND stamp>=? AND stamp<? ORDER BY stamp",5,{scope.profile,scope.account,scope.currency,from,to});
        for(auto& row:inputs.samples)if(row.size()>=5) {
            bool precise=false;row[0]=HistorySampleLocalTimestamp(row[0],row[4],precise);row[4]=precise?L"":L"TIME_APPROX";
        }
    }
    else {
        const auto samples=db.query("SELECT stamp,open_pl,stop_pl,realized_pl,currency,source_utc FROM performance_samples WHERE profile=? AND account=? AND stamp>=? AND stamp<? ORDER BY stamp",6,{scope.profile,scope.account,from,to});
        std::map<std::wstring,std::array<mcst::PerformanceAmount,3>> groups;
        std::set<std::wstring> missingFx,approximate;
        for(const auto& source:samples) {
            auto row=source;bool precise=false;
            if(row.size()>5)row[0]=HistorySampleLocalTimestamp(row[0],row[5],precise);
            if(!precise)approximate.insert(row[0]);
            for(int col=1;col<=3;++col) {
            std::wstring unit;std::int64_t amount=0,converted=0;bool stale=false;
            auto& total=groups[row[0]][col-1];
            if(!mcst::ParseReportedMoney(row[col]+L" "+row[4],unit,amount))++total.missing;
            else if(!ConvertReportAmount(amount,unit,row[0].substr(0,10),converted,stale)) {
                ++total.missing;missingFx.insert(row[0]);
            } else total.Add(converted);
        }
        }
        for(const auto& group:groups) {
            std::vector<std::wstring> row{group.first};
            for(const auto& amount:group.second)row.push_back(amount.Complete()?mcst::ReportedMoneyText(amount.cents):L"");
            std::wstring flags=missingFx.count(group.first)?L"FX_MISSING":L"";
            if(approximate.count(group.first))flags+=L" TIME_APPROX";
            if(!flags.empty())row.push_back(flags);
            inputs.samples.push_back(std::move(row));
        }
    }
    inputs.closed=db.query("SELECT profile,account,day,stamp,instrument,position,quantity,price,pl FROM history WHERE profile=? AND account=? AND day>=? AND day<? ORDER BY day,stamp",9,{scope.profile,scope.account,from,to});
    NormalizeHistoryMoney(inputs.closed);
    return inputs;
}
std::wstring HistoryNextMonth(const std::wstring& day) {
    if(!mcst::ChartIsoDate(day))return {};
    int year=std::stoi(day.substr(0,4)),month=std::stoi(day.substr(5,2));
    if(++month>12){month=1;++year;}
    return year<=9999?date(year,month,1):L"";
}
// Exactly one monthly report builder for both tabs. Caller holds guard.
mcst::HistoryPeriod BuildMonthlyHistory(const HistoryInputs& inputs,const mcst::PerformanceSeries& scope,const std::wstring& first) {
    const auto end=HistoryNextMonth(first);
    if(end.empty())return {};
    return mcst::BuildPerformanceHistory(inputs.samples,inputs.closed,scope,first,end,false);
}
// One canonical calendar-month snapshot. The year panel can supply its
// already-read input under the same guard; Open Positions can reuse that
// snapshot or read the identical scoped month. No cross-currency cache reuse.
struct SharedHistoryMonth {
    std::wstring key;
    std::uint64_t revision=0;
    ULONGLONG refreshed=0;
    mcst::HistoryPeriod period;
};
SharedHistoryMonth sharedHistoryMonth;
mcst::HistoryPeriod ReadSharedMonthlyHistory(DB& db,const mcst::PerformanceSeries& scope,const std::wstring& first,
    const HistoryInputs* inputs=nullptr,bool force=false) {
    const auto end=HistoryNextMonth(first);
    if(end.empty()||first.substr(8,2)!=L"01"||scope.profile.empty()||scope.account.empty()||scope.currency.empty())return {};
    const auto key=raw({scope.profile,scope.account,scope.currency,first,end});
    const auto tick=GetTickCount64();
    if(!force&&!inputs&&sharedHistoryMonth.key==key&&sharedHistoryMonth.revision==historyStorageRevision&&
       tick-sharedHistoryMonth.refreshed<60000)return sharedHistoryMonth.period;
    auto period=inputs?BuildMonthlyHistory(*inputs,scope,first):BuildMonthlyHistory(ReadHistoryInputs(db,scope,first,end),scope,first);
    sharedHistoryMonth={key,historyStorageRevision,tick,std::move(period)};
    return sharedHistoryMonth.period;
}
std::wstring HistoryForeignNote(const mcst::HistoryPeriod& period) {
    if(!period.foreignClosed)return {};
    std::wstring currencies;
    for(const auto& code:period.foreignCurrencies){if(!currencies.empty())currencies+=L", ";currencies+=code;}
    return L"Other-currency P/L excluded ("+currencies+L"): "+std::to_wstring(period.foreignClosed)+L"; pending / unavailable historical FX. Curve is a selected-currency subtotal.";
}
// Preserve Open Positions' MTD basis for Today and Custom range: build the
// same full calendar-month series as Performance History, then clip to the
// selected window. This avoids treating a stored MTD subtotal as a daily one.
// A multi-month custom range deliberately resets at each month boundary.
mcst::HistoryPeriod ReadOpenHistory(DB& db,const mcst::PerformanceSeries& scope,const std::wstring& from,const std::wstring& end,bool forceMonthRefresh=true) {
    mcst::HistoryPeriod result;result.from=from;result.to=end;
    if(scope.profile.empty()||scope.account.empty()||scope.currency.empty()||
       !mcst::ChartIsoDate(from)||!mcst::ChartIsoDate(end)||from>=end||
       !mcst::PerformanceMinute(from+L" 00:00",result.firstMinute)||
       !mcst::PerformanceMinute(end+L" 00:00",result.endMinute))return result;
    const auto first=from.substr(0,7)+L"-01";
    const auto last=end.substr(8,2)==L"01"?end:HistoryNextMonth(end);
    if(last.empty())return result;
    if(first==from&&end==last&&HistoryNextMonth(first)==last)
        return ReadSharedMonthlyHistory(db,scope,first,nullptr,forceMonthRefresh);
    const auto inputs=ReadHistoryInputs(db,scope,first,last);
    // Group actual observations by month, rather than repeatedly scanning all
    // input rows or inventing samples for empty months of a large date range.
    std::map<std::wstring,HistoryInputs> months;
    for(const auto& row:inputs.samples)if(row.size()>=4&&row[0].size()>=10)
        months[row[0].substr(0,7)+L"-01"].samples.push_back(row);
    for(const auto& row:inputs.closed)if(row.size()>=9&&row[2].size()==10)
        months[row[2].substr(0,7)+L"-01"].closed.push_back(row);
    for(const auto& entry:months) {
        const auto next=HistoryNextMonth(entry.first);if(next.empty()||entry.first<first||entry.first>=last)continue;
        auto month=BuildMonthlyHistory(entry.second,scope,entry.first);
        result.approximateSamples+=month.approximateSamples;result.fxMissingSamples+=month.fxMissingSamples;result.excluded+=month.excluded;result.foreignClosed+=month.foreignClosed;result.foreignCurrencies.insert(month.foreignCurrencies.begin(),month.foreignCurrencies.end());result.closedCount+=month.closedCount;result.dateOnly+=month.dateOnly;
        result.snapshotFallback+=month.snapshotFallback;result.overflow=result.overflow||month.overflow;
        for(auto& point:month.points)if(point.minute>=result.firstMinute&&point.minute<result.endMinute) {
            if(point.sample){++result.sampleCount;result.lastSample=point.stamp;}
            result.points.push_back(std::move(point));
        }
    }
    return result;
}
mcst::HistoryAxis ReportHistoryAxis(const mcst::HistoryPeriod& period,int curves,bool peak=false,bool drawdown=false) {
    long double lo=0,hi=0;
    for(const auto& point:period.points)for(int j=0;j<5;++j)if((j<curves||(j==3&&peak)||(j==4&&drawdown))&&point.value[j]){
        const auto v=static_cast<long double>(*point.value[j]);lo=(std::min)(lo,v);hi=(std::max)(hi,v);
    }
    return mcst::HistoryNiceAxis(lo,hi);
}
const COLORREF reportHistoryColors[]={RGB(20,54,125),RGB(36,117,68),RGB(220,125,30),RGB(125,75,170),RGB(185,45,55)};
const wchar_t* reportHistoryHex[]={L"#14367d",L"#247544",L"#dc7d1e",L"#7d4baa",L"#b92d37"};
int HistoryX(const mcst::HistoryPeriod& p,std::int64_t minute,int width) {
    return static_cast<int>((minute-p.firstMinute)*width/(std::max)(std::int64_t{1},p.endMinute-p.firstMinute));
}
int HistoryY(const mcst::HistoryAxis& range,std::int64_t value,int height) {
    return static_cast<int>((range.hi-static_cast<long double>(value))*height/(range.hi-range.lo));
}
// At yearly scale many observations occupy one pixel. Keep the first, last and
// both extrema in chronological order per pixel, and never connect outages.
struct HistoryTracePoint {int x=0,y=0;bool connect=false;};
std::vector<HistoryTracePoint> HistoryTrace(const mcst::HistoryPeriod& p,int curve,const mcst::HistoryAxis& range,int width,int height,bool resetMonthly=false) {
    std::vector<HistoryTracePoint> trace;
    std::array<std::size_t,4> group{};bool active=false,join=false;int x=0,minY=0,maxY=0;std::int64_t lastMinute=0;std::wstring lastMonth;
    const auto y=[&](std::size_t i){return HistoryY(range,*p.points[i].value[curve],height);};
    const auto flush=[&](){if(!active)return;auto sorted=group;std::sort(sorted.begin(),sorted.end());auto last=std::unique(sorted.begin(),sorted.end());bool connect=join;for(auto it=sorted.begin();it!=last;++it){trace.push_back({x,y(*it),connect});connect=true;}active=false;};
    for(std::size_t i=0;i<p.points.size();++i){const auto& point=p.points[i];if(curve!=0&&!point.sample)continue; if(!point.value[curve]){flush();join=false;continue;}
        const int nextX=HistoryX(p,point.minute,width),nextY=y(i);const bool continuous=active&&(!resetMonthly||lastMonth==point.stamp.substr(0,7))&&(curve==0||point.minute-lastMinute<=5);
        if(!active||!continuous||nextX!=x){flush();group={i,i,i,i};x=nextX;minY=maxY=nextY;active=true;join=continuous;}
        else{group[3]=i;if(nextY<minY){minY=nextY;group[1]=i;}if(nextY>maxY){maxY=nextY;group[2]=i;}}
        lastMinute=point.minute;if(resetMonthly)lastMonth=point.stamp.substr(0,7);
    }
    flush();
    if(curve==0 && trace.size()>1) {
        std::vector<HistoryTracePoint> steps;steps.reserve(trace.size()*2);
        for(const auto& item:trace) {
            if(item.connect&&!steps.empty()&&item.x!=steps.back().x&&item.y!=steps.back().y)
                steps.push_back({item.x,steps.back().y,true});
            steps.push_back(item);
        }
        return steps;
    }
    return trace;
}
mcst::MoneyGroups ReportingRealizedGroups(const mcst::PerformanceRows& rows,const mcst::PerformanceSeries& series,
    const std::wstring& from,const std::wstring& to,const std::wstring& zeroUnit=L"") {
    auto groups=mcst::RealizedGroups(rows,series,from,to,zeroUnit);
    if(!reportingTarget.empty()) {
        std::size_t missing=0;for(const auto& item:groups)if(item.first!=reportingTarget)missing+=item.second.count;
        const auto target=groups.find(reportingTarget);if(target!=groups.end())target->second.missing+=missing;
    }
    return groups;
}
#include "MonthlyChart.inl"
#include "MonthlyPanel.inl"
void report(HWND h);
void ReportingCurrencyChanged();
#include "OpenPerformance.inl"
#include "PerformancePrinting.inl"
#include "HistoryPanel.inl"
void ReportingCurrencyChanged() {
    {std::lock_guard<std::mutex> lock(guard);EnsureReportingSettings();sharedHistoryMonth={};}
    openHistoryKey.clear();historyLoadedKey.clear();
    if(window)report(window);
    if(openWindow){RefreshOpenView(openWindow,true);SaveOpenView();}
    if(historyPanel){HistoryChoices(historyPanel,{},true);ReloadHistoryData(historyPanel);SaveHistoryView(historyPanel);}
}


void report(HWND h){
 std::lock_guard<std::mutex> l(guard);EnsureReportingSettings();std::wostringstream o;
 std::vector<std::vector<std::wstring>> chartRows, contextRows, currentRows;std::wstring chartFrom,chartTo,chartAccount,chartProfile;bool chartReady=false;
 o<<L"CLOSED POSITIONS\r\n"<<FxReportNote()<<L"\r\n"<<status<<L"\r\n\r\n";
 o<<L"Reported Position History P/L is provisional, not verified net profit. FX conversion follows the selected Watchdog reporting currency; missing FX remains in its source currency. Costs and event semantics are unverified.\r\nOnly history exposed by MC and collected by Watchdog is included. Check the MC history date filter; complete monthly coverage is not certified.\r\n";
 try{
  DB db;LoadHistoricalFx(db);auto from=text(h,1),to=text(h,2),account=text(h,3),profile=text(h,6);TrackerCalendarDate a{},b{};
  if(!TryParseTrackerCalendarDate(from,TrackerDateOrder::YearMonthDay,a)||!TryParseTrackerCalendarDate(to,TrackerDateOrder::YearMonthDay,b)||from!=date(a.year,a.month,a.day)||to!=date(b.year,b.month,b.day)||from>to)throw std::runtime_error("Use valid From/To dates in YYYY-MM-DD order (From <= To)");
  const auto matches=[&](const std::wstring& p,const std::wstring& ac){return (account.empty()||account==ac)&&(profile.empty()||profile==p);};
  using Key=std::tuple<std::wstring,std::wstring,std::wstring,std::wstring>;
  std::map<Key,std::int64_t> totals;std::map<Key,bool> overflow;
  std::size_t skipped=0,selected=0;std::wostringstream details;
  chartRows=db.query("SELECT profile,account,day,stamp,instrument,position,quantity,price,pl FROM history WHERE day>=? AND day<=? AND (?='' OR account=?) AND (?='' OR profile=?) ORDER BY day,stamp",9,{from,to,account,account,profile,profile});
  // Context-only query: include the latest stored day before From per exact position key.
  // These rows enrich Side/Entry only; they never enter the selected P/L sum.
  contextRows=db.query("SELECT h.profile,h.account,h.day,h.stamp,h.instrument,h.position,h.quantity,h.price,h.pl FROM history h WHERE h.day<=? AND (?='' OR h.account=?) AND (?='' OR h.profile=?) AND (h.day>=? OR h.day=(SELECT MAX(p.day) FROM history p WHERE p.profile=h.profile AND p.account=h.account AND p.instrument=h.instrument AND p.day<?)) ORDER BY h.day,h.stamp",9,{to,account,account,profile,profile,from,from});
  const auto today=now().substr(0,10);
  currentRows=db.query("SELECT profile,account,day,stamp,instrument,position,quantity,price,pl FROM history WHERE day>=? AND day<=? AND (?='' OR account=?) AND (?='' OR profile=?) ORDER BY day,stamp",9,{today.substr(0,7)+L"-01",today,account,account,profile,profile});
  NormalizeHistoryMoney(chartRows);NormalizeHistoryMoney(contextRows);NormalizeHistoryMoney(currentRows);
  chartFrom=from;chartTo=to;chartAccount=account;chartProfile=profile;chartReady=true;
  for(const auto& r:chartRows){
   if(r[2]<from||r[2]>to||!matches(r[0],r[1]))continue;
   ++selected;std::int64_t cents=0;std::wstring currency;
   if(mcst::ParseReportedMoney(r[8],currency,cents)){
    const Key key{r[0],r[1],r[2].substr(0,7),currency};
    if(!overflow[key]&&!mcst::AddReportedMoney(totals[key],cents))overflow[key]=true;
   }else if(!mcst::HistoryZero(r[8])) ++skipped;
   details<<r[3]<<L" | "<<r[0]<<L" | "<<r[1]<<L" | "<<r[4]<<L" | "<<r[5]<<L" | "<<r[6]<<L" | "<<r[7]<<L" | "<<r[8]<<L"\r\n";
  }
  o<<L"\r\nMONTHLY REPORTED P/L - "<<from<<L" through "<<to<<L" (inclusive)\r\n";
  if(!selected)o<<L"No stored Position History rows in this date/account/profile range. This is missing data, not a zero result. Run the four-page Test Tracker validation if History is unavailable, and check the History date range in MC.\r\n";
  if(selected&&totals.empty())o<<L"No calculable currency amounts; monthly result unavailable, not zero.\r\n";
  for(const auto& item:totals){const auto& k=item.first;o<<std::get<2>(k)<<L" | "<<std::get<0>(k)<<L" | "<<std::get<1>(k)<<L" | "<<std::get<3>(k)<<L" | ";if(overflow[k])o<<L"WITHHELD: amount overflow";else o<<mcst::ReportedMoneyText(item.second);o<<L"\r\n";}
  o<<L"Selected history rows: "<<selected<<L"; unparsed amount/unknown currency rows: "<<skipped<<L"\r\n";
  if(skipped)o<<L"PARTIAL TOTALS: excluded rows are shown in the details; no complete monthly result is claimed. Currency is required; ambiguous number formats are not guessed.\r\n";
  o<<L"\r\nMONTHLY ACCOUNT SNAPSHOTS (first / latest saved)\r\n";
  o<<L"Month selection is inclusive; capture timestamps are shown. Historical months cannot be reconstructed from today's Accounts page. Balance/equity changes are not trading profit.\r\n";
  const auto last=db.query("SELECT profile,account,month,captured,balance,equity FROM monthly_latest ORDER BY month,profile,account",6);
  std::size_t count=0;
  for(const auto& first:db.query("SELECT profile,account,month,captured,balance,equity FROM monthly ORDER BY month,profile,account",6)){
   if(!matches(first[0],first[1])||first[2]<from.substr(0,7)||first[2]>to.substr(0,7))continue;
   ++count;auto latest=first;for(const auto& row:last)if(row[0]==first[0]&&row[1]==first[1]&&row[2]==first[2]){latest=row;break;}
   o<<first[2]<<L" | "<<first[0]<<L" | "<<first[1]<<L"\r\n  First saved: "<<first[3]<<L" | Balance "<<first[4]<<L" | Equity "<<first[5]<<L"\r\n  Latest saved: "<<latest[3]<<L" | Balance "<<latest[4]<<L" | Equity "<<latest[5]<<L"\r\n";
  }
  if(!count)o<<L"No account snapshots recorded for these months/account/profile. Collection starts with the first successful normal Accounts read; changing filters cannot restore earlier months.\r\n";
  o<<L"\r\nPOSITION HISTORY DETAILS\r\n"<<details.str();
  o<<L"\r\nDatabase: "<<(std::filesystem::path(GetApplicationDirectory())/L"TradingData"/L"TradingPerformance.db").wstring()<<L"\r\n";
 }catch(const std::exception& e){o<<L"\r\nError: "<<e.what();}
 const auto rendered=o.str();SetDlgItemTextW(h,5,rendered.c_str());
 if(chartReady){
  SetMonthlyChartData(h,chartRows,chartFrom,chartTo,chartAccount,chartProfile,rendered,contextRows,currentRows);
  chartView.storageRevision=historyStorageRevision;chartView.loadedDay=now().substr(0,10);chartView.refreshed=GetTickCount64();
 }
 else ClearMonthlyChart(h,L"Chart unavailable. Correct the error in the report below and refresh.",rendered);
}
// UI thread only. Refresh on tab entry and at most twice a minute while
// visible. Preserve the active series/month/year, sort, report mode and scroll.
void RefreshClosedPositions(bool force=false) {
 if(!window||chartView.dirty)return;
 const auto tick=GetTickCount64();
 if(!force) {
  std::lock_guard<std::mutex> lock(guard);
  if((chartView.storageRevision==historyStorageRevision&&chartView.loadedDay==now().substr(0,10))||tick-chartView.refreshed<30000)return;
 }
 const auto preferences=monthlyPreferences;
 const auto restoring=monthlyRestoringPreferences;
 const int scroll=monthlyScroll,sortColumn=chartView.sortColumn;
 const bool ascending=chartView.sortAscending,diagnostic=chartView.fullReportVisible;
 monthlyPreferences.selectedMonth=chartView.selectedMonth;
 monthlyPreferences.visibleMonth=chartView.start<chartView.buckets.size()?chartView.buckets[chartView.start].month:L"";
 monthlyRestoringPreferences=true;report(window);monthlyRestoringPreferences=restoring;monthlyPreferences=preferences;
 if(sortColumn>=0&&!chartView.tableRows.empty()) {
  NMLISTVIEW click{};click.hdr.code=LVN_COLUMNCLICK;click.iSubItem=sortColumn;
  chartView.sortColumn=sortColumn;chartView.sortAscending=!ascending;
  MonthlyTableNotify(window,&click.hdr);
 }
 if(diagnostic){chartView.fullReportVisible=true;UpdateMonthlyDetails(window);ChartButtons(window);}
 ScrollMonthlyPanel(window,scroll);
}
void saveReport(HWND h){
 std::wstring path(32768,L'\0');const std::wstring name=(chartView.fullReportVisible||chartView.selectedMonth.empty())?L"MCST-Monthly-Performance.txt":L"MCST-Monthly-Events-"+chartView.selectedMonth+L".txt";std::copy(name.begin(),name.end(),path.begin());
 OPENFILENAMEW dialog{};dialog.lStructSize=sizeof(dialog);dialog.hwndOwner=h;dialog.lpstrFile=path.data();dialog.nMaxFile=static_cast<DWORD>(path.size());dialog.lpstrDefExt=L"txt";dialog.lpstrFilter=L"Text files\0*.txt\0All files\0*.*\0\0";dialog.Flags=OFN_OVERWRITEPROMPT|OFN_PATHMUSTEXIST|OFN_NOCHANGEDIR;
 if(!GetSaveFileNameW(&dialog)){if(CommDlgExtendedError())MessageBoxW(h,L"Could not open the save dialog.",L"Closed Positions",MB_OK|MB_ICONERROR);return;}
 const std::wstring value=chartView.fullReportVisible?chartView.fullReport:chartView.detailText;const int n=static_cast<int>(value.size());
 const int bytes=WideCharToMultiByte(CP_UTF8,WC_ERR_INVALID_CHARS,value.data(),n,nullptr,0,nullptr,nullptr);
 if(n&&bytes<=0){MessageBoxW(h,L"Could not encode report as UTF-8.",L"Closed Positions",MB_OK|MB_ICONERROR);return;}
 std::string encoded(static_cast<std::size_t>(bytes),'\0');WideCharToMultiByte(CP_UTF8,WC_ERR_INVALID_CHARS,value.data(),n,encoded.data(),bytes,nullptr,nullptr);
 std::ofstream file(std::filesystem::path(path.c_str()),std::ios::binary|std::ios::trunc);file.write("\xEF\xBB\xBF",3);file.write(encoded.data(),encoded.size());file.flush();const bool good=static_cast<bool>(file);file.close();
 MessageBoxW(h,good&&!file.fail()?L"Monthly report saved.":L"Report write failed or was incomplete. Try another location.",L"Closed Positions",MB_OK);
}

LRESULT CALLBACK proc(HWND h, UINT m, WPARAM w, LPARAM l) {
    if (m == WM_CREATE) {
        chartView = MonthlyChartView{};
        monthlyRestoringPreferences = true;
        InitializeMonthlyPanel(h);
        report(h);
        monthlyRestoringPreferences = false;
        return 0;
    }
    if (m == WM_COMMAND) {
        const auto id = LOWORD(w), notice = HIWORD(w);
        if (id == kMonthlyPrint && notice == BN_CLICKED) { PrintClosedReport(h); return 0; }
        if (id == 4 && notice == BN_CLICKED) { report(h); return 0; }
        if (id == 7 && notice == BN_CLICKED) { saveReport(h); return 0; }
        if (id == kMonthlyShowAll && notice == BN_CLICKED) {
            monthlyShowAllRows = SendDlgItemMessageW(h, kMonthlyShowAll, BM_GETCHECK, 0, 0) == BST_CHECKED;
            LayoutMonthlyPerformance(h);
            QueueMonthlyRowsFit(h);
            SaveMonthlyPreferences(h);
            return 0;
        }
        if ((id == 1 || id == 2 || id == 3 || id == 6) && notice == EN_CHANGE && !chartView.fullReport.empty()) {
            chartView.dirty = true; ChartButtons(h); QueueMonthlyPreferences(h); return 0;
        }
        if (id == kMonthlySeries && notice == CBN_SELCHANGE) {
            const auto selected = SendDlgItemMessageW(h, kMonthlySeries, CB_GETCURSEL, 0, 0);
            if (selected >= 0 && static_cast<std::size_t>(selected) < chartView.data.series.size()) {
                chartView.series = static_cast<std::size_t>(selected); ResetMonthlySeries(h, false);
            }
            return 0;
        }
        if ((id == kMonthlyPrevious || id == kMonthlyNext) && notice == BN_CLICKED) {
            chartView.start = id == kMonthlyPrevious ? mcst::PreviousMonthlyYear(chartView.buckets, chartView.start)
                : mcst::NextMonthlyYear(chartView.buckets, chartView.start);
            ResetMonthlySeries(h, true);
            QueueMonthlyPreferences(h);
            return 0;
        }
        if (id == kMonthlyFull && notice == BN_CLICKED) {
            SetMonthlyReportView(h, !chartView.fullReportVisible);
            return 0;
        }
        if (id == kMonthlyReturn && notice == BN_CLICKED) {
            SetMonthlyReportView(h, false);
            return 0;
        }
        // Tab navigation can focus an offscreen control. Scroll it into the viewport.
        if (notice == EN_SETFOCUS || notice == CBN_SETFOCUS || notice == BN_SETFOCUS) {
            HWND control = reinterpret_cast<HWND>(l);
            RECT area{}; GetWindowRect(control, &area);
            MapWindowPoints(nullptr, h, reinterpret_cast<POINT*>(&area), 2);
            RECT client{}; GetClientRect(h, &client);
            if (area.top < 0) ScrollMonthlyPanel(h, monthlyScroll + static_cast<int>(area.top) - MonthlyScale(h, 8));
            else if (area.bottom > client.bottom) ScrollMonthlyPanel(h, monthlyScroll + static_cast<int>(area.bottom - client.bottom) + MonthlyScale(h, 8));
        }
    }
    if (m == WM_NOTIFY && l) {
        auto* header = reinterpret_cast<NMHDR*>(l);
        if (header->idFrom == kMonthlyTable) return MonthlyTableNotify(h, header);
    }
    if (m == WM_VSCROLL && l == 0) {
        SCROLLINFO info{}; info.cbSize = sizeof(info); info.fMask = SIF_ALL;
        GetScrollInfo(h, SB_VERT, &info);
        int requested = monthlyScroll;
        const int line = MonthlyScale(h, 28);
        switch (LOWORD(w)) {
        case SB_LINEUP: requested -= line; break;
        case SB_LINEDOWN: requested += line; break;
        case SB_PAGEUP: requested -= static_cast<int>(info.nPage); break;
        case SB_PAGEDOWN: requested += static_cast<int>(info.nPage); break;
        case SB_THUMBTRACK: case SB_THUMBPOSITION: requested = info.nTrackPos; break;
        case SB_TOP: requested = 0; break;
        case SB_BOTTOM: requested = monthlyContentHeight; break;
        default: break;
        }
        ScrollMonthlyPanel(h, requested); return 0;
    }
    if (m == WM_MOUSEWHEEL) {
        monthlyWheelRemainder += GET_WHEEL_DELTA_WPARAM(w);
        const int ticks = monthlyWheelRemainder / WHEEL_DELTA;
        monthlyWheelRemainder %= WHEEL_DELTA;
        ScrollMonthlyPanel(h, monthlyScroll - ticks * MonthlyScale(h, 84)); return 0;
    }
    if (m == WM_TIMER && w == kMonthlyPreferencesTimer) { SaveMonthlyPreferences(h); return 0; }
    if (m == kMonthlyFitRowsMessage) {
        monthlyRowsFitQueued = false;
        FitMonthlyRows(h);
        return 0;
    }
    if (m == WM_SIZE) { LayoutMonthlyPerformance(h); return 0; }
    if (m == WM_ERASEBKGND) return 1;
    if (m == WM_PAINT) {
        PAINTSTRUCT paint{}; HDC dc = BeginPaint(h, &paint);
        PaintMonthlyPanel(h, dc); EndPaint(h, &paint); return 0;
    }
    if (m == WM_CTLCOLORSTATIC) {
        HDC dc = reinterpret_cast<HDC>(w);
        if (reinterpret_cast<HWND>(l) == GetDlgItem(h, 5)) {
            // Read-only EDIT controls also send WM_CTLCOLORSTATIC. Their text needs
            // an opaque, matching background during native scrolling/repainting.
            SetTextColor(dc, GetSysColor(COLOR_WINDOWTEXT));
            SetBkColor(dc, GetSysColor(COLOR_WINDOW));
            SetBkMode(dc, OPAQUE);
            return reinterpret_cast<LRESULT>(GetSysColorBrush(COLOR_WINDOW));
        }
        const HWND control = reinterpret_cast<HWND>(l);
        const bool summaryLabel = control == GetDlgItem(h, kMonthlyFromLabel)
            || control == GetDlgItem(h, kMonthlyToLabel)
            || control == GetDlgItem(h, kMonthlyProfileLabel)
            || control == GetDlgItem(h, kMonthlyAccountLabel)
            || control == GetDlgItem(h, kMonthlySeriesLabel)
            || control == GetDlgItem(h, kMonthlyNote);
        SetTextColor(dc, RGB(77, 91, 109));
        SetBkMode(dc, TRANSPARENT);
        if (summaryLabel)
        {
            if (!monthlyLabelBackground) monthlyLabelBackground = CreateSolidBrush(RGB(225, 229, 235));
            SetBkColor(dc, RGB(225, 229, 235));
            return reinterpret_cast<LRESULT>(monthlyLabelBackground);
        }
        return reinterpret_cast<LRESULT>(GetStockObject(WHITE_BRUSH));
    }
    if (m == WM_DESTROY) {
        KillTimer(h, kMonthlyPreferencesTimer);
        monthlyRowsFitQueued = false;
        if (monthlyLabelBackground)
        {
            DeleteObject(monthlyLabelBackground);
            monthlyLabelBackground = nullptr;
        }
        chartView = MonthlyChartView{}; DestroyMonthlyPanel(); window = nullptr; return 0;
    }
    return DefWindowProcW(h, m, w, l);
}

}
void CollectTradingPerformance(const TrackerStatusSnapshot& original,const std::wstring& configured) noexcept {
 try{
  const auto s = ReportCurrencySnapshot(original);
  std::lock_guard<std::mutex> l(guard);
  if(!s.accounts.ok&&!s.positionHistory.ok){status=L"Accounts unavailable: "+s.accounts.diagnostic+L" | Position History unavailable: "+s.positionHistory.diagnostic+L". Run Test Tracker and confirm all four pages to enable History. Existing stored records remain available.";return;}
  ++historyStorageRevision;
  DB db;const auto stamp=now();db.sql("BEGIN IMMEDIATE");std::size_t skipped=0,accounts=0,history=0;
  try{
   if(s.accounts.ok)for(const auto& r:s.accounts.rows)if(r.size()>=4&&!r[0].empty()&&!r[1].empty()&&!r[2].empty()&&!r[3].empty()){
    const auto month=stamp.substr(0,7),serialized=raw(r);
    const std::vector<std::wstring> values={r[0],r[1],month,stamp,r[2],r[3],serialized};
    db.insert("INSERT OR IGNORE INTO monthly VALUES(?,?,?,?,?,?,?)",values);
    db.insert("INSERT OR IGNORE INTO monthly_latest VALUES(?,?,?,?,?,?,?)",values);
    db.insert("UPDATE monthly_latest SET captured=?,balance=?,equity=?,raw=? WHERE profile=? AND account=? AND month=? AND (raw<>? OR substr(captured,1,10)<>?)",{stamp,r[2],r[3],serialized,r[0],r[1],month,serialized,stamp.substr(0,10)});++accounts;
   }
   if(s.positionHistory.ok){
    std::vector<std::wstring> dates;for(const auto& r:s.positionHistory.rows)if(r.size()>=8)dates.push_back(r[0]);
    auto order=ParseTrackerDateOrder(configured);if(order==TrackerDateOrder::Auto)order=DetectTrackerDateOrder(dates,TrackerDateOrder::Auto);
    std::map<std::wstring,int> occurrences;
    for(const auto& r:s.positionHistory.rows){TrackerCalendarDate d{};
     if(r.size()<8||r[1].empty()||r[2].empty()||!TryParseTrackerCalendarDate(r[0],order,d)){++skipped;continue;}
     const auto occurrence=++occurrences[raw(r)];
     db.insert("INSERT OR IGNORE INTO history VALUES(?,?,?,?,?,?,?,?,?,?)",{r[1],r[2],date(d.year,d.month,d.day),r[0],r[3],r[4],r[5],r[6],r[7],std::to_wstring(occurrence)});++history;
    }
   }
   db.sql("COMMIT");
  }catch(...){db.sql("ROLLBACK");throw;}
  status=L"Last collection: "+stamp+L" | Account rows: "+std::to_wstring(accounts)+L" | History rows accepted: "+std::to_wstring(history)+L" | Skipped history rows: "+std::to_wstring(skipped);
  if(!s.positionHistory.ok)status+=L"\r\nPosition History unavailable: "+s.positionHistory.diagnostic+L". Run Test Tracker and confirm all four pages, including Position History. The older three-page profile does not authorize monthly history.";
  else if(s.positionHistory.rows.empty())status+=L"\r\nHistory was read successfully but is empty. Check the selected history period in MC; empty does not mean zero P/L.";
  if(skipped)status+=L"\r\nSome history dates/rows could not be parsed. Check [Tracker] date_order=DMY, MDY or YMD in the INI if automatic date order is ambiguous; no date order is guessed.";
  if(!s.accounts.ok)status+=L"\r\nAccount snapshots unavailable: "+s.accounts.diagnostic;
  status+=L"\r\nOpen Positions: UI Orders plus unverified Bridge sample on panel entry or Refresh. Account snapshots update when values or the local date change.";
 }catch(const std::exception& e){std::lock_guard<std::mutex> l(guard);const std::string error=e.what();status=L"Trading database collection failed: "+std::wstring(error.begin(),error.end())+L". Existing monitoring is unaffected.";}
 catch(...){std::lock_guard<std::mutex> l(guard);status=L"Trading database collection failed; existing monitoring unaffected";}
}

void SetTradingPerformanceVisible(HWND owner, bool visible, const RECT& bounds) {
    if (!window && visible) {
        INITCOMMONCONTROLSEX controls{};
        controls.dwSize = sizeof(controls); controls.dwICC = ICC_LISTVIEW_CLASSES;
        if (!InitCommonControlsEx(&controls)) {
            MessageBoxW(owner, L"Could not initialize the performance table.", L"Closed Positions", MB_OK | MB_ICONERROR);
            return;
        }
        WNDCLASSW chart{};
        chart.lpfnWndProc = MonthlyChartProc; chart.hInstance = GetModuleHandleW(nullptr);
        chart.lpszClassName = L"MCSTMonthlyPnlChart"; chart.hCursor = LoadCursorW(nullptr, IDC_HAND);
        chart.hbrBackground = reinterpret_cast<HBRUSH>(COLOR_WINDOW + 1);
        if (!RegisterClassW(&chart) && GetLastError() != ERROR_CLASS_ALREADY_EXISTS) return;
        WNDCLASSW panel{};
        panel.lpfnWndProc = proc; panel.hInstance = GetModuleHandleW(nullptr);
        panel.lpszClassName = L"MCSTTradingPerformance"; panel.hCursor = LoadCursorW(nullptr, IDC_ARROW);
        panel.hbrBackground = reinterpret_cast<HBRUSH>(COLOR_WINDOW + 1);
        if (!RegisterClassW(&panel) && GetLastError() != ERROR_CLASS_ALREADY_EXISTS) return;
        // A genuine child panel: no taskbar entry, title bar or independent top-level window.
        window = CreateWindowExW(WS_EX_CONTROLPARENT, panel.lpszClassName, L"Closed Positions",
            WS_CHILD | WS_CLIPCHILDREN | WS_VSCROLL, bounds.left, bounds.top,
            bounds.right - bounds.left, bounds.bottom - bounds.top, owner, nullptr, panel.hInstance, nullptr);
        if (!window) MessageBoxW(owner, L"Could not create the performance panel.", L"Closed Positions", MB_OK | MB_ICONERROR);
    }
    if (!window) return;
    const bool becomingVisible = visible && !IsWindowVisible(window);
    if (becomingVisible)
    {
        monthlyScroll = 0;
        monthlyWheelRemainder = 0;
        LayoutMonthlyPerformance(window);
        RefreshClosedPositions(true);
    }
    if (visible) {
        RECT current{}; GetWindowRect(window, &current);
        MapWindowPoints(nullptr, owner, reinterpret_cast<POINT*>(&current), 2);
        if (current.left != bounds.left || current.top != bounds.top || current.right != bounds.right || current.bottom != bounds.bottom) {
            MoveWindow(window, bounds.left, bounds.top, bounds.right - bounds.left, bounds.bottom - bounds.top, TRUE);
        }
    }
    if (!visible && IsWindowVisible(window)) {
        SaveMonthlyPreferences(window);
        if (GetFocus() == window || IsChild(window, GetFocus())) SetFocus(owner);
    }
    if (IsWindowVisible(window) != static_cast<BOOL>(visible)) ShowWindow(window, visible ? SW_SHOW : SW_HIDE);
    if (becomingVisible) QueueMonthlyRowsFit(window);
}
bool HandleTradingPerformanceMessage(MSG* message) {
    if (!window || !IsWindowVisible(window) || !(message->hwnd == window || IsChild(window, message->hwnd))) return false;
    const bool handled = IsDialogMessageW(window, message) != FALSE;
    HWND focus = GetFocus();
    if (handled && focus && IsChild(window, focus)) {
        RECT area{}, client{}; GetWindowRect(focus, &area); GetClientRect(window, &client);
        MapWindowPoints(nullptr, window, reinterpret_cast<POINT*>(&area), 2);
        if (area.top < 0 || area.bottom - area.top > client.bottom)
            ScrollMonthlyPanel(window, monthlyScroll + static_cast<int>(area.top) - MonthlyScale(window, 8));
        else if (area.bottom > client.bottom)
            ScrollMonthlyPanel(window, monthlyScroll + static_cast<int>(area.bottom - client.bottom) + MonthlyScale(window, 8));
    }
    return handled;
}

void SaveTradingPerformanceView() {
    if (window) SaveMonthlyPreferences(window);
}

void CollectOpenPerformance(const TrackerStatusSnapshot& snapshot, const TrackerBridgeSection& orders) noexcept
{
    try { ServiceReportingFx(snapshot); } catch (...) {} // FX/Host metadata failure must not invalidate Tracker P/L.
    try { CollectOpenSnapshot(snapshot, orders); }
    catch (...) {
        std::lock_guard<std::mutex> lock(guard);
        openContinuity.Reject(L"Performance collection failed");
        openLatest.openPositions.ok = false;
        openLatest.openPositions.diagnostic = L"Performance collection failed";
        openLatestOrders.ok = false;
        openCollectionError = L"Open performance collection failed; monitoring is unaffected";
    }
}
void StartReportingFxService(){fxWorker.Start();}
void StopReportingFxService(){fxWorker.Stop();}
void SetReportingRefreshInterval(int seconds){reportingRefreshSeconds.store((std::max)(1,(std::min)(3600,seconds)));}
void ShowReportingCurrencySettings(HWND owner){ShowReportCurrency(owner);}
void RefreshVisiblePositions(){
    {std::lock_guard<std::mutex> lock(guard);EnsureReportingSettings();}
    if(window && IsWindowVisible(window)) RefreshClosedPositions();
    if(openWindow && IsWindowVisible(openWindow) && !termsWindow) RefreshOpenView(openWindow,true,false);
    if(historyPanel&&IsWindowVisible(historyPanel)){HistoryChoices(historyPanel);ReloadHistoryData(historyPanel);}
}
void SetOpenPerformanceVisible(HWND owner, bool visible, const RECT& bounds)
{
    if (!openWindow && visible) {
        INITCOMMONCONTROLSEX controls{}; controls.dwSize = sizeof(controls); controls.dwICC = ICC_LISTVIEW_CLASSES;
        if (!InitCommonControlsEx(&controls)) return;
        WNDCLASSW type{}; type.lpfnWndProc = OpenPerformanceProc; type.hInstance = GetModuleHandleW(nullptr);
        type.lpszClassName = L"MCSTOpenPerformance"; type.hCursor = LoadCursorW(nullptr, IDC_ARROW);
        type.hbrBackground = reinterpret_cast<HBRUSH>(COLOR_WINDOW + 1);
        if (!RegisterClassW(&type) && GetLastError() != ERROR_CLASS_ALREADY_EXISTS) return;
        openWindow = CreateWindowExW(WS_EX_CONTROLPARENT, type.lpszClassName, L"Open Positions", WS_CHILD | WS_CLIPCHILDREN | WS_VSCROLL,
            bounds.left, bounds.top, bounds.right - bounds.left, bounds.bottom - bounds.top, owner, nullptr, type.hInstance, nullptr);
        if (!openWindow) MessageBoxW(owner, L"Could not create Open Positions.", L"Open Positions", MB_OK | MB_ICONERROR);
    }
    if (!openWindow) return;
    const bool becomingVisible = visible && !IsWindowVisible(openWindow);
    openPanelActive.store(visible);
    if(becomingVisible) {
        requestStopSample.store(true);
        PostMessageW(owner,openRefreshMessage,0,0);
    }
    if (becomingVisible)
    {
        openScroll = 0;
        openWheel = 0;
        LayoutOpenPanel(openWindow);
    }
    if (visible) {
        MoveWindow(openWindow, bounds.left, bounds.top, bounds.right - bounds.left, bounds.bottom - bounds.top, TRUE);
        if (!IsWindowVisible(openWindow)) RefreshOpenView(openWindow, true);
    } else if (IsWindowVisible(openWindow)) {
        SaveOpenView();
        if (termsWindow) DestroyWindow(termsWindow);
        if (reportCurrencyWindow) DestroyWindow(reportCurrencyWindow);
        if (logSettingsWindow) DestroyWindow(logSettingsWindow);
        if (GetFocus() == openWindow || IsChild(openWindow, GetFocus())) SetFocus(owner);
    }
    if (IsWindowVisible(openWindow) != static_cast<BOOL>(visible)) ShowWindow(openWindow, visible ? SW_SHOW : SW_HIDE);
    if(becomingVisible) { RefreshVisiblePositions(); ScrollOpenPanel(openWindow,0); }
}
bool HandleOpenPerformanceMessage(MSG* message)
{
    if (reportCurrencyWindow && (message->hwnd == reportCurrencyWindow || IsChild(reportCurrencyWindow, message->hwnd))) return IsDialogMessageW(reportCurrencyWindow, message) != FALSE;
    if (logSettingsWindow && (message->hwnd == logSettingsWindow || IsChild(logSettingsWindow, message->hwnd))) return IsDialogMessageW(logSettingsWindow, message) != FALSE;
    if (termsWindow && (message->hwnd == termsWindow || IsChild(termsWindow, message->hwnd))) return IsDialogMessageW(termsWindow, message) != FALSE;
    if (!openWindow || !IsWindowVisible(openWindow) || !(message->hwnd == openWindow || IsChild(openWindow, message->hwnd))) return false;
    return IsDialogMessageW(openWindow, message) != FALSE;
}
void SaveOpenPerformanceView() { if (openWindow) SaveOpenView(); }

void SetHistoryPerformanceVisible(HWND owner,bool visible,const RECT& bounds) {
    if(!historyPanel&&visible){WNDCLASSW c{};c.lpfnWndProc=HistoryPanelProc;c.hInstance=GetModuleHandleW(nullptr);c.lpszClassName=L"MCSTHistoryPanel";c.hCursor=LoadCursorW(nullptr,IDC_ARROW);c.hbrBackground=reinterpret_cast<HBRUSH>(COLOR_WINDOW+1);
        if(!RegisterClassW(&c)&&GetLastError()!=ERROR_CLASS_ALREADY_EXISTS)return;
        historyPanel=CreateWindowExW(WS_EX_CONTROLPARENT,c.lpszClassName,L"Performance History",WS_CHILD|WS_CLIPCHILDREN|WS_VSCROLL,bounds.left,bounds.top,bounds.right-bounds.left,bounds.bottom-bounds.top,owner,nullptr,c.hInstance,nullptr);
    }
    if(!historyPanel)return;
    const bool wasVisible=IsWindowVisible(historyPanel)!=FALSE;
    if(visible){RECT current{};GetWindowRect(historyPanel,&current);MapWindowPoints(nullptr,owner,reinterpret_cast<POINT*>(&current),2);
        if(current.left!=bounds.left||current.top!=bounds.top||current.right!=bounds.right||current.bottom!=bounds.bottom)MoveWindow(historyPanel,bounds.left,bounds.top,bounds.right-bounds.left,bounds.bottom-bounds.top,TRUE);
        if(!wasVisible){historyScroll=historyWheel=0;HistoryChoices(historyPanel);LayoutHistoryPanel(historyPanel);ReloadHistoryData(historyPanel);SaveHistoryView(historyPanel);}
    }else if(wasVisible){SaveHistoryView(historyPanel);if(GetFocus()==historyPanel||IsChild(historyPanel,GetFocus()))SetFocus(owner);}
    if(visible!=wasVisible)ShowWindow(historyPanel,visible?SW_SHOW:SW_HIDE);
}
bool HandleHistoryPerformanceMessage(MSG* message){return historyPanel&&IsWindowVisible(historyPanel)&&(message->hwnd==historyPanel||IsChild(historyPanel,message->hwnd))&&IsDialogMessageW(historyPanel,message)!=FALSE;}
void SaveHistoryPerformanceView(){if(historyPanel)SaveHistoryView(historyPanel);}

TrackerStatusSnapshot MakeReportingStatusSnapshot(TrackerStatusSnapshot snapshot,const std::wstring& dateOrder) {
    std::lock_guard<std::mutex> lock(guard);EnsureReportingSettings();
    if(reportingTarget.empty())return snapshot;
    try{if(!historicalFxLoaded){DB db;LoadHistoricalFx(db);}}
    catch(...){return snapshot;} // do not report a new valuation before Legacy MC is available
    for(auto& row:snapshot.accounts.rows)for(std::size_t col=2;col<row.size();++col)row[col]=ConvertReportMoney(row[col],L"");
    for(auto& row:snapshot.openPositions.rows)if(row.size()>6)row[6]=ConvertReportMoney(row[6],L"");
    const auto order=ParseTrackerDateOrder(dateOrder);
    for(auto& row:snapshot.positionHistory.rows)if(row.size()>7) {
        TrackerCalendarDate parsed{};
        if(TryParseTrackerCalendarDate(row[0],order,parsed))row[7]=ConvertReportMoney(row[7],date(parsed.year,parsed.month,parsed.day));
    }
    return snapshot;
}
std::wstring ReportingCurrencyNote(){std::lock_guard<std::mutex> lock(guard);EnsureReportingSettings();return FxReportNote();}
