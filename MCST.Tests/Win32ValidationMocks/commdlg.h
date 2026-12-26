#pragma once
#include "windows.h"
struct OPENFILENAMEW{DWORD lStructSize=0;HWND hwndOwner=nullptr;const wchar_t* lpstrFilter=nullptr;wchar_t* lpstrFile=nullptr;DWORD nMaxFile=0;const wchar_t* lpstrDefExt=nullptr;const wchar_t* lpstrInitialDir=nullptr;DWORD Flags=0;};
constexpr DWORD OFN_OVERWRITEPROMPT=1,OFN_PATHMUSTEXIST=2,OFN_NOCHANGEDIR=4;
inline BOOL GetSaveFileNameW(OPENFILENAMEW*){return mockDialog;}
inline DWORD CommDlgExtendedError(){return 0;}
