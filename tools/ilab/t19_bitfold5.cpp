// thr1 bit-test fold repro 5: per-variable or per-web? a variable defined twice in disjoint regions, one use each.
extern float G1;
void F(int);

struct S {
	int pad[2];
	unsigned m_flags;
	unsigned m_st;
	float m_t;
	int a_twodefs_disjoint(float p);
	int b_twodefs_seq(float p);
	int c_onedef_twouses_arms(float p);
};

int S::a_twodefs_disjoint(float p)
{
	unsigned state = m_st;
	int done;
	if (state & 4) {
		m_t = p + m_t;
		state = m_st;
		done = (state >> 3) & 1;
		if (m_t < G1 && !done) return 2;
		m_st = (state & ~0x10) | 8;
		F(1);
		return 0;
	}
	done = (state >> 3) & 1;
	if (done) return 1;
	F(3);
	return 0;
}

int S::b_twodefs_seq(float p)
{
	unsigned state = m_st;
	int done = (state >> 3) & 1;
	if (done) return 1;
	m_t = p + m_t;
	state = m_st;
	done = (state >> 3) & 1;
	if (m_t < G1 && !done) return 2;
	m_st = (state & ~0x10) | 8;
	F(1);
	return 0;
}

int S::c_onedef_twouses_arms(float p)
{
	unsigned state = m_st;
	int done = (state >> 3) & 1;
	if (state & 4) {
		m_t = p + m_t;
		if (m_t < G1 && !done) return 2;
		F(1);
		return 0;
	}
	if (done) return 1;
	F(3);
	return 0;
}
