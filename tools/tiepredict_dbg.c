/* Used by tools/tiepredict.py (copy of cmp4's scratch p/dbg.c). Env DBG_OUT=<file>: log to that file.
   Register name "abs" = 0 (absolute addresses: abs+0x10799620:4); up to six derefs: [[[reg+a]+b]+c]+off:n.
   Minimal 32-bit breakpoint logger (build with VC6 cl: cl -nologo dbg.c).
   usage: dbg.exe <bpfile> <cmdline...>
   bpfile lines: <hexaddr> [maxhits] [dump spec ...]
     dump spec: REG+OFF:N  -> print N dwords at (reg + off), e.g. ecx+0:16, esp+4:4, [esp+4]+0:16 (one deref)
     poke spec: w=REG+OFF=HEXVAL@HIT -> at hit HIT (after the dumps) write the dword HEXVAL at reg + off (forcing a
                decision, e.g. an operand rank key; xp1). Up to 8 per breakpoint.
   Breakpoints are armed when a DLL loads (addresses are absolute VAs) and on start.
   Output: one line per hit: "BP addr hit# eax=.. ebx=.. ... | dumps" */
#include <windows.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define MAXBP 256
#define MAXD 520
#define MAXDEREF 32
#define MAXPOKE 64   /* im1: an RNG compare can have 15+ comparator hits; was 8 */
typedef struct { char reg[4]; int deref; int doffs[MAXDEREF]; int off; int n; } DUMP;
typedef struct { DWORD addr; BYTE orig; int armed; int hits; int maxhits; int nd; DUMP d[MAXD]; int ns; int sslot[10]; char sreg[10][4]; int shit[10];
  int np; char preg[MAXPOKE][4]; int poff[MAXPOKE]; DWORD pval[MAXPOKE]; int phit[MAXPOKE]; } BP;
static DWORD slots[10];
static BP bps[MAXBP];
static int nbp;
static HANDLE hp;
typedef HANDLE (WINAPI *OT)(DWORD, BOOL, DWORD);
static OT pOpenThread;

static DWORD regval(CONTEXT* c, const char* r) {
    if (!strcmp(r, "eax")) return c->Eax; if (!strcmp(r, "ebx")) return c->Ebx;
    if (!strcmp(r, "ecx")) return c->Ecx; if (!strcmp(r, "edx")) return c->Edx;
    if (!strcmp(r, "esi")) return c->Esi; if (!strcmp(r, "edi")) return c->Edi;
    if (!strcmp(r, "ebp")) return c->Ebp; if (!strcmp(r, "esp")) return c->Esp;
    if ((r[0] == 's' || r[0] == 'c') && r[1] >= '0' && r[1] <= '9') return slots[r[1] - '0'];
    if (!strcmp(r, "abs")) return 0;
    return 0;
}

/* im1: poke register "cN+" = slot N, written only while slot N is an operand of the compare (ecx or edx);
   "cNM" = slot N, only while the compare is exactly the pair {slot N, slot M} */
static int pairok(CONTEXT* c, const char* r) {
    DWORD a, b;
    if (r[0] != 'c') return 1;
    a = slots[r[1] - '0'];
    if (!a) return 0;
    if (r[2] < '0' || r[2] > '9') return c->Ecx == a || c->Edx == a;
    b = slots[r[2] - '0'];
    return (c->Ecx == a && c->Edx == b) || (c->Ecx == b && c->Edx == a);
}

static void arm(BP* b) {
    BYTE cc = 0xcc; DWORD n;
    if (b->armed) return;
    if (!ReadProcessMemory(hp, (void*) b->addr, &b->orig, 1, &n)) return;
    if (WriteProcessMemory(hp, (void*) b->addr, &cc, 1, &n)) { b->armed = 1; FlushInstructionCache(hp, (void*) b->addr, 1); }
}

static void parsedump(DUMP* d, char* s) {
    /* reg+off:n, [reg+a]+off:n, [[reg+a]+b]+off:n ... up to MAXDEREF levels (cmp10: was 3) */
    memset(d, 0, sizeof *d);
    while (*s == '[' && d->deref < MAXDEREF) { d->deref++; s++; }
    strncpy(d->reg, s, 3); s += 3;
    { int k; for (k = 0; k < d->deref; k++) { d->doffs[k] = (int) strtol(s, &s, 0); if (*s == ']') s++; } }
    d->off = (int) strtol(s, &s, 0);
    if (*s == ':') d->n = atoi(s + 1); else d->n = 4;
    if (d->n > 64) d->n = 64;
}

int main(int argc, char** argv) {
    FILE* f; static char line[65536]; char cmd[4096]; STARTUPINFOA si; PROCESS_INFORMATION pi; DEBUG_EVENT ev;
    int i, stepping = -1; HANDLE ht = 0; DWORD tid0 = 0;
    if (argc < 3) return 1;
    if (getenv("DBG_OUT")) freopen(getenv("DBG_OUT"), "w", stdout);   /* keep the log apart from the child's output */
    pOpenThread = (OT) GetProcAddress(GetModuleHandleA("kernel32.dll"), "OpenThread");
    f = fopen(argv[1], "r");
    while (f && fgets(line, sizeof line, f) && nbp < MAXBP) {
        char* t = strtok(line, " \t\r\n"); BP* b;
        if (!t || *t == '#') continue;
        b = &bps[nbp++]; memset(b, 0, sizeof *b);
        b->addr = strtoul(t, 0, 16); b->maxhits = 1000000;
        while ((t = strtok(0, " \t\r\n")) != 0) {
            if (t[0] == 'w' && t[1] == '=' && b->np < MAXPOKE) { char* q = t + 2; int k = b->np++; strncpy(b->preg[k], q, 3); q += 3;
                b->poff[k] = (int) strtol(q, &q, 0); if (*q == '=') q++; b->pval[k] = strtoul(q, &q, 16);
                b->phit[k] = (*q == '@') ? atoi(q + 1) : 0; }
            else if (t[0] == 's' && t[2] == '=' && b->ns < 10) { int k = b->ns++; b->sslot[k] = t[1] - '0' + 1; strncpy(b->sreg[k], t + 3, 3); b->shit[k] = strchr(t, '@') ? atoi(strchr(t, '@') + 1) : 0; }   /* im1: up to 10 saves */
            else if (strchr(t, ':') || strchr(t, '[')) { if (b->nd < MAXD) parsedump(&b->d[b->nd++], t); }
            else b->maxhits = atoi(t);
        }
    }
    if (f) fclose(f);
    cmd[0] = 0;
    for (i = 2; i < argc; i++) { if (i > 2) strcat(cmd, " "); strcat(cmd, "\""); strcat(cmd, argv[i]); strcat(cmd, "\""); }
    memset(&si, 0, sizeof si); si.cb = sizeof si;
    if (!CreateProcessA(0, cmd, 0, 0, FALSE, DEBUG_ONLY_THIS_PROCESS, 0, 0, &si, &pi)) { printf("create fail %lu\n", GetLastError()); return 2; }
    hp = pi.hProcess;
    for (;;) {
        DWORD cont = DBG_CONTINUE;
        if (!WaitForDebugEvent(&ev, 120000)) { printf("timeout\n"); TerminateProcess(hp, 9); return 3; }
        if (ev.dwDebugEventCode == EXIT_PROCESS_DEBUG_EVENT) { printf("EXIT %lu\n", ev.u.ExitProcess.dwExitCode); break; }
        if (ev.dwDebugEventCode == LOAD_DLL_DEBUG_EVENT || ev.dwDebugEventCode == CREATE_PROCESS_DEBUG_EVENT) {
            for (i = 0; i < nbp; i++) arm(&bps[i]);
            if (ev.dwDebugEventCode == LOAD_DLL_DEBUG_EVENT && ev.u.LoadDll.hFile) CloseHandle(ev.u.LoadDll.hFile);
            if (ev.dwDebugEventCode == CREATE_PROCESS_DEBUG_EVENT && ev.u.CreateProcessInfo.hFile) CloseHandle(ev.u.CreateProcessInfo.hFile);
        }
        if (ev.dwDebugEventCode == EXCEPTION_DEBUG_EVENT) {
            EXCEPTION_RECORD* er = &ev.u.Exception.ExceptionRecord;
            HANDLE th = pOpenThread(THREAD_ALL_ACCESS, FALSE, ev.dwThreadId);
            CONTEXT c; c.ContextFlags = CONTEXT_FULL;
            GetThreadContext(th, &c);
            if (er->ExceptionCode == EXCEPTION_BREAKPOINT) {
                DWORD a = (DWORD) er->ExceptionAddress; int hit = -1;
                for (i = 0; i < nbp; i++) if (bps[i].armed && bps[i].addr == a) hit = i;
                if (hit >= 0) {
                    BP* b = &bps[hit]; DWORD n; int k, j;
                    b->hits++;
                    for (k = 0; k < b->ns; k++) if (!b->shit[k] || b->shit[k] == b->hits) slots[b->sslot[k] - 1] = regval(&c, b->sreg[k]);
                    printf("BP %08lx %d eax=%lx ebx=%lx ecx=%lx edx=%lx esi=%lx edi=%lx ebp=%lx esp=%lx", a, b->hits,
                           c.Eax, c.Ebx, c.Ecx, c.Edx, c.Esi, c.Edi, c.Ebp, c.Esp);
                    for (k = 0; k < b->nd; k++) {
                        DUMP* d = &b->d[k]; DWORD base = regval(&c, d->reg), buf[64];
                        { int q; for (q = 0; q < d->deref; q++) { DWORD p = 0; ReadProcessMemory(hp, (void*) (base + d->doffs[q]), &p, 4, &n); base = p; } }
                        memset(buf, 0, sizeof buf);
                        ReadProcessMemory(hp, (void*) (base + d->off), buf, d->n * 4, &n);
                        printf(" |%s%s%x@%lx:", d->deref ? "*" : "", d->reg, d->off, base + d->off);
                        for (j = 0; j < d->n; j++) printf(" %lx", buf[j]);
                    }
                    printf("\n");
                    for (k = 0; k < b->np; k++) if ((!b->phit[k] || b->phit[k] == b->hits) && pairok(&c, b->preg[k])) {   /* im1: cN = slot N, only when it is an operand */
                        DWORD v = b->pval[k]; WriteProcessMemory(hp, (void*) (regval(&c, b->preg[k]) + b->poff[k]), &v, 4, &n);
                        printf("POKE %08lx %d %s+%x=%lx\n", a, b->hits, b->preg[k], b->poff[k], v); }
                    WriteProcessMemory(hp, (void*) a, &b->orig, 1, &n); FlushInstructionCache(hp, (void*) a, 1);
                    b->armed = 0;
                    c.Eip = a;
                    if (b->hits < b->maxhits) { c.EFlags |= 0x100; stepping = hit; }
                    SetThreadContext(th, &c);
                }
            } else if (er->ExceptionCode == EXCEPTION_SINGLE_STEP && stepping >= 0) {
                arm(&bps[stepping]); stepping = -1;
            } else if (ev.u.Exception.dwFirstChance) {
                cont = DBG_EXCEPTION_NOT_HANDLED;
            }
            CloseHandle(th);
        }
        ContinueDebugEvent(ev.dwProcessId, ev.dwThreadId, cont);
    }
    fflush(stdout);
    return 0;
}
