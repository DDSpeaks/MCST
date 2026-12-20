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
    return L"<div class='card'>" + mcst::PrintEscape(title) + L"<strong>" + mcst::PrintEscape(value) + L"</strong></div>";
}
std::wstring BuildClosedPrintDocument()
{
    std::wstring scope = L"No selected result series", body = L"<p>Bare $ defaults to USD; explicit currency codes take priority.</p>";
    if (chartView.series < chartView.data.series.size()) {
        const auto& series = chartView.data.series[chartView.series];
        scope = ChartSeriesLabel(series) + L" | Chart/table: " + chartView.data.from + L" to " + chartView.data.to;
        const auto today = now().substr(0, 10);
        const mcst::PerformanceSeries selected{series.profile, series.account, series.currency};
        const auto daily = mcst::ReportedPerformanceRange(chartView.currentHistory, selected, today, today);
        const auto month = mcst::ReportedPerformanceRange(chartView.currentHistory, selected, today.substr(0, 7) + L"-01", today);
        body = L"<div class='cards'>" + PrintAmountCard(L"Reported realized today: " + today, OpenAmount(daily, series.currency)) +
            PrintAmountCard(L"Reported realized month to: " + today, OpenAmount(month, series.currency)) + L"</div>";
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
    body += L"<p>Bare $ defaults to USD; explicit currency codes take priority.</p>";
    return mcst::PrintDocument(L"Closed Positions", scope, now(), body);
}
std::wstring BuildOpenPrintDocument()
{
    const auto currency = openSelection.currency;
    const auto scope = openSelection.profile + L" / " + openSelection.account + L" / " + currency;
    const auto combined=mcst::CombineGroups(openMonthGroups,openView.current,currency);
    std::wstring body = L"<p>" + mcst::PrintEscape(openStatus) + L"</p><div class='cards'>" +
        PrintAmountCard(L"Reported realized today", GroupText(openDayGroups)) +
        PrintAmountCard(L"Reported realized this month", GroupText(openMonthGroups)) +
        PrintAmountCard(L"Open P/L now", OpenAmount(openView.current, currency)) +
        PrintAmountCard(L"Reported month + open", GroupText(combined)) + L"</div>";
    body += L"<p>Realized and open amounts are added only within the same currency. No FX conversion. Today's realized result is already part of MTD. Historical coverage/costs are unverified.</p>";
    body += L"<h2>All open positions</h2><div class='cards'>" + PrintAmountCard(L"Current P/L", OpenAmount(openView.current,currency)) +
        PrintAmountCard(L"Estimated P/L at stops (fills unverified)", OpenAmount(openView.stop,currency)) + L"</div>";
    std::vector<mcst::PrintBar> bars;
    for (const auto& p : openView.positions) bars.push_back({p.instrument + (p.logStop ? L" (log)" : L""),
        p.currentKnown ? std::optional<std::int64_t>(p.current) : std::nullopt,
        p.stopKnown ? std::optional<std::int64_t>(p.stop) : std::nullopt});
    body += L"<p>Bare $ defaults to USD; explicit currency codes take priority. MC FX conversions are estimates; quote timestamps unavailable.</p>";
    body += L"<h2>By position — all positions in selected scope</h2><p>Solid: current P/L; hatched: stop-level P/L. Log-derived values are estimates, not broker-confirmed.</p>" + mcst::PrintBars(bars,true,currency);
    mcst::PerformanceRows rows;
    for (const auto& row : openTableRows) rows.emplace_back(row.begin(),row.end());
    body += mcst::PrintTable({L"Instrument",L"Side",L"Qty",L"Avg entry",L"Open P/L",L"Stop P/L",L"Stop price",L"Protection / source"},rows);
    const auto periodToday = now().substr(0, 10);
    const auto historyFrom = openPreferences.period == 0 ? periodToday : openPreferences.period == 1 ? periodToday.substr(0, 7) + L"-01" : openPreferences.from;
    const auto historyTo = openPreferences.period == 2 ? openPreferences.to : periodToday;
    body += L"<p>History range: " + mcst::PrintEscape(historyFrom) + L" to " + mcst::PrintEscape(historyTo) + L"</p>";
    body += L"<h2>P/L history — stored samples</h2><p>Navy: reported realized MTD; green: reported realized MTD + open P/L; orange: realized MTD + estimated stop P/L. Same saved period/custom dates as the tab. Monthly resets and data gaps are not joined.</p>";
    struct Sample { std::wstring stamp; std::int64_t minute=0, realized=0, combined=0, stop=0; bool r=false,c=false,st=false; };
    std::vector<Sample> samples;
    long double minimum=0,maximum=100;
    for (const auto& row : openSamples) {
        if (row.size()<4) continue;
        Sample sample;sample.stamp=row[0];std::wstring parsedCurrency;std::int64_t open=0;
        if(!mcst::PerformanceMinute(row[0],sample.minute))continue;
        sample.r=!row[3].empty()&&mcst::ParseReportedMoney(row[3]+L" "+currency,parsedCurrency,sample.realized);
        sample.combined=sample.realized;
        sample.c=sample.r&&!row[1].empty()&&mcst::ParseReportedMoney(row[1]+L" "+currency,parsedCurrency,open)&&mcst::AddReportedMoney(sample.combined,open);
        if(sample.r){minimum=(std::min)(minimum,static_cast<long double>(sample.realized));maximum=(std::max)(maximum,static_cast<long double>(sample.realized));}
        if(sample.c){minimum=(std::min)(minimum,static_cast<long double>(sample.combined));maximum=(std::max)(maximum,static_cast<long double>(sample.combined));}
        sample.stop=sample.realized; sample.st=sample.r&&!row[2].empty()&&mcst::ParseReportedMoney(row[2]+L" "+currency,parsedCurrency,open)&&mcst::AddReportedMoney(sample.stop,open);
        if(sample.st){minimum=(std::min)(minimum,static_cast<long double>(sample.stop));maximum=(std::max)(maximum,static_cast<long double>(sample.stop));}
        samples.push_back(sample);
    }
    if (!samples.empty()) {
        body+=L"<div class='chart'><svg viewBox='0 0 1000 260' role='img' aria-label='Stored P/L history'>";
        const auto y=[&](long double value){return 30+static_cast<int>((maximum-value)*170/(maximum-minimum));};
        for(int i=0;i<=4;++i){const auto value=maximum-(maximum-minimum)*i/4;body+=L"<line x1='112' x2='980' y1='"+std::to_wstring(y(value))+L"' y2='"+std::to_wstring(y(value))+L"' stroke='#dce4ec'/><text x='104' y='"+std::to_wstring(y(value)+4)+L"' text-anchor='end'>"+mcst::PrintMoney(static_cast<std::int64_t>(value))+L"</text>";}
        for(int series=0;series<3;++series){
            std::wstring path;bool previous=false;
            for(std::size_t i=0;i<samples.size();++i){const auto& sample=samples[i];
                if(!(series==2?sample.st:series?sample.c:sample.r)){previous=false;continue;}
                if(i&&(sample.stamp.substr(0,7)!=samples[i-1].stamp.substr(0,7)||sample.minute-samples[i-1].minute>(std::max)(std::int64_t{5},openHistoryBucketMinutes*2)))previous=false;
                const int x=112+static_cast<int>((sample.minute-samples.front().minute)*868/(std::max)(std::int64_t{1},samples.back().minute-samples.front().minute));
                body+=L"<circle cx='"+std::to_wstring(x)+L"' cy='"+std::to_wstring(y(static_cast<long double>(series==2?sample.stop:series?sample.combined:sample.realized)))+L"' r='1.5' fill='"+(series==2?L"#dc7d1e":series?L"#247544":L"#1a2b3e")+L"'/>";
                path+=(previous?L" L":L" M")+std::to_wstring(x)+L","+std::to_wstring(y(static_cast<long double>(series==2?sample.stop:series?sample.combined:sample.realized)));previous=true;
            }
            body+=L"<path d='"+path+L"' fill='none' stroke='"+(series==2?L"#dc7d1e":series?L"#247544":L"#1a2b3e")+L"' stroke-width='2'/>";
        }
        body+=L"<text x='112' y='245'>"+mcst::PrintEscape(samples.front().stamp)+L"</text><text x='980' y='245' text-anchor='end'>"+mcst::PrintEscape(samples.back().stamp)+L"</text></svg></div>";
    } else body+=L"<p>No stored snapshots in the selected history period.</p>";
    return mcst::PrintDocument(L"Open Positions",scope,now()+L" | Source snapshot: "+openStamp,body);
}
void PrintClosedReport(HWND owner) { OpenPerformancePrintPreview(owner,L"Closed-Trades",BuildClosedPrintDocument()); }
void PrintOpenReport(HWND owner) { OpenPerformancePrintPreview(owner,L"Open-Positions",BuildOpenPrintDocument()); }
