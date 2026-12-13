#ifndef WINDOW_H
#define WINDOW_H

#include <windows.h>

// Main window creation and command-line switches (0x4b4670 - 0x4b4ef0).

int FUN_004b4690(HINSTANCE p_instance, WNDPROC p_wndProc, char* p_cmdLine);
int FUN_004b46c0(WNDPROC p_wndProc);
ATOM FUN_004b4750(WNDPROC p_wndProc, HBRUSH p_background);
int FUN_004b4800(int p_unused, int p_x, int p_y, int p_width, int p_height, int p_fullscreen);
char* FUN_004b49e0(char* p_str, const char* p_sub); // case-insensitive strstr
int FUN_004b4a60(const char* p_switch);              // is the switch on the command line?
int GetForceFeedbackDevice(const char* p_switch, char* p_value, int p_size);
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

// Main window state (0x67a4a0), defined and initialised in winmain.cpp (initialiser 0x4c2fe0 /
// 0x4c2ff0). The name is a guess.
// SIZE 0x64
struct sUnk0x67a4a0 {
	sUnk0x67a4a0()
	{
		m_hwnd = 0;
		m_hInstance = 0;
		m_unk0x58 = 1;
		m_active = 1;
		m_destroyRequested = 0;
		m_title[0] = 0;
	}

	HWND m_hwnd;            // 0x00 main window
	HWND m_view;            // 0x04 view window (a child "static" in the editor, else the main window)
	HINSTANCE m_hInstance;  // 0x08 application instance
	char m_title[0x40];     // 0x0c window title
	WNDPROC m_wndProc;      // 0x4c
	char* m_cmdLine;        // 0x50 command line (lower-cased)
	HACCEL m_accel;         // 0x54
	int m_unk0x58;          // 0x58
	int m_active;           // 0x5c frames run only while set
	int m_destroyRequested; // 0x60 set by game code: WinMain destroys the window
};

extern sUnk0x67a4a0 g_unk0x67a4a0;

HWND FUN_004ee6d0();

#endif // WINDOW_H
