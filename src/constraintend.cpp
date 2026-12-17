#include "speedconv.h"
#include "constraint.h"

#include "maths.h"

// Compilation unit 0x4cdd50 - 0x4ce3a0: cMaterialPoint, one end of a cPassiveForceObject. 0x4cdd50 (jmp
// thunk) / 0x4cdd60: the compiler-generated maths.h 2 pi initialiser (not annotated).

// FUNCTION: LEGORACERS2 0x4cdd70
void cMaterialPoint::InitialiseWR(sInitMaterialPoint* p_attach, int p_static)
{
	if (!p_attach) {
		m_body = 0;
		m_local = Vector(0, 0, 0);
		m_static = 1;
		return;
	}

	m_body = (cMobilePhysics*) p_attach->m_body;
	m_local = p_attach->m_point;
	if (p_static) {
		m_static = 1;
	}
	else {
		m_static = !m_body->IsMobile(0);
	}
}

// FUNCTION: LEGORACERS2 0x4cde00
void cMaterialPoint::Initialise(sInitMaterialPoint* p_attach)
{
	if (p_attach) {
		InitialiseWR(p_attach, 0);
		if (m_static) {
			m_local *= *m_body->GetMatrix();
			m_local += *m_body->GetPos();
		}
	}
}

// FUNCTION: LEGORACERS2 0x4cde60
void cMaterialPoint::GetWorldPos(Vector& p_out)
{
	if (m_static) {
		p_out = m_local;
		return;
	}

	p_out = m_worldRelPos;
	p_out += *m_body->GetPos();
}

// FUNCTION: LEGORACERS2 0x4cdec0
void cMaterialPoint::CacheWorldRelPos()
{
	if (m_static) {
		m_worldRelPos = m_local;
		return;
	}

	m_worldRelPos = m_local;
	m_worldRelPos *= *m_body->GetMatrix();
}

// FUNCTION: LEGORACERS2 0x4cdf10
void cMaterialPoint::GetWorldVel(Vector& p_out)
{
	if (m_static) {
		p_out = Vector(0, 0, 0);
		return;
	}

	Vector offset = m_worldRelPos;
	cMobilePhysics* body = m_body;
	p_out.Cross(body->m_w, offset);
	p_out += body->m_vel;
}

// FUNCTION: LEGORACERS2 0x4cdff0
void cMaterialPoint::CacheAccelVec()
{
	if (m_static) {
		m_accelVec = Vector(0, 0, 0);
		return;
	}

	cMobilePhysics* body = m_body;
	Vector offset = m_worldRelPos;
	Vector centripetal;
	centripetal.Cross(body->m_w, offset);
	centripetal.Cross(body->m_w, centripetal);
	m_accelVec = centripetal;

	Vector angularAccel;
	angularAccel.Cross(body->m_l, body->m_w);
	angularAccel *= body->m_invI;
	Vector tangential;
	tangential.Cross(angularAccel, offset);
	m_accelVec += tangential;
}

// FUNCTION: LEGORACERS2 0x4ce1c0
void cMaterialPoint::GetWorldAcceleration(Vector& p_out)
{
	cMobilePhysics* body = m_body;
	if (m_static || FUN_inline_IsFrozen(body)) {
		p_out = Vector(0, 0, 0);
		return;
	}

	float invMass = body->m_invMass;
	p_out.m_x = invMass * body->m_f.m_x;
	p_out.m_y = invMass * body->m_f.m_y;
	p_out.m_z = invMass * body->m_f.m_z;
	Vector offset = m_worldRelPos;
	p_out.m_x = m_accelVec.m_x + p_out.m_x;
	p_out.m_y = m_accelVec.m_y + p_out.m_y;
	p_out.m_z = m_accelVec.m_z + p_out.m_z;

	Vector alpha = body->m_t;
	alpha *= body->m_invI;
	Vector tangential;
	tangential.Cross(alpha, offset);
	p_out += tangential;
}

// FUNCTION: LEGORACERS2 0x4ce300
void cMaterialPoint::GetEffectiveInvMassMatrix(Matrix& p_out)
{
	if (m_static) {
		FUN_inline_SetDiagonal(&p_out, 0.0f);
		return;
	}

	Vector offset = m_worldRelPos;
	cMobilePhysics* body = m_body;
	Matrix skew;
	skew.CreateSkewSymTransSquared(offset);
	p_out.GetMatMul(body->m_invI, skew);

	float invMass = body->m_invMass;
	p_out.m_m[0][0] += invMass;
	p_out.m_m[1][1] += invMass;
	p_out.m_m[2][2] += invMass;
}
