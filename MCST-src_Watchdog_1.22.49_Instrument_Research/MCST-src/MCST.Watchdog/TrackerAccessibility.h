#pragma once
#include <UIAutomation.h>
#include <utility>
#include <cwctype>
#include "../MCST.TrackerBridge/TrackerBridgeReader.h"

namespace tracker_uia {
template<class T> struct ComPtr {
    T* p=nullptr;
    ComPtr()=default;
    ComPtr(const ComPtr&)=delete;
    ComPtr& operator=(const ComPtr&)=delete;
    ~ComPtr(){if(p)p->Release();}
    T** operator&(){return &p;}
    T* operator->() const{return p;}
    operator T*() const{return p;}
};
struct Apartment {
    HRESULT hr = CoInitializeEx(nullptr, COINIT_MULTITHREADED);
    ~Apartment() { if (SUCCEEDED(hr)) CoUninitialize(); }
};
inline std::wstring Take(BSTR s) { std::wstring v(s ? s : L""); SysFreeString(s); return v; }
inline std::wstring Name(IUIAutomationElement* e) {
    BSTR s=nullptr; if (FAILED(e->get_CurrentName(&s))) { SysFreeString(s); return {}; } return Take(s);
}
inline std::wstring Normalize(std::wstring s) {
    std::wstring out; for (wchar_t c:s) if (!iswspace(c)) out+=static_cast<wchar_t>(towlower(c)); return out;
}
inline bool Cell(IUIAutomationElement* e, std::wstring& out) {
    ComPtr<IUIAutomationValuePattern> value;
    BSTR s=nullptr;
    if (SUCCEEDED(e->GetCurrentPatternAs(UIA_ValuePatternId, __uuidof(IUIAutomationValuePattern), reinterpret_cast<void**>(&value))) && value && SUCCEEDED(value->get_CurrentValue(&s))) { out=Take(s); return true; }
    SysFreeString(s); s=nullptr;
    if (FAILED(e->get_CurrentName(&s))) { SysFreeString(s); return false; }
    out=Take(s); return !out.empty();
}
inline bool ReadGrid(IUIAutomationElement* e, const std::vector<std::wstring>& schema, TrackerBridgeSection& result, ULONGLONG deadline) {
    ComPtr<IUIAutomationGridPattern> grid;
    ComPtr<IUIAutomationTablePattern> table;
    if (FAILED(e->GetCurrentPatternAs(UIA_GridPatternId,__uuidof(IUIAutomationGridPattern),reinterpret_cast<void**>(&grid))) || !grid ||
        FAILED(e->GetCurrentPatternAs(UIA_TablePatternId,__uuidof(IUIAutomationTablePattern),reinterpret_cast<void**>(&table))) || !table) return false;
    int rows=0, cols=0, n=0;
    ComPtr<IUIAutomationElementArray> headers;
    if (FAILED(grid->get_CurrentRowCount(&rows)) || FAILED(grid->get_CurrentColumnCount(&cols)) || rows<=0 || rows>200 || cols<=0 || cols>32 ||
        FAILED(table->GetCurrentColumnHeaders(&headers)) || !headers || FAILED(headers->get_Length(&n)) || n!=cols || static_cast<size_t>(cols)!=schema.size()) return false;
    std::vector<int> mapping;
    for (const auto& wanted:schema) {
        int match=-1;
        for(int i=0;i<n;++i) {
            if(GetTickCount64()>=deadline) return false;
            ComPtr<IUIAutomationElement> h;
            if(FAILED(headers->GetElement(i,&h)) || !h) return false;
            if(Normalize(Name(h))==Normalize(wanted)) { if(match!=-1) return false; match=i; }
        }
        if(match<0) return false; mapping.push_back(match);
    }
    TrackerBridgeSection tmp; tmp.present=true; tmp.expectedColumns=schema.size(); tmp.reportedCapacity=static_cast<unsigned>(rows);
    for(int r=0;r<rows;++r) {
        std::vector<std::wstring> row;
        for(int c:mapping) {
            if(GetTickCount64()>=deadline) return false;
            ComPtr<IUIAutomationElement> cell; std::wstring text;
            ++tmp.callsAttempted;
            if(FAILED(grid->GetItem(r,c,&cell)) || !cell || !Cell(cell,text)) return false;
            ++tmp.callsSucceeded; row.push_back(std::move(text));
        }
        if(row[0].empty() || row[1].empty() || row[2].empty()) return false;
        tmp.rows.push_back(std::move(row));
    }
    int finalRows=0,finalCols=0;
    if(FAILED(grid->get_CurrentRowCount(&finalRows)) || FAILED(grid->get_CurrentColumnCount(&finalCols)) || finalRows!=rows || finalCols!=cols) return false;
    tmp.declaredRows=tmp.rows.size(); tmp.ok=true; tmp.diagnostic=L"UI Automation: exact column names, complete nonempty grid; native getter not used";
    result=std::move(tmp); return true;
}
struct Windows { DWORD pid; std::vector<HWND> handles; };
inline BOOL CALLBACK Collect(HWND h, LPARAM param) {
    auto& w=*reinterpret_cast<Windows*>(param); DWORD pid=0; GetWindowThreadProcessId(h,&pid);
    if(pid==w.pid && IsWindowVisible(h)) w.handles.push_back(h); return TRUE;
}
inline void TryFallback(TrackerStatusSnapshot& s) {
    if(s.trackerCompatibilityMatched || !s.processId || !s.trackerFound || !s.trackerSameProcess) return;
    Apartment apartment; if(FAILED(apartment.hr)) return;
    ComPtr<IUIAutomation2> automation;
    if(FAILED(CoCreateInstance(CLSID_CUIAutomation8,nullptr,CLSCTX_INPROC_SERVER,__uuidof(IUIAutomation2),reinterpret_cast<void**>(&automation))) || !automation) return;
    if(FAILED(automation->put_ConnectionTimeout(500)) || FAILED(automation->put_TransactionTimeout(500))) return;
    const ULONGLONG deadline=GetTickCount64()+3500;
    Windows windows{ static_cast<DWORD>(s.processId), {} }; EnumWindows(Collect,reinterpret_cast<LPARAM>(&windows));
    ComPtr<IUIAutomationCondition> condition;
    VARIANT v; VariantInit(&v); v.vt=VT_BOOL; v.boolVal=VARIANT_TRUE;
    if(FAILED(automation->CreatePropertyCondition(UIA_IsGridPatternAvailablePropertyId,v,&condition)) || !condition) return;
    TrackerBridgeSection accounts, positions, logs; int ac=0, po=0, lo=0; bool complete=true;
    for(HWND h:windows.handles) {
        if(GetTickCount64()>=deadline) {complete=false;break;}
        ComPtr<IUIAutomationElement> root; ComPtr<IUIAutomationElementArray> elements; int n=0;
        if(FAILED(automation->ElementFromHandle(h,&root)) || !root || FAILED(root->FindAll(TreeScope_Subtree,condition,&elements)) || !elements || FAILED(elements->get_Length(&n)) || n>64) {complete=false;break;}
        for(int i=0;i<n;++i) {
            if(GetTickCount64()>=deadline) {complete=false;break;}
            ComPtr<IUIAutomationElement> e; BOOL off=TRUE; int pid=0;
            if(FAILED(elements->GetElement(i,&e)) || !e || FAILED(e->get_CurrentProcessId(&pid)) || static_cast<DWORD>(pid)!=s.processId || FAILED(e->get_CurrentIsOffscreen(&off)) || off) continue;
            if(ReadGrid(e,{L"Profile",L"Account",L"Balance",L"Equity",L"Open P/L",L"Last Update",L"Realized P/L"},accounts,deadline)) ++ac;
            if(ReadGrid(e,{L"Profile",L"Account",L"Instrument",L"Position",L"Quantity",L"Average Price",L"Open P/L",L"Last Update"},positions,deadline)) ++po;
            if(ReadGrid(e,{L"Date/Time",L"Category",L"Instrument",L"Profile",L"Strategy",L"Message"},logs,deadline)) ++lo;
        }
    }
    if(GetTickCount64()>=deadline) complete=false;
    if(complete && ac==1 && !s.accounts.ok) s.accounts=std::move(accounts);
    if(complete && po==1 && !s.openPositions.ok) s.openPositions=std::move(positions);
    s.pagesOk=static_cast<size_t>(s.accounts.ok)+static_cast<size_t>(s.openPositions.ok)+static_cast<size_t>(s.recentLogs.ok);
    s.pagesFailed=3-s.pagesOk;
    s.trackerCompatibilityDiagnostic+=L"; UI Automation fallback: Accounts matches="+std::to_wstring(ac)+L", Open Positions matches="+std::to_wstring(po)+L", scan complete="+(complete?L"yes":L"no")+L"; Logs schema matches="+std::to_wstring(lo)+L"; Logs not authorized via UIA; native compatibility unchanged";
}
}
