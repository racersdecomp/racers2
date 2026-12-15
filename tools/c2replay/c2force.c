/* c2force.c - used by tools/c2replay_force.py. tools/tiepredict_dbg.c plus WRITE actions on a breakpoint line:
     w<hit>:<reg>=<hex>           at that hit of the breakpoint set the register (eax ebx ecx edx esi edi)
     w<hit>:abs+<hexaddr>=<hex>   at that hit write the 32-bit value at the absolute address
     w<hit>:mcx+<hexoff>=<hex>    at that hit write the 32-bit value at [ecx+off] (max mbx mcx mdx msi mdi; spl1)
     w<hit>:pcx+<o1>+..+<on>=<hex> op32: pointer chain, write at [[ecx+o1]+..]+on (up to 4 derefs; pax..pdi)
     L<hit>                      at that hit walk c2's instruction list of the function record in ecx (local pass entry
                                 0x107336f4: first = [[[ecx+8]]+0x1c], next = +0) and print "REC idx addr w0..w11"
     M<hit>:<x>:<w>              at that hit unlink list record x and relink it after record w (indexes as printed by L;
                                 +0 = next; +0xc = prev is fixed too when every record links back) (xr4, ilreorder)
     D<hit>:<x>                  unlink record x only (xr5; no operand rewrite)
     G<hit>:<x>                  MERGE (xr6): record x is a copy `dst = src` (+0x18 src node, +0x1c dst node); unlink it
                                 and overwrite every later operand node (record slots +0x14..+0x20 and their +0 chains)
                                 that names the same value as dst (kind and +0x14 symbol equal) with src's node words.
                                 Logged as "MERGE x sym S rewrites N" + one "MREW rec node" line per rewrite.
     A<hit>                      op71 GATE: at that hit of this breakpoint set the global gate ON; at any other hit of
                                 this breakpoint set it OFF (put it on the per-function start breakpoint with the hit
                                 numbers of ONE function's starts, so N actions only act inside that function)
     R                           op71: every hit of this breakpoint while the gate is ON counts one priority ROUND
                                 (put it on the priority-pass entry 0x10724b25; integer class edx = 0 only); reset when the gate turns ON
     N<blk>:<delta>[:<r0>-<r1>]  op71 BLOCK N_b FORCE (put it on 0x10724c72, after `imul esi,w`: esi = N_b x w, ebp =
                                 block, [esp+0x24] = w): while the gate is ON and the round is in r0..r1 (default all),
                                 at every hit whose block number (ebp+0x6c low word) is blk: esi += delta x w. Every
                                 range referenced in the block then gains delta x w x cost, every range live through it
                                 loses delta x w (= one more / fewer distinct value in that block, as c2 counts it)
     C<line>:<d>[:<value>][@r0[-r1]]  op72 (@ = integer rounds r0..r1 only, numbered as regprio prints them) PER-REFERENCE CONSTANT COST FORCE (put it on REFD 0x1072508d and REFU 0x107252fe,
                                 just after c2 added cost x w to the range's benefit +0x3c and cost to +0x18): while the
                                 gate is ON (integer class), at every counted reference whose source line (relative;
                                 REFD [edi+0x10], REFU [[esp+0x14]+0x10], low word) is <line> and whose range is a
                                 CONSTANT (symbol kind 0xd; of that value if given): +0x3c += d x w, +0x18 += d, i.e.
                                 that constant use costs d more (G14 / DIST-REF-PER-USE-COST), in every round
     K<line>:<ret>[:<value>][@r0[-r1]][/pcg]  op73 COST-FUNCTION RETURN FORCE (put it on FUN_10725751's entry 0x10725751;
                                 put KR on the callers' return addresses): while the gate is ON, a call whose instruction
                                 (ecx) has source line <line> ([ecx+0x10] low word, relative) and whose symbol (edx) is a
                                 constant (kind 0xd; of that value if given) RETURNS <ret> instead of what c2 computes.
                                 Caller sites: p = priority REFD/REFU (0x10725064 / 0x107252d9; @rounds apply here only),
                                 c = copy benefit FUN_10722646 (0x1072268b), g = G16 register sum FUN_10738c8a
                                 (0x1073923d); default all three. Unlike C (which adds to the benefit after the fact) this
                                 moves every consumer of the cost, including the splitter's copy-benefit test
     KL                          op73: on 0x10725751: log every gated call "KLOG line op site kind value" (with K or alone)
     KM<line>[:<value>]          op73: on 0x107257ce (just after FUN_10725751 sets flag 0x80 on the other operand node esi,
                                 the mark CUT-AT-ENTRY-COPY FUN_1073df72 tests): log "KMARK line node"; with <line> given,
                                 UNDO the mark for calls on that line (and constant value) = the instruction is no cut point
     KR                          op73: on a caller return address: if the pending K call returns here, eax := forced value
     F<kind>#<id>:<blk>:<dcost>:<nref>[@r0[-r1]]  op113 PER-RANGE REFERENCE FORCE (put it on PRIO_DIES 0x1072540e,
                                 PRIO_LIVE 0x10725430 and PRIO_THRU 0x1072545b; esp/ebp are the priority pass's frame:
                                 ebp = block, [esp+0x24] = w = 2^depth): while the gate is ON (integer class, rounds
                                 r0..r1), for every range record eax whose symbol ([eax]+4 low byte = kind, [eax]+0x1c =
                                 number; any split piece of it) is accounted in block <blk>: as if it had <nref> more
                                 counted references there costing <dcost> in total (2 per variable reference). Referenced
                                 (DIES / LIVE): block cost [eax+0x18] += dcost before c2 multiplies it by N_b x w.
                                 Live-through (THRU): [eax+0xc] += esi x (dcost + 1) before c2's `sub [eax+0xc],esi`, i.e.
                                 the penalty becomes the referenced term. Both: benefit +0x3c += dcost x w, refs +0x24 +=
                                 nref. N_b of the block is NOT moved (combine with N<blk>:+1 when the range was not
                                 referenced there: a new value in the block)
     T<hit>                     with L: also print "TREE idx |slot {node: w1..w5 > child}" operand trees (+0 chains)
   A write is logged as "WRITE addr hit target old new". Everything else as the original:
   (copy of cmp4's scratch p/dbg.c). Env DBG_OUT=<file>: log to that file.
   Register name "abs" = 0 (absolute addresses: abs+0x10799620:4); up to six derefs: [[[reg+a]+b]+c]+off:n.
   Minimal 32-bit breakpoint logger (build with VC6 cl: cl -nologo dbg.c).
   usage: dbg.exe <bpfile> <cmdline...>
   bpfile lines: <hexaddr> [maxhits] [dump spec ...]
     dump spec: REG+OFF:N  -> print N dwords at (reg + off), e.g. ecx+0:16, esp+4:4, [esp+4]+0:16 (one deref)
   Breakpoints are armed when a DLL loads (addresses are absolute VAs) and on start.
   Output: one line per hit: "BP addr hit# eax=.. ebx=.. ... | dumps" */
#include <windows.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define MAXBP 256
#define MAXD 520
#define MAXDEREF 6
typedef struct { char reg[4]; int deref; int doffs[MAXDEREF]; int off; int n; } DUMP;
#define MAXW 16
typedef struct { int hit; char reg[4]; DWORD addr; DWORD val; int nch; DWORD ch[4]; } WR;   /* op32: ch = pointer chain */
typedef struct { DWORD addr; BYTE orig; int armed; int hits; int maxhits; int nd; DUMP d[MAXD]; int sslot; char sreg[4]; int shit; int nw; WR w[MAXW];
                 int lhit; int thit; int kblk; int ksr; int nm; int mhit[MAXW], mx[MAXW], mw[MAXW];
                 int na; int ahit[MAXW]; int rcount; int nn; int nblk[MAXW], ndel[MAXW], nr0[MAXW], nr1[MAXW];   /* op71 */
                 int nc; int cln[MAXW], cdel[MAXW], chasv[MAXW], cr0[MAXW], cr1[MAXW]; DWORD cval[MAXW];   /* op72 */
                 int nk; int kln[MAXW], kret[MAXW], khasv[MAXW], kr0[MAXW], kr1[MAXW], ksite[MAXW]; DWORD kval[MAXW]; int kr, kl, km, kmn;
                 int kmln[MAXW], kmhasv[MAXW]; DWORD kmval[MAXW];   /* op73 */
                 int nf; int fkind[MAXW], fblk[MAXW], fcost[MAXW], fnref[MAXW], fr0[MAXW], fr1[MAXW]; DWORD fid[MAXW]; } BP;   /* op113 */
static HANDLE hp;
#define MAXREC 4000
static DWORD recs[MAXREC];
static int nrec;
static DWORD rd(DWORD a) { DWORD v = 0, n; ReadProcessMemory(hp, (void*) a, &v, 4, &n); return v; }
static void wr32(DWORD a, DWORD v) { DWORD n, old = rd(a); WriteProcessMemory(hp, (void*) a, &v, 4, &n); printf("WRITE list %lx %lx %lx\n", a, old, v); }
static void walk(DWORD fr) {
    DWORD p = rd(rd(rd(fr + 8)) + 0x1c);
    nrec = 0;
    while (p && nrec < MAXREC) { recs[nrec++] = p; p = rd(p); }
}
static int hasprev(void) { int i; for (i = 1; i < nrec; i++) if (rd(recs[i] + 0xc) != recs[i - 1]) return 0; return nrec > 1; }
static int vnode(DWORD p) { DWORD k; if (p < 0x10000) return 0; k = rd(p + 4); return k >= 0x100 && k < 0x1c0; }
static void ptree(DWORD p, int dep) {
    int q; if (!vnode(p) || dep > 6) { printf(" -"); return; }
    printf(" {%lx:", p); for (q = 1; q < 6; q++) printf(" %lx", rd(p + 4 * q));
    if (rd(p)) { printf(" >"); ptree(rd(p), dep + 1); }
    printf("}");
}
static int nrew;
static void mrew(DWORD p, DWORD dst, DWORD src, int ri, int dep) {
    int q;
    if (!vnode(p) || dep > 6) return;
    if (p != dst && p != src && rd(p + 4) == rd(dst + 4) && rd(p + 0x14) == rd(dst + 0x14)) {   /* +0xc is a def count on defs (0 on uses): not compared */
        DWORD n0 = rd(p);
        for (q = 1; q < 6; q++) wr32(p + 4 * q, rd(src + 4 * q));
        if (!vnode(n0) && rd(src)) wr32(p, rd(src));   /* src carries a child (memory operand): share it */
        printf("MREW %d %lx\n", ri, p); nrew++;
        return;
    }
    mrew(rd(p), dst, src, ri, dep + 1);
}
static DWORD slots[10];
static int g_gate, g_round, g_cls;   /* op71 */
static int g_kpend, g_kret; static DWORD g_kra, g_kins, g_ksym;   /* op73: pending cost-function return force */
static BP bps[MAXBP];
static int nbp;
typedef HANDLE (WINAPI *OT)(DWORD, BOOL, DWORD);
static OT pOpenThread;

static DWORD regval(CONTEXT* c, const char* r) {
    if (!strcmp(r, "eax")) return c->Eax; if (!strcmp(r, "ebx")) return c->Ebx;
    if (!strcmp(r, "ecx")) return c->Ecx; if (!strcmp(r, "edx")) return c->Edx;
    if (!strcmp(r, "esi")) return c->Esi; if (!strcmp(r, "edi")) return c->Edi;
    if (!strcmp(r, "ebp")) return c->Ebp; if (!strcmp(r, "esp")) return c->Esp;
    if (r[0] == 's' && r[1] >= '0' && r[1] <= '9') return slots[r[1] - '0'];
    if (!strcmp(r, "abs")) return 0;
    return 0;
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
            if (t[0] == 'w' && strchr(t, ':') && strchr(t, '=')) {
                WR* w = &b->w[b->nw < MAXW ? b->nw++ : MAXW - 1]; char* q = strchr(t, ':') + 1;
                memset(w, 0, sizeof *w); w->hit = atoi(t + 1); strncpy(w->reg, q, 3);
                if (!strcmp(w->reg, "abs") || w->reg[0] == 'm') w->addr = strtoul(q + 4, 0, 16);
                if (w->reg[0] == 'p') {   /* op32: pcx+20+0+8 = write at [[ecx+0x20]+0]+8 (chain of up to 4 derefs) */
                    char* r = q + 3;
                    while (*r == '+' && w->nch < 4) { w->ch[w->nch++] = strtoul(r + 1, &r, 16); }
                    if (w->nch) w->addr = w->ch[--w->nch];
                }
                w->val = strtoul(strchr(t, '=') + 1, 0, 16);
            }
            else if (t[0] == 'A' && t[1] >= '0' && t[1] <= '9') { if (b->na < MAXW) b->ahit[b->na++] = atoi(t + 1); }   /* op71 */
            else if (!strcmp(t, "R")) b->rcount = 1;                                                                     /* op71 */
            else if (t[0] == 'N' && t[1] >= '0' && t[1] <= '9' && strchr(t, ':') && b->nn < MAXW) {                     /* op71 */
                char* q = strchr(t, ':') + 1; char* r;
                b->nblk[b->nn] = atoi(t + 1); b->ndel[b->nn] = (int) strtol(q, &r, 10);
                b->nr0[b->nn] = 1; b->nr1[b->nn] = 1000000;
                if (*r == ':') { b->nr0[b->nn] = atoi(r + 1); r = strchr(r, '-'); b->nr1[b->nn] = r ? atoi(r + 1) : b->nr0[b->nn]; }
                b->nn++;
            }
            else if (t[0] == 'C' && t[1] >= '0' && t[1] <= '9' && strchr(t, ':') && b->nc < MAXW) {                     /* op72 */
                char* q = strchr(t, ':') + 1; char* r;
                b->cln[b->nc] = atoi(t + 1); b->cdel[b->nc] = (int) strtol(q, &r, 10); b->chasv[b->nc] = 0;
                b->cr0[b->nc] = 1; b->cr1[b->nc] = 1000000;
                if (*r == ':') { b->chasv[b->nc] = 1; b->cval[b->nc] = (DWORD) strtol(r + 1, &r, 10); }
                if (*r == '@') { b->cr0[b->nc] = (int) strtol(r + 1, &r, 10); b->cr1[b->nc] = *r == '-' ? atoi(r + 1) : b->cr0[b->nc]; }
                b->nc++;
            }
            else if (t[0] == 'K' && t[1] >= '0' && t[1] <= '9' && strchr(t, ':') && b->nk < MAXW) {                     /* op73 */
                char* q = strchr(t, ':') + 1; char* r; int k2 = b->nk;
                b->kln[k2] = atoi(t + 1); b->kret[k2] = (int) strtol(q, &r, 10); b->khasv[k2] = 0;
                b->kr0[k2] = 1; b->kr1[k2] = 1000000; b->ksite[k2] = 7;
                if (*r == ':') { b->khasv[k2] = 1; b->kval[k2] = (DWORD) strtol(r + 1, &r, 10); }
                if (*r == '@') { b->kr0[k2] = (int) strtol(r + 1, &r, 10); b->kr1[k2] = *r == '-' ? (int) strtol(r + 1, &r, 10) : b->kr0[k2]; }
                if (*r == '/') { b->ksite[k2] = (strchr(r, 'p') ? 1 : 0) | (strchr(r, 'c') ? 2 : 0) | (strchr(r, 'g') ? 4 : 0); }
                b->nk++;
            }
            else if (t[0] == 'F' && strchr(t, '#') && strchr(t, ':') && b->nf < MAXW) {                     /* op113 */
                char* r; int k2 = b->nf;
                b->fkind[k2] = (int) strtol(t + 1, &r, 16); b->fid[k2] = (DWORD) strtoul(r + 1, &r, 16);
                b->fblk[k2] = (int) strtol(r + 1, &r, 10); b->fcost[k2] = (int) strtol(r + 1, &r, 10);
                b->fnref[k2] = *r == ':' ? (int) strtol(r + 1, &r, 10) : 0;
                b->fr0[k2] = 1; b->fr1[k2] = 1000000;
                if (*r == '@') { b->fr0[k2] = (int) strtol(r + 1, &r, 10); b->fr1[k2] = *r == '-' ? atoi(r + 1) : b->fr0[k2]; }
                b->nf++;
            }
            else if (!strcmp(t, "KR")) b->kr = 1;
            else if (!strcmp(t, "KL")) b->kl = 1;
            else if (t[0] == 'K' && t[1] == 'M') {
                b->km = 1;
                if (t[2] >= '0' && t[2] <= '9' && b->kmn < MAXW) {
                    char* r; b->kmln[b->kmn] = (int) strtol(t + 2, &r, 10); b->kmhasv[b->kmn] = 0;
                    if (*r == ':') { b->kmhasv[b->kmn] = 1; b->kmval[b->kmn] = (DWORD) strtol(r + 1, &r, 10); }
                    b->kmn++;
                }
            }                                                                        /* op73 */
            else if (t[0] == 'L' && t[1] >= '0' && t[1] <= '9') b->lhit = atoi(t + 1);
            else if (t[0] == 'T' && t[1] >= '0' && t[1] <= '9') b->thit = atoi(t + 1);
            else if (!strcmp(t, "Kblk")) b->kblk = 1;      /* gpush1: every hit, walk the block list of fn=[esp+0x10] */
            else if (!strcmp(t, "Ksr")) b->ksr = 1;        /* gpush1: every hit, save/restore arrays at esp+0x20 / esp+0x44 */
            else if (t[0] == 'G' && strchr(t, ':') && b->nm < MAXW) {   /* G<hit>:<x> = merge copy record x (mw -2) */
                b->mhit[b->nm] = atoi(t + 1); b->mx[b->nm] = atoi(strchr(t, ':') + 1); b->mw[b->nm] = -2; b->nm++;
            }
            else if (t[0] == 'D' && strchr(t, ':') && b->nm < MAXW) {   /* D<hit>:<x> = unlink record x (mw -1) */
                b->mhit[b->nm] = atoi(t + 1); b->mx[b->nm] = atoi(strchr(t, ':') + 1); b->mw[b->nm] = -1; b->nm++;
            }
            else if (t[0] == 'M' && strchr(t, ':') && b->nm < MAXW) {
                char* q = strchr(t, ':'); b->mhit[b->nm] = atoi(t + 1); b->mx[b->nm] = atoi(q + 1);
                b->mw[b->nm] = atoi(strchr(q + 1, ':') + 1); b->nm++;
            }
            else if (t[0] == 's' && t[2] == '=') { b->sslot = t[1] - '0' + 1; strncpy(b->sreg, t + 3, 3); b->shit = strchr(t, '@') ? atoi(strchr(t, '@') + 1) : 0; }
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
                    if (b->sslot && (!b->shit || b->shit == b->hits)) slots[b->sslot - 1] = regval(&c, b->sreg);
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
                    if (b->na) {   /* op71 gate */
                        int on = 0; for (k = 0; k < b->na; k++) if (b->ahit[k] == b->hits) on = 1;
                        if (on && !g_gate) g_round = 0;
                        g_gate = on;
                    }
                    if (b->rcount && g_gate) { g_cls = (int) c.Edx; if (!g_cls) g_round++; }   /* integer-class rounds only, as regprio numbers them */
                    if (b->nn && g_gate && !g_cls) {   /* op71 block N_b force (integer class) */
                        int blk = (int) (short) (rd(c.Ebp + 0x6c) & 0xffff); DWORD w = rd(c.Esp + 0x24);
                        for (k = 0; k < b->nn; k++) if (b->nblk[k] == blk && g_round >= b->nr0[k] && g_round <= b->nr1[k]) {
                            DWORD old = c.Esi; c.Esi += (DWORD) (b->ndel[k] * (int) w);
                            printf("WRITE %08lx %d NB blk %d round %d w %lu esi %lx %lx\n", a, b->hits, blk, g_round, w, old, c.Esi);
                        }
                    }
                    if (b->nc && g_gate && !g_cls) {   /* op72 per-reference constant cost force */
                        DWORD ins = b->addr == 0x1072508d ? c.Edi : rd(c.Esp + 0x14);
                        int ln = (int) (rd(ins + 0x10) & 0xffff); DWORD sym = rd(c.Esi), w = rd(c.Esp + 0x24);
                        int kind = (int) (rd(sym + 4) & 0xff); DWORD val = rd(rd(sym + 0x28) + 0x18);
                        for (k = 0; k < b->nc; k++) if (b->cln[k] == ln && kind == 0xd && (!b->chasv[k] || b->cval[k] == val) && g_round >= b->cr0[k] && g_round <= b->cr1[k]) {
                            DWORD ob = rd(c.Esi + 0x3c), oc = rd(c.Esi + 0x18);
                            DWORD nb = ob + (DWORD) (b->cdel[k] * (int) w), nc2 = oc + (DWORD) b->cdel[k];
                            WriteProcessMemory(hp, (void*) (c.Esi + 0x3c), &nb, 4, &n);
                            WriteProcessMemory(hp, (void*) (c.Esi + 0x18), &nc2, 4, &n);
                            printf("WRITE %08lx %d COST line %d round %d const %ld w %lu ben %lx %lx\n", a, b->hits, ln, g_round, (long) val, w, ob, nb);
                        }
                    }
                    if (b->nf && g_gate && !g_cls) {   /* op113 per-range reference force */
                        DWORD sym = rd(c.Eax), w = rd(c.Esp + 0x24); int kind = (int) (rd(sym + 4) & 0xff); DWORD id = rd(sym + 0x1c);
                        int blk = (int) (short) (rd(c.Ebp + 0x6c) & 0xffff);
                        for (k = 0; k < b->nf; k++) if (b->fkind[k] == kind && b->fid[k] == id && b->fblk[k] == blk && g_round >= b->fr0[k] && g_round <= b->fr1[k]) {
                            DWORD ob = rd(c.Eax + 0x3c), v; int thru = b->addr == 0x1072545b;
                            if (thru) { DWORD op = rd(c.Eax + 0xc); v = op + c.Esi * (DWORD) (b->fcost[k] + 1);
                                        WriteProcessMemory(hp, (void*) (c.Eax + 0xc), &v, 4, &n); }
                            else { v = rd(c.Eax + 0x18) + (DWORD) b->fcost[k]; WriteProcessMemory(hp, (void*) (c.Eax + 0x18), &v, 4, &n); }
                            v = ob + (DWORD) (b->fcost[k] * (int) w); WriteProcessMemory(hp, (void*) (c.Eax + 0x3c), &v, 4, &n);
                            v = rd(c.Eax + 0x24) + (DWORD) b->fnref[k]; WriteProcessMemory(hp, (void*) (c.Eax + 0x24), &v, 4, &n);
                            printf("WRITE %08lx %d REFS k%x#%lx blk %d round %d %s nb_w %lu w %lu cost +%d ben %lx %lx\n", a, b->hits, kind, id, blk, g_round,
                                   thru ? "thru" : "ref", c.Esi, w, b->fcost[k], ob, ob + (DWORD) (b->fcost[k] * (int) w));
                        }
                    }
                    if (b->nk || b->kl) {   /* op73: FUN_10725751 entry: decide whether this call's return is forced */
                        DWORD ra = rd(c.Esp); int site = (ra == 0x10725064 || ra == 0x107252d9) ? 1 : ra == 0x1072268b ? 2 : ra == 0x1073923d ? 4 : 0;
                        g_kpend = 0; g_kins = c.Ecx; g_ksym = c.Edx;
                        if (b->kl && g_gate)
                            printf("KLOG line %d op %lx site %c round %d kind %lx const %ld sym %lx\n", (int) (rd(c.Ecx + 0x10) & 0xffff), rd(c.Ecx + 4),
                                   site == 1 ? 'p' : site == 2 ? 'c' : site == 4 ? 'g' : '?', g_round, rd(c.Edx + 4) & 0xff, (long) rd(rd(c.Edx + 0x28) + 0x18), c.Edx);
                        if (g_gate && site) {
                            int ln = (int) (rd(c.Ecx + 0x10) & 0xffff); int kind = (int) (rd(c.Edx + 4) & 0xff);
                            DWORD val = rd(rd(c.Edx + 0x28) + 0x18);
                            for (k = 0; k < b->nk; k++) if (b->kln[k] == ln && kind == 0xd && (b->ksite[k] & site) && (!b->khasv[k] || b->kval[k] == val)
                                                         && (site != 1 || (!g_cls && g_round >= b->kr0[k] && g_round <= b->kr1[k]))) {
                                g_kpend = 1; g_kret = b->kret[k]; g_kra = ra;
                                printf("KCALL %08lx %d line %d site %c round %d const %ld\n", a, b->hits, ln, site == 1 ? 'p' : site == 2 ? 'c' : 'g', g_round, (long) val);
                            }
                        }
                    }
                    if (b->km && g_gate) {   /* op73: FUN_10725751 just set flag 0x80 on node esi */
                        int ln = (int) (rd(g_kins + 0x10) & 0xffff); DWORD val = rd(rd(g_ksym + 0x28) + 0x18); int undo = 0;
                        for (k = 0; k < b->kmn; k++) if (b->kmln[k] == ln && (!b->kmhasv[k] || b->kmval[k] == val)) undo = 1;
                        printf("KMARK line %d op %lx round %d node %lx sym %lx const %ld%s\n", ln, rd(g_kins + 4), g_round, c.Esi, rd(c.Esi + 0x14), (long) val, undo ? " UNDO" : "");
                        if (undo) { DWORD v = rd(c.Esi + 0x10) & ~0x8000u; WriteProcessMemory(hp, (void*) (c.Esi + 0x10), &v, 4, &n);
                                    printf("WRITE %08lx %d KUNMARK line %d node %lx\n", a, b->hits, ln, c.Esi); }
                    }
                    if (b->kr && g_kpend && a == g_kra) {   /* op73: the forced return */
                        printf("WRITE %08lx %d KRET round %d eax %lx %x\n", a, b->hits, g_round, c.Eax, g_kret);
                        c.Eax = (DWORD) g_kret; g_kpend = 0;
                    }
                    for (k = 0; k < b->nw; k++) {
                        WR* w = &b->w[k]; DWORD old = 0, *r = 0;
                        if (w->hit != b->hits) continue;
                        if (w->reg[0] == 'p') {   /* op32: pointer chain */
                            DWORD rb = w->reg[1] == 'a' ? c.Eax : (w->reg[1] == 'b' && w->reg[2] == 'p') ? c.Ebp : w->reg[1] == 'b' ? c.Ebx : w->reg[1] == 'c' ? c.Ecx :
                                       w->reg[1] == 's' ? c.Esi : w->reg[2] == 'i' ? c.Edi : c.Edx;
                            int q2; for (q2 = 0; q2 < w->nch; q2++) { DWORD pp = 0; ReadProcessMemory(hp, (void*) (rb + w->ch[q2]), &pp, 4, &n); rb = pp; }
                            ReadProcessMemory(hp, (void*) (rb + w->addr), &old, 4, &n);
                            WriteProcessMemory(hp, (void*) (rb + w->addr), &w->val, 4, &n);
                        } else
                        if (w->reg[0] == 'm') {   /* memory at register + offset: mcx+c = [ecx+0xc] */
                            DWORD rb = w->reg[1] == 'a' ? c.Eax : (w->reg[1] == 'b' && w->reg[2] == 'p') ? c.Ebp /* mbp (fr1) */ : w->reg[1] == 'b' ? c.Ebx : w->reg[1] == 'c' ? c.Ecx :
                                       w->reg[1] == 's' ? c.Esi : w->reg[2] == 'i' ? c.Edi : c.Edx;
                            ReadProcessMemory(hp, (void*) (rb + w->addr), &old, 4, &n);
                            WriteProcessMemory(hp, (void*) (rb + w->addr), &w->val, 4, &n);
                        } else if (!strcmp(w->reg, "abs")) {
                            ReadProcessMemory(hp, (void*) w->addr, &old, 4, &n);
                            WriteProcessMemory(hp, (void*) w->addr, &w->val, 4, &n);
                        } else {
                            if (!strcmp(w->reg, "eax")) r = &c.Eax; else if (!strcmp(w->reg, "ebx")) r = &c.Ebx;
                            else if (!strcmp(w->reg, "ecx")) r = &c.Ecx; else if (!strcmp(w->reg, "edx")) r = &c.Edx;
                            else if (!strcmp(w->reg, "esi")) r = &c.Esi; else if (!strcmp(w->reg, "edi")) r = &c.Edi;
                            if (r) { old = *r; *r = w->val; }
                        }
                        printf("WRITE %08lx %d %s%lx %lx %lx\n", a, b->hits, w->reg, w->addr, old, w->val);
                    }
                    for (k = 0; k < b->nm; k++) {
                        int x = b->mx[k], wi = b->mw[k], pv;
                        if (b->mhit[k] != b->hits) continue;
                        walk(c.Ecx); pv = hasprev();
                        if (wi == -2) {   /* G: merge copy record x into its readers */
                            DWORD src, dst; int r2, o;
                            if (x <= 0 || x >= nrec) { printf("MERGE bad %d of %d\n", x, nrec); continue; }
                            src = rd(recs[x] + 0x18); dst = rd(recs[x] + 0x1c);
                            if (!vnode(src) || !vnode(dst)) { printf("MERGE bad nodes %d\n", x); continue; }
                            nrew = 0;
                            for (r2 = x + 1; r2 < nrec; r2++)
                                for (o = 0x14; o <= 0x20; o += 4) mrew(rd(recs[r2] + o), dst, src, r2, 0);
                            wr32(recs[x - 1], x + 1 < nrec ? recs[x + 1] : 0);
                            if (pv && x + 1 < nrec) wr32(recs[x + 1] + 0xc, recs[x - 1]);
                            printf("MERGE %d sym %lx rewrites %d prev=%d\n", x, rd(dst + 0x14), nrew, pv);
                            continue;
                        }
                        if (wi == -1) {   /* D: unlink only */
                            if (x <= 0 || x >= nrec) { printf("DROP bad %d of %d\n", x, nrec); continue; }
                            wr32(recs[x - 1], x + 1 < nrec ? recs[x + 1] : 0);
                            if (pv && x + 1 < nrec) wr32(recs[x + 1] + 0xc, recs[x - 1]);
                            printf("DROP %d prev=%d\n", x, pv);
                            continue;
                        }
                        if (x <= 0 || x >= nrec || wi < 0 || wi >= nrec || wi == x || wi == x - 1) { printf("MOVE bad %d %d of %d\n", x, wi, nrec); continue; }
                        wr32(recs[x - 1], x + 1 < nrec ? recs[x + 1] : 0);
                        if (pv && x + 1 < nrec) wr32(recs[x + 1] + 0xc, recs[x - 1]);
                        wr32(recs[x], wi + 1 < nrec ? recs[wi + 1] : 0);
                        if (pv) wr32(recs[x] + 0xc, recs[wi]);
                        if (pv && wi + 1 < nrec) wr32(recs[wi + 1] + 0xc, recs[x]);
                        wr32(recs[wi], recs[x]);
                        printf("MOVE %d after %d prev=%d\n", x, wi, pv);
                    }
                    if (b->kblk) {   /* gpush1: BLK addr idx mask2c m38 m3c first1c last20 | preds | succs */
                        DWORD bl = rd(rd(rd(c.Esp + 0x10) + 8)); int nb = 0;
                        while (bl && nb < 2000) {
                            DWORD e; int ne;
                            printf("BLK %lx %d %lx %lx %lx %lx %lx |", bl, (int) (short) (rd(bl + 0x6c) & 0xffff), rd(bl + 0x2c), rd(bl + 0x38), rd(bl + 0x3c), rd(bl + 0x1c), rd(bl + 0x20));
                            for (e = rd(bl + 8), ne = 0; e && ne < 200; e = rd(e + 4), ne++) printf(" %lx", rd(e + 8));
                            printf(" |");
                            for (e = rd(bl + 0xc), ne = 0; e && ne < 200; e = rd(e), ne++) printf(" %lx", rd(e + 0xc));
                            {   /* source lines of the block's instructions: first .. last record, line = [rec+0x10] & 0xffff */
                                DWORD ip = rd(bl + 0x1c), last = rd(bl + 0x20); int lo = 0, hi = 0, ni = 0;
                                while (ip && ni < 2000) {
                                    int ln = (int) (rd(ip + 0x10) & 0xffff);
                                    if (ln && ln < 60000) { if (!lo || ln < lo) lo = ln; if (ln > hi) hi = ln; }
                                    if (ip == last) break;
                                    ip = rd(ip); ni++;
                                }
                                printf(" | x68=%lx L%d-%d\n", rd(bl + 0x68), lo, hi);
                            }
                            bl = rd(bl); nb++;
                        }
                    }
                    if (b->ksr) {    /* gpush1: SR kind reg (edge block) ... */
                        int r2, kd;
                        for (kd = 0; kd < 2; kd++) for (r2 = 4; r2 <= 8; r2++) {
                            DWORD q = rd(c.Esp + (kd ? 0x44 : 0x20) + 4 * r2); int nn = 0;
                            printf("SR %s %d", kd ? "restore" : "save", r2);
                            while (q && nn < 50) { printf(" (%lx %lx)", rd(q), rd(q + 4)); q = rd(q + 8); nn++; }
                            printf("\n");
                        }
                    }
                    if (b->lhit == b->hits) {   /* list dump AFTER the moves/drops (so a list of a moved list can be taken) */
                        walk(c.Ecx);
                        printf("LIST %d records prev-linked=%d\n", nrec, hasprev());
                        for (k = 0; k < nrec; k++) {
                            DWORD buf[12]; memset(buf, 0, sizeof buf); ReadProcessMemory(hp, (void*) recs[k], buf, sizeof buf, &n);
                            printf("REC %d %lx", k, recs[k]); for (j = 0; j < 12; j++) printf(" %lx", buf[j]);
                            for (j = 6; j < 8; j++) {   /* the operand nodes at +0x18 and +0x1c */
                                DWORD o[6]; int q; memset(o, 0, sizeof o);
                                if (buf[j]) ReadProcessMemory(hp, (void*) buf[j], o, sizeof o, &n);
                                printf(" |"); for (q = 0; q < 6; q++) printf(" %lx", o[q]);
                            }
                            printf("\n");
                            if (b->thit == b->hits) {
                                int o; printf("TREE %d", k);
                                for (o = 0x14; o <= 0x20; o += 4) { printf(" |%x", o); ptree(rd(recs[k] + o), 0); }
                                printf("\n");
                            }
                        }
                    }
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
