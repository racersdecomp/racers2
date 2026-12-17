#include "speedconv.h"
#include "wheel.h"

#include "maths.h"
#include "objflags.h"
#include "collisiongrid.h"
#include "aicontroller.h"

#include <math.h>

// Unit 0x4cc800 - 0x4cd7a0. 0x4cc800 (jmp thunk) / 0x4cc810: the maths.h 2 pi initialiser (not
// annotated); 0x4cd720 (jmp thunk) / 0x4cd730 construct g_wheelFactory. 0x4cd780 / 0x4cd790 are
// the cMobilePhysics-slot thunks (sub ecx, 0x58; jmp) of VTable0x20 / VTable0x24.


// GLOBAL: LEGORACERS2 0x5368b8
const float g_wheelMaxForce = 20000.0f;

// FUNCTION: LEGORACERS2 0x4cc820
cWheel::cWheel(sInitWheel* p_desc)
	: cGeneralMobileFadable(9, p_desc), m_steerFactor(p_desc->m_controlFactors.m_x), m_brakeFactor(p_desc->m_controlFactors.m_y),
	  m_driveFactor(p_desc->m_controlFactors.m_z), m_suspensionAxis(p_desc->m_suspensionAxis),
	  m_axleAxis(p_desc->m_axleAxis), m_radius(p_desc->m_radius),
	  m_springStiffness(-p_desc->m_springStiffness), m_damping(-p_desc->m_damping),
	  m_restCompression(p_desc->m_restCompression), m_friction(p_desc->m_friction),
	  m_inverseSpinInertia(p_desc->m_inverseSpinInertia), m_contactHeightScale(p_desc->m_contactHeightScale),
	  m_wheelBit(p_desc->m_wheelBit)
{
}

// FUNCTION: LEGORACERS2 0x4cc930
int cWheel::GetObjectSize()
{
	return sizeof(cWheel);
}

// FUNCTION: LEGORACERS2 0x4cc940
void cWheel::InitialiseObject()
{
	cGeneralMobile::InitialiseObject();
	GetControl().SetAIData(tAIDataIgnored);
	m_contactNormal = Vector(0, 0, 0);
	m_contactFrame = 0;
	m_unk0x258 = 0;
	m_rollAngle = 0;
	m_spinSpeed = 0;
	m_touchedObject = 0;
	m_linkedParent = 0;
	m_partner = 0;
	m_stateFrames = 0;
	m_inContact = 0;
	m_slipSpeed = 0;
	m_smoothedCompression = m_restCompression;
	m_mountPos = Vector(-99999.0f, -99999.0f, -99999.0f);
}

// FUNCTION: LEGORACERS2 0x4cca10
void cWheel::YouveBeenLinked()
{
	m_linkedParent = m_parent;
	m_mountPos = m_offsetPos;
}

// FUNCTION: LEGORACERS2 0x4cca40
void cWheel::YouveBeenUnlinked()
{
	m_linkedParent = 0;
}

// FUNCTION: LEGORACERS2 0x4cca50
cCar* cWheel::GetpCar()
{
	return (cCar*) m_parent;
}

// FUNCTION: LEGORACERS2 0x4cca60
int cWheel::PreventCollisionImpulse(cCollisionInfo* p_contact)
{
	if (m_parent) {
		p_contact->m_flags = 0x20;
	}
	return 0;
}

// FUNCTION: LEGORACERS2 0x4cca80
void cWheel::StoreSpecialContact(cCollisionInfo* contact)
{
	if (m_parent) {
		cAtomPhysics* shapeA = contact->m_objects[0];
		cAtomPhysics* shapeB = contact->m_objects[1];
		if (shapeA->IsMobile(0) && shapeB->IsMobile(0)) {
			return;
		}

		if (m_contactFrame != cAtomPhysics::UniqueFrameID) {
			SetupContactPoints(contact);
			m_contactNormal = contact->m_normal;
			m_unk0x258 = contact->m_depth;
			float y = m_contactNormal.m_y;
			if (0.25f <= y) {
				m_contactFrame = cAtomPhysics::UniqueFrameID;
			}
		}
	}
}

// FUNCTION: LEGORACERS2 0x4ccb10
int cWheel::PreparePhysics()
{
	if (m_parent != m_linkedParent) {
		Vector saved = m_mountPos;
		if (m_parent) {
			UnlinkFromParent(1);
		}
		LinkToParent(m_linkedParent, 1);
		m_mountPos = saved;
	}

	cCar* car = GetpCar();
	if (!m_parent) {
		return StandardPreparePhysics();
	}

	if (m_contactFrame != cAtomPhysics::UniqueFrameID) {
		if (!m_inContact) {
			m_stateFrames++;
			return 0;
		}
		m_inContact = 0;
		m_stateFrames = 0;
		if (car) {
			car->m_contactWheelBits &= ~m_wheelBit;
		}
	}
	else {
		if (m_inContact) {
			m_stateFrames++;
		}
		else {
			m_inContact = 1;
			m_stateFrames = 0;
			if (car) {
				car->m_contactWheelBits |= m_wheelBit;
			}
		}
		m_ends[0].CacheWorldRelPos();
		m_ends[1].CacheWorldRelPos();
	}
	return 0;
}

// FUNCTION: LEGORACERS2 0x4ccc40
int cWheel::UpdatePhysics()
{
	if (!m_parent) {
		return StandardUpdatePhysics();
	}

	cCar* car = GetpCar();
	if (car->m_killMotionTime > 0.0f) {
		ZeroKineticEnergy();
	}

	if (!(car->m_contactWheelBits & m_wheelBit)) {
		MoveTheWheel(m_restCompression, 0);
		m_touchedObject = 0;
		m_slipSpeed = 0;
		if (car->DetachWheels()) {
			UnlinkFromParent(0);
		}
		return 1;
	}

	cMobilePhysics* body = (cMobilePhysics*) m_parent->m_pPhysicsObject;
	Vector axis = m_suspensionAxis;
	axis *= *body->GetMatrix();
	int other = 0;
	if (m_ends[0].m_body == body) {
		other = 1;
	}
	m_touchedObject = m_ends[other].m_body->m_owner;

	Vector groundPoint;
	m_ends[other].GetWorldPos(groundPoint);

	Vector p = m_mountPos;
	p *= *body->GetMatrix();
	p += *body->GetPos();
	p -= groundPoint;

	float compression = axis.Dot(p);
	float limit = m_restCompression + m_restCompression;
	if (compression > limit) {
		compression = limit;
	}
	if (compression < 0.0f) {
		compression = 0.0f;
	}

	Vector groundVel;
	m_ends[other].GetWorldVel(groundVel);
	Vector bodyVel;
	GetOffsetFromParentVelWS(m_mountPos, bodyVel);

	Vector n = bodyVel;
	n -= groundVel;
	float force = (compression - m_restCompression) * m_springStiffness + n.Dot(axis) * m_damping;
	if (force < 0.0f) {
		force = 0.0f;
	}
	else if (force > g_wheelMaxForce) {
		force = 20000.0f;
	}

	n.m_x = axis.m_x * force;
	n.m_y = axis.m_y * force;
	n.m_z = axis.m_z * force;
	if (n.Dot(m_contactNormal) <= 0.0f) {
		n = Vector(0, 0, 0);
		force = 0.0f;
		compression = m_restCompression;
	}

	float friction = m_friction;
	Quaternion q;
	GetWheelDirection(q, 0);
	q *= *body->GetRot();
	Matrix m;
	m = q;

	Vector rel;
	GetWorldVelocityDiff(rel);
	rel *= -1.0f;

	Vector spinAxis;
	spinAxis.Cross(m_axleAxis, m_suspensionAxis);
	spinAxis *= m;
	m_rollingVelocity = spinAxis;
	m_rollingVelocity *= m_spinSpeed * m_radius;
	rel += m_rollingVelocity;

	float normalPart = -rel.Dot(m_contactNormal);
	rel.m_x = normalPart * m_contactNormal.m_x + rel.m_x;
	rel.m_y = normalPart * m_contactNormal.m_y + rel.m_y;
	rel.m_z = normalPart * m_contactNormal.m_z + rel.m_z;

	float slip = rel.GetLength();
	m_slipSpeed = slip;
	Vector sideForce;
	sideForce.Set(0.0f, 0.0f, 0.0f);
	float torque = 0.0f;
	if (slip > 0.0001f) {
		limit = friction * force;		// one variable with the travel limit
		if (slip < 0.25f) {
			limit = (slip * 4.0f) * limit;
		}
		sideForce.m_x = (limit = limit / slip) * rel.m_x;
		sideForce.m_y = rel.m_y * limit;
		sideForce.m_z = rel.m_z * limit;
		torque = -(spinAxis.Dot(sideForce) * m_radius);
	}

	Vector local = m_ends[1 - other].m_local;
	local.m_y = local.m_y * m_contactHeightScale;
	m_ends[1 - other].m_local = local;
	cMaterialPoint* own = &m_ends[1 - other];
	own->CacheWorldRelPos();

	other = m_stateFrames;		// one variable with the end index
	if (m_partner && m_partner->m_inContact) {
		other = (m_partner->m_stateFrames + other) >> 1;
	}
	limit = (float) other * 0.1f;		// and again
	if (limit > 1.0f) {
		limit = 1.0f;
	}
	sideForce.m_x = sideForce.m_x * limit;
	sideForce.m_y = sideForce.m_y * limit;
	sideForce.m_z = limit * sideForce.m_z;

	if (m_inContact) {
		m_force = n;
		m_force += sideForce;
		ApplyForce(0);
	}

	MoveTheWheel(compression, torque);
	if (car && car->DetachWheels()) {
		UnlinkFromParent(0);
	}
	return 1;
}

// FUNCTION: LEGORACERS2 0x4cd2d0
void cWheel::GetWheelDirection(Quaternion& p_out, int p_relative)
{
	float angle = 0.0f;
	cCar* car = GetpCar();
	if (car) {
		angle = car->GetSteerAngle(m_steerFactor);
	}

	if (p_relative) {
		if (m_wheelBit & (tWheelBitFront0 | tWheelBitRear0)) {
			angle = angle + g_pi;
		}
		angle = angle * 0.5f;
		Vector axis;
		axis.m_x = 0.0f;
		axis.m_y = sinf(angle);
		axis.m_z = 0.0f;
		Quaternion q;
		q.Vector::operator=(axis);
		q.m_w = cosf(angle);
		p_out = q;
		return;
	}

	angle = angle * 0.5f;
	float s = sinf(angle);
	Matrix* m = car->GetMatrix();
	Vector axis;
	axis.Set(m->m_m[0][1], m->m_m[1][1], m->m_m[2][1]);
	axis *= s;
	Quaternion q;
	q.Vector::operator=(axis);
	q.m_w = cosf(angle);
	p_out = q;
}


// FUNCTION: LEGORACERS2 0x4cd3e0
void cWheel::MoveTheWheel(float p_compression, float p_torque)
{
	float base = 0.0f;
	float drive = 0.0f;
	cCar* car = GetpCar();
	if (car) {
		base = car->GetBrakeTorqueMagnitude(m_brakeFactor);
	}

	float target = base + AbsBits(m_spinSpeed) + 100.0f;
	float speed = m_spinSpeed;
	if (speed < 0.0f) {
		target = -target;
	}
	float error = p_torque - target;

	if (car) {
		drive = -car->GetEngineTorque(m_driveFactor, speed);
	}

	float slip = cMobilePhysics::DeltaTime * m_inverseSpinInertia * drive + m_spinSpeed;
	m_spinSpeed = slip;
	float next = cMobilePhysics::DeltaTime * m_inverseSpinInertia * error + slip;
	if (slip >= 0.001f && next < 0.001f) {
		next = -0.001f;
	}
	if (slip <= -0.001f && next > -0.001f) {
		next = 0.001f;
	}
	m_spinSpeed = next;

	m_rollAngle = next * cMobilePhysics::DeltaTime + m_rollAngle;
	if (m_rollAngle > g_pi + g_pi) {
		m_rollAngle = m_rollAngle - (g_pi + g_pi);
	}
	if (m_rollAngle < 0.0f) {
		m_rollAngle = g_pi + g_pi + m_rollAngle;
	}

	float angle = m_rollAngle;
	if (m_wheelBit & (tWheelBitFront0 | tWheelBitRear0)) {
		angle = (g_pi + g_pi) - m_rollAngle;
	}

	m_smoothedCompression = (p_compression - m_smoothedCompression) * 0.125f + m_smoothedCompression;
	float offset = -(m_smoothedCompression - m_radius);
	Vector v = m_suspensionAxis;
	v *= offset;
	v += m_mountPos;
	m_offsetPos = v;

	// Rolling rotation about the wheel's local x axis (the axle): (sin, 0, 0, cos).
	v.Set(sinf(angle * 0.5f), 0.0f, 0.0f);
	Quaternion spinQuat;
	spinQuat.Vector::operator=(v);
	spinQuat.m_w = cosf(angle * 0.5f);

	Quaternion q;
	GetWheelDirection(q, 1);
	q *= spinQuat;
	m_offsetOri = q;
}

// FUNCTION: LEGORACERS2 0x4cd6a0
void cWheel::ZeroKineticEnergy()
{
	Vector zero;
	zero.m_x = 0;
	zero.m_y = 0;
	zero.m_z = 0;
	m_w = zero;
	m_vel = zero;
	m_l = zero;
	m_p = zero;
	m_spinSpeed = 0;
}

// GLOBAL: LEGORACERS2 0x67b690
cRegisterWheel g_wheelFactory = cRegisterWheel("cWheel");

// GLOBAL: LEGORACERS2 0x54aa94
cObjectFactory* pRegisterWheel = &g_wheelFactory;
