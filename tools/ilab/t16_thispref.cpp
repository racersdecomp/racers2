// Result (mcn1, 2026-12-01): s_inl / s_ptrinl / s_member are identical: the inlined this (and a named S*) folds
// into the induction pointer, no copy, no ecx preference. Only c_base (an explicit `int* v = &p->s.a` array walk)
// keeps a separate copy range (`mov ebp,eax`): a named pointer local is the copy-partner (RL-1 PREF) construct.
// mcn1 ilab repro: does an INLINED member function's `this` give the object-pointer range an ecx preference (the
// regwhatif MINCAUSE "PREF k:pref:ecx+1" what-if, 0x40ac30 / 0x415ae0 / 0x501270)? Compare the register of the
// &p->s pointer in each variant. Run: python tools/ilab/ilab.py tools/ilab/t16_thispref.cpp
struct S {
	int a, b, c, d;
	void Clear() { a = 0; b = 0; c = 0; d = 0; }
	void Ext();
};
struct T {
	int x;
	int z;
	S s;
	int y;
};

void c_base(T* t, int n)
{
	for (int i = 0; i < n; i++) {
		T* p = &t[i];
		p->x = i;
		p->z = -1;
		int* v = &p->s.a;
		for (int j = 0; j < 4; j++) {
			v[j] = 0;
		}
		p->y = 0;
	}
}

void s_inl(T* t, int n)
{
	for (int i = 0; i < n; i++) {
		T* p = &t[i];
		p->x = i;
		p->z = -1;
		p->s.Clear();
		p->y = 0;
	}
}

void s_ptrinl(T* t, int n)
{
	for (int i = 0; i < n; i++) {
		T* p = &t[i];
		p->x = i;
		p->z = -1;
		S* s = &p->s;
		s->Clear();
		p->y = 0;
	}
}

void s_member(T* t, int n)
{
	for (int i = 0; i < n; i++) {
		T* p = &t[i];
		p->x = i;
		p->z = -1;
		p->s.a = 0;
		p->s.b = 0;
		p->s.c = 0;
		p->s.d = 0;
		p->y = 0;
	}
}
