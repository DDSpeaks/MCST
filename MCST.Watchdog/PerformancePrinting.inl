// UI-thread report snapshots. HTML/SVG avoids screen clipping and supports multipage printer/PDF output.
void OpenPerformancePrintPreview(HWND owner, const std::wstring& title, const std::wstring& html)
{
    try {
        const auto directory = std::filesystem::path(GetApplicationDirectory()) / L"TradingData" / L"PrintReports";
        std::filesystem::create_directories(directory);
        static unsigned sequence = 0;
        auto stamp = now();
        for (auto& ch : stamp) if (ch == L':' || ch == L' ') ch = L'-';
        const auto path = directory / (title + L"-" + stamp + L"-" + std::to_wstring(GetTickCount64()) + L"-" + std::to_wstring(++sequence) + L".html");
        if (html.size() > static_cast<std::size_t>((std::numeric_limits<int>::max)())) throw std::runtime_error("Report too large");
        const int length = static_cast<int>(html.size());
        const int count = WideCharToMultiByte(CP_UTF8, WC_ERR_INVALID_CHARS, html.data(), length, nullptr, 0, nullptr, nullptr);
        if (count <= 0) throw std::runtime_error("Invalid report Unicode");
        std::string encoded(static_cast<std::size_t>(count), '\0');
        if (WideCharToMultiByte(CP_UTF8, WC_ERR_INVALID_CHARS, html.data(), length, encoded.data(), count, nullptr, nullptr) != count) throw std::runtime_error("UTF-8 conversion failed");
        std::ofstream file(path, std::ios::binary | std::ios::trunc);
        file.write(encoded.data(), static_cast<std::streamsize>(encoded.size())); file.flush();
        const bool good = static_cast<bool>(file); file.close();
        if (!good || file.fail()) throw std::runtime_error("Print report write failed");
        if (reinterpret_cast<INT_PTR>(ShellExecuteW(owner, L"open", path.c_str(), nullptr, nullptr, SW_SHOWNORMAL)) <= 32)
            MessageBoxW(owner, (L"Report saved, but the default browser could not be opened. Open this file and choose Print / Save as PDF:\n" + path.wstring()).c_str(), L"Print preview", MB_OK | MB_ICONERROR);
    } catch (const std::exception&) {
        MessageBoxW(owner, L"Could not create the print report. Check write access to TradingData/PrintReports.", L"Print / PDF", MB_OK | MB_ICONERROR);
    }
}
std::wstring PrintAmountCard(const std::wstring& title, const std::wstring& value)
{
    return L"<div class='card'>" + mcst::PrintEscape(title) + L"<strong>" + mcst::PrintResultText(value) + L"</strong></div>";
}
std::wstring BuildClosedPrintDocument()
{
    std::wstring scope = L"No selected result series", body = L"<p>Bare $ defaults to USD; explicit currency codes take priority.</p>";
    if (chartView.series < chartView.data.series.size()) {
        const auto& series = chartView.data.series[chartView.series];
        scope = ChartSeriesLabel(series) + L" | Chart/table: " + chartView.data.from + L" to " + chartView.data.to;
        const auto today = now().substr(0, 10);
        const auto groups=ClosedSummaryGroups();
        body=L"<p>Summary cards: selected account, all reported currencies. Chart and event table: selected currency. Watchdog reporting currency applies; missing FX remains separate / partial.</p><div class='cards'>"+
            PrintAmountCard(L"Reported realized today: "+today,GroupText(groups[0]))+
            PrintAmountCard(L"Reported realized month to: "+today,GroupText(groups[1]))+
            PrintAmountCard(L"Selected date range (account)",GroupText(groups[2]))+L"</div>";
        const auto count = mcst::MonthlyYearCount(chartView.buckets, chartView.start);
        std::vector<mcst::PrintBar> bars;
        for (std::size_t i = chartView.start; i < chartView.buckets.size() && i < chartView.start + count; ++i) {
            const auto& bucket = chartView.buckets[i];
            bars.push_back({bucket.month + (bucket.Partial() ? L" *" : L""), bucket.HasValue() ? std::optional<std::int64_t>(bucket.cents) : std::nullopt, std::nullopt});
        }
        body += L"<h2>Monthly reported P/L — " + mcst::PrintEscape(mcst::MonthlyYearCaption(chartView.buckets, chartView.start)) + L"</h2>" + mcst::PrintBars(bars, false, series.currency);
    }
    if (chartView.dirty) body += L"<p>Filters have been edited; this report uses the last calculated selection shown above.</p>";
    body += L"<p>Reported history P/L is provisional; history coverage, event semantics and costs are unverified. * = partial.</p>";
    body += L"<h2>" + mcst::PrintEscape(chartView.detailTitle) + L"</h2><p>" + mcst::PrintEscape(chartView.detailNote) + L"</p>";
    mcst::PerformanceRows rows;
    for (auto index : chartView.tableOrder) if (index < chartView.tableRows.size())
        rows.emplace_back(chartView.tableRows[index].begin(), chartView.tableRows[index].end());
    body += mcst::PrintTable({L"Time",L"Instrument",L"Side",L"Quantity",L"Entry value",L"Result"}, rows);
    if (chartView.detailReconciled && chartView.series < chartView.data.series.size()) {
        const auto* bucket = SelectedMonthlyBucket();
        if (bucket) body += L"<p><b>Selected month total: " + mcst::PrintMoney(bucket->cents) + L" " + mcst::PrintEscape(chartView.data.series[chartView.series].currency) + L"</b></p>";
    } else body += L"<p>Selected month total unavailable or not reconciled.</p>";
    body += L"<p>Bare $ defaults to USD; explicit currency codes take priority.</p><p>"+mcst::PrintEscape(ReportingCurrencyNote())+L"</p>";
    return mcst::PrintDocument(L"Closed Positions", scope, now(), body);
}
std::wstring BuildOpenPrintDocument()
{
    const auto currency = openSelection.currency;
    const auto scope = openSelection.profile + L" / " + openSelection.account + L" / " + currency;
    const auto combined=openCombinedGroups;
    std::wstring body = L"<p>" + mcst::PrintEscape(openStatus) + L"</p><div class='cards'>" +
        PrintAmountCard(L"Reported realized today", GroupText(openDayGroups)) +
        PrintAmountCard(L"Reported realized this month", GroupText(openMonthGroups)) +
        PrintAmountCard(L"Open P/L now", OpenAmount(openView.current, currency)) +
        PrintAmountCard(L"Reported month + open", GroupText(combined)) + L"</div>";
    body += L"<p>Realized and open amounts are added only within the same currency. Watchdog reporting currency applies; missing FX remains separate / partial. Today's realized result is already part of MTD. Historical coverage/costs are unverified.</p>";
    body += L"<h2>All open positions</h2><div class='cards'>" + PrintAmountCard(L"Current P/L", OpenAmount(openView.current,currency)) +
        PrintAmountCard(L"Estimated P/L at stops (fills unverified)", OpenAmount(openView.stop,currency)) + L"</div>";
    std::vector<mcst::PrintBar> bars;
    for (const auto& p : openView.positions) bars.push_back({p.instrument + (p.stale?L" (stale)":L"") + (p.logStop ? L" (log)" : L""),
        p.currentKnown && (p.currency==openView.series.currency) ? std::optional<std::int64_t>(p.current) : std::nullopt,
        p.stopKnown && (p.currency==openView.series.currency) ? std::optional<std::int64_t>(p.stop) : std::nullopt});
    body += L"<p>Bare $ defaults to USD; explicit currency codes take priority. ECB daily reference conversions are reporting estimates, not execution rates; Legacy MC historical dates retained.</p>";
    body += L"<h2>By position — all positions in selected scope</h2><p>Solid: current P/L; hatched: stop-level P/L. Log-derived values are estimates, not broker-confirmed.</p>" + mcst::PrintBars(bars,true,currency);
    mcst::PerformanceRows rows;
    for (std::size_t i=0;i<openTableRows.size();++i) { const auto& row=openTableRows[i]; rows.emplace_back(row.begin(),row.end()); if(i<openProtectionDetails.size())rows.back()[7]=openProtectionDetails[i]; }
    body += mcst::PrintTable({L"Instrument",L"Side",L"Qty",L"Avg entry",L"Open P/L",L"Stop P/L",L"Stop price",L"Protection / source"},rows);
    body += L"<p>History selection: " + mcst::PrintEscape(openHistoryScope.profile+L" / "+openHistoryScope.account+L" / "+openHistoryScope.currency+L" | "+openHistory.from+L" to "+openHistory.to) + L" (exclusive end).</p>";
    body += L"<h2>P/L history</h2><p>Navy: realized MTD; green: realized MTD + open P/L; orange: realized MTD + estimated stop P/L. Same observations as the tab; data gaps and month boundaries are not joined.</p>";
    if(openHistoryPeak)body+=L"<p>Purple: observed High Water Mark.</p>";
    if(openHistoryDrawdown)body+=L"<p>Red: observed Drawdown.</p>";
    const auto& period=openHistory;const auto range=ReportHistoryAxis(period,3,openHistoryPeak,openHistoryDrawdown);
    if(period.foreignClosed||period.fxMissingSamples)body+=L"<p>PARTIAL FX: known selected-currency subtotal; historical conversions pending or unavailable.</p>";
    if(period.excluded)body+=L"<p>Partial reported history; excluded events: "+std::to_wstring(period.excluded)+L".</p>";
    if(period.foreignClosed)body+=L"<p>Native-currency subtotal only. Other-currency P/L events excluded (no historical FX): "+std::to_wstring(period.foreignClosed)+L".</p>";
    const bool usable=std::any_of(period.points.begin(),period.points.end(),[](const auto& point){return point.value[0]||point.value[1]||point.value[2];});
    if(usable) {
        body+=L"<div class='chart'><svg viewBox='0 0 1000 260' role='img' aria-label='Stored P/L history'>";
        for(long double v=range.hi;v>=range.lo-range.step/100;v-=range.step){
            if(v<static_cast<long double>(INT64_MIN)||v>=static_cast<long double>(INT64_MAX))continue;
            const auto value=static_cast<std::int64_t>(std::round(v));const auto y=std::to_wstring(30+HistoryY(range,value,170));
            body+=L"<line x1='112' x2='980' y1='"+y+L"' y2='"+y+L"' stroke='"+(value==0?L"#8291a0":L"#dce4ec")+L"' stroke-width='"+(value==0?L"2":L"1")+L"'/><text x='104' y='"+std::to_wstring(34+HistoryY(range,value,170))+L"' text-anchor='end'>"+mcst::PrintMoney(value)+L"</text>";
        }
        for(int series:{3,4,0,2,1}) {
            if((series==3&&!openHistoryPeak)||(series==4&&!openHistoryDrawdown))continue;
            std::wstring path;
            for(const auto& point:HistoryTrace(period,series,range,868,170,true)) {
                const auto x=std::to_wstring(112+point.x),y=std::to_wstring(30+point.y);
                if(!point.connect)body+=L"<circle cx='"+x+L"' cy='"+y+L"' r='2.5' fill='"+reportHistoryHex[series]+L"'/>";
                path+=(point.connect?L" L":L" M")+x+L","+y;
            }
            body+=L"<path d='"+path+L"' fill='none' stroke='"+reportHistoryHex[series]+L"' stroke-width='"+(series==1?L"3":L"2")+L"'/>";
        }
        body+=L"<text x='112' y='245'>"+mcst::PrintEscape(period.from)+L"</text><text x='980' y='245' text-anchor='end'>"+mcst::PrintEscape(period.to)+L" (exclusive)</text></svg><p>Last observation: "+mcst::PrintEscape(period.points.back().stamp)+L"</p></div>";
    } else body+=L"<p>No usable P/L observations in the selected history period.</p>";
    return mcst::PrintDocument(L"Open Positions",scope,now()+L" | Source snapshot: "+openStamp,body);
}
void PrintClosedReport(HWND owner) { OpenPerformancePrintPreview(owner,L"Closed-Trades",BuildClosedPrintDocument()); }
void PrintOpenReport(HWND owner) { OpenPerformancePrintPreview(owner,L"Open-Positions",BuildOpenPrintDocument()); }
