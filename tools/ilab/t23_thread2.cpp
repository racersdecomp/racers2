// thr1 jump-threading repro 2: global mode read through an inline member / pointer / reference.
// t22 showed: a direct global or local is threaded, `this->m_x` is not.
struct Q { int pad[26]; int m68; };
struct GM {
	int pad[4];
	int mode;
	int GetMode() const { return mode; }
	int IsMode(int p_m) const { return mode == p_m; }
};
extern GM g_gm;
extern GM* g_pgm;
void A(int);
void B(float);

inline int FreeGetMode() { return g_gm.mode; }
inline const GM& GetGM() { return g_gm; }

struct S {
	Q* m_q;
	int m_x;
	void a_inlmember(int t);
	void b_ptrlocal(int t);
	void c_reflocal(int t);
	void d_freeinl(int t);
	void e_gmref(int t);
	void f_ismode(int t);
	void g_gptr(int t);
};

void S::a_inlmember(int t)
{
	if (g_gm.GetMode() == 6 && m_q->m68 == 1) {
		A(t);
		return;
	}
	if (g_gm.GetMode() != 6) B(1.0f);
}

void S::b_ptrlocal(int t)
{
	GM* gm = &g_gm;
	if (gm->mode == 6 && m_q->m68 == 1) {
		A(t);
		return;
	}
	if (gm->mode != 6) B(1.0f);
}

void S::c_reflocal(int t)
{
	GM& gm = g_gm;
	if (gm.mode == 6 && m_q->m68 == 1) {
		A(t);
		return;
	}
	if (gm.mode != 6) B(1.0f);
}

void S::d_freeinl(int t)
{
	if (FreeGetMode() == 6 && m_q->m68 == 1) {
		A(t);
		return;
	}
	if (FreeGetMode() != 6) B(1.0f);
}

void S::e_gmref(int t)
{
	if (GetGM().mode == 6 && m_q->m68 == 1) {
		A(t);
		return;
	}
	if (GetGM().mode != 6) B(1.0f);
}

void S::f_ismode(int t)
{
	if (g_gm.IsMode(6) && m_q->m68 == 1) {
		A(t);
		return;
	}
	if (!g_gm.IsMode(6)) B(1.0f);
}

void S::g_gptr(int t)
{
	if (g_pgm->mode == 6 && m_q->m68 == 1) {
		A(t);
		return;
	}
	if (g_pgm->mode != 6) B(1.0f);
}
