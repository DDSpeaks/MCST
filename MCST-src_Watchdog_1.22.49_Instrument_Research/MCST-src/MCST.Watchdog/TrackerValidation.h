#pragma once
#include <windows.h>
// Returns true only after the Bridge reports that a confirmed profile was saved.
bool OpenTrackerValidation(HWND owner, unsigned long preferredProcessId);
