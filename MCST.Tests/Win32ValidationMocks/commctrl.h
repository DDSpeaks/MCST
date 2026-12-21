#pragma once
#include "windows.h"
inline const wchar_t* WC_LISTVIEWW = L"SysListView32";
constexpr DWORD LVS_REPORT=0x10000,LVS_OWNERDATA=0x20000,LVS_SHOWSELALWAYS=0x40000;
constexpr DWORD LVS_EX_FULLROWSELECT=1,LVS_EX_DOUBLEBUFFER=2,ICC_LISTVIEW_CLASSES=1;
constexpr UINT LVCF_TEXT=1,LVCF_WIDTH=2,LVCF_FMT=4,LVCFMT_RIGHT=1,LVCFMT_LEFT=0,LVIF_TEXT=1;
constexpr UINT LVN_GETDISPINFOW=3001,NM_CUSTOMDRAW=3002,LVN_COLUMNCLICK=3003,NM_CLICK=3004;
constexpr DWORD CDDS_PREPAINT=1,CDDS_ITEMPREPAINT=2,CDDS_SUBITEM=4;
constexpr LRESULT CDRF_NOTIFYITEMDRAW=1,CDRF_NOTIFYSUBITEMDRAW=2,CDRF_NEWFONT=4,CDRF_DODEFAULT=0;
struct NMHDR{HWND hwndFrom=nullptr;UINT_PTR idFrom=0;UINT code=0;};
struct LVITEMW{UINT mask=0;int iItem=0,iSubItem=0;wchar_t* pszText=nullptr;};
struct NMLVDISPINFOW{NMHDR hdr;LVITEMW item;};
struct NMITEMACTIVATE{NMHDR hdr;int iItem=0,iSubItem=0;POINT ptAction;};
struct NMLISTVIEW{NMHDR hdr;int iItem=0,iSubItem=0;};
struct NMCUSTOMDRAW{NMHDR hdr;DWORD dwDrawStage=0;UINT_PTR dwItemSpec=0;};
struct NMLVCUSTOMDRAW{NMCUSTOMDRAW nmcd;COLORREF clrText=0;int iSubItem=0;};
struct LVCOLUMNW{UINT mask=0;int fmt=0,cx=0;wchar_t* pszText=nullptr;int cchTextMax=0;};
struct INITCOMMONCONTROLSEX{DWORD dwSize=0,dwICC=0;};
inline BOOL InitCommonControlsEx(INITCOMMONCONTROLSEX*){return TRUE;}
inline BOOL ListView_SetItemCountEx(HWND h,int count,DWORD){h->virtualCount=count;return TRUE;}
inline DWORD ListView_SetExtendedListViewStyle(HWND,DWORD){return 0;}
inline int ListView_InsertColumn(HWND h,int index,LVCOLUMNW* column){h->columns[index]=column->cx;return index;}
inline int ListView_GetColumnWidth(HWND h,int column){return h->columns[column];}
inline BOOL ListView_GetColumn(HWND,LVCOLUMNW*)=delete;
inline BOOL ListView_GetColumn(HWND h,int column,LVCOLUMNW* value){value->cx=h->columns[column];return TRUE;}
inline BOOL ListView_SetColumnWidth(HWND h,int column,int width){h->columns[column]=width;return TRUE;}

constexpr int LVIR_BOUNDS=0;
inline int mockListRowHeight=20;
inline MockWindow mockListHeader;
inline int mockListEnsureIndex=-1;
inline BOOL ListView_GetItemRect(HWND h,int index,RECT* rect,int){
    if(index<0||index>=h->virtualCount)return FALSE;
    *rect=RECT{0,index*mockListRowHeight,h->width,(index+1)*mockListRowHeight};return TRUE;
}
inline HWND ListView_GetHeader(HWND){mockListHeader.height=26;return &mockListHeader;}
inline BOOL ListView_EnsureVisible(HWND,int index,BOOL){mockListEnsureIndex=index;return TRUE;}

constexpr int LVNI_SELECTED=2;
constexpr DWORD LVS_EX_GRIDLINES=1;
inline int mockSelectedRow=-1;
inline int ListView_GetNextItem(HWND,int,UINT){return mockSelectedRow;}
