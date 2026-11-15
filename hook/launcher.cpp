// lr2launch: start LEGO Racers 2 with lr2hook.dll loaded before the exe's entry point.
//
//   lr2launch [--dll <path>] [--nodll] [--timeout <seconds>] <game exe> [game args...]
//
// The game is created suspended. A new 32-bit process's main thread starts in ntdll with the exe
// entry point in EAX; after the loader has run every imported DLL's initialiser, it calls that
// address. We point EAX at a 20-byte stub in the child that calls LoadLibraryA(dll) and then
// jumps to the real entry point, so the hooks are in place before mainCRTStartup and therefore
// before the game's static initialisers. The exe on disk is never modified.
//
// --timeout N: wait N seconds; if the game is still running, kill it and report that it was
// alive (smoke test). Without it the launcher waits for the game and returns its exit code.
// The working directory is the exe's directory. No network code, no files written except the
// DLL's log (lr2hook.log next to the DLL unless LR2HOOK_LOG is set).

#include <windows.h>
#include <stdio.h>
#include <string.h>

// Prints the game's top-level windows (title, class, visible), so a smoke test can tell a
// running game from one stuck on an error box.
static BOOL CALLBACK PrintWindow(HWND p_wnd, LPARAM p_pid)
{
	DWORD pid = 0;
	GetWindowThreadProcessId(p_wnd, &pid);
	if (pid == (DWORD) p_pid) {
		char title[256], cls[128];
		GetWindowTextA(p_wnd, title, sizeof(title));
		GetClassNameA(p_wnd, cls, sizeof(cls));
		RECT r;
		GetWindowRect(p_wnd, &r);
		printf("lr2launch:   window \"%s\" class %s %s %ldx%ld\n", title, cls,
			IsWindowVisible(p_wnd) ? "visible" : "hidden", r.right - r.left, r.bottom - r.top);
	}
	return TRUE;
}

static void Usage()
{
	printf("usage: lr2launch [--dll <path>] [--nodll] [--timeout <seconds>] <game exe> [args...]\n");
}

int main(int argc, char** argv)
{
	char dll[MAX_PATH];
	GetModuleFileNameA(0, dll, MAX_PATH);
	char* slash = strrchr(dll, '\\');
	strcpy(slash ? slash + 1 : dll, "lr2hook.dll");
	bool noDll = false;
	int timeout = -1;
	int i = 1;
	for (; i < argc && argv[i][0] == '-' && argv[i][1] == '-'; i++) {
		if (!strcmp(argv[i], "--dll") && i + 1 < argc)
			GetFullPathNameA(argv[++i], MAX_PATH, dll, 0);
		else if (!strcmp(argv[i], "--nodll"))
			noDll = true;
		else if (!strcmp(argv[i], "--timeout") && i + 1 < argc)
			timeout = atoi(argv[++i]);
		else {
			Usage();
			return 2;
		}
	}
	if (i >= argc) {
		Usage();
		return 2;
	}
	char exe[MAX_PATH];
	GetFullPathNameA(argv[i], MAX_PATH, exe, 0);
	char dir[MAX_PATH];
	strcpy(dir, exe);
	slash = strrchr(dir, '\\');
	if (slash)
		*slash = 0;
	char cmd[4096];
	sprintf(cmd, "\"%s\"", exe);
	for (i++; i < argc; i++) {
		strcat(cmd, " ");
		strcat(cmd, argv[i]);
	}
	if (!noDll && GetFileAttributesA(dll) == (DWORD) -1) {
		printf("lr2launch: %s not found\n", dll);
		return 2;
	}

	STARTUPINFOA si;
	PROCESS_INFORMATION pi;
	memset(&si, 0, sizeof(si));
	si.cb = sizeof(si);
	if (!CreateProcessA(exe, cmd, 0, 0, FALSE, CREATE_SUSPENDED, 0, dir, &si, &pi)) {
		printf("lr2launch: CreateProcess(%s) failed, error %lu\n", exe, GetLastError());
		return 2;
	}
	printf("lr2launch: started pid %lu: %s\n", pi.dwProcessId, cmd);

	if (!noDll) {
		CONTEXT ctx;
		ctx.ContextFlags = CONTEXT_FULL;
		if (!GetThreadContext(pi.hThread, &ctx)) {
			printf("lr2launch: GetThreadContext failed, error %lu\n", GetLastError());
			TerminateProcess(pi.hProcess, 1);
			return 2;
		}
		DWORD entry = ctx.Eax;
		// kernel32 is mapped at the same address in every 32-bit process of this boot session.
		DWORD loadLib = (DWORD) GetProcAddress(GetModuleHandleA("kernel32.dll"), "LoadLibraryA");
		BYTE* remote = (BYTE*) VirtualAllocEx(pi.hProcess, 0, 4096, MEM_COMMIT | MEM_RESERVE, PAGE_EXECUTE_READWRITE);
		BYTE buf[4096];
		memset(buf, 0, sizeof(buf));
		DWORD pathAt = (DWORD) remote + 64;
		strcpy((char*) buf + 64, dll);
		BYTE* s = buf;
		*s++ = 0x68; *(DWORD*) s = pathAt; s += 4;   // push dll path
		*s++ = 0xb8; *(DWORD*) s = loadLib; s += 4;  // mov eax, LoadLibraryA
		*s++ = 0xff; *s++ = 0xd0;                     // call eax
		*s++ = 0x85; *s++ = 0xc0;                     // test eax, eax
		*s++ = 0x75; *s++ = 0x01;                     // jnz +1
		*s++ = 0xcc;                                  // int3: the DLL did not load
		*s++ = 0x68; *(DWORD*) s = entry; s += 4;     // push entry
		*s++ = 0xc3;                                  // ret
		DWORD w;
		if (!remote || !WriteProcessMemory(pi.hProcess, remote, buf, sizeof(buf), &w)) {
			printf("lr2launch: could not write the loader stub, error %lu\n", GetLastError());
			TerminateProcess(pi.hProcess, 1);
			return 2;
		}
		FlushInstructionCache(pi.hProcess, remote, sizeof(buf));
		ctx.Eax = (DWORD) remote;
		if (!SetThreadContext(pi.hThread, &ctx)) {
			printf("lr2launch: SetThreadContext failed, error %lu\n", GetLastError());
			TerminateProcess(pi.hProcess, 1);
			return 2;
		}
		printf("lr2launch: entry 0x%08lx, stub at 0x%08lx loads %s\n", entry, (DWORD) remote, dll);
	}
	ResumeThread(pi.hThread);

	DWORD wait = WaitForSingleObject(pi.hProcess, timeout < 0 ? INFINITE : (DWORD) timeout * 1000);
	DWORD code = 0;
	if (wait == WAIT_TIMEOUT) {
		printf("lr2launch: still running after %d s; its windows:\n", timeout);
		EnumWindows(PrintWindow, (LPARAM) pi.dwProcessId);
		printf("lr2launch: terminating\n");
		TerminateProcess(pi.hProcess, 0xdead);
		WaitForSingleObject(pi.hProcess, 5000);
		CloseHandle(pi.hThread);
		CloseHandle(pi.hProcess);
		return 0;
	}
	GetExitCodeProcess(pi.hProcess, &code);
	printf("lr2launch: game exited with code 0x%08lx (%lu)\n", code, code);
	CloseHandle(pi.hThread);
	CloseHandle(pi.hProcess);
	return (int) code;
}
