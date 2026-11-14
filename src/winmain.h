#ifndef WINMAIN_H
#define WINMAIN_H

#include "window.h"

// Unit 0x4c2fc0 - 0x4c3440: WinMain, the window procedure and the main-window state.

// Main window state sUnk0x67a4a0 (0x67a4a0): window.h. Defined in winmain.cpp.

int FUN_004c3020();
LONG WINAPI FUN_004c32b0(EXCEPTION_POINTERS* p_info);
LRESULT CALLBACK FUN_004c32c0(HWND p_hwnd, UINT p_msg, WPARAM p_wParam, LPARAM p_lParam);
int FUN_004c33b0(HWND p_hwnd, MINMAXINFO* p_info);
void FUN_004c33f0(WPARAM p_wParam, LPARAM p_lParam);

#endif // WINMAIN_H
