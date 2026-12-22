#include "../MCST.Shared/MonthlyChartPolicy.h"
#include <iostream>
#include <stdexcept>
int main(){
 const auto check=[](bool ok,const char* why){if(!ok)throw std::runtime_error(why);};
 using Row=std::vector<std::wstring>;
 std::vector<Row> rows;
 const auto add=[&](const wchar_t* profile,const wchar_t* account,const wchar_t* day,const wchar_t* amount){rows.push_back({profile,account,day,day,L"AAOI",L"Long",L"1",L"10.00",amount});};
 add(L"Saxo",L"A1",L"2026-01-01",L"USD 0.10");add(L"Saxo",L"A1",L"2026-01-02",L"USD 0.20");
 add(L"Saxo",L"A1",L"2026-01-03",L"$5.00");add(L"Saxo",L"A1",L"2026-01-04",L"EUR 8.00");
 add(L"Saxo",L"A1",L"2026-02-05",L"USD -5.00");add(L"Saxo",L"A1",L"2026-03-06",L"USD 0.00");
 add(L"Other",L"A1",L"2026-01-01",L"USD 100.00");add(L"Saxo",L"A2",L"2026-01-01",L"USD 1000.00");
 const auto data=mcst::BuildMonthlyChart(rows,L"2026-01-01",L"2026-04-30",L"A1",L"Saxo");
 check(data.error.empty()&&data.series.size()==2&&data.events.size()==6,"Account/profile/range filter mixed series");
 const mcst::MonthlyChartSeries usd{L"Saxo",L"A1",L"USD"};
 auto buckets=mcst::MonthlyChartBuckets(data,usd);
 check(buckets.size()==4&&buckets[0].cents==530&&buckets[0].counted==3&&buckets[0].excluded==0&&buckets[0].otherCurrency==1,"Chart cents or exclusion counts wrong");
 check(!buckets[0].Partial()&&buckets[1].cents==-500&&buckets[2].HasValue()&&buckets[2].cents==0&&!buckets[3].HasValue(),"Missing/zero/negative states collapsed");
 const auto contributing=mcst::MonthlyContributingEvents(data,usd,buckets[0]);
 check(contributing.events.size()==3&&contributing.reconciled&&contributing.cents==530,"Contributing rows include unrelated currency/unparsed amounts");
 const auto zero=mcst::MonthlyContributingEvents(data,usd,buckets[2]);
 check(zero.events.empty()&&zero.reconciled&&zero.cents==0,"Zero events shown or calculated zero lost");
 const auto missing=mcst::MonthlyContributingEvents(data,usd,buckets[3]);
 check(missing.events.empty()&&!missing.available&&!missing.reconciled,"Missing month shown as reconciled zero");
 check(mcst::MonthlyContributingEvents(data,usd,buckets[1]).events[0]->cents==-500,"Negative contributor hidden");
 const auto drill=mcst::MonthlyChartDrillRows(data,usd,L"2026-01");
 check(drill.size()==4&&drill[0]->row[1]==L"A1","Month drill excluded context or mixed accounts");
 std::int64_t sum=0;for(const auto* e:drill)if(e->parsed&&e->currency==usd.currency)check(mcst::AddReportedMoney(sum,e->cents),"Drill sum overflow");check(sum==buckets[0].cents,"Drill does not reconcile with bar");
 for(const auto& size:std::vector<std::pair<int,int>>{{800,300},{1400,600},{300,180}}){
  const auto layout=mcst::LayoutMonthlyChart(buckets,0,12,size.first,size.second);
  check(layout.bars.size()==4&&layout.minimum==-500&&layout.maximum==530,"Wrong chart scale");
  for(const auto& bar:layout.bars){check(bar.left<bar.right&&bar.top<bar.bottom&&bar.left>=layout.left&&bar.right<=layout.right,"Bar outside plot");check(mcst::HitMonthlyChart(layout,(bar.hitLeft+bar.hitRight)/2,(bar.hitTop+bar.hitBottom)/2)==static_cast<int>(bar.index),"Click chose wrong month after resize");}
  check(mcst::HitMonthlyChart(layout,0,0)==-1,"Axis/outside click drilled into month");
 }
 auto partial=mcst::BuildMonthlyChart(rows,L"2026-01-02",L"2026-01-31",L"A1",L"Saxo");check(mcst::MonthlyChartBuckets(partial,usd)[0].cents==520,"Partial month included out-of-range trade");
 check(!mcst::BuildMonthlyChart(rows,L"2026-02-30",L"2026-03-01",L"",L"").error.empty(),"Invalid date accepted");
 check(mcst::BuildMonthlyChart({},L"9999-12-01",L"9999-12-31",L"",L"").months.size()==1,"Maximum date overflowed month iteration");
 check(mcst::BuildMonthlyChart({},L"2006-12-01",L"2026-11-30",L"",L"").months.size()==240,"240-month range rejected");
 check(!mcst::BuildMonthlyChart({},L"2006-11-01",L"2026-11-30",L"",L"").error.empty(),"Oversize chart silently truncated");
 auto unknown=mcst::BuildMonthlyChart({Row{L"Saxo",L"A1",L"2026-01-01",L"stamp",L"X",L"Long",L"1",L"1",L"kr1"}},L"2026-01-01",L"2026-02-28",L"",L"");
 check(unknown.series.size()==1&&unknown.series[0].currency.empty()&&!mcst::MonthlyChartBuckets(unknown,unknown.series[0])[0].HasValue(),"Unparsed-only account was invisible or assigned currency");
 buckets[0].cents=(std::numeric_limits<std::int64_t>::max)();buckets[1].cents=(std::numeric_limits<std::int64_t>::min)();
 check(mcst::LayoutMonthlyChart(buckets,0,12,800,300).bars.size()==4,"Extreme chart values overflowed geometry");
 const auto later=mcst::LayoutMonthlyChart(buckets,2,2,800,300);check(later.minimum==buckets[1].cents&&later.maximum==buckets[0].cents,"Y scale changed when paging");
 auto overflowRows=std::vector<Row>{{L"Saxo",L"A1",L"2026-01-01",L"stamp",L"X",L"Long",L"1",L"1",L"USD 92233720368547758.07"},{L"Saxo",L"A1",L"2026-01-02",L"stamp",L"X",L"Long",L"1",L"1",L"USD 0.01"}};
 const auto over=mcst::BuildMonthlyChart(overflowRows,L"2026-01-01",L"2026-01-31",L"",L"");check(mcst::MonthlyChartBuckets(over,usd)[0].overflow,"Overflow shown as a real bar");
 auto cancelled=rows;cancelled.push_back({L"Saxo",L"A1",L"2026-01-10",L"stamp",L"X",L"Short",L"1",L"1",L"USD -5.30"});
 const auto cancellation=mcst::BuildMonthlyChart(cancelled,L"2026-01-01",L"2026-01-31",L"A1",L"Saxo");
 const auto cancelledDetails=mcst::MonthlyContributingEvents(cancellation,usd,mcst::MonthlyChartBuckets(cancellation,usd)[0]);
 check(cancelledDetails.events.size()==4&&cancelledDetails.reconciled&&cancelledDetails.cents==0,"Cancelling non-zero trades were hidden");
 check(!mcst::MonthlyContributingEvents(over,usd,mcst::MonthlyChartBuckets(over,usd)[0]).reconciled,"Overflow reconciliation accepted");
 const auto years=mcst::MonthlyChartBuckets(mcst::BuildMonthlyChart(rows,L"2025-03-01",L"2027-02-28",L"A1",L"Saxo"),usd);
 check(mcst::MonthlyYearStart(years,years.size()-1)==22&&mcst::PreviousMonthlyYear(years,22)==10&&mcst::NextMonthlyYear(years,10)==22,"Calendar year paging failed");
 check(mcst::MonthlyYearCount(years,0)==10&&mcst::MonthlyYearCount(years,10)==12&&mcst::MonthlyYearCount(years,22)==2,"Partial calendar years mixed");
 check(mcst::MonthlyYearCaption(years,10)==L"2026","Year label incorrect");
 std::cout<<"Monthly chart model/geometry/drill tests passed.\n";
}
