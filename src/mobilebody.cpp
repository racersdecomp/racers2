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
// and a few cAtomPhysics functions that work on it. cWorldProperties (0x4a7190, which sets the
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
unsigned int cAtomPhysics::UniqueFrameID = 0x40000000; // frame counter

// GLOBAL: LEGORACERS2 0x579140
unsigned int cAtomPhysics::PhysicsFPS = cApplication::GetApp()->GetPhysicsFPS();
// GLOBAL: LEGORACERS2 0x5790d0
float cAtomPhysics::PhysicsDeltaTime = 1.0f / (float) (int) cAtomPhysics::PhysicsFPS; // frame time
// GLOBAL: LEGORACERS2 0x579114
float cAtomPhysics::PhysicsDeltaMS = 1000.0f / (float) (int) cAtomPhysics::PhysicsFPS;
// GLOBAL: LEGORACERS2 0x579128
float cAtomPhysics::Physics30FPSRatio = 30.0f / (float) (int) cAtomPhysics::PhysicsFPS;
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
float cMobilePhysics::DeltaTime = 1.0f / (float) (int) cAtomPhysics::PhysicsFPS; // frame time step

// FUNCTION: LEGORACERS2 0x4a6070
cMobilePhysics::cMobilePhysics(cObject* p_owner, const sInitMobilePhysics* p_desc) : cAtomPhysics(p_owner, (sPlacementDesc*) p_desc)
{
	m_delayedWakeup = 0;
	m_delayedSleep = 0;
	m_physicsGroup = NextMobileGroup;
	NextMobileGroup = NextMobileGroup + 1;
	m_mass = p_desc->m_mass;
	m_invMass = 1.0f / m_mass;
	m_invIBody = *(Vector*) &p_desc->m_unitInvIBody;
	m_invIBody *= m_invMass;
	m_pInitDataStore = (sInitMobilePhysics*) p_desc;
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
	m_p = zero;
	m_l = zero;
	m_vel = zero;
	m_w = zero;
	m_f = zero;
	m_t = zero;
	StoreCurrentInvI();
	UpdateVelAndw();
	m_offsetPos = Vector(0.0f, 0.0f, 0.0f);
	m_offsetOri = Quaternion(Vector(0.0f, 0.0f, 0.0f), 1.0f);
	m_physicsGroup = MobilePhysicsGroupValue;
	m_oldPhysicsGroup = MobilePhysicsGroupValue;
	m_pParentPhys = 0;
	BumpMobilePhysicsValue();
	if (m_pInitDataStore) {
		if (m_pInitDataStore->m_mass > g_unk0x5353e8) {
			int fixed = 1;
			if (!IsMobile(0)) {
				fixed = 0;
			}
			m_unk0x0cBits.m_bit0 = fixed;
		}
		m_pos = m_pInitDataStore->m_placement.m_pos;
		m_rot = m_pInitDataStore->m_placement.m_rot;
		m_matrix.FUN_004a4d30(&m_rot);
		m_delayedWakeup = 0;
		StoreCurrentInvI();
	}
}

// FUNCTION: LEGORACERS2 0x4a63b0
void cAtomPhysics::SetPos(const Vector* p_pos)
{
	m_pos = *p_pos;
	if (m_owner->m_pRenderObject) {
		m_owner->StoreSubFrameState(m_pos, m_rot);
	}
}

// FUNCTION: LEGORACERS2 0x4a63f0
void cAtomPhysics::SetRot(const Quaternion* p_rot)
{
	m_rot = *p_rot;
	m_matrix.FUN_004a4d30(&m_rot);
	if (m_owner->m_pRenderObject) {
		m_owner->StoreSubFrameState(m_pos, m_rot);
	}
}

// FUNCTION: LEGORACERS2 0x4a6440
sSurface* cAtomPhysics::GetSurfaceProps()
{
	cSurfaceManagerBase* manager = cSurfaceManagerBase::pSurfaceManager;
	return manager->GetpSurface(m_surfaceIndex);
}

// FUNCTION: LEGORACERS2 0x4a6460
void cAtomPhysics::GetSurfacePropsAtPos(sSurface& p_out, const Vector& p_pos, float p_radius)
{
	p_out = *GetSurfaceProps();
}

// FUNCTION: LEGORACERS2 0x4a6480
void cMobilePhysics::StoreCurrentInvI()
{
	Matrix tmp;
	tmp.TransposedDiagMatMul(m_invIBody, m_matrix);
	m_invI.GetMatMul(m_matrix, tmp);
}

// FUNCTION: LEGORACERS2 0x4a64c0
void cMobilePhysics::UpdateVelAndw()
{
	float invMass = m_invMass;
	Vector& ang = m_l; // UNSURE-REF: reference local reproduces original order; author intent unverified
	Vector& angVel = m_w; // UNSURE-REF: reference local reproduces original order; author intent unverified
	m_vel.m_x = invMass * m_p.m_x;
	m_vel.m_y = invMass * m_p.m_y;
	m_vel.m_z = invMass * m_p.m_z;
	angVel = ang;
	angVel.FUN_004a4e00(m_invI);

	float speed = m_vel.m_z * m_vel.m_z + m_vel.m_y * m_vel.m_y + m_vel.m_x * m_vel.m_x;
	if (speed > MaxPhysicsSpeedSq) {
		float scale = sqrtf(MaxPhysicsSpeedSq / speed);
		m_p.m_x = scale * m_p.m_x;
		m_p.m_y = scale * m_p.m_y;
		m_p.m_z = scale * m_p.m_z;
		m_vel.m_x = scale * m_vel.m_x;
		m_vel.m_y = scale * m_vel.m_y;
		m_vel.m_z = scale * m_vel.m_z;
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
	if (m_pParentPhys) {
		return AttachedPreparePhysics();
	}
	m_t.FUN_inline_SetScaled(m_l, PhysicsDampingConst);
	m_f.FUN_inline_SetScaled(m_p, PhysicsDampingConst);
	m_f.m_y = AccelDueToGravity * m_mass + m_f.m_y;
	if (m_unk0x0c & 1) {
		m_t = FUN_inline_Vec3(0.0f, 0.0f, 0.0f);
		m_f = FUN_inline_Vec3(0.0f, 0.0f, 0.0f);
	}
	return 0;
}

// FUNCTION: LEGORACERS2 0x4a6710
void cMobilePhysics::FUN_004a6710()
{
	if ((m_unk0x0c & 2) && m_vel.GetLengthSquared() < 0.01f && m_w.GetLengthSquared() < 0.5f) {
		sObjectFlags& flags = m_owner->m_flags; // UNSURE-REF: reference local reproduces original order; author intent unverified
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
	if (m_pParentPhys) {
		return AttachedUpdatePhysics();
	}
	FUN_004a6710();
	sObjectFlags& ownerFlags = m_owner->m_flags; // UNSURE-REF: reference local reproduces original order; author intent unverified
	if (((ownerFlags.FUN_inline_Bits() >> 3) & 2) | (ownerFlags.FUN_inline_Bits() & 2)) {
		return 0;
	}
	if (m_unk0x0c & 1) {
		return 0;
	}

	// Semi-implicit Euler step: position, momenta, then the rotation quaternion.
	m_pos.AddScaled(m_vel, DeltaTime);
	m_p.AddScaled(m_f, DeltaTime);
	m_l.AddScaled(m_t, DeltaTime);

	Quaternion spinQuat(m_w, 0.0f);
	spinQuat.FUN_004a5500(m_rot);
	float half = DeltaTime * 0.5f;
	FUN_inline_QuatScale(spinQuat, half);

	float halfSq = DeltaTime * DeltaTime * 0.5f;
	m_pos.AddScaled(m_f, halfSq * m_invMass);

	Vector torque = m_t;
	torque.FUN_004a4e00(m_invI);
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

// The cAtomPhysics functions below are called on bodies of this class (cAtomPhysics is the view of a
// body that the object code and the constraint code use).

// FUNCTION: LEGORACERS2 0x4a6a60
void cAtomPhysics::TryToSleep()
{
	cMobilePhysics* self = (cMobilePhysics*) this;
	if (self->CanBePutToSleep()) {
		if (self->m_vel.GetLengthSquared() <= cMobilePhysics::m_SleepingMinVelSq) {
			float spin = self->m_w.GetLengthSquared();
			if (spin < cMobilePhysics::m_SleepingMinwSq) {
				self->m_unk0x0c |= 2;
				return;
			}
			if (spin < cMobilePhysics::m_DampingMinwSq) {
				self->m_l *= 0.7f;
				self->m_w *= 0.5f;
				Vector zero = FUN_inline_Vec3(0.0f, 0.0f, 0.0f);
				self->m_t = zero;
			}
		}
	}
	self->m_unk0x0c &= ~2;
}

// FUNCTION: LEGORACERS2 0x4a6bb0
void cAtomPhysics::LinkToParentPhysics(cAtomPhysics* p_other, int p_flag)
{
	cMobilePhysics* self = (cMobilePhysics*) this;
	if (p_flag == 0) {
		self->m_offsetPos = *self->GetPos();
		self->m_offsetOri = *self->GetRot();
		self->m_oldPhysicsGroup = self->m_physicsGroup;
		int id = p_other->GetPhysicsGroup();
		self->m_pParentPhys = p_other;
		self->m_physicsGroup = id;
		return;
	}
	self->m_pParentPhys = p_other;
}

// FUNCTION: LEGORACERS2 0x4a6c30
void cAtomPhysics::UnlinkFromParentPhysics(int p_flag)
{
	cMobilePhysics* self = (cMobilePhysics*) this;
	if (p_flag == 0) {
		self->m_pos = *self->GetPos();
		self->m_rot = *self->GetRot();
		self->m_matrix.FUN_004a4d30(&self->m_rot);
		Vector zero(0.0f, 0.0f, 0.0f);
		self->m_t = zero;
		self->m_f = zero;
		self->m_physicsGroup = self->m_oldPhysicsGroup;

		Vector velocity;
		self->GetOffsetFromParentVelWS(&self->m_offsetPos, &velocity);
		float scale = self->m_mass;
		self->m_p.FUN_inline_SetScaled(velocity, scale);
		self->m_l = Vector(0.0f, 0.0f, 0.0f);
		self->StoreCurrentInvI();

		cMobilePhysics* source = (cMobilePhysics*) self->GetpParentPhysics();
		if (!source->IsMobile(0)) {
			self->m_w = Vector(0.0f, 0.0f, 0.0f);
		}
		else {
			self->m_w = source->m_w;
		}
		Matrix inverse;
		inverse.Invert(self->m_invI);
		self->m_l = self->m_w;
		self->m_l.FUN_004a4e00(inverse);
		self->UpdateVelAndw();
	}

	self->m_pParentPhys = 0;
}

// FUNCTION: LEGORACERS2 0x4a6e00
Vector* cMobilePhysics::GetAttachedPos() const
{
	// Statics with a (trivial) destructor: guard bit + atexit stub (0x4a6eb0).
	Vector rel = m_offsetPos;
	rel.FUN_004a4e00(*m_pParentPhys->GetMatrix());
	Vector* parentPos = m_pParentPhys->GetPos();
	rel.m_x = rel.m_x + parentPos->m_x;
	rel.m_y = rel.m_y + parentPos->m_y;
	rel.m_z = rel.m_z + parentPos->m_z;
	static cVec3Static ReturnPos; // original: name from the PS2 build (ReturnPos$, Rigid Physics.cpp)
	(Vector&) ReturnPos = rel;
	return &ReturnPos;
}

// FUNCTION: LEGORACERS2 0x4a6ec0
void cAtomPhysics::GetRelativeAttachedPos(Vector* p_out)
{
	cMobilePhysics* self = (cMobilePhysics*) this;
	*p_out = self->m_offsetPos;
	p_out->FUN_004a4e00(*self->m_pParentPhys->GetMatrix());
}

// FUNCTION: LEGORACERS2 0x4a6f00
void cMobilePhysics::GetOffsetFromParentVelWS(const Vector* p_rel, Vector* p_out)
{
	Vector r;
	if (!m_pParentPhys->IsMobile(0)) {
		r.m_x = 0.0f;
		r.m_y = 0.0f;
		r.m_z = 0.0f;
		*p_out = r;
		return;
	}
	cMobilePhysics* parent = (cMobilePhysics*) m_pParentPhys;
	r = *p_rel;
	r.FUN_004a4e00(*parent->GetMatrix());
	// p_out = parent velocity + parent angular velocity x r
	float x = r.m_z * parent->m_w.m_y - r.m_y * parent->m_w.m_z;
	float y = r.m_x * parent->m_w.m_z - r.m_z * parent->m_w.m_x;
	p_out->m_z = r.m_y * parent->m_w.m_x - r.m_x * parent->m_w.m_y;
	p_out->m_x = x;
	p_out->m_y = y;
	p_out->m_x = p_out->m_x + parent->m_vel.m_x;
	p_out->m_y = p_out->m_y + parent->m_vel.m_y;
	p_out->m_z = parent->m_vel.m_z + p_out->m_z;
}

// FUNCTION: LEGORACERS2 0x4a6ff0
Matrix* cMobilePhysics::GetAttachedMat() const
{
	static cMatrix33Static Temp; // original: PS2 name Temp; atexit stub 0x4a7030
	Temp.FUN_004a4d30(GetAttachedQ());
	return &Temp;
}

// FUNCTION: LEGORACERS2 0x4a7040
Quaternion* cMobilePhysics::GetAttachedQ() const
{
	static cQuatStatic Temp; // original: PS2 name Temp; atexit stub 0x4a70b0
	*(Quaternion*) &Temp = *m_pParentPhys->GetRot();
	Temp.FUN_004a5500(m_offsetOri);
	return &Temp;
}

// FUNCTION: LEGORACERS2 0x4a70c0
void cMobilePhysics::SetAttachedPos(const Vector* p_pos)
{
	Vector* pos = &m_offsetPos;
	*pos = *p_pos;
	*pos -= *m_pParentPhys->GetPos();
	Matrix parentMatrix;
	parentMatrix.FUN_004a4d30(m_pParentPhys->GetRot());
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
	m_offsetOri = *m_pParentPhys->GetRot();
	FUN_inline_Conjugate(m_offsetOri, m_offsetOri).FUN_004a5500(*p_rot);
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

