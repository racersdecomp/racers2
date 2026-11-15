// lr2hook.dll runtime: applies the patch table produced by tools/hook_gen.py.
// Design notes: the comments below, launcher.cpp and tools/hook_gen.py.
//
// Order of events (HookEntry is the linker /ENTRY):
//   1. The launcher starts the game suspended and makes its main thread call LoadLibraryA(lr2hook.dll)
//      before the exe entry point, i.e. before the game's CRT and static initialisers run.
//   2. HookEntry(PROCESS_ATTACH) runs the DLL's own CRT start-up (_DllMainCRTStartup): our heap,
//      our TLS, and our C++ static initialisers. Nothing is patched yet, so those initialisers only
//      touch the DLL's own copies of globals (which become dead once redirected).
//   3. Patch: global/vtable references are rewritten, CRT/stub/library/denied bodies in the DLL get
//      `jmp original`, enabled game functions get `jmp ours`.
//   From step 3 on this file must not call the C runtime: its functions are now jumps into the
//   game's CRT, which is not initialised until the game's entry point runs. Only Win32 is used.
//   4. PROCESS_DETACH does not run the DLL's CRT shutdown (its free() is the game's by then).

#include <windows.h>

extern "C" BOOL WINAPI _DllMainCRTStartup(HANDLE p_inst, DWORD p_reason, LPVOID p_reserved);

extern "C" BOOL WINAPI DllMain(HINSTANCE, DWORD, LPVOID)
{
	return TRUE;
}

namespace {

HANDLE g_log = INVALID_HANDLE_VALUE;
char* g_base = 0;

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
	if (g_log != INVALID_HANDLE_VALUE)
		WriteFile(g_log, buf, n, &w, 0);
	OutputDebugStringA(buf);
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

bool WriteJmp(DWORD p_from, DWORD p_to)
{
	BYTE j[5];
	DWORD rel = p_to - (p_from + 5);
	j[0] = 0xe9;
	j[1] = (BYTE) rel;
	j[2] = (BYTE) (rel >> 8);
	j[3] = (BYTE) (rel >> 16);
	j[4] = (BYTE) (rel >> 24);
	return WriteBytes((void*) p_from, j, 5);
}

struct sCounts {
	int hooked, backToOrig, skipped, relocs, crt, failed;
};

void Apply()
{
	char path[MAX_PATH];
	ConfigPath("LR2HOOK_LOG", "lr2hook.log", path);
	g_log = CreateFileA(path, GENERIC_WRITE, FILE_SHARE_READ, 0, CREATE_ALWAYS, 0, 0);
	Log("lr2hook: dll at 0x%08x", (DWORD) g_base);

	if (*(WORD*) 0x400000 != 'ZM') {
		Log("lr2hook: no image at 0x400000, nothing patched");
		return;
	}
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
			q = Token(q, unit, sizeof(unit));
			Token(q, name, sizeof(name));
			ParseHex(a2, &v2);
			ParseHex(a3, &v3);
			ParseHex(a4, &v4);
			DWORD orig = v1, ours = (DWORD) g_base + v2;
			// F <orig> <our rva> <hookable 1/0> <our size> <unit> <name>
			//   hookable && enabled: game -> ours. Otherwise ours -> game (so our callers and our
			//   vtables still reach the original) when our body has room.
			// S <orig> <our rva> 0 <our size> <unit> <name> : stub, library, CRT: ours -> game.
			if (kind[0] == 'F' && v3 && Enabled(orig, unit)) {
				if (WriteJmp(orig, ours)) {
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
				Log("SKIP  %08x ours %08x has %d bytes, cannot redirect to the original %s", orig, ours, v4, name);
				continue;
			}
			if (WriteJmp(ours, orig)) {
				if (kind[0] == 'C') n.crt++;
				else n.backToOrig++;
				if (kind[0] != 'C')
					Log("ORIG  %08x <- %08x %s %s%s", orig, ours, unit, name, kind[0] == 'F' ? (v3 ? " (disabled)" : " (not hookable)") : "");
			}
			else {
				n.failed++;
				Log("FAIL  %08x %s", ours, name);
			}
		}
	}
	Log("lr2hook: %d game functions hooked, %d dll bodies sent back to the original, %d crt bodies unified, "
		"%d references to globals/vtables redirected, %d skipped, %d failed",
		n.hooked, n.backToOrig, n.crt, n.relocs, n.skipped, n.failed);
}

} // namespace

extern "C" BOOL WINAPI HookEntry(HINSTANCE p_inst, DWORD p_reason, LPVOID p_reserved)
{
	if (p_reason == DLL_PROCESS_ATTACH) {
		g_base = (char*) p_inst;
		if (!_DllMainCRTStartup(p_inst, p_reason, p_reserved))
			return FALSE;
		Apply();
		if (g_log != INVALID_HANDLE_VALUE)
			FlushFileBuffers(g_log);
		return TRUE;
	}
	if (p_reason == DLL_PROCESS_DETACH) {
		if (g_log != INVALID_HANDLE_VALUE)
			CloseHandle(g_log);
		return TRUE;
	}
	// Thread attach/detach are not forwarded to our CRT: after patching its allocator entry points
	// are the game's, and blocks it allocated before patching came from its own heap. Per-thread
	// data our CRT creates lazily is leaked instead.
	return TRUE;
}
