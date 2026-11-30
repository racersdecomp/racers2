// inv1 battery 2: which eliminated constructs are INLINE CANDIDATE SITES (nested-share divisor, vc6_inlining p3/p10).
// O is free (<= 40) and wraps I (12 + 9*31 = ~291). In a small caller (budget 1000) I is inlined while
// 291 <= 1000 / (1 + later sites): with 0-2 later sites inline, with 3+ a call. Each s_x puts THREE copies of a
// construct after O(a): `call I` left in s_x  <=>  the construct is a candidate site.
extern int g[64];
extern int gb[200];
const int kDebug = 0;
void Print(const char*, ...);
void Fatal(const char*, ...);
int Query(int);
#define S4(k) gb[k] = x + k; gb[k + 1] = x + k + 1; gb[k + 2] = x + k + 2; gb[k + 3] = x + k + 3;
inline void I(int x) { S4(0) S4(4) S4(8) S4(12) S4(16) S4(20) S4(24) gb[28] = x; gb[29] = x; gb[30] = x; }
inline void O(int x) { I(x); }

inline void Empty() {}
inline void EmptyArg(int) {}
inline int Identity(int x) { return x; }
inline void EmptyVar(const char*, ...) {}
struct Scope { Scope() {} ~Scope() {} };
struct ScopeC { ScopeC() {} };
struct ScopeD { ~ScopeD() {} };
struct Pod { int a, b; };
struct Vec { float x, y, z; Vec() {} Vec(float a, float b, float c) : x(a), y(b), z(c) {} };
struct VecP { float x, y, z; };
struct Obj {
	int m_a, m_b;
	void DebugCheck() const {}
	int GetA() const { return m_a; }
	virtual void V() {}
};
struct Der : Obj { virtual void V() { Obj::V(); } void W() { Obj::V(); Obj::V(); Obj::V(); } };
inline void NestedEmpty() { Empty(); }
#define TRACE0 1 ? (void) 0 : Print
inline void TraceI(const char*, ...) {}
#define TRACE1 1 ? (void) 0 : TraceI

void s_none(int a) { O(a); }
void s_two(int a) { O(a); Empty(); Empty(); }
void s_three(int a) { O(a); Empty(); Empty(); Empty(); }
void s_emptyarg(int a) { O(a); EmptyArg(a); EmptyArg(a); EmptyArg(a); }
void s_identity(int a) { O(a); g[0] = Identity(a); g[1] = Identity(a); g[2] = Identity(a); }
void s_emptyvar(int a) { O(a); EmptyVar("a"); EmptyVar("a"); EmptyVar("a"); }
void s_scope(int a) { O(a); { Scope s; } g[0] = a; }                       // ctor + dtor = 2 sites? (+0)
void s_scope2(int a) { O(a); { Scope s; } { Scope t; } g[0] = a; }         // 4 sites?
void s_scopec(int a) { O(a); ScopeC s; ScopeC t; ScopeC u; }
void s_scoped(int a) { O(a); { ScopeD s; } { ScopeD t; } { ScopeD u; } }
void s_pod(int a) { O(a); Pod p; Pod q; Pod r; }
void s_vec(int a) { O(a); Vec p; Vec q; Vec r; }
void s_vecp(int a) { O(a); VecP p; VecP q; VecP r; }
void s_member(Obj* o, int a) { O(a); o->DebugCheck(); o->DebugCheck(); o->DebugCheck(); }
void s_getstmt(Obj* o, int a) { O(a); o->GetA(); o->GetA(); o->GetA(); }
void s_basevirt(Der* o, int a) { O(a); o->W(); }                            // 1 site + 3 nested
void s_basevirt3(Der* o, int a) { O(a); o->Obj::V(); o->Obj::V(); o->Obj::V(); }
void s_if0(int a) { O(a); if (0) { Empty(); Empty(); Empty(); } }
void s_ifk(int a) { O(a); if (kDebug) { Empty(); Empty(); Empty(); } }
void s_if0ext(int a) { O(a); if (0) { Print("a"); Print("a"); Print("a"); } }
void s_trace0(int a) { O(a); TRACE0("a"); TRACE0("a"); TRACE0("a"); }
void s_trace1(int a) { O(a); TRACE1("a"); TRACE1("a"); TRACE1("a"); }
void s_nested(int a) { O(a); NestedEmpty(); NestedEmpty(); NestedEmpty(); }
void s_extern(int a) { O(a); Query(a); Query(a); Query(a); }
void s_before(int a) { Empty(); Empty(); Empty(); O(a); }
void s_unusedvec(int a) { O(a); Vec p(1.0f, 2.0f, 3.0f); Vec q(1.0f, 2.0f, 3.0f); Vec r(1.0f, 2.0f, 3.0f); }
void s_tempvec(int a) { O(a); Vec(1.0f, 2.0f, 3.0f); Vec(1.0f, 2.0f, 3.0f); Vec(1.0f, 2.0f, 3.0f); }
void s_arr(int a) { O(a); Vec p[3]; }
void s_arrnew(int a) { O(a); Vec* p = new Vec[3]; g[0] = (int) p; }
