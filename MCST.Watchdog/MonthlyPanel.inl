// Native, embedded performance panel. Geometry is in 96-DPI logical pixels.
int MonthlyDpi(HWND h) {
    HDC dc = GetDC(h);
    const int dpi = dc ? GetDeviceCaps(dc, LOGPIXELSY) : 96;
    if (dc) ReleaseDC(h, dc);
    return dpi > 0 ? dpi : 96;
}
int MonthlyScale(HWND h, int value) { return MulDiv(value, MonthlyDpi(h), 96); }
void UpdateMonthlyDetails(HWND h) {
    ListView_SetItemCountEx(GetDlgItem(h, kMonthlyTable), static_cast<int>(chartView.tableRows.size()), 0);
    ShowWindow(GetDlgItem(h, kMonthlyTable), chartView.fullReportVisible ? SW_HIDE : SW_SHOW);
    ShowWindow(GetDlgItem(h, 5), chartView.fullReportVisible ? SW_SHOW : SW_HIDE);
    SetDlgItemTextW(h, 5, chartView.fullReport.c_str());
    ShowWindow(GetDlgItem(h, kMonthlyShowAll), chartView.fullReportVisible ? SW_HIDE : SW_SHOW);
    ShowWindow(GetDlgItem(h, kMonthlyReturn), chartView.fullReportVisible ? SW_SHOW : SW_HIDE);
    LayoutMonthlyPerformance(h);
    QueueMonthlyRowsFit(h);
    // A view change replaces one native child control with another at the same bounds.
    // Erase both control backgrounds so old table/report pixels are not retained.
    InvalidateRect(GetDlgItem(h, kMonthlyTable), nullptr, TRUE);
    InvalidateRect(GetDlgItem(h, 5), nullptr, TRUE);
    InvalidateRect(h, nullptr, FALSE);
}
int MonthlyAllRowsTableHeight(HWND h) {
    const HWND list = GetDlgItem(h, kMonthlyTable);
    int rowHeight = MonthlyScale(h, 22), headerHeight = MonthlyScale(h, 26);
    RECT item{};
    if (!chartView.tableRows.empty() && ListView_GetItemRect(list, 0, &item, LVIR_BOUNDS) && item.bottom > item.top)
        rowHeight = static_cast<int>(item.bottom - item.top);
    const HWND header = ListView_GetHeader(list);
    RECT headerRect{};
    if (header && GetWindowRect(header, &headerRect) && headerRect.bottom > headerRect.top)
        headerHeight = static_cast<int>(headerRect.bottom - headerRect.top);
    return mcst::MonthlyExpandedRowsHeight(chartView.tableRows.size(), headerHeight, rowHeight,
        2 * GetSystemMetrics(SM_CYBORDER)).height;
}
void QueueMonthlyRowsFit(HWND h) {
    if (!monthlyShowAllRows || chartView.fullReportVisible || monthlyRowsFitQueued) return;
    monthlyRowsFitQueued = true;
    if (!PostMessageW(h, kMonthlyFitRowsMessage, 0, 0)) monthlyRowsFitQueued = false;
}
void LayoutMonthlyPerformance(HWND h) {
    RECT client{}; GetClientRect(h, &client);
    const int dpi = MonthlyDpi(h);
    const auto px = [dpi](int value) { return MulDiv(value, dpi, 96); };
    const int viewport = static_cast<int>(client.bottom);
    const int baseHeight = (std::max)(px(870), viewport);
    const int baseDocumentHeight = MulDiv(baseHeight, 96, dpi);
    const bool expand = monthlyShowAllRows && !chartView.fullReportVisible;
    const int chartHeight = 250 + (expand ? 0 : (baseDocumentHeight - 870) / 2);
    const int detailTop = 350 + chartHeight + 14;
    const int tableTop = detailTop + 76;
    monthlyTableDocumentTop = px(tableTop);
    monthlyContentHeight = expand ? (std::max)(baseHeight, px(tableTop + 62) + MonthlyAllRowsTableHeight(h)) : baseHeight;
    monthlyScroll = (std::max)(0, (std::min)(monthlyScroll, monthlyContentHeight - viewport));
    SCROLLINFO scroll{};
    scroll.cbSize = sizeof(scroll); scroll.fMask = SIF_RANGE | SIF_PAGE | SIF_POS;
    scroll.nMax = monthlyContentHeight - 1; scroll.nPage = static_cast<UINT>((std::max)(0, viewport)); scroll.nPos = monthlyScroll;
    SetScrollInfo(h, SB_VERT, &scroll, TRUE);
    // GetClientRect again: showing the scrollbar changes the available width.
    GetClientRect(h, &client);
    const int width = MulDiv(static_cast<int>(client.right), 96, dpi);
    const auto move = [&](int id, int x, int y, int w, int height) {
        MoveWindow(GetDlgItem(h, id), px(x), px(y) - monthlyScroll, px((std::max)(1, w)), px(height), FALSE);
    };
    move(kMonthlyPrint, width - 196, 12, 180, 28);
    move(kMonthlyFromLabel, 16, 62, 128, 22); move(1, 16, 86, 124, 28);
    move(kMonthlyToLabel, 152, 62, 128, 22); move(2, 152, 86, 124, 28);
    const int profileWidth = (width - 312) / 2;
    move(kMonthlyProfileLabel, 288, 62, profileWidth, 22); move(6, 288, 86, profileWidth, 28);
    move(kMonthlyAccountLabel, 300 + profileWidth, 62, width - profileWidth - 316, 22);
    move(3, 300 + profileWidth, 86, width - profileWidth - 316, 28);
    move(kMonthlySeriesLabel, 16, 120, width - 32, 22);
    const int seriesWidth = width - 564;
    move(kMonthlySeries, 16, 144, seriesWidth, 270);
    move(4, width - 536, 144, 158, 30); move(7, width - 366, 144, 138, 30);
    move(kMonthlyFull, width - 216, 144, 200, 30);
    move(kMonthlyNote, 16, 180, width - 32, 38);
    const int cardWidth = (width - 68) / 4;
    for (int i = 0; i < 4; ++i) monthlyCards[i] = {px(16 + i * (cardWidth + 12)), px(224) - monthlyScroll,
        px(16 + i * (cardWidth + 12) + cardWidth), px(300) - monthlyScroll};
    move(kMonthlyPrevious, width - 254, 314, 114, 28); move(kMonthlyNext, width - 130, 314, 114, 28);
    move(kMonthlyChart, 16, 350, width - 32, chartHeight);
    monthlyDetailsTitle = {px(16), px(detailTop) - monthlyScroll, px(width - 228), px(detailTop + 26) - monthlyScroll};
    monthlyDetailsNote = {px(16), px(detailTop + 28) - monthlyScroll, px(width - 16), px(detailTop + 72) - monthlyScroll};
    move(kMonthlyShowAll, width - 212, detailTop - 2, 196, 26);
    move(kMonthlyReturn, width - 212, detailTop - 2, 196, 26);
    const int tableHeight = (std::max)(1, monthlyContentHeight - px(tableTop + 62));
    MoveWindow(GetDlgItem(h, kMonthlyTable), px(16), px(tableTop) - monthlyScroll, px(width - 32), tableHeight, FALSE);
    MoveWindow(GetDlgItem(h, 5), px(16), px(tableTop) - monthlyScroll, px(width - 32), tableHeight, FALSE);
    monthlyTotalRect = {px(16), monthlyContentHeight - px(52) - monthlyScroll, px(width - 16), monthlyContentHeight - px(24) - monthlyScroll};
    // Reserve room for the list's own scrollbar; never clip the result column.
    const int tableWidth = px(width - 52);
    const int fractions[] = {26, 18, 11, 10, 19, 16};
    for (int i = 0; i < 6; ++i) ListView_SetColumnWidth(GetDlgItem(h, kMonthlyTable), i, tableWidth * fractions[i] / 100);
    // Repaint after every child has reached its final position. This prevents
    // chart/list pixels copied during a move from surviving in a sibling.
    RedrawWindow(h, nullptr, nullptr, RDW_INVALIDATE | RDW_ERASE | RDW_ALLCHILDREN);
}
void ScrollMonthlyPanel(HWND h, int requested) {
    RECT r{}; GetClientRect(h, &r);
    const int maximum = (std::max)(0, monthlyContentHeight - static_cast<int>(r.bottom));
    const int next = (std::max)(0, (std::min)(requested, maximum));
    if (next != monthlyScroll) { monthlyScroll = next; LayoutMonthlyPerformance(h); }
}
void SetMonthlyReportView(HWND h, bool diagnostic) {
    chartView.fullReportVisible = diagnostic;
    UpdateMonthlyDetails(h);
    ChartButtons(h);
    // Keep the detail heading and its explicit return button within reach.
    ScrollMonthlyPanel(h, monthlyScroll + static_cast<int>(monthlyDetailsTitle.top) - MonthlyScale(h, 8));
    SetFocus(GetDlgItem(h, diagnostic ? 5 : kMonthlyTable));
}
void FitMonthlyRows(HWND h) {
    if (!monthlyShowAllRows || chartView.fullReportVisible || chartView.tableRows.empty() || !IsWindowVisible(h)) return;
    LayoutMonthlyPerformance(h);
    const HWND root = GetAncestor(h, GA_ROOT);
    if (root && !IsZoomed(root)) {
        RECT frame{}, viewport{}, work{};
        if (GetWindowRect(root, &frame) && GetClientRect(h, &viewport)) {
            MONITORINFO monitor{}; monitor.cbSize = sizeof(monitor);
            bool haveWork = GetMonitorInfoW(MonitorFromWindow(root, MONITOR_DEFAULTTONEAREST), &monitor) != FALSE;
            if (haveWork) work = monitor.rcWork;
            else haveWork = SystemParametersInfoW(SPI_GETWORKAREA, 0, &work, 0) != FALSE;
            if (haveWork && work.bottom > work.top) {
                const int oldHeight = static_cast<int>(frame.bottom - frame.top);
                const int chrome = (std::max)(0, oldHeight - static_cast<int>(viewport.bottom));
                const int targetHeight = (std::min)(static_cast<int>(work.bottom - work.top), monthlyContentHeight + chrome);
                if (targetHeight > oldHeight) {
                    const int top = (std::max)(static_cast<int>(work.top), (std::min)(static_cast<int>(frame.top), static_cast<int>(work.bottom) - targetHeight));
                    SetWindowPos(root, nullptr, frame.left, top, frame.right - frame.left, targetHeight, SWP_NOZORDER | SWP_NOACTIVATE);
                }
            }
        }
    }
    // Re-measure after resizing without moving the reader away from the report header.
    LayoutMonthlyPerformance(h);
    ListView_EnsureVisible(GetDlgItem(h, kMonthlyTable), 0, FALSE);

}
void PaintMonthlyPanel(HWND h, HDC dc) {
    RECT client{}; GetClientRect(h, &client);
    FillRect(dc, &client, reinterpret_cast<HBRUSH>(GetStockObject(WHITE_BRUSH)));
    SetBkMode(dc, TRANSPARENT);
    const auto px = [h](int value) { return MonthlyScale(h, value); };
    RECT summary{0, -monthlyScroll, client.right, px(306) - monthlyScroll};
    const auto background = CreateSolidBrush(RGB(225, 229, 235));
    FillRect(dc, &summary, background); DeleteObject(background);
    OpenGroove(dc, RECT{0, px(306) - monthlyScroll, client.right, px(314) - monthlyScroll});
    const int detailDivider = static_cast<int>(monthlyDetailsTitle.top) - px(12);
    OpenGroove(dc, RECT{0, detailDivider, client.right, detailDivider + px(8)});
    auto oldFont = SelectObject(dc, monthlyHeadingFont);
    SetTextColor(dc, RGB(26, 43, 62));
    MonthlyChartText(dc, L"Closed Positions", RECT{px(16), px(10) - monthlyScroll, client.right - px(16), px(38) - monthlyScroll}, DT_LEFT | DT_VCENTER | DT_SINGLELINE);
    SelectObject(dc, monthlyBodyFont);
    SetTextColor(dc, RGB(97, 109, 124));
    MonthlyChartText(dc, L"Monthly results and contributing events", RECT{px(16), px(38) - monthlyScroll, client.right - px(16), px(60) - monthlyScroll}, DT_LEFT | DT_SINGLELINE);
    std::wstring currency, rangeText = L"Unavailable", countText = L"0";
    bool rangeValid = false, rangePartial = false;
    std::int64_t rangeCents = 0;
    const auto* bucket = SelectedMonthlyBucket();
    if (chartView.series < chartView.data.series.size()) {
        currency = chartView.data.series[chartView.series].currency;
        bool sumOk = true;
        for (const auto& month : chartView.buckets) {
            rangePartial = rangePartial || month.Partial();
            if (month.overflow) sumOk = false;
            if (month.HasValue()) {
                rangeValid = true;
                if (sumOk && !mcst::AddReportedMoney(rangeCents, month.cents)) sumOk = false;
            }
        }
        rangeValid = rangeValid && sumOk;
        if (rangeValid) rangeText = SignedMonthlyMoney(rangeCents) + L" " + currency + (rangePartial ? L" *" : L"");
        if (bucket) {
            countText = std::to_wstring(chartView.tableRows.size());
        }
    }
    mcst::PerformanceAmount todayAmount, monthAmount;
    if (chartView.series < chartView.data.series.size()) {
        const auto& selected = chartView.data.series[chartView.series];
        const mcst::PerformanceSeries scope{selected.profile, selected.account, selected.currency};
        const auto today = now().substr(0, 10);
        todayAmount = mcst::ReportedPerformanceRange(chartView.currentHistory, scope, today, today);
        monthAmount = mcst::ReportedPerformanceRange(chartView.currentHistory, scope, today.substr(0, 7) + L"-01", today);
    }
    const auto amountText = [&](const mcst::PerformanceAmount& amount) {
        return amount.Available() ? SignedMonthlyMoney(amount.cents) + L" " + currency + (amount.missing ? L" *" : L"") : L"Unavailable";
    };
    const auto asOf = now().substr(0, 10);
    const std::wstring labels[] = {L"Today " + asOf + L" *", L"MTD to " + asOf + L" *", L"Selected date range", L"Contributing events (month)"};
    const std::wstring values[] = {amountText(todayAmount), amountText(monthAmount), rangeText, countText};
    for (int i = 0; i < 4; ++i) {
        auto fill = CreateSolidBrush(RGB(248, 250, 252));
        FillRect(dc, &monthlyCards[i], fill); DeleteObject(fill);
        RECT label = monthlyCards[i]; label.left += px(14); label.top += px(10); label.right -= px(12); label.bottom = label.top + px(22);
        SelectObject(dc, monthlyBodyFont); SetTextColor(dc, RGB(77, 91, 109));
        MonthlyChartText(dc, labels[i], label, DT_LEFT | DT_SINGLELINE | DT_END_ELLIPSIS);
        RECT number = label; number.top += px(24); number.bottom = monthlyCards[i].bottom - px(8);
        SelectObject(dc, monthlyNumberFont);
        const bool valid = i == 0 ? todayAmount.Available() : i == 1 ? monthAmount.Available() : i == 2 && rangeValid;
        const auto value = i == 0 ? todayAmount.cents : i == 1 ? monthAmount.cents : i == 2 ? rangeCents : 0;
        SetTextColor(dc, valid && value != 0 ? (value < 0 ? RGB(176, 59, 53) : RGB(36, 117, 68)) : RGB(26, 43, 62));
        MonthlyChartText(dc, values[i], number, DT_LEFT | DT_SINGLELINE | DT_END_ELLIPSIS);
    }
    SelectObject(dc, monthlyHeadingFont); SetTextColor(dc, RGB(26, 43, 62));
    MonthlyChartText(dc, L"Monthly result", RECT{px(16), px(314) - monthlyScroll, client.right - px(264), px(342) - monthlyScroll}, DT_LEFT | DT_VCENTER | DT_SINGLELINE);
    MonthlyChartText(dc, chartView.fullReportVisible ? L"Diagnostic report and stored history" : chartView.detailTitle,
        monthlyDetailsTitle, DT_LEFT | DT_SINGLELINE | DT_END_ELLIPSIS);
    SelectObject(dc, monthlyBodyFont); SetTextColor(dc, RGB(91, 104, 120));
    MonthlyChartText(dc, chartView.fullReportVisible ? L"Complete diagnostic report, including excluded rows and account snapshots."
        : chartView.detailNote, monthlyDetailsNote, DT_LEFT | DT_WORDBREAK);
    if (!chartView.fullReportVisible) {
        auto fill = CreateSolidBrush(RGB(237, 246, 242)); FillRect(dc, &monthlyTotalRect, fill); DeleteObject(fill);
        RECT label = monthlyTotalRect; label.left += px(10); label.right -= px(10);
        SelectObject(dc, monthlyHeadingFont); SetTextColor(dc, RGB(26, 43, 62));
        MonthlyChartText(dc, L"Total", label, DT_LEFT | DT_VCENTER | DT_SINGLELINE);
        const std::wstring total = bucket && chartView.detailReconciled
            ? SignedMonthlyMoney(bucket->cents) + L" " + currency : L"Unavailable / withheld";
        SetTextColor(dc, bucket && chartView.detailReconciled && bucket->cents != 0
            ? (bucket->cents < 0 ? RGB(176, 59, 53) : RGB(36, 117, 68)) : RGB(26, 43, 62));
        MonthlyChartText(dc, total, label, DT_RIGHT | DT_VCENTER | DT_SINGLELINE);
    }
    SelectObject(dc, oldFont);
}
void InitializeMonthlyPanel(HWND h) {
    monthlyPreferences = LoadTradingPerformancePreferences();
    monthlyShowAllRows = monthlyPreferences.showAllRows;
    monthlyRowsFitQueued = false;
    const int dpi = MonthlyDpi(h);
    const auto font = [dpi](int points, int weight, const wchar_t* face = L"Segoe UI") {
        return CreateFontW(-MulDiv(points, dpi, 72), 0, 0, 0, weight, FALSE, FALSE, FALSE,
            DEFAULT_CHARSET, OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS, CLEARTYPE_QUALITY, DEFAULT_PITCH, face);
    };
    monthlyBodyFont = font(10, FW_NORMAL); monthlyHeadingFont = font(11, FW_SEMIBOLD); monthlyNumberFont = font(17, FW_SEMIBOLD);
    monthlyReportFont = font(10, FW_NORMAL, L"Consolas");
    const auto add = [&](const wchar_t* cls, const wchar_t* title, DWORD style, int id) {
        HWND control = CreateWindowW(cls, title, WS_CHILD | WS_VISIBLE | WS_CLIPSIBLINGS | style, 0, 0, 1, 1, h,
            reinterpret_cast<HMENU>(static_cast<INT_PTR>(id)), GetModuleHandleW(nullptr), nullptr);
        SendMessageW(control, WM_SETFONT, reinterpret_cast<WPARAM>(monthlyBodyFont), FALSE);
        return control;
    };
    add(L"STATIC", L"From (YYYY-MM-DD)", 0, kMonthlyFromLabel);
    add(L"STATIC", L"To (YYYY-MM-DD)", 0, kMonthlyToLabel);
    add(L"STATIC", L"Broker/profile (blank = all)", 0, kMonthlyProfileLabel);
    add(L"STATIC", L"Account (blank = all)", 0, kMonthlyAccountLabel);
    add(L"STATIC", L"Result series - broker / account / currency", 0, kMonthlySeriesLabel);
    add(L"EDIT", (monthlyPreferences.from.empty() ? now().substr(0, 4) + L"-01-01" : monthlyPreferences.from).c_str(), WS_BORDER | WS_TABSTOP | ES_AUTOHSCROLL, 1);
    add(L"EDIT", (monthlyPreferences.to.empty() ? now().substr(0, 10) : monthlyPreferences.to).c_str(), WS_BORDER | WS_TABSTOP | ES_AUTOHSCROLL, 2);
    add(L"EDIT", monthlyPreferences.profile.c_str(), WS_BORDER | WS_TABSTOP | ES_AUTOHSCROLL, 6);
    add(L"EDIT", monthlyPreferences.account.c_str(), WS_BORDER | WS_TABSTOP | ES_AUTOHSCROLL, 3);
    for (const int id : {1, 2, 3, 6}) SendDlgItemMessageW(h, id, EM_SETLIMITTEXT, 255, 0);
    add(L"COMBOBOX", L"", CBS_DROPDOWNLIST | WS_VSCROLL | WS_TABSTOP, kMonthlySeries);
    add(L"BUTTON", L"Refresh / Calculate", WS_TABSTOP, 4);
    add(L"BUTTON", L"Save current view...", WS_TABSTOP, 7);
    add(L"BUTTON", L"Print / PDF...", WS_TABSTOP, kMonthlyPrint);
    add(L"BUTTON", L"Show diagnostic report", WS_TABSTOP, kMonthlyFull);
    add(L"BUTTON", L"Return to trade table", WS_TABSTOP, kMonthlyReturn);
    add(L"BUTTON", L"< Previous year", WS_TABSTOP, kMonthlyPrevious);
    add(L"BUTTON", L"Next year >", WS_TABSTOP, kMonthlyNext);
    add(L"STATIC", L"", 0, kMonthlyNote);
    add(L"BUTTON", L"Show all rows", WS_TABSTOP | BS_AUTOCHECKBOX, kMonthlyShowAll);
    SendDlgItemMessageW(h, kMonthlyShowAll, BM_SETCHECK, monthlyShowAllRows ? BST_CHECKED : BST_UNCHECKED, 0);
    add(L"MCSTMonthlyPnlChart", L"", WS_BORDER | WS_TABSTOP, kMonthlyChart);
    HWND list = add(WC_LISTVIEWW, L"", WS_TABSTOP | WS_BORDER | LVS_REPORT | LVS_OWNERDATA | LVS_SHOWSELALWAYS, kMonthlyTable);
    ListView_SetExtendedListViewStyle(list, LVS_EX_FULLROWSELECT | LVS_EX_DOUBLEBUFFER);
    const wchar_t* headers[] = {L"Time (as reported)", L"Instrument", L"Side", L"Quantity", L"Entry value", L"Result"};
    for (int i = 0; i < 6; ++i) {
        LVCOLUMNW column{}; column.mask = LVCF_TEXT | LVCF_WIDTH | LVCF_FMT;
        column.pszText = const_cast<wchar_t*>(headers[i]); column.cx = 120; column.fmt = i >= 3 ? LVCFMT_RIGHT : LVCFMT_LEFT;
        ListView_InsertColumn(list, i, &column);
    }
    HWND output = add(L"EDIT", L"", WS_BORDER | WS_VSCROLL | WS_HSCROLL | WS_TABSTOP | ES_MULTILINE | ES_READONLY | ES_AUTOHSCROLL | ES_AUTOVSCROLL, 5);
    SendMessageW(output, WM_SETFONT, reinterpret_cast<WPARAM>(monthlyReportFont), FALSE);
    SendMessageW(output, EM_SETLIMITTEXT, 0x7ffffffe, 0);
    monthlyScroll = 0; monthlyWheelRemainder = 0;
    LayoutMonthlyPerformance(h);
    UpdateMonthlyDetails(h);
}
void DestroyMonthlyPanel() {
    for (HFONT font : {monthlyBodyFont, monthlyHeadingFont, monthlyNumberFont, monthlyReportFont}) if (font) DeleteObject(font);
    monthlyBodyFont = monthlyHeadingFont = monthlyNumberFont = monthlyReportFont = nullptr;
}
LRESULT MonthlyTableNotify(HWND h, NMHDR* header) {
    if (header->code == NM_CLICK) {
        const auto& click = *reinterpret_cast<const NMITEMACTIVATE*>(header);
        if (click.iItem >= 0 && static_cast<size_t>(click.iItem) < chartView.tableOrder.size() && click.iSubItem >= 0 && click.iSubItem < 6)
            ShowClippedPerformanceCell(h, click, chartView.tableRows[chartView.tableOrder[click.iItem]][click.iSubItem]);
        return 0;
    }

    if (header->code == LVN_GETDISPINFOW) {
        auto* info = reinterpret_cast<NMLVDISPINFOW*>(header);
        if ((info->item.mask & LVIF_TEXT) && info->item.iItem >= 0 && info->item.iSubItem >= 0 && info->item.iSubItem < 6 &&
            static_cast<std::size_t>(info->item.iItem) < chartView.tableOrder.size()) {
            info->item.pszText = const_cast<wchar_t*>(chartView.tableRows[chartView.tableOrder[info->item.iItem]][info->item.iSubItem].c_str());
        }
        return 0;
    }
    if (header->code == NM_CUSTOMDRAW) {
        auto* draw = reinterpret_cast<NMLVCUSTOMDRAW*>(header);
        if (draw->nmcd.dwDrawStage == CDDS_PREPAINT) return CDRF_NOTIFYITEMDRAW;
        if (draw->nmcd.dwDrawStage == CDDS_ITEMPREPAINT) return CDRF_NOTIFYSUBITEMDRAW;
        if (draw->nmcd.dwDrawStage == (CDDS_ITEMPREPAINT | CDDS_SUBITEM) && draw->iSubItem == 5 &&
            draw->nmcd.dwItemSpec < chartView.tableOrder.size()) {
            const auto& amount = chartView.tableRows[chartView.tableOrder[draw->nmcd.dwItemSpec]][5];
            draw->clrText = !amount.empty() && amount[0] == L'-' ? RGB(176, 59, 53) : RGB(36, 117, 68);
            return CDRF_NEWFONT;
        }
        return CDRF_DODEFAULT;
    }
    if (header->code == LVN_COLUMNCLICK) {
        const int column = reinterpret_cast<NMLISTVIEW*>(header)->iSubItem;
        // Text columns sort lexically as reported. Result sorts by exact integer cents.
        if (column < 0 || column >= 6 || column == 3 || column == 4) return 0;
        chartView.sortAscending = chartView.sortColumn != column || !chartView.sortAscending;
        chartView.sortColumn = column;
        std::stable_sort(chartView.tableOrder.begin(), chartView.tableOrder.end(), [column](std::size_t a, std::size_t b) {
            const auto& left = chartView.tableRows[a][column]; const auto& right = chartView.tableRows[b][column];
            int comparison = column == 0 ? chartView.tableTimes[a].compare(chartView.tableTimes[b]) : left.compare(right);
            if (column == 5) {
                const auto l = chartView.tableCents[a], r = chartView.tableCents[b];
                comparison = l < r ? -1 : l > r ? 1 : 0;
            }
            return chartView.sortAscending ? comparison < 0 : comparison > 0;
        });
        InvalidateRect(GetDlgItem(h, kMonthlyTable), nullptr, FALSE);
        return 0;
    }
    return 0;
}

void SaveMonthlyPreferences(HWND h) {
    KillTimer(h, kMonthlyPreferencesTimer);
    TradingPerformancePreferences next = monthlyPreferences;
    next.from = text(h, 1); next.to = text(h, 2);
    next.profile = text(h, 6); next.account = text(h, 3);
    // Never replace a valid saved range with an unfinished date edit.
    if (!mcst::ChartIsoDate(next.from) || !mcst::ChartIsoDate(next.to) || next.from > next.to) {
        if (monthlyShowAllRows != monthlyPreferences.showAllRows) {
            monthlyPreferenceSaveFailed = !SaveTradingPerformanceShowAllRows(monthlyShowAllRows);
            if (!monthlyPreferenceSaveFailed) monthlyPreferences.showAllRows = monthlyShowAllRows;
            ChartButtons(h);
        }
        return;
    }
    next.showAllRows = monthlyShowAllRows;
    if (chartView.series < chartView.data.series.size()) {
        const auto& series = chartView.data.series[chartView.series];
        next.seriesProfile = series.profile; next.seriesAccount = series.account; next.currency = series.currency;
    }
    next.selectedMonth = chartView.selectedMonth;
    if (chartView.start < chartView.buckets.size()) next.visibleMonth = chartView.buckets[chartView.start].month;
    if (next.from == monthlyPreferences.from && next.to == monthlyPreferences.to && next.profile == monthlyPreferences.profile &&
        next.account == monthlyPreferences.account && next.seriesProfile == monthlyPreferences.seriesProfile &&
        next.seriesAccount == monthlyPreferences.seriesAccount && next.currency == monthlyPreferences.currency &&
        next.selectedMonth == monthlyPreferences.selectedMonth && next.visibleMonth == monthlyPreferences.visibleMonth &&
        next.showAllRows == monthlyPreferences.showAllRows) return;
    monthlyPreferenceSaveFailed = !SaveTradingPerformancePreferences(next);
    if (!monthlyPreferenceSaveFailed) monthlyPreferences = std::move(next);
    ChartButtons(h);
}
