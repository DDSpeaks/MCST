#define NOMINMAX
#include "TradingPerformance.h"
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
#include <commdlg.h>
#include "../MCST.Shared/TradingPerformancePolicy.h"
#include "../MCST.Shared/MonthlyChartPolicy.h"
namespace {
std::mutex guard;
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
 DB(){try{dll=LoadLibraryExW(L"winsqlite3.dll",nullptr,LOAD_LIBRARY_SEARCH_SYSTEM32);if(!dll)throw std::runtime_error("Windows SQLite unavailable");
 load(open,"sqlite3_open16");load(close,"sqlite3_close");load(exec,"sqlite3_exec");load(prepare,"sqlite3_prepare_v2");load(bind,"sqlite3_bind_text16");load(step,"sqlite3_step");load(finalize,"sqlite3_finalize");load(column,"sqlite3_column_text16");
 auto dir=std::filesystem::path(GetApplicationDirectory())/L"TradingData";std::filesystem::create_directories(dir);if(open((dir/L"TradingPerformance.db").c_str(),&db))throw std::runtime_error("Database open failed");
 sql("CREATE TABLE IF NOT EXISTS monthly(profile TEXT, account TEXT, month TEXT, captured TEXT, balance TEXT, equity TEXT, raw TEXT, PRIMARY KEY(profile,account,month)); CREATE TABLE IF NOT EXISTS history(profile TEXT,account TEXT,day TEXT,stamp TEXT,instrument TEXT,position TEXT,quantity TEXT,price TEXT,pl TEXT,occurrence TEXT,PRIMARY KEY(profile,account,stamp,instrument,position,quantity,price,pl,occurrence));");
 sql("CREATE INDEX IF NOT EXISTS history_day_stamp ON history(day,stamp);");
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
#include "MonthlyChart.inl"

void report(HWND h){
 std::lock_guard<std::mutex> l(guard);std::wostringstream o;
 std::vector<std::vector<std::wstring>> chartRows;std::wstring chartFrom,chartTo,chartAccount,chartProfile;bool chartReady=false;
 o<<L"TRADING PERFORMANCE\r\n"<<status<<L"\r\n\r\n";
 o<<L"Reported Position History P/L is provisional, not verified net profit. No FX conversion. Costs and event semantics are unverified.\r\nOnly history exposed by MC and collected by Watchdog is included. Check the MC history date filter; complete monthly coverage is not certified.\r\n";
 try{
  DB db;auto from=text(h,1),to=text(h,2),account=text(h,3),profile=text(h,6);TrackerCalendarDate a{},b{};
  if(!TryParseTrackerCalendarDate(from,TrackerDateOrder::YearMonthDay,a)||!TryParseTrackerCalendarDate(to,TrackerDateOrder::YearMonthDay,b)||from!=date(a.year,a.month,a.day)||to!=date(b.year,b.month,b.day)||from>to)throw std::runtime_error("Use valid From/To dates in YYYY-MM-DD order (From <= To)");
  const auto matches=[&](const std::wstring& p,const std::wstring& ac){return (account.empty()||account==ac)&&(profile.empty()||profile==p);};
  using Key=std::tuple<std::wstring,std::wstring,std::wstring,std::wstring>;
  std::map<Key,std::int64_t> totals;std::map<Key,bool> overflow;
  std::size_t skipped=0,selected=0;std::wostringstream details;
  chartRows=db.query("SELECT profile,account,day,stamp,instrument,position,quantity,price,pl FROM history WHERE day>=? AND day<=? AND (?='' OR account=?) AND (?='' OR profile=?) ORDER BY day,stamp",9,{from,to,account,account,profile,profile});
  chartFrom=from;chartTo=to;chartAccount=account;chartProfile=profile;chartReady=true;
  for(const auto& r:chartRows){
   if(r[2]<from||r[2]>to||!matches(r[0],r[1]))continue;
   ++selected;std::int64_t cents=0;std::wstring currency;
   if(mcst::ParseReportedMoney(r[8],currency,cents)){
    const Key key{r[0],r[1],r[2].substr(0,7),currency};
    if(!overflow[key]&&!mcst::AddReportedMoney(totals[key],cents))overflow[key]=true;
   }else ++skipped;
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
 if(chartReady)SetMonthlyChartData(h,chartRows,chartFrom,chartTo,chartAccount,chartProfile,rendered);
 else ClearMonthlyChart(h,L"Chart unavailable. Correct the error in the report below and refresh.",rendered);
}
void saveReport(HWND h){
 std::wstring path(32768,L'\0');const std::wstring name=chartView.selectedMonth.empty()?L"MCST-Monthly-Performance.txt":L"MCST-Monthly-Events-"+chartView.selectedMonth+L".txt";std::copy(name.begin(),name.end(),path.begin());
 OPENFILENAMEW dialog{};dialog.lStructSize=sizeof(dialog);dialog.hwndOwner=h;dialog.lpstrFile=path.data();dialog.nMaxFile=static_cast<DWORD>(path.size());dialog.lpstrDefExt=L"txt";dialog.lpstrFilter=L"Text files\0*.txt\0All files\0*.*\0\0";dialog.Flags=OFN_OVERWRITEPROMPT|OFN_PATHMUSTEXIST|OFN_NOCHANGEDIR;
 if(!GetSaveFileNameW(&dialog)){if(CommDlgExtendedError())MessageBoxW(h,L"Could not open the save dialog.",L"Trading Performance",MB_OK|MB_ICONERROR);return;}
 const int n=GetWindowTextLengthW(GetDlgItem(h,5));std::wstring value(static_cast<std::size_t>(n)+1,L'\0');GetWindowTextW(GetDlgItem(h,5),value.data(),n+1);value.resize(n);
 const int bytes=WideCharToMultiByte(CP_UTF8,WC_ERR_INVALID_CHARS,value.data(),n,nullptr,0,nullptr,nullptr);
 if(n&&bytes<=0){MessageBoxW(h,L"Could not encode report as UTF-8.",L"Trading Performance",MB_OK|MB_ICONERROR);return;}
 std::string encoded(static_cast<std::size_t>(bytes),'\0');WideCharToMultiByte(CP_UTF8,WC_ERR_INVALID_CHARS,value.data(),n,encoded.data(),bytes,nullptr,nullptr);
 std::ofstream file(std::filesystem::path(path.c_str()),std::ios::binary|std::ios::trunc);file.write("\xEF\xBB\xBF",3);file.write(encoded.data(),encoded.size());file.flush();const bool good=static_cast<bool>(file);file.close();
 MessageBoxW(h,good&&!file.fail()?L"Monthly report saved.":L"Report write failed or was incomplete. Try another location.",L"Trading Performance",MB_OK);
}

LRESULT CALLBACK proc(HWND h,UINT m,WPARAM w,LPARAM l){
 if(m==WM_CREATE){
  chartView=MonthlyChartView{};
  auto add=[&](const wchar_t* cls,const wchar_t* title,DWORD style,int x,int y,int width,int height,int id){return CreateWindowW(cls,title,WS_CHILD|WS_VISIBLE|style,x,y,width,height,h,reinterpret_cast<HMENU>(static_cast<INT_PTR>(id)),nullptr,nullptr);};
  add(L"STATIC",L"From / To (YYYY-MM-DD)",0,10,12,190,24,0);
  add(L"EDIT",(now().substr(0,4)+L"-01-01").c_str(),WS_BORDER|WS_TABSTOP,205,10,105,24,1);
  add(L"EDIT",now().substr(0,10).c_str(),WS_BORDER|WS_TABSTOP,320,10,105,24,2);
  add(L"STATIC",L"Account (blank = all)",0,435,12,155,24,0);
  add(L"EDIT",L"",WS_BORDER|WS_TABSTOP,595,10,145,24,3);
  add(L"STATIC",L"Broker/profile (blank = all)",0,10,45,190,24,0);
  add(L"EDIT",L"",WS_BORDER|WS_TABSTOP,205,42,220,24,6);
  add(L"BUTTON",L"Refresh / Calculate",WS_TABSTOP,440,42,150,26,4);
  add(L"BUTTON",L"Save current view...",WS_TABSTOP,605,42,145,26,7);
  add(L"BUTTON",L"Full report",WS_TABSTOP,765,42,115,26,kMonthlyFull);
  add(L"STATIC",L"Chart series:",0,10,81,150,24,0);
  add(L"COMBOBOX",L"",CBS_DROPDOWNLIST|WS_VSCROLL|WS_TABSTOP,170,76,480,240,kMonthlySeries);
  add(L"BUTTON",L"< Previous 12",WS_TABSTOP,665,76,110,26,kMonthlyPrevious);
  add(L"BUTTON",L"Next 12 >",WS_TABSTOP,790,76,90,26,kMonthlyNext);
  add(L"STATIC",L"",0,10,109,900,22,kMonthlyNote);
  add(L"MCSTMonthlyPnlChart",L"",WS_BORDER,10,134,940,280,kMonthlyChart);
  auto output=add(L"EDIT",L"",WS_BORDER|WS_VSCROLL|WS_HSCROLL|ES_MULTILINE|ES_READONLY|ES_AUTOHSCROLL|ES_AUTOVSCROLL,10,424,940,240,5);
  SendMessageW(output,EM_SETLIMITTEXT,0x7ffffffe,0);LayoutMonthlyPerformance(h);report(h);return 0;
 }
 if(m==WM_COMMAND){
  const auto id=LOWORD(w),notice=HIWORD(w);
  if(id==4&&notice==BN_CLICKED){report(h);return 0;}
  if(id==7&&notice==BN_CLICKED){saveReport(h);return 0;}
  if((id==1||id==2||id==3||id==6)&&notice==EN_CHANGE&&!chartView.fullReport.empty()){chartView.dirty=true;ChartButtons(h);return 0;}
  if(id==kMonthlySeries&&notice==CBN_SELCHANGE){
   const auto selected=SendDlgItemMessageW(h,kMonthlySeries,CB_GETCURSEL,0,0);
   if(selected>=0&&static_cast<std::size_t>(selected)<chartView.data.series.size()){chartView.series=static_cast<std::size_t>(selected);ResetMonthlySeries(h,false);SetDlgItemTextW(h,5,chartView.fullReport.c_str());}return 0;
  }
  if((id==kMonthlyPrevious||id==kMonthlyNext)&&notice==BN_CLICKED){
   if(id==kMonthlyPrevious)chartView.start=chartView.start>kMonthlyPageSize?chartView.start-kMonthlyPageSize:0;
   else {const auto last=chartView.buckets.size()>kMonthlyPageSize?chartView.buckets.size()-kMonthlyPageSize:0;chartView.start=(std::min)(last,chartView.start+kMonthlyPageSize);}
   ResetMonthlySeries(h,true);SetDlgItemTextW(h,5,chartView.fullReport.c_str());return 0;
  }
  if(id==kMonthlyFull&&notice==BN_CLICKED){chartView.selectedMonth.clear();SetDlgItemTextW(h,5,chartView.fullReport.c_str());InvalidateRect(GetDlgItem(h,kMonthlyChart),nullptr,TRUE);return 0;}
 }
 if(m==WM_GETMINMAXINFO){auto* info=reinterpret_cast<MINMAXINFO*>(l);info->ptMinTrackSize.x=960;info->ptMinTrackSize.y=640;return 0;}
 if(m==WM_SIZE){LayoutMonthlyPerformance(h);return 0;}
 if(m==WM_DESTROY){chartView=MonthlyChartView{};window=nullptr;return 0;}
 return DefWindowProcW(h,m,w,l);
}

}
void CollectTradingPerformance(const TrackerStatusSnapshot& s,const std::wstring& configured) noexcept {
 try{
  std::lock_guard<std::mutex> l(guard);
  if(!s.accounts.ok&&!s.positionHistory.ok){status=L"Accounts unavailable: "+s.accounts.diagnostic+L" | Position History unavailable: "+s.positionHistory.diagnostic+L". Run Test Tracker and confirm all four pages to enable History. Existing stored records remain available.";return;}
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
  status+=L"\r\nOrders reader is not implemented. Account snapshots update when values or the local date change.";
 }catch(const std::exception& e){std::lock_guard<std::mutex> l(guard);const std::string error=e.what();status=L"Trading database collection failed: "+std::wstring(error.begin(),error.end())+L". Existing monitoring is unaffected.";}
 catch(...){std::lock_guard<std::mutex> l(guard);status=L"Trading database collection failed; existing monitoring unaffected";}
}

void OpenTradingPerformance(HWND owner){
 if(window){SetForegroundWindow(window);return;}
 WNDCLASSW chart{};chart.lpfnWndProc=MonthlyChartProc;chart.hInstance=GetModuleHandleW(nullptr);chart.lpszClassName=L"MCSTMonthlyPnlChart";chart.hCursor=LoadCursor(nullptr,IDC_HAND);chart.hbrBackground=reinterpret_cast<HBRUSH>(COLOR_WINDOW+1);RegisterClassW(&chart);
 WNDCLASSW wc{};wc.lpfnWndProc=proc;wc.hInstance=GetModuleHandleW(nullptr);wc.lpszClassName=L"MCSTTradingPerformance";wc.hCursor=LoadCursor(nullptr,IDC_ARROW);wc.hbrBackground=reinterpret_cast<HBRUSH>(COLOR_WINDOW+1);RegisterClassW(&wc);
 RECT work{0,0,1044,764};SystemParametersInfoW(SPI_GETWORKAREA,0,&work,0);
 const int width=(std::max)(960,(std::min)(1120,static_cast<int>(work.right-work.left)-24));
 const int height=(std::max)(640,(std::min)(860,static_cast<int>(work.bottom-work.top)-24));
 window=CreateWindowW(wc.lpszClassName,L"Trading Performance - monthly chart and events",WS_OVERLAPPEDWINDOW|WS_VISIBLE,CW_USEDEFAULT,CW_USEDEFAULT,width,height,owner,nullptr,wc.hInstance,nullptr);
}
