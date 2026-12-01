// thr1 bit-test fold repro 7: which "second uses" count (are they counted before dead-code removal / threading?)
extern float G1;
void F(int);
inline void Ignore(int) {}

struct S {
	int pad[2];
	unsigned m_flags;
	unsigned m_st;
	float m_t;
	int x2_deadstore(float p);
	int x3_if0(float p);
	int x4_inline_ignore(float p);
	int x6_twice_same_cond(float p);
	int x9_known_true_edge(float p);
	int x10_else_return(float p);
};

#define BODY_TAIL m_st = (state & ~0x10) | 8; F(1); return 0;

int S::x2_deadstore(float p)
{
	m_t = p + m_t;
	unsigned state = m_st;
	int done = (state >> 3) & 1;
	int unused = done;
	if (m_t < G1 && !done) return 2;
	BODY_TAIL
}

int S::x3_if0(float p)
{
	m_t = p + m_t;
	unsigned state = m_st;
	int done = (state >> 3) & 1;
	if (0) F(done);
	if (m_t < G1 && !done) return 2;
	BODY_TAIL
}

int S::x4_inline_ignore(float p)
{
	m_t = p + m_t;
	unsigned state = m_st;
	int done = (state >> 3) & 1;
	Ignore(done);
	if (m_t < G1 && !done) return 2;
	BODY_TAIL
}

int S::x6_twice_same_cond(float p)
{
	m_t = p + m_t;
	unsigned state = m_st;
	int done = (state >> 3) & 1;
	if (m_t < G1 && !done && !done) return 2;
	BODY_TAIL
}

// second use only on the edge where done is known to be 1
int S::x9_known_true_edge(float p)
{
	m_t = p + m_t;
	unsigned state = m_st;
	int done = (state >> 3) & 1;
	if (m_t < G1) {
		if (!done) return 2;
		if (done) F(5);
	}
	BODY_TAIL
}

int S::x10_else_return(float p)
{
	m_t = p + m_t;
	unsigned state = m_st;
	int done = (state >> 3) & 1;
	if (m_t >= G1 || done) {
		BODY_TAIL
	}
	return 2;
}
