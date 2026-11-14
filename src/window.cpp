#include "window.h"

#include "maths.h"
#include "display.h"
#include "stubs.h"

#include <stdlib.h>
#include <string.h>

// Compilation unit 0x4b4670 - 0x4b4ef0. 0x4b4670 (jmp thunk) / 0x4b4680: compiler-generated
// maths.h 2 pi initialiser (not annotated).

// GLOBAL: LEGORACERS2 0x679b80
HWND g_unk0x679b80; // parent window while FUN_004b4de0 enumerates its children

// GLOBAL: LEGORACERS2 0x67a4a0
HWND g_unk0x67a4a0;

// GLOBAL: LEGORACERS2 0x67a4a4
HWND g_unk0x67a4a4;

// GLOBAL: LEGORACERS2 0x67a4a8
HINSTANCE g_unk0x67a4a8;

// GLOBAL: LEGORACERS2 0x67a4ac
char g_unk0x67a4ac[0x40];

// GLOBAL: LEGORACERS2 0x67a4ec
int g_unk0x67a4ec;

// GLOBAL: LEGORACERS2 0x67a4f0
char* g_unk0x67a4f0;

// GLOBAL: LEGORACERS2 0x67a4f4
HACCEL g_unk0x67a4f4;

// FUNCTION: LEGORACERS2 0x4b4690
int FUN_004b4690(HINSTANCE p_instance, int p_showCmd, char* p_cmdLine)
{
	g_unk0x67a4a8 = p_instance;
	g_unk0x67a4ec = p_showCmd;
	g_unk0x67a4f0 = p_cmdLine;
	_strlwr(p_cmdLine);
	return 1;
}

// FUNCTION: LEGORACERS2 0x4b46c0
int FUN_004b46c0(WNDPROC p_wndProc)
{
	if (!FUN_004b4750(p_wndProc, (HBRUSH) GetStockObject(BLACK_BRUSH))) {
		return 0;
	}

	int x = 0;
	int y = 0;
	if (FUN_004b4a60("/windowx")) {
		x = FUN_004b4b30("/windowx");
	}
	if (FUN_004b4a60("/windowy")) {
		y = FUN_004b4b30("/windowy");
	}

	return FUN_004b4800(
		1,
		x,
		y,
		g_unk0x65307c->m_width,
		g_unk0x65307c->m_height,
		g_unk0x65307c->m_fullscreen
	);
}

// FUNCTION: LEGORACERS2 0x4b4750
ATOM FUN_004b4750(WNDPROC p_wndProc, HBRUSH p_background)
{
	HINSTANCE instance = g_unk0x67a4a8;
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
	wc.hIcon = LoadIconA(instance, MAKEINTRESOURCE(FUN_0049a760()->VTable0x3c()));
	if (FUN_0049a760()->VTable0x14()) {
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
int FUN_004b4800(int p_unused, int p_x, int p_y, int p_width, int p_height, int p_fullscreen)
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
			g_unk0x67a4ac,
			WS_POPUP,
			0,
			0,
			GetSystemMetrics(SM_CXSCREEN),
			GetSystemMetrics(SM_CYSCREEN),
			NULL,
			NULL,
			g_unk0x67a4a8,
			NULL
		);
	}
	else {
		RECT rect;
		rect.left = 0;
		rect.top = 0;
		rect.right = p_width;
		rect.bottom = p_height;
		AdjustWindowRectEx(&rect, WS_OVERLAPPEDWINDOW, FUN_0049a760()->VTable0x14(), WS_EX_OVERLAPPEDWINDOW);
		wnd = CreateWindowExA(
			WS_EX_OVERLAPPEDWINDOW,
			"Saracen II",
			g_unk0x67a4ac,
			WS_OVERLAPPED | WS_CAPTION | WS_SYSMENU | WS_MINIMIZEBOX | WS_MAXIMIZEBOX,
			p_x,
			p_y,
			rect.right - rect.left,
			rect.bottom - rect.top,
			NULL,
			NULL,
			g_unk0x67a4a8,
			NULL
		);
	}

	if (!wnd) {
		return 0;
	}

	HWND view;
	if (FUN_0049a760()->VTable0x14()) {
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
			g_unk0x67a4a8,
			NULL
		);
		if (!view) {
			FUN_004ab2a0("Could not make view window");
		}
	}
	else {
		view = wnd;
	}

	ShowWindow(wnd, SW_HIDE);
	SetForegroundWindow(wnd);
	SetFocus(wnd);
	ShowWindow(wnd, SW_SHOWNORMAL);
	FUN_004b4de0(wnd);
	g_unk0x67a4a0 = wnd;
	g_unk0x67a4a4 = view;

	if (FUN_0049a760()->VTable0x14()) {
		g_unk0x67a4f4 = LoadAcceleratorsA(g_unk0x67a4a8, MAKEINTRESOURCE(FUN_0049a760()->VTable0x40()));
	}

	return 1;
}

// FUNCTION: LEGORACERS2 0x4b49e0
char* FUN_004b49e0(char* p_str, const char* p_sub)
{
	char str[0x100];
	char sub[0x100];

	strncpy(str, p_str, sizeof(str));
	strncpy(sub, p_sub, sizeof(sub));
	_strlwr(str);
	_strlwr(sub);

	char* found = strstr(str, sub);
	if (!found) {
		return NULL;
	}

	return p_str + (found - str);
}

// FUNCTION: LEGORACERS2 0x4b4a60
int FUN_004b4a60(const char* p_switch)
{
	return FUN_004b49e0(g_unk0x67a4f0, p_switch) != NULL;
}

// FUNCTION: LEGORACERS2 0x4b4a80
int FUN_004b4a80(const char* p_switch, char* p_value, int p_size)
{
	char* end = g_unk0x67a4f0 + strlen(g_unk0x67a4f0);
	int n = 0;
	int quoted = 0;

	char* p = FUN_004b49e0(g_unk0x67a4f0, p_switch);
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
int FUN_004b4b30(const char* p_switch)
{
	unsigned char value[0x10];
	unsigned char* p = value;

	if (FUN_004b4a80(p_switch, (char*) value, sizeof(value))) {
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

// FUNCTION: LEGORACERS2 0x4b4b80
int FUN_004b4b80(HWND p_wnd)
{
	RECT rect;
	GetWindowRect(p_wnd, &rect);
	return rect.right - rect.left;
}

// FUNCTION: LEGORACERS2 0x4b4bb0
int FUN_004b4bb0(HWND p_wnd)
{
	RECT rect;
	GetWindowRect(p_wnd, &rect);
	return rect.bottom - rect.top;
}

// FUNCTION: LEGORACERS2 0x4b4be0
int FUN_004b4be0(HWND p_wnd)
{
	RECT rect;
	GetWindowRect(p_wnd, &rect);
	return rect.left;
}

// FUNCTION: LEGORACERS2 0x4b4c00
int FUN_004b4c00(HWND p_wnd)
{
	RECT rect;
	GetWindowRect(p_wnd, &rect);
	return rect.top;
}

// FUNCTION: LEGORACERS2 0x4b4c20
LONG FUN_004b4c20(HWND p_wnd)
{
	return GetWindowLongA(p_wnd, GWL_HWNDPARENT);
}

// FUNCTION: LEGORACERS2 0x4b4c30
LONG FUN_004b4c30(HWND p_wnd)
{
	return GetWindowLongA(p_wnd, GWL_STYLE);
}

// FUNCTION: LEGORACERS2 0x4b4c40
int FUN_004b4c40(HWND p_wnd, int p_width)
{
	if (FUN_004b4b80(p_wnd) == p_width) {
		return 0;
	}

	RECT rect;
	GetWindowRect(p_wnd, &rect);
	if ((FUN_004b4c30(p_wnd) & WS_CHILD) && FUN_004b4c20(p_wnd)) {
		FUN_004b4e80((HWND) FUN_004b4c20(p_wnd), &rect);
	}

	MoveWindow(p_wnd, rect.left, rect.top, p_width, rect.bottom - rect.top, TRUE);
	return 1;
}

// FUNCTION: LEGORACERS2 0x4b4cd0
int FUN_004b4cd0(HWND p_wnd, int p_height)
{
	if (FUN_004b4bb0(p_wnd) == p_height) {
		return 0;
	}

	RECT rect;
	GetWindowRect(p_wnd, &rect);
	if ((FUN_004b4c30(p_wnd) & WS_CHILD) && FUN_004b4c20(p_wnd)) {
		FUN_004b4e80((HWND) FUN_004b4c20(p_wnd), &rect);
	}

	MoveWindow(p_wnd, rect.left, rect.top, rect.right - rect.left, p_height, TRUE);
	return 1;
}

// FUNCTION: LEGORACERS2 0x4b4d60
BOOL CALLBACK FUN_004b4d60(HWND p_wnd, LPARAM p_rect)
{
	if (GetParent(p_wnd) == g_unk0x679b80) {
		RECT rect;
		GetWindowRect(p_wnd, &rect);
		FUN_004b4e80(GetParent(p_wnd), &rect);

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
void FUN_004b4de0(HWND p_wnd)
{
	RECT rect;
	rect.bottom = 0;
	rect.top = 0;
	rect.left = 0;
	rect.right = 0;

	g_unk0x679b80 = p_wnd;
	if (EnumChildWindows(p_wnd, FUN_004b4d60, (LPARAM) &rect)) {
		LONG style = GetWindowLongA(p_wnd, GWL_STYLE);
		LONG exStyle = GetWindowLongA(p_wnd, GWL_EXSTYLE);
		BOOL menu = GetMenu(p_wnd) != NULL;
		AdjustWindowRectEx(&rect, style, menu, exStyle);
		int height = rect.bottom - rect.top;
		FUN_004b4c40(p_wnd, rect.right - rect.left);
		FUN_004b4cd0(p_wnd, height);
	}
}

// FUNCTION: LEGORACERS2 0x4b4e80
int FUN_004b4e80(HWND p_wnd, RECT* p_rect)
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
