#include "speedconv.h"
#include "constraint.h"

#include "maths.h"

// Compilation unit 0x4cdd50 - 0x4ce3a0: cMaterialPoint, one end of a cPassiveForceObject. 0x4cdd50 (jmp
// thunk) / 0x4cdd60: the compiler-generated maths.h 2 pi initialiser (not annotated).

// FUNCTION: LEGORACERS2 0x4cdd70
void cMaterialPoint::InitialiseWR(const sUnk0x4cdd70Attach* p_attach, int p_static)
{
	if (!p_attach) {
		m_body = 0;
		m_local = Vector(0, 0, 0);
		m_static = 1;
		return;
	}

	m_body = p_attach->m_body;
	m_local = p_attach->m_point;
	if (p_static) {
		m_static = 1;
	}
	else {
		m_static = !m_body->VTable0x00(0);
	}
}

// FUNCTION: LEGORACERS2 0x4cde00
void cMaterialPoint::Initialise(const sUnk0x4cdd70Attach* p_attach)
{
	if (p_attach) {
		InitialiseWR(p_attach, 0);
		if (m_static) {
			m_local.FUN_004a4e00(*m_body->VTable0x18());
			m_local += *m_body->VTable0x14();
		}
	}
}

// FUNCTION: LEGORACERS2 0x4cde60
void cMaterialPoint::GetWorldPos(Vector* p_out)
{
	if (m_static) {
		*p_out = m_local;
		return;
	}

	*p_out = m_unk0x1c;
	*p_out += *m_body->VTable0x14();
}

// FUNCTION: LEGORACERS2 0x4cdec0
void cMaterialPoint::CacheWorldRelPos()
{
	if (m_static) {
		m_unk0x1c = m_local;
		return;
	}

	m_unk0x1c = m_local;
	m_unk0x1c.FUN_004a4e00(*m_body->VTable0x18());
}

// FUNCTION: LEGORACERS2 0x4cdf10
void cMaterialPoint::GetWorldVel(Vector* p_out)
{
	if (m_static) {
		*p_out = Vector(0, 0, 0);
		return;
	}

	Vector offset = m_unk0x1c;
	cUnk0x54RigidView* body = m_body;
	p_out->FUN_inline_Cross(body->m_unk0xcc, offset);
	*p_out += body->m_unk0xc0;
}

// FUNCTION: LEGORACERS2 0x4cdff0
void cMaterialPoint::CacheAccelVec()
{
	if (m_static) {
		m_unk0x10 = Vector(0, 0, 0);
		return;
	}

	cUnk0x54RigidView* body = m_body;
	Vector offset = m_unk0x1c;
	Vector centripetal;
	centripetal.FUN_inline_Cross(body->m_unk0xcc, offset);
	centripetal.FUN_inline_Cross(body->m_unk0xcc, centripetal);
	m_unk0x10 = centripetal;

	Vector angularAccel;
	angularAccel.FUN_inline_Cross(body->m_unk0xb4, body->m_unk0xcc);
	angularAccel.FUN_004a4e00(body->m_unk0xd8);
	Vector tangential;
	tangential.FUN_inline_Cross(angularAccel, offset);
	m_unk0x10 += tangential;
}

// FUNCTION: LEGORACERS2 0x4ce1c0
void cMaterialPoint::GetWorldAcceleration(Vector* p_out)
{
	cUnk0x54RigidView* body = m_body;
	if (m_static || body->FUN_inline_IsFrozen()) {
		*p_out = Vector(0, 0, 0);
		return;
	}

	float invMass = body->m_unk0x124;
	p_out->m_x = invMass * body->m_unk0xfc.m_x;
	p_out->m_y = invMass * body->m_unk0xfc.m_y;
	p_out->m_z = invMass * body->m_unk0xfc.m_z;
	Vector offset = m_unk0x1c;
	p_out->m_x = m_unk0x10.m_x + p_out->m_x;
	p_out->m_y = m_unk0x10.m_y + p_out->m_y;
	p_out->m_z = m_unk0x10.m_z + p_out->m_z;

	Vector alpha = body->m_unk0x108;
	alpha.FUN_004a4e00(body->m_unk0xd8);
	Vector tangential;
	tangential.FUN_inline_Cross(alpha, offset);
	*p_out += tangential;
}

// FUNCTION: LEGORACERS2 0x4ce300
void cMaterialPoint::GetEffectiveInvMassMatrix(Matrix* p_out)
{
	if (m_static) {
		FUN_inline_SetDiagonal(p_out, 0.0f);
		return;
	}

	Vector offset = m_unk0x1c;
	cUnk0x54RigidView* body = m_body;
	Matrix skew;
	skew.CreateSkewSymTransSquared(offset);
	p_out->GetMatMul(body->m_unk0xd8, skew);

	float invMass = body->m_unk0x124;
	p_out->m_m[0][0] += invMass;
	p_out->m_m[1][1] += invMass;
	p_out->m_m[2][2] += invMass;
}
