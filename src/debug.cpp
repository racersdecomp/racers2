#include "debug.h"

#include "maths.h"

#include "file.h"
#include "platform.h"
#include "stubs.h"

#include <stdarg.h>
#include <stdio.h>
#include <string.h>

// 0x4ab280 / 0x4ab290: compiler-generated dynamic initialiser (a float global at 0x58b134 set to
// pi + pi, from a header shared by many units).

// LIBRARY: LEGORACERS2 0x51a231
// _vsprintf

// GLOBAL: LEGORACERS2 0x58b138
int g_debugFileCleared;

// FUNCTION: LEGORACERS2 0x4ab2a0
void FUN_004ab2a0(const char* p_format, ...)
{
	char buffer[256];
	va_list args;

	va_start(args, p_format);
	vsprintf(buffer, p_format, args);

	if (strlen(buffer) > 256) {
		FUN_004ab2a0("TempString too small in Fatal()");
	}

	FUN_004ab310(buffer, 1);
	FUN_004e7b50(buffer);
	FUN_004e7b80();
}

// FUNCTION: LEGORACERS2 0x4ab310
void FUN_004ab310(const char* p_message, int p_fatal)
{
	if (FUN_0049ada0() != 3) {
		FUN_004ab370();
		cFile file("DBUG", 3, NULL);
		file.Write(p_message, strlen(p_message));
		file.Write("\r\n", 2);
	}
}

// FUNCTION: LEGORACERS2 0x4ab370
void FUN_004ab370()
{
	if (!g_debugFileCleared) {
		cFile file("DBUG", 1, NULL);
		g_debugFileCleared = 1;
	}
}

// FUNCTION: LEGORACERS2 0x4ab3b0
void FUN_004ab3b0(const char* p_format, ...)
{
	char buffer[256];
	va_list args;

	va_start(args, p_format);
	vsprintf(buffer, p_format, args);

	if (strlen(buffer) > 256) {
		FUN_004ab2a0("TempString too small in MyPrintf()");
	}

	FUN_004ab310(buffer, 0);
	FUN_0049a760()->VTable0x88(buffer);
}
