// This unit's pi (maths.h's g_pi is made an alias of it: one copy in .rdata, rule D3).
// GLOBAL: LEGORACERS2 0x531a24
static const float c_pi = 3.1415927f;
#define LR2_UNIT_PI c_pi

#include "speedconv.h"
#include "gamestatics.h"
#include "legowheel.h"

#include "legocar.h"
#include "bgra.h"
#include "effectsmanager.h"
#include "eventnames.h"
#include "maths.h"
#include "mathmacros.h"
#include "minifig.h"
#include "random.h"
#include "rageflame.h"
#include "skidmark.h"

#include <math.h>



// Unit 0x44b260 - 0x44ca50. Static initialisers in order: 2 pi (0x44b260, maths.h, not annotated),
// NoName (0x44b280), MF_IntoRunBlend (0x44b2a0) and MF_BuilderAnimBlend (0x44b2d0); the jmp thunks in
// front of each are compiler generated. 0x44ca10 / 0x44ca20 / 0x44ca30 (sub ecx, 0x58; jmp) and
// 0x44ca40 (sub ecx, 0x18c; jmp 0x44b360) are the cMobilePhysics / link-part thunks of the virtuals.

// The unit's constants (.rdata 0x531a24 is the pi of maths.h, 0x531a28 / 0x531a2c the speedconv.h pair).

// GLOBAL: LEGORACERS2 0x531ae0
const float g_unk0x531ae0 = 25000.0f;

// GLOBAL: LEGORACERS2 0x531ae4
const float g_unk0x531ae4 = -0.0001f;

// GLOBAL: LEGORACERS2 0x531ae8
extern const float g_unk0x531ae8 = -0.001f;

// 0.5 in .data (not const: the initialiser 0x44b2a0 divides by it in memory). Its owning unit is unknown;
// defined here so the autostub does not make it 0.

// The contact record the body's slot 0x10 gets.
struct sWheelContact {
	Vector m_pos;                 // 0x00
	Vector m_normal;              // 0x0c
	char m_unk0x18[0x24 - 0x18]; // 0x18
	float m_depth;               // 0x24
	cMobilePhysics* m_a;            // 0x28
	cMobilePhysics* m_b;            // 0x2c
};

// A difference returned by value: its components stay on the FPU stack, and the vectors' fields are only
// referenced inside inline helpers (which is what orders the x87 operands like the original, X16).
inline Vector FUN_inline_WheelSub(const Vector& p_a, const Vector& p_b)
{
	Vector r;
	r.m_x = p_a.m_x - p_b.m_x;
	r.m_y = p_a.m_y - p_b.m_y;
	r.m_z = p_a.m_z - p_b.m_z;
	return r;
}

// The original's grouping: (x + z) + y.
inline float FUN_inline_WheelDot(const Vector& p_a, const Vector& p_b)
{
	return ((p_a.m_x * p_b.m_x) + (p_a.m_z * p_b.m_z)) + (p_a.m_y * p_b.m_y);
}

// FUNCTION: LEGORACERS2 0x44b2f0
cLegoWheel::cLegoWheel(sObjectDesc* p_desc)
	: cWheel((sWheelDesc*) p_desc), m_unk0x2ac(0), m_unk0x2b0(0.3f, 0.8f, 8.0f, 15.0f)
{
}

// SYNTHETIC: LEGORACERS2 0x44b360
// cLegoWheel::`scalar deleting destructor'

// SYNTHETIC: LEGORACERS2 0x44b3b0
// cPassiveForceObject::`scalar deleting destructor'

// The update: the cWheel one (suspension spring, tyre friction, driving the constraint) plus the road
// surface lookup and the skid mark / dust effects.
// match-only (xfr1, X87-FIRST-REF): the velocity is added through a by-value parameter, so its pieces are
// numbered late (after v.x, before v.y / v.z: `fld vel.x; fadd st(1)` then `fld v.y; fadd vel.y` as in the
// original); the Vector return keeps the inline-symbol count that leaves the Cross at line 208 unflipped (mod 8)
static inline Vector FUN_inline_AddV(Vector& p_v, Vector p_o)
{
	p_v.m_x += p_o.m_x;
	p_v.m_y += p_o.m_y;
	p_v.m_z += p_o.m_z;
	return p_v;
}

// match-only (ng36, X87-FIRST-REF): scaling force.m_x through an inline leaves axis.m_x late (numbered at the
// first WheelDot between the two WheelSub results), while axis.m_y/m_z stay early -> matches both WheelDot sites.
static inline void FUN_inline_ScaleX(Vector& p_out, const Vector& p_a, float p_s)
{
	p_out.m_x = p_a.m_x * p_s;
}

// FUNCTION: LEGORACERS2 0x44b3d0
int cLegoWheel::VTable0x20()
{
	cLegoCar* car = (cLegoCar*) m_parent;
	sLegoCarParams* params = car->m_unk0x1bc;
	sWheelSurface* surface = (sWheelSurface*) ((char*) params + 0xe4);

	if (car->m_unk0x1b0 > 0.0f) {
		((cMobilePhysics*) ((char*) this + 0x58))->VTable0x4c();
	}
	if (m_unk0x2ac > 0) {
		m_unk0x2ac--;
	}
	if (!(m_unk0x238 & car->m_unk0x1b4)) {
		MoveTheWheel(m_unk0x228, 0);
		m_unk0x280 = 0;
		m_unk0x284 = 0;
		m_unk0x2b0.StopSkidding();
		return 1;
	}

	Vector force;
	force.m_x = 0.0f;
	force.m_y = 0.0f;
	force.m_z = 0.0f;
	cMobilePhysics* body = (cMobilePhysics*) m_parent->m_unk0x54;
	Matrix* bodyMatrix = body->GetMatrix();
	Vector axis = m_unk0x204;
	axis.FUN_004a4e00(*bodyMatrix);
	Vector carPos = *((cMobilePhysics*) ((char*) car + 0x58))->GetPos();
	unsigned int other = 0;
	if (FUN_inline_Link()->m_ends[0].m_body == (cUnk0x54RigidView*) body) {
		other = 1;
	}
	cMaterialPoint* ground = &FUN_inline_Link()->m_ends[other];
	cMaterialPoint* own = &FUN_inline_Link()->m_ends[1 - other];
	m_unk0x280 = FUN_inline_Link()->m_ends[other].m_body->m_owner;

	if (surface) {
		cObject* terrain = (cObject*) gpRaceData->m_unk0x48;
		sWheelImpulse impulse;
		if (terrain && m_unk0x280 == terrain && !(car->m_unk0x214 & 1)) {
			car->m_unk0x214 |= 1;
			((cMobileBodySurfaceView*) ((char*) terrain + 0x58))->VTable0x0c((int) &impulse, (int) &carPos, 0x3f800000);
			if (impulse.m_type >= surface->m_type) {
				*(sWheelImpulse*) surface = impulse;
			}
		}
		if (!(car->m_unk0x214 & 1)) {
			sSurface* record = ((cUnk0x54*) m_unk0x280->m_unk0x54)->GetSurfaceProps();
			if (record) {
				if (((sWheelSurface*) record)->m_type == 100) {
					m_unk0x2ac = 5;
				}
				car->m_unk0x214 |= 2;
				if (((sWheelSurface*) record)->m_type >= surface->m_type) {
					*surface = *(sWheelSurface*) record;
				}
			}
		}
	}

	Vector groundPoint;
	ground->GetWorldPos(&groundPoint);
	Vector p = m_unk0x268;
	p.FUN_004a4e00(*bodyMatrix);

	// The original's grouping: (x + z) + y.
	Vector v = p;
	v += carPos;
	float limit; // also the friction scale further down: the original reuses one variable (ilsolve merge)
	float compression = FUN_inline_WheelDot(FUN_inline_WheelSub(v, groundPoint), axis);
	if (compression < 0.0f) {
		compression = 0.0f;
	}
	else {
		limit = m_unk0x228 + m_unk0x228;
		if (compression > limit) {
			compression = limit;
		}
	}

	// The velocity of the wheel's point: w x p plus the body's velocity (taken as a copy).
	v.FUN_inline_Cross(body->m_unk0xcc, p);
	{
		Vector vel = body->m_unk0xc0;
		FUN_inline_AddV(v, vel);
	}
	Vector groundVel;
	ground->GetWorldVel(&groundVel);

	float f = ((compression - m_unk0x228) * m_unk0x220) + FUN_inline_WheelDot(FUN_inline_WheelSub(v, groundVel), axis) * m_unk0x224;
	if (f > 0.0f) {
		if (f > g_unk0x531ae0) {
			f = 25000.0f;
		}
		FUN_inline_ScaleX(force, axis, f);
		force.m_y = axis.m_y * f;
		force.m_z = axis.m_z * f;
	}
	Vector* normal = &m_unk0x240;
	if (((force.m_z * normal->m_z) + (force.m_y * normal->m_y)) + (force.m_x * normal->m_x) <= 0.0f) {
		sVec3Init zeroForce(0, 0, 0);
		force = zeroForce;
		f = 0.0f;
		compression = m_unk0x228;
	}

	float friction = m_unk0x22c;
	Quaternion q;
	GetWheelDirection(&q, 0);
	{
		Quaternion bodyRot;
		bodyRot = *bodyMatrix;
		q.FUN_004a5500(bodyRot);
	}
	Matrix m;
	m.FUN_004a4d30(&q);

	Vector rel;
	FUN_inline_Link()->GetWorldVelocityDiff(&rel);
	rel *= -1.0f;

	Vector spinAxis;
	spinAxis.FUN_inline_Cross(m_unk0x210, m_unk0x204);
	spinAxis.FUN_004a4e00(m);
	float spin = m_unk0x260 * m_unk0x21c;
	m_unk0x288 = spinAxis;
	m_unk0x288 *= spin;
	// rel += m_unk0x288 with the z sum used in place (fst; fmul): the original keeps the unrounded
	// z in st0 for the first dot-product term, so the z add is an embedded assignment (rule FP-A1, res1; fp2 FP-P1).
	const Vector& s = m_unk0x288;
	rel.m_x += s.m_x;
	rel.m_y += s.m_y;
	float slip = -((((rel.m_z += s.m_z) * normal->m_z) + (rel.m_y * normal->m_y)) + (rel.m_x * normal->m_x));
	rel.m_x = slip * normal->m_x + rel.m_x;
	rel.m_y = slip * normal->m_y + rel.m_y;
	rel.m_z = slip * normal->m_z + rel.m_z;

	m_unk0x284 = (float) sqrt(rel.FUN_00431ef0(rel));
	Vector& sideForce = v; // the original keeps the side force in v's slot
	sideForce.m_x = 0.0f;
	sideForce.m_y = 0.0f;
	sideForce.m_z = 0.0f;
	float torque = 0.0f;
	slip = (float) sqrt(rel.FUN_00431ef0(rel));
	if (slip > 0.0001f) {
		float ground128 = FUN_inline_At<float>(car->m_unk0x1bc, 0x128);
		limit = ((friction * f) * ground128) * car->GetSurfaceGrip();
		if (slip < 2.0f) {
			limit = (slip * 0.5f) * limit;
		}
		sideForce.m_x = (limit = limit / slip) * rel.m_x; // FP-A1: limit defined inside its first use
		sideForce.m_y = rel.m_y * limit;
		sideForce.m_z = rel.m_z * limit;
		// FCAST on x*x product (PAREN-KEEP / FLOAT-MACROS): evaluates sideForce.x * spinAxis.x before z * z.
		torque = -(((FCAST(sideForce.m_x * spinAxis.m_x) + (sideForce.m_z * spinAxis.m_z)) + sideForce.m_y * spinAxis.m_y)
			* m_unk0x21c);
	}

	{
		Vector local = own->m_local;
		local.m_y = local.m_y * m_unk0x234;
		own->m_local = local;
	}
	own->CacheWorldRelPos();

	int front = m_unk0x238 == 0x40 || m_unk0x238 == 0x80;
	FUN_inline_Link()->m_unk0x5c = force;
	if ((car->m_unk0x1ac & 8) != 8) {
		FUN_inline_Link()->m_unk0x5c += v;
	}
	FUN_inline_Link()->ApplyForce(0);

	if (((sWheelSurface*) car->m_unk0x1d4)->m_flags.m_bit1) {
		unsigned char colour[4];
		colour[0] = 0xc8;
		colour[1] = 0xc8;
		colour[2] = 0xc8;
		colour[3] = 0x20;
		m_unk0x2b0.AddSkidding(&groundPoint, normal, colour, m_unk0x284);
	}
	else {
		m_unk0x2b0.StopSkidding();
	}
	if (((sWheelSurface*) car->m_unk0x1d4)->m_flags.m_bit0 && front) {
		m_unk0x2b0.AddIceCracks(&groundPoint, normal);
	}
	else {
		m_unk0x2b0.StopIceCracks();
	}

	if (front && params) {
		int moving = 0;
		unsigned int fast = 0;
		if (FUN_inline_At<float>(params, 0x194) != 0.0f) {
			moving = 1;
		}
		if (FUN_inline_At<float>(car, 0x218) != 0.0f
			&& (float) sqrt(((Vector*) ((char*) FUN_inline_At<cObject*>(params, 0x1e8) + 0x118))->FUN_inline_LengthSq())
					* g_mpsToMph
				> 50.0f) {
			fast = 1;
		}
		if (fast || moving) {
			cObject* driver = FUN_inline_At<cObject*>(params, 0x1e8);
			Matrix mat;
			mat.FUN_004a4d30(&driver->m_unk0x48->m_rot);
			Vector dir;
			dir.FUN_inline_Set(mat.m_m[0][1], mat.m_m[1][1], mat.m_m[2][1]);
			if (dir.m_y > 0.25f) {
				((cEffectFlameTrails*) g_unk0x55449c->m_unk0x88)->DropTrail(&groundPoint, &dir, (cUnk0x54*) (cMobilePhysics*) this, fast);
			}
		}
	}

	MoveTheWheel(compression, torque);
	return 1;
}

// FUNCTION: LEGORACERS2 0x44bda0
sWheelColour::sWheelColour(char p_a, char p_b, char p_c, char p_d)
{
	m_bytes[0] = p_a;
	m_bytes[1] = p_b;
	m_bytes[2] = p_c;
	m_bytes[3] = p_d;
}

// FUNCTION: LEGORACERS2 0x44bdc0
void cLegoWheel::InitialiseObject()
{
	cWheel::InitialiseObject();
	m_unk0x2ac = 0;
}

// Places the wheel: its position / rotation relative to the car's model, with the car parameters'
// rotation (0x13c) applied.
// FUNCTION: LEGORACERS2 0x44bde0
void cLegoWheel::StoreSubFrameState(const Vector& p_pos, const Quaternion& p_rot)
{
	if (!m_parent) {
		cObject::StoreSubFrameState(p_pos, p_rot);
		return;
	}

	Vector pos = p_pos;
	Quaternion rot = p_rot;
	cRenderObject* model = m_parent->m_unk0x48;
	cLegoCar* car = (cLegoCar*) FUN_004cca50();
	Quaternion carRot = FUN_inline_At<Quaternion>(((cLegoCar*) FUN_004cca50())->m_unk0x1bc, 0x13c);
	rot.FUN_004a5500(carRot);
	pos = FUN_inline_Vec0xd4();
	pos += m_unk0x294;
	pos -= m_unk0x2a0;
	Matrix matrix;
	matrix.FUN_004a4d30(&model->m_rot);
	pos.FUN_004a4e00(matrix);
	pos.m_x = pos.m_x + model->m_pos.m_x;
	pos.m_y = pos.m_y + model->m_pos.m_y;
	pos.m_z = pos.m_z + model->m_pos.m_z;
	cObject::StoreSubFrameState(pos, rot);
}

// Body slot 0x38: a contact with the ground.
// FUNCTION: LEGORACERS2 0x44bf50
void cLegoWheel::StoreSpecialContact(int p_contact)
{
	sContact* contact = (sContact*) p_contact;
	cUnk0x54RigidView* shapeA = (cUnk0x54RigidView*) contact->m_shapeA;
	cUnk0x54RigidView* shapeB = (cUnk0x54RigidView*) contact->m_shapeB;
	cLegoCar* car = (cLegoCar*) m_parent;

	if ((!shapeA->VTable0x00(1) || !shapeB->VTable0x00(1)) && m_unk0x23c != g_unk0x549bb8) {
		FUN_inline_Link()->SetupContactPoints((const sUnk0x4cdb00Desc*) contact);
		if (FUN_inline_At<int>(this, 0x2ac) == 0) {
			if (contact->m_unk0x0c.m_y < 0.25f) {
				return;
			}
		}
		else {
			Vector up = FUN_inline_At<Vector>(car->m_unk0x1bc, 0x104);
			float dy = up.m_y * contact->m_unk0x0c.m_y;
			if ((up.m_z * contact->m_unk0x0c.m_z + dy) + up.m_x * contact->m_unk0x0c.m_x < 0.7f) {
				return;
			}
		}
		m_unk0x240 = contact->m_unk0x0c;
		m_unk0x258 = contact->m_unk0x24;
		m_unk0x23c = g_unk0x549bb8;
	}
}

// Body slot 0x34: every contact of a wheel is told to both bodies.
// FUNCTION: LEGORACERS2 0x44c040
int cLegoWheel::VTable0x34(sContact* p_contact)
{
	p_contact->m_unk0x48 = 0x20;
	return 0;
}

// FUNCTION: LEGORACERS2 0x44c050
int cLegoWheel::VTable0x24()
{
	cLegoCar* car = (cLegoCar*) m_parent;
	if (m_unk0x23c != g_unk0x549bb8) {
		if (!m_unk0x274) {
			m_unk0x278++;
			return 0;
		}
		m_unk0x274 = 0;
		m_unk0x278 = 0;
		car->m_unk0x1b4 &= ~m_unk0x238;
		return 0;
	}

	if (m_unk0x274) {
		m_unk0x278++;
	}
	else {
		m_unk0x274 = 1;
		m_unk0x278 = 0;
		car->m_unk0x1b4 |= m_unk0x238;
	}
	FUN_inline_Link()->m_ends[0].CacheWorldRelPos();
	FUN_inline_Link()->m_ends[1].CacheWorldRelPos();
	return 0;
}

// Event notification: forwards the pickup / hit events to the car's parameter object.
// FUNCTION: LEGORACERS2 0x44c100
void cLegoWheel::ProcessMessage(const String24* p_name, void* p_data)
{
	cLegoCar* car = (cLegoCar*) m_parent;
	if (!car) {
		return;
	}
	int p_value = (int) p_data;
	String24* name = (String24*) p_name;
	if (name->FUN_inline_Equals(&g_hitAPickup)) {
		car->m_unk0x1bc->VTable0x3c(&g_hitAPickup, p_value);
		return;
	}
	if (name->FUN_inline_Equals(&LRMSG_HitRacer)) {
		car->m_unk0x1bc->VTable0x3c(&LRMSG_HitRacer, p_value);
		return;
	}
	if (name->FUN_inline_Equals(&g_hitAGoldenBrick)) {
		car->m_unk0x1bc->VTable0x3c(&g_hitAGoldenBrick, p_value);
		return;
	}
	if (name->FUN_inline_Equals(&g_hitABonusVortex)) {
		car->m_unk0x1bc->VTable0x3c(&g_hitABonusVortex, p_value);
		return;
	}
	if (name->FUN_inline_Equals(&g_hitABonusPickup)) {
		car->m_unk0x1bc->VTable0x3c(&g_hitABonusPickup, p_value);
	}
	if (name->FUN_inline_Equals(&g_hitBySlizer)) {
		car->m_unk0x1bc->VTable0x3c(&g_hitBySlizer, p_value);
	}
	if (name->FUN_inline_Equals(&LRMSG_HitByBloodhound)) {
		car->m_unk0x1bc->VTable0x3c(&LRMSG_HitByBloodhound, p_value);
	}
	if (name->FUN_inline_Equals(&g_hitAnIceSpike)) {
		car->m_unk0x1bc->VTable0x3c(&g_hitAnIceSpike, p_value);
	}
}

// FUNCTION: LEGORACERS2 0x44c2d0
cLegoTyreMarks::cLegoTyreMarks(float p_a, float p_b, float p_minSpeed, float p_maxSpeed)
{
	m_unk0x0c = p_a;
	m_unk0x08 = p_b;
	m_unk0x00 = -1;
	m_unk0x04 = -1;
	m_unk0x10 = p_minSpeed;
	m_unk0x14 = p_maxSpeed;
}

// FUNCTION: LEGORACERS2 0x44c300
float cLegoTyreMarks::CalculateIntensity(float p_speed)
{
	float intensity = (p_speed - m_unk0x10) / (m_unk0x14 - m_unk0x10);
	if (intensity < 0.0f) {
		intensity = g_unk0x531ae4;
	}
	if (intensity > m_unk0x14) {
		intensity = m_unk0x14;
	}
	return intensity;
}

// The skid mark: appends to the trail with the colour faded by the slip.
// The colours of the skid-mark effect: the caller's colour is copied into a local (its first and
// third bytes swapped), and the faded colour is built from four products (r, g, b, a order).
struct sWheelFxColourIn {
	sWheelFxColourIn(unsigned char p_r, unsigned char p_g, unsigned char p_b, unsigned char p_a)
	{
		m_r = p_r;
		m_g = p_g;
		m_b = p_b;
		m_a = p_a;
	}

	unsigned char m_r; // 0x00
	unsigned char m_g; // 0x01
	unsigned char m_b; // 0x02
	unsigned char m_a; // 0x03
};

struct sWheelFxColour {
	sWheelFxColour(unsigned char p_r, unsigned char p_g, unsigned char p_b, unsigned char p_a)
	{
		m_r = p_r;
		m_g = p_g;
		m_b = p_b;
		m_a = p_a;
	}

	unsigned char m_b; // 0x00
	unsigned char m_g; // 0x01
	unsigned char m_r; // 0x02
	unsigned char m_a; // 0x03
};

// FUNCTION: LEGORACERS2 0x44c340
void cLegoTyreMarks::AddSkidding(Vector* p_pos, Vector* p_dir, unsigned char* p_colour, float p_speed)
{
	float fade = CalculateIntensity(p_speed);
	if (fade <= 0.0f) {
		StopSkidding();
		return;
	}

	Vector pos = *p_pos;
	sWheelFxColourIn base(p_colour[2], p_colour[1], p_colour[0], p_colour[3]);
	float scaled = fade * 255.0f;
	unsigned int alpha = FUN_inline_FloatToInt(scaled);
	if (alpha & 0x80000000) {
		alpha = 0;
	}
	else if (alpha > 0xff) {
		alpha = 0xff;
	}

	pos.m_x = p_dir->m_x * 0.1f + pos.m_x;
	pos.m_y = p_dir->m_y * 0.1f + pos.m_y;
	pos.m_z = p_dir->m_z * 0.1f + pos.m_z;

	unsigned int r = (base.m_r * alpha) >> 8;
	unsigned int g = (base.m_g * alpha) >> 8;
	unsigned int b = (base.m_b * alpha) >> 8;
	unsigned int a = (base.m_a * alpha) >> 8;
	cEffectSkidmarks* trails = (cEffectSkidmarks*) g_unk0x55449c->m_unk0x6c;
	if (m_unk0x00 == -1) {
		m_unk0x00 = trails->FUN_0047a780(*(int*) &m_unk0x0c, (int) &pos, (int) p_dir, (int) &sWheelFxColour(r, g, b, a));
		return;
	}
	trails->AddSkidmark(m_unk0x00, &pos, p_dir, (unsigned int*) &sWheelFxColour(r, g, b, a));
}

// FUNCTION: LEGORACERS2 0x44c4b0
void cLegoTyreMarks::StopSkidding()
{
	if (m_unk0x00 != -1) {
		((cEffectSkidmarks*) g_unk0x55449c->m_unk0x6c)->CloseSkidmark(&m_unk0x00);
	}
}

// FUNCTION: LEGORACERS2 0x44c4d0
void cLegoTyreMarks::StopIceCracks()
{
	if (m_unk0x04 != -1) {
		((cEffectSkidmarks*) g_unk0x55449c->m_unk0x74)->CloseSkidmark(&m_unk0x04);
	}
}

// The dust trail: a random flicker of the colour and of the lifetime.
// FUNCTION: LEGORACERS2 0x44c4f0
void cLegoTyreMarks::AddIceCracks(Vector* p_pos, Vector* p_dir)
{
	cBGRA colour;
	colour.m_blue = 0x14;
	colour.m_green = 0x14;
	colour.m_red = 0x32;
	colour.m_alpha = 0xff;

	cRandom* rand = GetRandomWrapper();
	float scaled = rand->m_float1.FUN_inline_Next01() * 255.0f;
	unsigned int alpha = FUN_inline_FloatToInt(scaled);
	if (alpha & 0x80000000) {
		alpha = 0;
	}
	else if (alpha > 0xff) {
		alpha = 0xff;
	}
	cBGRA delta;
	delta.m_red = (unsigned char) ((alpha * 150) >> 8);
	delta.m_green = (unsigned char) ((alpha * 100) >> 8);
	delta.m_blue = (unsigned char) ((alpha * 100) >> 8);
	delta.m_alpha = (unsigned char) ((alpha * 255) >> 8);
	colour.m_red += delta.m_red;
	colour.m_green += delta.m_green;
	colour.m_blue += delta.m_blue;
	colour.m_alpha += delta.m_alpha;

	float flicker = GetRandomWrapper()->m_float1.FUN_inline_Next01() - 0.5f;
	float life = m_unk0x08 - flicker * m_unk0x08 * 0.4f;
	cEffectSkidmarks* trails = (cEffectSkidmarks*) g_unk0x55449c->m_unk0x74;
	if (m_unk0x04 == -1) {
		m_unk0x04 = trails->FUN_0047a780(*(int*) &life, (int) p_pos, (int) p_dir, (int) &colour);
		return;
	}
	trails->AddSkidmark(m_unk0x04, p_pos, p_dir, (unsigned int*) &colour);
}

// Body slot 0x10: a contact of a front wheel makes a spray of sparks with the surface's colour.
// FUNCTION: LEGORACERS2 0x44c630
void cLegoWheel::CollisionEffectCallBack(int p_contact_arg)
{
	Vector vel;
	if (m_unk0x238 == 0x40 || m_unk0x238 == 0x80) {
		sWheelContact* contact = (sWheelContact*) p_contact_arg;
		cMobilePhysics* body = contact->m_a;
		Vector worldPos = contact->m_pos;
		Vector* pos = body->GetPos();
		worldPos.m_x = worldPos.m_x + pos->m_x;
		worldPos.m_y = worldPos.m_y + pos->m_y;
		worldPos.m_z = worldPos.m_z + pos->m_z;
		if ((cUnk0x54*) contact->m_b == cObject::m_unk0x54) {
			float depth = contact->m_depth;
			worldPos.m_x = depth * contact->m_normal.m_x + worldPos.m_x;
			worldPos.m_y = depth * contact->m_normal.m_y + worldPos.m_y;
			worldPos.m_z = depth * contact->m_normal.m_z + worldPos.m_z;
		}

		cLegoCar* car = (cLegoCar*) m_parent;
		sWheelSurface* surface = (sWheelSurface*) ((char*) car->m_unk0x1bc + 0xe4);
		if (surface->m_unk0x08 >= 0.1f) {
			if (car) {
				vel = ((cMobilePhysics*) car)->m_unk0xc0;
			}
			else {
				vel = m_unk0xc0;
			}
			g_unk0x5430f8->FUN_004403f0(&worldPos, ((cUnk0x4403a0*) &vel)->FUN_004403a0(), sMiniFigColour(surface->m_colour), surface->m_unk0x08);
		}
	}
}

// |f| through the float's bits (file-local inline; 0x44c750).
static inline float FUN_inline_WheelAbs(float p_f)
{
	unsigned int bits = *(unsigned int*) &p_f & 0x7fffffff;
	return *(float*) &bits;
}

// A vector built from three floats (file-local inline constructor; 0x44c750's spin axis).
struct sWheelVec3 : public Vector {
	sWheelVec3(float p_x, float p_y, float p_z)
	{
		m_x = p_x;
		m_y = p_y;
		m_z = p_z;
	}
};

// The same as cWheel::MoveTheWheel (rolling angle, suspension offset and the rotation of the wheel).
// FUNCTION: LEGORACERS2 0x44c750
void cLegoWheel::MoveTheWheel(float p_compression, float p_torque)
{
	float base = 0.0f;
	float drive = 0.0f;
	cCar* car = FUN_004cca50();
	if (car) {
		base = car->GetBrakeTorqueMagnitude(m_unk0x1fc);
	}

	float target = base + FUN_inline_WheelAbs(m_unk0x260) + 100.0f;
	float speed = m_unk0x260;
	if (speed < 0.0f) {
		target = -target;
	}
	p_torque -= target;

	if (car) {
		drive = -car->GetEngineTorque(m_unk0x200, speed);
	}

	if (m_unk0x274 == 1) {
		m_unk0x260 = g_unk0x5790d4 * m_unk0x230 * drive + m_unk0x260;
	}
	float next = g_unk0x5790d4 * m_unk0x230 * p_torque + m_unk0x260;
	if (m_unk0x260 >= 0.001f) {
		if (next < 0.001f) {
			next = g_unk0x531ae8;
		}
	}
	else if (m_unk0x260 <= g_unk0x531ae8 && next > g_unk0x531ae8) {
		next = 0.001f;
	}
	m_unk0x260 = next;

	m_unk0x25c = next * g_unk0x5790d4 + m_unk0x25c;
	if (m_unk0x25c > c_pi + c_pi) {
		m_unk0x25c = m_unk0x25c - (c_pi + c_pi);
	}
	if (m_unk0x25c < 0.0f) {
		m_unk0x25c = c_pi + c_pi + m_unk0x25c;
	}

	float angle = m_unk0x25c;
	if (m_unk0x238 & 0x50) {
		angle = (c_pi + c_pi) - m_unk0x25c;
	}

	m_unk0x264 = (p_compression - m_unk0x264) * 0.125f + m_unk0x264;
	float offset = -(m_unk0x264 - m_unk0x21c);
	Vector axis = m_unk0x204;
	axis *= offset;
	axis += m_unk0x268;
	m_unk0x7c = axis;

	// Rolling rotation about the wheel's local x axis (the axle): (sin, 0, 0, cos).
	axis.FUN_inline_Set((float) sin(angle * 0.5f), 0.0f, 0.0f);
	Quaternion spinQuat;
	*(Vector*) &spinQuat = axis;
	spinQuat.m_w = (float) cos(angle * 0.5f);

	Quaternion orientation;
	GetWheelDirection(&orientation, 1);
	orientation.FUN_004a5500(spinQuat);
	m_unk0x88 = orientation;
}
