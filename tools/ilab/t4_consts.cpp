// arc1 battery 4: does a NAMED constant leave a different IL footprint than the literal it folds to?
// (PS2 link map "Unreferenced symbols" + orphan .rdata constants show the original used class-static const members
// such as cWeaponThunderBall::m_XComplexity = 16, m_NumIndices = 1536; notes/workers/arc1.md.)
extern int g[64];
extern float gf[16];

const int kFileN = 16;
static const int kStatN = 16;
enum { eN = 16 };
const float kFileF = 4.5f;

struct W {
	static const int m_X;
	static const int m_Y;
	static const int m_Num;
	static const float m_F;
	static const float m_Inv;
	static const int m_Late;
	int m_a;
};
const int W::m_X = 16;
const int W::m_Y = 16;
const int W::m_Num = W::m_X * W::m_Y * 6;
const float W::m_F = 4.5f;
const float W::m_Inv = 1.0f / (W::m_X + 1);

struct Obj {
	int m_a, m_b;
};

inline void c_base(Obj* o, int x) { g[0] = x; g[1] = x + 1; }
inline void c_lit(Obj* o, int x) { g[0] = x * 16; g[1] = x + 1; }
inline void c_filek(Obj* o, int x) { g[0] = x * kFileN; g[1] = x + 1; }
inline void c_statk(Obj* o, int x) { g[0] = x * kStatN; g[1] = x + 1; }
inline void c_enum(Obj* o, int x) { g[0] = x * eN; g[1] = x + 1; }
inline void c_member(Obj* o, int x) { g[0] = x * W::m_X; g[1] = x + 1; }
inline void c_late(Obj* o, int x) { g[0] = x * W::m_Late; g[1] = x + 1; }
inline void c_lit1536(Obj* o, int x) { g[0] = x * 1536; g[1] = x + 1; }
inline void c_expr(Obj* o, int x) { g[0] = x * (16 * 16 * 6); g[1] = x + 1; }
inline void c_mexpr(Obj* o, int x) { g[0] = x * (W::m_X * W::m_Y * 6); g[1] = x + 1; }
inline void c_mnum(Obj* o, int x) { g[0] = x * W::m_Num; g[1] = x + 1; }
inline void c_sizeof(Obj* o, int x) { g[0] = x * (sizeof(Obj) * 2); g[1] = x + 1; }
inline void c_storelit(Obj* o, int x) { g[0] = 16; g[1] = x + 1; }
inline void c_storemem(Obj* o, int x) { g[0] = W::m_X; g[1] = x + 1; }
inline void c_storemexpr(Obj* o, int x) { g[0] = W::m_X + 1; g[1] = x + 1; }
inline void c_storelit17(Obj* o, int x) { g[0] = 17; g[1] = x + 1; }
inline void c_flit(Obj* o, int x) { gf[0] = gf[1] * 4.5f; g[1] = x + 1; }
inline void c_ffile(Obj* o, int x) { gf[0] = gf[1] * kFileF; g[1] = x + 1; }
inline void c_fmem(Obj* o, int x) { gf[0] = gf[1] * W::m_F; g[1] = x + 1; }
inline void c_finv(Obj* o, int x) { gf[0] = gf[1] * W::m_Inv; g[1] = x + 1; }
inline void c_fcast(Obj* o, int x) { gf[0] = gf[1] * (float) W::m_X; g[1] = x + 1; }
inline void c_fcastlit(Obj* o, int x) { gf[0] = gf[1] * 16.0f; g[1] = x + 1; }
inline void c_fdiv(Obj* o, int x) { gf[0] = gf[1] * (1.0f / W::m_X); g[1] = x + 1; }
inline void c_fdivlit(Obj* o, int x) { gf[0] = gf[1] * 0.0625f; g[1] = x + 1; }
inline void c_looplit(Obj* o, int x) { for (int i = 0; i < 16; i++) g[i] = x; g[1] = x + 1; }
inline void c_loopmem(Obj* o, int x) { for (int i = 0; i < W::m_X; i++) g[i] = x; g[1] = x + 1; }
inline void c_ifmem(Obj* o, int x) { if (W::m_X == 16) g[0] = x; g[1] = x + 1; }
inline void c_iflit(Obj* o, int x) { g[0] = x; g[1] = x + 1; }
inline void c_ifmemf(Obj* o, int x) { if (W::m_X > 20) g[0] = 5; g[0] = x; g[1] = x + 1; }

const int W::m_Late = 16;

void use(Obj* o, int x)
{
	c_base(o, x); c_lit(o, x); c_filek(o, x); c_statk(o, x); c_enum(o, x); c_member(o, x); c_late(o, x);
	c_lit1536(o, x); c_expr(o, x); c_mexpr(o, x); c_mnum(o, x); c_sizeof(o, x);
	c_storelit(o, x); c_storemem(o, x); c_storemexpr(o, x); c_storelit17(o, x);
	c_flit(o, x); c_ffile(o, x); c_fmem(o, x); c_finv(o, x); c_fcast(o, x); c_fcastlit(o, x); c_fdiv(o, x); c_fdivlit(o, x);
	c_looplit(o, x); c_loopmem(o, x); c_ifmem(o, x); c_iflit(o, x); c_ifmemf(o, x);
}
