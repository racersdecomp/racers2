// x87m1 lab: sub-pattern M (0x47a000 shape). Original: lenSq stored across a call, reloaded, fsqrt, then a DEAD
// `fst [len]` (the post-sqrt piece of len is MEM) before `fdiv [w]; fmulp; fadd [age]`. Ours keeps it on the stack.
// Which source / IL property sends that piece to memory?
extern "C" double sqrt(double);
#pragma intrinsic(sqrt)
struct Vector {
	float m_x, m_y, m_z;
	float LenSq() const { return m_z * m_z + m_y * m_y + m_x * m_x; }
	float Len() const { return (float) sqrt(LenSq()); }
};
struct Skid { float Aspect(); int Index(); int m_flags; };
struct Track {
	float m_width; Vector m_a; float m_age; int m_index;
	int Calc(const Vector* p, Vector* d);
};
struct Quad { float m_u[4]; float m_v[4]; };
extern void h(float* p);

// base = ours
int s_base(Track* tr, Quad* q, const Vector* p, Skid* sk)
{
	Vector delta;
	if (!tr->Calc(p, &delta)) return 0;
	float len = delta.LenSq();
	float scale = sk->Aspect();
	len = (float) sqrt(len);
	float t = len / tr->m_width * scale + tr->m_age;
	q->m_v[2] = t; q->m_v[3] = t;
	tr->m_age = t;
	return 1;
}
// v1: len address-taken somewhere (reference: should store)
int s_addr(Track* tr, Quad* q, const Vector* p, Skid* sk)
{
	Vector delta;
	if (!tr->Calc(p, &delta)) return 0;
	float len = delta.LenSq();
	h(&len);
	float scale = sk->Aspect();
	len = (float) sqrt(len);
	float t = len / tr->m_width * scale + tr->m_age;
	q->m_v[2] = t; q->m_v[3] = t;
	tr->m_age = t;
	return 1;
}
// v2: scale call inside the expression, after sqrt? (order differs; reference)
int s_len2(Track* tr, Quad* q, const Vector* p, Skid* sk)
{
	Vector delta;
	if (!tr->Calc(p, &delta)) return 0;
	float lenSq = delta.LenSq();
	float scale = sk->Aspect();
	float len = (float) sqrt(lenSq);
	float t = len / tr->m_width;
	t *= scale;
	t += tr->m_age;
	q->m_v[2] = t; q->m_v[3] = t;
	tr->m_age = t;
	return 1;
}
// v3: len a struct member piece (aggregate local)
struct LS { float lenSq; float len; };
int s_agg(Track* tr, Quad* q, const Vector* p, Skid* sk)
{
	Vector delta; LS l;
	if (!tr->Calc(p, &delta)) return 0;
	l.lenSq = delta.LenSq();
	float scale = sk->Aspect();
	l.len = (float) sqrt(l.lenSq);
	float t = l.len / tr->m_width * scale + tr->m_age;
	q->m_v[2] = t; q->m_v[3] = t;
	tr->m_age = t;
	return 1;
}
// v4: len stays live into the if (used later in a branch)
int s_live(Track* tr, Quad* q, const Vector* p, Skid* sk)
{
	Vector delta;
	if (!tr->Calc(p, &delta)) return 0;
	float len = delta.LenSq();
	float scale = sk->Aspect();
	len = (float) sqrt(len);
	float t = len / tr->m_width * scale + tr->m_age;
	q->m_v[2] = t; q->m_v[3] = t;
	if ((sk->m_flags & 3) == 0) {
		tr->m_age = t;
		tr->m_index = sk->Index();
		return 1;
	}
	return 1;
}
// v5: t is a double expression (len promoted)
int s_dbl(Track* tr, Quad* q, const Vector* p, Skid* sk)
{
	Vector delta;
	if (!tr->Calc(p, &delta)) return 0;
	float len = delta.LenSq();
	float scale = sk->Aspect();
	len = (float) sqrt(len);
	float t = (float) (len / tr->m_width * scale + tr->m_age);
	q->m_v[2] = t; q->m_v[3] = t;
	tr->m_age = t;
	return 1;
}
// v6: delta member squared length via 2 statements; scale before LenSq
int s_scale1st(Track* tr, Quad* q, const Vector* p, Skid* sk)
{
	Vector delta;
	if (!tr->Calc(p, &delta)) return 0;
	float len = delta.LenSq();
	float scale = sk->Aspect();
	len = (float) sqrt(len);
	float t = scale * (len / tr->m_width) + tr->m_age;
	q->m_v[2] = t; q->m_v[3] = t;
	tr->m_age = t;
	return 1;
}
// v7: call inside the expression (c2 hoists calls before x87 work)
int s_callin(Track* tr, Quad* q, const Vector* p, Skid* sk)
{
	Vector delta;
	if (!tr->Calc(p, &delta)) return 0;
	float len = delta.LenSq();
	len = (float) sqrt(len);
	float t = len / tr->m_width * sk->Aspect() + tr->m_age;
	q->m_v[2] = t; q->m_v[3] = t;
	tr->m_age = t;
	return 1;
}
// v8: sqrt inside the expression, call inside too
int s_callin2(Track* tr, Quad* q, const Vector* p, Skid* sk)
{
	Vector delta;
	if (!tr->Calc(p, &delta)) return 0;
	float len = delta.LenSq();
	float t = (float) sqrt(len) / tr->m_width * sk->Aspect() + tr->m_age;
	q->m_v[2] = t; q->m_v[3] = t;
	tr->m_age = t;
	return 1;
}
// v9: assignment inside the expression
int s_callin3(Track* tr, Quad* q, const Vector* p, Skid* sk)
{
	Vector delta;
	if (!tr->Calc(p, &delta)) return 0;
	float len = delta.LenSq();
	float t = (len = (float) sqrt(len)) / tr->m_width * sk->Aspect() + tr->m_age;
	q->m_v[2] = t; q->m_v[3] = t;
	tr->m_age = t;
	return 1;
}
// v10: Length() inline in the expression with the call
int s_callin4(Track* tr, Quad* q, const Vector* p, Skid* sk)
{
	Vector delta;
	if (!tr->Calc(p, &delta)) return 0;
	float t = delta.Len() / tr->m_width * sk->Aspect() + tr->m_age;
	q->m_v[2] = t; q->m_v[3] = t;
	tr->m_age = t;
	return 1;
}
