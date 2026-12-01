// x87c lab 9: do inline Vector operators (*=, +=) keep every member store and reload (no cross-statement x87
// forwarding / dead-store elimination), where the same arithmetic written as member statements is fused?
// Original 0x488d90 (oilslick): pos*0.1 stored x,y,z, then `fld hit.x; fadd pos.x; fstp pos.x` x3.
// Ours (member statements): `fld pos.x; fmul 0.1; fadd hit.x; fstp pos.x` (intermediate store gone).
struct Vector {
	float m_x, m_y, m_z;
	Vector& operator*=(float s) { m_x *= s; m_y *= s; m_z *= s; return *this; }
	Vector& operator+=(const Vector& v) { m_x += v.m_x; m_y += v.m_y; m_z += v.m_z; return *this; }
	void Add(const Vector& v) { m_x = v.m_x + m_x; m_y = v.m_y + m_y; m_z = v.m_z + m_z; }
	void Scale(float s) { m_x = m_x * s; m_y = m_y * s; m_z = m_z * s; }
};
struct Obj {
	char m_pad[0x208];
	Vector m_pos;
	void Run(const Vector& n, const Vector& hit);
	void Run1(const Vector& n, const Vector& hit);
	void Run2(const Vector& n, const Vector& hit);
	void Run3(const Vector& n, const Vector& hit);
	void Run4(const Vector& n, const Vector& hit);
	void Run5(const Vector& n, const Vector& hit);
};
extern void Use(Vector* a);

void c_base() {}

// ours today
void Obj::Run(const Vector& n, const Vector& hit)
{
	Vector* pos = &m_pos;
	*pos = n;
	pos->m_y = pos->m_y * 0.1f;
	pos->m_x = pos->m_x * 0.1f;
	pos->m_z = pos->m_z * 0.1f;
	pos->m_x = hit.m_x + pos->m_x;
	pos->m_y = hit.m_y + pos->m_y;
	pos->m_z = hit.m_z + pos->m_z;
}

void Obj::Run1(const Vector& n, const Vector& hit)
{
	Vector* pos = &m_pos;
	*pos = n;
	*pos *= 0.1f;
	*pos += hit;
}

void Obj::Run2(const Vector& n, const Vector& hit)
{
	m_pos = n;
	m_pos *= 0.1f;
	m_pos += hit;
}

void Obj::Run3(const Vector& n, const Vector& hit)
{
	Vector* pos = &m_pos;
	*pos = n;
	pos->Scale(0.1f);
	pos->Add(hit);
}

void Obj::Run4(const Vector& n, const Vector& hit)
{
	Vector* pos = &m_pos;
	*pos = n;
	pos->m_x = pos->m_x * 0.1f;
	pos->m_y = pos->m_y * 0.1f;
	pos->m_z = pos->m_z * 0.1f;
	pos->m_x = hit.m_x + pos->m_x;
	pos->m_y = hit.m_y + pos->m_y;
	pos->m_z = hit.m_z + pos->m_z;
}

void Obj::Run5(const Vector& n, const Vector& hit)
{
	Vector* pos = &m_pos;
	*pos = n;
	*pos *= 0.1f;
	pos->Add(hit);
}
