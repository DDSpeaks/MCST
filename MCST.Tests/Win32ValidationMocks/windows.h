#pragma once
// Test-only Win32 substitute. Never add this directory to Windows product include paths.
#include <string>
#include <map>
#include <vector>
#include <cstdint>
#include <cstdlib>
#include <cstring>
#include <cwchar>
#include <algorithm>
using DWORD=std::uint32_t;using UINT=unsigned;using BOOL=int;using ULONGLONG=std::uint64_t;
using WPARAM=std::uintptr_t;using LPARAM=std::intptr_t;using LRESULT=std::intptr_t;using LONG_PTR=std::intptr_t;using INT_PTR=std::intptr_t;using UINT_PTR=std::uintptr_t;
using HANDLE=void*;using HGLOBAL=void*;using HFONT=void*;using HBRUSH=void*;using HCURSOR=void*;using HINSTANCE=void*;using HMENU=void*;
struct MockWindow {bool visible=false;int virtualCount=0;std::map<int,int> columns;MockWindow* parent=nullptr;std::vector<std::wstring> items;std::map<int,LPARAM> itemData;std::wstring text;bool enabled=true;int check=0,selection=0;LONG_PTR user=0;int x=0,y=0,width=0,height=0;};
using HWND=MockWindow*;
inline std::map<int,MockWindow> mockControls;
inline int mockClipboardBusy=0;inline bool mockClipboardSetFail=false,mockFilePartial=false,mockDialog=true;
inline std::wstring mockClipboard;inline std::string mockFile;inline HANDLE mockClipboardMemory=nullptr;
inline DWORD mockError=5;
inline bool mockGlobalAllocFail=false,mockFileCreateFail=false;
#define CALLBACK
#define INVALID_HANDLE_VALUE reinterpret_cast<HANDLE>(static_cast<std::intptr_t>(-1))
#define LOWORD(v) (static_cast<unsigned>((v)&0xffff))
#define HIWORD(v) (static_cast<unsigned>(((v)>>16)&0xffff))
#define TRUE 1
#define FALSE 0
struct POINT {long x=0,y=0;};struct SIZE{long cx=0,cy=0;};struct RECT{long left=0,top=0,right=1060,bottom=820;};struct MINMAXINFO{POINT ptMinTrackSize;};
struct CREATESTRUCTW {void* lpCreateParams;};struct MSG {WPARAM wParam=0;MockWindow* hwnd=nullptr;};
struct WNDCLASSW {LRESULT (*lpfnWndProc)(HWND,UINT,WPARAM,LPARAM)=nullptr;HINSTANCE hInstance=nullptr;const wchar_t* lpszClassName=nullptr;HCURSOR hCursor=nullptr;HBRUSH hbrBackground=nullptr;};
constexpr unsigned WM_APP=100;
constexpr unsigned WM_NCCREATE=101;
constexpr unsigned WM_CREATE=102;
constexpr unsigned WM_SIZE=103;
constexpr unsigned WM_GETMINMAXINFO=104;
constexpr unsigned WM_TIMER=105;
constexpr unsigned WM_COMMAND=106;
constexpr unsigned WM_CLOSE=107;
constexpr unsigned WM_DESTROY=108;
constexpr unsigned WM_SETFONT=109;
constexpr unsigned GWLP_USERDATA=110;
constexpr unsigned BN_CLICKED=111;
constexpr unsigned EN_CHANGE=112;
constexpr unsigned CBN_SELCHANGE=113;
constexpr unsigned CB_GETCURSEL=114;
constexpr unsigned CB_SETCURSEL=115;
constexpr unsigned CB_ADDSTRING=116;
constexpr unsigned BM_GETCHECK=117;
constexpr unsigned BM_SETCHECK=118;
constexpr unsigned BST_CHECKED=119;
constexpr unsigned BST_UNCHECKED=120;
constexpr unsigned EM_SETLIMITTEXT=121;
constexpr unsigned CP_UTF8=122;
constexpr unsigned MB_ERR_INVALID_CHARS=123;
constexpr unsigned WC_ERR_INVALID_CHARS=124;
constexpr unsigned GMEM_MOVEABLE=125;
constexpr unsigned CF_UNICODETEXT=126;
constexpr unsigned GENERIC_WRITE=127;
constexpr unsigned CREATE_ALWAYS=128;
constexpr unsigned FILE_ATTRIBUTE_NORMAL=129;
constexpr unsigned MB_OK=130;
constexpr unsigned MB_YESNO=131;
constexpr unsigned MB_ICONQUESTION=132;
constexpr unsigned IDYES=133;
constexpr unsigned WS_CHILD=134;
constexpr unsigned WS_VISIBLE=135;
constexpr unsigned WS_BORDER=136;
constexpr unsigned WS_TABSTOP=137;
constexpr unsigned WS_VSCROLL=138;
constexpr unsigned WS_HSCROLL=139;
constexpr unsigned WS_OVERLAPPEDWINDOW=140;
constexpr unsigned WS_EX_DLGMODALFRAME=141;
constexpr unsigned ES_NUMBER=142;
constexpr unsigned ES_MULTILINE=143;
constexpr unsigned ES_READONLY=144;
constexpr unsigned ES_AUTOVSCROLL=145;
constexpr unsigned ES_AUTOHSCROLL=146;
constexpr unsigned BS_PUSHBUTTON=147;
constexpr unsigned BS_AUTOCHECKBOX=148;
constexpr unsigned CBS_DROPDOWNLIST=149;
constexpr unsigned COLOR_WINDOW=150;
constexpr unsigned FW_NORMAL=151;
constexpr unsigned DEFAULT_CHARSET=152;
constexpr unsigned OUT_DEFAULT_PRECIS=153;
constexpr unsigned CLIP_DEFAULT_PRECIS=154;
constexpr unsigned CLEARTYPE_QUALITY=155;
constexpr unsigned DEFAULT_PITCH=156;
constexpr unsigned FIXED_PITCH=157;
constexpr unsigned ERROR_CLASS_ALREADY_EXISTS=158;
constexpr unsigned SW_SHOW=159;
constexpr unsigned CW_USEDEFAULT=160;
inline const wchar_t* IDC_ARROW=L"arrow";
inline HWND GetDlgItem(HWND,int id){return &mockControls[id];}
inline int GetWindowTextLengthW(HWND w){return static_cast<int>(w->text.size());}
inline int GetWindowTextW(HWND w,wchar_t* out,int n){auto count=(std::min)(w->text.size(),static_cast<std::size_t>(n-1));std::copy_n(w->text.data(),count,out);out[count]=0;return static_cast<int>(count);}
inline BOOL SetDlgItemTextW(HWND w,int id,const wchar_t* text){GetDlgItem(w,id)->text=text;return TRUE;}
inline BOOL EnableWindow(HWND w,BOOL enabled){w->enabled=enabled;return TRUE;}
constexpr UINT CB_RESETCONTENT=2104,CB_GETCOUNT=2105,CB_SETITEMDATA=2106,CB_GETITEMDATA=2107;
inline LRESULT SendDlgItemMessageW(HWND w,int id,UINT m,WPARAM a,LPARAM l){auto c=GetDlgItem(w,id);if(m==CB_RESETCONTENT){c->items.clear();c->itemData.clear();c->selection=-1;}if(m==CB_ADDSTRING){c->items.emplace_back(reinterpret_cast<const wchar_t*>(l));return static_cast<LRESULT>(c->items.size()-1);}if(m==CB_SETITEMDATA){c->itemData[static_cast<int>(a)]=l;return 0;}if(m==CB_GETITEMDATA){auto it=c->itemData.find(static_cast<int>(a));return it==c->itemData.end()?-1:it->second;}if(m==CB_GETCOUNT)return static_cast<LRESULT>(c->items.size());if(m==CB_GETCURSEL)return c->selection;if(m==CB_SETCURSEL)c->selection=static_cast<int>(a);if(m==BM_GETCHECK)return c->check;if(m==BM_SETCHECK)c->check=static_cast<int>(a);return 0;}
inline LRESULT SendMessageW(HWND,UINT,WPARAM,LPARAM){return 0;}
inline BOOL GetClientRect(HWND w,RECT* r){if(w&&w->width>0)r->right=w->width;if(w&&w->height>0)r->bottom=w->height;return TRUE;}
inline BOOL MoveWindow(HWND w,int x,int y,int width,int height,BOOL){w->x=x;w->y=y;w->width=width;w->height=height;return TRUE;}
inline BOOL OpenClipboard(HWND){if(mockClipboardBusy>0){--mockClipboardBusy;return FALSE;}return TRUE;}
inline BOOL CloseClipboard(){return TRUE;}
inline HGLOBAL GlobalAlloc(UINT,std::size_t n){return mockGlobalAllocFail?nullptr:std::malloc(n);}
inline void* GlobalLock(HGLOBAL h){return h;}
inline BOOL GlobalUnlock(HGLOBAL){return TRUE;}
inline HGLOBAL GlobalFree(HGLOBAL h){std::free(h);return nullptr;}
inline BOOL EmptyClipboard(){mockClipboard.clear();if(mockClipboardMemory){std::free(mockClipboardMemory);mockClipboardMemory=nullptr;}return TRUE;}
inline HANDLE SetClipboardData(UINT,HANDLE h){if(mockClipboardSetFail)return nullptr;mockClipboard=static_cast<wchar_t*>(h);mockClipboardMemory=h;return h;}
inline DWORD GetLastError(){return mockError;}
inline HANDLE CreateFileW(const wchar_t*,DWORD,DWORD,void*,DWORD,DWORD,HANDLE){mockFile.clear();return mockFileCreateFail?INVALID_HANDLE_VALUE:reinterpret_cast<HANDLE>(1);}
inline BOOL WriteFile(HANDLE,const void* p,DWORD n,DWORD* written,void*){*written=mockFilePartial?n/2:n;mockFile.append(static_cast<const char*>(p),*written);return TRUE;}
inline BOOL FlushFileBuffers(HANDLE){return TRUE;}
inline BOOL CloseHandle(HANDLE){return TRUE;}
inline int MultiByteToWideChar(UINT,DWORD,const char* p,int n,wchar_t* out,int){if(out)for(int i=0;i<n;++i)out[i]=static_cast<unsigned char>(p[i]);return n;}
inline int WideCharToMultiByte(UINT,DWORD,const wchar_t* p,int n,char* out,int,void*,void*){if(out)for(int i=0;i<n;++i)out[i]=static_cast<char>(p[i]);return n;}
inline ULONGLONG mockTickCount=100;
inline ULONGLONG GetTickCount64(){return mockTickCount;}
template<class T> BOOL CancelSynchronousIo(T){return TRUE;}
inline BOOL DestroyWindow(HWND){return TRUE;}
inline BOOL PostMessageW(HWND,UINT,WPARAM,LPARAM){return FALSE;}
inline LONG_PTR GetWindowLongPtrW(HWND w,int){return w->user;}
inline LONG_PTR SetWindowLongPtrW(HWND w,int,LONG_PTR v){auto old=w->user;w->user=v;return old;}
inline LRESULT DefWindowProcW(HWND,UINT,WPARAM,LPARAM){return 0;}
inline HWND CreateWindowW(const wchar_t*,const wchar_t* text,DWORD,int x,int y,int width,int height,HWND parent,HMENU id,HINSTANCE,void*){auto w=GetDlgItem(parent,static_cast<int>(reinterpret_cast<INT_PTR>(id)));w->text=text;w->parent=parent;w->x=x;w->y=y;w->width=width;w->height=height;return w;}
inline UINT_PTR SetTimer(HWND,UINT_PTR,UINT,void*){return 1;}
inline BOOL KillTimer(HWND,UINT_PTR){return TRUE;}
inline UINT GetDlgItemInt(HWND w,int id,BOOL* valid,BOOL){*valid=TRUE;return static_cast<UINT>(std::wcstoul(GetDlgItem(w,id)->text.c_str(),nullptr,10));}
inline int MessageBoxW(HWND,const wchar_t*,const wchar_t*,UINT){return IDYES;}
inline HINSTANCE GetModuleHandleW(void*){return nullptr;}
inline HCURSOR LoadCursorW(HINSTANCE,const wchar_t*){return nullptr;}
inline int RegisterClassW(WNDCLASSW*){return 1;}
template<class... T> HFONT CreateFontW(T...){return nullptr;}
inline BOOL DeleteObject(void*){return TRUE;}
inline HWND CreateWindowExW(DWORD,const wchar_t* cls,const wchar_t* title,DWORD style,int x,int y,int width,int height,HWND parent,HMENU id,HINSTANCE instance,void* data){return CreateWindowW(cls,title,style,x,y,width,height,parent,id,instance,data);}
inline BOOL ShowWindow(HWND h,int command){h->visible=command!=0;return TRUE;}
inline BOOL UpdateWindow(HWND){return TRUE;}
inline BOOL IsWindow(HWND){return FALSE;}
inline int GetMessageW(MSG*,HWND,UINT,UINT){return 0;}
inline BOOL IsDialogMessageW(HWND,MSG*){return FALSE;}
inline BOOL TranslateMessage(MSG*){return TRUE;}
inline LRESULT DispatchMessageW(MSG*){return 0;}
inline BOOL SetForegroundWindow(HWND){return TRUE;}
inline void PostQuitMessage(int){}
// Additional declarations used by TradingPerformance.cpp syntax checks.
#ifndef __cdecl
#define __cdecl
#endif
using HMODULE=void*;
constexpr DWORD LOAD_LIBRARY_SEARCH_SYSTEM32=1;
constexpr UINT MB_ICONERROR=2000;
struct SYSTEMTIME {unsigned short wYear=2026,wMonth=11,wDay=30,wHour=12,wMinute=0,wSecond=0,wMilliseconds=0;};
inline bool mockTimezoneConversion=false;
inline int mockTimezoneOffsetMinutes=120;
inline BOOL SystemTimeToTzSpecificLocalTimeEx(const void*,const SYSTEMTIME* utc,SYSTEMTIME* local) {
    if(!mockTimezoneConversion||!utc||!local)return FALSE;
    *local=*utc;const int minute=utc->wHour*60+utc->wMinute+mockTimezoneOffsetMinutes;
    if(minute<0||minute>=1440)return FALSE;
    local->wHour=static_cast<unsigned short>(minute/60);local->wMinute=static_cast<unsigned short>(minute%60);return TRUE;
}
inline SYSTEMTIME mockLocalTime{};
inline void GetLocalTime(SYSTEMTIME* time){if(time)*time=mockLocalTime;}
inline bool mockLoadLibrary=false;
inline std::map<std::string,void*> mockProcAddresses;
inline HMODULE LoadLibraryExW(const wchar_t*,HANDLE,DWORD){return mockLoadLibrary?reinterpret_cast<HMODULE>(1):nullptr;}
inline void* GetProcAddress(HMODULE,const char* name){return mockProcAddresses[name];}
inline BOOL FreeLibrary(HMODULE){return TRUE;}
inline int GetDlgItemTextW(HWND w,int id,wchar_t* out,int n){return GetWindowTextW(GetDlgItem(w,id),out,n);}
inline HCURSOR LoadCursor(HINSTANCE h,const wchar_t* name){return LoadCursorW(h,name);}
template<std::size_t N,class... Args>int swprintf_s(wchar_t (&buffer)[N],const wchar_t* format,Args... args){return std::swprintf(buffer,N,format,args...);}

struct WINDOWPLACEMENT {UINT length=0,flags=0,showCmd=0;POINT ptMinPosition{},ptMaxPosition{};RECT rcNormalPosition{};};

using HDC=void*;using HBITMAP=void*;using HGDIOBJ=void*;using HPEN=void*;using COLORREF=std::uint32_t;
struct PAINTSTRUCT {};
constexpr UINT WM_PAINT=2101,WM_LBUTTONDOWN=2102,WM_ERASEBKGND=2103,kUnusedComboMarker=2104;
constexpr UINT DT_NOPREFIX=1,DT_LEFT=2,DT_RIGHT=4,DT_CENTER=8,DT_WORDBREAK=16,DT_SINGLELINE=32,DT_END_ELLIPSIS=64;
constexpr int WHITE_BRUSH=0,DEFAULT_GUI_FONT=17,NULL_BRUSH=5,TRANSPARENT=1,PS_SOLID=0;
constexpr DWORD SRCCOPY=1,SPI_GETWORKAREA=2200;
inline const wchar_t* IDC_HAND=L"hand";
inline std::vector<std::wstring> mockDrawTexts;
inline COLORREF RGB(unsigned r,unsigned g,unsigned b){return r|(g<<8)|(b<<16);}
inline BOOL InvalidateRect(HWND,const RECT*,BOOL){return TRUE;}
inline HWND GetParent(HWND h){return h->parent;}
inline HGDIOBJ GetStockObject(int n){return reinterpret_cast<HGDIOBJ>(static_cast<std::uintptr_t>(n+1));}
inline HGDIOBJ SelectObject(HDC,HGDIOBJ){return nullptr;}
inline int mockBackgroundMode=0;
inline int SetBkMode(HDC,int mode){const int old=mockBackgroundMode;mockBackgroundMode=mode;return old;}
inline COLORREF mockTextColor=0;
inline std::vector<std::pair<std::wstring,COLORREF>> mockColoredText;
inline COLORREF SetTextColor(HDC,COLORREF c){const auto previous=mockTextColor;mockTextColor=c;return previous;}
inline BOOL GetTextExtentPoint32W(HDC,const wchar_t*,int n,SIZE* size){size->cx=n*8;size->cy=16;return TRUE;}
inline int DrawTextW(HDC,const wchar_t* text,int n,RECT*,UINT){mockDrawTexts.emplace_back(text,static_cast<std::size_t>(n));mockColoredText.emplace_back(std::wstring(text,static_cast<std::size_t>(n)),mockTextColor);return n;}
inline std::vector<std::pair<RECT,HBRUSH>> mockFilledRects;
inline int FillRect(HDC,const RECT* area,HBRUSH brush){mockFilledRects.emplace_back(*area,brush);return 1;}
inline HPEN CreatePen(int,int,COLORREF){return reinterpret_cast<HPEN>(1);}
inline HBRUSH CreateSolidBrush(COLORREF color){return reinterpret_cast<HBRUSH>(static_cast<std::uintptr_t>(color)+100);}
inline BOOL MoveToEx(HDC,int,int,POINT*){return TRUE;}
inline BOOL LineTo(HDC,int,int){return TRUE;}
inline BOOL Rectangle(HDC,int,int,int,int){return TRUE;}
inline HDC BeginPaint(HWND,PAINTSTRUCT*){return reinterpret_cast<HDC>(1);}
inline BOOL EndPaint(HWND,PAINTSTRUCT*){return TRUE;}
inline HDC CreateCompatibleDC(HDC){return reinterpret_cast<HDC>(2);}
inline HBITMAP CreateCompatibleBitmap(HDC,int,int){return reinterpret_cast<HBITMAP>(3);}
inline BOOL BitBlt(HDC,int,int,int,int,HDC,int,int,DWORD){return TRUE;}
inline BOOL DeleteDC(HDC){return TRUE;}
inline BOOL SystemParametersInfoW(UINT,UINT,void* p,UINT){*static_cast<RECT*>(p)=RECT{};return TRUE;}

constexpr UINT WM_KEYDOWN=2301,WM_NOTIFY=2302,WM_MOUSEWHEEL=2303,WM_VSCROLL=2304,WM_CTLCOLORSTATIC=2305;
constexpr UINT WM_GETFONT=2311,WM_CTLCOLORBTN=2312;
constexpr UINT EN_SETFOCUS=2306,CBN_SETFOCUS=2307,BN_SETFOCUS=2308;
constexpr WPARAM VK_LEFT=37,VK_RIGHT=39,VK_HOME=36,VK_END=35;
constexpr DWORD WS_CLIPCHILDREN=0x1000000,WS_EX_CONTROLPARENT=0x2000000;
constexpr int FW_SEMIBOLD=600,LOGPIXELSY=90,SW_HIDE=0,SB_VERT=1;
constexpr int SB_LINEUP=0,SB_LINEDOWN=1,SB_PAGEUP=2,SB_PAGEDOWN=3,SB_THUMBPOSITION=4,SB_THUMBTRACK=5,SB_TOP=6,SB_BOTTOM=7;
constexpr UINT SIF_RANGE=1,SIF_PAGE=2,SIF_POS=4,SIF_ALL=7;
constexpr int WHEEL_DELTA=120;
#define GET_WHEEL_DELTA_WPARAM(w) (static_cast<short>(HIWORD(w)))
struct SCROLLINFO{UINT cbSize=0,fMask=0;int nMin=0,nMax=0;UINT nPage=0;int nPos=0,nTrackPos=0;};
inline std::map<HWND,SCROLLINFO> mockScroll;
inline HDC GetDC(HWND){return reinterpret_cast<HDC>(1);}
inline int ReleaseDC(HWND,HDC){return 1;}
inline int mockDpi=96;
inline int GetDeviceCaps(HDC,int){return mockDpi;}
inline int MulDiv(int a,int b,int c){return a*b/c;}
inline HWND mockFocus=nullptr;
inline HWND SetFocus(HWND h){auto before=mockFocus;mockFocus=h;return before;}
inline HWND GetFocus(){return mockFocus;}
inline BOOL GetWindowRect(HWND h,RECT* r){*r=RECT{h->x,h->y,h->x+h->width,h->y+h->height};return TRUE;}
inline int MapWindowPoints(HWND,HWND,POINT*,UINT){return 0;}
inline int SetScrollInfo(HWND h,int,const SCROLLINFO* info,BOOL){mockScroll[h]=*info;return info->nPos;}
inline BOOL GetScrollInfo(HWND h,int,SCROLLINFO* info){*info=mockScroll[h];return TRUE;}
inline BOOL IsWindowVisible(HWND h){return h&&h->visible;}
inline BOOL IsChild(HWND parent,HWND h){while(h){if(h->parent==parent)return TRUE;h=h->parent;}return FALSE;}
constexpr UINT DT_VCENTER=128;

constexpr UINT WM_GETDLGCODE=2309,DLGC_WANTARROWS=1;

constexpr int GA_ROOT=2,SM_CYBORDER=6;
constexpr DWORD MONITOR_DEFAULTTONEAREST=2,SWP_NOZORDER=4,SWP_NOACTIVATE=16;
using HMONITOR=void*;
struct MONITORINFO{DWORD cbSize=0;RECT rcWork;};
inline RECT mockWorkArea{0,0,1920,1080};
inline bool mockMaximized=false;
inline int mockWindowResizeCount=0;
inline HWND mockResizePanel=nullptr;
inline HWND GetAncestor(HWND h,int){while(h&&h->parent)h=h->parent;return h;}
inline BOOL IsZoomed(HWND){return mockMaximized;}
inline HMONITOR MonitorFromWindow(HWND,DWORD){return reinterpret_cast<HMONITOR>(1);}
inline BOOL GetMonitorInfoW(HMONITOR,MONITORINFO* info){info->rcWork=mockWorkArea;return TRUE;}
inline int GetSystemMetrics(int){return 1;}
inline BOOL SetWindowPos(HWND h,HWND,int x,int y,int width,int height,UINT){
    const int delta=height-h->height;h->x=x;h->y=y;h->width=width;h->height=height;++mockWindowResizeCount;
    if(mockResizePanel&&mockResizePanel->parent==h)mockResizePanel->height+=delta;
    return TRUE;
}

constexpr int OPAQUE=2,COLOR_WINDOWTEXT=5001;
inline COLORREF mockBackgroundColor=0;
inline COLORREF SetBkColor(HDC,COLORREF color){const auto old=mockBackgroundColor;mockBackgroundColor=color;return old;}
inline COLORREF GetSysColor(int index){return index==COLOR_WINDOW?RGB(255,255,255):RGB(0,0,0);}
inline HBRUSH GetSysColorBrush(int index){return reinterpret_cast<HBRUSH>(static_cast<std::uintptr_t>(index)+10000);}

constexpr UINT SW_SHOWNORMAL=1,SW_SHOWMAXIMIZED=3;
inline bool mockGetPlacementFailure=false,mockSetPlacementFailure=false;
inline RECT mockNormalWindowRect{100,100,1000,900};
inline BOOL GetWindowPlacement(HWND h,WINDOWPLACEMENT* placement){
    if(mockGetPlacementFailure)return FALSE;
    placement->length=sizeof(*placement);placement->flags=0;
    placement->showCmd=mockMaximized?SW_SHOWMAXIMIZED:SW_SHOWNORMAL;
    placement->rcNormalPosition=mockMaximized?mockNormalWindowRect:RECT{h->x,h->y,h->x+h->width,h->y+h->height};
    return TRUE;
}
inline BOOL SetWindowPlacement(HWND h,const WINDOWPLACEMENT* placement){
    if(mockSetPlacementFailure)return FALSE;
    mockNormalWindowRect=placement->rcNormalPosition;mockMaximized=placement->showCmd==SW_SHOWMAXIMIZED;
    const auto area=mockMaximized?mockWorkArea:placement->rcNormalPosition;
    return SetWindowPos(h,nullptr,static_cast<int>(area.left),static_cast<int>(area.top),
        static_cast<int>(area.right-area.left),static_cast<int>(area.bottom-area.top),0);
}

constexpr int HS_BDIAGONAL=3, FW_BOLD=700;
constexpr DWORD WS_OVERLAPPED=0, WS_CAPTION=0x00c00000, WS_SYSMENU=0x00080000;
inline HBRUSH CreateHatchBrush(int,COLORREF color){return reinterpret_cast<HBRUSH>(static_cast<std::uintptr_t>(color));}


constexpr DWORD WS_CLIPSIBLINGS = 0x04000000;
constexpr UINT RDW_INVALIDATE = 1, RDW_ERASE = 4, RDW_ALLCHILDREN = 128;
inline UINT mockReportRedrawFlags = 0;
inline BOOL RedrawWindow(HWND, const RECT*, void*, UINT flags) { mockReportRedrawFlags = flags; return TRUE; }

// Presentation formatting queries the user's override, not a fixed country locale.
inline constexpr const wchar_t* LOCALE_NAME_USER_DEFAULT=nullptr;
inline constexpr DWORD LOCALE_SDECIMAL=0x0000000e;
inline std::wstring mockDecimalSeparator=L".";
inline int GetLocaleInfoEx(const wchar_t*,DWORD,wchar_t* output,int size){
    if(mockDecimalSeparator.empty()||static_cast<int>(mockDecimalSeparator.size()+1)>size)return 0;
    std::copy(mockDecimalSeparator.begin(),mockDecimalSeparator.end(),output);
    output[mockDecimalSeparator.size()]=0;return static_cast<int>(mockDecimalSeparator.size()+1);
}

// Portable panel tests must not write research logs into the working directory.
template<class PathChar> inline UINT GetPrivateProfileIntW(const wchar_t*,const wchar_t* key,int fallback,const PathChar*) {
    return std::wstring(key)==L"Enabled"?0u:static_cast<UINT>(fallback);
}
