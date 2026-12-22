#include "../MCST.Shared/TradingPerformancePolicy.h"
#include "../MCST.Watchdog/TrackerDateParser.h"
#include <iostream>
#include <stdexcept>
int main(){
 const auto check=[](bool ok,const char* why){if(!ok)throw std::runtime_error(why);};
 std::wstring c;std::int64_t amount=0;
 for(const auto& item:std::vector<std::pair<std::wstring,std::int64_t>>{{L"USD 1,234.56",123456},{L"EUR 1.234,56",123456},{L"GBP -12.3",-1230},{L"(EUR 20,00)",-2000},{L"EUR 0",0},{L"USD 1,234,567",123456700},{L"EUR 1 234,56",123456},{L"EUR 1\u00A0234,56",123456}})
  check(mcst::ParseReportedMoney(item.first,c,amount)&&amount==item.second,"Valid currency amount failed");
 check(mcst::ParseReportedMoney(L"\u20AC 12,50",c,amount)&&c==L"EUR"&&amount==1250,"Euro symbol failed");
 check(mcst::ParseReportedMoney(L"$12.50",c,amount)&&c==L"USD"&&amount==1250,"Shared bare-dollar default failed");
 for(const auto& item:{L"12.50",L"USD 1,234",L"EUR 1.234",L"USD 12,34,567",L"EUR 1 23,45",L"USD NaN",L"USD 1.2.3",L"USD 1,234.567",L"EUR USD 1.00",L"USD 922337203685477580700"})
  check(!mcst::ParseReportedMoney(item,c,amount),"Ambiguous/malformed money was guessed");
 std::int64_t total=0;check(mcst::AddReportedMoney(total,10)&&mcst::AddReportedMoney(total,20)&&total==30,"Exact cents total failed");
 check(mcst::ReportedMoneyText(total)==L"0.30"&&mcst::ReportedMoneyText(-5)==L"-0.05","Money output failed");
 total=(std::numeric_limits<std::int64_t>::max)();check(!mcst::AddReportedMoney(total,1),"Total overflow accepted");
 TrackerCalendarDate d{};
 check(TryParseTrackerCalendarDate(L"30/11/2026 12.15.53",TrackerDateOrder::DayMonthYear,d)&&d.year==2026&&d.month==11&&d.day==30,"Finnish history date failed");
 check(!TryParseTrackerCalendarDate(L"31/11/2026",TrackerDateOrder::DayMonthYear,d),"Invalid calendar date accepted");
 check(DetectTrackerDateOrder({L"01/02/2026",L"03/04/2026"},TrackerDateOrder::Auto)==TrackerDateOrder::Auto,"Ambiguous dates guessed");
 std::cout<<"Monthly money/date policy tests passed.\n";
}
