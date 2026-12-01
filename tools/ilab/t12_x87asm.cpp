// x87c lab: when does c2 keep EVERY member store of a local Vector (no dead-store elimination of a member that is
// overwritten next, no x87 forwarding of the last stored member into the next read)?
// Original shape (0x453a60 / 0x459ed0 / 0x455070): fld m02; fstp v.x; fld m12; fstp v.y; fld m22; fstp v.z; v.y = 0
// (mov imm); then v.x*v.x + v.z*v.z both reloaded from memory. Ours: v.y store from Set eliminated, v.z kept on the
// x87 (fst + fld st(0)). v later goes to an out-of-line member (Normalize), in both.
struct Vector {
	float m_x, m_y, m_z;
	void SetR(const float& x, const float& y, const float& z) { m_x = x; m_y = y; m_z = z; }
	void SetV(const Vector& v) { m_x = v.m_x; m_y = v.m_y; m_z = v.m_z; }
	void Set(float x, float y, float z) { m_x = x; m_y = y; m_z = z; }
	void SetP(float x, float y, float z) { float* p = &m_x; p[0] = x; p[1] = y; p[2] = z; }
	Vector() {}
	Vector(float x, float y, float z) { m_x = x; m_y = y; m_z = z; }
	void ZeroY() { m_y = 0.0f; }
	float& Y() { return m_y; }
	void Normalize();
};
struct VecO {
	float m_x, m_y, m_z;
	VecO() {}
	VecO(float x, float y, float z) { m_x = x; m_y = y; m_z = z; }
	VecO& operator=(const VecO& v) { m_x = v.m_x; m_y = v.m_y; m_z = v.m_z; return *this; }
	void Normalize();
};
inline float LenXZo(const VecO& v) { return v.m_x * v.m_x + v.m_z * v.m_z; }
struct VecA {
	float m_v[3];
	void Set(float x, float y, float z) { m_v[0] = x; m_v[1] = y; m_v[2] = z; }
	void Normalize();
};
inline int FtoI(float f)
{
	int i;
	__asm {
		fld f
		fistp i
	}
	return i;
}
extern int g_i;
struct Matrix {
	float m_m[3][3];
	Vector GetCol(int i) const { return Vector(m_m[0][i], m_m[1][i], m_m[2][i]); }
	float Get(int r, int c) const { return m_m[r][c]; }
};
struct Car {
	virtual void f0();
	virtual Matrix* GetMatrix();
};
extern Car* g_car;
extern float g_out;

inline float LenXZo2(const Vector& v);
inline float LenXZ(const Vector& v) { return v.m_x * v.m_x + v.m_z * v.m_z; }
inline float LenXZv(Vector v) { return v.m_x * v.m_x + v.m_z * v.m_z; }
inline float LenXZa(const VecA& v) { return v.m_v[0] * v.m_v[0] + v.m_v[2] * v.m_v[2]; }


#define TAIL(F, LEN, ONE) 	F.m_y = 0.0f; 	if (LEN(F) < 0.001f) { ONE; } 	F.Normalize(); 	g_out = F.m_x;
#define M0 m->m_m[0][2], m->m_m[1][2], m->m_m[2][2]

#define REST(F) if (LenXZ(F) < 0.001f) { F = Vector(0.0f, 0.0f, 1.0f); } F.Normalize(); g_out = F.m_x;

void c_base() { Matrix* m = g_car->GetMatrix(); Vector fwd; fwd.Set(M0); fwd.m_y = 0.0f; REST(fwd) }
void v_asm() { Matrix* m = g_car->GetMatrix(); Vector fwd; fwd.Set(M0); __asm { } fwd.m_y = 0.0f; REST(fwd) }
void v_asmnop() { Matrix* m = g_car->GetMatrix(); Vector fwd; fwd.Set(M0); __asm { nop }
 fwd.m_y = 0.0f; REST(fwd) }
void v_ftoi() { Matrix* m = g_car->GetMatrix(); Vector fwd; fwd.Set(M0); g_i = FtoI(m->m_m[0][0]); fwd.m_y = 0.0f; REST(fwd) }
void v_asmlater() { Matrix* m = g_car->GetMatrix(); Vector fwd; fwd.Set(M0); fwd.m_y = 0.0f; REST(fwd) g_i = FtoI(fwd.m_z); }
void v_direct() { Matrix* m = g_car->GetMatrix(); Vector fwd; fwd.m_x = m->m_m[0][2]; fwd.m_y = m->m_m[1][2]; fwd.m_z = m->m_m[2][2]; fwd.m_y = 0.0f; REST(fwd) }
void v_setref3() { Matrix* m = g_car->GetMatrix(); Vector fwd; fwd.SetR(m->m_m[0][2], m->m_m[1][2], m->m_m[2][2]); fwd.m_y = 0.0f; REST(fwd) }
void v_getter() { Matrix* m = g_car->GetMatrix(); Vector fwd; fwd.m_x = m->Get(0, 2); fwd.m_y = m->Get(1, 2); fwd.m_z = m->Get(2, 2); fwd.m_y = 0.0f; REST(fwd) }
void v_setget() { Matrix* m = g_car->GetMatrix(); Vector fwd; fwd.Set(m->Get(0, 2), m->Get(1, 2), m->Get(2, 2)); fwd.m_y = 0.0f; REST(fwd) }
