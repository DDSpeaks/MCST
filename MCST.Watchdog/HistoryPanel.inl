// Native, embedded read-only Performance History panel. All geometry uses the
// same logical pixels, font and header colour as Closed / Open Positions.
HWND historyPanel = nullptr;
constexpr int historyScopeId=401, historyYearId=402, historyMonthId=403,
    historyRefreshId=404, historyPeakId=405, historyDrawdownId=406,
    historyBrokerId=407, historyPrintId=408, historyExportId=409, historyHelpId=410;
constexpr UINT_PTR historyTimer=1;
const wchar_t* historyMonths[] = {L"January",L"February",L"March",L"April",L"May",L"June",L"July",L"August",L"September",L"October",L"November",L"December"};
const wchar_t* historyShortMonths[] = {L"Jan",L"Feb",L"Mar",L"Apr",L"May",L"Jun",L"Jul",L"Aug",L"Sep",L"Oct",L"Nov",L"Dec"};
const wchar_t* historyNames[] = {L"Realized P/L",L"Realized + open",L"Estimated P/L at stops",L"High Water Mark",L"Drawdown"};
const wchar_t* historyCardNames[] = {L"Realized P/L",L"Combined P/L",L"P/L at stop loss"};
const auto& historyColors=reportHistoryColors;
const auto& historyHex=reportHistoryHex;
const COLORREF historyNavy=RGB(26,43,62), historyMuted=RGB(97,109,124), historyHeader=RGB(225,229,235), historySection=RGB(34,76,115);
std::vector<OpenSeries> historyScopes;
std::vector<std::wstring> historyBrokers;
OpenSeries historySelected;
mcst::HistoryPeriod historyAnnual, historyMonthly;
AccountSummary historyAnnualSummary,historyMonthlySummary;
mcst::HistoryLayout historyLayout;
std::wstring historyNote=L"Waiting for stored snapshots", historyLoadedKey;
HFONT historyBody=nullptr, historyHeading=nullptr, historyNumber=nullptr;
HBRUSH historyHeaderBrush=nullptr;
int historyScroll=0, historyWheel=0, historyDpi=96, historyMonth=0, historyYear=0;
bool historyInitializing=false,historyPreferenceSaveFailed=false;

OpenSeries HistorySelection(HWND h) {
    const auto selected=SendDlgItemMessageW(h,historyScopeId,CB_GETCURSEL,0,0);
    if(selected>=0) {
        const auto i=SendDlgItemMessageW(h,historyScopeId,CB_GETITEMDATA,selected,0);
        if(i>=0&&static_cast<std::size_t>(i)<historyScopes.size())return historyScopes[static_cast<std::size_t>(i)];
    }
    return {};
}
void HistoryAccounts(HWND h,const OpenSeries& prior) {
    const auto broker=SendDlgItemMessageW(h,historyBrokerId,CB_GETCURSEL,0,0);
    SendDlgItemMessageW(h,historyScopeId,CB_RESETCONTENT,0,0);
    int chosen=-1, first=-1, known=-1;
    for(std::size_t i=0;i<historyScopes.size();++i) {
        const auto& s=historyScopes[i];
        if(broker<0||static_cast<std::size_t>(broker)>=historyBrokers.size()||s.profile!=historyBrokers[static_cast<std::size_t>(broker)])continue;
        const auto label=s.account+L" / "+(s.currency.empty()?L"Unknown currency":s.currency);
        const auto item=SendDlgItemMessageW(h,historyScopeId,CB_ADDSTRING,0,reinterpret_cast<LPARAM>(label.c_str()));
        if(item>=0) {
            SendDlgItemMessageW(h,historyScopeId,CB_SETITEMDATA,item,static_cast<LPARAM>(i));
            if(first<0)first=static_cast<int>(item);
            if(known<0&&!s.currency.empty())known=static_cast<int>(item);
            if(s==prior)chosen=static_cast<int>(item);
        }
    }
    SendDlgItemMessageW(h,historyScopeId,CB_SETCURSEL,chosen>=0?chosen:known>=0?known:first,0);
}
void HistoryChoices(HWND h, const OpenSeries& preferred={},bool force=false) {
    auto prior=HistorySelection(h);
    if(prior.profile.empty())prior=preferred;
    std::vector<OpenSeries> choices;
    {std::lock_guard<std::mutex> lock(guard);choices=PerformanceScopeChoices(openLatest);}
    if(!force&&choices==historyScopes)return;
    prior=ResolveHistoryScope(choices,prior);
    historyScopes=std::move(choices);historyBrokers.clear();
    SendDlgItemMessageW(h,historyBrokerId,CB_RESETCONTENT,0,0);
    for(const auto& s:historyScopes)if(std::find(historyBrokers.begin(),historyBrokers.end(),s.profile)==historyBrokers.end()) {
        historyBrokers.push_back(s.profile);
        SendDlgItemMessageW(h,historyBrokerId,CB_ADDSTRING,0,reinterpret_cast<LPARAM>(s.profile.c_str()));
    }
    const auto it=std::find(historyBrokers.begin(),historyBrokers.end(),prior.profile);
    if(!historyBrokers.empty())SendDlgItemMessageW(h,historyBrokerId,CB_SETCURSEL,it==historyBrokers.end()?0:it-historyBrokers.begin(),0);
    HistoryAccounts(h,prior);
}
bool HistoryDates(HWND h,int& year,int& month) {
    const auto y=text(h,historyYearId);const auto m=SendDlgItemMessageW(h,historyMonthId,CB_GETCURSEL,0,0);
    if(y.size()!=4||!mcst::ChartIsoDate(y+L"-01-01")||y==L"9999"||m<0||m>11)return false;
    year=std::stoi(y);month=static_cast<int>(m)+1;return year>=1000&&year<=9998;
}
void ReloadHistoryData(HWND h) {
    const auto scope=HistorySelection(h);int year=0,month=0;
    const bool validDates=HistoryDates(h,year,month);
    if(scope.profile.empty()||scope.account.empty()||scope.currency.empty()||!validDates) {
        historyYear=validDates?year:0;historyMonth=validDates?month:0;
        historyAnnual={};historyMonthly={};historyAnnualSummary={};historyMonthlySummary={};historyLoadedKey.clear();historySelected=scope;
        historyNote=scope.profile.empty()?L"No broker/account identity has been received from MultiCharts."
            :scope.currency.empty()?L"Reporting currency unresolved for this account; no totals calculated."
            :L"Choose a valid four-digit year and month.";
        InvalidateRect(h,nullptr,FALSE);return;
    }
    const auto from=date(year,1,1),to=date(year+1,1,1),monthFrom=date(year,month,1);
    const auto key=raw({scope.profile,scope.account,scope.currency,from,monthFrom});
    const bool same=key==historyLoadedKey;
    try {
        HistoryInputs inputs;mcst::HistoryPeriod monthly;
        {std::lock_guard<std::mutex> lock(guard);DB db;inputs=ReadHistoryInputs(db,scope,from,to);
            monthly=ReadSharedMonthlyHistory(db,scope,monthFrom,&inputs,true);
            const auto today=now().substr(0,10);
            historyAnnualSummary=BuildAccountSummary(inputs.closed,scope,from,(std::min)(date(year,12,31),today));
            // RealizedGroups uses inclusive dates; rows are already bounded by the year.
            const auto monthEnd=month==12?date(year,12,31):date(year,month,31);
            historyMonthlySummary=BuildAccountSummary(inputs.closed,scope,monthFrom,(std::min)(monthEnd,today));}
        auto annual=mcst::BuildPerformanceHistory(inputs.samples,inputs.closed,scope,from,to,true);
        historyAnnual=std::move(annual);historyMonthly=std::move(monthly);historyLoadedKey=key;
        historyNote=L"Reported events: "+std::to_wstring(historyAnnual.closedCount)+L" / "+std::to_wstring(historyMonthly.closedCount)+
            L" | Snapshots: "+std::to_wstring(historyAnnual.sampleCount)+L" / "+std::to_wstring(historyMonthly.sampleCount)+
            L" | Excluded: "+std::to_wstring(historyAnnual.excluded)+L" / "+std::to_wstring(historyMonthly.excluded);
        mcst::OpenPerformanceData currentPositions;{std::lock_guard<std::mutex> lock(guard);currentPositions=DisplayOpenView(scope);historyNote+=L" | "+FxReportNote();}
        if(currentPositions.displayStale&&!currentPositions.lastConfirmed.empty())
            historyNote=L"STALE POSITION VALUES - last confirmed "+currentPositions.lastConfirmed+L" | "+historyNote;
        std::int64_t sampleMinute=0,currentMinute=0;
        const auto currentStamp=now();
        if(monthFrom<=currentStamp.substr(0,10)&&!mcst::HistoryPeriodEnded(historyMonthly,currentStamp)&&
           (!mcst::PerformanceMinute(historyMonthly.lastSample,sampleMinute)||!mcst::PerformanceMinute(currentStamp,currentMinute)||currentMinute-sampleMinute>15))
            historyNote=L"CHART SAMPLES STALE / NO LIVE SAMPLE | "+historyNote;
        if(historyAnnual.fxMissingSamples||historyMonthly.fxMissingSamples)historyNote+=L" | Historical samples awaiting FX: "+std::to_wstring(historyAnnual.fxMissingSamples)+L" / "+std::to_wstring(historyMonthly.fxMissingSamples);
        if(historyAnnual.approximateSamples||historyMonthly.approximateSamples)historyNote+=L" | Approximate sample times: "+std::to_wstring(historyAnnual.approximateSamples)+L" / "+std::to_wstring(historyMonthly.approximateSamples);
        if(historyAnnual.excluded)historyNote+=L" (partial reported P/L)";
        if(historyAnnual.foreignClosed)historyNote+=L" | Year: "+HistoryForeignNote(historyAnnual);
        if(historyMonthly.foreignClosed)historyNote+=L" | Month: "+HistoryForeignNote(historyMonthly);
        if(!historyAnnual.lastSample.empty())historyNote+=L" | Last sample: "+historyAnnual.lastSample;
        const auto counts=[](const mcst::HistoryPeriod& period){std::array<int,3> n{};for(const auto& p:period.points)if(p.sample){if(p.open)++n[0];if(p.value[1])++n[1];if(p.value[2])++n[2];}return std::to_wstring(n[0])+L" / "+std::to_wstring(n[1])+L" / "+std::to_wstring(n[2]);};
        historyNote+=L" | Valid open/combined/stop samples (year): "+counts(historyAnnual)+L" | Month: "+counts(historyMonthly);
    } catch(...) {
        if(!same){historyAnnual={};historyMonthly={};historyLoadedKey.clear();}
        historyAnnualSummary={};historyMonthlySummary={};
        historyNote=same?L"History refresh failed; showing the previous successful read.":L"Stored history unavailable for this selection.";
    }
    historySelected=scope;historyYear=year;historyMonth=month;
    InvalidateRect(h,nullptr,FALSE);
}
std::wstring HistoryAmount(const std::optional<std::int64_t>& value,const std::wstring& currency) {
    return value?mcst::PrintMoney(*value)+(currency.empty()?L"":L" "+currency):L"Unavailable";
}
std::optional<std::int64_t> HistoryLast(const mcst::HistoryPeriod& period,int curve) {
    return mcst::HistorySummaryValue(period,curve,now());
}
std::optional<std::int64_t> HistoryOpenLast(const mcst::HistoryPeriod& period) {
    return mcst::HistorySummaryOpen(period,now());
}
[[maybe_unused]] std::wstring HistorySummaryText(const mcst::HistoryPeriod& period,int curve,const std::wstring& currency) {
    if(curve!=0&&mcst::HistoryPeriodEnded(period,now()))return L"Closed period";
    const auto value=curve<0?HistoryOpenLast(period):HistoryLast(period,curve);
    auto result=HistoryAmount(value,currency);
    if(value&&curve>=0&&(period.excluded||period.foreignClosed))result=L"~ "+result;
    return result;
}
std::wstring HistoryAccountText(const mcst::HistoryPeriod& period,int curve) {
    if(curve!=0&&mcst::HistoryPeriodEnded(period,now()))return L"Closed period";
    const auto& groups=(&period==&historyAnnual?historyAnnualSummary:historyMonthlySummary)[curve<0?3:curve];
    std::wstring result;
    for(const auto& item:groups){if(!result.empty())result+=L"\n";result+=GroupAmount(item);}
    return result.empty()?L"Unavailable":result;
}
bool HistoryCurveVisible(HWND h,int curve) {
    return curve<3||SendDlgItemMessageW(h,curve==3?historyPeakId:historyDrawdownId,BM_GETCHECK,0,0)==BST_CHECKED;
}
int HistoryPx(int value){return MulDiv(value,historyDpi,96);}
RECT HistoryRect(const mcst::HistoryBox& b){return RECT{HistoryPx(b.x),HistoryPx(b.y)-historyScroll,HistoryPx(b.Right()),HistoryPx(b.Bottom())-historyScroll};}
void HistoryText(HDC dc,const std::wstring& textValue,const mcst::HistoryBox& b,HFONT font,COLORREF color,UINT flags=DT_LEFT|DT_VCENTER|DT_SINGLELINE|DT_END_ELLIPSIS) {
    OpenText(dc,textValue,HistoryRect(b),font,color,flags|DT_NOPREFIX);
}
void HistoryFill(HDC dc,const mcst::HistoryBox& b,COLORREF color){OpenFill(dc,HistoryRect(b),color);}
void LayoutHistoryPanel(HWND h) {
    RECT client{};GetClientRect(h,&client);historyDpi=MonthlyDpi(h);
    const auto logical=[](long n){return MulDiv(static_cast<int>(n),96,historyDpi);};
    historyLayout=mcst::MakeHistoryLayout(logical(client.right),logical(client.bottom));
    historyScroll=(std::max)(0,(std::min)(historyScroll,HistoryPx(historyLayout.height)-static_cast<int>(client.bottom)));
    SCROLLINFO info{};info.cbSize=sizeof(info);info.fMask=SIF_RANGE|SIF_PAGE|SIF_POS;info.nMax=HistoryPx(historyLayout.height)-1;info.nPage=static_cast<UINT>((std::max)(0,static_cast<int>(client.bottom)));info.nPos=historyScroll;SetScrollInfo(h,SB_VERT,&info,TRUE);
    GetClientRect(h,&client);historyLayout=mcst::MakeHistoryLayout(logical(client.right),logical(client.bottom));
    historyScroll=(std::max)(0,(std::min)(historyScroll,HistoryPx(historyLayout.height)-static_cast<int>(client.bottom)));
    const auto move=[&](int id,const mcst::HistoryBox& b,bool combo=false){MoveWindow(GetDlgItem(h,id),HistoryPx(b.x),HistoryPx(b.y)-historyScroll,HistoryPx(b.w),HistoryPx(combo?270:b.h),FALSE);};
    move(historyBrokerId,historyLayout.broker,true);move(historyScopeId,historyLayout.account,true);move(historyYearId,historyLayout.year);move(historyMonthId,historyLayout.month,true);
    move(historyRefreshId,historyLayout.refresh);move(historyPeakId,historyLayout.peak);move(historyDrawdownId,historyLayout.drawdown);
    move(historyPrintId,historyLayout.print);move(historyExportId,historyLayout.exportCsv);move(historyHelpId,historyLayout.help);
    RedrawWindow(h,nullptr,nullptr,RDW_INVALIDATE|RDW_ERASE|RDW_ALLCHILDREN);
}
mcst::HistoryBox HistoryPlot(const mcst::HistoryBox& chart){return {chart.x+86,chart.y+47,(std::max)(1,chart.w-104),(std::max)(1,chart.h-105)};}
using HistoryScale=mcst::HistoryAxis;
HistoryScale HistoryRange(HWND h,const mcst::HistoryPeriod& period) {
    return ReportHistoryAxis(period,3,HistoryCurveVisible(h,3),HistoryCurveVisible(h,4));
}
void DrawHistoryChart(HWND h,HDC dc,const mcst::HistoryPeriod& period,const mcst::HistoryBox& chart,const std::wstring& title,bool annual) {
    HistoryFill(dc,chart,RGB(250,251,253));HistoryFill(dc,{chart.x,chart.y,chart.w,30},historySection);
    HistoryText(dc,title,{chart.x+10,chart.y,chart.w-20,30},historyHeading,RGB(255,255,255));
    const auto plot=HistoryPlot(chart);const auto range=HistoryRange(h,period);
    HistoryFill(dc,plot,RGB(255,255,255));
    if(annual&&historyYear&&historyMonth&&period.endMinute>period.firstMinute){std::int64_t a=0,b=0;mcst::PerformanceMinute(date(historyYear,historyMonth,1)+L" 00:00",a);mcst::PerformanceMinute((historyMonth==12?date(historyYear+1,1,1):date(historyYear,historyMonth+1,1))+L" 00:00",b);const int x=HistoryX(period,a,plot.w),right=HistoryX(period,b,plot.w);HistoryFill(dc,{plot.x+x,plot.y,(std::max)(1,right-x),plot.h},RGB(229,237,251));}
    for(long double v=range.hi;v>=range.lo-range.step/100;v-=range.step){
        const int y=plot.y+static_cast<int>((range.hi-v)*plot.h/(range.hi-range.lo));
        const bool zero=std::fabs(v)<range.step/100;
        HistoryFill(dc,{plot.x,y,plot.w,zero?2:1},zero?RGB(130,145,160):RGB(220,226,234));
        if(v>=static_cast<long double>(INT64_MIN)&&v<static_cast<long double>(INT64_MAX))
            HistoryText(dc,mcst::DisplayMoneyText(static_cast<std::int64_t>(std::round(v))),{chart.x+3,y-10,79,20},historyBody,historyMuted,DT_RIGHT|DT_VCENTER|DT_SINGLELINE);
    }
    HistoryText(dc,historySelected.currency,{chart.x+3,chart.y+30,79,17},historyBody,historyMuted,DT_RIGHT|DT_SINGLELINE);
    if(period.endMinute>period.firstMinute&&historyYear&&historyMonth){
        const auto tick=[&](int y,int m,int d,const std::wstring& caption){std::int64_t minute=0;if(!mcst::PerformanceMinute(date(y,m,d)+L" 00:00",minute)||minute>=period.endMinute)return;const int x=plot.x+HistoryX(period,minute,plot.w);HistoryFill(dc,{x,plot.y,1,plot.h},RGB(230,235,241));HistoryText(dc,caption,{x-17,plot.Bottom()+3,34,22},historyBody,historyMuted,DT_CENTER|DT_VCENTER|DT_SINGLELINE);};
        if(annual){for(int i=1;i<=12;++i)tick(historyYear,i,1,historyShortMonths[i-1]);}
        else{for(int i=1;i<=28;i+=7)tick(historyYear,historyMonth,i,std::to_wstring(i));}
    }
    for(int j:{3,4,0,2,1})if(HistoryCurveVisible(h,j)){
        const auto pen=CreatePen(PS_SOLID,(std::max)(1,HistoryPx(j==1?3:2)),historyColors[j]);const auto old=SelectObject(dc,pen);
        for(const auto& point:HistoryTrace(period,j,range,plot.w,plot.h)){
            const int x=plot.x+point.x,y=plot.y+point.y;
            if(point.connect)LineTo(dc,HistoryPx(x),HistoryPx(y)-historyScroll);
            else{MoveToEx(dc,HistoryPx(x),HistoryPx(y)-historyScroll,nullptr);HistoryFill(dc,{x-2,y-2,5,5},historyColors[j]);}
        }
        SelectObject(dc,old);DeleteObject(pen);
    }
    const bool hasValues=std::any_of(period.points.begin(),period.points.end(),[](const mcst::HistoryPoint& p){return p.value[0]||p.value[1]||p.value[2];});
    if(!hasValues)HistoryText(dc,period.points.empty()?L"No stored observations for this period":(period.foreignClosed?L"No usable selected-currency P/L; historical FX unavailable":L"No usable P/L observations for this period"),{plot.x,plot.y+plot.h/2-14,plot.w,28},historyHeading,historyMuted,DT_CENTER|DT_VCENTER|DT_SINGLELINE);
    else HistoryText(dc,L"First: "+period.points.front().stamp+L"   |   Last: "+period.points.back().stamp,{chart.x+10,chart.Bottom()-26,chart.w-20,22},historyBody,historyMuted);
}
mcst::PerformanceRows HistorySummaryRows() {
    const auto& currency=historySelected.currency;const auto& y=historyAnnual;const auto& m=historyMonthly;
    mcst::PerformanceRows rows;
    for(int i=0;i<3;++i)rows.push_back({historyCardNames[i],HistoryAccountText(y,i),HistoryAccountText(m,i)});
    rows.insert(rows.begin()+1,{L"Open P/L",HistoryAccountText(y,-1),HistoryAccountText(m,-1)});
    rows.push_back({L"Max observed drawdown",HistoryAmount(y.maximumDrawdown,currency),HistoryAmount(m.maximumDrawdown,currency)});
    rows.push_back({L"Stored samples",std::to_wstring(y.sampleCount),std::to_wstring(m.sampleCount)});
    return rows;
}
void PaintHistoryPanel(HWND h,HDC dc) {
    RECT client{};GetClientRect(h,&client);OpenFill(dc,client,RGB(255,255,255));SetBkMode(dc,TRANSPARENT);
    const auto& l=historyLayout;HistoryFill(dc,{0,0,l.width,l.headerHeight},historyHeader);
    HistoryText(dc,L"Performance History",{16,10,(std::max)(120,l.print.x-25),28},historyHeading,historyNavy);
    const auto filterLabel=[&](const std::wstring& name,const mcst::HistoryBox& b){HistoryText(dc,name,{b.x,b.y-23,b.w,22},historyBody,historyNavy);};
    filterLabel(L"Broker",l.broker);filterLabel(L"Account / chart currency",l.account);filterLabel(L"Year",l.year);filterLabel(L"Month",l.month);
    for(int i=0;i<6;++i){const int curve=i%3;const auto& card=l.cards[i];const auto& period=i<3?historyAnnual:historyMonthly;
        HistoryFill(dc,card,curve==0?RGB(235,242,252):curve==1?RGB(235,248,237):RGB(255,244,229));
        HistoryText(dc,std::wstring(historyCardNames[curve])+(i<3?L" (Year)":L" (Month)"),{card.x+6,card.y+6,card.w-12,23},historyBody,RGB(77,91,109),DT_CENTER|DT_SINGLELINE|DT_VCENTER|DT_END_ELLIPSIS);
        const auto value=HistoryAccountText(period,curve);
        const mcst::HistoryBox amountBox{card.x+6,card.y+30,card.w-12,42};
        const auto& groups=(i<3?historyAnnualSummary:historyMonthlySummary)[curve];
        if(groups.empty()||(curve!=0&&mcst::HistoryPeriodEnded(period,now())))
            HistoryText(dc,value,amountBox,historyHeading,historyMuted,DT_CENTER|DT_VCENTER|DT_SINGLELINE|DT_END_ELLIPSIS);
        else {
            int line=0;
            for(const auto& item:groups) {
                if(line==2){HistoryText(dc,L"More in Print / PDF",{amountBox.x,amountBox.y+28,amountBox.w,14},historyBody,historyMuted,DT_CENTER|DT_SINGLELINE|DT_END_ELLIPSIS);break;}
                const auto display=GroupAmount(item);
                const int lineHeight=groups.size()>2?14:groups.size()>1?20:42;
                const mcst::HistoryBox b{amountBox.x,amountBox.y+line*lineHeight,amountBox.w,lineHeight};
                HistoryText(dc,display,b,groups.size()>1?historyBody:ReportCardValueFont(dc,display,HistoryRect(b),historyNumber,historyHeading),
                    item.second.Available()?OpenSign(item.second.cents):historyMuted,DT_CENTER|DT_VCENTER|DT_SINGLELINE|DT_END_ELLIPSIS);
                ++line;
            }
        }
        // Use the exact same card rectangle for the caption, not fixed x offsets.
        HistoryText(dc,historyNames[curve],l.captions[i],historyBody,historyColors[curve],DT_CENTER|DT_VCENTER|DT_SINGLELINE|DT_END_ELLIPSIS);
    }
    OpenGroove(dc,HistoryRect({0,l.headerHeight-4,l.width,8}));
    const auto year=historyYear?std::to_wstring(historyYear):L"Selected year";
    const std::wstring month=historyMonth?historyMonths[historyMonth-1]:L"Selected month";
    DrawHistoryChart(h,dc,historyAnnual,l.annual,L"Annual Performance - "+year+(historyAnnual.foreignClosed||historyAnnual.fxMissingSamples?L" (PARTIAL FX subtotal)":L" (reported P/L)"),true);
    DrawHistoryChart(h,dc,historyMonthly,l.monthly,month+L" "+year+(historyMonthly.foreignClosed||historyMonthly.fxMissingSamples?L" - Monthly Performance (PARTIAL FX subtotal)":L" - Monthly Performance"),false);
    const auto& s=l.summary;HistoryFill(dc,s,RGB(250,251,253));HistoryFill(dc,{s.x,s.y,s.w,30},historySection);HistoryText(dc,L"Performance Summary",{s.x+10,s.y,s.w-20,30},historyHeading,RGB(255,255,255));
    const int first=s.w*46/100,second=(s.w-first)/2;const auto rows=HistorySummaryRows();
    HistoryFill(dc,{s.x,s.y+30,s.w,24},RGB(225,229,235));HistoryText(dc,L"Metric",{s.x+6,s.y+30,first-8,24},historyBody,historyNavy);HistoryText(dc,L"Year",{s.x+first,s.y+30,second,24},historyBody,historyNavy,DT_CENTER|DT_VCENTER|DT_SINGLELINE);HistoryText(dc,L"Month",{s.x+first+second,s.y+30,second,24},historyBody,historyNavy,DT_CENTER|DT_VCENTER|DT_SINGLELINE);
    for(std::size_t i=0;i<rows.size();++i){const int y=s.y+55+static_cast<int>(i)*40;HistoryFill(dc,{s.x,y,s.w,39},i%2?RGB(237,242,247):RGB(250,251,253));HistoryText(dc,rows[i][0],{s.x+6,y,first-8,39},historyBody,historyNavy);for(int c=1;c<=2;++c)HistoryText(dc,rows[i][c],{s.x+first+(c-1)*second,y,second-4,39},historyBody,historyMuted,DT_RIGHT|DT_WORDBREAK|DT_NOPREFIX);}
    HistoryText(dc,L"Cards: all currencies. Charts: "+historySelected.currency,{s.x+6,s.Bottom()-38,s.w-12,25},historyBody,historyMuted);
    const auto& g=l.legend;HistoryFill(dc,g,RGB(250,251,253));HistoryFill(dc,{g.x,g.y,g.w,30},historySection);HistoryText(dc,L"Legend & Information",{g.x+10,g.y,g.w-20,30},historyHeading,RGB(255,255,255));
    for(int j=0;j<5;++j){const int y=g.y+34+j*24;HistoryFill(dc,{g.x+10,y+10,24,3},historyColors[j]);HistoryText(dc,historyNames[j],{g.x+44,y,g.w-52,24},historyBody,historyColors[j]);}
    HistoryText(dc,L"Cards and charts follow Watchdog reporting currency. Missing FX remains separate / partial. Last-known open/stop values stay visible during read interruptions, marked stale with their update time. Closed periods: realized only. Stop fills estimated.",{g.x+10,g.y+157,g.w-20,g.h-160},historyBody,historyMuted,DT_WORDBREAK);
    HistoryText(dc,(historyPreferenceSaveFailed?L"Settings not saved to INI; current session linked. | ":L"")+historyNote,{16,l.height-30,l.width-32,26},historyBody,historyMuted);
}

std::wstring HistorySvg(HWND h,const mcst::HistoryPeriod& p,const std::wstring& title) {
    const auto range=HistoryRange(h,p);std::wostringstream out;
    out<<L"<h2>"<<mcst::PrintEscape(title)<<L"</h2>";
    if(p.foreignClosed||p.fxMissingSamples)out<<L"<p>PARTIAL FX: selected-currency subtotal; historical conversions are pending or unavailable.</p>";
    if(p.points.empty()){out<<L"<p>No stored observations for this period.</p>";return out.str();}
    out<<L"<div class='chart'><svg viewBox='0 0 1000 300' role='img' aria-label='P/L history'>";
    for(long double v=range.hi;v>=range.lo-range.step/100;v-=range.step){const int y=20+static_cast<int>((range.hi-v)*220/(range.hi-range.lo));const bool zero=std::fabs(v)<range.step/100;out<<L"<line x1='112' x2='980' y1='"<<y<<L"' y2='"<<y<<L"' stroke='"<<(zero?L"#8291a0":L"#dce4ec")<<L"'/>";if(v>=static_cast<long double>(INT64_MIN)&&v<static_cast<long double>(INT64_MAX))out<<L"<text x='104' y='"<<y+4<<L"' text-anchor='end'>"<<mcst::PrintMoney(static_cast<std::int64_t>(std::round(v)))<<L"</text>";}
    for(int j:{3,4,0,2,1})if(HistoryCurveVisible(h,j)){
        const auto trace=HistoryTrace(p,j,range,868,220);out<<L"<path fill='none' stroke='"<<historyHex[j]<<L"' stroke-width='2' d='";
        for(const auto& point:trace)out<<(point.connect?L"L":L"M")<<112+point.x<<L","<<20+point.y<<L" ";
        out<<L"'/>";
        for(const auto& point:trace)if(!point.connect)out<<L"<circle cx='"<<112+point.x<<L"' cy='"<<20+point.y<<L"' r='2' fill='"<<historyHex[j]<<L"'/>";
    }
    out<<L"<text x='112' y='265'>"<<mcst::PrintEscape(p.from)<<L"</text><text x='980' y='265' text-anchor='end'>"<<mcst::PrintEscape(p.to)<<L" (exclusive)</text></svg><p>First: "<<mcst::PrintEscape(p.points.front().stamp)<<L" | Last: "<<mcst::PrintEscape(p.points.back().stamp)<<L"</p></div>";
    return out.str();
}
void PrintHistory(HWND h) {
    const auto scope=historySelected.profile+L" / "+historySelected.account+L" / "+historySelected.currency;
    std::wstring body=mcst::PrintTable({L"Metric",L"Year",L"Month"},HistorySummaryRows());
    body+=HistorySvg(h,historyAnnual,L"Annual Performance - "+std::to_wstring(historyYear));
    body+=HistorySvg(h,historyMonthly,L"Monthly Performance - "+historyMonthly.from);
    body+=L"<p>"+mcst::PrintEscape(historyNote)+L"</p><p>Closed periods: realized totals only. Historical open/stop curves retained. Reported history may be partial. Open P/L from entry; not account return. Stop fills are estimates. Watchdog reporting currency applies; missing FX is partial.</p>";
    for(int j=0;j<5;++j)if(HistoryCurveVisible(h,j))body+=L"<span style='color:"+std::wstring(historyHex[j])+L";margin-right:20px'>"+historyNames[j]+L"</span>";
    OpenPerformancePrintPreview(h,L"Performance History",mcst::PrintDocument(L"Performance History",scope,now(),body));
}
std::wstring HistoryCsvCell(const std::wstring& value){std::wstring escaped=L"\"";for(wchar_t c:value){escaped+=c;if(c==L'\"')escaped+=c;}return escaped+L"\"";}
void ExportHistory(HWND h) {
    try {
        if(historyAnnual.points.empty()&&historyMonthly.points.empty()){MessageBoxW(h,L"No stored observations to export.",L"Export CSV",MB_OK);return;}
        auto stamp=now();for(auto& c:stamp)if(c==L':'||c==L' ')c=L'-';
        const auto path=std::filesystem::path(GetApplicationDirectory())/L"TradingData"/(L"PerformanceHistory-"+stamp+L"-"+std::to_wstring(GetTickCount64())+L".csv");
        std::ofstream out(path,std::ios::binary|std::ios::trunc);out<<"\xef\xbb\xbfPeriod,Timestamp,Profile,Account,Currency,Realized,OpenPL,Combined,AtStops,HighWaterMark,Drawdown\r\n";
        const auto encode=[](const std::wstring& textValue){const int n=static_cast<int>(textValue.size());const int bytes=WideCharToMultiByte(CP_UTF8,WC_ERR_INVALID_CHARS,textValue.data(),n,nullptr,0,nullptr,nullptr);if(bytes<=0)throw std::runtime_error("CSV Unicode");std::string value(static_cast<std::size_t>(bytes),'\0');if(WideCharToMultiByte(CP_UTF8,WC_ERR_INVALID_CHARS,textValue.data(),n,value.data(),bytes,nullptr,nullptr)!=bytes)throw std::runtime_error("CSV Unicode");return value;};
        const auto emit=[&](const mcst::HistoryPeriod& period,const wchar_t* name){for(const auto& p:period.points){std::vector<std::wstring> fields{name,p.stamp,historySelected.profile,historySelected.account,historySelected.currency};const auto amount=[](const std::optional<std::int64_t>& v){return v?mcst::ReportedMoneyText(*v):L"";};fields.push_back(amount(p.value[0]));fields.push_back(amount(p.open));for(int j=1;j<5;++j)fields.push_back(amount(p.value[j]));std::wstring line;for(std::size_t j=0;j<fields.size();++j){if(j)line+=L",";line+=HistoryCsvCell(fields[j]);}out<<encode(line)<<"\r\n";}};
        emit(historyAnnual,L"Year");emit(historyMonthly,L"Month");out.close();if(!out)throw std::runtime_error("CSV write");MessageBoxW(h,path.wstring().c_str(),L"Export CSV",MB_OK);
    }catch(...){MessageBoxW(h,L"CSV export failed. Check write access to TradingData.",L"Export CSV",MB_OK|MB_ICONERROR);}
}
void SaveHistoryView(HWND h) {
    if(historyInitializing)return;
    int year=0,month=0;if(!HistoryDates(h,year,month))return;
    const auto selection=HistorySelection(h);
    if(selection.profile.empty()||selection.account.empty())return; // preserve the last valid choice on a failed catalogue read
    PerformanceHistoryPreferences p;
    p.profile=selection.profile;p.account=selection.account;p.currency=selection.currency;p.year=year;p.month=month;
    p.peak=HistoryCurveVisible(h,3);p.drawdown=HistoryCurveVisible(h,4);
    sharedHistorySelection=p;
    const auto old=LoadPerformanceHistoryPreferences();
    if(historyPreferenceSaveFailed||p.profile!=old.profile||p.account!=old.account||p.currency!=old.currency||p.year!=old.year||p.month!=old.month||p.peak!=old.peak||p.drawdown!=old.drawdown)
        historyPreferenceSaveFailed=!SavePerformanceHistoryPreferences(p);
    InvalidateRect(h,nullptr,FALSE);
}
void ScrollHistoryPanel(HWND h,int requested){historyScroll=requested;LayoutHistoryPanel(h);}
LRESULT CALLBACK HistoryPanelProc(HWND h,UINT message,WPARAM w,LPARAM l) {
    if(message==WM_CREATE){
        historyInitializing=true;historyPreferenceSaveFailed=false;historyDpi=MonthlyDpi(h);historyScroll=historyWheel=0;
        historyBody=CreateReportFont(historyDpi,ReportFontRole::Body);
        historyHeading=CreateReportFont(historyDpi,ReportFontRole::Heading);
        historyNumber=CreateReportFont(historyDpi,ReportFontRole::Number);
        historyHeaderBrush=CreateSolidBrush(historyHeader);
        const auto add=[&](const wchar_t* cls,const std::wstring& title,DWORD style,int id){auto child=CreateWindowExW(0,cls,title.c_str(),WS_CHILD|WS_VISIBLE|WS_CLIPSIBLINGS|WS_TABSTOP|style,0,0,1,1,h,reinterpret_cast<HMENU>(static_cast<INT_PTR>(id)),GetModuleHandleW(nullptr),nullptr);SendMessageW(child,WM_SETFONT,reinterpret_cast<WPARAM>(historyBody),FALSE);};
        auto prefs=ActiveHistoryPreferences();const auto today=now();
        add(L"COMBOBOX",L"",CBS_DROPDOWNLIST,historyBrokerId);add(L"COMBOBOX",L"",CBS_DROPDOWNLIST,historyScopeId);
        add(L"EDIT",prefs.year?std::to_wstring(prefs.year):today.substr(0,4),WS_BORDER|ES_NUMBER,historyYearId);SendDlgItemMessageW(h,historyYearId,EM_SETLIMITTEXT,4,0);
        add(L"COMBOBOX",L"",CBS_DROPDOWNLIST,historyMonthId);for(auto name:historyMonths)SendDlgItemMessageW(h,historyMonthId,CB_ADDSTRING,0,reinterpret_cast<LPARAM>(name));SendDlgItemMessageW(h,historyMonthId,CB_SETCURSEL,prefs.month>=1&&prefs.month<=12?prefs.month-1:std::stoi(today.substr(5,2))-1,0);
        add(L"BUTTON",L"Refresh",BS_PUSHBUTTON,historyRefreshId);add(L"BUTTON",L"High Water Mark",BS_AUTOCHECKBOX,historyPeakId);add(L"BUTTON",L"Drawdown",BS_AUTOCHECKBOX,historyDrawdownId);
        SendDlgItemMessageW(h,historyPeakId,BM_SETCHECK,prefs.peak?BST_CHECKED:BST_UNCHECKED,0);SendDlgItemMessageW(h,historyDrawdownId,BM_SETCHECK,prefs.drawdown?BST_CHECKED:BST_UNCHECKED,0);
        add(L"BUTTON",L"Print / PDF",BS_PUSHBUTTON,historyPrintId);add(L"BUTTON",L"Export CSV",BS_PUSHBUTTON,historyExportId);add(L"BUTTON",L"Help",BS_PUSHBUTTON,historyHelpId);
        historyScopes.clear();historyBrokers.clear();HistoryChoices(h,PreferredHistoryScope(prefs),true);historyInitializing=false;
        LayoutHistoryPanel(h);ReloadHistoryData(h);SaveHistoryView(h);SetTimer(h,historyTimer,60000,nullptr);return 0;
    }
    if(message==WM_COMMAND){if(historyInitializing)return 0;const auto id=LOWORD(w),notification=HIWORD(w);
        if(id==historyPrintId&&notification==BN_CLICKED){PrintHistory(h);return 0;}
        if(id==historyExportId&&notification==BN_CLICKED){ExportHistory(h);return 0;}
        if(id==historyHelpId&&notification==BN_CLICKED){const auto diagnostic=historyNote+L"\r\nYear other-currency P/L: "+(historyAnnual.foreignClosed?HistoryForeignNote(historyAnnual):L"None recorded")+L"\r\nMonth other-currency P/L: "+(historyMonthly.foreignClosed?HistoryForeignNote(historyMonthly):L"None recorded")+L"\r\nDate-only events (end-of-day): "+std::to_wstring(historyAnnual.dateOnly)+L"\r\nMonth last sample: "+historyMonthly.lastSample+L"\r\nCombined/stop summary uses the last sample time, not necessarily the latest closed event.\r\nLegacy sample fallback: "+std::to_wstring(historyAnnual.snapshotFallback)+L"\r\n\r\n"+L"Choose a broker, account/currency, year and month. Open Positions Month to date uses this same broker/account/currency and the current calendar month; Performance History mode uses the selected month. The live positions table remains independent. Click a month on the annual chart to select it. Navy = reported realized P/L; green = realized + open; orange = realized + estimated stop P/L. Purple/red are optional observed peak/drawdown. Values are stored observations, not account return; no synthetic history; FX follows Watchdog reporting currency. Open P/L is measured from entry. Missing stop data remains unavailable. Print / PDF opens the browser preview; CSV includes every stored observation in the selected year and month. Closed periods show realized totals only. Historical curves remain available.";MessageBoxW(h,diagnostic.c_str(),L"Performance History",MB_OK);return 0;}
        if(id==historyRefreshId&&notification==BN_CLICKED){HistoryChoices(h);ReloadHistoryData(h);}
        else if(id==historyBrokerId&&notification==CBN_SELCHANGE){HistoryAccounts(h,{});ReloadHistoryData(h);}
        else if((id==historyScopeId||id==historyMonthId)&&notification==CBN_SELCHANGE)ReloadHistoryData(h);
        else if(id==historyYearId&&notification==EN_CHANGE)ReloadHistoryData(h);
        else if((id==historyPeakId||id==historyDrawdownId)&&notification==BN_CLICKED)InvalidateRect(h,nullptr,FALSE);
        else return 0;
        SaveHistoryView(h);return 0;
    }
    if(message==WM_LBUTTONDOWN){
        const int x=MulDiv(static_cast<short>(LOWORD(l)),96,historyDpi),y=MulDiv(static_cast<short>(HIWORD(l))+historyScroll,96,historyDpi);const auto plot=HistoryPlot(historyLayout.annual);
        if(historyYear&&historyAnnual.endMinute>historyAnnual.firstMinute&&x>=plot.x&&x<=plot.Right()&&y>=plot.y&&y<=plot.Bottom()){
            const auto minute=historyAnnual.firstMinute+(historyAnnual.endMinute-historyAnnual.firstMinute)*(x-plot.x)/(std::max)(1,plot.w);
            int month=12;for(int m=2;m<=12;++m){std::int64_t start=0;mcst::PerformanceMinute(date(historyYear,m,1)+L" 00:00",start);if(minute<start){month=m-1;break;}}
            SendDlgItemMessageW(h,historyMonthId,CB_SETCURSEL,month-1,0);ReloadHistoryData(h);SaveHistoryView(h);
        }
        SetFocus(h);return 0;
    }
    if(message==WM_VSCROLL&&l==0){SCROLLINFO info{};info.cbSize=sizeof(info);info.fMask=SIF_ALL;GetScrollInfo(h,SB_VERT,&info);int requested=historyScroll;switch(LOWORD(w)){case SB_LINEUP:requested-=HistoryPx(28);break;case SB_LINEDOWN:requested+=HistoryPx(28);break;case SB_PAGEUP:requested-=static_cast<int>(info.nPage);break;case SB_PAGEDOWN:requested+=static_cast<int>(info.nPage);break;case SB_THUMBTRACK:case SB_THUMBPOSITION:requested=info.nTrackPos;break;case SB_TOP:requested=0;break;case SB_BOTTOM:requested=HistoryPx(historyLayout.height);break;default:break;}ScrollHistoryPanel(h,requested);return 0;}
    if(message==WM_MOUSEWHEEL){historyWheel+=GET_WHEEL_DELTA_WPARAM(w);const int ticks=historyWheel/WHEEL_DELTA;historyWheel%=WHEEL_DELTA;ScrollHistoryPanel(h,historyScroll-ticks*HistoryPx(84));return 0;}
    if(message==WM_CTLCOLORSTATIC||message==WM_CTLCOLORBTN){auto dc=reinterpret_cast<HDC>(w);SetBkColor(dc,historyHeader);return reinterpret_cast<LRESULT>(historyHeaderBrush);}
    if(message==WM_SIZE){if(!historyInitializing&&historyLayout.width)LayoutHistoryPanel(h);return 0;}
    if(message==WM_ERASEBKGND)return 1;
    if(message==WM_PAINT){PAINTSTRUCT ps{};auto dc=BeginPaint(h,&ps);PaintHistoryPanel(h,dc);EndPaint(h,&ps);return 0;}
    if(message==WM_TIMER&&w==historyTimer){if(IsWindowVisible(h)){HistoryChoices(h);ReloadHistoryData(h);SaveHistoryView(h);}return 0;}
    if(message==WM_DESTROY){KillTimer(h,historyTimer);for(HFONT font:{historyBody,historyHeading,historyNumber})if(font)DeleteObject(font);if(historyHeaderBrush)DeleteObject(historyHeaderBrush);historyBody=historyHeading=historyNumber=nullptr;historyHeaderBrush=nullptr;historyPanel=nullptr;sharedHistorySelection.reset();return 0;}
    return DefWindowProcW(h,message,w,l);
}
