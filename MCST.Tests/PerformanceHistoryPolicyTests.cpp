#include "../MCST.Shared/PerformanceHistoryPolicy.h"
#include <iostream>
#include <stdexcept>
int main(){
 const auto check=[](bool ok,const char* why){if(!ok)throw std::runtime_error(why);};
 const mcst::PerformanceSeries scope{L"Saxo",L"A1",L"USD"};
 const mcst::PerformanceRows rows={{L"2026-01-30 20:00",L"50.00",L"30.00",L""},
  {L"2026-02-01 20:00",L"10.00",L"-5.00",L""},
  {L"2026-02-01 20:01",L"-40.00",L"",L""},
  {L"2026-02-01 20:02",L"25.00",L"15.00",L""},
  {L"2026-02-01 20:03",L"25.00",L"15.00",L""}};
 const mcst::PerformanceRows closed={{L"Saxo",L"A1",L"2026-01-30",L"30/01/2026 20:00:00",L"ABC",L"Flat",L"1",L"5",L"USD 100.00"},
  {L"Saxo",L"A1",L"2026-01-30",L"x",L"ABC",L"Flat",L"1",L"5",L"EUR 999.00"},
  {L"Other",L"A1",L"2026-01-30",L"x",L"ABC",L"Flat",L"1",L"5",L"USD 999.00"},
  {L"Saxo",L"A1",L"2026-02-01",L"01/02/2026 20:00:00",L"ABC",L"Flat",L"1",L"5",L"USD 20.00"},
  {L"Saxo",L"A1",L"2026-02-01",L"01/02/2026 20:02:00",L"ABC",L"Flat",L"1",L"5",L"USD 10.00"}};
 const auto annual=mcst::BuildPerformanceHistory(rows,closed,scope,L"2026-01-01",L"2027-01-01",true);
 const auto monthly=mcst::BuildPerformanceHistory(rows,closed,scope,L"2026-02-01",L"2026-03-01",false);
 check(annual.points.size()==5&&monthly.points.size()==4,"Date filtering or sample retention failed");
 check(annual.points[0].value[0]==10000&&annual.points[1].value[0]==12000&&annual.points[1].value[1]==13000&&annual.points[1].value[2]==11500,"Annual realization, currency isolation or stop calculation failed");
 check(monthly.points[0].value[0]==2000&&monthly.points[0].value[1]==3000&&monthly.points[0].value[2]==1500,"Monthly values incorrectly carry earlier closed P/L");
 check(annual.maximumDrawdown==-7000&&monthly.maximumDrawdown==-5000,"Observed drawdown mismatch");
 check(!monthly.points[1].value[2]&&monthly.points.back().value[0]==3000&&monthly.points.back().value[1]==5500,"Blank legacy realized field hid valid history");
 auto gap=closed;gap[0][8]=L"Unknown";const auto partial=mcst::BuildPerformanceHistory(rows,gap,scope,L"2026-01-01",L"2027-01-01",true);
 check(partial.excluded==1&&partial.points.back().value[0]==3000,"Known subtotal lost when an event cannot be parsed");
 const auto old=mcst::BuildPerformanceHistory({},closed,scope,L"2026-01-01",L"2027-01-01",true);
 check(old.points.size()==3&&old.points.back().value[0]==13000&&!old.points.back().value[1],"Historical broker without samples must show realized curve only");
 check(mcst::HistorySummaryValue(monthly,0,L"2026-03-01")==3000&&!mcst::HistorySummaryValue(monthly,1,L"2026-03-01")&&!mcst::HistorySummaryValue(monthly,2,L"2026-03-01"),"Closed period summary incorrectly includes open P/L");
 check(mcst::HistorySummaryValue(monthly,1,L"2026-02-28")==5500&&monthly.points.back().value[2]==4500,"Current summary or historical curves lost");
 check(mcst::HistorySummaryValue(annual,0,L"2027-01-01")==13000&&!mcst::HistorySummaryValue(annual,1,L"2027-01-01"),"Closed annual summary includes open P/L");
 mcst::PerformanceRows many;for(int i=0;i<116;++i){auto minute=i%60;many.push_back({L"2026-02-02 "+std::to_wstring(10+i/60)+L":"+(minute<10?L"0":L"")+std::to_wstring(minute),L"171.56",L"",L""});}
 const auto replay=mcst::BuildPerformanceHistory(many,closed,scope,L"2026-02-01",L"2026-03-01",false);
 check(replay.sampleCount==116&&replay.points.back().value[0]==3000&&replay.points.back().value[1]==20156&&!replay.points.back().value[2],"116 blank realized samples did not recover from closed history");
 auto actual=closed;actual.clear();
 actual.push_back({L"Saxo",L"A1",L"2026-02-01",L"01/02/2026 09:00:00",L"ABC",L"Flat",L"1",L"5",L"USD -253.05"});
 actual.push_back({L"Saxo",L"A1",L"2026-02-01",L"01/02/2026 09:01:00",L"XYZ",L"Flat",L"1",L"5",L"Unknown"});
 actual.push_back({L"Saxo",L"A1",L"2026-03-01",L"01/03/2026 09:00:00",L"ABC",L"Flat",L"1",L"5",L"USD 99.00"});
 auto actualReplay=mcst::BuildPerformanceHistory(many,actual,scope,L"2026-02-01",L"2026-03-01",false);
 check(actualReplay.sampleCount==116&&actualReplay.excluded==1&&actualReplay.closedCount==1&&actualReplay.points.back().value[0]==-25305&&actualReplay.points.back().value[1]==-8149,"Screenshot replay, partial total or exclusive month boundary failed");
 check(mcst::HistorySummaryValue(actualReplay,0,L"2026-03-01")==-25305&&!mcst::HistorySummaryValue(actualReplay,1,L"2026-03-01"),"Completed month cards counted historical open profit");
 auto oldOnly=mcst::BuildPerformanceHistory({{L"2026-02-02 12:00",L"25.00",L"10.00",L"20.00"}},{},scope,L"2026-02-01",L"2026-03-01",false);
 check(oldOnly.points.back().value[1]==4500&&!mcst::HistorySummaryValue(oldOnly,0,L"2026-03-01"),"Unverified legacy snapshot promoted to final closed history");
 // A later realized-only event must not erase the last sample or combine
 // its newer realized total with the older open P/L.
 auto later=closed;later.push_back({L"Saxo",L"A1",L"2026-02-03",L"03/02/2026 10:00:00",L"ABC",L"Flat",L"1",L"5",L"USD 100.00"});
 const auto tail=mcst::BuildPerformanceHistory(rows,later,scope,L"2026-02-01",L"2026-03-01",false);
 check(mcst::HistorySummaryValue(tail,0,L"2026-02-28")==13000 && mcst::HistorySummaryValue(tail,1,L"2026-02-28")==5500 && mcst::HistorySummaryOpen(tail,L"2026-02-28")==2500,"Closed-only tail erased or mixed sample values");
 check(!mcst::HistorySummaryOpen(tail,L"2026-03-01"),"Closed period open summary");
 auto missing=rows;missing.push_back({L"2026-02-04 10:00",L"",L"",L""});
 const auto unavailable=mcst::BuildPerformanceHistory(missing,later,scope,L"2026-02-01",L"2026-03-01",false);
 check(!mcst::HistorySummaryOpen(unavailable,L"2026-02-28")&&!mcst::HistorySummaryValue(unavailable,1,L"2026-02-28"),"Missing latest sample must not silently reuse stale data");
 const auto before=mcst::BuildPerformanceHistory({{L"2026-02-01 08:00",L"50.00",L"30.00",L""}},actual,scope,L"2026-02-01",L"2026-03-01",false);
 check(before.points.front().value[0]==0&&before.points.front().value[1]==5000,"Samples before first closed event were lost");
 // EUR losses must not become a zero USD full-account result, even if an
 // older snapshot and currencyless opening events both contain zero.
 const mcst::PerformanceRows foreignRows={{L"Saxo",L"A1",L"2026-02-01",L"01/02/2026 09:00:00",L"ABC",L"Flat",L"0",L"0",L"EUR -253.05"},
   {L"Saxo",L"A1",L"2026-02-01",L"01/02/2026 10:00:00",L"DEF",L"Long",L"1",L"10",L"0.00"}};
 const mcst::PerformanceRows foreignSamples={{L"2026-02-02 12:00",L"195.81",L"51.34",L"0.00"}};
 const auto foreign=mcst::BuildPerformanceHistory(foreignSamples,foreignRows,scope,L"2026-02-01",L"2026-03-01",false);
 check(foreign.foreignClosed==1&&foreign.foreignCurrencies.count(L"EUR")&&foreign.points.back().open==19581&&!foreign.points.back().value[0]&&!foreign.points.back().value[1]&&!foreign.points.back().value[2],"Foreign-only realized history was treated as a native zero or open data lost");
 auto explicitNative=foreignRows;explicitNative.push_back({L"Saxo",L"A1",L"2026-02-02",L"02/02/2026 11:00:00",L"DEF",L"Flat",L"0",L"0",L"USD 0.00"});
 const auto native=mcst::BuildPerformanceHistory(foreignSamples,explicitNative,scope,L"2026-02-01",L"2026-03-01",false);
 check(native.foreignClosed==1&&native.points.back().value[0]==0&&native.points.back().value[1]==19581&&native.points.back().value[2]==5134,"Explicit native zero subtotal or missing-FX metadata lost");
 const auto axis=mcst::HistoryNiceAxis(-25305,0);
 check(axis.lo<=-25305&&axis.hi==0&&axis.step==10000,"Nice axis does not cover losses");
 for(int width:{420,600,820,920,1099,1100,1500,2000})for(int height:{380,700,1100}){
  const auto l=mcst::MakeHistoryLayout(width,height);
  for(int i=0;i<6;++i)check(l.cards[i].x==l.captions[i].x&&l.cards[i].w==l.captions[i].w&&l.captions[i].y-l.cards[i].Bottom()==2,"Caption not aligned to own card");
  check(l.peak.x==l.drawdown.x&&l.peak.Bottom()==l.drawdown.y&&l.drawdown.Right()<=width,"Stacked checkboxes clipped or misaligned");
  check(l.month.Right()<=l.refresh.x&&l.account.Right()<=width&&l.help.Right()<=width,"Controls overlap or exceed viewport");
  check(l.annual.y>=l.headerHeight&&l.monthly.y>l.annual.Bottom()&&l.height>=l.legend.Bottom()+32,"Charts/legend clipped by document height");
  if(l.sideBySide)check(l.summary.x>l.annual.Right()&&l.legend.x==l.summary.x&&l.summary.Right()<=width,"Wide layout does not match side-by-side mockup");
  else check(l.summary.y>l.monthly.Bottom(),"Narrow layout hides summary");
 }
 std::cout<<"Performance History: period boundaries, currency isolation, missing values, observed drawdown, six aligned captions and responsive geometry passed.\n";
}
