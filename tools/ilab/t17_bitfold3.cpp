// thr1 bit-test fold repro 3: is it the use count or the def count that stops the forward substitution?
extern float G1, G2;
void F(int);

struct S {
	int pad[2];
	unsigned m_flags;
	unsigned m_st;
	float m_t;
	int m_shared(float p);
	int n_init0(float p);
	int o_elsedef(float p);
	int p_deadsecond(float p);
	int q_reassign(float p);
	int r_ternary(float p);
};

// one variable for both bits (res5 local merge)
int S::m_shared(float p)
{
	unsigned state = m_st;
	int bit;
	m_t = p + m_t;
	bit = (state >> 4) & 1;
	if (m_t < G1 && !bit) return 2;
	F(1);
	state = m_st;
	bit = (state >> 3) & 1;
	if (m_t < G2 && !bit) return 3;
	m_st = (state & ~0x10) | 8;
	return 0;
}

int S::n_init0(float p)
{
	unsigned state = m_st;
	int fading = 0;
	m_t = p + m_t;
	fading = (state >> 4) & 1;
	if (m_t < G1 && !fading) return 2;
	F(1);
	return 0;
}

int S::o_elsedef(float p)
{
	unsigned state = m_st;
	int fading;
	if (state & 4) {
		m_t = p + m_t;
		fading = (state >> 4) & 1;
	} else {
		fading = 1;
	}
	if (m_t < G1 && !fading) return 2;
	F(1);
	return 0;
}

// a second use on a path the jump threading removes
int S::p_deadsecond(float p)
{
	unsigned state = m_st;
	m_t = p + m_t;
	int fading = (state >> 4) & 1;
	if (m_t < G1 && !fading) return 2;
	if (m_t < G1 && fading) m_t = G1;
	F(1);
	return 0;
}

int S::q_reassign(float p)
{
	unsigned state = m_st;
	m_t = p + m_t;
	int fading = (state >> 4) & 1;
	if (m_t < G1 && !fading) return 2;
	F(1);
	fading = (m_st >> 3) & 1;
	if (m_t < G2 && !fading) return 3;
	return 0;
}

int S::r_ternary(float p)
{
	unsigned state = m_st;
	m_t = p + m_t;
	int fading = (state >> 4) & 1;
	return (m_t < G1 && !fading) ? 2 : 0;
}
