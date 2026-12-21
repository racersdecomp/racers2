#include "Engine/Windows/Window Setup.h"

#include "Engine/Core/maths.h"
#include "Engine/Direct3D/D3D Renderer Setup.h"
#include "Game Code/Load World.h"
#include "Engine/Core/Debug Handling.h"

#include <stdlib.h>
#include <string.h>

// Compilation unit 0x4b4670 - 0x4b4ef0. 0x4b4670 (jmp thunk) / 0x4b4680: compiler-generated
// maths.h 2 pi initialiser (not annotated).

// UNSURE-NAME
// GLOBAL: LEGORACERS2 0x679b80
HWND g_enumParentWindow = 0; // parent window while FitWindowToChildren enumerates its children

// FUNCTION: LEGORACERS2 0x4b4690
int SetWinMainArgs(HINSTANCE p_instance, WNDPROC p_wndProc, char* p_cmdLine)
{
	g_appState.m_HInstance = p_instance;
	g_appState.m_WndProc = p_wndProc;
	g_appState.m_pCmdLine = p_cmdLine;
	strlwr(p_cmdLine);
	return 1;
}

// FUNCTION: LEGORACERS2 0x4b46c0
int CreateMainWindow(WNDPROC p_wndProc)
{
	if (!RegisterMainWindowClass(p_wndProc, (HBRUSH) GetStockObject(BLACK_BRUSH))) {
		return 0;
	}

	int x = 0;
	int y = 0;
	if (HasCommandLineSwitch("/windowx")) {
		x = GetCommandLineSwitchInt("/windowx");
	}
	if (HasCommandLineSwitch("/windowy")) {
		y = GetCommandLineSwitchInt("/windowy");
	}

	return OpenMainWindow(
		1,
		x,
		y,
		gpDisplayChars->m_Width,
		gpDisplayChars->m_Height,
		gpDisplayChars->m_Fullscreen
	);
}

// FUNCTION: LEGORACERS2 0x4b4750
ATOM RegisterMainWindowClass(WNDPROC p_wndProc, HBRUSH p_background)
{
	HINSTANCE instance = g_appState.m_HInstance;
	if ((unsigned int) p_background <= 24) {
		p_background = (HBRUSH) ((unsigned int) p_background + 1);
	}

	WNDCLASSEXA wc;
	wc.cbSize = sizeof(wc);
	wc.style = CS_HREDRAW | CS_VREDRAW;
	wc.lpfnWndProc = p_wndProc;
	wc.cbClsExtra = 0;
	wc.cbWndExtra = 0;
	wc.hInstance = instance;
	wc.hIcon = LoadIconA(instance, MAKEINTRESOURCE(cApplication::GetApp()->GetMainIconHandle()));
	if (cApplication::GetApp()->IsEditor()) {
		wc.hCursor = NULL;
	}
	else {
		wc.hCursor = LoadCursorA(NULL, IDC_ARROW);
	}
	wc.hbrBackground = p_background;
	wc.lpszMenuName = NULL;
	wc.lpszClassName = "Saracen II";
	wc.hIconSm = NULL;
	return RegisterClassExA(&wc);
}

// FUNCTION: LEGORACERS2 0x4b4800
int OpenMainWindow(int p_unused, int p_x, int p_y, int p_width, int p_height, int p_fullscreen)
{
	if (!p_x) {
		p_x = CW_USEDEFAULT;
	}
	if (!p_y) {
		p_y = CW_USEDEFAULT;
	}
	if (!p_width) {
		p_width = GetSystemMetrics(SM_CXSCREEN) / 4 * 3;
	}
	if (!p_height) {
		p_height = GetSystemMetrics(SM_CYSCREEN) / 4 * 3;
	}

	HWND wnd;
	if (p_fullscreen) {
		wnd = CreateWindowExA(
			WS_EX_TOPMOST,
			"Saracen II",
			g_appState.m_Title,
			WS_POPUP,
			0,
			0,
			GetSystemMetrics(SM_CXSCREEN),
			GetSystemMetrics(SM_CYSCREEN),
			NULL,
			NULL,
			g_appState.m_HInstance,
			NULL
		);
	}
	else {
		RECT rect;
		rect.left = 0;
		rect.top = 0;
		rect.right = p_width;
		rect.bottom = p_height;
		AdjustWindowRectEx(&rect, WS_OVERLAPPEDWINDOW, cApplication::GetApp()->IsEditor(), WS_EX_OVERLAPPEDWINDOW);
		wnd = CreateWindowExA(
			WS_EX_OVERLAPPEDWINDOW,
			"Saracen II",
			g_appState.m_Title,
			WS_OVERLAPPED | WS_CAPTION | WS_SYSMENU | WS_MINIMIZEBOX | WS_MAXIMIZEBOX,
			p_x,
			p_y,
			rect.right - rect.left,
			rect.bottom - rect.top,
			NULL,
			NULL,
			g_appState.m_HInstance,
			NULL
		);
	}

	if (!wnd) {
		return 0;
	}

	HWND view;
	if (cApplication::GetApp()->IsEditor()) {
		view = CreateWindowExA(
			0,
			"static",
			"I love this editor",
			WS_CHILD | WS_VISIBLE | SS_BLACKFRAME,
			0,
			0,
			p_width,
			p_height,
			wnd,
			(HMENU) 1,
			g_appState.m_HInstance,
			NULL
		);
		if (!view) {
			Fatal("Could not make view window");
		}
	}
	else {
		view = wnd;
	}

	ShowWindow(wnd, SW_HIDE);
	SetForegroundWindow(wnd);
	SetFocus(wnd);
	ShowWindow(wnd, SW_SHOWNORMAL);
	FitWindowToChildren(wnd);
	g_appState.m_Hwnd = wnd;
	g_appState.m_View = view;

	if (cApplication::GetApp()->IsEditor()) {
		g_appState.m_Accel = LoadAcceleratorsA(g_appState.m_HInstance, MAKEINTRESOURCE(cApplication::GetApp()->GetMainKeyboardAccelerators()));
	}

	return 1;
}

// FUNCTION: LEGORACERS2 0x4b49e0
char* FindSubstringNoCase(char* p_str, const char* p_sub)
{
	char str[0x100];
	char sub[0x100];

	strncpy(str, p_str, sizeof(str));
	strncpy(sub, p_sub, sizeof(sub));
	strlwr(str);
	strlwr(sub);

	char* found = strstr(str, sub);
	if (!found) {
		return NULL;
	}

	return p_str + (found - str);
}

// FUNCTION: LEGORACERS2 0x4b4a60
int HasCommandLineSwitch(const char* p_switch)
{
	return FindSubstringNoCase(g_appState.m_pCmdLine, p_switch) != NULL;
}

// FUNCTION: LEGORACERS2 0x4b4a80
int GetForceFeedbackDevice(const char* p_switch, char* p_value, int p_size)
{
	char* end = g_appState.m_pCmdLine + strlen(g_appState.m_pCmdLine);
	int n = 0;
	int quoted = 0;

	char* p = FindSubstringNoCase(g_appState.m_pCmdLine, p_switch);
	if (!p) {
		return 0;
	}

	p += strlen(p_switch);
	if (p < end) {
		if (*p == ' ') {
			p++;
		}
		if (*p == '"') {
			p++;
			quoted = 1;
		}

		while (p < end && n < p_size - 1) {
			char c = *p;
			if (c == '"') {
				quoted = !quoted;
			}
			if (!quoted && (c == ' ' || c == '"')) {
				break;
			}
			p_value[n] = c;
			n++;
			p++;
		}
	}

	p_value[n] = '\0';
	return 1;
}

// FUNCTION: LEGORACERS2 0x4b4b30
int GetCommandLineSwitchInt(const char* p_switch)
{
	unsigned char value[0x10];
	unsigned char* p = value;

	if (GetForceFeedbackDevice(p_switch, (char*) value, sizeof(value))) {
		do {
			if (*p >= '0' && *p <= '9') {
				break;
			}
			p++;
		} while (p < value + sizeof(value) - 1);

		return atol((char*) p);
	}

	return 0;
}

// STAND-IN (op290, research/discarded_imports_1220.md): the original's import name table pulls GetParent and
// MoveWindow ahead of GetWindowRect, so a function here, before GetWindowWidth, used them first. The linker discards
// it (/OPT:REF: nothing calls it). Name and body are invented; only the imports and the place are evidenced.
HWND GetWindowParent(HWND p_wnd)
{
	return GetParent(p_wnd);
}

// STAND-IN (op290): see GetWindowParent. Name and body invented; discarded by the linker.
void SetWindowRect(HWND p_wnd, const RECT* p_rect)
{
	MoveWindow(p_wnd, p_rect->left, p_rect->top, p_rect->right - p_rect->left, p_rect->bottom - p_rect->top, TRUE);
}

// FUNCTION: LEGORACERS2 0x4b4b80
int GetWindowWidth(HWND p_wnd)
{
	RECT rect;
	GetWindowRect(p_wnd, &rect);
	return rect.right - rect.left;
}

// FUNCTION: LEGORACERS2 0x4b4bb0
int GetWindowHeight(HWND p_wnd)
{
	RECT rect;
	GetWindowRect(p_wnd, &rect);
	return rect.bottom - rect.top;
}

// FUNCTION: LEGORACERS2 0x4b4be0
int GetWindowLeft(HWND p_wnd)
{
	RECT rect;
	GetWindowRect(p_wnd, &rect);
	return rect.left;
}

// FUNCTION: LEGORACERS2 0x4b4c00
int GetWindowTop(HWND p_wnd)
{
	RECT rect;
	GetWindowRect(p_wnd, &rect);
	return rect.top;
}

// FUNCTION: LEGORACERS2 0x4b4c20
LONG GetWindowParentLong(HWND p_wnd)
{
	return GetWindowLongA(p_wnd, GWL_HWNDPARENT);
}

// FUNCTION: LEGORACERS2 0x4b4c30
LONG GetWindowStyleBits(HWND p_wnd)
{
	return GetWindowLongA(p_wnd, GWL_STYLE);
}

// FUNCTION: LEGORACERS2 0x4b4c40
int SetWindowWidth(HWND p_wnd, int p_width)
{
	if (GetWindowWidth(p_wnd) == p_width) {
		return 0;
	}

	RECT rect;
	GetWindowRect(p_wnd, &rect);
	if ((GetWindowStyleBits(p_wnd) & WS_CHILD) && GetWindowParentLong(p_wnd)) {
		ScreenRectToClient((HWND) GetWindowParentLong(p_wnd), &rect);
	}

	MoveWindow(p_wnd, rect.left, rect.top, p_width, rect.bottom - rect.top, TRUE);
	return 1;
}

// FUNCTION: LEGORACERS2 0x4b4cd0
int SetWindowHeight(HWND p_wnd, int p_height)
{
	if (GetWindowHeight(p_wnd) == p_height) {
		return 0;
	}

	RECT rect;
	GetWindowRect(p_wnd, &rect);
	if ((GetWindowStyleBits(p_wnd) & WS_CHILD) && GetWindowParentLong(p_wnd)) {
		ScreenRectToClient((HWND) GetWindowParentLong(p_wnd), &rect);
	}

	MoveWindow(p_wnd, rect.left, rect.top, rect.right - rect.left, p_height, TRUE);
	return 1;
}

// STAND-IN (op290, research/discarded_imports_1220.md): the original pulls 4 or more USER32 imports we have no
// caller for between the first GetWindowLongA and FitWindowToChildren, so functions of this family sat here. The
// setters below complete the getter set (width / height / left / top / parent / style); the linker discards them
// all (/OPT:REF). Names, bodies and which USER32 functions they import (SetParent, SetWindowLongA,
// GetWindowTextA, SetWindowTextA, InvalidateRect) are invented; only the count and the place are evidenced.
int SetWindowLeft(HWND p_wnd, int p_left)
{
	if (GetWindowLeft(p_wnd) == p_left) {
		return 0;
	}

	MoveWindow(p_wnd, p_left, GetWindowTop(p_wnd), GetWindowWidth(p_wnd), GetWindowHeight(p_wnd), TRUE);
	return 1;
}

// STAND-IN (op290): see SetWindowLeft.
int SetWindowTop(HWND p_wnd, int p_top)
{
	if (GetWindowTop(p_wnd) == p_top) {
		return 0;
	}

	MoveWindow(p_wnd, GetWindowLeft(p_wnd), p_top, GetWindowWidth(p_wnd), GetWindowHeight(p_wnd), TRUE);
	return 1;
}

// STAND-IN (op290): see SetWindowLeft.
HWND SetWindowParent(HWND p_wnd, HWND p_parent)
{
	return SetParent(p_wnd, p_parent);
}

// STAND-IN (op290): see SetWindowLeft.
LONG SetWindowStyleBits(HWND p_wnd, LONG p_style)
{
	return SetWindowLongA(p_wnd, GWL_STYLE, p_style);
}

// STAND-IN (op290): see SetWindowLeft.
int GetWindowTitle(HWND p_wnd, char* p_title, int p_size)
{
	return GetWindowTextA(p_wnd, p_title, p_size);
}

// STAND-IN (op290): see SetWindowLeft.
int SetWindowTitle(HWND p_wnd, const char* p_title)
{
	return SetWindowTextA(p_wnd, p_title);
}

// STAND-IN (op290): see SetWindowLeft.
void RedrawWholeWindow(HWND p_wnd)
{
	InvalidateRect(p_wnd, NULL, TRUE);
}

// FUNCTION: LEGORACERS2 0x4b4d60
BOOL CALLBACK AddChildWindowBounds(HWND p_wnd, LPARAM p_rect)
{
	if (GetParent(p_wnd) == g_enumParentWindow) {
		RECT rect;
		GetWindowRect(p_wnd, &rect);
		ScreenRectToClient(GetParent(p_wnd), &rect);

		RECT* bounds = (RECT*) p_rect;
		if (rect.bottom > bounds->bottom) {
			bounds->bottom = rect.bottom;
		}
		if (rect.right > bounds->right) {
			bounds->right = rect.right;
		}
		if (rect.left < bounds->left) {
			bounds->left = rect.left;
		}
		if (rect.top < bounds->top) {
			bounds->top = rect.top;
		}
	}

	return TRUE;
}

// FUNCTION: LEGORACERS2 0x4b4de0
void FitWindowToChildren(HWND p_wnd)
{
	RECT rect;
	rect.bottom = 0;
	rect.top = 0;
	rect.left = 0;
	rect.right = 0;

	g_enumParentWindow = p_wnd;
	if (EnumChildWindows(p_wnd, AddChildWindowBounds, (LPARAM) &rect)) {
		LONG style = GetWindowLongA(p_wnd, GWL_STYLE);
		LONG exStyle = GetWindowLongA(p_wnd, GWL_EXSTYLE);
		BOOL menu = GetMenu(p_wnd) != NULL;
		AdjustWindowRectEx(&rect, style, menu, exStyle);
		int height = rect.bottom - rect.top;
		SetWindowWidth(p_wnd, rect.right - rect.left);
		SetWindowHeight(p_wnd, height);
	}
}

// FUNCTION: LEGORACERS2 0x4b4e80
int ScreenRectToClient(HWND p_wnd, RECT* p_rect)
{
	POINT bottomRight;
	POINT topLeft;
	topLeft.x = p_rect->left;
	topLeft.y = p_rect->top;
	bottomRight.x = p_rect->right;
	bottomRight.y = p_rect->bottom;
	ScreenToClient(p_wnd, &topLeft);
	ScreenToClient(p_wnd, &bottomRight);
	p_rect->bottom = bottomRight.y;
	p_rect->right = bottomRight.x;
	p_rect->top = topLeft.y;
	p_rect->left = topLeft.x;
	return 1;
}

// STAND-IN (op290, research/discarded_imports_1220.md): OpenMainWindow loads the editor's accelerator table into
// g_appState.m_Accel, but nothing in the shipped exe reads it; a translate step like this one did, and the original
// pulls one more USER32 import than our callers explain. The linker discards it (/OPT:REF). Name and body invented;
// TranslateAcceleratorA is the best-evidenced guess for that import, not a certainty.
int TranslateMainAccelerator(MSG* p_msg)
{
	return TranslateAcceleratorA(g_appState.m_Hwnd, g_appState.m_Accel, p_msg);
}
