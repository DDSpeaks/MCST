#pragma once
// Test-only COM/UI Automation provider substitute; never included by product projects.
#include "windows.h"
#include <memory>
#include <functional>
using HRESULT = std::int32_t;
using BSTR = wchar_t*;
constexpr HRESULT S_OK = 0, E_FAIL = -1;
#define SUCCEEDED(hr) ((hr)>=0)
#define FAILED(hr) ((hr)<0)
#define __uuidof(type) 0
constexpr int COINIT_MULTITHREADED=0, CLSCTX_INPROC_SERVER=1, CLSID_CUIAutomation8=2;
constexpr int UIA_ValuePatternId=1, UIA_GridPatternId=2, UIA_TablePatternId=3;
constexpr int UIA_IsGridPatternAvailablePropertyId=4, TreeScope_Subtree=1, VT_BOOL=11;
constexpr short VARIANT_TRUE=-1;
struct VARIANT {int vt=0;short boolVal=0;};
inline void VariantInit(VARIANT* value){*value={};}
inline HRESULT CoInitializeEx(void*,int){return S_OK;}
inline void CoUninitialize(){}
inline BSTR MockBstr(const std::wstring& text){auto* result=new wchar_t[text.size()+1];std::copy(text.begin(),text.end(),result);result[text.size()]=0;return result;}
inline void SysFreeString(BSTR value){delete[] value;}
struct IUIAutomationElement;
struct IUIAutomationCondition;
struct IUIAutomationElementArray {
    std::vector<IUIAutomationElement*> items;
    void Release(){}
    HRESULT get_Length(int* count){*count=static_cast<int>(items.size());return S_OK;}
    HRESULT GetElement(int index,IUIAutomationElement** out){if(index<0||static_cast<std::size_t>(index)>=items.size())return E_FAIL;*out=items[static_cast<std::size_t>(index)];return S_OK;}
};
struct IUIAutomationValuePattern {
    std::wstring value;
    void Release(){}
    HRESULT get_CurrentValue(BSTR* out){*out=MockBstr(value);return S_OK;}
};
struct IUIAutomationGridPattern {
    std::vector<std::vector<IUIAutomationElement*>> cells;
    int columns=0,reads=0,mutateAt=0;
    void Release(){}
    HRESULT get_CurrentRowCount(int* out){*out=static_cast<int>(cells.size());return S_OK;}
    HRESULT get_CurrentColumnCount(int* out){*out=columns;return S_OK;}
    HRESULT GetItem(int row,int column,IUIAutomationElement** out);
};
struct IUIAutomationTablePattern {
    IUIAutomationElementArray headers;
    void Release(){}
    HRESULT GetCurrentColumnHeaders(IUIAutomationElementArray** out){*out=&headers;return S_OK;}
};
struct IUIAutomationElement {
    std::wstring name;
    int process=1;BOOL offscreen=FALSE; BOOL password=FALSE; int controlType=50033;
    IUIAutomationGridPattern* grid=nullptr;
    IUIAutomationTablePattern* table=nullptr;
    IUIAutomationValuePattern value;
    IUIAutomationElementArray descendants;
    void Release(){}
    HRESULT get_CurrentIsPassword(BOOL* out){*out=password;return S_OK;}
    HRESULT get_CurrentControlType(int* out){*out=controlType;return S_OK;}
    HRESULT get_CurrentName(BSTR* out){*out=MockBstr(name);return S_OK;}
    HRESULT get_CurrentProcessId(int* out){*out=process;return S_OK;}
    HRESULT get_CurrentIsOffscreen(BOOL* out){*out=offscreen;return S_OK;}
    HRESULT GetCurrentPatternAs(int id,int,void** out){
        if(id==UIA_GridPatternId&&grid){*out=grid;return S_OK;}
        if(id==UIA_TablePatternId&&table){*out=table;return S_OK;}
        if(id==UIA_ValuePatternId){value.value=name;*out=&value;return S_OK;}
        return E_FAIL;
    }
    HRESULT FindAll(int,IUIAutomationCondition*,IUIAutomationElementArray** out){*out=&descendants;return S_OK;}
};
inline HRESULT IUIAutomationGridPattern::GetItem(int row,int column,IUIAutomationElement** out){
    ++reads;
    if(row<0||static_cast<std::size_t>(row)>=cells.size()||column<0||static_cast<std::size_t>(column)>=cells[static_cast<std::size_t>(row)].size())return E_FAIL;
    *out=cells[static_cast<std::size_t>(row)][static_cast<std::size_t>(column)];
    if(mutateAt&&reads>=mutateAt)(*out)->name+=L"changed";
    return S_OK;
}
struct IUIAutomationCondition {void Release(){}};
inline IUIAutomationElement mockAutomationRoot;
struct IUIAutomation2 {
    IUIAutomationCondition condition;
    void Release(){}
    HRESULT put_ConnectionTimeout(int){return S_OK;}
    HRESULT put_TransactionTimeout(int){return S_OK;}
    HRESULT CreateTrueCondition(IUIAutomationCondition** out){*out=&condition;return S_OK;}
    HRESULT CreatePropertyCondition(int,VARIANT,IUIAutomationCondition** out){*out=&condition;return S_OK;}
    HRESULT ElementFromHandle(HWND,IUIAutomationElement** out){*out=&mockAutomationRoot;return S_OK;}
};
inline IUIAutomation2 mockAutomation;
inline HRESULT CoCreateInstance(int,void*,int,int,void** out){*out=&mockAutomation;return S_OK;}
inline DWORD GetWindowThreadProcessId(HWND,DWORD* process){*process=1;return 1;}
inline MockWindow mockTopWindow;
inline BOOL EnumWindows(BOOL(*callback)(HWND,LPARAM),LPARAM parameter){mockTopWindow.visible=true;return callback(&mockTopWindow,parameter);}

using CONTROLTYPEID=int;
constexpr int TreeScope_Descendants=4,UIA_EditControlTypeId=50004,UIA_DataGridControlTypeId=50028,UIA_TableControlTypeId=50036;
