#ifndef WINMAIN_H
#define WINMAIN_H

#include <windows.h>


// Unit 0x4c2fc0 - 0x4c3440: WinMain, the window procedure and the main-window state.

// Main window state sAppState (0x67a4a0): Window Setup.h. Defined in WinMain.cpp.

int ShutDownApp(); // UNSURE-NAME
LRESULT CALLBACK WindowProc(HWND p_hwnd, UINT p_msg, WPARAM p_wParam, LPARAM p_lParam); // UNSURE-NAME
int OnGetMinMaxInfo(HWND p_hwnd, MINMAXINFO* p_info); // WM_GETMINMAXINFO. UNSURE-NAME
void OnMCINotify(WPARAM p_wParam, LPARAM p_lParam); // MM_MCINOTIFY. UNSURE-NAME

#endif // WINMAIN_H
