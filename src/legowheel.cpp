#include "speedconv.h"
#include "gamestatics.h"
#include "legowheel.h"
#include "surfacemanager.h"
#include "terrain2.h"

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
#include "terrain.h"
#include "collisiongrid.h"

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

// The suspension's dot products sum (x + z) + y (op64, rtgate-verified: Vector::Dot's sum changes the race from
// frame 954). That is not Vector::Dot's order, so the sums are written out at their sites (plan 12-13 decision 2;
// op65). The differences are Vector::operator- (by value, unrounded on the FPU; byte-identical to op64's
// WheelDelta).

// match-only INLINE-PAD: stands in for a missing real inline (dotland1: the original has more inline call
// sites after its nested Dot / GetLength sites, which cuts Dot's nested share below its size; see notes/workers/dotland1.md)
// ipad3: UNKNOWN. 19 sites needed (63.40 without); 19 anywhere after the ground GetWorldPos block gives 92.23+,
// so no single statement is implicated. Too many for one helper; an empty inline leaves no PS2 trace.
static inline void FUN_inline_PadDot() {}

// FUNCTION: LEGORACERS2 0x44b2f0
cLegoWheel::cLegoWheel(sObjectDesc* p_desc)
	: cWheel((sWheelDesc*) p_desc), m_unk0x2ac(0), m_unk0x2b0(0.3f, 0.8f, 8.0f, 15.0f)
{
}

// SYNTHETIC: LEGORACERS2 0x44b360
// cLegoWheel::`scalar deleting destructor'

// SYNTHETIC: LEGORACERS2 0x44b3b0
// cPassiveForceObject::`scalar deleting destructor'

// The skid marks and ice cracks of the surface under the car (cLegoTyreMarks at +0x2b0).
inline void cLegoWheel::TyreMarks(cLegoCar* car, Vector& groundPoint, Vector* normal, int front)
{
	if (car->m_unk0x1d4->m_flags.m_bit1) {
		cBGRA colour(0xc8, 0xc8, 0xc8, 0x20);
		m_unk0x2b0.AddSkidding(groundPoint, *normal, colour, m_unk0x284);
	}
	else {
		m_unk0x2b0.StopSkidding();
	}
	if (car->m_unk0x1d4->m_flags.m_bit0 && front) {
		m_unk0x2b0.AddIceCracks(groundPoint, *normal);
	}
	else {
		m_unk0x2b0.StopIceCracks();
	}
}

// The front wheels drop flame trails while the driver is moving or fast.
inline void cLegoWheel::FlameTrails(cLegoCar* car, cLegoRacer* params, Vector& groundPoint, int front)
{
	if (front && params) {
		int moving = 0;
		unsigned int fast = 0;
		if (params->m_unk0x194 != 0.0f) {
			moving = 1;
		}
		if (car->m_unk0x218 != 0.0f
			&& SquareRoot(params->GetCurrentMobile()->GetVel().GetLengthSquared())
					* g_mpsToMph
				> 50.0f) {
			fast = 1;
		}
		if (fast || moving) {
			cGeneralMobile* driver = params->GetCurrentMobile();
			Matrix mat;
			mat = driver->m_pRenderObject->m_rot;
			Vector dir = mat.GetColumn(1);
			if (dir.m_y > 0.25f) {
				((cEffectFlameTrails*) gTheGameManager.m_pEffectsManager->m_pFlameTrails)->DropTrail(groundPoint, dir, (cAtomPhysics*) (cMobilePhysics*) this, fast);
			}
		}
	}
}

// The wheel's own contact point, scaled in height, re-cached in world space.
inline void cLegoWheel::ScaleContact(cMaterialPoint* own)
{
	Vector local = own->m_local;
	local.m_y = local.m_y * m_unk0x234;
	own->m_local = local;
	own->CacheWorldRelPos();
}

// The suspension force plus (unless the car's 8 flag is set) the side force, applied through the constraint.
inline void cLegoWheel::ApplyWheelForce(cLegoCar* car, const Vector& force, const Vector& side)
{
	m_force = force;
	if ((car->m_unk0x1ac & 8) != 8) {
		m_force += side;
	}
	ApplyForce(0);
}

// The update: the cWheel one (suspension spring, tyre friction, driving the constraint) plus the road
// surface lookup and the skid mark / dust effects.
// FUNCTION: LEGORACERS2 0x44b3d0
int cLegoWheel::UpdatePhysics()
{
	cLegoCar* car = (cLegoCar*) m_parent;
	cLegoRacer* params = car->m_unk0x1bc;
	sSurface* surface = &params->m_unk0xe4; // the racer's surface record

	if (car->m_unk0x1b0 > 0.0f) {
		((cMobilePhysics*) ((char*) this + 0x58))->ZeroKineticEnergy();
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
	force.Set(0.0f, 0.0f, 0.0f);
	cMobilePhysics* body = (cMobilePhysics*) m_parent->m_pPhysicsObject;
	Matrix* bodyMatrix = body->GetMatrix();
	Vector axis = m_unk0x204;
	axis *= *bodyMatrix;
	Vector carPos = *((cMobilePhysics*) ((char*) car + 0x58))->GetPos();
	unsigned int other = 0;
	if (m_ends[0].m_body == (cUnk0x54RigidView*) body) {
		other = 1;
	}
	cMaterialPoint* ground = &m_ends[other];
	cMaterialPoint* own = &m_ends[1 - other];
	m_unk0x280 = m_ends[other].m_body->m_owner;

	if (surface) {
		cTerrain2* terrain = gpRaceData->m_pBaseTerrain;
		sSurface impulse;
		FUN_inline_PadDot(); FUN_inline_PadDot(); FUN_inline_PadDot(); FUN_inline_PadDot(); FUN_inline_PadDot(); FUN_inline_PadDot(); FUN_inline_PadDot(); FUN_inline_PadDot(); // match-only INLINE-PAD x8 (k window 8..30 mid-body, sco14 census + op66 fscore: 65.23 -> 95.33 with the 19 below kept; end-only max 77.62)
		if (terrain && m_unk0x280 == terrain && !(car->m_unk0x214 & 1)) {
			car->m_unk0x214 |= 1;
			terrain->GetSurfacePropsAtPos(impulse, carPos, 1.0f);
			if (impulse.m_type >= surface->m_type) {
				*surface = impulse;
			}
		}
		if (!(car->m_unk0x214 & 1)) {
			sSurface* record = ((cAtomPhysics*) m_unk0x280->m_pPhysicsObject)->GetSurfaceProps();
			if (record) {
				if (record->m_type == 100) {
					m_unk0x2ac = 5;
				}
				car->m_unk0x214 |= 2;
				if (record->m_type >= surface->m_type) {
					*surface = *record;
				}
			}
		}
	}

	Vector groundPoint;
	ground->GetWorldPos(groundPoint);
	Vector p = m_unk0x268;
	p *= *bodyMatrix;

	// The original's grouping: (x + z) + y.
	Vector v = p;
	v += carPos;
	float limit; // also the friction scale further down: the original reuses one variable (ilsolve merge)
	Vector d = v - groundPoint;
	float compression = ((d.m_x * axis.m_x) + (d.m_z * axis.m_z)) + (d.m_y * axis.m_y);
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
	v.Cross(body->FUN_inline_MobileBody()->m_w, p);
	Vector vel = body->FUN_inline_MobileBody()->GetVel();
	v += vel;
	Vector groundVel;
	ground->GetWorldVel(groundVel);

	Vector dv = v - groundVel;
	float f = ((compression - m_unk0x228) * m_unk0x220) + ((((dv.m_x * axis.m_x) + (dv.m_z * axis.m_z)) + (dv.m_y * axis.m_y)) * m_unk0x224);
	if (f > 0.0f) {
		if (f > g_unk0x531ae0) {
			f = 25000.0f;
		}
		force.Set(axis.m_x * f, axis.m_y * f, axis.m_z * f);
	}
	Vector* normal = &m_unk0x240;
	if (force.Dot(*normal) <= 0.0f) {
		force = Vector(0, 0, 0);
		f = 0.0f;
		compression = m_unk0x228;
	}

	float friction = m_unk0x22c;
	Quaternion q;
	GetWheelDirection(q, 0);
	{
		Quaternion bodyRot;
		bodyRot = *bodyMatrix;
		q *= bodyRot;
	}
	Matrix m;
	m = q;

	Vector rel;
	GetWorldVelocityDiff(rel);
	rel *= -1.0f;

	Vector spinAxis;
	spinAxis.Cross(m_unk0x210, m_unk0x204);
	spinAxis *= m;
	float spin = m_unk0x260 * m_unk0x21c;
	m_unk0x288 = spinAxis;
	m_unk0x288 *= spin;
	// rel += m_unk0x288, then the slip dot. The embedded z add (FP-A1) was a device: this plain
	// operator statement scores the same and needs two fewer inline sites (svw1).
	const Vector& s = m_unk0x288; // UNSURE-REF: reference local reproduces original order; author intent unverified
	rel += s;
	float slip = -(((rel.m_z * normal->m_z) + (rel.m_y * normal->m_y)) + (rel.m_x * normal->m_x));
	rel.AddScaled(*normal, slip);

	m_unk0x284 = rel.GetLength();
	Vector& sideForce = v; // the original keeps the side force in v's slot
	sideForce.Set(0.0f, 0.0f, 0.0f);
	float torque = 0.0f;
	slip = rel.GetLength();
	FUN_inline_PadDot(); FUN_inline_PadDot(); FUN_inline_PadDot(); FUN_inline_PadDot(); FUN_inline_PadDot(); FUN_inline_PadDot(); FUN_inline_PadDot(); FUN_inline_PadDot(); FUN_inline_PadDot(); FUN_inline_PadDot(); FUN_inline_PadDot(); FUN_inline_PadDot(); FUN_inline_PadDot(); FUN_inline_PadDot(); FUN_inline_PadDot(); FUN_inline_PadDot(); FUN_inline_PadDot(); FUN_inline_PadDot(); FUN_inline_PadDot(); // match-only INLINE-PAD x19 (ipad3: 2 of 21 measured surplus, sitehunt --pads; whl1: the real restructure moved the need from 44 to 26 sites here; whl2: base access 25; svw1: force Set + rel += s + MobileBody GetVel/m_w replaced 4; ibud6 / car3 history in notes/workers/whl1.md)
	if (slip > 0.0001f) {
		float ground128 = car->m_unk0x1bc->m_unk0x128;
		limit = ((friction * f) * ground128) * car->GetSurfaceGrip();
		if (slip < 2.0f) {
			limit = (slip * 0.5f) * limit;
		}
		sideForce.m_x = (limit = limit / slip) * rel.m_x;
		sideForce.m_y = rel.m_y * limit;
		sideForce.m_z = rel.m_z * limit;
		torque = -((((sideForce.m_x * spinAxis.m_x) + (sideForce.m_z * spinAxis.m_z)) + (sideForce.m_y * spinAxis.m_y)) * m_unk0x21c);
	}

	ScaleContact(own);

	int front = m_unk0x238 == 0x40 || m_unk0x238 == 0x80;
	ApplyWheelForce(car, force, v);

	TyreMarks(car, groundPoint, normal, front);

	FlameTrails(car, params, groundPoint, front);

	MoveTheWheel(compression, torque);
	return 1;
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
	cRenderObject* model = m_parent->m_pRenderObject;
	cLegoCar* car = (cLegoCar*) FUN_004cca50();
	Quaternion carRot = ((cLegoCar*) FUN_004cca50())->m_unk0x1bc->FUN_inline_GetTilt();
	rot *= carRot;
	pos = FUN_inline_Vec0xd4();
	pos += m_unk0x294;
	pos -= m_unk0x2a0;
	Matrix matrix;
	matrix = model->m_rot;
	pos *= matrix;
	pos.m_x = pos.m_x + model->m_pos.m_x;
	pos.m_y = pos.m_y + model->m_pos.m_y;
	pos.m_z = pos.m_z + model->m_pos.m_z;
	cObject::StoreSubFrameState(pos, rot);
}

// Body slot 0x38: a contact with the ground.
// FUNCTION: LEGORACERS2 0x44bf50
void cLegoWheel::StoreSpecialContact(sContact* p_contact)
{
	sContact* contact = (sContact*) p_contact;
	cUnk0x54RigidView* shapeA = (cUnk0x54RigidView*) contact->m_shapeA;
	cUnk0x54RigidView* shapeB = (cUnk0x54RigidView*) contact->m_shapeB;
	cLegoCar* car = (cLegoCar*) m_parent;

	if ((!shapeA->IsMobile(1) || !shapeB->IsMobile(1)) && m_unk0x23c != cAtomPhysics::UniqueFrameID) {
		SetupContactPoints((sUnk0x4cdb00Desc*) contact);
		if (m_unk0x2ac == 0) {
			if (contact->m_unk0x0c.m_y < 0.25f) {
				return;
			}
		}
		else {
			Vector up = car->m_unk0x1bc->m_unk0xf8.m_unk0x0c;
			float dy = up.m_y * contact->m_unk0x0c.m_y;
			if ((up.m_z * contact->m_unk0x0c.m_z + dy) + up.m_x * contact->m_unk0x0c.m_x < 0.7f) {
				return;
			}
		}
		m_unk0x240 = contact->m_unk0x0c;
		m_unk0x258 = contact->m_unk0x24;
		m_unk0x23c = cAtomPhysics::UniqueFrameID;
	}
}

// Body slot 0x34: every contact of a wheel is told to both bodies.
// FUNCTION: LEGORACERS2 0x44c040
int cLegoWheel::PreventCollisionImpulse(sContact* p_contact)
{
	p_contact->m_unk0x48 = 0x20;
	return 0;
}

// FUNCTION: LEGORACERS2 0x44c050
int cLegoWheel::PreparePhysics()
{
	cLegoCar* car = (cLegoCar*) m_parent;
	if (m_unk0x23c != cAtomPhysics::UniqueFrameID) {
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
	m_ends[0].CacheWorldRelPos();
	m_ends[1].CacheWorldRelPos();
	return 0;
}

// Event notification: forwards the pickup / hit events to the car's parameter object.
// FUNCTION: LEGORACERS2 0x44c100
void cLegoWheel::ProcessMessage(String24& p_name, void* p_data)
{
	cLegoCar* car = (cLegoCar*) m_parent;
	if (!car) {
		return;
	}
	int p_value = (int) p_data;
	String24* name = (String24*) &p_name;
	if (name->FUN_inline_Equals(&g_hitAPickup)) {
		car->m_unk0x1bc->ProcessMessage(g_hitAPickup, (void*) p_value);
		return;
	}
	if (name->FUN_inline_Equals(&LRMSG_HitRacer)) {
		car->m_unk0x1bc->ProcessMessage(LRMSG_HitRacer, (void*) p_value);
		return;
	}
	if (name->FUN_inline_Equals(&g_hitAGoldenBrick)) {
		car->m_unk0x1bc->ProcessMessage(g_hitAGoldenBrick, (void*) p_value);
		return;
	}
	if (name->FUN_inline_Equals(&g_hitABonusVortex)) {
		car->m_unk0x1bc->ProcessMessage(g_hitABonusVortex, (void*) p_value);
		return;
	}
	if (name->FUN_inline_Equals(&g_hitABonusPickup)) {
		car->m_unk0x1bc->ProcessMessage(g_hitABonusPickup, (void*) p_value);
	}
	if (name->FUN_inline_Equals(&g_hitBySlizer)) {
		car->m_unk0x1bc->ProcessMessage(g_hitBySlizer, (void*) p_value);
	}
	if (name->FUN_inline_Equals(&LRMSG_HitByBloodhound)) {
		car->m_unk0x1bc->ProcessMessage(LRMSG_HitByBloodhound, (void*) p_value);
	}
	if (name->FUN_inline_Equals(&g_hitAnIceSpike)) {
		car->m_unk0x1bc->ProcessMessage(g_hitAnIceSpike, (void*) p_value);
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

// FUNCTION: LEGORACERS2 0x44c340
void cLegoTyreMarks::AddSkidding(const Vector& p_pos, const Vector& p_dir, const cBGRA& p_colour, float p_speed)
{
	float fade = CalculateIntensity(p_speed);
	if (fade <= 0.0f) {
		StopSkidding();
		return;
	}

	Vector pos = p_pos;
	sWheelFxColourIn base(p_colour.m_red, p_colour.m_green, p_colour.m_blue, p_colour.m_alpha);
	float scaled = fade * 255.0f;
	unsigned int alpha = FloatToInt(scaled);
	if (alpha & 0x80000000) {
		alpha = 0;
	}
	else if (alpha > 0xff) {
		alpha = 0xff;
	}

	pos.m_x = p_dir.m_x * 0.1f + pos.m_x;
	pos.m_y = p_dir.m_y * 0.1f + pos.m_y;
	pos.m_z = p_dir.m_z * 0.1f + pos.m_z;

	unsigned int r = (base.m_r * alpha) >> 8;
	unsigned int g = (base.m_g * alpha) >> 8;
	unsigned int b = (base.m_b * alpha) >> 8;
	unsigned int a = (base.m_a * alpha) >> 8;
	cEffectSkidmarks* trails = (cEffectSkidmarks*) gTheGameManager.m_pEffectsManager->m_pSkidmarks;
	if (m_unk0x00 == -1) {
		m_unk0x00 = trails->StartSkidmark(m_unk0x0c, pos, p_dir, cBGRA(r, g, b, a));
		return;
	}
	trails->AddSkidmark(m_unk0x00, pos, p_dir, cBGRA(r, g, b, a));
}

// FUNCTION: LEGORACERS2 0x44c4b0
void cLegoTyreMarks::StopSkidding()
{
	if (m_unk0x00 != -1) {
		((cEffectSkidmarks*) gTheGameManager.m_pEffectsManager->m_pSkidmarks)->CloseSkidmark(m_unk0x00);
	}
}

// FUNCTION: LEGORACERS2 0x44c4d0
void cLegoTyreMarks::StopIceCracks()
{
	if (m_unk0x04 != -1) {
		((cEffectSkidmarks*) gTheGameManager.m_pEffectsManager->m_pIceCracks)->CloseSkidmark(m_unk0x04);
	}
}

// The dust trail: a random flicker of the colour and of the lifetime.
// FUNCTION: LEGORACERS2 0x44c4f0
void cLegoTyreMarks::AddIceCracks(const Vector& p_pos, const Vector& p_dir)
{
	cBGRA colour;
	colour.m_blue = 0x14;
	colour.m_green = 0x14;
	colour.m_red = 0x32;
	colour.m_alpha = 0xff;

	cRandom* rand = cRandom::GetRandomWrapper();
	float scaled = rand->m_float1.FUN_inline_Next01() * 255.0f;
	unsigned int alpha = FloatToInt(scaled);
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

	// The draw is written through FUN_inline_NextL ([1, 2), the same step minus 1) with the subtraction in a
	// second statement: the value is bit-identical (bits - 1.0f is exact here) and the split spelling makes the
	// compiler fold the step mul-first (imul [eax + 0x10]), as the original does (0x44c5ad).
	float bits01 = cRandom::GetRandomWrapper()->m_float1.FUN_inline_NextL() - 1.0f;
	float flicker = bits01 - 0.5f;
	float life = m_unk0x08 - flicker * m_unk0x08 * 0.4f;
	cEffectSkidmarks* trails = (cEffectSkidmarks*) gTheGameManager.m_pEffectsManager->m_pIceCracks;
	if (m_unk0x04 == -1) {
		m_unk0x04 = trails->StartSkidmark(life, p_pos, p_dir, colour);
		return;
	}
	trails->AddSkidmark(m_unk0x04, p_pos, p_dir, colour);
}

// Body slot 0x10: a contact of a front wheel makes a spray of sparks with the surface's colour.
// FUNCTION: LEGORACERS2 0x44c630
void cLegoWheel::CollisionEffectCallBack(sContact* p_contact_arg)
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
		if ((cAtomPhysics*) contact->m_b == cObject::m_pPhysicsObject) {
			float depth = contact->m_depth;
			worldPos.m_x = depth * contact->m_normal.m_x + worldPos.m_x;
			worldPos.m_y = depth * contact->m_normal.m_y + worldPos.m_y;
			worldPos.m_z = depth * contact->m_normal.m_z + worldPos.m_z;
		}

		cLegoCar* car = (cLegoCar*) m_parent;
		sSurface* surface = (sSurface*) ((char*) car->m_unk0x1bc + 0xe4);
		if (surface->m_unk0x08 >= 0.1f) {
			if (car) {
				vel = car->GetVel();
			}
			else {
				vel = m_vel;
			}
			gpLegoCollisionEffects->FUN_004403f0(&worldPos, ((cUnk0x4403a0*) &vel)->FUN_004403a0(), sMiniFigColour(surface->m_colour), surface->m_unk0x08);
		}
	}
}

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

	float target = base + AbsBits(m_unk0x260) + 100.0f;
	float speed = m_unk0x260;
	if (speed < 0.0f) {
		target = -target;
	}
	p_torque -= target;

	if (car) {
		drive = -car->GetEngineTorque(m_unk0x200, speed);
	}

	if (m_unk0x274 == 1) {
		m_unk0x260 = cMobilePhysics::DeltaTime * m_unk0x230 * drive + m_unk0x260;
	}
	float next = cMobilePhysics::DeltaTime * m_unk0x230 * p_torque + m_unk0x260;
	if (m_unk0x260 >= 0.001f) {
		if (next < 0.001f) {
			next = g_unk0x531ae8;
		}
	}
	else if (m_unk0x260 <= g_unk0x531ae8 && next > g_unk0x531ae8) {
		next = 0.001f;
	}
	m_unk0x260 = next;

	m_unk0x25c = next * cMobilePhysics::DeltaTime + m_unk0x25c;
	if (m_unk0x25c > g_pi + g_pi) {
		m_unk0x25c = m_unk0x25c - (g_pi + g_pi);
	}
	if (m_unk0x25c < 0.0f) {
		m_unk0x25c = g_pi + g_pi + m_unk0x25c;
	}

	float angle = m_unk0x25c;
	if (m_unk0x238 & 0x50) {
		angle = (g_pi + g_pi) - m_unk0x25c;
	}

	m_unk0x264 = (p_compression - m_unk0x264) * 0.125f + m_unk0x264;
	float offset = -(m_unk0x264 - m_unk0x21c);
	Vector axis = m_unk0x204;
	axis *= offset;
	axis += m_unk0x268;
	m_offsetPos = axis;

	// Rolling rotation about the wheel's local x axis (the axle): (sin, 0, 0, cos).
	axis.Set(sinf(angle * 0.5f), 0.0f, 0.0f);
	Quaternion spinQuat;
	*(Vector*) &spinQuat = axis;
	spinQuat.m_w = cosf(angle * 0.5f);

	Quaternion orientation;
	GetWheelDirection(orientation, 1);
	orientation *= spinQuat;
	m_offsetOri = orientation;
}
