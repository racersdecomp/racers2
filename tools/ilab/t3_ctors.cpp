// inv1 battery 3: real-source candidates. Sizes of typical inline constructors (lab.py --all) and whether
// implicit constructors / members / arrays / default arguments / temporaries make candidate sites (see t2.cpp).
extern int g[64];
extern int gb[200];
#define S4(k) gb[k] = x + k; gb[k + 1] = x + k + 1; gb[k + 2] = x + k + 2; gb[k + 3] = x + k + 3;
inline void I(int x) { S4(0) S4(4) S4(8) S4(12) S4(16) S4(20) S4(24) gb[28] = x; gb[29] = x; gb[30] = x; }
inline void O(int x) { I(x); }

struct Vec {
	float x, y, z;
	Vec() {}
	Vec(float a, float b, float c) : x(a), y(b), z(c) {}
};
struct VecA { float x, y, z; };                       // aggregate
struct Lock { unsigned f; Lock() { LockAll(); } void LockAll(); };   // inline ctor around an extern call
struct Ctl {                                          // ten-argument bit field constructor (cObjectControl shape)
	unsigned a : 1, b : 1, c : 1, d : 1, e : 8, f : 1, h : 8, i : 1, j : 1, k : 1;
	Ctl(int pa, int pb, int pc, int pd, unsigned char pe, int pf, unsigned char ph, int pi, int pj, int pk)
	{ a = pa; b = pb; c = pc; d = pd; e = pe; f = pf; h = ph; i = pi; j = pj; k = pk; }
};
struct Three { Vec p, q, r; };                        // implicit ctor with three empty member ctors
struct ThreeE { Vec p, q, r; ThreeE() {} };           // user ctor, three empty member ctors
struct Arr3 { Vec p[3]; };
struct Six { Three a; Three b; };
struct Tools { int* p; Tools() {} };
struct Name { char s[24]; Name() { s[0] = 0; } Name(const char* p) { Set(p); } void Set(const char*); };
struct Desc { Ctl State; Name Obj; Name Parent; Desc(const Ctl& c, const char* n) : State(c), Obj(n) {} };
void Use(void*);
inline int Def(int a, int b = Vec().x > 0) { return a + b; }

void f_vecdef() { Vec v; Use(&v); }
void f_vecxyz() { Vec v(1.0f, 2.0f, 3.0f); Use(&v); }
void f_lock() { Lock l; Use(&l); }
void f_ctl() { Ctl c(1, 0, 0, 0, 2, 0, 0, 1, 0, 0); Use(&c); }
void f_name() { Name n; Use(&n); }
void f_desc() { Desc d(Ctl(1, 0, 0, 0, 2, 0, 0, 1, 0, 0), "abc"); Use(&d); }

void s_three1(int a) { O(a); Three t; Use(&t); }                 // implicit ctor: 1 site, 3 sites, or none?
void s_three2(int a) { O(a); Three t; Three u; Use(&t); Use(&u); }
void s_three3(int a) { O(a); Three t; Three u; Three w; Use(&t); Use(&u); Use(&w); }
void s_threee1(int a) { O(a); ThreeE t; Use(&t); }
void s_threee3(int a) { O(a); ThreeE t; ThreeE u; ThreeE w; Use(&t); Use(&u); Use(&w); }
void s_six1(int a) { O(a); Six t; Use(&t); }
void s_arr3(int a) { O(a); Arr3 t; Arr3 u; Arr3 w; Use(&t); Use(&u); Use(&w); }
void s_veca(int a) { O(a); VecA t; VecA u; VecA w; Use(&t); Use(&u); Use(&w); }
void s_copy(int a) { O(a); Vec t; Use(&t); Vec u = t; Vec w = t; Vec z = t; Use(&u); Use(&w); Use(&z); }  // 1 ctor + 3 implicit copies
void s_ctl3(int a) { O(a); Ctl c(1, 0, 0, 0, 2, 0, 0, 1, 0, 0); Ctl d(1, 0, 0, 0, 2, 0, 0, 1, 0, 0); Ctl e(1, 0, 0, 0, 2, 0, 0, 1, 0, 0); Use(&c); Use(&d); Use(&e); }
void s_lock3(int a) { O(a); Lock c; Lock d; Lock e; Use(&c); Use(&d); Use(&e); }
void s_tools3(int a) { O(a); Tools c; Tools d; Tools e; Use(&c); Use(&d); Use(&e); }
void s_def3(int a) { O(a); g[0] = Def(a); }                      // 1 call + default-argument temp ctor
struct Mgr { int m0; Three GameData; Tools T; Vec v; Mgr(); };
Mgr::Mgr() : m0(0) { O(m0); }                                     // member ctor sites come BEFORE the body
struct Mgr2 { int m0; Mgr2(); Three GameData; Tools T; Vec v; Vec w; };
Mgr2::Mgr2() : m0(0), GameData(), T(), v(), w() { }
