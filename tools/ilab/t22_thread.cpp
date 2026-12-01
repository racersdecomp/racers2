// thr1 jump-threading repro (0x444a00): `if (mode == 6 && q->m68 == 1) { A; return; } if (mode != 6) { B; }`
// The original keeps `cmp ecx,6` on the m68-fail edge. Which middle-block contents stop c2 threading it?
struct Q { int pad[26]; int m68; };
struct GM { int pad[4]; int mode; };
extern GM g_gm;
extern int g_mode;
extern float g_f;
void A(int);
void B(float);
void C();

struct S {
	Q* m_q;
	int m_x;
	Q* GetQ() const { return m_q; }
	void t1_plain(int t);
	void t2_inlacc(int t);
	void t3_call(int t);
	void t4_store(int t);
	void t5_local_mode(int t);
	void t6_member_mode(int t);
	void t7_float(int t);
	void t8_nested_noreturn(int t);
	void t9_volatile(int t);
};

void S::t1_plain(int t)
{
	if (g_gm.mode == 6 && m_q->m68 == 1) {
		A(t);
		return;
	}
	if (g_gm.mode != 6) B(1.0f);
}

void S::t2_inlacc(int t)
{
	if (g_gm.mode == 6 && GetQ()->m68 == 1) {
		A(t);
		return;
	}
	if (g_gm.mode != 6) B(1.0f);
}

void S::t3_call(int t)
{
	if (g_gm.mode == 6) {
		C();
		if (m_q->m68 == 1) {
			A(t);
			return;
		}
	}
	if (g_gm.mode != 6) B(1.0f);
}

void S::t4_store(int t)
{
	if (g_gm.mode == 6) {
		m_x = 3;
		if (m_q->m68 == 1) {
			A(t);
			return;
		}
	}
	if (g_gm.mode != 6) B(1.0f);
}

void S::t5_local_mode(int t)
{
	int mode = g_mode;
	if (mode == 6 && m_q->m68 == 1) {
		A(t);
		return;
	}
	if (mode != 6) B(1.0f);
}

void S::t6_member_mode(int t)
{
	if (m_x == 6 && m_q->m68 == 1) {
		A(t);
		return;
	}
	if (m_x != 6) B(1.0f);
}

void S::t7_float(int t)
{
	if (g_gm.mode == 6 && m_q->m68 == 1) {
		A(t);
		return;
	}
	if (g_gm.mode != 6) {
		float f = (1.0f / g_f) * t;
		B(f);
	}
}

void S::t8_nested_noreturn(int t)
{
	if (g_gm.mode == 6) {
		if (m_q->m68 == 1) {
			A(t);
		}
	}
	if (g_gm.mode != 6) B(1.0f);
}

void S::t9_volatile(int t)
{
	if (g_gm.mode == 6 && ((volatile Q*) m_q)->m68 == 1) {
		A(t);
		return;
	}
	if (g_gm.mode != 6) B(1.0f);
}
