// x87c lab 10: is it the operator or the access path that stops cross-statement x87 forwarding?
struct Vector {
	float m_x, m_y, m_z;
	Vector& operator*=(float s) { m_x *= s; m_y *= s; m_z *= s; return *this; }
	Vector& operator+=(const Vector& v) { m_x += v.m_x; m_y += v.m_y; m_z += v.m_z; return *this; }
	void Normalize();
};
struct Obj {
	char m_pad[0x208];
	Vector m_pos;
	void A(const Vector& hit);
	void B(const Vector& hit);
	void C(const Vector& hit);
	void D(const Vector& hit);
};
extern Vector g_v;
void c_base() {}
// direct member, statements
void Obj::A(const Vector& hit)
{
	m_pos.m_x = m_pos.m_x * 0.1f; m_pos.m_y = m_pos.m_y * 0.1f; m_pos.m_z = m_pos.m_z * 0.1f;
	m_pos.m_x = hit.m_x + m_pos.m_x; m_pos.m_y = hit.m_y + m_pos.m_y; m_pos.m_z = hit.m_z + m_pos.m_z;
}
// direct member, operators
void Obj::B(const Vector& hit) { m_pos *= 0.1f; m_pos += hit; }
// pointer local, operators
void Obj::C(const Vector& hit) { Vector* p = &m_pos; *p *= 0.1f; *p += hit; }
// local escaped vector, operators
void D2(const Vector& hit) { Vector v = g_v; v *= 0.1f; v += hit; v.Normalize(); g_v = v; }
void Obj::D(const Vector& hit) { Vector& r = m_pos; r *= 0.1f; r += hit; }
