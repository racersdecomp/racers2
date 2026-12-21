#include "Engine/Core/Debug Handling.h"

#include "Engine/Core/maths.h"

#include "Engine/Core/File Support.h"
#include "Engine/Windows/Platform Support.h"
#include "Game Code/Load World.h"

#include <stdarg.h>
#include <stdio.h>
#include <string.h>

// 0x4ab280 / 0x4ab290: compiler-generated dynamic initialiser (a float global at 0x58b134 set to
// pi + pi, from a header shared by many units).

// LIBRARY: LEGORACERS2 0x51a231
// _vsprintf

// GLOBAL: LEGORACERS2 0x58b138
int g_debugFileCleared;

// The debug log's file name: a 0x100-byte buffer in .data, not a pooled literal (the original has 0xfc zero bytes
// after "DBUG", D14).
// GLOBAL: LEGORACERS2 0x549cb4
char gDebugFilename[0x100] = "DBUG";

// FUNCTION: LEGORACERS2 0x4ab2a0
void Fatal(const char* p_format, ...)
{
	char buffer[256];
	va_list args;

	va_start(args, p_format);
	vsprintf(buffer, p_format, args);

	if (strlen(buffer) > 256) {
		Fatal("TempString too small in Fatal()");
	}

	WriteErrorMessage(buffer, 1);
	ShowErrorBox(buffer);
	BreakIntoDebugger();
}

// FUNCTION: LEGORACERS2 0x4ab310
void WriteErrorMessage(const char* p_message, int p_fatal)
{
	if (cFile::UserFunc_GetFileSysMode() != tFileSysModeCD) {
		InitialiseErrorFile();
		cFile file(gDebugFilename, tFileAppend, NULL);
		file.Write(p_message, strlen(p_message));
		file.Write("\r\n", 2);
	}
}

// FUNCTION: LEGORACERS2 0x4ab370
void InitialiseErrorFile()
{
	// STAND-IN (op298): PS2 Debug Handling.cpp's InitialiseErrorFile owns a static Buffer$413 (dead-stripped there, no
	// size). The original's debug.obj .bss starts with 4000 unreferenced bytes before its 2 pi (0x58a194-0x58b134); a
	// codeless unit cannot hold them (engine.lib pulls none, probe op298). The PS2 Len$414 / init$415 have no room on PC.
	static char Buffer[4000];

	if (!g_debugFileCleared) {
		cFile file(gDebugFilename, tFileWrite, NULL);
		g_debugFileCleared = 1;
	}
}

// FUNCTION: LEGORACERS2 0x4ab3b0
void MyPrintf(const char* p_format, ...)
{
	char buffer[256];
	va_list args;

	va_start(args, p_format);
	vsprintf(buffer, p_format, args);

	if (strlen(buffer) > 256) {
		Fatal("TempString too small in MyPrintf()");
	}

	WriteErrorMessage(buffer, 0);
	cApplication::GetApp()->DisplayStringToWindow(buffer);
}
