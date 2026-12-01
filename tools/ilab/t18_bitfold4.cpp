// thr1 bit-test fold repro 4: PS2 computes the flags as `(x & k) != 0` (andi + sltu); single use, int / bool locals
extern float G1;
void F(int);

struct S {
	int pad[2];
	unsigned m_flags;
	unsigned m_st;
	float m_t;
	int IsDone() const { return (m_st & 8) != 0; }
	int a_int_ne(float p);
	int b_int_q(float p);
	int c_inl_int_ne(float p);
	int d_int_ne_member(float p);
	int e_int_notnot(float p);
};

int S::a_int_ne(float p)
{
	m_t = p + m_t;
	unsigned state = m_st;
	int done = (state & 8) != 0;
	if (m_t < G1 && !done) return 2;
	m_st = (state & ~0x10) | 8;
	F(1);
	return 0;
}

int S::b_int_q(float p)
{
	m_t = p + m_t;
	unsigned state = m_st;
	int done = (state & 8) ? 1 : 0;
	if (m_t < G1 && !done) return 2;
	m_st = (state & ~0x10) | 8;
	F(1);
	return 0;
}

int S::c_inl_int_ne(float p)
{
	m_t = p + m_t;
	int done = IsDone();
	if (m_t < G1 && !done) return 2;
	m_st = (m_st & ~0x10) | 8;
	F(1);
	return 0;
}

int S::d_int_ne_member(float p)
{
	m_t = p + m_t;
	int done = (m_st & 8) != 0;
	if (m_t < G1 && !done) return 2;
	m_st = (m_st & ~0x10) | 8;
	F(1);
	return 0;
}

int S::e_int_notnot(float p)
{
	m_t = p + m_t;
	unsigned state = m_st;
	int done = !!(state & 8);
	if (m_t < G1 && !done) return 2;
	m_st = (state & ~0x10) | 8;
	F(1);
	return 0;
}
