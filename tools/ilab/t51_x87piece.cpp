// x87m1 lab: sub-pattern M, aggregate shape (0x4b6230 2nd AIDiff, 0x4d1aa0 straight segment): a Vector copied by
// integer moves, modified in place, then only squared-summed. The original stores ONE component (fst [r.z]) that is
// never read again; which source form does that?
struct Vector {
	float m_x, m_y, m_z;
	Vector& operator-=(const Vector& v) { m_x -= v.m_x; m_y -= v.m_y; m_z -= v.m_z; return *this; }
	Vector& operator*=(float s) { m_x *= s; m_y *= s; m_z *= s; return *this; }
};
inline float LenSqZyx(const Vector& v) { return (v.m_z * v.m_z + v.m_y * v.m_y) + v.m_x * v.m_x; }
static inline Vector Diff(const Vector& a, const Vector& b) { Vector r = a; r -= b; return r; }
struct Q { Vector m_pos; float m_w; };
extern int g_n;

// base: as ours (0x4b6230 shape, the 2nd diff inside the if)
int s_base(float* p_pos, Q* q, Q* q2, float w)
{
	Vector d = Diff(*(Vector*) p_pos, q->m_pos);
	float distSq = LenSqZyx(d);
	if (distSq > w * w + 40.0f) {
		Vector e = Diff(*(Vector*) p_pos, q2->m_pos);
		if (LenSqZyx(e) < distSq) return 1;
	}
	return 0;
}
// in-place on a copy, no inline
int s_inplace(float* p_pos, Q* q, Q* q2, float w)
{
	Vector d = Diff(*(Vector*) p_pos, q->m_pos);
	float distSq = LenSqZyx(d);
	if (distSq > w * w + 40.0f) {
		Vector e = *(Vector*) p_pos;
		e -= q2->m_pos;
		if (LenSqZyx(e) < distSq) return 1;
	}
	return 0;
}
// reuse d for the second diff
int s_reuse(float* p_pos, Q* q, Q* q2, float w)
{
	Vector d = Diff(*(Vector*) p_pos, q->m_pos);
	float distSq = LenSqZyx(d);
	if (distSq > w * w + 40.0f) {
		d = Diff(*(Vector*) p_pos, q2->m_pos);
		if (LenSqZyx(d) < distSq) return 1;
	}
	return 0;
}
// diff passed straight into LenSq
int s_direct(float* p_pos, Q* q, Q* q2, float w)
{
	Vector d = Diff(*(Vector*) p_pos, q->m_pos);
	float distSq = LenSqZyx(d);
	if (distSq > w * w + 40.0f) {
		if (LenSqZyx(Diff(*(Vector*) p_pos, q2->m_pos)) < distSq) return 1;
	}
	return 0;
}
// straight segment of 0x4d1aa0: copy, -=, *= t, sqrt of the sum
extern "C" double sqrt(double);
#pragma intrinsic(sqrt)
float s_seg(Q* a, Q* b, float t)
{
	Vector delta = a->m_pos;
	Vector pos = b->m_pos;
	pos -= delta;
	pos *= t;
	float length = (float) sqrt(pos.m_y * pos.m_y + (pos.m_z * pos.m_z + pos.m_x * pos.m_x));
	return length;
}
float s_seg2(Q* a, Q* b, float t)
{
	Vector delta = a->m_pos;
	Vector pos = b->m_pos;
	pos -= delta;
	pos *= t;
	return (float) sqrt(pos.m_y * pos.m_y + (pos.m_z * pos.m_z + pos.m_x * pos.m_x));
}
float s_seg3(Q* a, Q* b, float t)
{
	Vector pos = b->m_pos;
	pos -= a->m_pos;
	pos *= t;
	float length = (float) sqrt(pos.m_y * pos.m_y + (pos.m_z * pos.m_z + pos.m_x * pos.m_x));
	return length;
}
