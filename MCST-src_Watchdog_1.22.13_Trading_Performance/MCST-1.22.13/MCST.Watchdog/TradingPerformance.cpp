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
 }catch(...){cleanup();throw;}}
 void cleanup(){if(db&&close)close(db);if(dll)FreeLibrary(dll);}
 ~DB(){cleanup();}
 void sql(const char* s){if(exec(db,s,nullptr,nullptr,nullptr))throw std::runtime_error("SQLite statement failed");}
 void insert(const char* s,const std::vector<std::wstring>& vals){sqlite3_stmt* q=nullptr;if(prepare(db,s,-1,&q,nullptr))throw std::runtime_error("SQLite prepare failed");bool ok=true;for(size_t i=0;i<vals.size();++i)if(bind(q,int(i+1),vals[i].c_str(),-1,nullptr))ok=false;if(ok)ok=step(q)==101;finalize(q);if(!ok)throw std::runtime_error("SQLite insert failed");}
 std::vector<std::vector<std::wstring>> query(const char* s,int n){sqlite3_stmt* q=nullptr;if(prepare(db,s,-1,&q,nullptr))throw std::runtime_error("SQLite query failed");std::vector<std::vector<std::wstring>> rows;int rc;while((rc=step(q))==100){std::vector<std::wstring> r;for(int i=0;i<n;++i){auto p=static_cast<const wchar_t*>(column(q,i));r.emplace_back(p?p:L"");}rows.push_back(std::move(r));}finalize(q);if(rc!=101)throw std::runtime_error("SQLite read failed");return rows;}
};
std::wstring date(int y,int m,int d){wchar_t b[32];swprintf_s(b,L"%04d-%02d-%02d",y,m,d);return b;}
std::wstring raw(const std::vector<std::wstring>& r){std::wstring s;for(auto& c:r)s+=std::to_wstring(c.size())+L":"+c;return s;}
std::wstring now(){SYSTEMTIME t{};GetLocalTime(&t);wchar_t b[32];swprintf_s(b,L"%04d-%02d-%02d %02d:%02d:%02d",t.wYear,t.wMonth,t.wDay,t.wHour,t.wMinute,t.wSecond);return b;}
bool money(const std::wstring& s,double& v,std::wstring& c){c.clear();if(s.find(L'\u20ac')!=std::wstring::npos)c=L"EUR";else for(size_t i=0;i+2<s.size();++i)if(s[i]>=L'A'&&s[i]<=L'Z'&&s[i+1]>=L'A'&&s[i+1]<=L'Z'&&s[i+2]>=L'A'&&s[i+2]<=L'Z'){c=s.substr(i,3);break;}if(c.empty())return false;std::wstring n;for(auto ch:s)if((ch>=L'0'&&ch<=L'9')||ch==L'-'||ch==L'+'||ch==L'.'||ch==L',')n+=ch;auto p=n.find_last_of(L".,");std::wstring x;for(size_t i=0;i<n.size();++i){if(n[i]==L'.'||n[i]==L','){if(i==p)x+=L'.';}else x+=n[i];}wchar_t* e=nullptr;v=wcstod(x.c_str(),&e);return e!=x.c_str()&&!*e&&std::isfinite(v);}
HWND window=nullptr;
std::wstring text(HWND h,int id){wchar_t b[256]{};GetDlgItemTextW(h,id,b,256);return b;}
void report(HWND h){std::lock_guard<std::mutex> l(guard);std::wostringstream o;o<<status<<L"\r\nPROVISIONAL: reported Position History P/L; costs and event semantics unverified.\r\n";try{DB db;auto from=text(h,1),to=text(h,2),filter=text(h,3);TrackerCalendarDate a{},b{};if(!TryParseTrackerCalendarDate(from,TrackerDateOrder::YearMonthDay,a)||!TryParseTrackerCalendarDate(to,TrackerDateOrder::YearMonthDay,b)||from!=date(a.year,a.month,a.day)||to!=date(b.year,b.month,b.day)||from>to)throw std::runtime_error("Use valid YYYY-MM-DD dates");
 auto rows=db.query("SELECT profile,account,day,stamp,instrument,position,quantity,price,pl FROM history ORDER BY day,stamp",9);std::map<std::wstring,double> totals;size_t skipped=0;std::wostringstream details;for(auto& r:rows){if(r[2]<from||r[2]>to||(!filter.empty()&&filter!=r[1]))continue;double v;std::wstring c;if(money(r[8],v,c))totals[r[0]+L" / "+r[1]+L" / "+r[2].substr(0,7)+L" / "+c]+=v;else ++skipped;details<<r[3]<<L" | "<<r[0]<<L" | "<<r[1]<<L" | "<<r[4]<<L" | "<<r[5]<<L" | "<<r[6]<<L" | "<<r[7]<<L" | "<<r[8]<<L"\r\n";}
 o<<L"\r\nMONTHLY REPORTED P/L (not verified net profit)\r\n"<<std::fixed<<std::setprecision(2);for(auto& p:totals)o<<p.first<<L" : "<<p.second<<L"\r\n";o<<L"Unparsed or unknown currency rows: "<<skipped<<L"\r\n\r\nMONTHLY ACCOUNT SNAPSHOTS\r\n";for(auto& r:db.query("SELECT profile,account,month,captured,balance,equity FROM monthly ORDER BY month",6))if((filter.empty()||filter==r[1])&&r[2]>=from.substr(0,7)&&r[2]<=to.substr(0,7))o<<r[0]<<L" | "<<r[1]<<L" | "<<r[3]<<L" | Balance "<<r[4]<<L" | Equity "<<r[5]<<L"\r\n";o<<L"\r\nPOSITION HISTORY DETAILS\r\n"<<details.str();}catch(const std::exception& e){o<<L"\r\nError: "<<e.what();}SetDlgItemTextW(h,5,o.str().c_str());}
LRESULT CALLBACK proc(HWND h,UINT m,WPARAM w,LPARAM l){if(m==WM_CREATE){auto add=[&](const wchar_t* cls,const wchar_t* s,DWORD style,int x,int y,int width,int height,int id){return CreateWindowW(cls,s,WS_CHILD|WS_VISIBLE|style,x,y,width,height,h,reinterpret_cast<HMENU>(static_cast<INT_PTR>(id)),nullptr,nullptr);};add(L"STATIC",L"From / To (YYYY-MM-DD)",0,10,12,190,24,0);add(L"EDIT",(now().substr(0,4)+L"-01-01").c_str(),WS_BORDER,205,10,105,24,1);add(L"EDIT",now().substr(0,10).c_str(),WS_BORDER,320,10,105,24,2);add(L"STATIC",L"Account (blank = all)",0,435,12,155,24,0);add(L"EDIT",L"",WS_BORDER,595,10,145,24,3);add(L"BUTTON",L"Calculate",0,750,10,100,24,4);auto output=add(L"EDIT",L"",WS_BORDER|WS_VSCROLL|WS_HSCROLL|ES_MULTILINE|ES_READONLY|ES_AUTOHSCROLL,10,45,840,500,5);SendMessageW(output,EM_SETLIMITTEXT,0x7ffffffe,0);report(h);return 0;}if(m==WM_COMMAND&&LOWORD(w)==4){report(h);return 0;}if(m==WM_SIZE){MoveWindow(GetDlgItem(h,5),10,45,std::max(100,int(LOWORD(l))-20),std::max(100,int(HIWORD(l))-55),TRUE);return 0;}if(m==WM_DESTROY){window=nullptr;return 0;}return DefWindowProcW(h,m,w,l);}
}
void CollectTradingPerformance(const TrackerStatusSnapshot& s,const std::wstring& configured) noexcept {try{std::lock_guard<std::mutex> l(guard);if(!s.accounts.ok&&!s.positionHistory.ok){status=L"No fresh usable Accounts or Position History data";return;}DB db;auto stamp=now();db.sql("BEGIN IMMEDIATE");try{if(s.accounts.ok)for(auto& r:s.accounts.rows)if(r.size()>=4&&!r[0].empty()&&!r[1].empty()&&!r[2].empty()&&!r[3].empty())db.insert("INSERT OR IGNORE INTO monthly VALUES(?,?,?,?,?,?,?)",{r[0],r[1],stamp.substr(0,7),stamp,r[2],r[3],raw(r)});
 size_t skipped=0; if(s.positionHistory.ok){std::vector<std::wstring> dates;for(auto& r:s.positionHistory.rows)if(r.size()>=8)dates.push_back(r[0]);auto order=ParseTrackerDateOrder(configured);if(order==TrackerDateOrder::Auto)order=DetectTrackerDateOrder(dates,TrackerDateOrder::Auto);std::map<std::wstring,int> occurrences;for(auto& r:s.positionHistory.rows){TrackerCalendarDate d{};if(r.size()<8||r[1].empty()||r[2].empty()||!TryParseTrackerCalendarDate(r[0],order,d)){++skipped;continue;}auto occurrence=++occurrences[raw(r)];db.insert("INSERT OR IGNORE INTO history VALUES(?,?,?,?,?,?,?,?,?,?)",{r[1],r[2],date(d.year,d.month,d.day),r[0],r[3],r[4],r[5],r[6],r[7],std::to_wstring(occurrence)});}}db.sql("COMMIT");}catch(...){db.sql("ROLLBACK");throw;}status=L"Last collection: "+stamp+L" | Accounts: "+(s.accounts.ok?L"OK":L"unavailable")+L" | History: "+(s.positionHistory.ok?L"OK":L"unavailable")+L" | Skipped history rows: "+std::to_wstring(skipped)+L" | Orders: not implemented";
 }catch(...){std::lock_guard<std::mutex> l(guard);status=L"Trading database collection failed; existing monitoring unaffected";}}
void OpenTradingPerformance(HWND owner){if(window){SetForegroundWindow(window);return;}WNDCLASSW wc{};wc.lpfnWndProc=proc;wc.hInstance=GetModuleHandleW(nullptr);wc.lpszClassName=L"MCSTTradingPerformance";wc.hCursor=LoadCursor(nullptr,IDC_ARROW);wc.hbrBackground=reinterpret_cast<HBRUSH>(COLOR_WINDOW+1);RegisterClassW(&wc);window=CreateWindowW(wc.lpszClassName,L"Trading Performance - preliminary",WS_OVERLAPPEDWINDOW|WS_VISIBLE,CW_USEDEFAULT,CW_USEDEFAULT,890,650,owner,nullptr,wc.hInstance,nullptr);}
