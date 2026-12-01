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
struct Matrix {
	float m_m[3][3];
	Vector GetCol(int i) const { return Vector(m_m[0][i], m_m[1][i], m_m[2][i]); }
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
void c_base() { Matrix* m = g_car->GetMatrix(); Vector fwd; fwd.Set(M0); TAIL(fwd, LenXZ, fwd = Vector(0.0f, 0.0f, 1.0f)) }
void v_setr() { Matrix* m = g_car->GetMatrix(); Vector fwd; fwd.SetR(M0); TAIL(fwd, LenXZ, fwd = Vector(0.0f, 0.0f, 1.0f)) }
void v_setv() { Matrix* m = g_car->GetMatrix(); Vector fwd; fwd.SetV(Vector(M0)); TAIL(fwd, LenXZ, fwd = Vector(0.0f, 0.0f, 1.0f)) }
void v_opeq() { Matrix* m = g_car->GetMatrix(); VecO fwd; fwd = VecO(M0); TAIL(fwd, LenXZo, fwd = VecO(0.0f, 0.0f, 1.0f)) }
void v_opeq_ctor() { Matrix* m = g_car->GetMatrix(); VecO fwd(M0); TAIL(fwd, LenXZo, fwd = VecO(0.0f, 0.0f, 1.0f)) }
void v_copyinit() { Matrix* m = g_car->GetMatrix(); Vector fwd = Vector(M0); TAIL(fwd, LenXZ, fwd = Vector(0.0f, 0.0f, 1.0f)) }
void v_ptr() { Matrix* m = g_car->GetMatrix(); Vector fv; Vector* f = &fv; f->Set(M0); f->m_y = 0.0f; if (LenXZ(*f) < 0.001f) { *f = Vector(0.0f, 0.0f, 1.0f); } f->Normalize(); g_out = f->m_x; }
void v_tmpset() { Matrix* m = g_car->GetMatrix(); Vector fwd; Vector t; t.Set(M0); fwd = t; TAIL(fwd, LenXZ, fwd = Vector(0.0f, 0.0f, 1.0f)) }
void v_assign_after() { Matrix* m = g_car->GetMatrix(); Vector fwd; fwd = Vector(M0); fwd.m_y = 0.0f; if (LenXZ(fwd) < 0.001f) { fwd.Set(0.0f, 0.0f, 1.0f); } fwd.Normalize(); g_out = fwd.m_x; }
