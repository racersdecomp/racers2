#include "speedconv.h"
#include "maths.h"
#include "app.h"
#include "mobilebody.h"
#include "surfacemanager.h"
#include "worldproperties.h"
#include "objectfactory.h"

#include <math.h>

// Function statics of these types have an (empty) destructor in the original: guard bit plus an
// atexit stub.
class cVec3Static : public Vector {
public:
	~cVec3Static() {}
};
class cMatrix33Static : public Matrix {
public:
	~cMatrix33Static() {}
};
class cQuatStatic : public Quaternion {
public:
	~cQuatStatic() {}
};

// Unit 0x4a5e60 - 0x4a7230: the rigid body class cMobilePhysics, the physics constants it uses
// and a few cUnk0x54 functions that work on it. cWorldProperties (0x4a7190, which sets the
// gravity) is in worldproperties.cpp.
//
// Compiler-generated: the thunk 0x4a5e60 / initialiser 0x4a5e70 (DOUBLE_PI, 0x579120, from
// maths.h) and a thunk + initialiser pair for each dynamically initialised global below
// (0x4a5e80 - 0x4a6000, 0x4a6040 / 0x4a6050); not annotated.

// This unit's own constants (.rdata, right after its copy of pi at 0x535370).
// Names and order: the PS2 build's dead-data list for Rigid Physics.cpp (cMobilePhysics statics).
// The two group-value ints are never read (uses folded); the derived values are dynamically initialised.
// GLOBAL: LEGORACERS2 0x53537c
const float cMobilePhysics::MaxPhysicsSpeed = 331.0f;
// GLOBAL: LEGORACERS2 0x535380
const float cMobilePhysics::DefaultAccelDueToGravity = -9.81f;
// GLOBAL: LEGORACERS2 0x535384
const float cMobilePhysics::m_SleepingMinVelSq = 0.2f;
// GLOBAL: LEGORACERS2 0x535388
const float cMobilePhysics::m_DampingMinwSq = 50.0f;
// GLOBAL: LEGORACERS2 0x53538c
const float cMobilePhysics::m_SleepingMinwSq = 5.0f;
// GLOBAL: LEGORACERS2 0x535390
const int cMobilePhysics::MobilePhysicsGroupValueMin = 100;
// GLOBAL: LEGORACERS2 0x535394
const int cMobilePhysics::MobilePhysicsGroupValueMax = 499;
// GLOBAL: LEGORACERS2 0x5353e8
const float g_unk0x5353e8 = 999999.875f; // masses above this are fixed

// GLOBAL: LEGORACERS2 0x549bb0
int cMobilePhysics::MobilePhysicsGroupValue = cMobilePhysics::MobilePhysicsGroupValueMin; // body group counter
// GLOBAL: LEGORACERS2 0x549bb4
int cMobilePhysics::NextMobileGroup = 1; // body serial number
// PS2 cAtomPhysics::UniqueFrameID (Rigid Physics.cpp .data; PC: between 0x549bb4 and 0x549bc0, gtu1)
// GLOBAL: LEGORACERS2 0x549bb8
unsigned int cUnk0x54::UniqueFrameID = 0x40000000; // frame counter

// GLOBAL: LEGORACERS2 0x579140
unsigned int cUnk0x54::PhysicsFPS = cApplication::GetApp()->GetPhysicsFPS();
// GLOBAL: LEGORACERS2 0x5790d0
float cUnk0x54::PhysicsDeltaTime = 1.0f / (float) (int) cUnk0x54::PhysicsFPS; // frame time
// GLOBAL: LEGORACERS2 0x579114
float cUnk0x54::PhysicsDeltaMS = 1000.0f / (float) (int) cUnk0x54::PhysicsFPS;
// GLOBAL: LEGORACERS2 0x579128
float cUnk0x54::Physics30FPSRatio = 30.0f / (float) (int) cUnk0x54::PhysicsFPS;
// GLOBAL: LEGORACERS2 0x5790d8
float cMobilePhysics::MaxPhysicsAngSpeed = g_pi * 20.0f;
// GLOBAL: LEGORACERS2 0x579124
float cMobilePhysics::MaxPhysicsAngSpeedSq = cMobilePhysics::MaxPhysicsAngSpeed * cMobilePhysics::MaxPhysicsAngSpeed;
// GLOBAL: LEGORACERS2 0x5790dc
float cMobilePhysics::MaxPhysicsSpeedSq = cMobilePhysics::MaxPhysicsSpeed * cMobilePhysics::MaxPhysicsSpeed;
// GLOBAL: LEGORACERS2 0x5790cc
float cMobilePhysics::AccelDueToGravity = cMobilePhysics::DefaultAccelDueToGravity; // gravity
// GLOBAL: LEGORACERS2 0x579118
float cMobilePhysics::PhysicsDampingConst = cMobilePhysics::AccelDueToGravity / cMobilePhysics::MaxPhysicsSpeed; // gravity / 331

// FUNCTION: LEGORACERS2 0x4a6020
void cMobilePhysics::ChangeGravity(float p_gravity)
{
	AccelDueToGravity = p_gravity;
	PhysicsDampingConst = p_gravity / MaxPhysicsSpeed;
}

// GLOBAL: LEGORACERS2 0x5790d4
float cMobilePhysics::DeltaTime = 1.0f / (float) (int) cUnk0x54::PhysicsFPS; // frame time step

// FUNCTION: LEGORACERS2 0x4a6070
cMobilePhysics::cMobilePhysics(cObject* p_owner, sInitMobilePhysics* p_desc) : cUnk0x54(p_owner, (sPlacementDesc*) p_desc)
{
	m_unk0xa0 = 0;
	m_unk0xa1 = 0;
	m_unk0x9c = NextMobileGroup;
	NextMobileGroup = NextMobileGroup + 1;
	m_unk0x120 = p_desc->m_mass;
	m_unk0x124 = 1.0f / m_unk0x120;
	m_unk0x114 = *(Vector*) &p_desc->m_unitInvIBody;
	m_unk0x114 *= m_unk0x124;
	m_unk0x78 = p_desc;
	InitMobilePhysics(p_owner);
}

// FUNCTION: LEGORACERS2 0x4a6190
void cMobilePhysics::ResetPhysicsValues()
{
	if (!cApplication::GetApp()->VTable0x14()) {
		MobilePhysicsGroupValue = MobilePhysicsGroupValueMin;
	}
}

// FUNCTION: LEGORACERS2 0x4a61b0
void cMobilePhysics::BumpMobilePhysicsValue()
{
	MobilePhysicsGroupValue = MobilePhysicsGroupValue + 1;
	if (MobilePhysicsGroupValue > MobilePhysicsGroupValueMax) {
		MobilePhysicsGroupValue = MobilePhysicsGroupValueMin;
	}
}

// Constant temporaries with inline constructors (the original stores them to the stack and
// copies them; file-local).

// FUNCTION: LEGORACERS2 0x4a61d0
void cMobilePhysics::InitMobilePhysics(cObject* p_owner)
{
	Vector zero(0.0f, 0.0f, 0.0f);
	m_unk0x0c &= ~2;
	m_unk0xa8 = zero;
	m_unk0xb4 = zero;
	m_unk0xc0 = zero;
	m_unk0xcc = zero;
	m_unk0xfc = zero;
	m_unk0x108 = zero;
	StoreCurrentInvI();
	UpdateVelAndw();
	m_unk0x7c = Vector(0.0f, 0.0f, 0.0f);
	m_unk0x88 = Quaternion(Vector(0.0f, 0.0f, 0.0f), 1.0f);
	m_unk0x9c = MobilePhysicsGroupValue;
	m_unk0x98 = MobilePhysicsGroupValue;
	m_unk0xa4 = 0;
	BumpMobilePhysicsValue();
	if (m_unk0x78) {
		if (m_unk0x78->m_mass > g_unk0x5353e8) {
			int fixed = 1;
			if (!IsMobile(0)) {
				fixed = 0;
			}
			m_unk0x0cBits.m_bit0 = fixed;
		}
		m_pos = m_unk0x78->m_placement.m_pos;
		m_rot = m_unk0x78->m_placement.m_rot;
		m_matrix.FUN_004a4d30(&m_rot);
		m_unk0xa0 = 0;
		StoreCurrentInvI();
	}
}

// FUNCTION: LEGORACERS2 0x4a63b0
void cUnk0x54::SetPos(const Vector* p_pos)
{
	m_pos = *p_pos;
	if (m_owner->m_unk0x48) {
		m_owner->StoreSubFrameState(m_pos, m_rot);
	}
}

// FUNCTION: LEGORACERS2 0x4a63f0
void cUnk0x54::SetRot(const Quaternion* p_rot)
{
	m_rot = *p_rot;
	m_matrix.FUN_004a4d30(&m_rot);
	if (m_owner->m_unk0x48) {
		m_owner->StoreSubFrameState(m_pos, m_rot);
	}
}

// FUNCTION: LEGORACERS2 0x4a6440
sSurface* cUnk0x54::GetSurfaceProps()
{
	cSurfaceManagerBase* manager = cSurfaceManagerBase::pSurfaceManager;
	return manager->GetpSurface(m_unk0x58);
}

// FUNCTION: LEGORACERS2 0x4a6460
void cUnk0x54::GetSurfacePropsAtPos(sSurface& p_out, const Vector& p_pos, float p_radius)
{
	p_out = *GetSurfaceProps();
}

// FUNCTION: LEGORACERS2 0x4a6480
void cMobilePhysics::StoreCurrentInvI()
{
	Matrix tmp;
	tmp.TransposedDiagMatMul(m_unk0x114, m_matrix);
	m_unk0xd8.GetMatMul(m_matrix, tmp);
}

// FUNCTION: LEGORACERS2 0x4a64c0
void cMobilePhysics::UpdateVelAndw()
{
	float invMass = m_unk0x124;
	Vector& ang = m_unk0xb4;
	Vector& angVel = m_unk0xcc;
	m_unk0xc0.m_x = invMass * m_unk0xa8.m_x;
	m_unk0xc0.m_y = invMass * m_unk0xa8.m_y;
	m_unk0xc0.m_z = invMass * m_unk0xa8.m_z;
	angVel = ang;
	angVel.FUN_004a4e00(m_unk0xd8);

	float speed = m_unk0xc0.m_z * m_unk0xc0.m_z + m_unk0xc0.m_y * m_unk0xc0.m_y + m_unk0xc0.m_x * m_unk0xc0.m_x;
	if (speed > MaxPhysicsSpeedSq) {
		float scale = sqrtf(MaxPhysicsSpeedSq / speed);
		m_unk0xa8.m_x = scale * m_unk0xa8.m_x;
		m_unk0xa8.m_y = scale * m_unk0xa8.m_y;
		m_unk0xa8.m_z = scale * m_unk0xa8.m_z;
		m_unk0xc0.m_x = scale * m_unk0xc0.m_x;
		m_unk0xc0.m_y = scale * m_unk0xc0.m_y;
		m_unk0xc0.m_z = scale * m_unk0xc0.m_z;
	}
	float spin = angVel.m_z * angVel.m_z + angVel.m_y * angVel.m_y + angVel.m_x * angVel.m_x;
	if (spin > MaxPhysicsAngSpeedSq) {
		float scale = sqrtf(MaxPhysicsAngSpeedSq / spin);
		ang.m_x = scale * ang.m_x;
		ang.m_y = scale * ang.m_y;
		ang.m_z = scale * ang.m_z;
		angVel.m_x = scale * angVel.m_x;
		angVel.m_y = scale * angVel.m_y;
		angVel.m_z = scale * angVel.m_z;
	}
}

// An attached body is moved by its parent: these do nothing (PS2 Rigid Physics.cpp names). Their
// `return 0` bodies fold with the shared 0x473140 in the original's link.
int cMobilePhysics::AttachedPreparePhysics()
{
	return 0;
}

int cMobilePhysics::AttachedUpdatePhysics()
{
	return 0;
}


// FUNCTION: LEGORACERS2 0x4a6620
int cMobilePhysics::StandardPreparePhysics()
{
	if (m_unk0xa4) {
		return AttachedPreparePhysics();
	}
	m_unk0x108.FUN_inline_SetScaled(m_unk0xb4, PhysicsDampingConst);
	m_unk0xfc.FUN_inline_SetScaled(m_unk0xa8, PhysicsDampingConst);
	m_unk0xfc.m_y = AccelDueToGravity * m_unk0x120 + m_unk0xfc.m_y;
	if (m_unk0x0c & 1) {
		m_unk0x108 = FUN_inline_Vec3(0.0f, 0.0f, 0.0f);
		m_unk0xfc = FUN_inline_Vec3(0.0f, 0.0f, 0.0f);
	}
	return 0;
}

// FUNCTION: LEGORACERS2 0x4a6710
void cMobilePhysics::FUN_004a6710()
{
	if ((m_unk0x0c & 2) && m_unk0xc0.GetLengthSquared() < 0.01f && m_unk0xcc.GetLengthSquared() < 0.5f) {
		sObjectFlags& flags = m_owner->m_flags;
		if ((flags.FUN_inline_Bits() & 2) != 2) {
			flags.FUN_inline_Or(2);
		}
	}
	m_unk0x0c &= ~2;
}


// A quaternion from its vector part and w, and its scaling (file-local inlines of 0x4a67b0).
static inline void FUN_inline_QuatScale(Quaternion& p_q, float p_s)
{
	p_q.m_x *= p_s;
	p_q.m_y *= p_s;
	p_q.m_z *= p_s;
	p_q.m_w *= p_s;
}

// FUNCTION: LEGORACERS2 0x4a67b0
int cMobilePhysics::StandardUpdatePhysics()
{
	if (m_unk0xa4) {
		return AttachedUpdatePhysics();
	}
	FUN_004a6710();
	sObjectFlags& ownerFlags = m_owner->m_flags;
	if (((ownerFlags.FUN_inline_Bits() >> 3) & 2) | (ownerFlags.FUN_inline_Bits() & 2)) {
		return 0;
	}
	if (m_unk0x0c & 1) {
		return 0;
	}

	// Semi-implicit Euler step: position, momenta, then the rotation quaternion.
	m_pos.AddScaled(m_unk0xc0, DeltaTime);
	m_unk0xa8.AddScaled(m_unk0xfc, DeltaTime);
	m_unk0xb4.AddScaled(m_unk0x108, DeltaTime);

	Quaternion spinQuat(m_unk0xcc, 0.0f);
	spinQuat.FUN_004a5500(m_rot);
	float half = DeltaTime * 0.5f;
	FUN_inline_QuatScale(spinQuat, half);

	float halfSq = DeltaTime * DeltaTime * 0.5f;
	m_pos.AddScaled(m_unk0xfc, halfSq * m_unk0x124);

	Vector torque = m_unk0x108;
	torque.FUN_004a4e00(m_unk0xd8);
	Quaternion torqueQuat(torque, 0.0f);
	torqueQuat.FUN_004a5500(m_rot);
	halfSq = halfSq * 0.5f;
	FUN_inline_QuatScale(torqueQuat, halfSq);

	m_rot.FUN_inline_Add(torqueQuat);
	m_rot.FUN_inline_Add(spinQuat);
	m_rot.Normalise();
	m_matrix.FUN_004a4d30(&m_rot);
	StoreCurrentInvI();
	UpdateVelAndw();
	return 1;
}

// The cUnk0x54 functions below are called on bodies of this class (cUnk0x54 is the view of a
// body that the object code and the constraint code use).

// FUNCTION: LEGORACERS2 0x4a6a60
void cUnk0x54::TryToSleep()
{
	cMobilePhysics* self = (cMobilePhysics*) this;
	if (self->Body0x08()) {
		if (self->m_unk0xc0.GetLengthSquared() <= cMobilePhysics::m_SleepingMinVelSq) {
			float spin = self->m_unk0xcc.GetLengthSquared();
			if (spin < cMobilePhysics::m_SleepingMinwSq) {
				self->m_unk0x0c |= 2;
				return;
			}
			if (spin < cMobilePhysics::m_DampingMinwSq) {
				self->m_unk0xb4 *= 0.7f;
				self->m_unk0xcc *= 0.5f;
				Vector zero = FUN_inline_Vec3(0.0f, 0.0f, 0.0f);
				self->m_unk0x108 = zero;
			}
		}
	}
	self->m_unk0x0c &= ~2;
}

// FUNCTION: LEGORACERS2 0x4a6bb0
void cUnk0x54::LinkToParentPhysics(cUnk0x54* p_other, int p_flag)
{
	cMobilePhysics* self = (cMobilePhysics*) this;
	if (p_flag == 0) {
		self->m_unk0x7c = *self->GetPos();
		self->m_unk0x88 = *self->GetRot();
		self->m_unk0x98 = self->m_unk0x9c;
		int id = p_other->GetPhysicsGroup();
		self->m_unk0xa4 = (cMobilePhysics*) p_other;
		self->m_unk0x9c = id;
		return;
	}
	self->m_unk0xa4 = (cMobilePhysics*) p_other;
}

// FUNCTION: LEGORACERS2 0x4a6c30
void cUnk0x54::UnlinkFromParentPhysics(int p_flag)
{
	cMobilePhysics* self = (cMobilePhysics*) this;
	if (p_flag == 0) {
		self->m_pos = *self->GetPos();
		self->m_rot = *self->GetRot();
		self->m_matrix.FUN_004a4d30(&self->m_rot);
		Vector zero(0.0f, 0.0f, 0.0f);
		self->m_unk0x108 = zero;
		self->m_unk0xfc = zero;
		self->m_unk0x9c = self->m_unk0x98;

		Vector velocity;
		self->GetOffsetFromParentVelWS(&self->m_unk0x7c, &velocity);
		float scale = self->m_unk0x120;
		self->m_unk0xa8.FUN_inline_SetScaled(velocity, scale);
		self->m_unk0xb4 = Vector(0.0f, 0.0f, 0.0f);
		self->StoreCurrentInvI();

		cMobilePhysics* source = (cMobilePhysics*) self->GetpParentPhysics();
		if (!source->IsMobile(0)) {
			self->m_unk0xcc = Vector(0.0f, 0.0f, 0.0f);
		}
		else {
			self->m_unk0xcc = source->m_unk0xcc;
		}
		Matrix inverse;
		inverse.Invert(self->m_unk0xd8);
		self->m_unk0xb4 = self->m_unk0xcc;
		self->m_unk0xb4.FUN_004a4e00(inverse);
		self->UpdateVelAndw();
	}

	self->m_unk0xa4 = 0;
}

// FUNCTION: LEGORACERS2 0x4a6e00
Vector* cMobilePhysics::GetAttachedPos()
{
	// Statics with a (trivial) destructor: guard bit + atexit stub (0x4a6eb0).
	Vector rel = m_unk0x7c;
	rel.FUN_004a4e00(*m_unk0xa4->GetMatrix());
	Vector* parentPos = m_unk0xa4->GetPos();
	rel.m_x = rel.m_x + parentPos->m_x;
	rel.m_y = rel.m_y + parentPos->m_y;
	rel.m_z = rel.m_z + parentPos->m_z;
	static cVec3Static ReturnPos; // original: name from the PS2 build (ReturnPos$, Rigid Physics.cpp)
	(Vector&) ReturnPos = rel;
	return &ReturnPos;
}

// FUNCTION: LEGORACERS2 0x4a6ec0
void cUnk0x54::GetRelativeAttachedPos(Vector* p_out)
{
	cMobilePhysics* self = (cMobilePhysics*) this;
	*p_out = self->m_unk0x7c;
	p_out->FUN_004a4e00(*self->m_unk0xa4->GetMatrix());
}

// FUNCTION: LEGORACERS2 0x4a6f00
void cMobilePhysics::GetOffsetFromParentVelWS(const Vector* p_rel, Vector* p_out)
{
	Vector r;
	if (!m_unk0xa4->IsMobile(0)) {
		r.m_x = 0.0f;
		r.m_y = 0.0f;
		r.m_z = 0.0f;
		*p_out = r;
		return;
	}
	cMobilePhysics* parent = m_unk0xa4;
	r = *p_rel;
	r.FUN_004a4e00(*parent->GetMatrix());
	// p_out = parent velocity + parent angular velocity x r
	float x = r.m_z * parent->m_unk0xcc.m_y - r.m_y * parent->m_unk0xcc.m_z;
	float y = r.m_x * parent->m_unk0xcc.m_z - r.m_z * parent->m_unk0xcc.m_x;
	p_out->m_z = r.m_y * parent->m_unk0xcc.m_x - r.m_x * parent->m_unk0xcc.m_y;
	p_out->m_x = x;
	p_out->m_y = y;
	p_out->m_x = p_out->m_x + parent->m_unk0xc0.m_x;
	p_out->m_y = p_out->m_y + parent->m_unk0xc0.m_y;
	p_out->m_z = parent->m_unk0xc0.m_z + p_out->m_z;
}

// FUNCTION: LEGORACERS2 0x4a6ff0
Matrix* cMobilePhysics::GetAttachedMat()
{
	static cMatrix33Static Temp; // original: PS2 name Temp; atexit stub 0x4a7030
	Temp.FUN_004a4d30(GetAttachedQ());
	return &Temp;
}

// FUNCTION: LEGORACERS2 0x4a7040
Quaternion* cMobilePhysics::GetAttachedQ()
{
	static cQuatStatic Temp; // original: PS2 name Temp; atexit stub 0x4a70b0
	*(Quaternion*) &Temp = *m_unk0xa4->GetRot();
	Temp.FUN_004a5500(m_unk0x88);
	return &Temp;
}

// FUNCTION: LEGORACERS2 0x4a70c0
void cMobilePhysics::SetAttachedPos(const Vector* p_pos)
{
	Vector* pos = &m_unk0x7c;
	*pos = *p_pos;
	*pos -= *m_unk0xa4->GetPos();
	Matrix parentMatrix;
	parentMatrix.FUN_004a4d30(m_unk0xa4->GetRot());
	pos->TransposedMatMul(parentMatrix);
}

// Conjugate of p_in written to p_out, returning p_out. 0x4a7130 passes the same quaternion as both: the two
// references are not known to be one object, so the copy of w onto itself stays in the code as in the original.
static inline Quaternion& FUN_inline_Conjugate(Quaternion& p_out, const Quaternion& p_in)
{
	p_out.m_x = -p_in.m_x;
	p_out.m_y = -p_in.m_y;
	p_out.m_z = -p_in.m_z;
	p_out.m_w = p_in.m_w;
	return p_out;
}

// FUNCTION: LEGORACERS2 0x4a7130
void cMobilePhysics::SetAttachedQ(const Quaternion* p_rot)
{
	m_unk0x88 = *m_unk0xa4->GetRot();
	FUN_inline_Conjugate(m_unk0x88, m_unk0x88).FUN_004a5500(*p_rot);
}

// cWorldProperties and its factory (formerly worldproperties.cpp): the original keeps them at the end of this unit
// (0x4a7190..0x4a7200, .data 0x549bc0 after this unit's 0x549bb4; PS2 Rigid Physics).
// FUNCTION: LEGORACERS2 0x4a7190
cWorldProperties::cWorldProperties(sObjectDesc* p_desc) : cObject(9, p_desc, 0)
{
	cMobilePhysics::ChangeGravity(((sWorldPropertiesDesc*) p_desc)->m_gravity);
}

// Factory registered under the class name; its vtable is at 0x53543c.
// VTABLE: LEGORACERS2 0x53543c
class cRegisterWorldProperties : public cObjectFactory {
public:
	cRegisterWorldProperties() : cObjectFactory("cWorldProperties") {}

	// FUNCTION: LEGORACERS2 0x4a7200
	cObject* MakeGameObj(int p_unused, sObjectDesc* p_desc) { return new cWorldProperties(p_desc); }
};

// Built by compiler-generated static initialisers at 0x4a71d0 / 0x4a71e0.
// GLOBAL: LEGORACERS2 0x579148
cRegisterWorldProperties g_worldPropertiesFactory;

// GLOBAL: LEGORACERS2 0x549bc0
cObjectFactory* g_unk0x549bc0 = &g_worldPropertiesFactory;

