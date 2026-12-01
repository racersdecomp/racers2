// thr1 bit-test fold repro 6: inline helpers with the bit number as a parameter; a shift count variable.
extern float G1;
void F(int);

inline int GetBit(unsigned p_v, int p_n) { return (p_v >> p_n) & 1; }
inline int TestBit(unsigned p_v, unsigned p_mask) { return (p_v & p_mask) != 0; }

struct S {
	int pad[2];
	unsigned m_flags;
	unsigned m_st;
	float m_t;
	int Bit(int p_n) const { return (m_st >> p_n) & 1; }
	int a_getbit(float p);
	int b_testbit(float p);
	int c_member_bit(float p);
	int d_shiftvar(float p);
	int e_getbit_inline_cond(float p);
};

int S::a_getbit(float p)
{
	m_t = p + m_t;
	unsigned state = m_st;
	int done = GetBit(state, 3);
	if (m_t < G1 && !done) return 2;
	m_st = (state & ~0x10) | 8;
	F(1);
	return 0;
}

int S::b_testbit(float p)
{
	m_t = p + m_t;
	unsigned state = m_st;
	int done = TestBit(state, 8);
	if (m_t < G1 && !done) return 2;
	m_st = (state & ~0x10) | 8;
	F(1);
	return 0;
}

int S::c_member_bit(float p)
{
	m_t = p + m_t;
	int done = Bit(3);
	if (m_t < G1 && !done) return 2;
	m_st = (m_st & ~0x10) | 8;
	F(1);
	return 0;
}

int S::d_shiftvar(float p)
{
	m_t = p + m_t;
	unsigned state = m_st;
	int n = 3;
	int done = (state >> n) & 1;
	if (m_t < G1 && !done) return 2;
	m_st = (state & ~0x10) | 8;
	F(1);
	return 0;
}

int S::e_getbit_inline_cond(float p)
{
	m_t = p + m_t;
	unsigned state = m_st;
	if (m_t < G1 && !GetBit(state, 3)) return 2;
	m_st = (state & ~0x10) | 8;
	F(1);
	return 0;
}
