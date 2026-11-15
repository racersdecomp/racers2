// lr2hook.dll runtime: applies the patch table produced by tools/hook_gen.py.
// Design notes: the comments below, launcher.cpp, tools/hook_gen.py and notes/hook_harness.md.
//
// Order of events (HookEntry is the linker /ENTRY):
//   1. The launcher starts the game suspended and makes its main thread call LoadLibraryA(lr2hook.dll)
//      before the exe entry point, i.e. before the game's CRT and static initialisers run.
//   2. HookEntry(PROCESS_ATTACH) runs the DLL's own CRT start-up (_DllMainCRTStartup): our heap,
//      our TLS, and our C++ static initialisers. Nothing is patched yet, so those initialisers only
//      touch the DLL's own copies of globals (which become dead once redirected).
//   3. Patch: global/vtable references are rewritten, CRT/stub/library/denied bodies in the DLL get
//      `jmp original`, enabled game functions get `jmp trampoline` (the trampoline counts the call
//      in shared memory and jumps to ours).
//   From step 3 on this file must not call the C runtime: its functions are now jumps into the
//   game's CRT, which is not initialised until the game's entry point runs. Only Win32 is used.
//   4. PROCESS_DETACH does not run the DLL's CRT shutdown (its free() is the game's by then).
//
// Runtime instrumentation (read by lr2launch through the shared mapping, see rtshared.h):
//   - hit counters per hooked function (calls entering through the original address);
//   - a vectored exception handler recording every error-class exception (EIP, registers, stack
//     words pointing into code), and a top-level filter that marks the fatal one and terminates the
//     process with the exception code (no WER dialog, no game crash handler);
//   - MessageBoxA (game and DLL imports) is answered automatically and logged, so a fatal error
//     never blocks a timed run;
//   - the game's debug-file writer 0x4ab310 (used by both Fatal and the debug printf) is replaced by
//     a tap that logs the message (the DBUG file is not written).

#include <windows.h>
#include <stdlib.h>

#include "rtshared.h"

extern "C" BOOL WINAPI _DllMainCRTStartup(HANDLE p_inst, DWORD p_reason, LPVOID p_reserved);
typedef void(__cdecl* PVFV)(void);
extern "C" PVFV __xc_a[], __xc_z[]; // the CRT's C++ initialiser table (crt0init)

extern "C" BOOL WINAPI DllMain(HINSTANCE, DWORD, LPVOID)
{
	return TRUE;
}

namespace {

HANDLE g_log = INVALID_HANDLE_VALUE;
char* g_base = 0;
sRtShared* g_rt = 0;
DWORD g_gameTextLo, g_gameTextHi, g_dllTextLo, g_dllTextHi;
CRITICAL_SECTION g_logLock;

void Log(const char* p_fmt, ...)
{
	char buf[1024];
	va_list ap;
	va_start(ap, p_fmt);
	int n = wvsprintfA(buf, p_fmt, ap);
	va_end(ap);
	if (n < 0)
		return;
	buf[n++] = '\r';
	buf[n++] = '\n';
	DWORD w;
	if (g_log != INVALID_HANDLE_VALUE) {
		EnterCriticalSection(&g_logLock);
		WriteFile(g_log, buf, n, &w, 0);
		LeaveCriticalSection(&g_logLock);
	}
}

// --- small string helpers (no CRT) ---
bool IsSpace(char c) { return c == ' ' || c == '\t' || c == '\r'; }

const char* SkipSpace(const char* p)
{
	while (IsSpace(*p))
		p++;
	return p;
}

// Reads one whitespace-delimited token into p_out (NUL-terminated, truncated to p_max-1).
const char* Token(const char* p, char* p_out, int p_max)
{
	p = SkipSpace(p);
	int n = 0;
	while (*p && *p != '\n' && !IsSpace(*p)) {
		if (n < p_max - 1)
			p_out[n++] = *p;
		p++;
	}
	p_out[n] = 0;
	return p;
}

bool ParseHex(const char* p, DWORD* p_out)
{
	if (p[0] == '0' && (p[1] == 'x' || p[1] == 'X'))
		p += 2;
	DWORD v = 0;
	if (!*p)
		return false;
	for (; *p; p++) {
		char c = *p;
		int d;
		if (c >= '0' && c <= '9') d = c - '0';
		else if (c >= 'a' && c <= 'f') d = c - 'a' + 10;
		else if (c >= 'A' && c <= 'F') d = c - 'A' + 10;
		else return false;
		v = (v << 4) | d;
	}
	*p_out = v;
	return true;
}

bool StrEqI(const char* a, const char* b)
{
	for (;; a++, b++) {
		char x = *a, y = *b;
		if (x >= 'A' && x <= 'Z') x += 32;
		if (y >= 'A' && y <= 'Z') y += 32;
		if (x != y)
			return false;
		if (!x)
			return true;
	}
}

const char* NextLine(const char* p)
{
	while (*p && *p != '\n')
		p++;
	return *p ? p + 1 : p;
}

// Whole file into a NUL-terminated buffer (VirtualAlloc, never freed: tiny and process-lifetime).
char* ReadWholeFile(const char* p_path)
{
	HANDLE h = CreateFileA(p_path, GENERIC_READ, FILE_SHARE_READ, 0, OPEN_EXISTING, 0, 0);
	if (h == INVALID_HANDLE_VALUE)
		return 0;
	DWORD size = GetFileSize(h, 0);
	char* buf = (char*) VirtualAlloc(0, size + 1, MEM_COMMIT, PAGE_READWRITE);
	DWORD got = 0;
	if (buf)
		ReadFile(h, buf, size, &got, 0);
	CloseHandle(h);
	if (buf)
		buf[got] = 0;
	return buf;
}

// Path of a file next to the DLL, unless the environment variable overrides it.
void ConfigPath(const char* p_env, const char* p_file, char* p_out)
{
	if (GetEnvironmentVariableA(p_env, p_out, MAX_PATH) > 0)
		return;
	GetModuleFileNameA((HMODULE) g_base, p_out, MAX_PATH);
	char* slash = p_out;
	for (char* q = p_out; *q; q++)
		if (*q == '\\' || *q == '/')
			slash = q + 1;
	lstrcpyA(slash, p_file);
}

// --- allow/deny list ---
// Lines: `default allow|deny`, then `allow|deny <0xaddr | unit.cpp | all>`; the last matching
// line wins. `#` starts a comment.
const char* g_list = 0;

bool Enabled(DWORD p_orig, const char* p_unit)
{
	bool on = false;
	if (!g_list)
		return false;
	char verb[16], arg[MAX_PATH];
	for (const char* p = g_list; *p; p = NextLine(p)) {
		const char* q = Token(p, verb, sizeof(verb));
		if (verb[0] == '#' || !verb[0])
			continue;
		Token(q, arg, sizeof(arg));
		bool allow;
		if (StrEqI(verb, "allow")) allow = true;
		else if (StrEqI(verb, "deny")) allow = false;
		else if (StrEqI(verb, "default")) { on = StrEqI(arg, "allow"); continue; }
		else continue;
		DWORD a;
		if (StrEqI(arg, "all") || (ParseHex(arg, &a) && a == p_orig) || StrEqI(arg, p_unit))
			on = allow;
	}
	return on;
}

// --- patching ---
bool WriteBytes(void* p_at, const void* p_src, int p_len)
{
	DWORD old;
	if (!VirtualProtect(p_at, p_len, PAGE_EXECUTE_READWRITE, &old))
		return false;
	for (int i = 0; i < p_len; i++)
		((BYTE*) p_at)[i] = ((const BYTE*) p_src)[i];
	VirtualProtect(p_at, p_len, old, &old);
	FlushInstructionCache(GetCurrentProcess(), p_at, p_len);
	return true;
}

void PutJmp(BYTE* p_at, DWORD p_from, DWORD p_to)
{
	DWORD rel = p_to - (p_from + 5);
	p_at[0] = 0xe9;
	p_at[1] = (BYTE) rel;
	p_at[2] = (BYTE) (rel >> 8);
	p_at[3] = (BYTE) (rel >> 16);
	p_at[4] = (BYTE) (rel >> 24);
}

bool WriteJmp(DWORD p_from, DWORD p_to)
{
	BYTE j[5];
	PutJmp(j, p_from, p_to);
	return WriteBytes((void*) p_from, j, 5);
}

// Counting trampolines: 32 bytes each. Flags are not live at a function entry under any of the
// calling conventions used, so the inc is safe.
//   MakeTrampoline:     inc dword [hits]; jmp ours            (the game's entry jumps here)
//   MakeCopyTrampoline: inc dword [hits]; <our first N bytes>; jmp ours+N
//                       (our own entry jumps here, so our code's direct calls are counted too;
//                       N comes from the table: whole, position-independent instructions)
#define TRAMP_SIZE 32
BYTE* g_tramp = 0;

DWORD MakeCopyTrampoline(int p_slot, DWORD p_ours, DWORD p_len)
{
	BYTE* t = g_tramp + p_slot * TRAMP_SIZE;
	DWORD hits = (DWORD) &g_rt->hooks[p_slot].hits;
	t[0] = 0xff;
	t[1] = 0x05;
	*(DWORD*) (t + 2) = hits;
	DWORD fix = p_len >> 8; // (offset of a rel32 call/jmp field in the prologue) + 1, 0 = none (hook_gen)
	p_len &= 0xff;
	for (DWORD i = 0; i < p_len; i++)
		t[6 + i] = ((BYTE*) p_ours)[i];
	if (fix) // the copy runs at t + 6: keep the call/jmp target
		*(DWORD*) (t + 6 + fix - 1) += p_ours - (DWORD) (t + 6);
	PutJmp(t + 6 + p_len, (DWORD) (t + 6 + p_len), p_ours + p_len);
	return (DWORD) t;
}

DWORD MakeTrampoline(int p_slot, DWORD p_ours)
{
	BYTE* t = g_tramp + p_slot * TRAMP_SIZE;
	DWORD hits = (DWORD) &g_rt->hooks[p_slot].hits;
	t[0] = 0xff;
	t[1] = 0x05;
	*(DWORD*) (t + 2) = hits;
	PutJmp(t + 6, (DWORD) (t + 6), p_ours);
	return (DWORD) t;
}

// --- shared state ---
void CreateShared()
{
	char name[64];
	wsprintfA(name, "Local\\lr2hook_%lu", GetCurrentProcessId());
	HANDLE h = CreateFileMappingA(INVALID_HANDLE_VALUE, 0, PAGE_READWRITE, 0, sizeof(sRtShared), name);
	if (h)
		g_rt = (sRtShared*) MapViewOfFile(h, FILE_MAP_ALL_ACCESS, 0, 0, sizeof(sRtShared));
	if (!g_rt) // still count, just not visible to the launcher
		g_rt = (sRtShared*) VirtualAlloc(0, sizeof(sRtShared), MEM_COMMIT, PAGE_READWRITE);
	g_rt->magic = RT_MAGIC;
	g_rt->dllBase = (DWORD) g_base;
	g_rt->stage = 1;
}

void TextRange(char* p_image, DWORD* p_lo, DWORD* p_hi)
{
	IMAGE_NT_HEADERS* nt = (IMAGE_NT_HEADERS*) (p_image + ((IMAGE_DOS_HEADER*) p_image)->e_lfanew);
	IMAGE_SECTION_HEADER* s = IMAGE_FIRST_SECTION(nt);
	*p_lo = *p_hi = 0;
	for (int i = 0; i < nt->FileHeader.NumberOfSections; i++, s++) {
		if (s->Characteristics & IMAGE_SCN_MEM_EXECUTE) {
			DWORD lo = (DWORD) p_image + s->VirtualAddress, hi = lo + s->Misc.VirtualSize;
			if (!*p_lo || lo < *p_lo) *p_lo = lo;
			if (hi > *p_hi) *p_hi = hi;
		}
	}
}

// --- exceptions ---
bool IsErrorCode(DWORD p_code)
{
	if (p_code == 0xe06d7363) // C++ throw
		return false;
	return (p_code & 0xf0000000) == 0xc0000000 || p_code == EXCEPTION_BREAKPOINT;
}

bool InCode(DWORD p_v)
{
	return (p_v >= g_gameTextLo && p_v < g_gameTextHi) || (p_v >= g_dllTextLo && p_v < g_dllTextHi);
}

DWORD StackBase()
{
	DWORD v;
	__asm {
		mov eax, fs:[4]
		mov v, eax
	}
	return v;
}

sRtCrash* Record(EXCEPTION_POINTERS* p_ep)
{
	DWORD n = InterlockedIncrement((LONG*) &g_rt->nCrash) - 1;
	sRtCrash* c = &g_rt->crash[n < RT_MAX_CRASH ? n : RT_MAX_CRASH - 1];
	EXCEPTION_RECORD* er = p_ep->ExceptionRecord;
	CONTEXT* cx = p_ep->ContextRecord;
	c->code = er->ExceptionCode;
	c->eip = cx->Eip;
	c->info0 = er->NumberParameters > 0 ? (DWORD) er->ExceptionInformation[0] : 0;
	c->info1 = er->NumberParameters > 1 ? (DWORD) er->ExceptionInformation[1] : 0;
	c->eax = cx->Eax; c->ebx = cx->Ebx; c->ecx = cx->Ecx; c->edx = cx->Edx;
	c->esi = cx->Esi; c->edi = cx->Edi; c->ebp = cx->Ebp; c->esp = cx->Esp; c->eflags = cx->EFlags;
	c->thread = GetCurrentThreadId();
	c->unhandled = 0;
	c->nstack = 0;
	if (c->code != EXCEPTION_STACK_OVERFLOW) {
		DWORD* p = (DWORD*) cx->Esp;
		DWORD* end = (DWORD*) StackBase();
		for (int i = 0; p < end && i < 4096 && c->nstack < RT_STACK; p++, i++) {
			if (InCode(*p))
				c->stack[c->nstack++] = *p;
		}
	}
	Log("EXC   %08x at eip %08x info %x %08x thread %lu (exception #%lu)", c->code, c->eip, c->info0, c->info1,
		c->thread, n + 1);
	return c;
}

LONG CALLBACK Veh(EXCEPTION_POINTERS* p_ep)
{
	if (g_rt && IsErrorCode(p_ep->ExceptionRecord->ExceptionCode))
		Record(p_ep);
	return EXCEPTION_CONTINUE_SEARCH;
}

LONG WINAPI TopFilter(EXCEPTION_POINTERS* p_ep)
{
	if (g_rt) {
		sRtCrash* c = 0;
		DWORD n = g_rt->nCrash;
		if (n) {
			c = &g_rt->crash[n <= RT_MAX_CRASH ? n - 1 : RT_MAX_CRASH - 1];
			if (c->code != p_ep->ExceptionRecord->ExceptionCode || c->eip != p_ep->ContextRecord->Eip)
				c = 0;
		}
		if (!c)
			c = Record(p_ep);
		c->unhandled = 1;
	}
	Log("CRASH unhandled %08x at eip %08x: terminating", p_ep->ExceptionRecord->ExceptionCode,
		p_ep->ContextRecord->Eip);
	if (g_log != INVALID_HANDLE_VALUE)
		FlushFileBuffers(g_log);
	TerminateProcess(GetCurrentProcess(), p_ep->ExceptionRecord->ExceptionCode);
	return EXCEPTION_EXECUTE_HANDLER;
}

// --- import taps ---
LPTOP_LEVEL_EXCEPTION_FILTER WINAPI TapSetUnhandledExceptionFilter(LPTOP_LEVEL_EXCEPTION_FILTER p_filter)
{
	Log("TAP   SetUnhandledExceptionFilter(%08x) ignored (lr2hook keeps its own)", (DWORD) p_filter);
	return 0;
}

int WINAPI TapMessageBoxA(HWND, LPCSTR p_text, LPCSTR p_caption, UINT p_type)
{
	int r;
	bool def2 = (p_type & 0xf00) == MB_DEFBUTTON2;
	switch (p_type & 0xf) {
	case MB_OKCANCEL: r = def2 ? IDCANCEL : IDOK; break;
	case MB_ABORTRETRYIGNORE: r = IDABORT; break;
	case MB_YESNOCANCEL: case MB_YESNO: r = def2 ? IDNO : IDYES; break;
	case MB_RETRYCANCEL: r = IDCANCEL; break;
	default: r = IDOK; break;
	}
	if (g_rt) {
		g_rt->nMsgBox++;
		lstrcpynA(g_rt->lastMsgBox, p_text ? p_text : "", RT_MSG_LEN);
	}
	Log("MSGBOX \"%s\": \"%s\" type %x -> answered %d", p_caption ? p_caption : "", p_text ? p_text : "", p_type, r);
	if (g_log != INVALID_HANDLE_VALUE)
		FlushFileBuffers(g_log);
	return r;
}

// The game's two named (session-wide) mutexes get a per-process name under the harness, so several test
// instances (and a user's own game) never share them:
// - "Saracen II": WinMain's single-instance check (CreateMutexA + ERROR_ALREADY_EXISTS);
// - "ATDControlInterfacePollMutex": the controller poll lock (created by 0x4b9500, try-locked with
//   OpenMutexA by 0x4f4bb0). Shared between instances, one instance's lock made another's main-thread
//   first poll skip constructing s_timer, and its poll thread then divided by the half-built timer's 0
//   ticks-per-second (0xc0000094 in 0x4b2c40) - the "timer race" seen only with parallel launches.
const char* PerProcessName(const char* p_name, char* p_buf)
{
	if (p_name && (StrEqI(p_name, "Saracen II") || StrEqI(p_name, "ATDControlInterfacePollMutex"))) {
		wsprintfA(p_buf, "%s lr2hook %lu", p_name, GetCurrentProcessId());
		return p_buf;
	}
	return p_name;
}

HANDLE WINAPI TapOpenMutexA(DWORD p_access, BOOL p_inherit, LPCSTR p_name)
{
	char name[128];
	typedef HANDLE(WINAPI * tOpenMutexA)(DWORD, BOOL, LPCSTR);
	static tOpenMutexA real = 0;
	if (!real)
		real = (tOpenMutexA) GetProcAddress(GetModuleHandleA("kernel32.dll"), "OpenMutexA");
	return real(p_access, p_inherit, PerProcessName(p_name, name));
}

HANDLE WINAPI TapCreateMutexA(LPSECURITY_ATTRIBUTES p_sa, BOOL p_owner, LPCSTR p_name)
{
	char name[128];
	p_name = PerProcessName(p_name, name);
	typedef HANDLE(WINAPI * tCreateMutexA)(LPSECURITY_ATTRIBUTES, BOOL, LPCSTR);
	static tCreateMutexA real = 0; // not through our own (patched) import slot
	if (!real)
		real = (tCreateMutexA) GetProcAddress(GetModuleHandleA("kernel32.dll"), "CreateMutexA");
	return real(p_sa, p_owner, p_name);
}

// --- scripted input: LR2HOOK_KEYS="3:ESC,6.5:ENTER,8:DOWN:500" (seconds since the DLL loaded : key [: hold ms,
// default 250]). Each key is reported held during its window to GetAsyncKeyState (with the "pressed since the
// last call" bit on the first query) and to keyboard IDirectInputDevice8::GetDeviceState (DIK code). A failed
// GetDeviceState (a background window has no foreground DirectInput access) is turned into success with the
// scripted keys only, so background test instances can be driven.
struct sKey {
	DWORD at, until;
	BYTE vk, dik;
	BYTE reported;
	BYTE mask; // 1 = GetAsyncKeyState, 2 = DirectInput (key name suffix /A or /D; default both)
	char name[12];
};
sKey g_keys[64];
int g_nKeys = 0;
DWORD g_t0 = 0;

struct sKeyName {
	const char* name;
	BYTE vk, dik;
};
const sKeyName c_keyNames[] = {
	{"ESC", 0x1b, 0x01}, {"ENTER", 0x0d, 0x1c}, {"SPACE", 0x20, 0x39}, {"UP", 0x26, 0xc8}, {"DOWN", 0x28, 0xd0},
	{"LEFT", 0x25, 0xcb}, {"RIGHT", 0x27, 0xcd}, {"TAB", 0x09, 0x0f}, {"BACK", 0x08, 0x0e}, {"Y", 'Y', 0x15},
	{"N", 'N', 0x31}, {"F1", 0x70, 0x3b}, {"CTRL", 0x11, 0x1d}, {"SHIFT", 0x10, 0x2a}, {"ALT", 0x12, 0x38},
};

// "12.5" -> 12500
DWORD ParseMs(const char* p)
{
	DWORD v = 0, frac = 0, scale = 1000;
	for (; *p >= '0' && *p <= '9'; p++)
		v = v * 10 + (*p - '0');
	if (*p == '.') {
		for (p++; *p >= '0' && *p <= '9' && scale > 1; p++) {
			scale /= 10;
			frac += (*p - '0') * scale;
		}
	}
	return v * 1000 + frac;
}

void ParseKeys()
{
	char buf[1024];
	if (!GetEnvironmentVariableA("LR2HOOK_KEYS", buf, sizeof(buf)))
		return;
	char* p = buf;
	while (*p && g_nKeys < 64) {
		char item[64];
		int n = 0;
		while (*p && *p != ',' && n < 63)
			item[n++] = *p++;
		item[n] = 0;
		if (*p == ',')
			p++;
		char* f[3] = {item, 0, 0};
		int nf = 1;
		for (char* q = item; *q && nf < 3; q++)
			if (*q == ':') {
				*q = 0;
				f[nf++] = q + 1;
			}
		if (nf < 2)
			continue;
		BYTE mask = 3;
		for (char* sl = f[1]; *sl; sl++)
			if (*sl == '/') {
				mask = (sl[1] == 'A' || sl[1] == 'a') ? 1 : (sl[1] == 'D' || sl[1] == 'd') ? 2 : 3;
				*sl = 0;
				break;
			}
		const sKeyName* k = 0;
		for (int i = 0; i < (int) (sizeof(c_keyNames) / sizeof(c_keyNames[0])); i++)
			if (StrEqI(f[1], c_keyNames[i].name))
				k = &c_keyNames[i];
		DWORD raw = 0;
		if (!k && !(f[1][0] == '0' && (f[1][1] == 'x' || f[1][1] == 'X') && ParseHex(f[1], &raw) && raw < 256)) {
			Log("KEYS  unknown key \"%s\" ignored", f[1]);
			continue;
		}
		sKey* e = &g_keys[g_nKeys++];
		e->at = ParseMs(f[0]);
		e->until = e->at + (nf > 2 ? ParseMs(f[2]) / 1000 : 250);
		e->vk = k ? k->vk : 0;          // raw "0xNN" = a DirectInput DIK code (keyboard device only)
		e->dik = k ? k->dik : (BYTE) raw;
		e->reported = 0;
		e->mask = mask;
		lstrcpynA(e->name, k ? k->name : f[1], sizeof(e->name));
	}
	Log("KEYS  %d scripted key presses", g_nKeys);
}

// Key clock. LR2HOOK_KEYCLOCK=active: key times count "active" time = the sum over presented frames of
// min(frame time, 50 ms), so loading screens (few, long frames) and a slow machine (8 parallel instances)
// stretch the script instead of making keys land on the wrong screen. Default: game time since the DLL loaded.
bool g_activeClock = false;
DWORD g_activeMs = 0, g_lastFrameMs = 0;

extern DWORD g_fixedStep; // the clock section below

void ActiveFrame()
{
	if (g_fixedStep) { // rt4: exactly one step per frame (no dependence on clock reads)
		static DWORD s_us = 0;
		s_us += g_fixedStep < 50000 ? g_fixedStep : 50000;
		g_activeMs += s_us / 1000;
		s_us %= 1000;
		return;
	}
	DWORD now = GetTickCount();
	if (g_lastFrameMs) {
		DWORD dt = now - g_lastFrameMs;
		g_activeMs += dt < 50 ? dt : 50;
	}
	g_lastFrameMs = now;
}

DWORD KeyClockMs()
{
	return g_activeClock ? g_activeMs : GetTickCount() - g_t0;
}

// Is the key down now (by VK when p_vk, else by DIK)? Logs each press once.
bool ScriptedDown(int p_vk, int p_dik, bool* p_first)
{
	DWORD now = KeyClockMs();
	for (int i = 0; i < g_nKeys; i++) {
		sKey* e = &g_keys[i];
		if (now < e->at || now >= e->until)
			continue;
		if ((p_vk >= 0 && e->vk == p_vk && (e->mask & 1)) || (p_dik >= 0 && e->dik == p_dik && (e->mask & 2))) {
			if (!(e->reported & 3)) {
				Log("KEY   %s down at %lu ms", e->name, now);
				if (g_rt) {
					DWORD m = InterlockedIncrement((LONG*) &g_rt->nMsg) - 1;
					wsprintfA(g_rt->msg[m % RT_MAX_MSG], "key %s at %lu ms", e->name, now);
				}
			}
			int bit = p_vk >= 0 ? 1 : 2;
			if (p_first)
				*p_first = !(e->reported & bit);
			e->reported |= bit;
			return true;
		}
	}
	return false;
}

SHORT WINAPI TapGetAsyncKeyState(int p_vk)
{
	typedef SHORT(WINAPI * tGAKS)(int);
	static tGAKS real = 0;
	if (!real)
		real = (tGAKS) GetProcAddress(GetModuleHandleA("user32.dll"), "GetAsyncKeyState");
	bool first = false;
	if (g_nKeys && ScriptedDown(p_vk, -1, &first))
		return (SHORT) (0x8000 | (first ? 1 : 0));
	return g_nKeys ? 0 : real(p_vk); // scripted runs ignore the real keyboard (the user's typing)
}

typedef HRESULT(STDMETHODCALLTYPE* tGetDeviceState)(void*, DWORD, LPVOID);
tGetDeviceState g_realGetDeviceState = 0;

extern DWORD g_fixedStep; // the clock section below

HRESULT STDMETHODCALLTYPE TapGetDeviceState(void* p_this, DWORD p_size, LPVOID p_data)
{
	HRESULT hr = g_realGetDeviceState(p_this, p_size, p_data);
	static int s_logged = 0;
	if (s_logged < 4) {
		s_logged++;
		Log("KEYS  GetDeviceState(%08x, size %lu) -> %08x", (DWORD) p_this, p_size, hr);
	}
	if (!g_nKeys)
		return hr;
	BYTE* keys = (BYTE*) p_data;
	if (p_size != 256) {
		// rt4, fixed step: other devices (the mouse, 16 bytes) report no input and success, focused or not: the
		// user's mouse must not reach a deterministic run, and focus must not change the game's code path
		if (!g_fixedStep)
			return hr;
		for (DWORD i = 0; i < p_size; i++)
			keys[i] = 0;
		return 0;
	}
	// a background window has no device access: scripted keys only (a focused window adds the real keys, except
	// with a fixed step: deterministic runs see the script only)
	if (hr || g_fixedStep)
		for (int i = 0; i < 256; i++)
			keys[i] = 0;
	for (int k = 0; k < g_nKeys; k++)
		if (ScriptedDown(-1, g_keys[k].dik, 0))
			keys[g_keys[k].dik] = 0x80;
	return 0; // DI_OK even when the background window has no device access
}

typedef HRESULT(STDMETHODCALLTYPE* tCreateDevice)(void*, REFGUID, void**, void*);
tCreateDevice g_realCreateDevice = 0;

bool PatchVtableSlot(void* p_obj, int p_slot, void* p_new, void** p_old)
{
	void** vtbl = *(void***) p_obj;
	if (vtbl[p_slot] == p_new)
		return true;
	if (p_old && !*p_old)
		*p_old = vtbl[p_slot];
	return WriteBytes(&vtbl[p_slot], &p_new, 4);
}

HRESULT STDMETHODCALLTYPE TapCreateDevice(void* p_this, REFGUID p_guid, void** p_device, void* p_outer)
{
	HRESULT hr = g_realCreateDevice(p_this, p_guid, p_device, p_outer);
	if (hr == 0 && p_device && *p_device) // IDirectInputDevice8A slot 9 = GetDeviceState
		PatchVtableSlot(*p_device, 9, (void*) TapGetDeviceState, (void**) &g_realGetDeviceState);
	Log("KEYS  CreateDevice(guid %08x) -> %08x device %08x", ((const DWORD*) &p_guid)[0], hr,
		p_device ? (DWORD) *p_device : 0);
	return hr;
}

HRESULT WINAPI TapDirectInput8Create(HINSTANCE p_inst, DWORD p_version, REFIID p_iid, LPVOID* p_out, LPUNKNOWN p_outer)
{
	typedef HRESULT(WINAPI * tDI8C)(HINSTANCE, DWORD, REFIID, LPVOID*, LPUNKNOWN);
	tDI8C real = (tDI8C) GetProcAddress(LoadLibraryA("dinput8.dll"), "DirectInput8Create");
	HRESULT hr = real(p_inst, p_version, p_iid, p_out, p_outer);
	if (hr == 0 && p_out && *p_out) // IDirectInput8A slot 3 = CreateDevice
		PatchVtableSlot(*p_out, 3, (void*) TapCreateDevice, (void**) &g_realCreateDevice);
	Log("KEYS  DirectInput8Create tapped (keyboard state scripted)");
	return hr;
}

// --- screenshots: LR2HOOK_SHOTS="5,12.5,30" (seconds since the DLL loaded) or "every:N" (every N seconds),
// LR2HOOK_SHOTDIR = output directory (default: next to the log). IDirect3DDevice8::Present is tapped and the
// back buffer is copied to shot-<ms>.bmp (24-bit) just before the real Present. The device is created with
// D3DPRESENTFLAG_LOCKABLE_BACKBUFFER so the back buffer can be locked. Raw vtable slots, no D3D headers:
// IDirect3D8 15 CreateDevice; IDirect3DDevice8 14 Reset, 15 Present, 16 GetBackBuffer;
// IDirect3DSurface8 2 Release, 8 GetDesc, 9 LockRect, 10 UnlockRect.
DWORD g_shotAt[64];
int g_nShots = 0, g_nextShot = 0;
DWORD g_shotEvery = 0, g_shotLast = 0;
char g_shotDir[MAX_PATH];

void ParseShots()
{
	char buf[512];
	if (!GetEnvironmentVariableA("LR2HOOK_SHOTS", buf, sizeof(buf)))
		return;
	if (!GetEnvironmentVariableA("LR2HOOK_SHOTDIR", g_shotDir, sizeof(g_shotDir)))
		lstrcpyA(g_shotDir, ".");
	if (buf[0] == 'e') { // every:N
		const char* p = buf;
		while (*p && *p != ':')
			p++;
		if (*p == ':')
			g_shotEvery = ParseMs(p + 1);
		if (g_shotEvery < 200)
			g_shotEvery = 200;
	}
	else {
		const char* p = buf;
		while (*p && g_nShots < 64) {
			g_shotAt[g_nShots++] = ParseMs(p);
			while (*p && *p != ',')
				p++;
			if (*p == ',')
				p++;
		}
	}
	Log("SHOTS %d times, every %lu ms, dir %s", g_nShots, g_shotEvery, g_shotDir);
}

bool ShotDue(DWORD p_now)
{
	if (g_shotEvery)
		return p_now >= g_shotLast + g_shotEvery;
	return g_nextShot < g_nShots && p_now >= g_shotAt[g_nextShot];
}

typedef HRESULT(STDMETHODCALLTYPE* tSurfGetDesc)(void*, void*);
typedef HRESULT(STDMETHODCALLTYPE* tSurfLock)(void*, void*, const RECT*, DWORD);
typedef HRESULT(STDMETHODCALLTYPE* tSurfUnlock)(void*);
typedef ULONG(STDMETHODCALLTYPE* tRelease)(void*);
typedef HRESULT(STDMETHODCALLTYPE* tGetBackBuffer)(void*, UINT, DWORD, void**);

void SaveBackBuffer(void* p_device, DWORD p_now)
{
	void* surf = 0;
	void** dv = *(void***) p_device;
	HRESULT hr = ((tGetBackBuffer) dv[16])(p_device, 0, 0, &surf);
	if (hr || !surf) {
		Log("SHOT  GetBackBuffer failed %08x", hr);
		return;
	}
	void** sv = *(void***) surf;
	DWORD desc[8]; // D3DSURFACE_DESC (D3D8): Format, Type, Usage, Pool, Size, MultiSampleType, Width, Height
	struct {
		INT pitch;
		BYTE* bits;
	} lr;
	hr = ((tSurfGetDesc) sv[8])(surf, desc);
	DWORD fmt = desc[0], w = desc[6], h = desc[7];
	if (!hr)
		hr = ((tSurfLock) sv[9])(surf, &lr, 0, 0x10 /* D3DLOCK_READONLY */);
	if (hr) {
		Log("SHOT  LockRect failed %08x (format %lu %lux%lu)", hr, fmt, w, h);
		((tRelease) sv[2])(surf);
		return;
	}
	DWORD stride = (w * 3 + 3) & ~3;
	BYTE* img = (BYTE*) VirtualAlloc(0, stride * h + 54, MEM_COMMIT, PAGE_READWRITE);
	if (img) {
		BYTE* px = img + 54;
		for (DWORD y = 0; y < h; y++) {
			BYTE* src = lr.bits + lr.pitch * y;
			BYTE* dst = px + stride * (h - 1 - y); // bottom-up
			for (DWORD x = 0; x < w; x++) {
				BYTE r, g, b;
				if (fmt == 21 || fmt == 22) { // A8R8G8B8 / X8R8G8B8
					b = src[x * 4], g = src[x * 4 + 1], r = src[x * 4 + 2];
				}
				else if (fmt == 20) { // R8G8B8
					b = src[x * 3], g = src[x * 3 + 1], r = src[x * 3 + 2];
				}
				else if (fmt == 23) { // R5G6B5
					WORD v = ((WORD*) src)[x];
					r = (BYTE) ((v >> 11) << 3), g = (BYTE) (((v >> 5) & 0x3f) << 2), b = (BYTE) ((v & 0x1f) << 3);
				}
				else { // X1R5G5B5 / A1R5G5B5 and anything else 16-bit
					WORD v = ((WORD*) src)[x];
					r = (BYTE) (((v >> 10) & 0x1f) << 3), g = (BYTE) (((v >> 5) & 0x1f) << 3), b = (BYTE) ((v & 0x1f) << 3);
				}
				dst[x * 3] = b, dst[x * 3 + 1] = g, dst[x * 3 + 2] = r;
			}
		}
		DWORD size = stride * h + 54;
		BYTE* hd = img;
		hd[0] = 'B', hd[1] = 'M';
		*(DWORD*) (hd + 2) = size;
		*(DWORD*) (hd + 10) = 54;
		*(DWORD*) (hd + 14) = 40;
		*(LONG*) (hd + 18) = w;
		*(LONG*) (hd + 22) = h;
		*(WORD*) (hd + 26) = 1;
		*(WORD*) (hd + 28) = 24;
		char path[MAX_PATH + 32];
		wsprintfA(path, "%s\\shot-%06lu.bmp", g_shotDir, p_now);
		HANDLE f = CreateFileA(path, GENERIC_WRITE, 0, 0, CREATE_ALWAYS, 0, 0);
		DWORD wr = 0;
		if (f != INVALID_HANDLE_VALUE) {
			WriteFile(f, img, size, &wr, 0);
			CloseHandle(f);
		}
		Log("SHOT  %s (%lux%lu format %lu) %s", path, w, h, fmt, wr == size ? "ok" : "WRITE FAILED");
		if (g_rt) {
			DWORD m = InterlockedIncrement((LONG*) &g_rt->nMsg) - 1;
			wsprintfA(g_rt->msg[m % RT_MAX_MSG], "shot at %lu ms (active %lu)", p_now, g_activeMs);
		}
		VirtualFree(img, 0, MEM_RELEASE);
	}
	((tSurfUnlock) sv[10])(surf);
	((tRelease) sv[2])(surf);
}

// --- state trace (rt4): LR2HOOK_TRACE=<spec file>, LR2HOOK_TRACEOUT=<output file>, LR2HOOK_TRACE_EVERY=N (frames,
// default 1). Spec: one item per line "<name> <expr> [count]"; expr as the launcher's --probe: "A" = address A,
// "A>OFF>OFF2" = dword at A, + OFF, dword there, + OFF2 ...; count dwords are read at the final address.
// Every N presented frames (Present tap, main thread, between two game frames) one line is appended:
// "<frame> <key clock ms> <hex dword>..." ("?" = unreadable). tools/rt.py statediff decodes and compares them.
struct sTraceItem {
	DWORD base;
	DWORD offs[8];
	int nOffs;
	int count;
};
sTraceItem g_trace[96];
int g_nTrace = 0, g_traceDwords = 0;
DWORD g_traceEvery = 1, g_frame = 0;
HANDLE g_traceOut = INVALID_HANDLE_VALUE;

// Committed, readable memory (VirtualQuery: no exception, so the vectored handler records nothing).
bool Readable(DWORD p_addr, DWORD p_len)
{
	static DWORD s_lo = 0, s_hi = 0; // last readable region (cache)
	if (p_addr >= s_lo && p_addr + p_len <= s_hi && p_addr + p_len >= p_addr)
		return true;
	MEMORY_BASIC_INFORMATION mbi;
	if (p_addr < 0x10000 || !VirtualQuery((void*) p_addr, &mbi, sizeof(mbi)) || mbi.State != MEM_COMMIT)
		return false;
	if ((mbi.Protect & (PAGE_NOACCESS | PAGE_GUARD)) || !mbi.Protect)
		return false;
	DWORD lo = (DWORD) mbi.BaseAddress, hi = lo + mbi.RegionSize;
	if (p_addr + p_len > hi)
		return false;
	s_lo = lo;
	s_hi = hi;
	return true;
}

DWORD ParseMs(const char* p);

void ParseTrace()
{
	char path[MAX_PATH], out[MAX_PATH], buf[16];
	if (!GetEnvironmentVariableA("LR2HOOK_TRACE", path, sizeof(path)) ||
		!GetEnvironmentVariableA("LR2HOOK_TRACEOUT", out, sizeof(out)))
		return;
	if (GetEnvironmentVariableA("LR2HOOK_TRACE_EVERY", buf, sizeof(buf)))
		g_traceEvery = ParseMs(buf) / 1000;
	if (!g_traceEvery)
		g_traceEvery = 1;
	const char* p = ReadWholeFile(path);
	for (; p && *p && g_nTrace < 96; p = NextLine(p)) {
		char name[64], expr[160], cnt[16];
		const char* q = Token(p, name, sizeof(name));
		if (!name[0] || name[0] == '#')
			continue;
		q = Token(q, expr, sizeof(expr));
		Token(q, cnt, sizeof(cnt));
		sTraceItem* t = &g_trace[g_nTrace];
		t->nOffs = 0;
		t->count = cnt[0] ? (int) (ParseMs(cnt) / 1000) : 1;
		if (t->count < 1 || t->count > 64)
			t->count = 1;
		char* e = expr;
		char* gt = e;
		while (*gt && *gt != '>')
			gt++;
		char c = *gt;
		*gt = 0;
		if (!ParseHex(e, &t->base))
			continue;
		while (c == '>' && t->nOffs < 8) {
			e = gt + 1;
			for (gt = e; *gt && *gt != '>'; gt++)
				;
			c = *gt;
			*gt = 0;
			if (!ParseHex(e, &t->offs[t->nOffs++]))
				break;
		}
		g_traceDwords += t->count;
		g_nTrace++;
	}
	g_traceOut = CreateFileA(out, GENERIC_WRITE, FILE_SHARE_READ, 0, CREATE_ALWAYS, 0, 0);
	Log("TRACE %d items (%d dwords) every %lu frames -> %s", g_nTrace, g_traceDwords, g_traceEvery, out);
}

DWORD KeyClockMs();

void TraceFrame()
{
	g_frame++;
	if (g_traceOut == INVALID_HANDLE_VALUE || g_frame % g_traceEvery)
		return;
	static char line[96 * 64 * 9 + 64];
	char* o = line + wsprintfA(line, "%lu %lu", g_frame, KeyClockMs());
	for (int i = 0; i < g_nTrace; i++) {
		sTraceItem* t = &g_trace[i];
		DWORD a = t->base;
		bool ok = true;
		for (int k = 0; k < t->nOffs; k++) {
			if (!Readable(a, 4)) {
				ok = false;
				break;
			}
			a = *(DWORD*) a + t->offs[k];
		}
		for (int j = 0; j < t->count; j++) {
			if (ok && Readable(a + j * 4, 4))
				o += wsprintfA(o, " %lx", *(DWORD*) (a + j * 4));
			else {
				*o++ = ' ';
				*o++ = '?';
			}
		}
	}
	*o++ = '\n';
	DWORD w;
	WriteFile(g_traceOut, line, (DWORD) (o - line), &w, 0);
}

typedef HRESULT(STDMETHODCALLTYPE* tPresent)(void*, const RECT*, const RECT*, HWND, const void*);
tPresent g_realPresent = 0;

void ClockFrame();

HRESULT STDMETHODCALLTYPE TapPresent(void* p_this, const RECT* p_src, const RECT* p_dst, HWND p_wnd, const void* p_dirty)
{
	TraceFrame(); // rt4 state trace: before the clock moves, the state the game just presented
	ClockFrame();
	ActiveFrame();
	DWORD now = GetTickCount() - g_t0;
	if (ShotDue(now)) {
		g_shotLast = now;
		g_nextShot++;
		SaveBackBuffer(p_this, now);
	}
	return g_realPresent(p_this, p_src, p_dst, p_wnd, p_dirty);
}

typedef HRESULT(STDMETHODCALLTYPE* tReset)(void*, DWORD*);
tReset g_realReset = 0;

HRESULT STDMETHODCALLTYPE TapReset(void* p_this, DWORD* p_pp)
{
	if (p_pp && p_pp[4] == 0) // MultiSampleType none: a lockable back buffer is allowed
		p_pp[10] |= 1;        // Flags |= D3DPRESENTFLAG_LOCKABLE_BACKBUFFER
	return g_realReset(p_this, p_pp);
}

typedef HRESULT(STDMETHODCALLTYPE* tD3DCreateDevice)(void*, UINT, DWORD, HWND, DWORD, DWORD*, void**);
tD3DCreateDevice g_realD3DCreateDevice = 0;

bool PatchVtableSlot(void* p_obj, int p_slot, void* p_new, void** p_old);

HRESULT STDMETHODCALLTYPE TapD3DCreateDevice(void* p_this, UINT p_adapter, DWORD p_type, HWND p_wnd, DWORD p_flags,
	DWORD* p_pp, void** p_device)
{
	if (p_pp && p_pp[4] == 0)
		p_pp[10] |= 1;
	HRESULT hr = g_realD3DCreateDevice(p_this, p_adapter, p_type, p_wnd, p_flags, p_pp, p_device);
	if (hr == 0 && p_device && *p_device) {
		PatchVtableSlot(*p_device, 15, (void*) TapPresent, (void**) &g_realPresent);
		PatchVtableSlot(*p_device, 14, (void*) TapReset, (void**) &g_realReset);
	}
	Log("SHOTS CreateDevice -> %08x (back buffer %lux%lu format %lu, flags %lx)", hr, p_pp ? p_pp[0] : 0,
		p_pp ? p_pp[1] : 0, p_pp ? p_pp[2] : 0, p_pp ? p_pp[10] : 0);
	return hr;
}

void* WINAPI TapDirect3DCreate8(UINT p_version)
{
	typedef void*(WINAPI * tD3DC8)(UINT);
	tD3DC8 real = (tD3DC8) GetProcAddress(LoadLibraryA("d3d8.dll"), "Direct3DCreate8");
	void* d3d = real(p_version);
	if (d3d)
		PatchVtableSlot(d3d, 15, (void*) TapD3DCreateDevice, (void**) &g_realD3DCreateDevice);
	Log("SHOTS Direct3DCreate8 tapped");
	return d3d;
}

// Replaces the game's CRT _amsg_exit (0x51a443): a CRT runtime error R60nn. The original then exits
// through a path that re-runs the C++ initialisers (seen as 3x hit counts and a factory-list overflow),
// so the harness logs the number and terminates cleanly with 0xE2000000 | nn.
void __cdecl TapAmsgExit(int p_rterr)
{
	Log("CRTERR runtime error R60%02d (_amsg_exit): terminating with %08x", p_rterr, 0xe2000000 | p_rterr);
	if (g_rt) {
		lstrcpynA(g_rt->lastMsgBox, "CRT runtime error (_amsg_exit)", RT_MSG_LEN);
		g_rt->exitCode = 0xe2000000 | p_rterr;
	}
	if (g_log != INVALID_HANDLE_VALUE)
		FlushFileBuffers(g_log);
	TerminateProcess(GetCurrentProcess(), 0xe2000000 | p_rterr);
}

// Replaces the game's 0x4ab310 (debug-file writer: message, fatal flag).
void __cdecl TapDebugWrite(const char* p_msg, int p_fatal)
{
	if (g_rt) {
		DWORD n = InterlockedIncrement((LONG*) &g_rt->nMsg) - 1;
		lstrcpynA(g_rt->msg[n % RT_MAX_MSG], p_msg ? p_msg : "", RT_MSG_LEN);
	}
	Log("%s %s", p_fatal ? "FATAL" : "DBG  ", p_msg ? p_msg : "");
	if (p_fatal && g_log != INVALID_HANDLE_VALUE)
		FlushFileBuffers(g_log);
}

// Points an IAT entry of p_image (import p_func from p_dll) at p_new. Returns the number patched.
int PatchIat(char* p_image, const char* p_dll, const char* p_func, void* p_new)
{
	IMAGE_NT_HEADERS* nt = (IMAGE_NT_HEADERS*) (p_image + ((IMAGE_DOS_HEADER*) p_image)->e_lfanew);
	IMAGE_DATA_DIRECTORY* dd = &nt->OptionalHeader.DataDirectory[IMAGE_DIRECTORY_ENTRY_IMPORT];
	if (!dd->VirtualAddress)
		return 0;
	int n = 0;
	for (IMAGE_IMPORT_DESCRIPTOR* d = (IMAGE_IMPORT_DESCRIPTOR*) (p_image + dd->VirtualAddress); d->Name; d++) {
		if (!StrEqI(p_image + d->Name, p_dll) || !d->OriginalFirstThunk)
			continue;
		IMAGE_THUNK_DATA* names = (IMAGE_THUNK_DATA*) (p_image + (DWORD) d->OriginalFirstThunk);
		IMAGE_THUNK_DATA* iat = (IMAGE_THUNK_DATA*) (p_image + d->FirstThunk);
		for (; names->u1.AddressOfData; names++, iat++) {
			if ((DWORD) names->u1.Ordinal & IMAGE_ORDINAL_FLAG)
				continue;
			IMAGE_IMPORT_BY_NAME* ibn = (IMAGE_IMPORT_BY_NAME*) (p_image + (DWORD) names->u1.AddressOfData);
			if (StrEqI((const char*) ibn->Name, p_func)) {
				DWORD v = (DWORD) p_new;
				if (WriteBytes(&iat->u1.Function, &v, 4))
					n++;
			}
		}
	}
	return n;
}

// --- game clock: LR2HOOK_SPEED=<x> (e.g. 8 or 0.5) runs the game's clocks x times faster than wall time;
// LR2HOOK_FIXEDSTEP=<us> makes them a deterministic fake clock instead: +<us> per presented frame, +1 us per read
// on the main thread (so busy-wait loops end), Sleep(n) on the main thread advances it by n ms (and sleeps 0).
// Tapped in the game's and our IATs: QueryPerformanceCounter, timeGetTime, GetTickCount, Sleep, timeSetEvent.
// Our own GetTickCount calls go through the tap too, so scripted key times and shot times are game time.
int g_speedMilli = 1000;   // speed x 1000
DWORD g_fixedStep = 0;     // us per frame, 0 = off
DWORD g_mainThread = 0;
LONGLONG g_qpcFreq = 1, g_qpcBase = 0, g_fakeUs = 0;
DWORD g_readsInFrame = 0;
DWORD g_clockReads = 0, g_busyReads = 0, g_sleeps = 0, g_sleepMs = 0; // fixed-step diagnostics (CLOCK log lines)
void RunSyncTimers();
extern bool g_syncTimersOn;
DWORD g_msBase = 0;

typedef BOOL(WINAPI* tQPC)(LARGE_INTEGER*);
typedef DWORD(WINAPI* tTicks)(void);
typedef void(WINAPI* tSleep)(DWORD);
typedef UINT(WINAPI* tTimeSetEvent)(UINT, UINT, LPTIMECALLBACK, DWORD, UINT);
tQPC g_realQpc = 0;
tTicks g_realTgt = 0, g_realGtc = 0;
tSleep g_realSleep = 0;
tTimeSetEvent g_realTse = 0;

// Fake microseconds since the clock taps went in.
LONGLONG ClockUs()
{
	if (g_fixedStep) {
		// main thread only: deterministic sequence. The first 4096 reads of a frame see the frame's time (so
		// the code may read the clock a different number of times without changing what it computes, rt4);
		// after that +1 us per read so busy-wait loops end.
		if (GetCurrentThreadId() == g_mainThread) {
			g_clockReads++;
			if (++g_readsInFrame > 4096) {
				g_busyReads++;
				return ++g_fakeUs;
			}
		}
		return g_fakeUs;
	}
	LARGE_INTEGER q;
	g_realQpc(&q);
	return (q.QuadPart - g_qpcBase) * 1000000 / g_qpcFreq * g_speedMilli / 1000;
}

BOOL WINAPI TapQpc(LARGE_INTEGER* p_out)
{
	p_out->QuadPart = g_qpcBase + ClockUs() * g_qpcFreq / 1000000;
	return TRUE;
}

DWORD WINAPI TapTimeGetTime()
{
	return g_msBase + (DWORD) (ClockUs() / 1000);
}

void WINAPI TapSleep(DWORD p_ms)
{
	if (g_fixedStep) {
		if (GetCurrentThreadId() == g_mainThread) {
			g_fakeUs += (LONGLONG) p_ms * 1000;
			g_sleeps++;
			g_sleepMs += p_ms;
			p_ms = 0;
			if (g_syncTimersOn)
				RunSyncTimers(); // a main-thread wait for the poll (start-up) must see it run
		}
	}
	else if (p_ms != INFINITE && p_ms)
		p_ms = (DWORD) ((LONGLONG) p_ms * 1000 / g_speedMilli);
	g_realSleep(p_ms);
}

// Fixed step (rt4): multimedia timers (the controller poll, FUN_004b95b0) do not get a thread of their own;
// their callbacks run on the main thread from the Present tap, once per period of fake time that elapsed.
// Input is then sampled at the same game frames on every run. LR2HOOK_SYNCTIMERS=0 keeps real timers.
struct sSyncTimer {
	LPTIMECALLBACK cb;
	DWORD user, periodUs, flags;
	LONGLONG next;
	bool live;
};
sSyncTimer g_syncTimers[8];
bool g_syncTimersOn = false;

UINT WINAPI TapTimeKillEvent(UINT p_id)
{
	if (p_id >= 0x7f000001 && p_id <= 0x7f000008) {
		g_syncTimers[p_id - 0x7f000001].live = false;
		return 0;
	}
	typedef UINT(WINAPI * tTke)(UINT);
	static tTke real = 0;
	if (!real)
		real = (tTke) GetProcAddress(LoadLibraryA("winmm.dll"), "timeKillEvent");
	return real(p_id);
}

void RunSyncTimers()
{
	static bool s_in = false; // a callback that sleeps must not re-enter
	if (s_in)
		return;
	s_in = true;
	for (int i = 0; i < 8; i++) {
		sSyncTimer* t = &g_syncTimers[i];
		for (int n = 0; t->live && g_fakeUs >= t->next && n < 16; n++) {
			t->next += t->periodUs;
			if (!(t->flags & TIME_PERIODIC))
				t->live = false;
			t->cb(0x7f000001 + i, 0, t->user, 0, 0);
		}
		if (t->live && g_fakeUs >= t->next) // more than 16 periods behind: drop them
			t->next = g_fakeUs + t->periodUs;
	}
	s_in = false;
}

UINT WINAPI TapTimeSetEvent(UINT p_delay, UINT p_res, LPTIMECALLBACK p_cb, DWORD p_user, UINT p_flags)
{
	if (g_syncTimersOn && !(p_flags & TIME_CALLBACK_EVENT_SET) && !(p_flags & TIME_CALLBACK_EVENT_PULSE)) {
		for (int i = 0; i < 8; i++)
			if (!g_syncTimers[i].live) {
				sSyncTimer* t = &g_syncTimers[i];
				t->cb = p_cb;
				t->user = p_user;
				t->periodUs = (p_delay ? p_delay : 1) * 1000;
				t->flags = p_flags;
				t->next = g_fakeUs + t->periodUs;
				t->live = true;
				Log("CLOCK timeSetEvent(%u ms, flags %x) runs on the main thread (sync timer %d)", p_delay, p_flags, i);
				return 0x7f000001 + i;
			}
	}
	if (!g_fixedStep && g_speedMilli > 1000) {
		p_delay = (UINT) ((LONGLONG) p_delay * 1000 / g_speedMilli);
		if (p_delay < 1)
			p_delay = 1;
	}
	return g_realTse(p_delay, p_res, p_cb, p_user, p_flags);
}

// Called once per presented frame (Present tap).
void ClockFrame()
{
	if (g_fixedStep) {
		g_fakeUs += g_fixedStep;
		g_readsInFrame = 0;
		static DWORD s_frames = 0;
		s_frames++;
		if (s_frames <= 64 || !(s_frames % 250))
			Log("CLOCK frame %lu fake %lu us, reads %lu (busy %lu), sleeps %lu (%lu ms)", s_frames, (DWORD) g_fakeUs,
				g_clockReads, g_busyReads, g_sleeps, g_sleepMs);
		if (g_syncTimersOn)
			RunSyncTimers();
	}
}

// "8" -> 8000, "0.5" -> 500
int ParseMilli(const char* p)
{
	return (int) ParseMs(p);
}

int InstallClock(char* p_game)
{
	char buf[32];
	if (GetEnvironmentVariableA("LR2HOOK_FIXEDSTEP", buf, sizeof(buf)))
		g_fixedStep = (DWORD) ParseMilli(buf) / 1000;
	if (GetEnvironmentVariableA("LR2HOOK_SPEED", buf, sizeof(buf)))
		g_speedMilli = ParseMilli(buf);
	if (g_speedMilli < 10)
		g_speedMilli = 10;
	if (!g_fixedStep && g_speedMilli == 1000)
		return 0;
	HMODULE k32 = GetModuleHandleA("kernel32.dll"), mm = LoadLibraryA("winmm.dll");
	g_realQpc = (tQPC) GetProcAddress(k32, "QueryPerformanceCounter");
	g_realGtc = (tTicks) GetProcAddress(k32, "GetTickCount");
	g_realSleep = (tSleep) GetProcAddress(k32, "Sleep");
	g_realTgt = (tTicks) GetProcAddress(mm, "timeGetTime");
	g_realTse = (tTimeSetEvent) GetProcAddress(mm, "timeSetEvent");
	LARGE_INTEGER f, q;
	QueryPerformanceFrequency(&f);
	g_realQpc(&q);
	g_qpcFreq = f.QuadPart ? f.QuadPart : 1;
	g_qpcBase = q.QuadPart;
	g_msBase = g_realTgt();
	if (g_fixedStep) { // rt4: the same absolute clock values on every run (time-seeded state)
		g_qpcBase = (LONGLONG) 1000 * g_qpcFreq;
		g_msBase = 1000000;
	}
	g_mainThread = GetCurrentThreadId();
	int n = 0;
	char* images[2] = {p_game, g_base};
	for (int i = 0; i < 2; i++) {
		n += PatchIat(images[i], "kernel32.dll", "QueryPerformanceCounter", (void*) TapQpc);
		n += PatchIat(images[i], "kernel32.dll", "GetTickCount", (void*) TapTimeGetTime);
		n += PatchIat(images[i], "kernel32.dll", "Sleep", (void*) TapSleep);
		n += PatchIat(images[i], "winmm.dll", "timeGetTime", (void*) TapTimeGetTime);
		n += PatchIat(images[i], "winmm.dll", "timeSetEvent", (void*) TapTimeSetEvent);
		n += PatchIat(images[i], "winmm.dll", "timeKillEvent", (void*) TapTimeKillEvent);
	}
	if (g_fixedStep && !(GetEnvironmentVariableA("LR2HOOK_SYNCTIMERS", buf, sizeof(buf)) && buf[0] == '0'))
		g_syncTimersOn = true;
	Log("CLOCK speed x%d/1000, fixed step %lu us per frame, %d import slots", g_speedMilli, g_fixedStep, n);
	return n;
}

// rt4: the game opens its streamed music / commentary files (wavstream.cpp, commentaryplayer.cpp) read-only with
// share mode 0, so a second game instance cannot open the same file: its stream open fails half-way, m_busy stays 1
// and the next stop (0x4f1bc0 `while (m_busy == 1) {}`) spins for ever, or the reopen crashes in 0x4f1c00. That made
// parallel runs hang or crash at random (it looked like nondeterminism). Read-only opens get FILE_SHARE_READ.
HANDLE WINAPI TapCreateFileA(LPCSTR p_name, DWORD p_access, DWORD p_share, LPSECURITY_ATTRIBUTES p_sa, DWORD p_disp,
	DWORD p_flags, HANDLE p_template)
{
	typedef HANDLE(WINAPI * tCFA)(LPCSTR, DWORD, DWORD, LPSECURITY_ATTRIBUTES, DWORD, DWORD, HANDLE);
	static tCFA real = 0;
	if (!real)
		real = (tCFA) GetProcAddress(GetModuleHandleA("kernel32.dll"), "CreateFileA");
	if (p_access == GENERIC_READ && p_disp == OPEN_EXISTING && !(p_share & FILE_SHARE_READ))
		p_share |= FILE_SHARE_READ;
	return real(p_name, p_access, p_share, p_sa, p_disp, p_flags, p_template);
}

typedef PVOID(WINAPI* tAddVeh)(ULONG, LONG(CALLBACK*)(EXCEPTION_POINTERS*));

void InstallTaps()
{
	char* game = (char*) 0x400000;
	int n = 0;
	n += PatchIat(game, "kernel32.dll", "SetUnhandledExceptionFilter", (void*) TapSetUnhandledExceptionFilter);
	n += PatchIat(g_base, "kernel32.dll", "SetUnhandledExceptionFilter", (void*) TapSetUnhandledExceptionFilter);
	n += PatchIat(game, "user32.dll", "MessageBoxA", (void*) TapMessageBoxA);
	n += PatchIat(game, "kernel32.dll", "CreateMutexA", (void*) TapCreateMutexA);
	n += PatchIat(g_base, "kernel32.dll", "CreateMutexA", (void*) TapCreateMutexA);
	n += PatchIat(game, "kernel32.dll", "OpenMutexA", (void*) TapOpenMutexA);
	n += PatchIat(game, "kernel32.dll", "CreateFileA", (void*) TapCreateFileA);
	n += PatchIat(g_base, "kernel32.dll", "CreateFileA", (void*) TapCreateFileA);
	n += PatchIat(g_base, "kernel32.dll", "OpenMutexA", (void*) TapOpenMutexA);
	n += InstallClock(game);
	g_t0 = GetTickCount(); // through the clock tap when one is installed: key and shot times are game time
	ParseKeys();
	if (g_nKeys) {
		n += PatchIat(game, "user32.dll", "GetAsyncKeyState", (void*) TapGetAsyncKeyState);
		n += PatchIat(g_base, "user32.dll", "GetAsyncKeyState", (void*) TapGetAsyncKeyState);
		n += PatchIat(game, "dinput8.dll", "DirectInput8Create", (void*) TapDirectInput8Create);
		n += PatchIat(g_base, "dinput8.dll", "DirectInput8Create", (void*) TapDirectInput8Create);
	}
	ParseShots();
	ParseTrace();
	char kc[16];
	g_activeClock = g_nKeys && GetEnvironmentVariableA("LR2HOOK_KEYCLOCK", kc, sizeof(kc)) && kc[0] == 'a';
	if (g_activeClock)
		Log("KEYS  key times are active time (frames, at most 50 ms each)");
	// the Present tap also drives the fixed-step and the active key clocks
	if (g_nShots || g_shotEvery || g_fixedStep || g_activeClock || g_traceOut != INVALID_HANDLE_VALUE) {
		n += PatchIat(game, "d3d8.dll", "Direct3DCreate8", (void*) TapDirect3DCreate8);
		n += PatchIat(g_base, "d3d8.dll", "Direct3DCreate8", (void*) TapDirect3DCreate8);
	}
	n += PatchIat(g_base, "user32.dll", "MessageBoxA", (void*) TapMessageBoxA);
	// AddVectoredExceptionHandler is XP+ and not in the VC6 headers.
	tAddVeh add = (tAddVeh) GetProcAddress(GetModuleHandleA("kernel32.dll"), "AddVectoredExceptionHandler");
	if (add)
		add(1, Veh);
	SetUnhandledExceptionFilter(TopFilter);
	Log("lr2hook: taps: %d import slots patched, vectored handler %s", n, add ? "installed" : "MISSING");
}

const DWORD DEBUG_WRITE = 0x4ab310;

// --- fast start: LR2HOOK_FASTSTART=1 makes the movie player 0x499500 (FUN_00499500(file, skippable), plays a
// movie through DirectShow and returns 1 when it ends) return 1 at once, at the original address and at our
// copy (our cGmMoviePlayer calls our copy directly). The intro movies then take no time at all.
const DWORD MOVIE_PLAY = 0x499500;
DWORD g_moviePlayOurs = 0;

int __cdecl TapMovieSkip(const char* p_file, int)
{
	Log("FAST  movie skipped: %s", p_file ? p_file : "?");
	return 1;
}

bool WriteJmp(DWORD p_from, DWORD p_to);

void InstallFastStart()
{
	char buf[8];
	if (!GetEnvironmentVariableA("LR2HOOK_FASTSTART", buf, sizeof(buf)) || buf[0] == '0')
		return;
	bool a = WriteJmp(MOVIE_PLAY, (DWORD) TapMovieSkip);
	bool b = g_moviePlayOurs && WriteJmp(g_moviePlayOurs, (DWORD) TapMovieSkip);
	Log("lr2hook: fast start: movie player skipped (original %s, ours %s)", a ? "ok" : "FAILED", b ? "ok" : "-");
}

// --- fake time-stamp counter (rt4). The game clock is cTimer (timer.cpp), which reads RDTSC directly
// (0x4b2b90 push a start mark, 0x4b2bc0 pop it and return the ticks since, 0x4b2c00 read the counter); only its
// calibration uses QueryPerformanceCounter. With LR2HOOK_FIXEDSTEP the three are replaced (at the original
// address and at our copy, our code calls its copies directly) by versions that read the fake clock as a
// 1 GHz counter, so the game's frame time is exactly the fixed step.
const DWORD TSC_PUSH = 0x4b2b90, TSC_POP = 0x4b2bc0, TSC_READ = 0x4b2c00;
const DWORD c_fixedAt[3] = {TSC_PUSH, TSC_POP, TSC_READ};
DWORD g_tscOurs[3] = {0, 0, 0};

LONGLONG ClockUs();

__int64 FakeTsc()
{
	return (__int64) ClockUs() * 1000;
}

// thiscall without stack arguments == fastcall with `this` in ecx; edx:eax return in both.
void __fastcall FakeTscPush(char* p_this)
{
	int depth = (*(int*) (p_this + 4))++;
	*(__int64*) (p_this + 8 + depth * 8) = FakeTsc();
}

__int64 __fastcall FakeTscPop(char* p_this)
{
	int depth = --(*(int*) (p_this + 4));
	return FakeTsc() - *(__int64*) (p_this + 8 + depth * 8);
}

__int64 __fastcall FakeTscRead(char*)
{
	return FakeTsc();
}

void InstallFakeTsc()
{
	if (!g_fixedStep)
		return;
	DWORD to[3] = {(DWORD) FakeTscPush, (DWORD) FakeTscPop, (DWORD) FakeTscRead};
	int n = 0;
	for (int i = 0; i < 3; i++) {
		n += WriteJmp(c_fixedAt[i], to[i]);
		if (g_tscOurs[i])
			n += WriteJmp(g_tscOurs[i], to[i]);
	}
	Log("CLOCK cTimer RDTSC reads replaced by the fixed-step clock (%d entry points)", n);
}

struct sCounts {
	int hooked, backToOrig, skipped, relocs, crt, failed;
};

int TryInit(PVFV p_fn, DWORD* p_code, DWORD* p_eip)
{
	__try {
		p_fn();
	}
	__except (*p_code = GetExceptionCode(), *p_eip = ((EXCEPTION_POINTERS*) GetExceptionInformation())->ContextRecord->Eip,
		EXCEPTION_EXECUTE_HANDLER) {
		return 0;
	}
	return 1;
}

void RunInitialisers(PVFV* p_fns, int p_n)
{
	int run = 0, failed = 0;
	for (int i = 0; i < p_n; i++) {
		if (!p_fns[i])
			continue;
		DWORD code = 0, eip = 0;
		if (TryInit(p_fns[i], &code, &eip))
			run++;
		else {
			failed++;
			Log("INIT  static initialiser %08x (rva %08x) faulted: %08x at rva %08x; skipped", (DWORD) p_fns[i],
				(DWORD) p_fns[i] - (DWORD) g_base, code, eip - (DWORD) g_base);
		}
	}
	Log("lr2hook: %d C++ static initialisers run, %d faulted (dead copies only unless the global is a source gap)", run,
		failed);
}

void OpenLog()
{
	char path[MAX_PATH];
	InitializeCriticalSection(&g_logLock);
	ConfigPath("LR2HOOK_LOG", "lr2hook.log", path);
	g_log = CreateFileA(path, GENERIC_WRITE, FILE_SHARE_READ, 0, CREATE_ALWAYS, 0, 0);
	Log("lr2hook: dll at 0x%08x", (DWORD) g_base);
}

void Apply()
{
	char path[MAX_PATH];
	CreateShared();

	if (*(WORD*) 0x400000 != 'ZM') {
		Log("lr2hook: no image at 0x400000, nothing patched");
		return;
	}
	TextRange((char*) 0x400000, &g_gameTextLo, &g_gameTextHi);
	TextRange(g_base, &g_dllTextLo, &g_dllTextHi);
	InstallTaps();

	ConfigPath("LR2HOOK_LIST", "lr2hook.txt", path);
	g_list = ReadWholeFile(path);
	Log("lr2hook: list %s%s", path, g_list ? "" : " (missing: every function stays original)");
	ConfigPath("LR2HOOK_TABLE", "lr2hook.tbl", path);
	char* table = ReadWholeFile(path);
	if (!table) {
		Log("lr2hook: table %s missing, nothing patched", path);
		return;
	}
	Log("lr2hook: table %s", path);
	char env[8];
	bool noCopy = GetEnvironmentVariableA("LR2HOOK_NOCOPY", env, sizeof(env)) && env[0] == '1';
	if (noCopy)
		Log("lr2hook: LR2HOOK_NOCOPY=1: only calls entering via the original address are counted");
	g_tramp =(BYTE*) VirtualAlloc(0, RT_MAX_HOOKS * TRAMP_SIZE, MEM_COMMIT | MEM_RESERVE, PAGE_EXECUTE_READWRITE);

	// The table's checksum line must match this DLL's link timestamp, or every RVA is stale.
	IMAGE_NT_HEADERS* nt = (IMAGE_NT_HEADERS*) (g_base + ((IMAGE_DOS_HEADER*) g_base)->e_lfanew);
	DWORD stamp = nt->FileHeader.TimeDateStamp;

	sCounts n = {0, 0, 0, 0, 0, 0};
	bool stampOk = false;
	char kind[8], a1[16], a2[16], a3[16], a4[16], unit[MAX_PATH], name[256];
	// Two passes: data references first (R), then code (F/S/C), so nothing jumps into our code
	// before its globals point at the game's.
	for (int pass = 0; pass < 2; pass++) {
		for (const char* p = table; *p; p = NextLine(p)) {
			const char* q = Token(p, kind, sizeof(kind));
			if (kind[0] == '#' || !kind[0])
				continue;
			DWORD v1 = 0, v2 = 0, v3 = 0, v4 = 0;
			q = Token(q, a1, sizeof(a1));
			ParseHex(a1, &v1);
			if (kind[0] == 'T') {
				stampOk = v1 == stamp;
				if (!stampOk) {
					Log("lr2hook: table is for dll timestamp %08x, this dll is %08x: rerun tools/hook_gen.py", v1, stamp);
					return;
				}
				continue;
			}
			if (!stampOk) {
				Log("lr2hook: table has no T line, refusing");
				return;
			}
			if (kind[0] == 'R') {
				// R <site rva> <new absolute value> : rewrite one absolute reference
				if (pass != 0)
					continue;
				q = Token(q, a2, sizeof(a2));
				ParseHex(a2, &v2);
				if (WriteBytes(g_base + v1, &v2, 4)) n.relocs++;
				else n.failed++;
				continue;
			}
			if (pass != 1)
				continue;
			q = Token(q, a2, sizeof(a2));
			q = Token(q, a3, sizeof(a3));
			q = Token(q, a4, sizeof(a4));
			DWORD prologue = 0;
			if (kind[0] == 'F') {
				char a5[16];
				q = Token(q, a5, sizeof(a5));
				ParseHex(a5, &prologue);
			}
			q = Token(q, unit, sizeof(unit));
			Token(q, name, sizeof(name));
			ParseHex(a2, &v2);
			ParseHex(a3, &v3);
			ParseHex(a4, &v4);
			DWORD orig = v1, ours = (DWORD) g_base + v2;
			for (int ti = 0; ti < 3; ti++) // rt4 fixed step: our copies of the replaced functions
				if (orig == c_fixedAt[ti])
					g_tscOurs[ti] = ours;
			if (orig == MOVIE_PLAY)
				g_moviePlayOurs = ours;
			// F <orig> <our rva> <hookable 1/0> <our size> <unit> <name>
			//   hookable && enabled: game -> trampoline -> ours. Otherwise ours -> game (so our callers
			//   and our vtables still reach the original) when our body has room.
			// S <orig> <our rva> 0 <our size> <unit> <name> : stub, library, CRT: ours -> game.
			if (kind[0] == 'F' && v3 && orig != DEBUG_WRITE && Enabled(orig, unit) && g_tramp
				&& g_rt->nHooks < RT_MAX_HOOKS) {
				int slot = g_rt->nHooks;
				g_rt->hooks[slot].orig = orig;
				g_rt->hooks[slot].hits = 0;
				bool ok;
				if (!noCopy && (prologue & 0xff) >= 5 && (prologue & 0xff) <= 16) {
					// count at our own entry (also our code's direct calls): game -> ours,
					// ours -> trampoline (inc; copied prologue; jmp back)
					DWORD t = MakeCopyTrampoline(slot, ours, prologue);
					ok = WriteJmp(orig, ours) && WriteJmp(ours, t);
				}
				else
					ok = WriteJmp(orig, MakeTrampoline(slot, ours));
				if (ok) {
					g_rt->nHooks++;
					n.hooked++;
					Log("HOOK  %08x -> %08x %s %s", orig, ours, unit, name);
				}
				else {
					n.failed++;
					Log("FAIL  %08x %s", orig, name);
				}
				continue;
			}
			if (v4 < 5) {
				n.skipped++;
				continue;
			}
			if (WriteJmp(ours, orig)) {
				if (kind[0] == 'C') n.crt++;
				else n.backToOrig++;
			}
			else {
				n.failed++;
				Log("FAIL  %08x %s", ours, name);
			}
		}
	}
	// The debug-file writer is replaced by the tap (after the table, so it wins over a hook).
	if (WriteJmp(DEBUG_WRITE, (DWORD) TapDebugWrite))
		Log("lr2hook: debug tap at %08x", DEBUG_WRITE);
	if (*(BYTE*) 0x51a443 == 0x83 && WriteJmp(0x51a443, (DWORD) TapAmsgExit)) // `cmp dword [..], 1`
		Log("lr2hook: _amsg_exit tap at 0051a443");
	InstallFastStart();
	InstallFakeTsc();
	g_rt->stage = 2;
	Log("lr2hook: %d game functions hooked, %d dll bodies sent back to the original, %d crt bodies unified, "
		"%d references to globals/vtables redirected, %d skipped (under 5 bytes), %d failed",
		n.hooked, n.backToOrig, n.crt, n.relocs, n.skipped, n.failed);
}

} // namespace

extern "C" BOOL WINAPI HookEntry(HINSTANCE p_inst, DWORD p_reason, LPVOID p_reserved)
{
	if (p_reason == DLL_PROCESS_ATTACH) {
		g_base = (char*) p_inst;
		OpenLog();
		// Our C++ static initialisers only build the DLL's own copies of globals, which are dead once
		// redirected; some of them fault because they allocate through our (unpatched, uninitialised)
		// copy of the game's memory manager. So the CRT start-up runs with the C++ initialiser table
		// emptied, and each initialiser is then run on its own under SEH; faults are logged and skipped.
		int nInit = __xc_z - __xc_a;
		PVFV* saved = (PVFV*) VirtualAlloc(0, (nInit + 1) * sizeof(PVFV), MEM_COMMIT, PAGE_READWRITE);
		for (int i = 0; i < nInit; i++) {
			saved[i] = __xc_a[i];
			PVFV none = 0;
			WriteBytes(&__xc_a[i], &none, sizeof(none));
		}
		// While our initialisers run, our operator new/delete (the game's cMemManager, which needs the
		// game's app object to size its heap) go to our CRT's malloc/free; restored before patching.
		void* (*pNew)(size_t) = &::operator new;
		void (*pDelete)(void*) = &::operator delete;
		BYTE savedNew[5], savedDelete[5];
		CopyMemory(savedNew, (void*) pNew, 5);
		CopyMemory(savedDelete, (void*) pDelete, 5);
		WriteJmp((DWORD) pNew, (DWORD) &malloc);
		WriteJmp((DWORD) pDelete, (DWORD) &free);
		BOOL ok = FALSE;
		DWORD code = 0, eip = 0;
		__try {
			ok = _DllMainCRTStartup(p_inst, p_reason, p_reserved);
			char want[8];
			if (ok && GetEnvironmentVariableA("LR2HOOK_RUN_INIT", want, sizeof(want)) && want[0] == '1')
				RunInitialisers(saved, nInit);
			else if (ok)
				Log("lr2hook: our %d C++ static initialisers NOT run (they only build dead copies; "
					"LR2HOOK_RUN_INIT=1 runs them under SEH)", nInit);
		}
		__except (code = GetExceptionCode(), eip = ((EXCEPTION_POINTERS*) GetExceptionInformation())->ContextRecord->Eip, EXCEPTION_EXECUTE_HANDLER) {
			ok = FALSE;
		}
		if (!ok) {
			// a static initialiser of ours failed: the DLL is not loaded (the launcher reports the
			// load error); look the address up in build-hook/lr2hook.map
			Log("lr2hook: our CRT start-up failed: exception %08x at %08x (dll rva %08x)", code, eip,
				eip - (DWORD) g_base);
			FlushFileBuffers(g_log);
			return FALSE;
		}
		WriteBytes((void*) pNew, savedNew, 5);
		WriteBytes((void*) pDelete, savedDelete, 5);
		Apply();
		if (g_log != INVALID_HANDLE_VALUE)
			FlushFileBuffers(g_log);
		return TRUE;
	}
	if (p_reason == DLL_PROCESS_DETACH) {
		if (g_rt)
			g_rt->stage = 9;
		Log("lr2hook: process detach");
		if (g_log != INVALID_HANDLE_VALUE)
			CloseHandle(g_log);
		return TRUE;
	}
	// Thread attach/detach are not forwarded to our CRT: after patching its allocator entry points
	// are the game's, and blocks it allocated before patching came from its own heap. Per-thread
	// data our CRT creates lazily is leaked instead.
	return TRUE;
}
