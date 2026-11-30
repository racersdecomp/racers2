// inv1 battery 1: which "eliminated" source constructs survive into the IL and what they cost.
// Each construct sits in its own inline function between the same two stores; c_base is the reference.
extern int g[64];
extern float gf[16];
extern int kExt;                 // extern, value unknown
const int kDebug = 0;            // const-false flag
static const int kDebugS = 0;
static int kDebugV = 0;          // non-const static never written
void Print(const char*, ...);
void Fatal(const char*, ...);
int Query(int);

inline void Empty() {}
inline void EmptyArg(int) {}
inline void EmptyArgs(const char*, int, int) {}
inline int Identity(int x) { return x; }
inline void EmptyVar(const char*, ...) {}
struct Scope { Scope() {} ~Scope() {} };
struct ScopeN { ScopeN(const char*) {} ~ScopeN() {} };
struct ScopeI { int m; ScopeI(int a) : m(a) {} ~ScopeI() {} };
struct Pod { int a, b; };
struct Obj {
	int m_a, m_b;
	void DebugCheck() const {}
	int GetA() const { return m_a; }
	void Validate(int) {}
};
#define ASSERT_IF(c, m) if (!(c)) Fatal("Line : %d\nFile : \"%s\"\nERROR : \"%s\"\n\n", __LINE__, __FILE__, m)
#define ASSERT_K(c, m) if (kDebug) { if (!(c)) Fatal(m); }
#define ASSERT_T(c) ((void) (kDebug && !(c) && (Fatal("x"), 1)))
#define TRACE0 1 ? (void) 0 : Print
#define TRACEK if (kDebug) Print

inline void c_base(Obj* o, int x) { g[0] = x; g[1] = x + 1; }
inline void c_empty(Obj* o, int x) { g[0] = x; Empty(); g[1] = x + 1; }
inline void c_emptyarg(Obj* o, int x) { g[0] = x; EmptyArg(x); g[1] = x + 1; }
inline void c_emptyargs(Obj* o, int x) { g[0] = x; EmptyArgs("abc", x, o->m_a); g[1] = x + 1; }
inline void c_emptyargcall(Obj* o, int x) { g[0] = x; EmptyArg(Query(x)); g[1] = x + 1; }
inline void c_identity(Obj* o, int x) { g[0] = x; g[1] = Identity(x) + 1; }
inline void c_emptyvar(Obj* o, int x) { g[0] = x; EmptyVar("abc %d", x); g[1] = x + 1; }
inline void c_scope(Obj* o, int x) { Scope s; g[0] = x; g[1] = x + 1; }
inline void c_scopen(Obj* o, int x) { ScopeN s("name"); g[0] = x; g[1] = x + 1; }
inline void c_scopei(Obj* o, int x) { ScopeI s(x); g[0] = x; g[1] = x + 1; }
inline void c_member(Obj* o, int x) { g[0] = x; o->DebugCheck(); g[1] = x + 1; }
inline void c_validate(Obj* o, int x) { g[0] = x; o->Validate(x); g[1] = x + 1; }
inline void c_if0(Obj* o, int x) { g[0] = x; if (0) { g[2] = 1000; } g[1] = x + 1; }
inline void c_if0call(Obj* o, int x) { g[0] = x; if (0) { Print("abc %d", x); } g[1] = x + 1; }
inline void c_ifk(Obj* o, int x) { g[0] = x; if (kDebug) { g[2] = 1000; } g[1] = x + 1; }
inline void c_ifks(Obj* o, int x) { g[0] = x; if (kDebugS) { g[2] = 1000; } g[1] = x + 1; }
inline void c_ifkcall(Obj* o, int x) { g[0] = x; if (kDebug) { Print("abc %d", x); } g[1] = x + 1; }
inline void c_ifkv(Obj* o, int x) { g[0] = x; if (kDebugV) { g[2] = 1000; } g[1] = x + 1; }
inline void c_assertk(Obj* o, int x) { g[0] = x; ASSERT_K(x < 5, "bad"); g[1] = x + 1; }
inline void c_assertt(Obj* o, int x) { g[0] = x; ASSERT_T(x < 5); g[1] = x + 1; }
inline void c_trace0(Obj* o, int x) { g[0] = x; TRACE0("abc %d", x); g[1] = x + 1; }
inline void c_tracek(Obj* o, int x) { g[0] = x; TRACEK("abc %d", x); g[1] = x + 1; }
inline void c_voidexpr(Obj* o, int x) { g[0] = x; (void) x; g[1] = x + 1; }
inline void c_voidmem(Obj* o, int x) { g[0] = x; (void) o->m_a; g[1] = x + 1; }
inline void c_exprstmt(Obj* o, int x) { g[0] = x; x + 1; g[1] = x + 1; }
inline void c_memstmt(Obj* o, int x) { g[0] = x; o->m_a; g[1] = x + 1; }
inline void c_getstmt(Obj* o, int x) { g[0] = x; o->GetA(); g[1] = x + 1; }
inline void c_unusedlocal(Obj* o, int x) { int u; g[0] = x; g[1] = x + 1; }
inline void c_unusedinit(Obj* o, int x) { int u = 5; g[0] = x; g[1] = x + 1; }
inline void c_unusedinitx(Obj* o, int x) { int u = x; g[0] = x; g[1] = x + 1; }
inline void c_unusedmem(Obj* o, int x) { int u = o->m_a; g[0] = x; g[1] = x + 1; }
inline void c_unusedget(Obj* o, int x) { int u = o->GetA(); g[0] = x; g[1] = x + 1; }
inline void c_unusedptr(Obj* o, int x) { int* p = &o->m_a; g[0] = x; g[1] = x + 1; }
inline void c_unusedpod(Obj* o, int x) { Pod p; g[0] = x; g[1] = x + 1; }
inline void c_deadstore(Obj* o, int x) { int u; g[0] = x; u = x + 2; g[1] = x + 1; }
inline void c_selfassign(Obj* o, int x) { g[0] = x; x = x; g[1] = x + 1; }
inline void c_emptyblock(Obj* o, int x) { g[0] = x; { } g[1] = x + 1; }
inline void c_emptystmt(Obj* o, int x) { g[0] = x; ; g[1] = x + 1; }
inline void c_emptyif(Obj* o, int x) { g[0] = x; if (x < 5) { } g[1] = x + 1; }
inline void c_emptyifmem(Obj* o, int x) { g[0] = x; if (o->m_a < 5) { } g[1] = x + 1; }
inline void c_dowhile0(Obj* o, int x) { do { g[0] = x; } while (0); g[1] = x + 1; }
inline void c_copyelide(Obj* o, int x) { g[0] = x; int y = x; g[1] = y + 1; }
inline void c_rangefold(Obj* o, int x) { g[0] = x; if ((unsigned) (x & 3) > 7) { g[2] = 1000; } g[1] = x + 1; }
inline void c_sizeofchk(Obj* o, int x) { g[0] = x; if (sizeof(Obj) != 8) { Fatal("size"); } g[1] = x + 1; }
inline void c_asserttrue(Obj* o, int x) { g[0] = x; ASSERT_IF(1, "never"); g[1] = x + 1; }
inline void c_assertreal(Obj* o, int x) { g[0] = x; ASSERT_IF(x < 5, "bad"); g[1] = x + 1; }
inline void c_castchain(Obj* o, int x) { g[0] = x; g[1] = (int) (unsigned) (int) x + 1; }
inline void c_ternvoid(Obj* o, int x) { g[0] = x; kDebug ? Print("a") : (void) 0; g[1] = x + 1; }

#define U(n) n(o, x);
void user(Obj* o, int x)
{
	U(c_base) U(c_empty) U(c_emptyarg) U(c_emptyargs) U(c_emptyargcall) U(c_identity) U(c_emptyvar) U(c_scope) U(c_scopen) U(c_scopei)
	U(c_member) U(c_validate) U(c_if0) U(c_if0call) U(c_ifk) U(c_ifks) U(c_ifkcall) U(c_ifkv) U(c_assertk) U(c_assertt)
	U(c_trace0) U(c_tracek) U(c_voidexpr) U(c_voidmem) U(c_exprstmt) U(c_memstmt) U(c_getstmt) U(c_unusedlocal) U(c_unusedinit)
	U(c_unusedinitx) U(c_unusedmem) U(c_unusedget) U(c_unusedptr) U(c_unusedpod) U(c_deadstore) U(c_selfassign) U(c_emptyblock)
	U(c_emptystmt) U(c_emptyif) U(c_emptyifmem) U(c_dowhile0) U(c_copyelide) U(c_rangefold) U(c_sizeofchk) U(c_asserttrue)
	U(c_assertreal) U(c_castchain) U(c_ternvoid)
}
