// One compilation unit, 0x49a5f0 - 0x49ae00: the application object (cLegoRacer2Application) and its settings
// dialog. It starts with the maths.h 2 pi initialiser (0x49a5f0/0x49a600) and its .rdata (pi at
// 0x534984, then cLegoRacer2Application's and cApp's vtables, then the 0.901 at 0x534ac4) and .data (0x549780 -
// 0x549880) are contiguous. The next function, 0x49ae10, constructs an unrelated class (vtable
// 0x534ac8, strings from 0x549880 on). cLegoRacer2Application's slots 0, 1 and 33 (0x49b5d0, 0x49b780, 0x49b5a0)
// sit after that class's code and the others it does not define here (0x479030, 0x486a70,
// 0x493550) are further away, so they are left to the units they belong to.
#include "app.h"

#include "display.h"
#include "file.h"
#include "filecat.h"
#include "gamemanager.h"
#include "gmglobals.h"
#include "name.h"
#include <string.h>

#include "stubs.h"
#include "window.h"

// 0x49a5f0, 0x49a600: dynamic initialiser for maths.h's g_twoPi (compiler-generated).

// GLOBAL: LEGORACERS2 0x549780
int g_unk0x549780[2] = {BST_UNCHECKED, BST_CHECKED};

// GLOBAL: LEGORACERS2 0x549788
const char* g_unk0x549788 = g_unk0x53ef20;

// GLOBAL: LEGORACERS2 0x54978c
const char* g_unk0x54978c = "LR2.cfg";

// FUNCTION: LEGORACERS2 0x49a610
cLegoRacer2Application::cLegoRacer2Application()
{
	VTable0x00();
}

// SYNTHETIC: LEGORACERS2 0x49a6b0
// cApplication::`scalar deleting destructor'

// Out of line (not inline in app.h): the original keeps this `return 2` apart from the identical 0x4c8150
// (cSkeleton/cCar), so it is not a COMDAT and the linker does not fold it.
// FUNCTION: LEGORACERS2 0x49a730
int cApplication::VTable0x74()
{
	return 2;
}

// FUNCTION: LEGORACERS2 0x49a760
cApplication* GetApp()
{
	static cLegoRacer2Application GameApp;
	return &GameApp;
}

// 0x49a7a0: compiler-generated destructor thunk for GameApp, registered with atexit.

// FUNCTION: LEGORACERS2 0x49a7b0
int cLegoRacer2Application::VTable0x50()
{
	return 0x6d60;
}

// FUNCTION: LEGORACERS2 0x49a7c0
int cLegoRacer2Application::VTable0x64()
{
	return 1500;
}

// FUNCTION: LEGORACERS2 0x49a7d0
const char* cLegoRacer2Application::GetName()
{
	return "LEGO Racers 2";
}

// FUNCTION: LEGORACERS2 0x49a7e0
int cLegoRacer2Application::VTable0x4c()
{
	return 0x1900000;
}

// FUNCTION: LEGORACERS2 0x49a7f0
int cLegoRacer2Application::VTable0x3c()
{
	return 101;
}

BOOL CALLBACK FUN_0049a820(HWND p_hDlg, UINT p_msg, WPARAM p_wParam, LPARAM p_lParam);

// FUNCTION: LEGORACERS2 0x49a800
void cLegoRacer2Application::VTable0x90()
{
	DialogBoxParamA(g_unk0x67a4a0.m_hInstance, MAKEINTRESOURCE(102), NULL, FUN_0049a820, 0);
}

// Rendering options dialog (resource 102).
// FUNCTION: LEGORACERS2 0x49a820
BOOL CALLBACK FUN_0049a820(HWND p_hDlg, UINT p_msg, WPARAM p_wParam, LPARAM p_lParam)
{
	HKEY key;
	DWORD disposition;
	DWORD value;
	DWORD size;

	switch (p_msg) {
	case WM_INITDIALOG:
		RegCreateKeyExA(
			HKEY_LOCAL_MACHINE,
			"Software\\Attention To Detail\\Rendering Options",
			0,
			g_unk0x553888,
			0,
			KEY_ALL_ACCESS,
			NULL,
			&key,
			&disposition
		);

		size = sizeof(value);
		if (RegQueryValueExA(key, "Dithering", NULL, NULL, (LPBYTE) &value, &size) == ERROR_SUCCESS) {
			gpDisplayChars->m_dithering = value;
		}
		if (RegQueryValueExA(key, "AntiAliasing", NULL, NULL, (LPBYTE) &value, &size) == ERROR_SUCCESS) {
			gpDisplayChars->m_antiAliasing = value;
		}
		if (RegQueryValueExA(key, "WriteOnlyVBs", NULL, NULL, (LPBYTE) &value, &size) == ERROR_SUCCESS) {
			gpDisplayChars->m_writeOnlyVBs = value;
		}
		if (RegQueryValueExA(key, "LargeVBs", NULL, NULL, (LPBYTE) &value, &size) == ERROR_SUCCESS) {
			gpDisplayChars->m_largeVBs = value;
		}
		if (RegQueryValueExA(key, "HardwareTransformAndLighting", NULL, NULL, (LPBYTE) &value, &size) == ERROR_SUCCESS) {
			gpDisplayChars->m_hardwareTnL = value;
		}
		if (RegQueryValueExA(key, "NVidia", NULL, NULL, (LPBYTE) &value, &size) == ERROR_SUCCESS) {
			gpDisplayChars->m_nvidia = value;
		}
		if (RegQueryValueExA(key, "VSync", NULL, NULL, (LPBYTE) &value, &size) == ERROR_SUCCESS) {
			gpDisplayChars->m_vsync = value;
		}
		if (RegQueryValueExA(key, "TripleBuffer", NULL, NULL, (LPBYTE) &value, &size) == ERROR_SUCCESS) {
			gpDisplayChars->m_tripleBuffer = value;
		}

		SendDlgItemMessageA(p_hDlg, 1000, BM_SETCHECK, g_unk0x549780[gpDisplayChars->m_dithering], 0);
		SendDlgItemMessageA(p_hDlg, 1001, BM_SETCHECK, g_unk0x549780[gpDisplayChars->m_antiAliasing], 0);
		SendDlgItemMessageA(p_hDlg, 1002, BM_SETCHECK, g_unk0x549780[gpDisplayChars->m_writeOnlyVBs], 0);
		SendDlgItemMessageA(p_hDlg, 1003, BM_SETCHECK, g_unk0x549780[gpDisplayChars->m_largeVBs], 0);
		SendDlgItemMessageA(p_hDlg, 1004, BM_SETCHECK, g_unk0x549780[gpDisplayChars->m_hardwareTnL], 0);
		SendDlgItemMessageA(p_hDlg, 1005, BM_SETCHECK, g_unk0x549780[gpDisplayChars->m_nvidia], 0);
		SendDlgItemMessageA(p_hDlg, 1006, BM_SETCHECK, g_unk0x549780[gpDisplayChars->m_vsync], 0);
		SendDlgItemMessageA(p_hDlg, 1007, BM_SETCHECK, g_unk0x549780[gpDisplayChars->m_tripleBuffer], 0);

		RegCloseKey(key);
		break;

	case WM_COMMAND:
		if (LOWORD(p_wParam) == IDOK) {
			RegCreateKeyExA(
				HKEY_LOCAL_MACHINE,
				"Software\\Attention To Detail\\Rendering Options",
				0,
				g_unk0x553888,
				0,
				KEY_ALL_ACCESS,
				NULL,
				&key,
				&disposition
			);

			gpDisplayChars->m_dithering = SendDlgItemMessageA(p_hDlg, 1000, BM_GETCHECK, 0, 0) == BST_CHECKED;
			gpDisplayChars->m_antiAliasing = SendDlgItemMessageA(p_hDlg, 1001, BM_GETCHECK, 0, 0) == BST_CHECKED;
			gpDisplayChars->m_writeOnlyVBs = SendDlgItemMessageA(p_hDlg, 1002, BM_GETCHECK, 0, 0) == BST_CHECKED;
			gpDisplayChars->m_largeVBs = SendDlgItemMessageA(p_hDlg, 1003, BM_GETCHECK, 0, 0) == BST_CHECKED;
			gpDisplayChars->m_hardwareTnL = SendDlgItemMessageA(p_hDlg, 1004, BM_GETCHECK, 0, 0) == BST_CHECKED;
			gpDisplayChars->m_nvidia = SendDlgItemMessageA(p_hDlg, 1005, BM_GETCHECK, 0, 0) == BST_CHECKED;
			gpDisplayChars->m_vsync = SendDlgItemMessageA(p_hDlg, 1006, BM_GETCHECK, 0, 0) == BST_CHECKED;
			gpDisplayChars->m_tripleBuffer = SendDlgItemMessageA(p_hDlg, 1007, BM_GETCHECK, 0, 0) == BST_CHECKED;

			value = gpDisplayChars->m_dithering;
			RegSetValueExA(key, "Dithering", 0, REG_DWORD, (const BYTE*) &value, sizeof(value));
			value = gpDisplayChars->m_antiAliasing;
			RegSetValueExA(key, "AntiAliasing", 0, REG_DWORD, (const BYTE*) &value, sizeof(value));
			value = gpDisplayChars->m_writeOnlyVBs;
			RegSetValueExA(key, "WriteOnlyVBs", 0, REG_DWORD, (const BYTE*) &value, sizeof(value));
			value = gpDisplayChars->m_largeVBs;
			RegSetValueExA(key, "LargeVBs", 0, REG_DWORD, (const BYTE*) &value, sizeof(value));
			value = gpDisplayChars->m_hardwareTnL;
			RegSetValueExA(key, "HardwareTransformAndLighting", 0, REG_DWORD, (const BYTE*) &value, sizeof(value));
			value = gpDisplayChars->m_nvidia;
			RegSetValueExA(key, "NVidia", 0, REG_DWORD, (const BYTE*) &value, sizeof(value));
			value = gpDisplayChars->m_vsync;
			RegSetValueExA(key, "VSync", 0, REG_DWORD, (const BYTE*) &value, sizeof(value));
			value = gpDisplayChars->m_tripleBuffer;
			RegSetValueExA(key, "TripleBuffer", 0, REG_DWORD, (const BYTE*) &value, sizeof(value));

			RegCloseKey(key);
			EndDialog(p_hDlg, IDOK);
			return TRUE;
		}

		if (LOWORD(p_wParam) == IDCANCEL) {
			EndDialog(p_hDlg, IDCANCEL);
			return TRUE;
		}
		break;

	default:
		return FALSE;
	}

	return TRUE;
}

// FUNCTION: LEGORACERS2 0x49ada0
int UserFunc_GetFileSysMode()
{
	return 3;
}

// FUNCTION: LEGORACERS2 0x49adb0
float cLegoRacer2Application::VTable0x0c()
{
	return 0.901f;
}

// Font used by the profiler's screen output (0x4e71c0 and others).
// FUNCTION: LEGORACERS2 0x49adc0
void TimeBar_UserFunc_SetParams(float* p_size, int* p_unk, sFileName* p_name)
{
	*p_unk = 0;
	*p_size = 66.666664f;
	*p_name = sFileName("game data\\fonts\\print_font.tga");
}

// FUNCTION: LEGORACERS2 0x49b5a0
void cLegoRacer2Application::SetDisplayMode(const sDisplayMode* p_mode, int p_save)
{
	m_mode = *p_mode;

	if (p_save) {
		VTable0x04();
	}
}

// The record that is written to LR2.cfg (a function-local static in the original).
struct sAppSettingsRecord {
	sAppSettingsRecord()
	{
		m_mode.m_width = 640;
		m_mode.m_height = 480;
		m_mode.m_bpp = 32;
	}
	~sAppSettingsRecord() {}

	int m_magic;
	sDisplayMode m_mode;
};

// A display mode built in one expression (the original assigns a temporary: the constants pass through
// registers and the temporary's own stores are forwarded away).
struct sModeInit : sDisplayMode {
	sModeInit(int p_width, int p_height, int p_bpp)
	{
		m_width = p_width;
		m_height = p_height;
		m_bpp = p_bpp;
	}
};

// Loads the display mode from <user directory>\<g_unk0x549788>\LR2.cfg: a 16-byte record (magic,
// width, height, bits per pixel). Defaults to 640x480x16 when the file is missing or invalid.
// FUNCTION: LEGORACERS2 0x49b5d0
void cLegoRacer2Application::VTable0x00()
{
	m_mode = sModeInit(640, 480, 16);

	cFileCat::GetFileCat()->FUN_004a2d80(1, 1);

	sFileName path;
	g_unk0x5543f8.FUN_0040a7d0(path.m_name, 0);
	strcat(path.m_name, "\\");
	strcat(path.m_name, g_unk0x549788);
	strcat(path.m_name, "\\");
	strcat(path.m_name, g_unk0x54978c);

	if (cFile::FileExists(path.m_name)) {
		cFile file(path.m_name, 0, 0);

		int size = file.FUN_004a22c0();
		if (size == 0x10) {
			sAppSettingsRecord record;
			file.FUN_004a2290(&record, size, 1);
			file.Size();

			if (record.m_magic == 0xc0f1c0f1) {
				m_mode = record.m_mode;
			}
		}
	}

	cFileCat::GetFileCat()->FUN_004a2d80(1, 0);
}

// Saves the display mode to LR2.cfg (creating the directory first).
// FUNCTION: LEGORACERS2 0x49b780
void cLegoRacer2Application::VTable0x04()
{
	cFileCat::GetFileCat()->FUN_004a2d80(1, 1);

	sFileName path;
	g_unk0x5543f8.FUN_0040a7d0(path.m_name, 0);
	strcat(path.m_name, "\\");
	strcat(path.m_name, g_unk0x549788);
	CreateDirectoryA(path.m_name, NULL);
	strcat(path.m_name, "\\");
	strcat(path.m_name, g_unk0x54978c);

	static sAppSettingsRecord s_record;
	s_record.m_magic = 0xc0f1c0f1;
	s_record.m_mode = m_mode;

	cFile file(path.m_name, 1, 0);
	file.Write(&s_record, 0x10);
	file.Size();

	cFileCat::GetFileCat()->FUN_004a2d80(1, 0);
}
