#include "../MCST.Shared/PerformancePrintPolicy.h"
#include <iostream>
#include <stdexcept>
int main()
{
    const auto check=[](bool ok,const char* why){if(!ok)throw std::runtime_error(why);};
    check(mcst::PrintEscape(L"<script>&\"'")==L"&lt;script&gt;&amp;&quot;&#39;","External text not escaped");
    check(mcst::PrintResultText(L"~ +12.00 USD / -5.00 EUR").find(L"#247544")!=std::wstring::npos && mcst::PrintResultText(L"~ +12.00 USD / -5.00 EUR").find(L"#b03b35")!=std::wstring::npos,"Mixed result colors");
    check(mcst::PrintResultText(L"Unavailable").find(L"#1a2b3e")!=std::wstring::npos,"Missing result neutral");
    std::vector<mcst::PrintBar> bars;
    for(int i=0;i<13;++i)bars.push_back({L"Ticker-"+std::to_wstring(i),i*100,-i*100});
    const auto chart=mcst::PrintBars(bars,true,L"USD");
    std::size_t count=0,pos=0;while((pos=chart.find(L"<svg",pos))!=std::wstring::npos){++count;pos+=4;}
    check(count==2&&chart.find(L"Ticker-12")!=std::wstring::npos,"All chart pages were not included");
    check(chart.find(L"patternUnits")!=std::wstring::npos&&chart.find(L"#b03b35")!=std::wstring::npos,"Stop pattern/negative colors missing");
    mcst::PerformanceRows rows(200,{L"<external>",L"42"});
    const auto table=mcst::PrintTable({L"Name",L"Value"},rows);
    count=0;pos=0;while((pos=table.find(L"<tr>",pos))!=std::wstring::npos){++count;pos+=4;}
    check(count==201&&table.find(L"&lt;external&gt;")!=std::wstring::npos,"Table rows clipped or not escaped");
    const auto document=mcst::PrintDocument(L"Closed <Trades>",L"Account & scope",L"now",table);
    check(document.find(L"window.print()")!=std::wstring::npos&&document.find(L"@media print")!=std::wstring::npos&&document.find(L"display:table-header-group")!=std::wstring::npos,"Print/PDF or pagination support missing");
    check(document.find(L"Closed &lt;Trades&gt;")!=std::wstring::npos&&document.find(L"https://")==std::wstring::npos,"Report escaped incorrectly or has external dependency");
    check(mcst::PrintResultText(L"-253.05 EUR\n+1.00 USD").find(L"<br>")!=std::wstring::npos&&mcst::PrintResultText(L"-253.05 EUR\n+1.00 USD").find(L"#247544")!=std::wstring::npos,"Separate currency print lines and colors");
 std::cout<<"Print document tests passed: escape, all bar groups/rows, stop patterns, multipage CSS and printer/PDF controls.\n";
}
