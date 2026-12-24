#define main RunOldHarness
#include "TradingPerformanceHarness.cpp"
#undef main
#include <cassert>
int main(){
 bool dateOnly=true;
 assert(mcst::HistoryEventStamp(L"2026-12-23",L"23/12/2026 21.42.51",dateOnly)==L"2026-12-23 21:42:51.000"&&!dateOnly);
 assert(mcst::HistoryEventStamp(L"2026-12-20",L"20/12/2026 5.58.44",dateOnly)==L"2026-12-20 05:58:44.000"&&!dateOnly);
 assert(mcst::HistoryEventStamp(L"2026-12-23",L"2026-12-23T21:42:51.123",dateOnly)==L"2026-12-23 21:42:51.123"&&!dateOnly);
 assert(mcst::HistoryEventStamp(L"2026-12-23",L"23.12.2026",dateOnly)==L"2026-12-23 23:59"&&dateOnly);
 mockTimezoneConversion=true;mockTimezoneOffsetMinutes=120;
 bool precise=false;
 assert(HistorySampleLocalTimestamp(L"2026-12-22 16:30",L"2026-12-22T14:30:32.403Z",precise)==L"2026-12-22 16:30:32.403"&&precise);
 assert(HistorySampleLocalTimestamp(L"2026-12-22 16:31",L"2026-12-22T14:30:52.403Z",precise)==L"2026-12-22 16:30:52.403"&&precise);
 mockTimezoneOffsetMinutes=0;
 assert(HistorySampleLocalTimestamp(L"2026-12-22 16:30",L"2026-12-22T14:30:32.403Z",precise)==L"2026-12-22 16:30"&&!precise);
 mockTimezoneOffsetMinutes=120;
 const mcst::PerformanceSeries scope{L"Broker",L"A",L"USD"};
 const mcst::PerformanceRows closed={
  {scope.profile,scope.account,L"2026-12-22",L"22/12/2026 16.30.29",L"SATL",L"Flat",L"0",L"",L"USD 160.55"},
  {scope.profile,scope.account,L"2026-12-22",L"22/12/2026 17.29.04",L"OTHER",L"Flat",L"0",L"",L"USD -231.79"},
  {scope.profile,scope.account,L"2026-12-23",L"23/12/2026 21.28.59",L"MDAI",L"Flat",L"0",L"",L"USD -35.03"},
  {scope.profile,scope.account,L"2026-12-23",L"23/12/2026 21.42.51",L"DBI",L"Flat",L"0",L"",L"USD 20.54"}};
 const mcst::PerformanceRows samples={
  {L"2026-12-22 16:29:42.404",L"10.57",L"",L"0.00"},
  {L"2026-12-22 16:30:32.403",L"-156.34",L"",L"160.55"},
  {L"2026-12-23 21:28:50.613",L"-33.16",L"",L"-71.24"},
  {L"2026-12-23 21:29:50.611",L"-5.27",L"",L"-106.27"},
  {L"2026-12-23 23:31:24.547",L"-44.90",L"",L"-85.73"}};
 const auto period=mcst::BuildPerformanceHistory(samples,closed,scope,L"2026-12-01",L"2027-01-01",false);
 assert(period.dateOnly==0);
 std::vector<std::int64_t> combined;
 for(const auto& p:period.points)if(p.sample){assert(p.value[1]);combined.push_back(*p.value[1]);}
 assert((combined==std::vector<std::int64_t>{1057,421,-10440,-11154,-13063}));
 assert(period.points.back().value[0]==-8573&&period.points.back().value[1]==-13063);
 std::cout<<"Clock regression: dot/colon/one-digit/ISO clocks, date-only fallback, UTC sample precision, timezone mismatch, minute-crossing capture and close-before/after-sample accounting passed.\n";
}
