// Compile and exercise the real inventory functions with substituted Windows/UIA providers.
#include "Win32ValidationMocks/windows.h"
#include <cwchar>
constexpr UINT MB_ICONWARNING=0x30;
constexpr DWORD PROCESS_QUERY_LIMITED_INFORMATION=0x1000;
inline HANDLE OpenProcess(DWORD,BOOL,DWORD){return reinterpret_cast<HANDLE>(1);}
inline BOOL QueryFullProcessImageNameW(HANDLE,DWORD,wchar_t* out,DWORD* size){std::wstring image=L"C:/MultiCharts/QuoteManager64.exe";std::copy(image.begin(),image.end(),out);out[image.size()]=0;*size=static_cast<DWORD>(image.size());return TRUE;}
inline int _wcsicmp(const wchar_t* a,const wchar_t* b){return wcscasecmp(a,b);}
inline int GetClassNameW(HWND,wchar_t* out,int){std::wstring name=L"CLS_FlexGridWnd";std::copy(name.begin(),name.end(),out);out[name.size()]=0;return static_cast<int>(name.size());}
inline DWORD GetCurrentProcessId(){return 1;}
inline int GetDlgCtrlID(HWND){return 1;}
inline BOOL EnumChildWindows(HWND,BOOL(*)(HWND,LPARAM),LPARAM){return TRUE;}
template<std::size_t N,class... Args>int swprintf_s(wchar_t(&buffer)[N],std::size_t,const wchar_t* format,Args... args){return std::swprintf(buffer,N,format,args...);}
#include "../MCST.Watchdog/InstrumentScan.h"
#include <cassert>
#include <iostream>
static std::wstring lastSaved;
bool WriteTrackerStatusRawPayload(const TrackerStatusSnapshot& snapshot,const std::wstring&,std::wstring&){lastSaved.assign(snapshot.rawPayload.begin(),snapshot.rawPayload.end());return true;}
int main(){
    instrument_scan::QuoteWindows windows;
    mockTopWindow.visible=true;mockTopWindow.text=L"QuoteManager";
    instrument_scan::quoteWindow(&mockTopWindow,reinterpret_cast<LPARAM>(&windows));
    assert(windows.handles.size()==1);
    IUIAutomationElement category,currency,editable,password;
    category.name=L"Category: Stock";currency.name=L"Currency: USD";
    editable.name=L"EDIT_SECRET";editable.controlType=UIA_EditControlTypeId;
    password.name=L"PASSWORD_SECRET";password.password=TRUE;
    mockAutomationRoot.descendants.items={&category,&currency,&editable,&password};
    std::wostringstream summary;bool disk=true;
    instrument_scan::inspectQuoteManager("/tmp",summary,disk);
    assert(disk && lastSaved.find(L"Category: Stock")!=std::wstring::npos);
    assert(lastSaved.find(L"Currency: USD")!=std::wstring::npos);
    assert(lastSaved.find(L"EDIT_SECRET")==std::wstring::npos && lastSaved.find(L"PASSWORD_SECRET")==std::wstring::npos);
    mockTopWindow.text=L"Unrelated application";windows.handles.clear();
    instrument_scan::quoteWindow(&mockTopWindow,reinterpret_cast<LPARAM>(&windows));assert(windows.handles.empty());
    std::cout<<"Actual QuoteManager UI inventory: window filter, exposed metadata and editable/password omission passed (Windows/UIA substituted).\n";
}
