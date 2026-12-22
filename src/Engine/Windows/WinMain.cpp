#define _WIN32_DCOM
#include "Engine/Windows/WinMain.h"
#include "Engine/Core/Init Engine.h"

#include "Game Code/Load World.h"
#include "Engine/Render/Display Options.h"
#include "Engine/Core/maths.h"
#include "Engine/Core/Memory.h"
#include "Engine/Objects/Object Control.h"
#include "Engine/Windows/Screen Shot.h"
#include "Engine/Sound/PC Sound Engine.h"
#include "Engine/Windows/Window Setup.h"

#include <objbase.h>

// 0x4c2fc0 / 0x4c2fd0: maths.h initialiser thunk (not annotated).

// Initialised by 0x4c2fe0 / 0x4c2ff0 (compiler-generated).
// UNSURE-NAME
// GLOBAL: LEGORACERS2 0x67a4a0
sAppState g_appState;

// The unhandled-exception filter is file-local (static): the original keeps it apart from the identical
// extern `return 1` (ret 4) 0x406cd0.
static LONG WINAPI UnhandledExceptionHandler(EXCEPTION_POINTERS* p_info);

// FUNCTION: LEGORACERS2 0x4c3020
int ShutDownApp()
{
	g_appState.m_Active = 0;
	ShutDownEngine();
	return 0;
}

// FUNCTION: LEGORACERS2 0x4c3040
int WINAPI WinMain(HINSTANCE hInstance, HINSTANCE hPrevInstance, LPSTR lpCmdLine, int nShowCmd)
{
	MSG msg;

	if (!CreateMutexA(NULL, FALSE, "Saracen II") || GetLastError() == ERROR_ALREADY_EXISTS) {
		HWND hwnd = FindWindowA("Saracen II", cApplication::GetApp()->GetAppName());
		if (hwnd) {
			if (IsIconic(hwnd)) {
				ShowWindow(hwnd, SW_RESTORE);
			}
			SetForegroundWindow(hwnd);
		}
		return 0;
	}

	SetUnhandledExceptionFilter(UnhandledExceptionHandler);
	CoInitializeEx(NULL, 0);

	if (!cMemorySystem::GetMemorySys()->MemorySystemOK) {
		return 0;
	}

	cApplication::GetApp()->PerformPreEngineInit();

	if (!SetWinMainArgs(hInstance, WindowProc, lpCmdLine)) {
		return 0;
	}

	if (HasCommandLineSwitch("/backlevel")) {
		SetCurrentDirectoryA("..\\");
	}

	if (!InitialiseEngine()) {
		return 0;
	}

	cApplication::GetApp()->PerformPostEngineInit();
	cSoundInterface::GetSoundSystem(1);

	if (!HasCommandLineSwitch("/highqualitysound") || !HasCommandLineSwitch("/lowqualitysound")) {
		if (HasCommandLineSwitch("/highqualitysound")) {
			cSoundInterface::GetSoundSystem(1)->SetQuality(cSoundInterface::eSoundQuality_3D);
		}
		else if (HasCommandLineSwitch("/lowqualitysound")) {
			cSoundInterface::GetSoundSystem(1)->SetQuality(cSoundInterface::eSoundQuality_Mono);
		}
	}

	GetAsyncKeyState(VK_F10);
	PeekMessageA(&msg, NULL, 0, 0, PM_NOREMOVE);
	g_appState.m_Active = 1;

	while (msg.message != WM_QUIT) {
		BOOL got;
		if (cApplication::GetApp()->DoNotWaitForWindowsMessages()) {
			got = PeekMessageA(&msg, NULL, 0, 0, PM_REMOVE);
		}
		else {
			got = GetMessageA(&msg, NULL, 0, 0);
		}

		if (got) {
			if (cApplication::GetApp()->MessageIsNotASpecialCase(&msg)) {
				TranslateMessage(&msg);
				DispatchMessageA(&msg);
			}
		}

		if (!got || cApplication::GetApp()->ForceMainLoop()) {
			if (g_appState.m_Active) {
				if (GetAsyncKeyState(VK_F10) & 1) {
					TakeScreenShot();
				}
				AppMainLoop();
			}
		}

		if (g_appState.m_DestroyRequested == 1) {
			ShutDownApp();
			DestroyWindow(g_appState.m_Hwnd);
			g_appState.m_DestroyRequested = 0;
		}
	}

	CoUninitialize();
	return msg.wParam;
}

// UNSURE-NAME
// FUNCTION: LEGORACERS2 0x4c32b0
static LONG WINAPI UnhandledExceptionHandler(EXCEPTION_POINTERS* p_info)
{
	return EXCEPTION_EXECUTE_HANDLER;
}

// FUNCTION: LEGORACERS2 0x4c32c0
LRESULT CALLBACK WindowProc(HWND p_hwnd, UINT p_msg, WPARAM p_wParam, LPARAM p_lParam)
{
	if (!cApplication::GetApp()->WindowProcessor(p_hwnd, p_msg, p_wParam, p_lParam)) {
		return 0;
	}

	switch (p_msg) {
	case WM_DESTROY:
		PostQuitMessage(0);
		return 0;
	case WM_CLOSE:
		ShutDownApp();
		DestroyWindow(g_appState.m_Hwnd);
		return 0;
	case WM_GETMINMAXINFO:
		OnGetMinMaxInfo(p_hwnd, (MINMAXINFO*) p_lParam);
		return 0;
	case WM_SYSCOMMAND:
		if (p_wParam == SC_SCREENSAVE || p_wParam == SC_MONITORPOWER) {
			return 0;
		}
		break;
	case WM_POWERBROADCAST:
		return BROADCAST_QUERY_DENY;
	case MM_MCINOTIFY:
		OnMCINotify(p_wParam, p_lParam);
		return 0;
	}

	return DefWindowProcA(p_hwnd, p_msg, p_wParam, p_lParam);
}

// FUNCTION: LEGORACERS2 0x4c33b0
int OnGetMinMaxInfo(HWND p_hwnd, MINMAXINFO* p_info)
{
	p_info->ptMinTrackSize.x = gpDisplayChars->m_Width;
	p_info->ptMinTrackSize.y = gpDisplayChars->m_Height;
	p_info->ptMaxTrackSize.x = gpDisplayChars->m_Width;
	p_info->ptMaxTrackSize.y = gpDisplayChars->m_Height;
	return 0;
}

// FUNCTION: LEGORACERS2 0x4c33f0
void OnMCINotify(WPARAM p_wParam, LPARAM p_lParam)
{
	int status;

	switch (p_wParam) {
	case MCI_NOTIFY_SUCCESSFUL:
		cSoundInterface::GetSoundSystem(1)->CdPlayTrack(-1);
		break;
	case MCI_NOTIFY_SUPERSEDED:
		status = 2;
		break;
	case MCI_NOTIFY_ABORTED:
		status = 4;
		break;
	case MCI_NOTIFY_FAILURE:
		status = 8;
		break;
	}
}
