// thr1 bit-test fold repro 2 (single site, 0x43f9b0's second site: `done = (state >> 3) & 1` computed before the
// float compare, tested after it with `test edx,edx`).
extern float G1;
void F(int);

struct Bits { unsigned b0 : 1, b1 : 1, loose : 1, done : 1, fading : 1; };

struct S {
	int pad[2];
	unsigned m_flags;
	union { unsigned m_st; Bits m_bits; };
	float m_t;
	int IDone() const { return (m_st >> 3) & 1; }
	bool BDone() const { return (m_st & 8) != 0; }
	bool BFDone() const { return m_bits.done; }
	int a_plain(float p);
	int b_and(float p);
	int c_inl_int(float p);
	int d_inl_bool(float p);
	int e_inl_bf(float p);
	int f_bf_local(float p);
	int g_bf_member(float p);
	int h_local_inl_int(float p);
	int i_local_inl_bool(float p);
	int j_ps2form(float p);
	int k_twice_cond(float p);
	int l_bool_ne(float p);
};

int S::a_plain(float p)
{
	m_t = p + m_t;
	unsigned state = m_st;
	int done = (state >> 3) & 1;
	if (m_t < G1 && !done) return 2;
	m_st = (state & ~0x10) | 8;
	F(1);
	return 0;
}

int S::b_and(float p)
{
	m_t = p + m_t;
	unsigned state = m_st;
	int done = (state >> 3) & 1;
	if (m_t < G1) { if (!done) return 2; }
	m_st = (state & ~0x10) | 8;
	F(1);
	return 0;
}

int S::c_inl_int(float p)
{
	m_t = p + m_t;
	if (m_t < G1 && !IDone()) return 2;
	m_st = (m_st & ~0x10) | 8;
	F(1);
	return 0;
}

int S::d_inl_bool(float p)
{
	m_t = p + m_t;
	if (m_t < G1 && !BDone()) return 2;
	m_st = (m_st & ~0x10) | 8;
	F(1);
	return 0;
}

int S::e_inl_bf(float p)
{
	m_t = p + m_t;
	if (m_t < G1 && !BFDone()) return 2;
	m_st = (m_st & ~0x10) | 8;
	F(1);
	return 0;
}

int S::f_bf_local(float p)
{
	m_t = p + m_t;
	Bits b = m_bits;
	unsigned done = b.done;
	if (m_t < G1 && !done) return 2;
	m_st = (m_st & ~0x10) | 8;
	F(1);
	return 0;
}

int S::g_bf_member(float p)
{
	m_t = p + m_t;
	unsigned done = m_bits.done;
	if (m_t < G1 && !done) return 2;
	m_st = (m_st & ~0x10) | 8;
	F(1);
	return 0;
}

int S::h_local_inl_int(float p)
{
	m_t = p + m_t;
	int done = IDone();
	if (m_t < G1 && !done) return 2;
	m_st = (m_st & ~0x10) | 8;
	F(1);
	return 0;
}

int S::i_local_inl_bool(float p)
{
	m_t = p + m_t;
	bool done = BDone();
	if (m_t < G1 && !done) return 2;
	m_st = (m_st & ~0x10) | 8;
	F(1);
	return 0;
}

// PS2 listing of site 1: `m_t < MIN` tested twice (MW does not thread)
int S::j_ps2form(float p)
{
	unsigned state = m_st;
	m_t = p + m_t;
	int fading = (state >> 4) & 1;
	if (m_t < G1 && !fading) return 2;
	if (m_t < G1) m_t = G1;
	F(1);
	return 0;
}

int S::k_twice_cond(float p)
{
	m_t = p + m_t;
	unsigned state = m_st;
	int done = (state >> 3) & 1;
	if (m_t < G1 && !done) return 2;
	if (done) F(2);
	F(1);
	return 0;
}

int S::l_bool_ne(float p)
{
	m_t = p + m_t;
	unsigned state = m_st;
	bool done = (state & 8) != 0;
	if (m_t < G1 && !done) return 2;
	m_st = (state & ~0x10) | 8;
	F(1);
	return 0;
}
