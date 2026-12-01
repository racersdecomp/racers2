// spl1 lab: trigger-A SINGLE split at a loop entry (python tools/ilab/ilab.py tools/ilab/t46_split_entry.cpp, then
// python tools/ilab/asmsum.py build/ilab/t46_split_entry.asm sp_ --full sp_NAME; python tools/regsplit.py <this> --fn sp_NAME).
// A pointer is referenced before a loop and inside it; a counter lives in the loop only (the shape of the closing
// loop of 0x425900, where the original copies the pointer to a second register at the loop entry and gives its
// first register to the counter).
// RESULT (spl1, 2026-12-01): NO variant below is cut. The counter always takes the register of the range that
// ended in front of the loop (p_pos), whatever the counter/pointer priority order (sp_ctr, sp_ctr2, sp_few) and
// whatever register p_pos holds (sp_k, sp_k2); the same in the real function with the counter priority forced
// above the pointer (regsplit --force). So "counter committed first" alone does not give the entry copy: the
// counter must also pick the register the pointer needs in front of the loop (preference / pick order - open).
struct T {
	int m_d[4];
	void SetPos(float* p_pos, int p_n);
	void SetScale(float p_s);
};

struct S {
	int m_pad[29];
	T* m_texts[12];
	int m_n;

	void V();
	void sp_base(float* p_pos, int* p_k);
	void sp_ctr(float* p_pos, int* p_k);
	void sp_ctr2(float* p_pos, int* p_k);
	void sp_few(float* p_pos, int* p_k);
	void sp_k(float* p_pos, int* p_k);
	void sp_k2(float* p_pos, int* p_k, int* p_q);
};

// base: pointer weight (3 refs outside + 3 in the loop) above the counter's
void S::sp_base(float* p_pos, int* p_k)
{
	float a[2];
	a[0] = p_pos[0];
	a[1] = p_pos[1];
	*p_k = m_n;
	T** text = &m_texts[8];
	(*text)->SetPos(a, -1);
	(*text)->SetScale(p_pos[1]);
	V();
	*p_k += m_n;

	int i = 2;
	do {
		(*text)->SetPos(a, -1);
		text++;
		i--;
	} while (i);

	*p_k += m_n;
}

// one construct: the counter is also an argument inside the loop (one more counted reference at loop depth)
void S::sp_ctr(float* p_pos, int* p_k)
{
	float a[2];
	a[0] = p_pos[0];
	a[1] = p_pos[1];
	*p_k = m_n;
	T** text = &m_texts[8];
	(*text)->SetPos(a, -1);
	(*text)->SetScale(p_pos[1]);
	V();
	*p_k += m_n;

	int i = 2;
	do {
		(*text)->SetPos(a, i);
		text++;
		i--;
	} while (i);

	*p_k += m_n;
}

// two more counter references in the loop
void S::sp_ctr2(float* p_pos, int* p_k)
{
	float a[2];
	a[0] = p_pos[0];
	a[1] = p_pos[1];
	*p_k = m_n;
	T** text = &m_texts[8];
	(*text)->SetPos(a, -1);
	(*text)->SetScale(p_pos[1]);
	V();
	*p_k += m_n;

	int i = 2;
	do {
		(*text)->SetPos(a, i);
		m_n += i;
		text++;
		i--;
	} while (i);

	*p_k += m_n;
}

// sp_ctr2 with the long-lived parameter referenced more often than the position (it is committed first)
void S::sp_k(float* p_pos, int* p_k)
{
	float a[2];
	a[0] = p_pos[0];
	a[1] = p_pos[1];
	*p_k = m_n;
	p_k[1] = m_n;
	p_k[2] = m_n;
	p_k[3] = m_n;
	T** text = &m_texts[8];
	(*text)->SetPos(a, -1);
	(*text)->SetScale(p_pos[1]);
	V();
	*p_k += m_n;

	int i = 2;
	do {
		(*text)->SetPos(a, i);
		m_n += i;
		text++;
		i--;
	} while (i);

	*p_k += m_n;
}

// sp_ctr2 with two long-lived parameters (all four callee-saved registers busy around the loop)
void S::sp_k2(float* p_pos, int* p_k, int* p_q)
{
	float a[2];
	a[0] = p_pos[0];
	a[1] = p_pos[1];
	*p_k = m_n;
	*p_q = m_n;
	T** text = &m_texts[8];
	(*text)->SetPos(a, -1);
	(*text)->SetScale(p_pos[1]);
	V();
	*p_k += m_n;

	int i = 2;
	do {
		(*text)->SetPos(a, i);
		m_n += i;
		text++;
		i--;
	} while (i);

	*p_k += m_n;
	*p_q += m_n;
}

// the pointer has a single reference in front of the loop
void S::sp_few(float* p_pos, int* p_k)
{
	float a[2];
	a[0] = p_pos[0];
	a[1] = p_pos[1];
	*p_k = m_n;
	T** text = &m_texts[8];
	(*text)->SetScale(p_pos[1]);
	V();
	*p_k += m_n;

	int i = 2;
	do {
		(*text)->SetPos(a, i);
		m_n += i;
		text++;
		i--;
	} while (i);

	*p_k += m_n;
}
