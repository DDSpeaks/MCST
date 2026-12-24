// Exercise actual collection/report code. Win32 and SQLite function dispatch are mocked.
#include "../MCST.Watchdog/TradingPerformance.cpp"
#include <iostream>
MCBridgeClient::~MCBridgeClient()=default;
bool MCBridgeClient::ConnectToProcess(DWORD,DWORD,std::wstring&){return false;}
bool MCBridgeClient::Request(mcbridge::Command,const std::string&,mcbridge::Status&,std::string&,std::wstring&){return false;}
std::wstring mockCellTitle, mockCellValue;
void ShowPerformanceCellDetail(HWND,const std::wstring& title,const std::wstring& value,POINT){mockCellTitle=title;mockCellValue=value;}
std::wstring GetApplicationDirectory(){return L"/tmp/mcst-monthly-component";}
std::map<std::wstring, std::wstring> preferenceIni;
std::wstring GetConfigPath(){return L"test.ini";}
namespace {
std::wstring MockPreferenceKey(const wchar_t* section,const wchar_t* key){
    return (std::wstring(section)==L"PerformanceHistory"||std::wstring(section)==L"Reporting")?std::wstring(section)+L"/"+std::wstring(key):std::wstring(key);
}
std::wstring ReadString(const std::wstring&,const wchar_t* section,const wchar_t* key,const wchar_t* fallback){
    const auto i=preferenceIni.find(MockPreferenceKey(section,key));return i==preferenceIni.end()?fallback:i->second;
}
}
namespace {
bool ReadBool(const std::wstring& path,const wchar_t* section,const wchar_t* key,bool fallback){
    const auto value=ReadString(path,section,key,fallback?L"true":L"false");
    return value==L"true"||value==L"1"||value==L"yes"||value==L"on";
}
}
bool preferenceWriteFails=false;
BOOL WritePrivateProfileStringW(const wchar_t* section,const wchar_t* key,const wchar_t* value,const wchar_t*){
    if(preferenceWriteFails)return FALSE;
    if (!key) return FALSE; // Successful cache flush has a zero result on Windows.
    preferenceIni[MockPreferenceKey(section,key)]=value;
    return TRUE;
}
#include "../MCST.Watchdog/TradingPerformancePreferences.inl"

namespace {
struct sqlite3 {};
struct sqlite3_stmt {std::string sql;std::vector<std::wstring> values;std::vector<std::vector<std::wstring>> rows;std::size_t position=0;};
using Rows=std::vector<std::vector<std::wstring>>;
std::map<std::vector<std::wstring>,std::vector<std::wstring>> firstRows,lastRows;
Rows historyRows;
std::map<std::vector<std::wstring>,std::vector<std::wstring>> reportingFxRows;
std::map<std::wstring,std::vector<std::wstring>> ecbReferenceRows;
std::map<std::vector<std::wstring>,std::vector<std::wstring>> ecbValuationRows;
std::map<std::wstring,std::wstring> ecbMetaRows;
std::set<std::vector<std::wstring>> scopeCatalog;
std::map<std::vector<std::wstring>, std::vector<std::wstring>> performanceSampleRows;
int mockOpen(const void*,sqlite3** db){*db=new sqlite3;return 0;}
int mockClose(sqlite3* db){delete db;return 0;}
int mockExec(sqlite3*,const char* sql,int(*)(void*,int,char**,char**),void*,char**){if(std::string(sql).find("SELECT * FROM monthly")!=std::string::npos)for(const auto& r:firstRows)lastRows.emplace(r);return 0;}
int mockPrepare(sqlite3*,const char* sql,int,sqlite3_stmt** q,const char**){*q=new sqlite3_stmt;(*q)->sql=sql;return 0;}
int mockBind(sqlite3_stmt* q,int i,const void* p,int,void(*)(void*)){q->values.resize(static_cast<std::size_t>(i));q->values[static_cast<std::size_t>(i-1)]=static_cast<const wchar_t*>(p);return 0;}
int mockStep(sqlite3_stmt* q){
 const auto& sql=q->sql;const auto& v=q->values;
 if(sql.find("SELECT ")==0){
  if(q->position==0){
   if(sql.find("FROM reporting_fx_v1")!=std::string::npos){for(const auto& item:reportingFxRows)q->rows.push_back({item.second[0],item.second[1],item.second[2],item.second[3]});}
   else if(sql.find("FROM ecb_reference_v1")!=std::string::npos){for(const auto& item:ecbReferenceRows)q->rows.push_back({item.second[1],item.second[2],item.second[4]});}
   else if(sql.find("FROM ecb_meta_v1")!=std::string::npos){const auto key=sql.find("full_history")!=std::string::npos?L"full_history":L"last_fetch_utc";const auto it=ecbMetaRows.find(key);if(it!=ecbMetaRows.end())q->rows.push_back({it->second});}
   else if(sql.find("FROM performance_scope_catalog")!=std::string::npos){for(const auto& r:scopeCatalog)q->rows.push_back(r);}
   else if(sql.find("SELECT DISTINCT profile,account,currency FROM performance_samples")!=std::string::npos){std::set<std::vector<std::wstring>> choices;for(const auto& item:performanceSampleRows)choices.insert({item.second[0],item.second[1],item.second[2]});for(const auto& r:choices)q->rows.push_back(r);}
   else if(sql.find("SELECT DISTINCT profile,account,pl FROM history")!=std::string::npos){std::set<std::vector<std::wstring>> choices;for(const auto& r:historyRows)choices.insert({r[0],r[1],r[8]});for(const auto& r:choices)q->rows.push_back(r);}
   else if(sql.find("SELECT DISTINCT profile,account,equity FROM monthly_latest")!=std::string::npos){for(const auto& item:lastRows)q->rows.push_back({item.second[0],item.second[1],item.second[5]});}
   else if(sql.find("FROM performance_samples")!=std::string::npos) {
    for(const auto& item:performanceSampleRows) {
     const auto& row=item.second;
     if(v.size()==4&&row[0]==v[0]&&row[1]==v[1]&&row[3]>=v[2]&&row[3]<v[3])q->rows.push_back({row[3],row[4],row[5],row[6],row[2],row[7]});
     else if(v.size()>=5 && row[0]==v[0]&&row[1]==v[1]&&row[2]==v[2]&&row[3]>=v[3]&&row[3]<v[4])
      q->rows.push_back({row[3],row[4],row[5],row[6],row[7]});
    }
   }
   else if(sql.find("FROM history")!=std::string::npos)for(const auto& row:historyRows)q->rows.emplace_back(row.begin(),row.begin()+9);
   else {const auto& source=sql.find("monthly_latest")!=std::string::npos?lastRows:firstRows;for(const auto& row:source)q->rows.emplace_back(row.second.begin(),row.second.begin()+6);}
  }
  if(q->position>=q->rows.size())return 101;
  ++q->position;return 100;
 }
 if(sql.find("INSERT OR IGNORE INTO reporting_fx_v1")==0)reportingFxRows.emplace(std::vector<std::wstring>{v[0],v[1],v[2]},v);
 else if(sql.find("INSERT OR IGNORE INTO ecb_reference_v1")==0)ecbReferenceRows.emplace(v[1],v);
 else if(sql.find("INSERT OR IGNORE INTO ecb_valuation_v1")==0)ecbValuationRows.emplace(std::vector<std::wstring>{v[0],v[1],v[2],v[6]},v);
 else if(sql.find("INSERT OR REPLACE INTO ecb_meta_v1")==0)ecbMetaRows[v[0]]=v[1];
 else if(sql.find("INSERT OR IGNORE INTO performance_scope_catalog")==0)scopeCatalog.insert(v);
 else if(sql.find("INSERT OR IGNORE INTO monthly") == 0){auto& dest=sql.find("monthly_latest")!=std::string::npos?lastRows:firstRows;dest.emplace(std::vector<std::wstring>{v[0],v[1],v[2]},v);}
 else if(sql.find("UPDATE monthly_latest")==0){auto& old=lastRows[{v[4],v[5],v[6]}];if(old[6]!=v[7]||old[3].substr(0,10)!=v[8])old={v[4],v[5],v[6],v[0],v[1],v[2],v[3]};}
 else if(sql.find("INSERT OR REPLACE INTO performance_samples")==0)performanceSampleRows[{v[0],v[1],v[2],v[3]}]=v;
 else if(sql.find("INSERT OR IGNORE INTO history")==0&&std::find(historyRows.begin(),historyRows.end(),v)==historyRows.end())historyRows.push_back(v);
 return 101;
}
int mockFinalize(sqlite3_stmt* q){delete q;return 0;}
const void* mockColumn(sqlite3_stmt* q,int i){return q->rows[q->position-1][static_cast<std::size_t>(i)].c_str();}
}
// Seed worker state for legacy UI tests which inject a snapshot directly.
void SeedOpenContinuityForTest(){
 openCaptured=now();openReadTick=GetTickCount64();openContinuity={};openKnownViews.clear();ObserveOpenPositionRead(openLatest);
 for(const auto& scope:OpenSeriesList(openLatest))if(OpenAccountReady(scope)){
  const auto view=BuildOpenViewWithLogs(openLatest,openLatestOrders,OpenTerms(openLatest),scope);
  if(view.current.Complete())openKnownViews[scope]={view,openCaptured};
 }
}
int main(){
 const auto check=[](bool ok,const char* why){if(!ok)throw std::runtime_error(why);};
 mockLoadLibrary=true;
 mockProcAddresses={{"sqlite3_open16",reinterpret_cast<void*>(mockOpen)},{"sqlite3_close",reinterpret_cast<void*>(mockClose)},{"sqlite3_exec",reinterpret_cast<void*>(mockExec)},{"sqlite3_prepare_v2",reinterpret_cast<void*>(mockPrepare)},{"sqlite3_bind_text16",reinterpret_cast<void*>(mockBind)},{"sqlite3_step",reinterpret_cast<void*>(mockStep)},{"sqlite3_finalize",reinterpret_cast<void*>(mockFinalize)},{"sqlite3_column_text16",reinterpret_cast<void*>(mockColumn)}};
 TrackerStatusSnapshot snapshot;snapshot.accounts.ok=snapshot.positionHistory.ok=true;
 snapshot.accounts.rows={{L"Saxo",L"A1",L"EUR 1000",L"EUR 1001"},{L"Other",L"A1",L"USD 2000",L"USD 2001"}};
 const std::vector<std::wstring> trade={L"30/11/2026 12:00",L"Saxo",L"A1",L"AAOI",L"Flat",L"1",L"10.00",L"USD 0.10"};
 snapshot.positionHistory.rows={trade,trade};auto row=trade;row[0]=L"30/11/2026 13:00";row[7]=L"USD 0.20";snapshot.positionHistory.rows.push_back(row);
 row[0]=L"30/11/2026 14:00";row[7]=L"EUR -20,00";snapshot.positionHistory.rows.push_back(row);
 row[0]=L"30/11/2026 15:00";row[7]=L"$5.00";snapshot.positionHistory.rows.push_back(row);
 row[1]=L"Other";row[7]=L"USD 5.00";snapshot.positionHistory.rows.push_back(row);
 row[1]=L"Saxo";row[0]=L"30/11/2026 16:00";row[7]=L"$1$2";snapshot.positionHistory.rows.push_back(row);
 CollectTradingPerformance(snapshot,L"DMY");CollectTradingPerformance(snapshot,L"DMY");
 check(historyRows.size()==7,"Repeated snapshots double counted or collapsed identical trades");
 check(std::count_if(historyRows.begin(),historyRows.end(),[](const auto& r){return r[8]==L"$5.00";})==1,"Read-time USD normalization modified stored event identity");
 snapshot.accounts.rows[0][2]=L"EUR 1100";snapshot.accounts.rows[0][3]=L"EUR 1110";CollectTradingPerformance(snapshot,L"DMY");
 check(firstRows[{L"Saxo",L"A1",L"2026-11"}][4]==L"EUR 1000"&&lastRows[{L"Saxo",L"A1",L"2026-11"}][4]==L"EUR 1100","First/last monthly snapshot corrupted");
 MockWindow window;InitializeMonthlyPanel(&window);SetDlgItemTextW(&window,1,L"2026-11-01");SetDlgItemTextW(&window,2,L"2026-11-30");SetDlgItemTextW(&window,3,L"A1");SetDlgItemTextW(&window,6,L"Saxo");report(&window);
 auto output=GetDlgItem(&window,5)->text;
 check(output.find(L"Saxo | A1 | USD | 5.40")!=std::wstring::npos&&output.find(L"Saxo | A1 | EUR | -20.00")!=std::wstring::npos,"Monthly cents/currency totals incorrect");
 check(output.find(L"PARTIAL TOTALS")!=std::wstring::npos&&output.find(L"EUR 1000")!=std::wstring::npos&&output.find(L"EUR 1100")!=std::wstring::npos,"Partial or account snapshot status missing");
 // Use the real series-change, paint, click and paging event paths with a cached chart snapshot.
 std::size_t usdSeries=0;while(usdSeries<chartView.data.series.size()&&chartView.data.series[usdSeries].currency!=L"USD")++usdSeries;
 check(usdSeries<chartView.data.series.size(),"USD chart series missing");
 SendDlgItemMessageW(&window,kMonthlySeries,CB_SETCURSEL,usdSeries,0);
 const auto command=[&](unsigned id,unsigned notice){proc(&window,WM_COMMAND,id|(static_cast<WPARAM>(notice)<<16),0);};
 command(kMonthlySeries,CBN_SELCHANGE);
 auto child=GetDlgItem(&window,kMonthlyChart);child->parent=&window;child->width=800;child->height=300;
 MonthlyChartProc(child,WM_PAINT,0,0);
 check(!chartView.layout.bars.empty()&&std::find(mockDrawTexts.begin(),mockDrawTexts.end(),L"+5.40*")!=mockDrawTexts.end(),"Chart paint omitted the exact partial bar value");
 check(std::find(mockColoredText.begin(),mockColoredText.end(),std::make_pair(std::wstring(L"+5.40*"),RGB(36,117,68)))!=mockColoredText.end(),"Positive bar label is not green");
 const auto labelData=chartView.data;
 const auto labelSeries=chartView.series;
 for(std::size_t i=0;i<chartView.data.series.size();++i)if(chartView.data.series[i].currency==L"EUR")chartView.series=i;
 ResetMonthlySeries(&window,false);MonthlyChartProc(child,WM_PAINT,0,0);
 check(std::find(mockColoredText.begin(),mockColoredText.end(),std::make_pair(std::wstring(L"-20.00*"),RGB(176,59,53)))!=mockColoredText.end(),"Negative bar label is not red");
 chartView.data=labelData;chartView.series=labelSeries;ResetMonthlySeries(&window,false);MonthlyChartProc(child,WM_PAINT,0,0);
 const auto bar=chartView.layout.bars[0];const int x=(bar.hitLeft+bar.hitRight)/2,y=(bar.hitTop+bar.hitBottom)/2;
 MonthlyChartProc(child,WM_LBUTTONDOWN,0,static_cast<LPARAM>(x|(y<<16)));
 auto drillText=chartView.detailText;
 check(chartView.selectedMonth==L"2026-11"&&drillText.find(L"USD 5.40")!=std::wstring::npos&&chartView.tableRows.size()==4&&chartView.detailReconciled,"Bar click did not reconcile with month events");
 check(drillText.find(L"EUR -20")==std::wstring::npos&&drillText.find(L"$1$2")==std::wstring::npos,"Month drill includes unrelated amounts");
 check(chartView.tableRows[0][4]==L"Unavailable"&&chartView.tableRows[0][5]==L"+0.10","Entry value or result column moved incorrectly");
 check(drillText.find(L"Entry value (native)")!=std::wstring::npos,"Month export lacks entry values");
 check(drillText.find(L"\tSide\t")!=std::wstring::npos&&chartView.tableRows[0].size()==6,"Side column missing from table/export");
 check(drillText.find(L"Flat")==std::wstring::npos,"Flat status leaked into the month table export");
 check(chartView.tableRows[0][2]==L"Unavailable","Invalid Flat with nonzero quantity was assigned a direction");
 check(GetDlgItem(&window,kMonthlyTable)->virtualCount==4&&!GetDlgItem(&window,5)->visible,"Native table is not the default detail view");
 NMLVDISPINFOW display{};display.hdr.idFrom=kMonthlyTable;display.hdr.code=LVN_GETDISPINFOW;
 display.item.mask=LVIF_TEXT;display.item.iItem=0;display.item.iSubItem=1;
 proc(&window,WM_NOTIFY,0,reinterpret_cast<LPARAM>(&display));
 check(display.item.pszText&&std::wstring(display.item.pszText)==L"AAOI","Virtual table did not return selected event");
 NMLISTVIEW sort{};sort.hdr.idFrom=kMonthlyTable;sort.hdr.code=LVN_COLUMNCLICK;sort.iSubItem=5;
 proc(&window,WM_NOTIFY,0,reinterpret_cast<LPARAM>(&sort));
 check(chartView.tableCents[chartView.tableOrder.back()]==500,"Result sorting is not numeric");
 PaintMonthlyPanel(&window,reinterpret_cast<HDC>(1));
 check(std::find(mockDrawTexts.begin(),mockDrawTexts.end(),L"2026")!=mockDrawTexts.end(),"Large year caption missing");
 const auto originalDirectory=std::filesystem::current_path();std::filesystem::current_path(GetApplicationDirectory());
 command(7,BN_CLICKED);
 std::ifstream savedMonth("MCST-Monthly-Events-2026-11.txt",std::ios::binary);std::string savedText((std::istreambuf_iterator<char>(savedMonth)),std::istreambuf_iterator<char>());
 check(savedText.substr(0,3)=="\xEF\xBB\xBF"&&savedText.find("MONTH EVENTS: 2026-11")!=std::string::npos&&savedText.find("USD 5.40")!=std::string::npos,"Save current view exported a full report instead of the selected month");
 savedMonth.close();std::filesystem::current_path(originalDirectory);
 const auto selectedBeforeReport=chartView.selectedMonth;
 const auto rowsBeforeReport=chartView.tableRows;
 const auto orderBeforeReport=chartView.tableOrder;
 const auto seriesBeforeReport=chartView.series;
 command(kMonthlyFull,BN_CLICKED);check(GetDlgItem(&window,5)->text==chartView.fullReport&&chartView.fullReportVisible&&!GetDlgItem(&window,kMonthlyTable)->visible,"Full report did not return from drill");
 check(GetDlgItem(&window,kMonthlyReturn)->visible&&GetDlgItem(&window,kMonthlyFull)->text==L"Return to trade table","Diagnostic return controls are unclear or missing");
 for(int repaint=0;repaint<40;++repaint){
  mockBackgroundMode=TRANSPARENT;mockBackgroundColor=RGB(250,0,0);
  const auto brush=proc(&window,WM_CTLCOLORSTATIC,reinterpret_cast<WPARAM>(reinterpret_cast<HDC>(1)),reinterpret_cast<LPARAM>(GetDlgItem(&window,5)));
  check(mockBackgroundMode==OPAQUE&&mockBackgroundColor==GetSysColor(COLOR_WINDOW)&&brush==reinterpret_cast<LRESULT>(GetSysColorBrush(COLOR_WINDOW)),"Report repaint used a transparent or mismatched background");
 }
 proc(&window,WM_CTLCOLORSTATIC,reinterpret_cast<WPARAM>(reinterpret_cast<HDC>(1)),reinterpret_cast<LPARAM>(GetDlgItem(&window,kMonthlyNote)));
 check(mockBackgroundMode==TRANSPARENT,"Report background fix changed static label rendering");
 command(kMonthlyReturn,BN_CLICKED);
 check(!chartView.fullReportVisible&&GetDlgItem(&window,kMonthlyTable)->visible&&!GetDlgItem(&window,5)->visible&&!GetDlgItem(&window,kMonthlyReturn)->visible,"Explicit return did not restore the table");
 check(chartView.selectedMonth==selectedBeforeReport&&chartView.series==seriesBeforeReport&&chartView.tableRows==rowsBeforeReport&&chartView.tableOrder==orderBeforeReport,"Return changed month, series, rows or sorting");
 check(GetDlgItem(&window,kMonthlyFull)->text==L"Show diagnostic report"&&GetFocus()==GetDlgItem(&window,kMonthlyTable),"Return did not restore table focus/button text");
 const auto printDocument=BuildClosedPrintDocument();
 check(printDocument.find(L"<h1>Closed Positions</h1>")!=std::wstring::npos&&printDocument.find(L"Selected month total:")!=std::wstring::npos,"Closed print report is incomplete");
 const int beforePrint=mockShellOpenCount;
 command(kMonthlyPrint,BN_CLICKED);
 check(mockShellOpenCount==beforePrint+1&&chartView.tableRows==rowsBeforeReport&&chartView.tableOrder==orderBeforeReport,"Closed print changed selection/order or did not open preview");
 for(int repeat=0;repeat<3;++repeat){command(kMonthlyFull,BN_CLICKED);command(kMonthlyReturn,BN_CLICKED);}
 check(chartView.tableRows==rowsBeforeReport&&chartView.tableOrder==orderBeforeReport&&!chartView.fullReportVisible,"Repeated report/table switches lost table state");
 command(kMonthlyFull,BN_CLICKED);

 std::filesystem::current_path(GetApplicationDirectory());command(7,BN_CLICKED);
 std::ifstream savedFull("MCST-Monthly-Performance.txt",std::ios::binary);
 const std::string fullText((std::istreambuf_iterator<char>(savedFull)),std::istreambuf_iterator<char>());
 check(fullText.find("CLOSED POSITIONS")!=std::string::npos&&fullText.find("MONTHLY ACCOUNT SNAPSHOTS")!=std::string::npos,"Full report export saved month detail instead");
 savedFull.close();std::filesystem::current_path(originalDirectory);

 SetDlgItemTextW(&window,1,L"2026-10-01");command(1,EN_CHANGE);check(chartView.dirty,"Edited filters left an unmarked stale chart");
 ShowMonthlyDrill(&window,0);check(chartView.detailText.find(L"2026-11-01 through 2026-11-30")!=std::wstring::npos,"Drill mixed edited filters with old chart data");
 SetDlgItemTextW(&window,1,L"2026-11-01");
 Rows chartRows;for(const auto& row:historyRows)chartRows.emplace_back(row.begin(),row.begin()+9);NormalizeHistoryMoney(chartRows);
 SetMonthlyChartData(&window,chartRows,L"2025-01-01",L"2026-11-30",L"A1",L"Saxo",L"cached report");
 check(chartView.start==12&&GetDlgItem(&window,kMonthlyPrevious)->enabled,"Recent-page default/paging state wrong");
 command(kMonthlyPrevious,BN_CLICKED);check(chartView.start==0,"Previous month page failed");
 command(kMonthlyNext,BN_CLICKED);check(chartView.start==12&&!GetDlgItem(&window,kMonthlyNext)->enabled,"Next month page failed");
 window.width=960;window.height=640;LayoutMonthlyPerformance(&window);
 check(child->y+child->height<GetDlgItem(&window,5)->y&&monthlyContentHeight>=870,"Chart/report overlap or missing scroll extent");
 ScrollMonthlyPanel(&window,100000);
 check(monthlyScroll==monthlyContentHeight-640&&GetDlgItem(&window,kMonthlyTable)->y>=0&&monthlyTotalRect.bottom<=640,"Embedded bottom content is unreachable");
 ScrollMonthlyPanel(&window,0);
 check(monthlyScroll==0&&GetDlgItem(&window,1)->y>=0,"Cannot return to filters");
 window.width=840;window.height=220;LayoutMonthlyPerformance(&window);ScrollMonthlyPanel(&window,100000);
 check(monthlyTotalRect.bottom<=220&&GetDlgItem(&window,kMonthlyTable)->width<=840,"Small VPS viewport clips result content");
 ScrollMonthlyPanel(&window,0);
 window.width=window.height=0;

 SetDlgItemTextW(&window,6,L"Other");report(&window);output=GetDlgItem(&window,5)->text;
 check(output.find(L"Other | A1 | USD | 5.00")!=std::wstring::npos&&output.find(L"USD | 5.40")==std::wstring::npos,"Profile filter mixed accounts");
 SetDlgItemTextW(&window,3,L"Missing");report(&window);output=GetDlgItem(&window,5)->text;
 check(output.find(L"missing data, not a zero result")!=std::wstring::npos&&output.find(L"No account snapshots")!=std::wstring::npos,"Missing month shown as zero");
 SetDlgItemTextW(&window,1,L"2026-12-01");report(&window);check(GetDlgItem(&window,5)->text.find(L"From <= To")!=std::wstring::npos,"Reversed date range accepted");
 snapshot.positionHistory.ok=false;snapshot.positionHistory.diagnostic=L"optional page offset missing";CollectTradingPerformance(snapshot,L"DMY");check(status.find(L"four pages")!=std::wstring::npos,"Missing History upgrade action omitted");
 snapshot.positionHistory.ok=true;snapshot.positionHistory.rows.clear();CollectTradingPerformance(snapshot,L"DMY");check(status.find(L"empty does not mean zero")!=std::wstring::npos,"Empty History state ambiguous");
 row[0]=L"01/02/2026";snapshot.positionHistory.rows={row};CollectTradingPerformance(snapshot,L"auto");check(status.find(L"date_order")!=std::wstring::npos&&historyRows.size()==7,"Ambiguous dates guessed or hidden");
 SetDlgItemTextW(&window,1,L"2026-01-01");SetDlgItemTextW(&window,2,L"2026-11-30");
 SetDlgItemTextW(&window,6,L"Saxo");SetDlgItemTextW(&window,3,L"A1");
 chartView.series=0;SetMonthlyChartData(&window,chartRows,L"2026-01-01",L"2026-11-30",L"A1",L"Saxo",L"cached");
 for(std::size_t i=0;i<chartView.data.series.size();++i)if(chartView.data.series[i].currency==L"USD")chartView.series=i;
 ResetMonthlySeries(&window,false);SaveMonthlyPreferences(&window);
 auto saved=LoadTradingPerformancePreferences();
 check(saved.from==L"2026-01-01"&&saved.to==L"2026-11-30"&&saved.profile==L"Saxo"&&saved.account==L"A1"&&saved.currency==L"USD"&&saved.selectedMonth==L"2026-11"&&saved.visibleMonth==L"2026-01","Preference save/load lost filters or series");
 SetDlgItemTextW(&window,1,L"unfinished");SaveMonthlyPreferences(&window);
 check(LoadTradingPerformancePreferences().from==L"2026-01-01","Unfinished date overwrote last valid range");
 SetDlgItemTextW(&window,1,L"2026-01-02");preferenceWriteFails=true;SaveMonthlyPreferences(&window);
 check(monthlyPreferenceSaveFailed,"Failed preference writes were silently accepted");preferenceWriteFails=false;
 monthlyRestoringPreferences=true;chartView=MonthlyChartView{};InitializeMonthlyPanel(&window);
 SetMonthlyChartData(&window,chartRows,saved.from,saved.to,saved.account,saved.profile,L"cached");monthlyRestoringPreferences=false;
 check(chartView.data.series[chartView.series].currency==L"USD"&&chartView.selectedMonth==L"2026-11"&&text(&window,1)==saved.from,"Reopening did not restore exact selection");
 monthlyPreferences.seriesProfile=L"Missing broker";chartView=MonthlyChartView{};
 SetMonthlyChartData(&window,chartRows,saved.from,saved.to,saved.account,saved.profile,L"cached");
 check(chartView.series>=chartView.data.series.size()&&chartView.buckets.empty(),"Unavailable remembered series silently changed broker");
 PaintMonthlyChart(child,reinterpret_cast<HDC>(1),800,300);
 saved.from=L"invalid";check(!SaveTradingPerformancePreferences(saved),"Invalid persisted dates accepted");
 preferenceIni[L"from"]=L"2026-02-30";check(LoadTradingPerformancePreferences().from.empty(),"Corrupt saved dates restored");
 chartView=MonthlyChartView{};monthlyPreferences=TradingPerformancePreferences{};
 const Rows positionContext={{L"Broker",L"Account",L"2026-10-31",L"31/10/2026 16.30.00",L"TEST",L"Long",L"2",L"258,43",L"EUR 0,00"},
 {L"Broker",L"Account",L"2026-11-07",L"07/11/2026 17.30.00",L"TEST",L"Flat",L"0",L"",L"EUR -22,98"}};
 SetMonthlyChartData(&window,{positionContext[1]},L"2026-11-01",L"2026-11-30",L"Account",L"Broker",L"context report",positionContext);
 check(chartView.tableRows.size()==1&&chartView.tableRows[0][2]==L"Long"&&chartView.tableRows[0][3]==L"2"&&
 chartView.tableRows[0][4]==L"516.86 (native)"&&chartView.tableRows[0][5]==L"-22.98","Native month table did not recover pre-close Side/Quantity/Entry");
 check(chartView.detailReconciled&&chartView.buckets[0].cents==-2298,"Metadata recovery altered the result");
 // Exercise the real checkbox, persistence, geometry and window-fit handlers.
 MockWindow fitOwner;fitOwner.x=100;fitOwner.y=100;fitOwner.width=1100;fitOwner.height=1100;
 window.parent=&fitOwner;window.visible=true;window.width=960;window.height=640;
 mockResizePanel=&window;mockWorkArea=RECT{0,0,1920,2160};mockMaximized=false;
 chartView.tableRows.resize(30,chartView.tableRows[0]);UpdateMonthlyDetails(&window);
 const int compactHeight=GetDlgItem(&window,kMonthlyTable)->height;
 SendDlgItemMessageW(&window,kMonthlyShowAll,BM_SETCHECK,BST_CHECKED,0);command(kMonthlyShowAll,BN_CLICKED);
 check(monthlyShowAllRows&&LoadTradingPerformancePreferences().showAllRows,"Show all rows was not saved by the checkbox");
 check(GetDlgItem(&window,kMonthlyTable)->height>=30*mockListRowHeight+26+2&&GetDlgItem(&window,kMonthlyTable)->height>compactHeight,"Expanded table clips rows");
 proc(&window,kMonthlyFitRowsMessage,0,0);
 check(fitOwner.height>1100&&fitOwner.y+fitOwner.height<=2160,"Main window was not enlarged within the work area");
 check(GetDlgItem(&window,kMonthlyTable)->y>=0&&monthlyTotalRect.bottom<=window.height,"All rows and total do not fit after enlargement");
 check(mockListEnsureIndex==0,"Expanded view did not reveal the first row");
 chartView.tableRows.resize(300,chartView.tableRows[0]);UpdateMonthlyDetails(&window);proc(&window,kMonthlyFitRowsMessage,0,0);
 check(fitOwner.height==2160&&fitOwner.y==0,"Large result set exceeded the monitor work area");
 check(GetDlgItem(&window,kMonthlyTable)->height>=300*mockListRowHeight+26,"Large table was truncated to its viewport");
 ScrollMonthlyPanel(&window,monthlyContentHeight);
 check(monthlyTotalRect.bottom<=window.height,"Bottom of expanded report cannot be reached");
 const int resizeCount=mockWindowResizeCount;
 SendDlgItemMessageW(&window,kMonthlyShowAll,BM_SETCHECK,BST_UNCHECKED,0);command(kMonthlyShowAll,BN_CLICKED);
 proc(&window,kMonthlyFitRowsMessage,0,0);
 check(!monthlyShowAllRows&&!LoadTradingPerformancePreferences().showAllRows&&mockWindowResizeCount==resizeCount,"Turning expansion off was not saved or resized the window unexpectedly");
 check(GetDlgItem(&window,kMonthlyTable)->height<300*mockListRowHeight,"Compact scrolling table was not restored");
 SendDlgItemMessageW(&window,kMonthlyShowAll,BM_SETCHECK,BST_CHECKED,0);command(kMonthlyShowAll,BN_CLICKED);
 command(kMonthlyFull,BN_CLICKED);proc(&window,kMonthlyFitRowsMessage,0,0);
 check(!GetDlgItem(&window,kMonthlyShowAll)->visible&&mockWindowResizeCount==resizeCount,"Full report unexpectedly used row expansion");
 command(kMonthlyReturn,BN_CLICKED);
 check(GetDlgItem(&window,kMonthlyShowAll)->visible&&monthlyShowAllRows,"Report return lost expansion choice");
 SetDlgItemTextW(&window,1,L"unfinished");
 SendDlgItemMessageW(&window,kMonthlyShowAll,BM_SETCHECK,BST_UNCHECKED,0);command(kMonthlyShowAll,BN_CLICKED);
 check(!LoadTradingPerformancePreferences().showAllRows,"Unfinished date prevented checkbox persistence");
 SendDlgItemMessageW(&window,kMonthlyShowAll,BM_SETCHECK,BST_CHECKED,0);command(kMonthlyShowAll,BN_CLICKED);
 chartView=MonthlyChartView{};InitializeMonthlyPanel(&window);
 check(monthlyShowAllRows&&SendDlgItemMessageW(&window,kMonthlyShowAll,BM_GETCHECK,0,0)==BST_CHECKED,"Restart did not restore the checkbox");
 chartView.tableRows.resize(30);UpdateMonthlyDetails(&window);mockDpi=120;mockListRowHeight=25;LayoutMonthlyPerformance(&window);
 check(GetDlgItem(&window,kMonthlyTable)->height>=30*25+26+2,"125 percent DPI rounding clipped a row");
 const auto huge=mcst::MonthlyExpandedRowsHeight((std::numeric_limits<std::size_t>::max)(),26,22,2);
 check(huge.capped&&huge.height==32000,"Huge row count overflowed native geometry");
 mockMaximized=true;proc(&window,kMonthlyFitRowsMessage,0,0);
 check(mockWindowResizeCount==resizeCount,"Already maximized window was resized");
 mockMaximized=false;mockDpi=96;mockListRowHeight=20;mockResizePanel=nullptr;window.parent=nullptr;
 DestroyMonthlyPanel();
 const RECT embeddedBounds{28,492,868,712};
 SetTradingPerformanceVisible(&window,true,embeddedBounds);
 HWND embedded=GetDlgItem(&window,0);
 check(embedded->parent==&window&&embedded->visible&&embedded->x==28&&embedded->y==492,"Performance view is not an embedded child");
 SetTradingPerformanceVisible(&window,false,embeddedBounds);
 check(!embedded->visible,"Leaving tab did not hide child panel");
 monthlyScroll=120;monthlyWheelRemainder=60;
 SetTradingPerformanceVisible(&window,true,embeddedBounds);
 check(GetDlgItem(&window,0)==embedded&&embedded->visible,"Returning to tab recreated the panel");
 check(monthlyScroll==0&&monthlyWheelRemainder==0,"Reopened Closed Trades did not start at the top");
 proc(embedded,kMonthlyFitRowsMessage,0,0);
 check(monthlyScroll==0,"Deferred all-row fitting moved the report away from its header");
 check((mockReportRedrawFlags&RDW_ALLCHILDREN)!=0,"Report relayout did not repaint its children");
 mockLoadLibrary=false;CollectTradingPerformance(snapshot,L"DMY");check(status.find(L"SQLite unavailable")!=std::wstring::npos,"SQLite failure hidden");
 std::filesystem::remove_all(GetApplicationDirectory());
 std::cout<<"Actual monthly collection/report tests passed (Windows/SQLite dispatch mocked).\n";
 return 0;
}
