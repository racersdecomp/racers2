// thr1 bit-test fold repro: when does `(x >> n) & 1` used in a condition stay a shr/and value
// (0x43f9b0 original: `shr eax,4; and eax,ebx(=1); ...; test ecx,ecx`) instead of `test cl,0x10`?
// Build: python tools/ilab/ilab.py tools/ilab/t15_bitfold.cpp ; then grep shr/test in build/ilab/t15_bitfold.asm
extern float G1;
void F(int);
void H(void*);

struct S {
	int pad[2];
	unsigned m_flags;
	unsigned m_st;
	float m_t;
	int a_local(float p);
	int b_member_before(float p);
	int c_member_after(float p);
	int d_twice(float p);
	int e_bitfield(float p);
	int f_eq1(float p);
	int g_bool(float p);
	int h_call(float p);
	int i_cond_first(float p);
	int j_char(float p);
};

int S::a_local(float p)
{
	unsigned state = m_st;
	if (state & 4) {
		m_t = p + m_t;
		int fading = (state >> 4) & 1;
		if (m_t < G1) {
			if (!fading) return 2;
			m_t = G1;
		}
		F(1);
	}
	return 0;
}

int S::b_member_before(float p)
{
	if (m_st & 4) {
		int fading = (m_st >> 4) & 1;
		m_t = p + m_t;
		if (m_t < G1) {
			if (!fading) return 2;
			m_t = G1;
		}
		F(1);
	}
	return 0;
}

int S::c_member_after(float p)
{
	if (m_st & 4) {
		m_t = p + m_t;
		int fading = (m_st >> 4) & 1;
		if (m_t < G1) {
			if (!fading) return 2;
			m_t = G1;
		}
		F(1);
	}
	return 0;
}

int S::d_twice(float p)
{
	unsigned state = m_st;
	if (state & 4) {
		m_t = p + m_t;
		int fading = (state >> 4) & 1;
		if (m_t < G1) {
			if (!fading) return 2;
			m_t = G1;
		}
		F(fading);
	}
	return 0;
}

struct Bits { unsigned b0 : 1, b1 : 1, loose : 1, done : 1, fading : 1; };

int S::e_bitfield(float p)
{
	Bits state = *(Bits*) &m_st;
	if (state.loose) {
		m_t = p + m_t;
		if (m_t < G1) {
			if (!state.fading) return 2;
			m_t = G1;
		}
		F(1);
	}
	return 0;
}

int S::f_eq1(float p)
{
	unsigned state = m_st;
	if (state & 4) {
		m_t = p + m_t;
		int fading = (state >> 4) & 1;
		if (m_t < G1) {
			if (fading != 1) return 2;
			m_t = G1;
		}
		F(1);
	}
	return 0;
}

int S::g_bool(float p)
{
	unsigned state = m_st;
	if (state & 4) {
		m_t = p + m_t;
		bool fading = ((state >> 4) & 1) != 0;
		if (m_t < G1) {
			if (!fading) return 2;
			m_t = G1;
		}
		F(1);
	}
	return 0;
}

int S::h_call(float p)
{
	unsigned state = m_st;
	if (state & 4) {
		m_t = p + m_t;
		int fading = (state >> 4) & 1;
		H(this);
		if (m_t < G1) {
			if (!fading) return 2;
			m_t = G1;
		}
		F(1);
	}
	return 0;
}

int S::i_cond_first(float p)
{
	unsigned state = m_st;
	if (state & 4) {
		int fading = (state >> 4) & 1;
		m_t = p + m_t;
		if (m_t < G1) {
			if (!fading) return 2;
			m_t = G1;
		}
		F(1);
	}
	return 0;
}

int S::j_char(float p)
{
	unsigned state = m_st;
	if (state & 4) {
		m_t = p + m_t;
		char fading = (char) ((state >> 4) & 1);
		if (m_t < G1) {
			if (!fading) return 2;
			m_t = G1;
		}
		F(1);
	}
	return 0;
}
