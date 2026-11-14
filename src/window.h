#ifndef WINDOW_H
#define WINDOW_H

#include <windows.h>

// Main window creation and command-line switches (0x4b4670 - 0x4b4ef0).

int FUN_004b4690(HINSTANCE p_instance, int p_showCmd, char* p_cmdLine);
int FUN_004b46c0(WNDPROC p_wndProc);
ATOM FUN_004b4750(WNDPROC p_wndProc, HBRUSH p_background);
int FUN_004b4800(int p_unused, int p_x, int p_y, int p_width, int p_height, int p_fullscreen);
char* FUN_004b49e0(char* p_str, const char* p_sub); // case-insensitive strstr
int FUN_004b4a60(const char* p_switch);              // is the switch on the command line?
int FUN_004b4a80(const char* p_switch, char* p_value, int p_size);
int FUN_004b4b30(const char* p_switch); // integer value of a switch, 0 if absent
int FUN_004b4b80(HWND p_wnd);           // window width
int FUN_004b4bb0(HWND p_wnd);           // window height
int FUN_004b4be0(HWND p_wnd);           // window left
int FUN_004b4c00(HWND p_wnd);           // window top
LONG FUN_004b4c20(HWND p_wnd);          // GWL_HWNDPARENT
LONG FUN_004b4c30(HWND p_wnd);          // GWL_STYLE
int FUN_004b4c40(HWND p_wnd, int p_width);
int FUN_004b4cd0(HWND p_wnd, int p_height);
BOOL CALLBACK FUN_004b4d60(HWND p_wnd, LPARAM p_rect);
void FUN_004b4de0(HWND p_wnd); // fit the window around its children
int FUN_004b4e80(HWND p_wnd, RECT* p_rect); // screen to client

extern HWND g_unk0x67a4a0;      // main window
extern HWND g_unk0x67a4a4;      // view window (a child "static" in the editor, else the main window)
extern HINSTANCE g_unk0x67a4a8; // application instance
extern char g_unk0x67a4ac[0x40]; // window title
extern int g_unk0x67a4ec;
extern char* g_unk0x67a4f0; // command line (lower-cased)
extern HACCEL g_unk0x67a4f4;

#endif // WINDOW_H
