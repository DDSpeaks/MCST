// Included within TradingPerformance.cpp's anonymous namespace. UI-thread snapshot only.
constexpr int kMonthlyChart=8,kMonthlyFull=9,kMonthlySeries=10,kMonthlyPrevious=11,kMonthlyNext=12,kMonthlyNote=13;
struct MonthlyChartView {
    mcst::MonthlyChartData data;
    std::vector<mcst::MonthlyChartBucket> buckets;
    mcst::MonthlyChartLayout layout;
    std::wstring fullReport,selectedMonth;
    std::size_t series=0,start=0;
    bool dirty=false;
};
MonthlyChartView chartView;
constexpr std::size_t kMonthlyPageSize=12;
std::wstring ChartSeriesLabel(const mcst::MonthlyChartSeries& series){
    return series.profile+L" | "+series.account+L" | "+(series.currency.empty()?L"unparsed currency":series.currency);
}
void ChartButtons(HWND h){
    EnableWindow(GetDlgItem(h,kMonthlyPrevious),chartView.start>0&&!chartView.data.series.empty());
    EnableWindow(GetDlgItem(h,kMonthlyNext),chartView.start+kMonthlyPageSize<chartView.buckets.size());
    EnableWindow(GetDlgItem(h,kMonthlySeries),!chartView.data.series.empty());
    SetDlgItemTextW(h,kMonthlyNote,chartView.dirty?L"Filters changed. Press Refresh / Calculate. The displayed chart and details use the previous selection.":
        L"Stored reported P/L: click a month for events. * = excluded amounts; grey = unavailable, not zero.");
}
void ResetMonthlySeries(HWND h,bool keepPage){
    chartView.selectedMonth.clear();chartView.buckets.clear();chartView.layout={};
    if(chartView.series<chartView.data.series.size())chartView.buckets=mcst::MonthlyChartBuckets(chartView.data,chartView.data.series[chartView.series]);
    if(!keepPage)chartView.start=chartView.buckets.size()>kMonthlyPageSize?chartView.buckets.size()-kMonthlyPageSize:0;
    ChartButtons(h);InvalidateRect(GetDlgItem(h,kMonthlyChart),nullptr,TRUE);
}
void SetMonthlyChartData(HWND h,const std::vector<std::vector<std::wstring>>& rows,const std::wstring& from,
    const std::wstring& to,const std::wstring& account,const std::wstring& profile,const std::wstring& fullReport){
    mcst::MonthlyChartSeries previous;bool had=chartView.series<chartView.data.series.size();if(had)previous=chartView.data.series[chartView.series];
    chartView.data=mcst::BuildMonthlyChart(rows,from,to,account,profile);chartView.fullReport=fullReport;chartView.dirty=false;chartView.series=0;
    SendDlgItemMessageW(h,kMonthlySeries,CB_RESETCONTENT,0,0);
    for(std::size_t i=0;i<chartView.data.series.size();++i){const auto& item=chartView.data.series[i];auto label=ChartSeriesLabel(item);SendDlgItemMessageW(h,kMonthlySeries,CB_ADDSTRING,0,reinterpret_cast<LPARAM>(label.c_str()));if(had&&item==previous)chartView.series=i;}
    if(!chartView.data.series.empty())SendDlgItemMessageW(h,kMonthlySeries,CB_SETCURSEL,static_cast<WPARAM>(chartView.series),0);
    ResetMonthlySeries(h,false);
}
void ClearMonthlyChart(HWND h,const std::wstring& error,const std::wstring& fullReport){
    chartView=MonthlyChartView{};chartView.data.error=error;chartView.fullReport=fullReport;
    SendDlgItemMessageW(h,kMonthlySeries,CB_RESETCONTENT,0,0);ChartButtons(h);InvalidateRect(GetDlgItem(h,kMonthlyChart),nullptr,TRUE);
}
void ShowMonthlyDrill(HWND h,std::size_t month){
    if(chartView.series>=chartView.data.series.size()||month>=chartView.buckets.size())return;
    const auto& series=chartView.data.series[chartView.series];const auto& bucket=chartView.buckets[month];chartView.selectedMonth=bucket.month;
    std::wostringstream out;out<<L"MONTH EVENTS: "<<bucket.month<<L" | "<<ChartSeriesLabel(series)<<L"\r\n";
    out<<L"Snapshot range: "<<chartView.data.from<<L" through "<<chartView.data.to<<L" (inclusive). Dates as displayed in MC.\r\n";
    if(bucket.HasValue())out<<L"Reported P/L included in bar: "<<series.currency<<L" "<<mcst::ReportedMoneyText(bucket.cents)<<L"\r\n";
    else out<<(bucket.overflow?L"Bar total WITHHELD: amount overflow.\r\n":L"No calculable amount for this currency/month; unavailable is not zero.\r\n");
    out<<L"Included rows: "<<bucket.counted<<L"; unparsed/excluded rows: "<<bucket.excluded<<L"; other-currency rows: "<<bucket.otherCurrency<<L"\r\n";
    if(bucket.Partial())out<<L"PARTIAL: the excluded rows below are not included in the bar.\r\n";
    out<<L"Provisional reported P/L, not verified net profit. Other currencies are listed for context but never added to this bar.\r\nOnly stored/exposed history is included; full month coverage is not certified. Full report shows collection status.\r\n\r\n";
    out<<L"Timestamp | Profile | Account | Instrument | Side | Quantity | Price | Reported P/L | Treatment\r\n";
    const auto events=mcst::MonthlyChartDrillRows(chartView.data,series,bucket.month);
    if(events.empty())out<<L"No stored events for this month/account in the selected range. No zero result is inferred.\r\n";
    for(const auto* event:events){const auto& r=event->row;out<<r[3]<<L" | "<<r[0]<<L" | "<<r[1]<<L" | "<<r[4]<<L" | "<<r[5]<<L" | "<<r[6]<<L" | "<<r[7]<<L" | "<<r[8]<<L" | ";
        if(!event->parsed)out<<L"EXCLUDED: unparsed amount or unknown currency";
        else if(event->currency!=series.currency)out<<L"EXCLUDED from this bar: other currency";
        else out<<L"INCLUDED";
        out<<L"\r\n";
    }
    out<<L"\r\nFull report returns to all filtered results. Save current view... exports these month events.\r\n";
    SetDlgItemTextW(h,5,out.str().c_str());InvalidateRect(GetDlgItem(h,kMonthlyChart),nullptr,TRUE);
}
void MonthlyChartText(HDC dc,const std::wstring& value,RECT area,UINT flags){DrawTextW(dc,value.c_str(),static_cast<int>(value.size()),&area,flags|DT_NOPREFIX);}
void PaintMonthlyChart(HWND h,HDC dc,int width,int height){
    RECT entire{0,0,width,height};FillRect(dc,&entire,reinterpret_cast<HBRUSH>(GetStockObject(WHITE_BRUSH)));
    auto oldFont=SelectObject(dc,GetStockObject(DEFAULT_GUI_FONT));SetBkMode(dc,TRANSPARENT);SetTextColor(dc,RGB(36,42,50));
    if(!chartView.data.error.empty()||chartView.data.series.empty()){
        MonthlyChartText(dc,chartView.data.error.empty()?L"Refresh / Calculate to load monthly History.":chartView.data.error,RECT{24,30,width-24,height-20},DT_LEFT|DT_WORDBREAK);
        chartView.layout={};SelectObject(dc,oldFont);return;
    }
    const auto& series=chartView.data.series[chartView.series];
    chartView.layout=mcst::LayoutMonthlyChart(chartView.buckets,chartView.start,kMonthlyPageSize,width,height);const auto& plot=chartView.layout;
    MonthlyChartText(dc,ChartSeriesLabel(series)+L" - monthly reported P/L",RECT{12,5,width-12,30},DT_LEFT|DT_SINGLELINE|DT_END_ELLIPSIS);
    if(plot.bars.empty()){SelectObject(dc,oldFont);return;}
    auto pen=CreatePen(PS_SOLID,1,RGB(170,178,188));auto oldPen=SelectObject(dc,pen);
    MoveToEx(dc,plot.left,plot.top,nullptr);LineTo(dc,plot.left,plot.bottom);MoveToEx(dc,plot.left,plot.zero,nullptr);LineTo(dc,plot.right,plot.zero);
    MonthlyChartText(dc,mcst::ReportedMoneyText(plot.maximum),RECT{4,plot.top-8,plot.left-8,plot.top+14},DT_RIGHT|DT_SINGLELINE);
    MonthlyChartText(dc,mcst::ReportedMoneyText(plot.minimum),RECT{4,plot.bottom-12,plot.left-8,plot.bottom+12},DT_RIGHT|DT_SINGLELINE);
    if(plot.minimum<0&&plot.maximum>0)MonthlyChartText(dc,L"0.00",RECT{4,plot.zero-9,plot.left-8,plot.zero+12},DT_RIGHT|DT_SINGLELINE);
    for(const auto& bar:plot.bars){const auto& bucket=chartView.buckets[bar.index];
        const COLORREF color=!bucket.HasValue()?RGB(150,157,165):(bucket.cents<0?RGB(198,55,55):(bucket.cents>0?RGB(38,145,88):RGB(63,112,173)));
        auto brush=CreateSolidBrush(color);RECT box{bar.left,bar.top,bar.right,bar.bottom};FillRect(dc,&box,brush);DeleteObject(brush);
        if(chartView.selectedMonth==bucket.month){auto selected=CreatePen(PS_SOLID,2,RGB(35,80,160));auto savedPen=SelectObject(dc,selected);auto savedBrush=SelectObject(dc,GetStockObject(NULL_BRUSH));Rectangle(dc,bar.left-2,bar.top-2,bar.right+2,bar.bottom+2);SelectObject(dc,savedBrush);SelectObject(dc,savedPen);DeleteObject(selected);}
        std::wstring label=bucket.HasValue()?mcst::ReportedMoneyText(bucket.cents):(bucket.overflow?L"!":(bucket.excluded?L"?":L"no data"));if(bucket.Partial())label+=L"*";
        const int labelTop=bucket.HasValue()&&bucket.cents<0?(std::min)(height-48,bar.bottom+2):(std::max)(34,bar.top-22);
        MonthlyChartText(dc,label,RECT{bar.hitLeft,labelTop,bar.hitRight,labelTop+18},DT_CENTER|DT_SINGLELINE|DT_END_ELLIPSIS);
        MonthlyChartText(dc,bucket.month,RECT{bar.hitLeft,plot.bottom+28,bar.hitRight,height-8},DT_CENTER|DT_SINGLELINE);
    }
    SelectObject(dc,oldPen);DeleteObject(pen);SelectObject(dc,oldFont);
    (void)h;
}
LRESULT CALLBACK MonthlyChartProc(HWND h,UINT message,WPARAM w,LPARAM l){
    if(message==WM_PAINT){PAINTSTRUCT paint{};HDC target=BeginPaint(h,&paint);RECT r{};GetClientRect(h,&r);const int width=static_cast<int>(r.right),height=static_cast<int>(r.bottom);
        HDC memory=CreateCompatibleDC(target);HBITMAP bitmap=memory?CreateCompatibleBitmap(target,(std::max)(1,width),(std::max)(1,height)):nullptr;
        if(memory&&bitmap){auto old=SelectObject(memory,bitmap);PaintMonthlyChart(h,memory,width,height);BitBlt(target,0,0,width,height,memory,0,0,SRCCOPY);SelectObject(memory,old);}
        else PaintMonthlyChart(h,target,width,height);
        if(bitmap)DeleteObject(bitmap);
        if(memory)DeleteDC(memory);
        EndPaint(h,&paint);return 0;
    }
    if(message==WM_ERASEBKGND)return 1;
    if(message==WM_SIZE){chartView.layout={};InvalidateRect(h,nullptr,TRUE);return 0;}
    if(message==WM_LBUTTONDOWN){
        RECT r{};GetClientRect(h,&r);chartView.layout=mcst::LayoutMonthlyChart(chartView.buckets,chartView.start,kMonthlyPageSize,static_cast<int>(r.right),static_cast<int>(r.bottom));
        const int hit=mcst::HitMonthlyChart(chartView.layout,static_cast<short>(LOWORD(l)),static_cast<short>(HIWORD(l)));
        if(hit>=0)ShowMonthlyDrill(GetParent(h),static_cast<std::size_t>(hit));
        return 0;
    }
    return DefWindowProcW(h,message,w,l);
}
void LayoutMonthlyPerformance(HWND h){
    RECT r{};GetClientRect(h,&r);const int width=static_cast<int>(r.right),height=static_cast<int>(r.bottom);
    const int chartHeight=(std::max)(200,(std::min)(360,(height-134)/2));
    MoveWindow(GetDlgItem(h,kMonthlyChart),10,134,(std::max)(200,width-20),chartHeight,TRUE);
    MoveWindow(GetDlgItem(h,kMonthlyNote),10,109,(std::max)(200,width-20),22,TRUE);
    MoveWindow(GetDlgItem(h,5),10,144+chartHeight,(std::max)(200,width-20),(std::max)(120,height-chartHeight-154),TRUE);
}
