#include "speedconv.h"
#include "maths.h"
#include "app.h"
#include "mobilebody.h"
#include "surfacemanager.h"
#include "worldproperties.h"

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
// Names and order: the PS2 build's dead-data list for Rigid Physics.cpp, where they are cMobilePhysics statics
// (moving them into the class shifts the symbol numbering of every unit that includes mobilebody.h: G10).
// The two group-value ints are never read (uses folded); the derived values are dynamically initialised.
// GLOBAL: LEGORACERS2 0x53537c
const float MaxPhysicsSpeed = 331.0f;
// GLOBAL: LEGORACERS2 0x535380
const float DefaultAccelDueToGravity = -9.81f;
// GLOBAL: LEGORACERS2 0x535384
const float m_SleepingMinVelSq = 0.2f;
// GLOBAL: LEGORACERS2 0x535388
const float m_DampingMinwSq = 50.0f;
// GLOBAL: LEGORACERS2 0x53538c
const float m_SleepingMinwSq = 5.0f;
// GLOBAL: LEGORACERS2 0x535390
extern const int MobilePhysicsGroupValueMin = 100;
// GLOBAL: LEGORACERS2 0x535394
extern const int MobilePhysicsGroupValueMax = 499;
// GLOBAL: LEGORACERS2 0x5353e8
const float g_unk0x5353e8 = 999999.875f; // masses above this are fixed

// GLOBAL: LEGORACERS2 0x549bb0
int g_unk0x549bb0 = MobilePhysicsGroupValueMin; // body group counter
// GLOBAL: LEGORACERS2 0x549bb4
int g_unk0x549bb4 = 1; // body serial number

// GLOBAL: LEGORACERS2 0x579140
unsigned int g_unk0x579140 = GetApp()->GetPhysicsFPS();
// GLOBAL: LEGORACERS2 0x5790d0
float g_unk0x5790d0 = 1.0f / (float) (int) g_unk0x579140; // frame time
// GLOBAL: LEGORACERS2 0x579114
float g_unk0x579114 = 1000.0f / (float) (int) g_unk0x579140;
// GLOBAL: LEGORACERS2 0x579128
float g_unk0x579128 = 30.0f / (float) (int) g_unk0x579140;
// GLOBAL: LEGORACERS2 0x5790d8
float MaxPhysicsAngSpeed = g_pi * 20.0f;
// GLOBAL: LEGORACERS2 0x579124
float MaxPhysicsAngSpeedSq = MaxPhysicsAngSpeed * MaxPhysicsAngSpeed;
// GLOBAL: LEGORACERS2 0x5790dc
float MaxPhysicsSpeedSq = MaxPhysicsSpeed * MaxPhysicsSpeed;
// GLOBAL: LEGORACERS2 0x5790cc
float g_unk0x5790cc = DefaultAccelDueToGravity; // gravity
// GLOBAL: LEGORACERS2 0x579118
float g_unk0x579118 = g_unk0x5790cc / MaxPhysicsSpeed; // gravity / 331

// FUNCTION: LEGORACERS2 0x4a6020
void FUN_004a6020(float p_gravity)
{
	g_unk0x5790cc = p_gravity;
	g_unk0x579118 = p_gravity / MaxPhysicsSpeed;
}

// GLOBAL: LEGORACERS2 0x5790d4
float g_unk0x5790d4 = 1.0f / (float) (int) g_unk0x579140; // frame time step

// FUNCTION: LEGORACERS2 0x4a6070
cMobilePhysics::cMobilePhysics(cObject* p_owner, sUnk0x535398Desc* p_desc) : cUnk0x54(p_owner, (sPlacementDesc*) p_desc)
{
	m_unk0xa0 = 0;
	m_unk0xa1 = 0;
	m_unk0x9c = g_unk0x549bb4;
	g_unk0x549bb4 = g_unk0x549bb4 + 1;
	m_unk0x120 = p_desc->m_unk0x28;
	m_unk0x124 = 1.0f / m_unk0x120;
	m_unk0x114 = *(Vector*) &p_desc->m_unk0x2c;
	m_unk0x114 *= m_unk0x124;
	m_unk0x78 = p_desc;
	InitMobilePhysics(p_owner);
}

// FUNCTION: LEGORACERS2 0x4a6190
void ResetPhysicsValues()
{
	if (!GetApp()->VTable0x14()) {
		g_unk0x549bb0 = MobilePhysicsGroupValueMin;
	}
}

// FUNCTION: LEGORACERS2 0x4a61b0
void FUN_004a61b0()
{
	g_unk0x549bb0 = g_unk0x549bb0 + 1;
	if (g_unk0x549bb0 > 499) {
		g_unk0x549bb0 = MobilePhysicsGroupValueMin;
	}
}

// Constant temporaries with inline constructors (the original stores them to the stack and
// copies them; file-local).
struct sMbVec3 : public Vector {
	sMbVec3(float p_x, float p_y, float p_z)
	{
		m_x = p_x;
		m_y = p_y;
		m_z = p_z;
	}
};
struct sMbQuat : public Quaternion {
	sMbQuat(const Vector& p_v, float p_w)
	{
		*(Vector*) this = p_v;
		m_w = p_w;
	}
};

// FUNCTION: LEGORACERS2 0x4a61d0
void cMobilePhysics::InitMobilePhysics(cObject* p_owner)
{
	sMbVec3 zero(0.0f, 0.0f, 0.0f);
	m_unk0x0c &= ~2;
	m_unk0xa8 = zero;
	m_unk0xb4 = zero;
	m_unk0xc0 = zero;
	m_unk0xcc = zero;
	m_unk0xfc = zero;
	m_unk0x108 = zero;
	StoreCurrentInvI();
	UpdateVelAndw();
	m_unk0x7c = sMbVec3(0.0f, 0.0f, 0.0f);
	m_unk0x88 = sMbQuat(sMbVec3(0.0f, 0.0f, 0.0f), 1.0f);
	m_unk0x9c = g_unk0x549bb0;
	m_unk0x98 = g_unk0x549bb0;
	m_unk0xa4 = 0;
	FUN_004a61b0();
	if (m_unk0x78) {
		if (m_unk0x78->m_unk0x28 > g_unk0x5353e8) {
			int fixed = 1;
			if (!VTable0x00(0)) {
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
	cSurfaceManagerBase* manager = g_surfaceManager;
	return manager->GetpSurface(*(int*) &m_unk0x58);
}

// FUNCTION: LEGORACERS2 0x4a6460
void cUnk0x54::GetSurfacePropsAtPos(sSurface* p_out, int p_a, int p_b)
{
	*p_out = *GetSurfaceProps();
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
		float scale = (float) sqrt(MaxPhysicsSpeedSq / speed);
		m_unk0xa8.m_x = scale * m_unk0xa8.m_x;
		m_unk0xa8.m_y = scale * m_unk0xa8.m_y;
		m_unk0xa8.m_z = scale * m_unk0xa8.m_z;
		m_unk0xc0.m_x = scale * m_unk0xc0.m_x;
		m_unk0xc0.m_y = scale * m_unk0xc0.m_y;
		m_unk0xc0.m_z = scale * m_unk0xc0.m_z;
	}
	float spin = angVel.m_z * angVel.m_z + angVel.m_y * angVel.m_y + angVel.m_x * angVel.m_x;
	if (spin > MaxPhysicsAngSpeedSq) {
		float scale = (float) sqrt(MaxPhysicsAngSpeedSq / spin);
		ang.m_x = scale * ang.m_x;
		ang.m_y = scale * ang.m_y;
		ang.m_z = scale * ang.m_z;
		angVel.m_x = scale * angVel.m_x;
		angVel.m_y = scale * angVel.m_y;
		angVel.m_z = scale * angVel.m_z;
	}
}

// The `return 0` function the original calls when the body is disabled: 0x473140, one body shared
// (folded by the original's linker) with the joystick unit's effect lookup, declared here as that
// function so that both callers pair with the same original address.
struct DIEFFECT;
const DIEFFECT* FUN_00473140(int p_type, float p_a, float p_b, float p_c);

// d = v * s (file-local inline; the scale stays on the FPU stack).
static inline void FUN_inline_MbScaled(Vector& p_d, const Vector& p_v, float p_s)
{
	p_d.m_x = p_s * p_v.m_x;
	p_d.m_y = p_s * p_v.m_y;
	p_d.m_z = p_s * p_v.m_z;
}

// FUNCTION: LEGORACERS2 0x4a6620
int cMobilePhysics::StandardPreparePhysics()
{
	if (m_unk0xa4) {
		return ((int (__fastcall*)(cMobilePhysics*)) FUN_00473140)(this); // match-only: thiscall-like call of the folded `return 0` body (this stays in ecx)
	}
	FUN_inline_MbScaled(m_unk0x108, m_unk0xb4, g_unk0x579118);
	FUN_inline_MbScaled(m_unk0xfc, m_unk0xa8, g_unk0x579118);
	m_unk0xfc.m_y = g_unk0x5790cc * m_unk0x120 + m_unk0xfc.m_y;
	if (m_unk0x0c & 1) {
		m_unk0x108 = FUN_inline_Vec3(0.0f, 0.0f, 0.0f);
		m_unk0xfc = FUN_inline_Vec3(0.0f, 0.0f, 0.0f);
	}
	return 0;
}

// FUNCTION: LEGORACERS2 0x4a6710
void cMobilePhysics::FUN_004a6710()
{
	if ((m_unk0x0c & 2) && m_unk0xc0.FUN_inline_LengthSqZyx() < 0.01f && m_unk0xcc.FUN_inline_LengthSqZyx() < 0.5f) {
		unsigned int& flags = m_owner->m_flags;
		if ((flags & 2) != 2) {
			flags |= 2;
		}
	}
	m_unk0x0c &= ~2;
}

// d += v * s (file-local inline; the scale stays on the FPU stack).
static inline void FUN_inline_MbAddScaled(Vector& p_d, const Vector& p_v, float p_s)
{
	p_d.m_x = p_s * p_v.m_x + p_d.m_x;
	p_d.m_y = p_s * p_v.m_y + p_d.m_y;
	p_d.m_z = p_s * p_v.m_z + p_d.m_z;
}

// A quaternion from its vector part and w, and its scaling (file-local inlines of 0x4a67b0).
struct sMbStepQuat : public Quaternion {
	sMbStepQuat(const Vector& p_v, float p_w)
	{
		*(Vector*) this = p_v;
		m_w = p_w;
	}
	sMbStepQuat& operator*=(float p_s)
	{
		m_x *= p_s;
		m_y *= p_s;
		m_z *= p_s;
		m_w *= p_s;
		return *this;
	}
};

// FUNCTION: LEGORACERS2 0x4a67b0
int cMobilePhysics::StandardUpdatePhysics()
{
	if (m_unk0xa4) {
		return ((int (__fastcall*)(cMobilePhysics*)) FUN_00473140)(this); // match-only: thiscall-like call of the folded `return 0` body (this stays in ecx)
	}
	FUN_004a6710();
	unsigned int& ownerFlags = m_owner->m_flags;
	if (((ownerFlags >> 3) & 2) | (ownerFlags & 2)) {
		return 0;
	}
	if (m_unk0x0c & 1) {
		return 0;
	}

	// Semi-implicit Euler step: position, momenta, then the rotation quaternion.
	FUN_inline_MbAddScaled(m_pos, m_unk0xc0, g_unk0x5790d4);
	FUN_inline_MbAddScaled(m_unk0xa8, m_unk0xfc, g_unk0x5790d4);
	FUN_inline_MbAddScaled(m_unk0xb4, m_unk0x108, g_unk0x5790d4);

	sMbStepQuat spinQuat(m_unk0xcc, 0.0f);
	spinQuat.FUN_004a5500(m_rot);
	float half = g_unk0x5790d4 * 0.5f;
	spinQuat *= half;

	float halfSq = g_unk0x5790d4 * g_unk0x5790d4 * 0.5f;
	FUN_inline_MbAddScaled(m_pos, m_unk0xfc, halfSq * m_unk0x124);

	Vector torque = m_unk0x108;
	torque.FUN_004a4e00(m_unk0xd8);
	sMbStepQuat torqueQuat(torque, 0.0f);
	torqueQuat.FUN_004a5500(m_rot);
	halfSq = halfSq * 0.5f;
	torqueQuat *= halfSq;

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
		if (self->m_unk0xc0.FUN_inline_LengthSqZyx() <= m_SleepingMinVelSq) {
			float spin = self->m_unk0xcc.FUN_inline_LengthSqZyx();
			if (spin < m_SleepingMinwSq) {
				self->m_unk0x0c |= 2;
				return;
			}
			if (spin < m_DampingMinwSq) {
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
		int id = p_other->VTable0x04();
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
		sMbVec3 zero(0.0f, 0.0f, 0.0f);
		self->m_unk0x108 = zero;
		self->m_unk0xfc = zero;
		self->m_unk0x9c = self->m_unk0x98;

		Vector velocity;
		self->GetOffsetFromParentVelWS(&self->m_unk0x7c, &velocity);
		float scale = self->m_unk0x120;
		Vector* a8 = &self->m_unk0xa8; // match-only: store scheduling of the scaled velocity
		a8->m_x = velocity.m_x * scale;
		a8->m_y = velocity.m_y * scale;
		a8->m_z = velocity.m_z * scale;
		self->m_unk0xb4 = sMbVec3(0.0f, 0.0f, 0.0f);
		self->StoreCurrentInvI();

		cMobilePhysics* source = (cMobilePhysics*) self->VTable0x28();
		if (!source->VTable0x00(0)) {
			self->m_unk0xcc = sMbVec3(0.0f, 0.0f, 0.0f);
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
	static cVec3Static s_zpos; // match-only name: VC6 lays out function statics by name; s_pos put it before the matrix static (orig: after)
	(Vector&) s_zpos = rel;
	return &s_zpos;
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
	if (!m_unk0xa4->VTable0x00(0)) {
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
	static cMatrix33Static s_matrix; // atexit stub 0x4a7030
	s_matrix.FUN_004a4d30(GetAttachedQ());
	return &s_matrix;
}

// FUNCTION: LEGORACERS2 0x4a7040
Quaternion* cMobilePhysics::GetAttachedQ()
{
	static cQuatStatic s_rot; // atexit stub 0x4a70b0
	*(Quaternion*) &s_rot = *m_unk0xa4->GetRot();
	s_rot.FUN_004a5500(m_unk0x88);
	return &s_rot;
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
	FUN_004a6020(((sWorldPropertiesDesc*) p_desc)->m_gravity);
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

