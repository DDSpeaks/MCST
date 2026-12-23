// Included within TradingPerformance.cpp's anonymous namespace. UI-thread snapshot only.
constexpr int kMonthlyChart = 8, kMonthlyFull = 9, kMonthlySeries = 10;
constexpr int kMonthlyPrevious = 11, kMonthlyNext = 12, kMonthlyNote = 13, kMonthlyTable = 14;
constexpr int kMonthlyFromLabel = 20, kMonthlyToLabel = 21, kMonthlyAccountLabel = 22;
constexpr int kMonthlyProfileLabel = 23, kMonthlySeriesLabel = 24, kMonthlyShowAll = 25, kMonthlyReturn = 26, kMonthlyPrint = 27;
constexpr std::size_t kMonthlyPageSize=12;
struct MonthlyChartView {
    mcst::MonthlyChartData data;
    mcst::PerformanceRows currentHistory, rangeHistory;
    std::vector<mcst::MonthlyChartBucket> buckets;
    mcst::MonthlyChartLayout layout;
    std::wstring fullReport, selectedMonth, detailText, detailTitle, detailNote;
    std::vector<std::array<std::wstring, 6>> tableRows;
    std::vector<std::size_t> tableOrder;
    std::vector<std::int64_t> tableCents;
    std::vector<std::wstring> tableTimes;
    std::size_t series = 0, start = 0;
    std::uint64_t storageRevision=0;
    std::wstring loadedDay;
    ULONGLONG refreshed=0;
    bool dirty = false, fullReportVisible = false, detailReconciled = false;
    int sortColumn = -1;
    bool sortAscending = true;
};
MonthlyChartView chartView;
TradingPerformancePreferences monthlyPreferences;
bool monthlyRestoringPreferences = false, monthlyPreferenceSaveFailed = false;
constexpr UINT_PTR kMonthlyPreferencesTimer = 2032;
void SaveMonthlyPreferences(HWND h);
void QueueMonthlyPreferences(HWND h) { SetTimer(h, kMonthlyPreferencesTimer, 500, nullptr); }
HFONT monthlyBodyFont = nullptr, monthlyHeadingFont = nullptr, monthlyNumberFont = nullptr, monthlyReportFont = nullptr;
int monthlyScroll = 0, monthlyContentHeight = 0, monthlyWheelRemainder = 0;
bool monthlyShowAllRows = false, monthlyRowsFitQueued = false;
int monthlyTableDocumentTop = 0;
constexpr UINT kMonthlyFitRowsMessage = WM_APP + 135;
void QueueMonthlyRowsFit(HWND h);
void FitMonthlyRows(HWND h);
RECT monthlyCards[4]{}, monthlyDetailsTitle{}, monthlyDetailsNote{}, monthlyTotalRect{};
void LayoutMonthlyPerformance(HWND h);
void UpdateMonthlyDetails(HWND h);
void PaintMonthlyPanel(HWND h, HDC dc);
void OpenGroove(HDC dc, RECT area);
void InitializeMonthlyPanel(HWND h);
void DestroyMonthlyPanel();
std::wstring ChartSeriesLabel(const mcst::MonthlyChartSeries& series) {
    return series.profile + L"  /  " + series.account + L"  /  " +
        (series.currency.empty() ? L"unknown currency" : series.currency);
}
std::wstring SignedMonthlyMoney(std::int64_t cents) {
    return (cents > 0 ? L"+" : L"") + mcst::DisplayMoneyText(cents);
}
// Same account/currency grouping used by Open Positions and Performance History.
// A chart currency is a display filter; it cannot hide another realized currency
// from the account-level summary cards.
std::array<mcst::MoneyGroups,3> ClosedSummaryGroups() {
    std::array<mcst::MoneyGroups,3> result;
    if(chartView.series>=chartView.data.series.size())return result;
    const auto& series=chartView.data.series[chartView.series];
    const mcst::PerformanceSeries scope{series.profile,series.account,series.currency};
    const auto today=now().substr(0,10),month=today.substr(0,7)+L"-01";
    result[1]=ReportingRealizedGroups(chartView.currentHistory,scope,month,today);
    result[0]=ReportingRealizedGroups(chartView.currentHistory,scope,today,today,
        result[1].size()==1?result[1].begin()->first:L"");
    result[2]=ReportingRealizedGroups(chartView.rangeHistory,scope,chartView.data.from,chartView.data.to);
    return result;
}
std::wstring GroupAmount(const mcst::MoneyGroups::value_type&);
std::wstring GroupText(const mcst::MoneyGroups&);
const mcst::MonthlyChartBucket* SelectedMonthlyBucket() {
    for (const auto& bucket : chartView.buckets) {
        if (bucket.month == chartView.selectedMonth) return &bucket;
    }
    return nullptr;
}
void ChartButtons(HWND h) {
    EnableWindow(GetDlgItem(h, kMonthlyPrevious), chartView.start > 0);
    EnableWindow(GetDlgItem(h, kMonthlyNext),
        chartView.start + mcst::MonthlyYearCount(chartView.buckets, chartView.start) < chartView.buckets.size());
    EnableWindow(GetDlgItem(h, kMonthlySeries), !chartView.data.series.empty());
    std::wstring note = chartView.dirty
        ? L"Filters changed. Press Refresh / Calculate. Chart and details still use the previous filters."
        : L"Cards: selected account, all reported currencies. Chart/table: selected currency. Watchdog reporting currency applies; missing FX remains separate / partial. * = partial. Select a month for events.";
    if (!chartView.dirty) {
        const auto today = now().substr(0, 10);
        note = L"Today/MTD: " + today.substr(0, 7) + L"-01 to " + today + L"; chart/table: " + chartView.data.from + L" to " + chartView.data.to + L". " + note;
    }
    if (monthlyPreferenceSaveFailed) note = L"Could not save your selection. Check write access to the Watchdog INI. " + note;
    SetDlgItemTextW(h, kMonthlyNote, note.c_str());
    SetDlgItemTextW(h, kMonthlyFull, chartView.fullReportVisible ? L"Return to trade table" : L"Show diagnostic report");
}
void ShowMonthlyDrill(HWND h, std::size_t month) {
    if (chartView.series >= chartView.data.series.size() || month >= chartView.buckets.size()) return;
    const auto& series = chartView.data.series[chartView.series];
    const auto& bucket = chartView.buckets[month];
    const auto details = mcst::MonthlyContributingEvents(chartView.data, series, bucket);
    chartView.selectedMonth = bucket.month;
    chartView.fullReportVisible = false;
    chartView.detailReconciled = details.reconciled;
    chartView.sortColumn = -1;
    chartView.detailTitle = bucket.month + L" - result-contributing events";
    chartView.detailNote = ChartSeriesLabel(series) + L"  |  " + chartView.data.from + L" to " + chartView.data.to;
    if (bucket.Partial()) chartView.detailNote += L"  |  Partial result: some amounts could not be read. See diagnostic report.";
    if (!details.available) chartView.detailNote += bucket.overflow
        ? L"  |  Total withheld: amount overflow."
        : L"  |  No calculable result; missing data is not zero.";
    else if (!details.reconciled) chartView.detailNote += L"  |  Total withheld: reconciliation failed.";
    chartView.tableRows.clear();
    chartView.tableCents.clear();
    chartView.tableTimes.clear();
    chartView.tableOrder.clear();
    std::wostringstream out;
    out << L"MONTH EVENTS: " << bucket.month << L" | " << ChartSeriesLabel(series) << L"\r\n";
    out << L"Snapshot range: " << chartView.data.from << L" through " << chartView.data.to << L" (inclusive).\r\n";
    out << L"Only non-zero amounts included in the selected bar are shown.\r\n";
    out << L"Timestamp\tInstrument\tSide\tQuantity\tEntry value (native)\tResult (" << series.currency << L")\r\n";
    for (const auto* event : details.events) {
        const auto& row = event->row;
        chartView.tableOrder.push_back(chartView.tableRows.size());
        chartView.tableCents.push_back(event->cents);
        const auto colon = row[3].find(L':');
        std::wstring time;
        if (colon != std::wstring::npos) {
            time = row[3].substr(colon >= 2 ? colon - 2 : 0);
            while (!time.empty() && time.front() == L' ') time.erase(0, 1);
            if (time.size() > 1 && time[1] == L':') time.insert(0, 1, L'0');
        }
        chartView.tableTimes.push_back(row[2] + L" " + time);
        const auto& trade = event->trade;
        const auto side = trade.side.empty() ? L"Unavailable" : trade.side;
        const auto quantity = trade.quantity.empty() ? L"Unavailable" : mcst::ReportQuantityText(trade.quantity);
        const auto entryValue = mcst::DisplayDecimal(mcst::EntryValueText(trade.quantity, trade.averageEntryPrice, trade.decimalSeparator));
        chartView.tableRows.push_back({row[3], row[4], side, quantity, entryValue, SignedMonthlyMoney(event->cents)});
        out << row[3] << L"\t" << row[4] << L"\t" << side << L"\t" << quantity
            << L"\t" << entryValue << L"\t" << SignedMonthlyMoney(event->cents) << L"\r\n";
    }
    if (details.events.empty()) out << (bucket.HasValue()
        ? L"No non-zero contributing events.\r\n" : L"No contributing events available.\r\n");
    if (details.reconciled) out << L"Total: " << series.currency << L" " << mcst::DisplayMoneyText(details.cents) << L"\r\n";
    else out << L"Total unavailable or withheld.\r\n";
    out << L"Reported P/L, not verified net profit. Full-month coverage and costs are not certified.\r\n";
    if (bucket.Partial()) out << L"Partial result: unparsed amounts are excluded. See diagnostic report for all stored rows.\r\n";
    chartView.detailText = out.str();
    UpdateMonthlyDetails(h);
    ChartButtons(h);
    if (!monthlyRestoringPreferences) QueueMonthlyPreferences(h);
    InvalidateRect(GetDlgItem(h, kMonthlyChart), nullptr, FALSE);
}
void ResetMonthlySeries(HWND h, bool keepPage) {
    chartView.selectedMonth.clear();
    chartView.buckets.clear();
    chartView.layout = {};
    if (chartView.series < chartView.data.series.size()) {
        chartView.buckets = mcst::MonthlyChartBuckets(chartView.data, chartView.data.series[chartView.series]);
    }
    if (!keepPage) chartView.start = chartView.buckets.empty() ? 0
        : mcst::MonthlyYearStart(chartView.buckets, chartView.buckets.size() - 1);
    chartView.tableRows.clear();
    chartView.tableCents.clear();
    chartView.tableTimes.clear();
    chartView.tableOrder.clear();
    chartView.detailReconciled = false;
    chartView.fullReportVisible = false;
    chartView.detailTitle = L"Select a month";
    chartView.detailNote = L"Only non-zero events in the selected result are shown.";
    chartView.detailText = L"No calculable results on this year page. Missing data is not zero.\r\n";
    const auto end = chartView.start + mcst::MonthlyYearCount(chartView.buckets, chartView.start);
    // Start with the latest calculable month on the visible year page.
    std::size_t selection = end;
    for (auto i = end; i > chartView.start; --i) {
        if (chartView.buckets[i - 1].HasValue()) { selection = i - 1; break; }
    }
    if (selection < end) ShowMonthlyDrill(h, selection);
    else UpdateMonthlyDetails(h);
    ChartButtons(h);
    InvalidateRect(GetDlgItem(h, kMonthlyChart), nullptr, FALSE);
}
void SetMonthlyChartData(HWND h, const std::vector<std::vector<std::wstring>>& rows, const std::wstring& from,
    const std::wstring& to, const std::wstring& account, const std::wstring& profile, const std::wstring& fullReport,
    const std::vector<std::vector<std::wstring>>& contextRows = {},
    const mcst::PerformanceRows& currentHistory = {}) {
    chartView.currentHistory = currentHistory;
    chartView.rangeHistory = rows;
    mcst::MonthlyChartSeries previous;
    bool hadPrevious = chartView.series < chartView.data.series.size();
    if (hadPrevious) previous = chartView.data.series[chartView.series];
    else if (!monthlyPreferences.seriesProfile.empty() || !monthlyPreferences.seriesAccount.empty()) {
        previous = {monthlyPreferences.seriesProfile, monthlyPreferences.seriesAccount, monthlyPreferences.currency};
        hadPrevious = true;
    }
    chartView.data = mcst::BuildMonthlyChart(rows, from, to, account, profile, contextRows);
    if(!reportingTarget.empty()) {
        std::set<std::pair<std::wstring,std::wstring>> accounts;
        for(const auto& item:chartView.data.series)accounts.insert({item.profile,item.account});
        chartView.data.series.clear();
        for(const auto& item:accounts)chartView.data.series.push_back({item.first,item.second,reportingTarget});
        if(hadPrevious)previous.currency=reportingTarget;
    }
    chartView.fullReport = fullReport;
    chartView.dirty = false;
    chartView.series = hadPrevious ? chartView.data.series.size() : 0;
    SendDlgItemMessageW(h, kMonthlySeries, CB_RESETCONTENT, 0, 0);
    for (std::size_t i = 0; i < chartView.data.series.size(); ++i) {
        const auto& item = chartView.data.series[i];
        const auto label = ChartSeriesLabel(item);
        SendDlgItemMessageW(h, kMonthlySeries, CB_ADDSTRING, 0, reinterpret_cast<LPARAM>(label.c_str()));
        if (hadPrevious && item == previous) chartView.series = i;
    }
    SendDlgItemMessageW(h, kMonthlySeries, CB_SETCURSEL,
        chartView.series < chartView.data.series.size() ? static_cast<WPARAM>(chartView.series) : static_cast<WPARAM>(-1), 0);
    ResetMonthlySeries(h, false);
    if (monthlyRestoringPreferences && !monthlyPreferences.visibleMonth.empty()) {
        for (std::size_t i = 0; i < chartView.buckets.size(); ++i) {
            if (chartView.buckets[i].month == monthlyPreferences.visibleMonth) {
                chartView.start = mcst::MonthlyYearStart(chartView.buckets, i);
                ResetMonthlySeries(h, true);
                break;
            }
        }
    }
    if (monthlyRestoringPreferences && !monthlyPreferences.selectedMonth.empty()) {
        for (std::size_t i = 0; i < chartView.buckets.size(); ++i) {
            if (chartView.buckets[i].month == monthlyPreferences.selectedMonth) {
                chartView.start = mcst::MonthlyYearStart(chartView.buckets, i);
                ShowMonthlyDrill(h, i);
                break;
            }
        }
    }
    if (hadPrevious && chartView.series >= chartView.data.series.size()) {
        chartView.detailTitle = L"Select a result series";
        chartView.detailNote = L"The previous broker/account/currency is unavailable in this range. Choose a series above.";
        chartView.detailText = chartView.detailNote + L"\r\n";
        UpdateMonthlyDetails(h);
    }
}
void ClearMonthlyChart(HWND h, const std::wstring& error, const std::wstring& fullReport) {
    chartView = MonthlyChartView{};
    chartView.data.error = error;
    chartView.fullReport = fullReport;
    chartView.fullReportVisible = true;
    chartView.detailTitle = L"Report unavailable";
    chartView.detailNote = L"Correct the error below and refresh.";
    SendDlgItemMessageW(h, kMonthlySeries, CB_RESETCONTENT, 0, 0);
    ChartButtons(h);
    UpdateMonthlyDetails(h);
    InvalidateRect(GetDlgItem(h, kMonthlyChart), nullptr, FALSE);
}
void MonthlyChartText(HDC dc, const std::wstring& value, RECT area, UINT flags) {
    DrawTextW(dc, value.c_str(), static_cast<int>(value.size()), &area, flags | DT_NOPREFIX);
}
void PaintMonthlyChart(HWND h, HDC dc, int width, int height) {
    const RECT entire{0, 0, width, height};
    FillRect(dc, &entire, reinterpret_cast<HBRUSH>(GetStockObject(WHITE_BRUSH)));
    auto oldFont = SelectObject(dc, monthlyBodyFont ? monthlyBodyFont : GetStockObject(DEFAULT_GUI_FONT));
    SetBkMode(dc, TRANSPARENT);
    SetTextColor(dc, RGB(31, 45, 65));
    if (!chartView.data.error.empty() || chartView.series >= chartView.data.series.size()) {
        MonthlyChartText(dc, chartView.data.error.empty() ? L"Choose a result series above, or refresh to load monthly History."
            : chartView.data.error, RECT{24, 30, width - 24, height - 20}, DT_LEFT | DT_WORDBREAK);
        chartView.layout = {};
        SelectObject(dc, oldFont);
        return;
    }
    const auto& series = chartView.data.series[chartView.series];
    chartView.layout = mcst::LayoutMonthlyChart(chartView.buckets, chartView.start,
        mcst::MonthlyYearCount(chartView.buckets, chartView.start), width, height);
    const auto& plot = chartView.layout;
    MonthlyChartText(dc, L"Monthly reported P/L  /  " + series.currency,
        RECT{16, 8, width / 2 - 60, 36}, DT_LEFT | DT_VCENTER | DT_SINGLELINE | DT_END_ELLIPSIS);
    SelectObject(dc, monthlyNumberFont ? monthlyNumberFont : GetStockObject(DEFAULT_GUI_FONT));
    MonthlyChartText(dc, mcst::MonthlyYearCaption(chartView.buckets, chartView.start),
        RECT{width / 2 - 90, 2, width / 2 + 90, 40}, DT_CENTER | DT_VCENTER | DT_SINGLELINE);
    SelectObject(dc, monthlyBodyFont ? monthlyBodyFont : GetStockObject(DEFAULT_GUI_FONT));
    if (plot.bars.empty()) { SelectObject(dc, oldFont); return; }
    auto pen = CreatePen(PS_SOLID, 1, RGB(222, 228, 235));
    auto oldPen = SelectObject(dc, pen);
    for (int step = 0; step <= 4; ++step) {
        const int y = plot.top + (plot.bottom - plot.top) * step / 4;
        MoveToEx(dc, plot.left, y, nullptr);
        LineTo(dc, plot.right, y);
    }
    SelectObject(dc, oldPen);
    DeleteObject(pen);
    pen = CreatePen(PS_SOLID, 1, RGB(155, 167, 181));
    oldPen = SelectObject(dc, pen);
    MoveToEx(dc, plot.left, plot.top, nullptr); LineTo(dc, plot.left, plot.bottom);
    MoveToEx(dc, plot.left, plot.zero, nullptr); LineTo(dc, plot.right, plot.zero);
    MonthlyChartText(dc, mcst::DisplayMoneyText(plot.maximum), RECT{4, plot.top - 8, plot.left - 8, plot.top + 14}, DT_RIGHT | DT_SINGLELINE);
    MonthlyChartText(dc, mcst::DisplayMoneyText(plot.minimum), RECT{4, plot.bottom - 12, plot.left - 8, plot.bottom + 12}, DT_RIGHT | DT_SINGLELINE);
    if (plot.minimum < 0 && plot.maximum > 0) MonthlyChartText(dc, L"0.00", RECT{4, plot.zero - 9, plot.left - 8, plot.zero + 12}, DT_RIGHT | DT_SINGLELINE);
    static const wchar_t* months[] = {L"Jan", L"Feb", L"Mar", L"Apr", L"May", L"Jun", L"Jul", L"Aug", L"Sep", L"Oct", L"Nov", L"Dec"};
    for (const auto& bar : plot.bars) {
        const auto& bucket = chartView.buckets[bar.index];
        const COLORREF color = !bucket.HasValue() ? RGB(166, 175, 186)
            : (bucket.cents < 0 ? RGB(200, 89, 84) : (bucket.cents > 0 ? RGB(81, 157, 111) : RGB(69, 118, 167)));
        auto brush = CreateSolidBrush(color);
        const RECT box{bar.left, bar.top, bar.right, bar.bottom};
        FillRect(dc, &box, brush); DeleteObject(brush);
        if (chartView.selectedMonth == bucket.month) {
            auto selected = CreatePen(PS_SOLID, 2, RGB(29, 58, 88));
            auto savedPen = SelectObject(dc, selected);
            auto savedBrush = SelectObject(dc, GetStockObject(NULL_BRUSH));
            Rectangle(dc, bar.left - 2, bar.top - 2, bar.right + 2, bar.bottom + 2);
            SelectObject(dc, savedBrush); SelectObject(dc, savedPen); DeleteObject(selected);
        }
        std::wstring label = bucket.HasValue() ? SignedMonthlyMoney(bucket.cents)
            : (bucket.overflow ? L"!" : L"no data");
        if (bucket.Partial()) label += L"*";
        const int labelTop = bucket.HasValue() && bucket.cents < 0
            ? (std::min)(height - 48, bar.bottom + 2) : (std::max)(36, bar.top - 22);
        const COLORREF labelColor = !bucket.HasValue() ? RGB(97, 109, 124)
            : (bucket.cents > 0 ? RGB(36, 117, 68) : (bucket.cents < 0 ? RGB(176, 59, 53) : RGB(31, 45, 65)));
        const COLORREF previousColor = SetTextColor(dc, labelColor);
        MonthlyChartText(dc, label, RECT{bar.hitLeft, labelTop, bar.hitRight, labelTop + 18}, DT_CENTER | DT_SINGLELINE | DT_END_ELLIPSIS);
        SetTextColor(dc, previousColor);
        const int monthIndex = std::stoi(bucket.month.substr(5, 2)) - 1;
        MonthlyChartText(dc, months[monthIndex], RECT{bar.hitLeft, plot.bottom + 28, bar.hitRight, height - 8}, DT_CENTER | DT_SINGLELINE);
    }
    SelectObject(dc, oldPen); DeleteObject(pen); SelectObject(dc, oldFont);
    (void)h;
}
LRESULT CALLBACK MonthlyChartProc(HWND h, UINT message, WPARAM w, LPARAM l) {
    if (message == WM_PAINT) {
        PAINTSTRUCT paint{};
        HDC target = BeginPaint(h, &paint);
        RECT r{}; GetClientRect(h, &r);
        const int width = static_cast<int>(r.right), height = static_cast<int>(r.bottom);
        HDC memory = CreateCompatibleDC(target);
        HBITMAP bitmap = memory ? CreateCompatibleBitmap(target, (std::max)(1, width), (std::max)(1, height)) : nullptr;
        if (memory && bitmap) {
            auto old = SelectObject(memory, bitmap);
            PaintMonthlyChart(h, memory, width, height);
            BitBlt(target, 0, 0, width, height, memory, 0, 0, SRCCOPY);
            SelectObject(memory, old);
        } else PaintMonthlyChart(h, target, width, height);
        if (bitmap) DeleteObject(bitmap);
        if (memory) DeleteDC(memory);
        EndPaint(h, &paint);
        return 0;
    }
    if (message == WM_GETDLGCODE) return DLGC_WANTARROWS;
    if (message == WM_ERASEBKGND) return 1;
    if (message == WM_SIZE) { chartView.layout = {}; InvalidateRect(h, nullptr, FALSE); return 0; }
    if (message == WM_LBUTTONDOWN) {
        SetFocus(h);
        RECT r{}; GetClientRect(h, &r);
        chartView.layout = mcst::LayoutMonthlyChart(chartView.buckets, chartView.start,
            mcst::MonthlyYearCount(chartView.buckets, chartView.start), static_cast<int>(r.right), static_cast<int>(r.bottom));
        const int hit = mcst::HitMonthlyChart(chartView.layout, static_cast<short>(LOWORD(l)), static_cast<short>(HIWORD(l)));
        if (hit >= 0) ShowMonthlyDrill(GetParent(h), static_cast<std::size_t>(hit));
        return 0;
    }
    if (message == WM_KEYDOWN && (w == VK_LEFT || w == VK_RIGHT || w == VK_HOME || w == VK_END)) {
        const auto count = mcst::MonthlyYearCount(chartView.buckets, chartView.start);
        if (count) {
            std::size_t index = chartView.start;
            for (std::size_t i = chartView.start; i < chartView.start + count; ++i)
                if (chartView.buckets[i].month == chartView.selectedMonth) index = i;
            if (w == VK_LEFT && index > chartView.start) --index;
            if (w == VK_RIGHT && index + 1 < chartView.start + count) ++index;
            if (w == VK_HOME) index = chartView.start;
            if (w == VK_END) index = chartView.start + count - 1;
            ShowMonthlyDrill(GetParent(h), index);
        }
        return 0;
    }
    return DefWindowProcW(h, message, w, l);
}
