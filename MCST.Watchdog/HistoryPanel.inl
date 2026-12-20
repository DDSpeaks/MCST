// Embedded read-only history panel. Values remain in the selected reporting currency.
HWND historyPanel=nullptr;
std::vector<OpenSeries> historyScopes;
constexpr int historyScopeId=401, historyYearId=402, historyMonthId=403, historyRefreshId=404, historyPeakId=405, historyDrawdownId=406;
void HistoryChoices(HWND h){
 auto selected=SendDlgItemMessageW(h,historyScopeId,CB_GETCURSEL,0,0);
 OpenSeries prior; if(selected>=0 && static_cast<size_t>(selected)<historyScopes.size()) prior=historyScopes[selected];
 historyScopes.clear();
 try{DB db;for(const auto& r:db.query("SELECT DISTINCT profile,account,currency FROM performance_samples ORDER BY profile,account,currency",3))historyScopes.push_back({r[0],r[1],r[2]});}catch(...){}
 SendDlgItemMessageW(h,historyScopeId,CB_RESETCONTENT,0,0);
 for(const auto& s:historyScopes){auto label=s.profile+L" / "+s.account+L" / "+s.currency;SendDlgItemMessageW(h,historyScopeId,CB_ADDSTRING,0,reinterpret_cast<LPARAM>(label.c_str()));}
 auto it=std::find(historyScopes.begin(),historyScopes.end(),prior);
 if(!historyScopes.empty())SendDlgItemMessageW(h,historyScopeId,CB_SETCURSEL,it==historyScopes.end()?0:it-historyScopes.begin(),0);
}
void PaintHistoryPanel(HWND h,HDC dc){
 RECT rc{};GetClientRect(h,&rc);OpenFill(dc,rc,RGB(255,255,255));SetBkMode(dc,TRANSPARENT);
 auto font=static_cast<HFONT>(GetStockObject(DEFAULT_GUI_FONT));
 auto label=[&](const std::wstring& s,int x,int y,int r,int b,COLORREF c){OpenText(dc,s,RECT{x,y,r,b},font,c);};
 const COLORREF colors[]={RGB(26,43,62),RGB(36,117,68),RGB(220,125,30),RGB(125,75,170),RGB(185,45,55)};
 OpenFill(dc,RECT{0,0,rc.right,110},RGB(205,211,220));
 label(L"PERFORMANCE HISTORY",16,8,rc.right,30,colors[0]);
 label(L"Broker / Account / Currency                         Year                 Month",16,32,rc.right,52,colors[0]);
 label(L"Navy: Realized P/L",16,84,200,106,colors[0]);label(L"Green: Realized + open",210,84,420,106,colors[1]);label(L"Orange: Realized + estimated stops",430,84,rc.right,106,colors[2]);
 auto index=SendDlgItemMessageW(h,historyScopeId,CB_GETCURSEL,0,0);
 if(index<0||static_cast<size_t>(index)>=historyScopes.size()){label(L"No stored snapshots",16,125,rc.right,150,colors[0]);return;}
 auto scope=historyScopes[index];auto year=text(h,historyYearId);auto month=text(h,historyMonthId);
 if(year.size()!=4||month.size()!=2||!mcst::ChartIsoDate(year+L"-"+month+L"-01"))return;
 try{DB db;
 auto draw=[&](std::wstring from,std::wstring to,int top,int bottom,const std::wstring& title,bool annual){
 label(title,16,top,rc.right,top+24,colors[0]);
 auto rows=db.query("SELECT stamp,open_pl,stop_pl,realized_pl FROM performance_samples WHERE profile=? AND account=? AND currency=? AND stamp>=? AND stamp<? ORDER BY stamp",4,{scope.profile,scope.account,scope.currency,from,to});
 auto closed=db.query("SELECT profile,account,day,stamp,instrument,position,quantity,price,pl FROM history WHERE profile=? AND account=? AND day>=? AND day<? ORDER BY day,stamp",9,{scope.profile,scope.account,from,to});
 struct P{std::int64_t minute=0,v[5]{};bool ok[5]{};};std::vector<P> points;long double lo=0,hi=100;
 std::int64_t start=0,end=0;mcst::PerformanceMinute(from+L" 00:00",start);mcst::PerformanceMinute(to+L" 00:00",end);
 std::wstring lastMonth;mcst::PerformanceAmount prior;
 std::int64_t peak=0; bool peakKnown=false;
 const bool showPeak=SendDlgItemMessageW(h,historyPeakId,BM_GETCHECK,0,0)==BST_CHECKED, showDrawdown=SendDlgItemMessageW(h,historyDrawdownId,BM_GETCHECK,0,0)==BST_CHECKED;
 for(const auto& row:rows){P p;std::wstring unit; if(!mcst::PerformanceMinute(row[0],p.minute))continue;
 auto m=row[0].substr(0,7);if(m!=lastMonth){mcst::PerformanceRows earlier;for(const auto& r:closed)if(r[2]<m+L"-01")earlier.push_back(r);prior=mcst::ReportedPerformanceRange(earlier,scope,from,m+L"-01");lastMonth=m;}
 p.ok[0]=!row[3].empty()&&mcst::ParseReportedMoney(row[3]+L" "+scope.currency,unit,p.v[0]);
 if(annual){if(prior.missing||prior.overflow)p.ok[0]=false;else p.ok[0]=p.ok[0]&&mcst::AddReportedMoney(p.v[0],prior.cents);}
 for(int j=1;j<3;++j){std::int64_t value=0;p.v[j]=p.v[0];p.ok[j]=p.ok[0]&&!row[j].empty()&&mcst::ParseReportedMoney(row[j]+L" "+scope.currency,unit,value)&&mcst::AddReportedMoney(p.v[j],value);}
 if(p.ok[1]){if(!peakKnown||p.v[1]>peak)peak=p.v[1];peakKnown=true;p.v[3]=peak;p.ok[3]=showPeak; p.v[4]=p.v[1]; if(peak!=INT64_MIN) p.ok[4]=showDrawdown&&mcst::AddReportedMoney(p.v[4],-peak);}
 for(int j=0;j<5;++j)if(p.ok[j]){lo=(std::min)(lo,static_cast<long double>(p.v[j]));hi=(std::max)(hi,static_cast<long double>(p.v[j]));}
 points.push_back(p);}
 int left=100,right=rc.right-20,yTop=top+35,yBottom=bottom-30;if(right<=left||yBottom<=yTop)return;
 for(int k=0;k<=4;++k){int y=yTop+(yBottom-yTop)*k/4;OpenFill(dc,RECT{left,y,right,y+1},RGB(220,226,234));label(mcst::ReportedMoneyText(static_cast<std::int64_t>(hi-(hi-lo)*k/4)),4,y-10,left-4,y+10,colors[0]);}
 for(int j=0;j<5;++j){auto pen=CreatePen(PS_SOLID,2,colors[j]);auto old=SelectObject(dc,pen);bool prev=false;std::int64_t last=0;for(const auto& p:points){if(!p.ok[j]){prev=false;continue;}int x=left+static_cast<int>((p.minute-start)*(right-left)/(std::max)(std::int64_t{1},end-start));int y=yTop+static_cast<int>((hi-static_cast<long double>(p.v[j]))*(yBottom-yTop)/(hi-lo));if(prev&&p.minute-last<=5)LineTo(dc,x,y);else MoveToEx(dc,x,y,nullptr);OpenFill(dc,RECT{x,y,x+1,y+1},colors[j]);prev=true;last=p.minute;}SelectObject(dc,old);DeleteObject(pen);}
 label(from,100,bottom-26,250,bottom,colors[0]);label(to,rc.right-150,bottom-26,rc.right,bottom,colors[0]);if(points.empty())label(L"No stored snapshots for this period",120,yTop+20,right,yTop+45,colors[0]);
 };
 int middle=110+(rc.bottom-140)/2;draw(year+L"-01-01",std::to_wstring(std::stoi(year)+1)+L"-01-01",115,middle,L"ANNUAL PERFORMANCE (reported history)",true);
 int m=std::stoi(month);auto next=m==12?std::to_wstring(std::stoi(year)+1)+L"-01-01":date(std::stoi(year),m+1,1);draw(year+L"-"+month+L"-01",next,middle,rc.bottom-22,L"MONTHLY PERFORMANCE (MTD + open levels)",false);
 label(L"Stored samples only. Not account return; no FX conversion; stop fills are estimates.",16,rc.bottom-22,rc.right,rc.bottom,colors[0]);
 }catch(...){label(L"History unavailable",16,125,rc.right,150,colors[0]);}
}
LRESULT CALLBACK HistoryPanelProc(HWND h,UINT msg,WPARAM w,LPARAM l){
 if(msg==WM_CREATE){auto add=[&](const wchar_t* cls,const wchar_t* title,DWORD style,int id,int x,int width){auto c=CreateWindowExW(0,cls,title,WS_CHILD|WS_VISIBLE|style,x,53,width,cls[0]==L'C'?240:26,h,reinterpret_cast<HMENU>(static_cast<INT_PTR>(id)),GetModuleHandleW(nullptr),nullptr);SendMessageW(c,WM_SETFONT,reinterpret_cast<WPARAM>(GetStockObject(DEFAULT_GUI_FONT)),0);};auto today=now();add(L"COMBOBOX",L"",CBS_DROPDOWNLIST,historyScopeId,16,350);add(L"EDIT",today.substr(0,4).c_str(),WS_BORDER|ES_NUMBER,historyYearId,380,70);add(L"EDIT",today.substr(5,2).c_str(),WS_BORDER|ES_NUMBER,historyMonthId,465,60);add(L"BUTTON",L"Refresh",BS_PUSHBUTTON,historyRefreshId,540,100);add(L"BUTTON",L"High Water Mark",BS_AUTOCHECKBOX,historyPeakId,650,135);add(L"BUTTON",L"Drawdown",BS_AUTOCHECKBOX,historyDrawdownId,790,100);HistoryChoices(h);return 0;}
 if(msg==WM_COMMAND){if(LOWORD(w)==historyRefreshId)HistoryChoices(h);InvalidateRect(h,nullptr,TRUE);return 0;}
 if(msg==WM_SIZE){InvalidateRect(h,nullptr,TRUE);return 0;}
 if(msg==WM_PAINT){PAINTSTRUCT ps{};auto dc=BeginPaint(h,&ps);PaintHistoryPanel(h,dc);EndPaint(h,&ps);return 0;}
 if(msg==WM_DESTROY){historyPanel=nullptr;return 0;}return DefWindowProcW(h,msg,w,l);
}
