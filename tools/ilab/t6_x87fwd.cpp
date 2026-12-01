// x87c lab: when does c2 keep EVERY member store of a local Vector (no dead-store elimination of a member that is
// overwritten next, no x87 forwarding of the last stored member into the next read)?
// Original shape (0x453a60 / 0x459ed0 / 0x455070): fld m02; fstp v.x; fld m12; fstp v.y; fld m22; fstp v.z; v.y = 0
// (mov imm); then v.x*v.x + v.z*v.z both reloaded from memory. Ours: v.y store from Set eliminated, v.z kept on the
// x87 (fst + fld st(0)). v later goes to an out-of-line member (Normalize), in both.
struct Vector {
	float m_x, m_y, m_z;
	void Set(float x, float y, float z) { m_x = x; m_y = y; m_z = z; }
	void SetP(float x, float y, float z) { float* p = &m_x; p[0] = x; p[1] = y; p[2] = z; }
	Vector() {}
	Vector(float x, float y, float z) { m_x = x; m_y = y; m_z = z; }
	void Normalize();
};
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

inline float LenXZ(const Vector& v) { return v.m_x * v.m_x + v.m_z * v.m_z; }
inline float LenXZv(Vector v) { return v.m_x * v.m_x + v.m_z * v.m_z; }
inline float LenXZa(const VecA& v) { return v.m_v[0] * v.m_v[0] + v.m_v[2] * v.m_v[2]; }

// ours today
void c_base()
{
	Matrix* m = g_car->GetMatrix();
	Vector fwd;
	fwd.Set(m->m_m[0][2], m->m_m[1][2], m->m_m[2][2]);
	fwd.m_y = 0.0f;
	if (LenXZ(fwd) < 0.001f) {
		fwd = Vector(0.0f, 0.0f, 1.0f);
	}
	fwd.Normalize();
	g_out = fwd.m_x;
}

void v_ptrset()
{
	Matrix* m = g_car->GetMatrix();
	Vector fwd;
	fwd.SetP(m->m_m[0][2], m->m_m[1][2], m->m_m[2][2]);
	fwd.m_y = 0.0f;
	if (LenXZ(fwd) < 0.001f) {
		fwd = Vector(0.0f, 0.0f, 1.0f);
	}
	fwd.Normalize();
	g_out = fwd.m_x;
}

void v_array()
{
	Matrix* m = g_car->GetMatrix();
	VecA fwd;
	fwd.Set(m->m_m[0][2], m->m_m[1][2], m->m_m[2][2]);
	fwd.m_v[1] = 0.0f;
	if (LenXZa(fwd) < 0.001f) {
		fwd.Set(0.0f, 0.0f, 1.0f);
	}
	fwd.Normalize();
	g_out = fwd.m_v[0];
}

void v_ctor()
{
	Matrix* m = g_car->GetMatrix();
	Vector fwd(m->m_m[0][2], m->m_m[1][2], m->m_m[2][2]);
	fwd.m_y = 0.0f;
	if (LenXZ(fwd) < 0.001f) {
		fwd = Vector(0.0f, 0.0f, 1.0f);
	}
	fwd.Normalize();
	g_out = fwd.m_x;
}

void v_assigntemp()
{
	Matrix* m = g_car->GetMatrix();
	Vector fwd;
	fwd = Vector(m->m_m[0][2], m->m_m[1][2], m->m_m[2][2]);
	fwd.m_y = 0.0f;
	if (LenXZ(fwd) < 0.001f) {
		fwd = Vector(0.0f, 0.0f, 1.0f);
	}
	fwd.Normalize();
	g_out = fwd.m_x;
}

void v_getcol()
{
	Matrix* m = g_car->GetMatrix();
	Vector fwd = m->GetCol(2);
	fwd.m_y = 0.0f;
	if (LenXZ(fwd) < 0.001f) {
		fwd = Vector(0.0f, 0.0f, 1.0f);
	}
	fwd.Normalize();
	g_out = fwd.m_x;
}

void v_byval()
{
	Matrix* m = g_car->GetMatrix();
	Vector fwd;
	fwd.Set(m->m_m[0][2], m->m_m[1][2], m->m_m[2][2]);
	fwd.m_y = 0.0f;
	if (LenXZv(fwd) < 0.001f) {
		fwd = Vector(0.0f, 0.0f, 1.0f);
	}
	fwd.Normalize();
	g_out = fwd.m_x;
}

void v_ref()
{
	Matrix* m = g_car->GetMatrix();
	Vector fwdv;
	Vector& fwd = fwdv;
	fwd.Set(m->m_m[0][2], m->m_m[1][2], m->m_m[2][2]);
	fwd.m_y = 0.0f;
	if (LenXZ(fwd) < 0.001f) {
		fwd = Vector(0.0f, 0.0f, 1.0f);
	}
	fwd.Normalize();
	g_out = fwd.m_x;
}

void v_nozero()
{
	Matrix* m = g_car->GetMatrix();
	Vector fwd;
	fwd.Set(m->m_m[0][2], 0.0f, m->m_m[2][2]);
	if (LenXZ(fwd) < 0.001f) {
		fwd = Vector(0.0f, 0.0f, 1.0f);
	}
	fwd.Normalize();
	g_out = fwd.m_x;
}
