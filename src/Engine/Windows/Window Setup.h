#ifndef WINDOW_H
#define WINDOW_H

#include <windows.h>

// Main window creation and command-line switches (0x4b4670 - 0x4b4ef0).

// Keeps WinMain's instance, window procedure and command line; lower-cases the command line in place.
int SetWinMainArgs(HINSTANCE p_instance, WNDPROC p_wndProc, char* p_cmdLine);
// Registers the class and opens the window at the display size; /windowx and /windowy position it.
int CreateMainWindow(WNDPROC p_wndProc);
// A background value up to 24 is taken as a system colour index.
ATOM RegisterMainWindowClass(WNDPROC p_wndProc, HBRUSH p_background);
// Zero position means default, zero size three quarters of the screen. The editor gets a child view window.
int OpenMainWindow(int p_unused, int p_x, int p_y, int p_width, int p_height, int p_fullscreen);
char* FindSubstringNoCase(char* p_str, const char* p_sub); // compares the first 0x100 bytes of each
int HasCommandLineSwitch(const char* p_switch);
// Copies the text after a switch, optionally quoted, into p_value; returns 0 if the switch is absent.
int GetForceFeedbackDevice(const char* p_switch, char* p_value, int p_size);
int GetCommandLineSwitchInt(const char* p_switch); // 0 if the switch is absent
int GetWindowWidth(HWND p_wnd);
int GetWindowHeight(HWND p_wnd);
int GetWindowLeft(HWND p_wnd);
int GetWindowTop(HWND p_wnd);
LONG GetWindowParentLong(HWND p_wnd); // GWL_HWNDPARENT
LONG GetWindowStyleBits(HWND p_wnd);  // GWL_STYLE
int SetWindowWidth(HWND p_wnd, int p_width);   // returns 0 if unchanged
int SetWindowHeight(HWND p_wnd, int p_height); // returns 0 if unchanged
// EnumChildWindows callback: grows the RECT at p_rect to cover each direct child.
BOOL CALLBACK AddChildWindowBounds(HWND p_wnd, LPARAM p_rect);
void FitWindowToChildren(HWND p_wnd);
int ScreenRectToClient(HWND p_wnd, RECT* p_rect);

// STAND-INs (op290): discarded by the linker; names and bodies invented, imports placed by the original's import
// order (research/discarded_imports_1220.md). Only five of the ten are declared here: the header's declaration count
// moves code in Secondaries.cpp / Load World.cpp (G10), and a full build keeps every row only with 0, 1, 4 or 5 more
// declarations (2, 3, 6, 7, 9, 10 each drop 0x428650, 0x4297d0 or 0x49ae80).
int SetWindowLeft(HWND p_wnd, int p_left);
int SetWindowTop(HWND p_wnd, int p_top);
LONG SetWindowStyleBits(HWND p_wnd, LONG p_style);
int SetWindowTitle(HWND p_wnd, const char* p_title);
int TranslateMainAccelerator(MSG* p_msg);

// Main window and application state (g_appState, 0x67a4a0), defined in WinMain.cpp. UNSURE-NAME
// SIZE 0x74
struct sAppState {
	sAppState()
	{
		m_Hwnd = 0;
		m_HInstance = 0;
		m_unk0x58 = 1;
		m_Active = 1;
		m_DestroyRequested = 0;
		m_Title[0] = 0;
	}

	HWND m_Hwnd;            // 0x00 main window
	HWND m_View;            // 0x04 view window (a child "static" in the editor, else the main window)
	HINSTANCE m_HInstance;  // 0x08 application instance
	char m_Title[0x40];     // 0x0c window title
	WNDPROC m_WndProc;      // 0x4c
	char* m_pCmdLine;        // 0x50 command line (lower-cased)
	HACCEL m_Accel;         // 0x54
	int m_unk0x58;          // 0x58 set to 1 by the constructor; no reader found
	int m_Active;           // 0x5c frames run only while set
	int m_DestroyRequested; // 0x60 set by game code: WinMain destroys the window
	RECT m_unk0x64;         // 0x64 no reader found: 16 bytes up to the unit's 2 pi copy. UNSURE-TYPE (could be a separate object)
};

extern sAppState g_appState;

HWND GetMainWindowHandle(); // g_appState.m_hwnd

#endif // WINDOW_H
