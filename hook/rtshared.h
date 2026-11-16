// Shared state between lr2hook.dll (in the game process) and lr2launch.exe.
// The DLL creates a named file mapping "Local\lr2hook_<game pid>" holding this struct; the launcher
// opens it while the game runs and keeps its handle, so the counters, crash records and debug
// messages can still be read after the game died or was killed. Win32 only, no CRT.
#ifndef RTSHARED_H
#define RTSHARED_H

#include <windows.h>

#define RT_MAGIC 0x31545232 // "2RT1"
#define RT_MAX_HOOKS 8192
#define RT_MAX_CRASH 8
#define RT_STACK 48
#define RT_MAX_MSG 64
#define RT_MSG_LEN 160

struct sRtCrash {
	DWORD code;        // exception code
	DWORD eip;
	DWORD info0, info1; // ExceptionInformation[0..1] (AV: 0 read / 1 write / 8 DEP, address)
	DWORD eax, ebx, ecx, edx, esi, edi, ebp, esp, eflags;
	DWORD thread;
	DWORD unhandled;   // 1 once the top-level filter saw it (the process is terminated with `code`)
	DWORD nstack;
	DWORD stack[RT_STACK]; // stack words that point into the game's or the DLL's .text (candidates
	                       // for return addresses; tools/rt.py keeps those preceded by a call)
};

struct sRtHook {
	DWORD orig;  // original function address (hooked: jmp to a counting trampoline)
	DWORD hits;  // calls that entered through the original address (game code, vtables, pointers)
};

struct sRtShared {
	DWORD magic;
	DWORD dllBase;
	DWORD stage;      // 1 = DLL attached, 2 = patched, 3 = game entry reached (first tick), 9 = detach
	DWORD nHooks;
	DWORD nCrash;     // exceptions recorded (first RT_MAX_CRASH kept, then the latest overwrites the last)
	DWORD nMsg;       // debug messages seen (ring of RT_MAX_MSG)
	DWORD nMsgBox;    // MessageBoxA calls intercepted (auto-answered)
	DWORD exitCode;   // set by ExitProcess interception if seen
	char lastMsgBox[RT_MSG_LEN];
	sRtCrash crash[RT_MAX_CRASH];
	char msg[RT_MAX_MSG][RT_MSG_LEN];
	sRtHook hooks[RT_MAX_HOOKS];
	// (perfA) appended: presented frames (Present tap; counted when any Present-driven option is on) and the
	// frame-count stop of fixed-step runs (LR2HOOK_STOPFRAME): the DLL sets `stopped` at that frame and the
	// launcher ends the run there as it would at its wall-clock timeout.
	DWORD frames;
	DWORD stopFrame;
	DWORD stopped;
};

#endif
