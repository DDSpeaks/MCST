// Actual status report generation, with Windows file/locale APIs substituted.
#include <windows.h>
#ifndef FILE_SHARE_READ
#define FILE_SHARE_READ 1
#endif
#include "../MCST.Watchdog/StatusReport.cpp"
#include <iostream>
#include <stdexcept>
int main() {
    const auto check=[](bool ok,const char* why){if(!ok)throw std::runtime_error(why);};
    struct Example {const wchar_t* text;const wchar_t* currency;double amount;};
    for(const auto& item:std::vector<Example>{
        {L"$ 500",L"USD",500},{L"500 $",L"USD",500},{L"-$500.25",L"USD",-500.25},
        {L"($ 12,50)",L"USD",-12.5},{L"\u20ac 500",L"EUR",500},{L"500\u20ac",L"EUR",500},
        {L"(25,00 \u20ac)",L"EUR",-25},{L"USD $ 500",L"USD",500},{L"EUR \u20ac -25,00",L"EUR",-25},
        {L"CAD $ 20",L"CAD",20},{L"AUD $ 3.50",L"AUD",3.5},{L"$1,234.50",L"USD",1234.5},
        {L"1.234,50 \u20ac",L"EUR",1234.5},{L"$\u00a0500,25",L"USD",500.25}}) {
        std::wstring unit;double amount=0;
        check(TryExtractKnownCurrency(item.text,unit,&amount)&&unit==item.currency&&amount==item.amount,"Currency symbol/sign/decimal recognition failed");
        const auto normalized=mcst::NormalizeReportedCurrencySymbols(item.text);
        check(normalized.find_first_of(L"$\u20ac")==std::wstring::npos,"Report retained a recognized currency symbol");
    }
    for(const auto* raw:{L"500",L"USD \u20ac 4",L"$\u20ac 500",L"$$500",L"\u20ac\u20ac500",L"C$500",L"USD EUR 500",L"$1$2",L"$ garbage 500"}) {
        std::wstring unit;check(!TryExtractKnownCurrency(raw,unit),"Contradictory/invalid money accepted");
        check(mcst::NormalizeReportedCurrencySymbols(raw)==raw,"Invalid source money rewritten");
    }
    mcst::WatchdogSystemStatus status;status.trackerDateOrder=L"ymd";
    TrackerStatusSnapshot snapshot;
    snapshot.accounts.ok=snapshot.accounts.present=true;
    snapshot.accounts.expectedColumns=12;
    snapshot.accounts.rows={{L"TradeStation",L"T1",L"$ 1000",L"\u20ac 500"}};
    snapshot.openPositions.ok=snapshot.openPositions.present=true;
    snapshot.openPositions.expectedColumns=8;
    snapshot.openPositions.rows={
        {L"TradeStation",L"T1",L"ONE",L"Long",L"1",L"4.037",L"$ 500",L"now"},
        {L"TradeStation",L"T1",L"TWO",L"Long",L"1",L"4.037",L"-$25",L"now"},
        {L"TradeStation",L"T1",L"THREE",L"Long",L"1",L"4.037",L"\u20ac 100",L"now"},
        {L"TradeStation",L"T1",L"FOUR",L"Long",L"1",L"4.037",L"(30 \u20ac)",L"now"},
        {L"TradeStation",L"T1",L"FIVE",L"Long",L"1",L"4.037",L"CAD $20",L"now"}};
    int year=0,month=0;CurrentLocalYearMonth(year,month);
    const auto day=std::to_wstring(year)+L"-"+(month<10?L"0":L"")+std::to_wstring(month)+L"-01";
    snapshot.positionHistory.ok=snapshot.positionHistory.present=true;
    snapshot.positionHistory.expectedColumns=8;
    snapshot.positionHistory.rows={
        {day,L"TradeStation",L"T1",L"ONE",L"Flat",L"0",L"",L"$500"},
        {day,L"TradeStation",L"T1",L"TWO",L"Flat",L"0",L"",L"($25)"},
        {day,L"TradeStation",L"T1",L"THREE",L"Flat",L"0",L"",L"100\u20ac"},
        {day,L"TradeStation",L"T1",L"FOUR",L"Flat",L"0",L"",L"(\u20ac30)"},
        {day,L"TradeStation",L"HIDDEN",L"FIVE",L"Flat",L"0",L"",L"$999"}};
    const auto original=snapshot;
    const auto report=BuildStatusReport(status,snapshot);
    check(report.find(L"Total Open P/L")!=std::wstring::npos&&report.find(L"USD "+FormatReportNumber(475,true))!=std::wstring::npos&&report.find(L"EUR "+FormatReportNumber(70,true))!=std::wstring::npos,"Actual open report omits symbol money or mixes currencies");
    const auto realized=BuildPositionHistoryTotalRows(snapshot.positionHistory,snapshot.accounts,L"ymd");
    check(realized.size()==2,"Actual month report omitted a currency or included hidden account");
    check(realized[0][1]==L"EUR "+FormatReportNumber(70,true)&&realized[1][1]==L"USD "+FormatReportNumber(475,true),"Actual realized totals wrong");
    check(report.find(L"OPEN P/L ROWS NOT TOTALLED")==std::wstring::npos,"Valid symbol rows excluded");
    check(report.find(L"$ 500")==std::wstring::npos&&report.find(L"\u20ac 100")==std::wstring::npos,"Actual report did not replace money symbols");
    check(report.find(L"4.037")!=std::wstring::npos,"Original MC decimal price changed");
    check(snapshot.accounts.rows==original.accounts.rows&&snapshot.openPositions.rows==original.openPositions.rows&&snapshot.positionHistory.rows==original.positionHistory.rows,"Original Tracker snapshot mutated");
    const auto html=BuildStatusReportHtml(report);
    check(html.find(L"USD "+FormatReportNumber(475,true))!=std::wstring::npos,"HTML email lost USD total");
    check(html.find(L"color:#B4232A;font-weight:600;\">"+mcst::NormalizeReportedCurrencySymbols(L"(30 \u20ac)")+L"</span>")!=std::wstring::npos,"Parenthesized EUR loss is not red");
    check(BuildAlertWithStatusReportHtml(L"Test",report).find(L"USD "+FormatReportNumber(475,true))!=std::wstring::npos,"Alert email lost USD total");
    std::cout<<"Actual status report: $/EUR symbols, ISO codes, positive/negative/parentheses, number conventions, open/month totals, HTML/alert email and original source preservation passed.\n";
}
