/* c2trace.c - single-step EIP tracer for one 32-bit process (the VC6 compiler back end c2.dll inside cl.exe).
   Rebuilt by tr1 (2026-11-21) after cmp5's scratch st.c was lost; driven by tools/c2trace.py.
   Build: tools/c2trace/build.sh (VC6 cl from tools/env.sh), or automatically by tools/c2trace.py.

   usage: c2trace.exe [options] -- <cmdline...>
     -o FILE        trace output: little-endian uint32 EIPs inside [lo,hi), consecutive repeats collapsed (rep ops)
     -lo VA -hi VA  recording range (default 0x10700000..0x107ba000 = c2.dll)
     -start VA      start tracing when VA executes (breakpoint) ...
     -hit N         ... for the N-th time (default 1)
     -fnmark VA     instead of -start: a per-function marker VA; trace starts at the hit whose function name
     -fn NAME       (string at [[ecx+0x18]]) contains NAME, and stops when the marker is reached again
     -stop VA       stop when VA executes (counted with -stophit N, default 1)
     -ret           stop when the start frame returns (ESP above the ESP at the start; use with function-entry VAs)
     -max N         stop after N recorded instructions (default 50,000,000)
     -outmax N      stop after N consecutive single steps outside [lo,hi) (default 200000; the traced pass ended)
     -names        print every -fnmark hit's function name (to stderr)
   Tracing is single-step (TF) on the thread that hit the start. When execution leaves [lo,hi) and [ESP] points
   back into the range (a call out, e.g. into the CRT), a one-shot breakpoint at that return address lets the
   callee run at full speed. Callbacks from outside code into the range during such a call are not recorded.
   Prints "C2TRACE ..." summary lines on stderr; the child's own output passes through. */
#include <windows.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define MAXTH 64
static struct { DWORD tid; HANDLE h; } ths[MAXTH];
static int nth;
static HANDLE hp;

typedef struct { DWORD addr; BYTE orig; int armed; } BPT;
static BPT bstart, bret;

static DWORD lo = 0x10700000, hi = 0x107ba000, base, mlo, mhi, startva, stopva, fnmark;
static unsigned long outmax = 200000UL, nout;
static int starthit = 1, stophit = 1, fnhit = 1, until_ret, names;
static unsigned long maxrec = 50000000UL;
static const char* fnname;
static const char* outpath;

static FILE* out;
static DWORD buf[65536];
static int nbuf;
static unsigned long nrec, nsteps, nexc;
static DWORD last = 0xffffffff;

static void flushbuf(void) { if (nbuf) fwrite(buf, 4, nbuf, out); nbuf = 0; }
static void rec(DWORD eip) {
    if (eip == last) return;          /* rep movs/stos: one entry per instruction, not per iteration */
    last = eip;
    buf[nbuf++] = eip; nrec++;
    if (nbuf == sizeof buf / 4) flushbuf();
}

static HANDLE thread(DWORD tid) {
    int i;
    for (i = 0; i < nth; i++) if (ths[i].tid == tid) return ths[i].h;
    return 0;
}

static int arm(BPT* b) {
    BYTE cc = 0xcc; DWORD n;
    if (b->armed || !b->addr) return b->armed;
    if (!ReadProcessMemory(hp, (void*) b->addr, &b->orig, 1, &n)) return 0;
    if (WriteProcessMemory(hp, (void*) b->addr, &cc, 1, &n)) { b->armed = 1; FlushInstructionCache(hp, (void*) b->addr, 1); }
    return b->armed;
}

static void disarm(BPT* b) {
    DWORD n;
    if (!b->armed) return;
    WriteProcessMemory(hp, (void*) b->addr, &b->orig, 1, &n); FlushInstructionCache(hp, (void*) b->addr, 1);
    b->armed = 0;
}

static DWORD rd32(DWORD a) { DWORD v = 0, n; ReadProcessMemory(hp, (void*) a, &v, 4, &n); return v; }

static void fname(DWORD ecx, char* s, int len) {
    DWORD p = rd32(ecx + 0x18), n; int i;
    memset(s, 0, len);
    if (p) ReadProcessMemory(hp, (void*) p, s, len - 1, &n);
    for (i = 0; i < len - 1 && s[i]; i++) if ((unsigned char) s[i] < 32 || (unsigned char) s[i] > 126) { s[i] = 0; break; }
}

static DWORD hexarg(const char* s) { return strtoul(s, 0, 16); }

int main(int argc, char** argv) {
    static char cmd[32768];
    STARTUPINFOA si; PROCESS_INFORMATION pi; DEBUG_EVENT ev;
    int i, state = 0;            /* 0 waiting for the start, 1 tracing, 2 done */
    int rearm_tid = 0;           /* thread stepping over the start breakpoint (to re-arm it) */
    int nfn = 0, nstart = 0, nstop = 0, range_loaded = 0;
    DWORD ttid = 0, tesp = 0;
    const char* why = "process exit";
    for (i = 1; i < argc && strcmp(argv[i], "--"); i++) {
        const char* a = argv[i];
        const char* v = i + 1 < argc ? argv[i + 1] : "0";
        if (!strcmp(a, "-o")) { outpath = v; i++; }
        else if (!strcmp(a, "-lo")) { lo = hexarg(v); i++; }
        else if (!strcmp(a, "-base")) { base = hexarg(v); i++; }
        else if (!strcmp(a, "-mlo")) { mlo = hexarg(v); i++; }   /* step (not run free) inside [mlo,mhi), default [lo,hi) */
        else if (!strcmp(a, "-mhi")) { mhi = hexarg(v); i++; }
        else if (!strcmp(a, "-hi")) { hi = hexarg(v); i++; }
        else if (!strcmp(a, "-start")) { startva = hexarg(v); i++; }
        else if (!strcmp(a, "-hit")) { starthit = fnhit = atoi(v); i++; }
        else if (!strcmp(a, "-fnmark")) { fnmark = hexarg(v); i++; }
        else if (!strcmp(a, "-fn")) { fnname = v; i++; }
        else if (!strcmp(a, "-stop")) { stopva = hexarg(v); i++; }
        else if (!strcmp(a, "-stophit")) { stophit = atoi(v); i++; }
        else if (!strcmp(a, "-ret")) until_ret = 1;
        else if (!strcmp(a, "-max")) { maxrec = strtoul(v, 0, 0); i++; }
        else if (!strcmp(a, "-outmax")) { outmax = strtoul(v, 0, 0); i++; }
        else if (!strcmp(a, "-names")) names = 1;
        else { fprintf(stderr, "c2trace: unknown option %s\n", a); return 2; }
    }
    if (i >= argc - 1 || !outpath || (!startva && !fnmark)) {
        fprintf(stderr, "usage: c2trace -o out.bin (-start VA [-hit N] | -fnmark VA -fn NAME [-hit N]) [-stop VA] [-ret] "
                        "[-lo VA -hi VA] [-max N] [-base VA] -- cmdline...\n");
        return 2;
    }
    if (fnmark) { startva = fnmark; if (!fnname) fnname = ""; }
    if (!mlo && !mhi) { mlo = lo; mhi = hi; }
    for (i++; i < argc; i++) {
        if (strlen(cmd) + strlen(argv[i]) + 4 >= sizeof cmd) { fprintf(stderr, "c2trace: command line too long\n"); return 2; }
        if (cmd[0]) strcat(cmd, " ");
        strcat(cmd, "\""); strcat(cmd, argv[i]); strcat(cmd, "\"");
    }
    out = fopen(outpath, "wb");
    if (!out) { fprintf(stderr, "c2trace: cannot write %s\n", outpath); return 2; }
    bstart.addr = startva;
    memset(&si, 0, sizeof si); si.cb = sizeof si;
    if (!CreateProcessA(0, cmd, 0, 0, FALSE, DEBUG_ONLY_THIS_PROCESS, 0, 0, &si, &pi)) {
        fprintf(stderr, "c2trace: CreateProcess failed %lu\n", GetLastError()); return 2;
    }
    hp = pi.hProcess;
    for (;;) {
        DWORD cont = DBG_CONTINUE;
        if (!WaitForDebugEvent(&ev, 600000)) { fprintf(stderr, "C2TRACE timeout\n"); TerminateProcess(hp, 9); why = "timeout"; break; }
        switch (ev.dwDebugEventCode) {
        case CREATE_PROCESS_DEBUG_EVENT:
            if (nth < MAXTH) { ths[nth].tid = ev.dwThreadId; ths[nth].h = ev.u.CreateProcessInfo.hThread; nth++; }
            if (ev.u.CreateProcessInfo.hFile) CloseHandle(ev.u.CreateProcessInfo.hFile);
            break;
        case CREATE_THREAD_DEBUG_EVENT:
            if (nth < MAXTH) { ths[nth].tid = ev.dwThreadId; ths[nth].h = ev.u.CreateThread.hThread; nth++; }
            break;
        case LOAD_DLL_DEBUG_EVENT: {
            DWORD b = (DWORD) ev.u.LoadDll.lpBaseOfDll;
            if (ev.u.LoadDll.hFile) CloseHandle(ev.u.LoadDll.hFile);
            if (b == (base ? base : lo)) range_loaded = 1;   /* traced DLL must load at its preferred base (-base, default -lo) */
            if (state == 0 && !rearm_tid) arm(&bstart);
            break;
        }
        case EXCEPTION_DEBUG_EVENT: {
            EXCEPTION_RECORD* er = &ev.u.Exception.ExceptionRecord;
            DWORD code = er->ExceptionCode, a = (DWORD) er->ExceptionAddress;
            HANDLE th = thread(ev.dwThreadId);
            CONTEXT c;
            c.ContextFlags = CONTEXT_CONTROL | CONTEXT_INTEGER;
            if (th) GetThreadContext(th, &c);
            if ((code == EXCEPTION_BREAKPOINT || code == 0x4000001f) && th) {
                if (bstart.armed && a == bstart.addr && state == 0) {
                    int go = 0;
                    disarm(&bstart);
                    c.Eip = a;
                    if (fnmark) {
                        char nm[256];
                        fname(c.Ecx, nm, sizeof nm);
                        nfn++;
                        if (names) fprintf(stderr, "C2TRACE fn %d %s\n", nfn, nm);
                        if (strstr(nm, fnname) && ++nstart == fnhit) go = 1;
                    } else if (++nstart == starthit) go = 1;
                    if (go) {
                        state = 1; ttid = ev.dwThreadId; tesp = c.Esp;
                        if (a >= lo && a < hi) rec(a);
                        fprintf(stderr, "C2TRACE start %08lx esp=%08lx\n", a, c.Esp);
                    } else rearm_tid = ev.dwThreadId;
                    c.EFlags |= 0x100;
                    SetThreadContext(th, &c);
                } else if (bret.armed && a == bret.addr) {
                    disarm(&bret);
                    c.Eip = a;
                    if (state == 1 && ev.dwThreadId == ttid) { if (a >= lo && a < hi) rec(a); c.EFlags |= 0x100; }
                    SetThreadContext(th, &c);
                }
                /* other breakpoints (loader) : continue */
            } else if ((code == EXCEPTION_SINGLE_STEP || code == 0x4000001e) && th) {
                if (rearm_tid == (int) ev.dwThreadId && state == 0) {
                    rearm_tid = 0; arm(&bstart);
                } else if (state == 1 && ev.dwThreadId == ttid) {
                    DWORD eip = c.Eip;
                    int stop = 0;
                    nsteps++;
                    if (stopva && eip == stopva && ++nstop == stophit) { stop = 1; why = "stop VA"; }
                    else if (fnmark && eip == fnmark) { stop = 1; why = "next function"; }
                    else if (until_ret && c.Esp > tesp) { stop = 1; why = "start frame returned"; }
                    else if (nrec >= maxrec) { stop = 1; why = "max"; }
                    else if (!(eip >= mlo && eip < mhi) && ++nout > outmax) { stop = 1; why = "left the range"; }
                    if (stop) {
                        state = 2; disarm(&bret);
                        fprintf(stderr, "C2TRACE stop %08lx (%s)\n", eip, why);
                    } else if (eip >= mlo && eip < mhi) {
                        if (eip >= lo && eip < hi) rec(eip);
                        nout = 0;
                        c.EFlags |= 0x100; SetThreadContext(th, &c);
                    } else {
                        DWORD r = rd32(c.Esp);
                        if (r >= mlo && r < mhi && !bret.armed) {
                            bret.addr = r;
                            if (!arm(&bret)) { c.EFlags |= 0x100; SetThreadContext(th, &c); }
                        } else { c.EFlags |= 0x100; SetThreadContext(th, &c); }
                    }
                }
            } else if (ev.u.Exception.dwFirstChance) {
                if (state == 1) nexc++;
                cont = DBG_EXCEPTION_NOT_HANDLED;
            }
            break;
        }
        }
        if (ev.dwDebugEventCode == EXIT_PROCESS_DEBUG_EVENT) {
            fprintf(stderr, "C2TRACE exit %lu\n", ev.u.ExitProcess.dwExitCode);
            ContinueDebugEvent(ev.dwProcessId, ev.dwThreadId, cont);
            break;
        }
        ContinueDebugEvent(ev.dwProcessId, ev.dwThreadId, cont);
    }
    flushbuf(); fclose(out);
    fprintf(stderr, "C2TRACE recorded %lu steps %lu fnhits %d exceptions %lu end %s%s%s\n", nrec, nsteps, nfn, nexc, why,
            state == 0 ? " NOT-STARTED" : "", range_loaded ? "" : " RANGE-NOT-LOADED");
    return !range_loaded ? 4 : state == 0 ? 3 : 0;
}
