#pragma once
#include "windows.h"
inline int mockShellOpenCount=0;
template<class T> inline HINSTANCE ShellExecuteW(HWND,const wchar_t*,const T*,const wchar_t*,const wchar_t*,int){++mockShellOpenCount;return reinterpret_cast<HINSTANCE>(33);}
