// scb1 lab: where c1xx / c2 put a member load / store relative to a call in one statement (BARRIER class:
// the scheduler never moves anything across a call, so the side of the call a load / store lands on is fixed by the
// front end's evaluation order).
int f();
int g(int);
float ff();
struct V { float x, y, z; V() {} V(float a, float b, float c) { x = a; y = b; z = c; } };
V mk();
struct P {
	int a, b, m;
	float fm;
	V v;
	void e1();
	void e2();
	void e3();
	void e4();
	void e5();
	void e6();
	void e7();
	void e8();
	void e9();
	void e10();
	void e11();
	void e12();
};
// compound assignment: is m loaded before or after the call?
void P::e1() { m += f(); }
// spelled out, member first
void P::e2() { m = m + f(); }
// spelled out, call first
void P::e3() { m = f() + m; }
// float compound
void P::e4() { fm += ff(); }
void P::e5() { fm = fm + ff(); }
void P::e6() { fm = ff() + fm; }
// two calls in one expression: which runs first?
void P::e7() { m = f() + g(1); }
// call arguments: right to left; a member argument loaded when?
void P::e8() { m = g(a) + g(b); }
// inline ctor with call arguments: call order and store order
void P::e9() { v = V(ff(), ff() * 2.0f, 0.0f); }
// struct return temp then a store
void P::e10() { v = mk(); a = 0; }
void P::e11() { a = 0; v = mk(); }
// a store written before a call whose result is stored
void P::e12() { a = 1; b = f(); m = a; }
// confirmation set: non-commutative operators and nesting
int h(int, int);
struct Q { int m; void q1(); void q2(); void q3(); void q4(); void q5(); void q6(); };
void Q::q1() { m = f() - g(1); }          // minus: still right first?
void Q::q2() { m = g(1) + f(); }          // swapped spelling
void Q::q3() { m = f() * 2 + g(1); }      // call nested one level deeper on the left
void Q::q4() { if (f() < g(1)) m = 0; }   // compare
void Q::q5() { m = h(f(), g(1)); }        // arguments
int t1, t2;
void Q::q6() { int x = f(); int y = g(1); m = x - y; }   // named temps: source order
// weight vs position
int k();
struct R { int m; void r1(); void r2(); void r3(); void r4(); void r5(); void r6(); };
void R::r1() { m = g(1) - f(); }          // heavier LEFT, non-commutative
void R::r2() { m = f() - k(); }           // tie, non-commutative
void R::r3() { m = k() + f(); }           // tie, commutative (other spelling of r2's pair)
void R::r4() { m = g(1) + g(2); }         // tie with arguments
void R::r5() { m = f() + (k() + 1); }     // right one level deeper
void R::r6() { m = (f() + 1) - k(); }     // left one level deeper
// declaration order: zk declared BEFORE za (names reversed alphabetically on purpose)
int zk();
int za();
struct D { int m; void d1(); void d2(); };
void D::d1() { m = za() + zk(); }
void D::d2() { m = zk() - za(); }
