// x87v1 lab: aggregate piece store (0x4b6230 FindNextPoint, 2nd AIDiff stores r.z only). Loop-faithful cut.
struct Vector {
	float m_x, m_y, m_z;
	Vector& operator-=(const Vector& v) { m_x -= v.m_x; m_y -= v.m_y; m_z -= v.m_z; return *this; }
	Vector& operator*=(float s) { m_x *= s; m_y *= s; m_z *= s; return *this; }
	float Dot(const Vector& o) const { return (m_x * o.m_x) + (m_y * o.m_y) + (m_z * o.m_z); }
};
// with a user operator= (PS2: Vector::operator=(const Vector&) exists, scShape.cpp)
struct VectorA {
	float m_x, m_y, m_z;
	VectorA& operator=(const VectorA& v) { m_x = v.m_x; m_y = v.m_y; m_z = v.m_z; return *this; }
	VectorA& operator-=(const VectorA& v) { m_x -= v.m_x; m_y -= v.m_y; m_z -= v.m_z; return *this; }
	VectorA& operator*=(float s) { m_x *= s; m_y *= s; m_z *= s; return *this; }
	float Dot(const VectorA& o) const { return (m_x * o.m_x) + (m_y * o.m_y) + (m_z * o.m_z); }
};
// with a user copy ctor
struct VectorC {
	float m_x, m_y, m_z;
	VectorC() {}
	VectorC(const VectorC& v) { m_x = v.m_x; m_y = v.m_y; m_z = v.m_z; }
	VectorC& operator-=(const VectorC& v) { m_x -= v.m_x; m_y -= v.m_y; m_z -= v.m_z; return *this; }
	VectorC& operator*=(float s) { m_x *= s; m_y *= s; m_z *= s; return *this; }
	float Dot(const VectorC& o) const { return (m_x * o.m_x) + (m_y * o.m_y) + (m_z * o.m_z); }
};
template <class V> inline float LenSq(const V& v) { return (v.m_z * v.m_z + v.m_y * v.m_y) + v.m_x * v.m_x; }
template <class V> inline V Diff(const V& a, const V& b) { V r = a; r -= b; return r; }
template <class V> struct Rec { V m_pos; V m_dir; float m_w0, m_w1, m_u; };
template <class V> struct Sec { char pad[0xa8]; Rec<V> m_quads[8]; };
void Adv(void* s, float* p, int f);

#define BODY(V, SECOND) \
	int quad = *p_quad; Sec<V>* section = *p_section; int steps = 0; Sec<V>* lastSection; int lastQuad; \
	do { \
		lastQuad = quad; lastSection = section; \
		if (p_forward) { if (quad == 7) { Adv(&section, p_pos, 1); quad = 0; } else quad++; } \
		else if (quad == 0) { Adv(&section, p_pos, 0); quad = 7; } else quad--; \
		Rec<V>* rec = &lastSection->m_quads[lastQuad]; \
		float width = rec->m_w0; if (width > rec->m_w1) width = rec->m_w1; \
		V d = Diff(*(V*) p_pos, rec->m_pos); \
		float distSq = LenSq(d); \
		if (distSq > width * width + 40.0f) { SECOND } \
		V t = rec->m_dir; if (!p_forward) t *= -1.0f; \
		if (d.Dot(t) < 0.0f) break; \
		steps++; \
	} while (steps < 100); \
	*p_section = lastSection; *p_quad = lastQuad;

#define SIG(name, V) void name(Sec<V>** p_section, int* p_quad, float* p_pos, int p_forward)

SIG(s_base, Vector) { BODY(Vector, Vector e = Diff(*(Vector*) p_pos, section->m_quads[quad].m_pos); if (LenSq(e) < distSq) continue;) }
SIG(s_opeq, VectorA) { BODY(VectorA, VectorA e = Diff(*(VectorA*) p_pos, section->m_quads[quad].m_pos); if (LenSq(e) < distSq) continue;) }
SIG(s_opeq2, VectorA) { BODY(VectorA, VectorA e; e = Diff(*(VectorA*) p_pos, section->m_quads[quad].m_pos); if (LenSq(e) < distSq) continue;) }
SIG(s_cctor, VectorC) { BODY(VectorC, VectorC e = Diff(*(VectorC*) p_pos, section->m_quads[quad].m_pos); if (LenSq(e) < distSq) continue;) }
SIG(s_tmp, Vector) { BODY(Vector, if (LenSq(Diff(*(Vector*) p_pos, section->m_quads[quad].m_pos)) < distSq) continue;) }
SIG(s_inpl, Vector) { BODY(Vector, Vector e = *(Vector*) p_pos; e -= section->m_quads[quad].m_pos; if (LenSq(e) < distSq) continue;) }
SIG(s_assign, Vector) { BODY(Vector, Vector e; e = Diff(*(Vector*) p_pos, section->m_quads[quad].m_pos); if (LenSq(e) < distSq) continue;) }
template <class V> inline V Diff2(const V& a, const V& b) { V r = a; return r -= b; }
template <class V> inline V Diff3(const V& a, const V& b) { return V(a) -= b; }
SIG(s_d2, Vector) { BODY(Vector, Vector e = Diff2(*(Vector*) p_pos, section->m_quads[quad].m_pos); if (LenSq(e) < distSq) continue;) }
SIG(s_d3, Vector) { BODY(Vector, Vector e = Diff3(*(Vector*) p_pos, section->m_quads[quad].m_pos); if (LenSq(e) < distSq) continue;) }
SIG(s_d2a, VectorA) { BODY(VectorA, VectorA e = Diff2(*(VectorA*) p_pos, section->m_quads[quad].m_pos); if (LenSq(e) < distSq) continue;) }
SIG(s_d2tmp, Vector) { BODY(Vector, if (LenSq(Diff2(*(Vector*) p_pos, section->m_quads[quad].m_pos)) < distSq) continue;) }
