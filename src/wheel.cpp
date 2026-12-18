#include "speedconv.h"
#include "wheel.h"

#include "maths.h"
#include "objflags.h"
#include "collisiongrid.h"
#include "aicontroller.h"

#include <math.h>

// Unit 0x4cc800 - 0x4cd7a0. 0x4cc800 (jmp thunk) / 0x4cc810: the maths.h 2 pi initialiser (not
// annotated); 0x4cd720 (jmp thunk) / 0x4cd730 construct gRegisterWheel. 0x4cd780 / 0x4cd790 are
// the cMobilePhysics-slot thunks (sub ecx, 0x58; jmp) of VTable0x20 / VTable0x24.


// GLOBAL: LEGORACERS2 0x5368b8
const float g_wheelMaxForce = 20000.0f;

// FUNCTION: LEGORACERS2 0x4cc820
cWheel::cWheel(sInitWheel* p_desc)
	: cGeneralMobileFadable(9, p_desc), m_SteerFactor(p_desc->m_ControlFactors.m_x), m_BrakeFactor(p_desc->m_ControlFactors.m_y),
	  m_DriveFactor(p_desc->m_ControlFactors.m_z), m_SuspensionAxis(p_desc->m_SuspensionAxis),
	  m_AxleAxis(p_desc->m_AxleAxis), m_Radius(p_desc->m_Radius),
	  m_SpringStiffness(-p_desc->m_SpringStiffness), m_Damping(-p_desc->m_Damping),
	  m_RestCompression(p_desc->m_RestCompression), m_Friction(p_desc->m_Friction),
	  m_InverseSpinInertia(p_desc->m_InverseSpinInertia), m_ContactHeightScale(p_desc->m_ContactHeightScale),
	  m_WheelBit(p_desc->m_WheelBit)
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
	m_ContactNormal = Vector(0, 0, 0);
	m_ContactFrame = 0;
	m_unk0x258 = 0;
	m_RollAngle = 0;
	m_SpinSpeed = 0;
	m_pTouchedObject = 0;
	m_pLinkedParent = 0;
	m_pPartner = 0;
	m_StateFrames = 0;
	m_InContact = 0;
	m_SlipSpeed = 0;
	m_SmoothedCompression = m_RestCompression;
	m_MountPos = Vector(-99999.0f, -99999.0f, -99999.0f);
}

// FUNCTION: LEGORACERS2 0x4cca10
void cWheel::YouveBeenLinked()
{
	m_pLinkedParent = pParent;
	m_MountPos = OffsetPos;
}

// FUNCTION: LEGORACERS2 0x4cca40
void cWheel::YouveBeenUnlinked()
{
	m_pLinkedParent = 0;
}

// FUNCTION: LEGORACERS2 0x4cca50
cCar* cWheel::GetpCar()
{
	return (cCar*) pParent;
}

// FUNCTION: LEGORACERS2 0x4cca60
int cWheel::PreventCollisionImpulse(cCollisionInfo* p_contact)
{
	if (pParent) {
		p_contact->m_Flags = 0x20;
	}
	return 0;
}

// FUNCTION: LEGORACERS2 0x4cca80
void cWheel::StoreSpecialContact(cCollisionInfo* contact)
{
	if (pParent) {
		cAtomPhysics* shapeA = contact->m_Objects[0];
		cAtomPhysics* shapeB = contact->m_Objects[1];
		if (shapeA->IsMobile(0) && shapeB->IsMobile(0)) {
			return;
		}

		if (m_ContactFrame != cAtomPhysics::UniqueFrameID) {
			SetupContactPoints(contact);
			m_ContactNormal = contact->m_Normal;
			m_unk0x258 = contact->m_Depth;
			float y = m_ContactNormal.m_y;
			if (0.25f <= y) {
				m_ContactFrame = cAtomPhysics::UniqueFrameID;
			}
		}
	}
}

// FUNCTION: LEGORACERS2 0x4ccb10
int cWheel::PreparePhysics()
{
	if (pParent != m_pLinkedParent) {
		Vector saved = m_MountPos;
		if (pParent) {
			UnlinkFromParent(1);
		}
		LinkToParent(m_pLinkedParent, 1);
		m_MountPos = saved;
	}

	cCar* car = GetpCar();
	if (!pParent) {
		return StandardPreparePhysics();
	}

	if (m_ContactFrame != cAtomPhysics::UniqueFrameID) {
		if (!m_InContact) {
			m_StateFrames++;
			return 0;
		}
		m_InContact = 0;
		m_StateFrames = 0;
		if (car) {
			car->m_ContactWheelBits &= ~m_WheelBit;
		}
	}
	else {
		if (m_InContact) {
			m_StateFrames++;
		}
		else {
			m_InContact = 1;
			m_StateFrames = 0;
			if (car) {
				car->m_ContactWheelBits |= m_WheelBit;
			}
		}
		m_Ends[0].CacheWorldRelPos();
		m_Ends[1].CacheWorldRelPos();
	}
	return 0;
}

// FUNCTION: LEGORACERS2 0x4ccc40
int cWheel::UpdatePhysics()
{
	if (!pParent) {
		return StandardUpdatePhysics();
	}

	cCar* car = GetpCar();
	if (car->m_KillMotionTime > 0.0f) {
		ZeroKineticEnergy();
	}

	if (!(car->m_ContactWheelBits & m_WheelBit)) {
		MoveTheWheel(m_RestCompression, 0);
		m_pTouchedObject = 0;
		m_SlipSpeed = 0;
		if (car->DetachWheels()) {
			UnlinkFromParent(0);
		}
		return 1;
	}

	cMobilePhysics* body = (cMobilePhysics*) pParent->pPhysicsObject;
	Vector axis = m_SuspensionAxis;
	axis *= *body->GetMatrix();
	int other = 0;
	if (m_Ends[0].m_pBody == body) {
		other = 1;
	}
	m_pTouchedObject = m_Ends[other].m_pBody->pOwner;

	Vector groundPoint;
	m_Ends[other].GetWorldPos(groundPoint);

	Vector p = m_MountPos;
	p *= *body->GetMatrix();
	p += *body->GetPos();
	p -= groundPoint;

	float compression = axis.Dot(p);
	float limit = m_RestCompression + m_RestCompression;
	if (compression > limit) {
		compression = limit;
	}
	if (compression < 0.0f) {
		compression = 0.0f;
	}

	Vector groundVel;
	m_Ends[other].GetWorldVel(groundVel);
	Vector bodyVel;
	GetOffsetFromParentVelWS(m_MountPos, bodyVel);

	Vector n = bodyVel;
	n -= groundVel;
	float force = (compression - m_RestCompression) * m_SpringStiffness + n.Dot(axis) * m_Damping;
	if (force < 0.0f) {
		force = 0.0f;
	}
	else if (force > g_wheelMaxForce) {
		force = 20000.0f;
	}

	n.m_x = axis.m_x * force;
	n.m_y = axis.m_y * force;
	n.m_z = axis.m_z * force;
	if (n.Dot(m_ContactNormal) <= 0.0f) {
		n = Vector(0, 0, 0);
		force = 0.0f;
		compression = m_RestCompression;
	}

	float friction = m_Friction;
	Quaternion q;
	GetWheelDirection(q, 0);
	q *= *body->GetRot();
	Matrix m;
	m = q;

	Vector rel;
	GetWorldVelocityDiff(rel);
	rel *= -1.0f;

	Vector spinAxis;
	spinAxis.Cross(m_AxleAxis, m_SuspensionAxis);
	spinAxis *= m;
	m_RollingVelocity = spinAxis;
	m_RollingVelocity *= m_SpinSpeed * m_Radius;
	rel += m_RollingVelocity;

	float normalPart = -rel.Dot(m_ContactNormal);
	rel.m_x = normalPart * m_ContactNormal.m_x + rel.m_x;
	rel.m_y = normalPart * m_ContactNormal.m_y + rel.m_y;
	rel.m_z = normalPart * m_ContactNormal.m_z + rel.m_z;

	float slip = rel.GetLength();
	m_SlipSpeed = slip;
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
		torque = -(spinAxis.Dot(sideForce) * m_Radius);
	}

	Vector local = m_Ends[1 - other].m_Local;
	local.m_y = local.m_y * m_ContactHeightScale;
	m_Ends[1 - other].m_Local = local;
	cMaterialPoint* own = &m_Ends[1 - other];
	own->CacheWorldRelPos();

	other = m_StateFrames;		// one variable with the end index
	if (m_pPartner && m_pPartner->m_InContact) {
		other = (m_pPartner->m_StateFrames + other) >> 1;
	}
	limit = (float) other * 0.1f;		// and again
	if (limit > 1.0f) {
		limit = 1.0f;
	}
	sideForce.m_x = sideForce.m_x * limit;
	sideForce.m_y = sideForce.m_y * limit;
	sideForce.m_z = limit * sideForce.m_z;

	if (m_InContact) {
		m_Force = n;
		m_Force += sideForce;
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
		angle = car->GetSteerAngle(m_SteerFactor);
	}

	if (p_relative) {
		if (m_WheelBit & (tWheelBitFront0 | tWheelBitRear0)) {
			angle = angle + g_pi;
		}
		angle = angle * 0.5f;
		Vector axis;
		axis.m_x = 0.0f;
		axis.m_y = sinf(angle);
		axis.m_z = 0.0f;
		Quaternion q;
		q.V = axis;
		q.R = cosf(angle);
		p_out = q;
		return;
	}

	angle = angle * 0.5f;
	float s = sinf(angle);
	Matrix* m = car->GetMatrix();
	Vector axis;
	axis.Set(m->m[0][1], m->m[1][1], m->m[2][1]);
	axis *= s;
	Quaternion q;
	q.V = axis;
	q.R = cosf(angle);
	p_out = q;
}


// FUNCTION: LEGORACERS2 0x4cd3e0
void cWheel::MoveTheWheel(float p_compression, float p_torque)
{
	float base = 0.0f;
	float drive = 0.0f;
	cCar* car = GetpCar();
	if (car) {
		base = car->GetBrakeTorqueMagnitude(m_BrakeFactor);
	}

	float target = base + AbsBits(m_SpinSpeed) + 100.0f;
	float speed = m_SpinSpeed;
	if (speed < 0.0f) {
		target = -target;
	}
	float error = p_torque - target;

	if (car) {
		drive = -car->GetEngineTorque(m_DriveFactor, speed);
	}

	float slip = cMobilePhysics::DeltaTime * m_InverseSpinInertia * drive + m_SpinSpeed;
	m_SpinSpeed = slip;
	float next = cMobilePhysics::DeltaTime * m_InverseSpinInertia * error + slip;
	if (slip >= 0.001f && next < 0.001f) {
		next = -0.001f;
	}
	if (slip <= -0.001f && next > -0.001f) {
		next = 0.001f;
	}
	m_SpinSpeed = next;

	m_RollAngle = next * cMobilePhysics::DeltaTime + m_RollAngle;
	if (m_RollAngle > g_pi + g_pi) {
		m_RollAngle = m_RollAngle - (g_pi + g_pi);
	}
	if (m_RollAngle < 0.0f) {
		m_RollAngle = g_pi + g_pi + m_RollAngle;
	}

	float angle = m_RollAngle;
	if (m_WheelBit & (tWheelBitFront0 | tWheelBitRear0)) {
		angle = (g_pi + g_pi) - m_RollAngle;
	}

	m_SmoothedCompression = (p_compression - m_SmoothedCompression) * 0.125f + m_SmoothedCompression;
	float offset = -(m_SmoothedCompression - m_Radius);
	Vector v = m_SuspensionAxis;
	v *= offset;
	v += m_MountPos;
	OffsetPos = v;

	// Rolling rotation about the wheel's local x axis (the axle): (sin, 0, 0, cos).
	v.Set(sinf(angle * 0.5f), 0.0f, 0.0f);
	Quaternion spinQuat;
	spinQuat.V = v;
	spinQuat.R = cosf(angle * 0.5f);

	Quaternion q;
	GetWheelDirection(q, 1);
	q *= spinQuat;
	OffsetOri = q;
}

// FUNCTION: LEGORACERS2 0x4cd6a0
void cWheel::ZeroKineticEnergy()
{
	Vector zero;
	zero.m_x = 0;
	zero.m_y = 0;
	zero.m_z = 0;
	w = zero;
	Vel = zero;
	L = zero;
	P = zero;
	m_SpinSpeed = 0;
}

// GLOBAL: LEGORACERS2 0x67b690
cRegisterWheel gRegisterWheel = cRegisterWheel("cWheel");

// GLOBAL: LEGORACERS2 0x54aa94
cObjectFactory* pRegisterWheel = &gRegisterWheel;
