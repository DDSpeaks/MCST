// Exercise actual collection/report code. Win32 and SQLite function dispatch are mocked.
#include "../MCST.Watchdog/TradingPerformance.cpp"
#include <iostream>
std::wstring GetApplicationDirectory(){return L"/tmp/mcst-monthly-component";}
namespace {
struct sqlite3 {};
struct sqlite3_stmt {std::string sql;std::vector<std::wstring> values;std::vector<std::vector<std::wstring>> rows;std::size_t position=0;};
using Rows=std::vector<std::vector<std::wstring>>;
std::map<std::vector<std::wstring>,std::vector<std::wstring>> firstRows,lastRows;
Rows historyRows;
int mockOpen(const void*,sqlite3** db){*db=new sqlite3;return 0;}
int mockClose(sqlite3* db){delete db;return 0;}
int mockExec(sqlite3*,const char* sql,int(*)(void*,int,char**,char**),void*,char**){if(std::string(sql).find("SELECT * FROM monthly")!=std::string::npos)for(const auto& r:firstRows)lastRows.emplace(r);return 0;}
int mockPrepare(sqlite3*,const char* sql,int,sqlite3_stmt** q,const char**){*q=new sqlite3_stmt;(*q)->sql=sql;return 0;}
int mockBind(sqlite3_stmt* q,int i,const void* p,int,void(*)(void*)){q->values.resize(static_cast<std::size_t>(i));q->values[static_cast<std::size_t>(i-1)]=static_cast<const wchar_t*>(p);return 0;}
int mockStep(sqlite3_stmt* q){
 const auto& sql=q->sql;const auto& v=q->values;
 if(sql.find("SELECT ")==0){
  if(q->position==0){
   if(sql.find("FROM history")!=std::string::npos)for(const auto& row:historyRows)q->rows.emplace_back(row.begin(),row.begin()+9);
   else {const auto& source=sql.find("monthly_latest")!=std::string::npos?lastRows:firstRows;for(const auto& row:source)q->rows.emplace_back(row.second.begin(),row.second.begin()+6);}
  }
  if(q->position>=q->rows.size())return 101;
  ++q->position;return 100;
 }
 if(sql.find("INSERT OR IGNORE INTO monthly") == 0){auto& dest=sql.find("monthly_latest")!=std::string::npos?lastRows:firstRows;dest.emplace(std::vector<std::wstring>{v[0],v[1],v[2]},v);}
 else if(sql.find("UPDATE monthly_latest")==0){auto& old=lastRows[{v[4],v[5],v[6]}];if(old[6]!=v[7]||old[3].substr(0,10)!=v[8])old={v[4],v[5],v[6],v[0],v[1],v[2],v[3]};}
 else if(sql.find("INSERT OR IGNORE INTO history")==0&&std::find(historyRows.begin(),historyRows.end(),v)==historyRows.end())historyRows.push_back(v);
 return 101;
}
int mockFinalize(sqlite3_stmt* q){delete q;return 0;}
const void* mockColumn(sqlite3_stmt* q,int i){return q->rows[q->position-1][static_cast<std::size_t>(i)].c_str();}
}
int main(){
 const auto check=[](bool ok,const char* why){if(!ok)throw std::runtime_error(why);};
 mockLoadLibrary=true;
 mockProcAddresses={{"sqlite3_open16",reinterpret_cast<void*>(mockOpen)},{"sqlite3_close",reinterpret_cast<void*>(mockClose)},{"sqlite3_exec",reinterpret_cast<void*>(mockExec)},{"sqlite3_prepare_v2",reinterpret_cast<void*>(mockPrepare)},{"sqlite3_bind_text16",reinterpret_cast<void*>(mockBind)},{"sqlite3_step",reinterpret_cast<void*>(mockStep)},{"sqlite3_finalize",reinterpret_cast<void*>(mockFinalize)},{"sqlite3_column_text16",reinterpret_cast<void*>(mockColumn)}};
 TrackerStatusSnapshot snapshot;snapshot.accounts.ok=snapshot.positionHistory.ok=true;
 snapshot.accounts.rows={{L"Saxo",L"A1",L"EUR 1000",L"EUR 1001"},{L"Other",L"A1",L"USD 2000",L"USD 2001"}};
 const std::vector<std::wstring> trade={L"30/11/2026 12:00",L"Saxo",L"A1",L"AAOI",L"Long",L"1",L"10.00",L"USD 0.10"};
 snapshot.positionHistory.rows={trade,trade};auto row=trade;row[0]=L"30/11/2026 13:00";row[7]=L"USD 0.20";snapshot.positionHistory.rows.push_back(row);
 row[0]=L"30/11/2026 14:00";row[7]=L"EUR -20,00";snapshot.positionHistory.rows.push_back(row);
 row[0]=L"30/11/2026 15:00";row[7]=L"$5.00";snapshot.positionHistory.rows.push_back(row);
 row[1]=L"Other";row[7]=L"USD 5.00";snapshot.positionHistory.rows.push_back(row);
 CollectTradingPerformance(snapshot,L"DMY");CollectTradingPerformance(snapshot,L"DMY");
 check(historyRows.size()==6,"Repeated snapshots double counted or collapsed identical trades");
 snapshot.accounts.rows[0][2]=L"EUR 1100";snapshot.accounts.rows[0][3]=L"EUR 1110";CollectTradingPerformance(snapshot,L"DMY");
 check(firstRows[{L"Saxo",L"A1",L"2026-11"}][4]==L"EUR 1000"&&lastRows[{L"Saxo",L"A1",L"2026-11"}][4]==L"EUR 1100","First/last monthly snapshot corrupted");
 MockWindow window;SetDlgItemTextW(&window,1,L"2026-11-01");SetDlgItemTextW(&window,2,L"2026-11-30");SetDlgItemTextW(&window,3,L"A1");SetDlgItemTextW(&window,6,L"Saxo");report(&window);
 auto output=GetDlgItem(&window,5)->text;
 check(output.find(L"Saxo | A1 | USD | 0.40")!=std::wstring::npos&&output.find(L"Saxo | A1 | EUR | -20.00")!=std::wstring::npos,"Monthly cents/currency totals incorrect");
 check(output.find(L"PARTIAL TOTALS")!=std::wstring::npos&&output.find(L"EUR 1000")!=std::wstring::npos&&output.find(L"EUR 1100")!=std::wstring::npos,"Partial or account snapshot status missing");
 SetDlgItemTextW(&window,6,L"Other");report(&window);output=GetDlgItem(&window,5)->text;
 check(output.find(L"Other | A1 | USD | 5.00")!=std::wstring::npos&&output.find(L"USD | 0.40")==std::wstring::npos,"Profile filter mixed accounts");
 SetDlgItemTextW(&window,3,L"Missing");report(&window);output=GetDlgItem(&window,5)->text;
 check(output.find(L"missing data, not a zero result")!=std::wstring::npos&&output.find(L"No account snapshots")!=std::wstring::npos,"Missing month shown as zero");
 SetDlgItemTextW(&window,1,L"2026-12-01");report(&window);check(GetDlgItem(&window,5)->text.find(L"From <= To")!=std::wstring::npos,"Reversed date range accepted");
 snapshot.positionHistory.ok=false;snapshot.positionHistory.diagnostic=L"optional page offset missing";CollectTradingPerformance(snapshot,L"DMY");check(status.find(L"four pages")!=std::wstring::npos,"Missing History upgrade action omitted");
 snapshot.positionHistory.ok=true;snapshot.positionHistory.rows.clear();CollectTradingPerformance(snapshot,L"DMY");check(status.find(L"empty does not mean zero")!=std::wstring::npos,"Empty History state ambiguous");
 row[0]=L"01/02/2026";snapshot.positionHistory.rows={row};CollectTradingPerformance(snapshot,L"auto");check(status.find(L"date_order")!=std::wstring::npos&&historyRows.size()==6,"Ambiguous dates guessed or hidden");
 mockLoadLibrary=false;CollectTradingPerformance(snapshot,L"DMY");check(status.find(L"SQLite unavailable")!=std::wstring::npos,"SQLite failure hidden");
 std::filesystem::remove_all(GetApplicationDirectory());
 std::cout<<"Actual monthly collection/report tests passed (Windows/SQLite dispatch mocked).\n";
}
