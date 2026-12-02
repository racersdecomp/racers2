// x87v1 lab: which spelling of the Vector in-place operators leaves the original's dead store of the LAST piece
// (z) after `pos -= a; pos *= t;` (0x4d1aa0 straight segment: fst [pos.z] after the *=; 0x4b6230 2nd diff).
double sqrt(double);
#define OPS(V) \
	float m_x, m_y, m_z;
// V0: ours (maths.h)
struct V0 { float m_x, m_y, m_z;
	V0& operator-=(const V0& v) { m_x -= v.m_x; m_y -= v.m_y; m_z -= v.m_z; return *this; }
	V0& operator*=(float s) { m_x *= s; m_y *= s; m_z *= s; return *this; } };
// V1: return by value
struct V1 { float m_x, m_y, m_z;
	V1 operator-=(const V1& v) { m_x -= v.m_x; m_y -= v.m_y; m_z -= v.m_z; return *this; }
	V1 operator*=(float s) { m_x *= s; m_y *= s; m_z *= s; return *this; } };
// V2: void
struct V2 { float m_x, m_y, m_z;
	void operator-=(const V2& v) { m_x -= v.m_x; m_y -= v.m_y; m_z -= v.m_z; }
	void operator*=(float s) { m_x *= s; m_y *= s; m_z *= s; } };
// V3: by-value operands
struct V3 { float m_x, m_y, m_z;
	V3& operator-=(V3 v) { m_x -= v.m_x; m_y -= v.m_y; m_z -= v.m_z; return *this; }
	V3& operator*=(float s) { m_x *= s; m_y *= s; m_z *= s; return *this; } };
// V4: spelled out a = a - b
struct V4 { float m_x, m_y, m_z;
	V4& operator-=(const V4& v) { m_x = m_x - v.m_x; m_y = m_y - v.m_y; m_z = m_z - v.m_z; return *this; }
	V4& operator*=(float s) { m_x = m_x * s; m_y = m_y * s; m_z = m_z * s; return *this; } };
// V5: array storage
struct V5 { float m_v[3];
	V5& operator-=(const V5& v) { m_v[0] -= v.m_v[0]; m_v[1] -= v.m_v[1]; m_v[2] -= v.m_v[2]; return *this; }
	V5& operator*=(float s) { m_v[0] *= s; m_v[1] *= s; m_v[2] *= s; return *this; } };
// V6: via binary operators and assignment
struct V6 { float m_x, m_y, m_z;
	V6() {} V6(float x, float y, float z) { m_x = x; m_y = y; m_z = z; }
	V6 operator-(const V6& v) const { return V6(m_x - v.m_x, m_y - v.m_y, m_z - v.m_z); }
	V6 operator*(float s) const { return V6(m_x * s, m_y * s, m_z * s); }
	V6& operator-=(const V6& v) { *this = *this - v; return *this; }
	V6& operator*=(float s) { *this = *this * s; return *this; } };
// V7: through a pointer to this's floats
struct V7 { float m_x, m_y, m_z;
	V7& operator-=(const V7& v) { float* p = &m_x; p[0] -= v.m_x; p[1] -= v.m_y; p[2] -= v.m_z; return *this; }
	V7& operator*=(float s) { float* p = &m_x; p[0] *= s; p[1] *= s; p[2] *= s; return *this; } };
// V8: loop
struct V8 { float m_v[3];
	V8& operator-=(const V8& v) { for (int i = 0; i < 3; i++) m_v[i] -= v.m_v[i]; return *this; }
	V8& operator*=(float s) { for (int i = 0; i < 3; i++) m_v[i] *= s; return *this; } };
// V9: user ctor + operator= present
struct V9 { float m_x, m_y, m_z;
	V9() {} V9(const V9& v) : m_x(v.m_x), m_y(v.m_y), m_z(v.m_z) {}
	V9& operator=(const V9& v) { m_x = v.m_x; m_y = v.m_y; m_z = v.m_z; return *this; }
	V9& operator-=(const V9& v) { m_x -= v.m_x; m_y -= v.m_y; m_z -= v.m_z; return *this; }
	V9& operator*=(float s) { m_x *= s; m_y *= s; m_z *= s; return *this; } };

template <class V> struct P { V m_pos; float m_len; };
#define X(V, a) a.m_x
template <class V> inline float LenY(const V& p) { return p.m_y * p.m_y + (p.m_z * p.m_z + p.m_x * p.m_x); }
#define STRAIGHT(name, V) \
float name(P<V>* point, P<V>* other, float p_t, int p_store) { \
	V delta = point->m_pos; V pos; pos = other->m_pos; pos -= delta; pos *= p_t; \
	float length = (float) sqrt(LenY(pos)); \
	if (p_store) point->m_len = length; \
	return length; }
template <class V> inline float LenY(const V& p);
inline float LenY(const V5& p) { return p.m_v[1] * p.m_v[1] + (p.m_v[2] * p.m_v[2] + p.m_v[0] * p.m_v[0]); }
inline float LenY(const V8& p) { return p.m_v[1] * p.m_v[1] + (p.m_v[2] * p.m_v[2] + p.m_v[0] * p.m_v[0]); }
STRAIGHT(s_v0, V0)
STRAIGHT(s_v1, V1)
STRAIGHT(s_v2, V2)
STRAIGHT(s_v3, V3)
STRAIGHT(s_v4, V4)
STRAIGHT(s_v5, V5)
STRAIGHT(s_v6, V6)
STRAIGHT(s_v7, V7)
STRAIGHT(s_v8, V8)
STRAIGHT(s_v9, V9)
