#pragma once
#include "PerformanceHistoryPolicy.h"
#include "DisplayNumber.h"
#include <sstream>
#include <optional>
namespace mcst {
inline std::wstring PrintEscape(const std::wstring& value)
{
    std::wstring out;
    for (wchar_t c : value) {
        switch (c) {
        case L'&': out += L"&amp;"; break;
        case L'<': out += L"&lt;"; break;
        case L'>': out += L"&gt;"; break;
        case L'"': out += L"&quot;"; break;
        case L'\'': out += L"&#39;"; break;
        default: out += c;
        }
    }
    return out;
}
inline std::wstring PrintMoney(std::int64_t amount)
{
    return (amount > 0 ? L"+" : L"") + DisplayMoneyText(amount);
}
inline std::wstring PrintColor(std::int64_t amount)
{
    return amount < 0 ? L"#b03b35" : amount > 0 ? L"#247544" : L"#1a2b3e";
}
// Only formatted monetary fields are passed here; never interpret identifiers as P/L.
inline std::wstring PrintResultText(const std::wstring& value)
{
    std::wstring out;
    std::size_t start=0;
    do {
        const auto slash=value.find(L" / ",start),newline=value.find(L'\n',start);
        const auto end=(std::min)(slash,newline);
        const auto part=value.substr(start,end==std::wstring::npos?end:end-start);
        const auto first=part.find_first_not_of(L" ~");
        const wchar_t sign=first==std::wstring::npos?L' ':part[first];
        const auto color=sign==L'+'?PrintColor(1):sign==L'-'?PrintColor(-1):PrintColor(0);
        out+=L"<span style='color:"+color+L"'>"+PrintEscape(part)+L"</span>";
        if(end==std::wstring::npos)break;
        out+=end==newline?L"<br>":L" / ";start=end+(end==newline?1:3);
    } while(start<value.size());
    return out;
}
struct PrintBar
{
    std::wstring label;
    std::optional<std::int64_t> first, second;
};
inline std::wstring PrintBars(const std::vector<PrintBar>& bars, bool paired, const std::wstring& currency)
{
    std::int64_t minimum = 0, maximum = 0;
    for (const auto& bar : bars) for (const auto& value : {bar.first, bar.second}) if (value) {
        minimum = (std::min)(minimum, *value); maximum = (std::max)(maximum, *value);
    }
    const auto axis=HistoryNiceAxis(static_cast<long double>(minimum),static_cast<long double>(maximum));
    const auto y = [&](long double amount) { return 45 + static_cast<int>((axis.hi-amount)*170/(axis.hi-axis.lo)); };
    std::wostringstream html;
    const std::size_t perChart = paired ? kPositionChartPageSize : 12;
    for (std::size_t start = 0; start < bars.size(); start += perChart) {
        const auto count = (std::min)(perChart, bars.size() - start);
        html << L"<div class='chart'><svg viewBox='0 0 1000 280' role='img' aria-label='Profit and loss bars'><text x='8' y='16'>" << PrintEscape(currency) << L"</text>";
        for (auto tick=axis.hi;tick>=axis.lo-axis.step/2;tick-=axis.step) {
            if(tick<static_cast<long double>(INT64_MIN)||tick>=static_cast<long double>(INT64_MAX))continue;
            const auto value=static_cast<std::int64_t>(std::round(tick));
            html << L"<line x1='112' x2='980' y1='" << y(static_cast<long double>(value)) << L"' y2='" << y(static_cast<long double>(value)) << L"' stroke='#dce4ec'/><text x='104' y='" << y(static_cast<long double>(value)) + 4 << L"' text-anchor='end'>" << PrintMoney(static_cast<long double>(value)) << L"</text>";
        }
        html << L"<line x1='112' x2='980' y1='" << y(0) << L"' y2='" << y(0) << L"' stroke='#1a2b3e' stroke-width='2'/>";
        struct PrintTip { std::wstring text,color; int center,point; bool negative; };
        std::vector<PrintTip> tips;
        std::vector<PositionLabelRect> occupied;
        for (std::size_t i = 0; i < count; ++i) {
            const auto& bar = bars[start + i]; const int width = 868 / static_cast<int>(count);
            const int x = 112 + static_cast<int>(i) * width;
            for (int j = 0; j < (paired ? 2 : 1); ++j) {
                const auto& value = j ? bar.second : bar.first;
                const auto slot = PositionSlot(112,980,i,count);
                const int bw = paired ? slot.barWidth : width - 18;
                const int bx = paired ? (j ? slot.secondBar : slot.firstBar) : x + 7;
                if (!value) { if(paired)tips.push_back({L"N/A",L"#64748b",bx+bw/2,y(0),false});else html << L"<text x='" << bx << L"' y='" << y(0)-7 << L"' text-anchor='middle'>N/A</text>"; continue; }
                const int point = y(static_cast<long double>(*value)), top = (std::min)(point, y(0)), height = (std::max)(2, std::abs(point - y(0)));
                const auto color = PrintColor(*value);
                html << L"<rect x='" << bx << L"' y='" << top << L"' width='" << bw << L"' height='" << height << L"' fill='" << (j ? L"white" : color) << L"' stroke='" << color << L"' stroke-width='2'/>";
                if (j) {
                    const auto id = L"stop-" + std::to_wstring(start + i);
                    html << L"<defs><pattern id='" << id << L"' width='6' height='6' patternUnits='userSpaceOnUse' patternTransform='rotate(40)'><line y2='6' stroke='" << color << L"'/></pattern></defs><rect x='" << bx << L"' y='" << top << L"' width='" << bw << L"' height='" << height << L"' fill='url(#" << id << L")'/>";
                }
                if(paired) {
                    occupied.push_back({bx,top,bx+bw,top+height});
                    tips.push_back({PrintMoney(*value),color,bx+bw/2,point,*value<0});
                } else html << L"<text x='" << bx+bw/2 << L"' y='" << (*value < 0 ? point + 17 : point - 8) << L"' text-anchor='middle' fill='" << color << L"'>" << PrintMoney(*value) << L"</text>";
            }
            html << L"<text x='" << (paired ? (PositionSlot(112,980,i,count).left+PositionSlot(112,980,i,count).right)/2 : x+width/2) << L"' y='264' text-anchor='middle'>" << PrintEscape(bar.label) << L"</text>";
        }
        for(const auto& tip:tips) {
            const auto r=PositionTipLabel(tip.center,tip.point,tip.negative,static_cast<int>(tip.text.size())*8+4,15,112,980,20,251,occupied);
            occupied.push_back(r);
            const int center=(r.left+r.right)/2, edge=tip.negative?r.top:r.bottom;
            if(std::abs(edge-tip.point)>5||std::abs(center-tip.center)>2)
                html << L"<line x1='" << tip.center << L"' y1='" << tip.point << L"' x2='" << center << L"' y2='" << edge << L"' stroke='" << tip.color << L"'/>";
            html << L"<rect x='" << r.left << L"' y='" << r.top << L"' width='" << r.right-r.left << L"' height='" << r.bottom-r.top << L"' fill='white'/><text x='" << center << L"' y='" << r.top+12 << L"' text-anchor='middle' fill='" << tip.color << L"'>" << tip.text << L"</text>";
        }
        html << L"</svg></div>";
    }
    if (bars.empty()) html << L"<p>No chart data available.</p>";
    return html.str();
}
inline std::wstring PrintTable(const std::vector<std::wstring>& headings, const PerformanceRows& rows)
{
    std::wstring html = L"<table><thead><tr>";
    for (const auto& heading : headings) html += L"<th>" + PrintEscape(heading) + L"</th>";
    html += L"</tr></thead><tbody>";
    for (const auto& row : rows) {
        html += L"<tr>";
        for (std::size_t i=0;i<row.size();++i) {
            const auto heading=i<headings.size()?headings[i]:L"";
            const bool result=heading==L"Result"||heading==L"Open P/L"||heading==L"Stop P/L"||
                ((heading==L"Year"||heading==L"Month")&&!row.empty()&&row[0]!=L"Stored samples");
            html+=L"<td style='white-space:pre-line'>"+(result?PrintResultText(row[i]):PrintEscape(row[i]))+L"</td>";
        }
        html += L"</tr>";
    }
    return html + L"</tbody></table>";
}
inline std::wstring PrintDocument(const std::wstring& title, const std::wstring& scope,
    const std::wstring& captured, const std::wstring& body)
{
    return L"<!doctype html><html lang='en'><meta charset='utf-8'><title>MCST - " + PrintEscape(title) +
        L"</title><style>@page{size:A4 landscape;margin:12mm}*{box-sizing:border-box}body{font:12px 'Segoe UI',sans-serif;color:#1a2b3e;margin:20px}h1{font-size:25px}h2{font-size:17px;border-bottom:3px ridge #bdc5cf;padding-bottom:7px;margin-top:24px}p{line-height:1.5}.scope{background:#e1e5eb;padding:15px}.chart{break-inside:avoid;page-break-inside:avoid;margin:10px 0}svg{display:block;width:100%;height:auto;max-height:170mm}svg text{font:12px 'Segoe UI',sans-serif}table{width:100%;border-collapse:collapse;font-size:10px}th,td{border:1px solid #cbd4df;padding:6px;vertical-align:top;overflow-wrap:anywhere}th{background:#edf2f7;text-align:left}thead{display:table-header-group}tr{break-inside:avoid;page-break-inside:avoid}.cards{display:flex;gap:12px;margin:12px 0}.card{flex:1;background:#f8fafc;padding:12px;border:1px solid #dce4ec}.card strong{display:block;font-size:21px;margin-top:5px}.tools{margin-bottom:20px}button{padding:10px 18px;font:inherit;cursor:pointer}@media print{body{margin:0}.tools{display:none}a{color:inherit}}</style>" +
        L"<div class='tools'><button onclick='window.print()'>Print / Save as PDF</button><p>Select a printer, Microsoft Print to PDF, or your browser's Save as PDF destination. For readable charts, keep landscape orientation.</p></div><div class='scope'><h1>" + PrintEscape(title) + L"</h1><p>" + PrintEscape(scope) + L"</p><p>Captured: " + PrintEscape(captured) + L" | MCST-Watchdog 1.22.75</p></div>" + body +
        L"<p>Snapshot report. Missing data is not zero. Stop scenarios are not guaranteed executions; log-derived levels are not broker-confirmed.</p></html>";
}
}
