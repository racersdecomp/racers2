// Probe pairs for `python tools/schedwhy.py --selftest` (worker cmp11). Each pair xN_a / xN_b is the same code with two
// statements in the other order; the selftest takes the scheduler log of _a, applies the statement move as a what-if
// and compares the predicted issue order with the real one of _b. Not part of the game; never linked.
struct S { int a, b, c, d; S* next; float x, y, z; int tab[8][7]; };
extern int g_n, g_m, g_k;
extern float g_f, g_g;

void x1_a(S* p, S* q) { p->a = 1; q->b = 2; g_n = p->c; }
void x1_b(S* p, S* q) { g_n = p->c; p->a = 1; q->b = 2; }

void x2_a(S* p, int row) { p->x = p->y; g_n = p->tab[row][3]; p->a = 0; p->b = 0; }
void x2_b(S* p, int row) { g_n = p->tab[row][3]; p->x = p->y; p->a = 0; p->b = 0; }

void x3_a(S* p) { p->a = 0; p->b = 1; g_n = p->d; p->c = 2; }
void x3_b(S* p) { p->a = 0; g_n = p->d; p->b = 1; p->c = 2; }

void x4_a(S* p, float s) { p->x = p->y * s; p->a = 3; g_n = p->b; }
void x4_b(S* p, float s) { p->a = 3; p->x = p->y * s; g_n = p->b; }

void x5_a(S* p, S* q) { q->a = p->a; q->b = 7; g_n = q->c + 1; p->d = 0; }
void x5_b(S* p, S* q) { q->a = p->a; g_n = q->c + 1; q->b = 7; p->d = 0; }

void x6_a(S* p, int n) { p->d = n; p->a = n * 5; g_n = p->next->b; p->c = 1; }
void x6_b(S* p, int n) { g_n = p->next->b; p->d = n; p->a = n * 5; p->c = 1; }

void x7_a(S* p, S* q) { p->d = 1; g_n = p->a; q->a = p->b; p->c = 4; }
void x7_b(S* p, S* q) { g_n = p->a; p->d = 1; p->c = 4; q->a = p->b; }

void x8_a(S* p, S* q) { p->x = 1.0f; q->y = p->z; p->a = q->a; g_n = 0; }
void x8_b(S* p, S* q) { g_n = 0; p->x = 1.0f; p->a = q->a; q->y = p->z; }

// deep5-b probes (schedwhy --selftest part 4). yN_a / yN_b: the same float expression written in place / through a
// named float local (one fp-pseudo entry more in _b): PSEUDO-ORIG must predict _b from _a's log, PSEUDO-OURS _a from
// _b's. zN_a / zN_b: a block longer than 81 entries, _b names one float early, so its first window ends one entry
// sooner: the cut what-if on _a's two windows (cut -1, pseudo inserted) must rebuild _b's windows.
struct T { int a, b, c, d; T* next; float x, y, z, w; float f[24]; };
extern T* g_t;
void y1_a(T* p, T* q) { g_n = g_t->a; p->x = q->y + q->z; p->a = 1; }
void y1_b(T* p, T* q) { g_n = g_t->a; float s = q->y + q->z; p->x = s; p->a = 1; }
void y2_a(T* p, T* q) { g_n = g_t->next->a; p->x = q->y + q->z; p->a = 1; }
void y2_b(T* p, T* q) { g_n = g_t->next->a; float s = q->y + q->z; p->x = s; p->a = 1; }
void y3_a(T* p, T* q) { g_n = g_t->next->a; p->x = q->y * g_f; p->a = 1; }
void y3_b(T* p, T* q) { g_n = g_t->next->a; float s = q->y * g_f; p->x = s; p->a = 1; }
#define ZF(i) p->f[i] = q->f[i] * k + q->f[i + 1];
#define ZREST ZF(1) ZF(2) p->a += 2; ZF(3) ZF(4) ZF(5) p->a += 5; ZF(6) ZF(7) ZF(8) p->a += 8; ZF(9) ZF(10) ZF(11) \
    p->a += 11; ZF(12) ZF(13) ZF(14) p->a += 14; ZF(15) ZF(16) ZF(17) p->a += 17; ZF(18) ZF(19)
void z1_a(T* p, T* q, float k) { ZF(0) ZREST }
void z1_b(T* p, T* q, float k) { float s = q->f[0] * k; p->f[0] = s + q->f[1]; ZREST }
