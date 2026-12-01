// csx2 lab: 0x5066f0 - the original computes `ib = k - ia*3` right after `ia = k/3` and keeps it in ebp across two
// calls; ours (one-use named int) is forward-substituted to its use after the calls, so k stays live instead.
// What keeps the def early?  python tools/ilab/ilab.py tools/ilab/t28_sinkint.cpp
struct V { float x, y, z; };
struct Box {
	char m_pad[0xc]; V m_axis[3];
	int Find(Box* o, int* idx);
	void A(float* n, float* out);
	void B(float* n, float* out);
	float S1(Box* o, float* n); float S2(Box* o, float* n); float S3(Box* o, float* n);
	float S4(Box* o, float* n); float S5(Box* o, float* n); float S6(Box* o, float* n);
};
#define HEAD int index; if (Find(o, &index) == 0) return 0; float pA[3]; float pB[3]; \
	int k = index - 6; int ia = k / 3;
#define MID A(n, pA); o->B(n, pB); V* ea = &o->m_axis[ia]; \
	float cx = ea->y * n[0] - ea->x * n[1]; float cy = n[1] * ea->z - ea->y * n[2];
float Box::S1(Box* o, float* n)   // ours: one-use ib after ia
{
	HEAD
	int ib = k - ia * 3;
	MID
	V* eb = &m_axis[ib];
	return cx * eb->z + cy * eb->x + pA[0] + pB[1];
}
float Box::S2(Box* o, float* n)   // k reused after ib (redefinition between def and use)
{
	HEAD
	int ib = k - ia * 3;
	k = 0;
	MID
	V* eb = &m_axis[ib];
	return cx * eb->z + cy * eb->x + pA[0] + pB[1] + k;
}
float Box::S3(Box* o, float* n)   // ib used twice (once before the calls)
{
	HEAD
	int ib = k - ia * 3;
	pA[2] = (float) ib;
	MID
	V* eb = &m_axis[ib];
	return cx * eb->z + cy * eb->x + pA[0] + pB[1];
}
float Box::S4(Box* o, float* n)   // ib used as two separate index expressions after the calls
{
	HEAD
	int ib = k - ia * 3;
	MID
	return cx * m_axis[ib].z + cy * m_axis[ib].x + pA[0] + pB[1];
}
float Box::S5(Box* o, float* n)   // k % 3
{
	HEAD
	int ib = k % 3;
	MID
	V* eb = &m_axis[ib];
	return cx * eb->z + cy * eb->x + pA[0] + pB[1];
}
float Box::S6(Box* o, float* n)   // ia and ib from the same expression in an if
{
	HEAD
	int ib = k - 3 * ia;
	MID
	V* eb = &m_axis[ib];
	return cx * eb->z + cy * eb->x + pA[0] + pB[1];
}
