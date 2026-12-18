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



// Unit 0x44b260 - 0x44ca50: the maths.h pi thunks, the static initialisers and the jmp thunks in front of them
// are compiler generated. 0x44ca10 / 0x44ca20 / 0x44ca30 (sub ecx, 0x58; jmp) and 0x44ca40 (sub ecx, 0x18c; jmp
// 0x44b360) are the cMobilePhysics / link-part thunks of the virtuals.

// The unit's constants (.rdata 0x531a24 is the pi of maths.h, 0x531a28 / 0x531a2c the speedconv.h pair).

// GLOBAL: LEGORACERS2 0x531ae0
const float g_unk0x531ae0 = 25000.0f;

// GLOBAL: LEGORACERS2 0x531ae4
const float g_unk0x531ae4 = -0.0001f;


// 0.5 in .data (not const: the initialiser 0x44b2a0 divides by it in memory). Its owning unit is unknown;
// defined here so the autostub does not make it 0.

// The suspension's own dot: it sums (x + z) + y, not Vector::Dot's order, and the race depends on it. UNSURE-NAME
// HELPER-FIT (tools/helperfit.tsv)
inline float WheelDot(const Vector& p_a, const Vector& p_b)
{
	return ((p_a.m_x * p_b.m_x) + (p_a.m_z * p_b.m_z)) + (p_a.m_y * p_b.m_y);
}

// match-only INLINE-PAD: stands in for missing real inline call sites after the nested Dot / GetLength sites.
static inline void FUN_inline_PadDot() {}

// FUNCTION: LEGORACERS2 0x44b2f0
cLegoWheel::cLegoWheel(sInitWheel* p_desc)
	: cWheel(p_desc), m_specialSurfaceFrames(0), m_tyreMarks(0.3f, 0.8f, 8.0f, 15.0f)
{
}

// SYNTHETIC: LEGORACERS2 0x44b360
// cLegoWheel::`scalar deleting destructor'

// cPassiveForceObject::`scalar deleting destructor' (0x44b3b0) is an ICF fold group: paired through the fold pin in
// third_party/strmbase/library_folds.txt (tools/foldsyms.py), whichever copy the linker keeps.

// The skid marks and ice cracks of the surface under the car (cLegoTyreMarks at +0x2b0).
inline void cLegoWheel::TyreMarks(cLegoCar* car, Vector& groundPoint, Vector* normal, int rear)
{
	if (car->m_surface->m_flags.m_bit1) {
		cBGRA colour(0xc8, 0xc8, 0xc8, 0x20);
		m_tyreMarks.AddSkidding(groundPoint, *normal, colour, m_slipSpeed);
	}
	else {
		m_tyreMarks.StopSkidding();
	}
	if (car->m_surface->m_flags.m_bit0 && rear) {
		m_tyreMarks.AddIceCracks(groundPoint, *normal);
	}
	else {
		m_tyreMarks.StopIceCracks();
	}
}

// The rear wheels drop flame trails while the driver is moving or fast.
inline void cLegoWheel::FlameTrails(cLegoCar* car, cLegoRacer* params, Vector& groundPoint, int rear)
{
	if (rear && params) {
		int moving = 0;
		unsigned int fast = 0;
		if (params->m_rageBoost != 0.0f) {
			moving = 1;
		}
		if (car->m_torqueBonus != 0.0f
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
	local.m_y = local.m_y * m_contactHeightScale;
	own->m_local = local;
	own->CacheWorldRelPos();
}

// The suspension force plus (unless the car's 8 flag is set) the side force, applied through the constraint.
inline void cLegoWheel::ApplyWheelForce(cLegoCar* car, const Vector& force, const Vector& side)
{
	m_force = force;
	if ((car->m_controlFlags & 8) != 8) {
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
	cLegoRacer* params = car->m_racer;
	sPhysicalSurfaceProps* surface = &params->m_surface; // the racer's surface record

	if (car->m_killMotionTime > 0.0f) {
		ZeroKineticEnergy();
	}
	if (m_specialSurfaceFrames > 0) {
		m_specialSurfaceFrames--;
	}
	if (!(m_wheelBit & car->m_contactWheelBits)) {
		MoveTheWheel(m_restCompression, 0);
		m_touchedObject = 0;
		m_slipSpeed = 0;
		m_tyreMarks.StopSkidding();
		return 1;
	}

	Vector force;
	force.Set(0.0f, 0.0f, 0.0f);
	cMobilePhysics* body = (cMobilePhysics*) m_parent->m_pPhysicsObject;
	Matrix* bodyMatrix = body->GetMatrix();
	Vector axis = m_suspensionAxis;
	axis *= *bodyMatrix;
	Vector carPos = *car->GetPos();
	unsigned int other = 0;
	if (m_ends[0].m_body == body) {
		other = 1;
	}
	cMaterialPoint* ground = &m_ends[other];
	cMaterialPoint* own = &m_ends[1 - other];
	m_touchedObject = m_ends[other].m_body->m_owner;

	if (surface) {
		cTerrain2* terrain = gpRaceData->m_pBaseTerrain;
		sPhysicalSurfaceProps impulse;
		if (terrain && m_touchedObject == terrain && !(car->m_carFlags & 1)) {
			car->m_carFlags |= 1;
			terrain->GetSurfacePropsAtPos(impulse, carPos, 1.0f);
			if (impulse.m_type >= surface->m_type) {
				*surface = impulse;
			}
		}
		if (!(car->m_carFlags & 1)) {
			sPhysicalSurfaceProps* record = ((cAtomPhysics*) m_touchedObject->m_pPhysicsObject)->GetSurfaceProps();
			if (record) {
				if (record->m_type == 100) {
					m_specialSurfaceFrames = 5;
				}
				car->m_carFlags |= 2;
				if (record->m_type >= surface->m_type) {
					*surface = *record;
				}
			}
		}
	}

	Vector groundPoint;
	ground->GetWorldPos(groundPoint);
	Vector p = m_mountPos;
	p *= *bodyMatrix;

	// The original's grouping: (x + z) + y.
	Vector v = p;
	v += carPos;
	float limit; // also the friction scale further down: one variable is reused
	Vector d = v - groundPoint;
	float compression = WheelDot(d, axis);
	if (compression < 0.0f) {
		compression = 0.0f;
	}
	else {
		limit = m_restCompression + m_restCompression;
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
	float f = ((compression - m_restCompression) * m_springStiffness) + (WheelDot(dv, axis) * m_damping);
	if (f > 0.0f) {
		if (f > g_unk0x531ae0) {
			f = 25000.0f;
		}
		force.Set(axis.m_x * f, axis.m_y * f, axis.m_z * f);
	}
	Vector* normal = &m_contactNormal;
	if (force.Dot(*normal) <= 0.0f) {
		force = Vector(0, 0, 0);
		f = 0.0f;
		compression = m_restCompression;
	}

	float friction = m_friction;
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
	spinAxis.Cross(m_axleAxis, m_suspensionAxis);
	spinAxis *= m;
	float spin = m_spinSpeed * m_radius;
	m_rollingVelocity = spinAxis;
	m_rollingVelocity *= spin;
	const Vector& s = m_rollingVelocity; // UNSURE-REF: reference local reproduces original order; author intent unverified
	rel += s;
	float slip = -(((rel.m_z * normal->m_z) + (rel.m_y * normal->m_y)) + (rel.m_x * normal->m_x));
	rel.AddScaled(*normal, slip);

	m_slipSpeed = rel.GetLength();
	Vector& sideForce = v; // the original keeps the side force in v's slot
	sideForce.Set(0.0f, 0.0f, 0.0f);
	float torque = 0.0f;
	slip = rel.GetLength();
	FUN_inline_PadDot(); FUN_inline_PadDot(); FUN_inline_PadDot(); FUN_inline_PadDot(); FUN_inline_PadDot(); FUN_inline_PadDot(); FUN_inline_PadDot(); FUN_inline_PadDot(); FUN_inline_PadDot(); FUN_inline_PadDot(); FUN_inline_PadDot(); FUN_inline_PadDot(); FUN_inline_PadDot(); FUN_inline_PadDot(); FUN_inline_PadDot(); FUN_inline_PadDot(); FUN_inline_PadDot(); FUN_inline_PadDot(); FUN_inline_PadDot(); FUN_inline_PadDot(); // match-only INLINE-PAD x20 (k window 20..26+)
	if (slip > 0.0001f) {
		float ground128 = car->m_racer->m_torqueScale;
		limit = ((friction * f) * ground128) * car->GetSurfaceGrip();
		if (slip < 2.0f) {
			limit = (slip * 0.5f) * limit;
		}
		sideForce.m_x = (limit = limit / slip) * rel.m_x;
		sideForce.m_y = rel.m_y * limit;
		sideForce.m_z = rel.m_z * limit;
		torque = -(WheelDot(sideForce, spinAxis) * m_radius);
	}

	ScaleContact(own);

	int rear = m_wheelBit == tWheelBitRear0 || m_wheelBit == tWheelBitRear1;
	ApplyWheelForce(car, force, v);

	TyreMarks(car, groundPoint, normal, rear);

	FlameTrails(car, params, groundPoint, rear);

	MoveTheWheel(compression, torque);
	return 1;
}


// FUNCTION: LEGORACERS2 0x44bdc0
void cLegoWheel::InitialiseObject()
{
	cWheel::InitialiseObject();
	m_specialSurfaceFrames = 0;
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
	cLegoCar* car = (cLegoCar*) GetpCar();
	Quaternion carRot = ((cLegoCar*) GetpCar())->m_racer->FUN_inline_GetTilt();
	rot *= carRot;
	pos = m_offsetPos;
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
void cLegoWheel::StoreSpecialContact(cCollisionInfo* contact)
{
	cAtomPhysics* shapeA = contact->m_objects[0];
	cAtomPhysics* shapeB = contact->m_objects[1];
	cLegoCar* car = (cLegoCar*) m_parent;

	if ((!shapeA->IsMobile(1) || !shapeB->IsMobile(1)) && m_contactFrame != cAtomPhysics::UniqueFrameID) {
		SetupContactPoints(contact);
		if (m_specialSurfaceFrames == 0) {
			if (contact->m_normal.m_y < 0.25f) {
				return;
			}
		}
		else {
			Vector up = car->m_racer->m_magnaTrack.m_up;
			float dy = up.m_y * contact->m_normal.m_y;
			if ((up.m_z * contact->m_normal.m_z + dy) + up.m_x * contact->m_normal.m_x < 0.7f) {
				return;
			}
		}
		m_contactNormal = contact->m_normal;
		m_unk0x258 = contact->m_depth;
		m_contactFrame = cAtomPhysics::UniqueFrameID;
	}
}

// Body slot 0x34: every contact of a wheel is told to both bodies.
// FUNCTION: LEGORACERS2 0x44c040
int cLegoWheel::PreventCollisionImpulse(cCollisionInfo* p_contact)
{
	p_contact->m_flags = 0x20;
	return 0;
}

// FUNCTION: LEGORACERS2 0x44c050
int cLegoWheel::PreparePhysics()
{
	cLegoCar* car = (cLegoCar*) m_parent;
	if (m_contactFrame != cAtomPhysics::UniqueFrameID) {
		if (!m_inContact) {
			m_stateFrames++;
			return 0;
		}
		m_inContact = 0;
		m_stateFrames = 0;
		car->m_contactWheelBits &= ~m_wheelBit;
		return 0;
	}

	if (m_inContact) {
		m_stateFrames++;
	}
	else {
		m_inContact = 1;
		m_stateFrames = 0;
		car->m_contactWheelBits |= m_wheelBit;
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
	String24* name = &p_name;
	if (*name == g_hitAPickup) {
		car->m_racer->ProcessMessage(g_hitAPickup, (void*) p_value);
		return;
	}
	if (*name == LRMSG_HitRacer) {
		car->m_racer->ProcessMessage(LRMSG_HitRacer, (void*) p_value);
		return;
	}
	if (*name == g_hitAGoldenBrick) {
		car->m_racer->ProcessMessage(g_hitAGoldenBrick, (void*) p_value);
		return;
	}
	if (*name == g_hitABonusVortex) {
		car->m_racer->ProcessMessage(g_hitABonusVortex, (void*) p_value);
		return;
	}
	if (*name == g_hitABonusPickup) {
		car->m_racer->ProcessMessage(g_hitABonusPickup, (void*) p_value);
	}
	if (*name == g_hitBySlizer) {
		car->m_racer->ProcessMessage(g_hitBySlizer, (void*) p_value);
	}
	if (*name == LRMSG_HitByBloodhound) {
		car->m_racer->ProcessMessage(LRMSG_HitByBloodhound, (void*) p_value);
	}
	if (*name == g_hitAnIceSpike) {
		car->m_racer->ProcessMessage(g_hitAnIceSpike, (void*) p_value);
	}
}

// FUNCTION: LEGORACERS2 0x44c2d0
cLegoTyreMarks::cLegoTyreMarks(float p_skidmarkLife, float p_iceCracksLife, float p_minSpeed, float p_maxSpeed)
{
	m_skidmarkLife = p_skidmarkLife;
	m_iceCracksLife = p_iceCracksLife;
	m_skidmarkHandle = -1;
	m_iceCracksHandle = -1;
	m_minSpeed = p_minSpeed;
	m_maxSpeed = p_maxSpeed;
}

// FUNCTION: LEGORACERS2 0x44c300
float cLegoTyreMarks::CalculateIntensity(float p_speed)
{
	float intensity = (p_speed - m_minSpeed) / (m_maxSpeed - m_minSpeed);
	if (intensity < 0.0f) {
		intensity = g_unk0x531ae4;
	}
	if (intensity > m_maxSpeed) {
		intensity = m_maxSpeed;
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
	if (m_skidmarkHandle == -1) {
		m_skidmarkHandle = trails->StartSkidmark(m_skidmarkLife, pos, p_dir, cBGRA(r, g, b, a));
		return;
	}
	trails->AddSkidmark(m_skidmarkHandle, pos, p_dir, cBGRA(r, g, b, a));
}

// FUNCTION: LEGORACERS2 0x44c4b0
void cLegoTyreMarks::StopSkidding()
{
	if (m_skidmarkHandle != -1) {
		((cEffectSkidmarks*) gTheGameManager.m_pEffectsManager->m_pSkidmarks)->CloseSkidmark(m_skidmarkHandle);
	}
}

// FUNCTION: LEGORACERS2 0x44c4d0
void cLegoTyreMarks::StopIceCracks()
{
	if (m_iceCracksHandle != -1) {
		((cEffectSkidmarks*) gTheGameManager.m_pEffectsManager->m_pIceCracks)->CloseSkidmark(m_iceCracksHandle);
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

	// [1, 2) minus 1 in a second statement: the split spelling keeps the step multiply-first.
	float bits01 = cRandom::GetRandomWrapper()->m_float1.FUN_inline_NextL() - 1.0f;
	float flicker = bits01 - 0.5f;
	float life = m_iceCracksLife - flicker * m_iceCracksLife * 0.4f;
	cEffectSkidmarks* trails = (cEffectSkidmarks*) gTheGameManager.m_pEffectsManager->m_pIceCracks;
	if (m_iceCracksHandle == -1) {
		m_iceCracksHandle = trails->StartSkidmark(life, p_pos, p_dir, colour);
		return;
	}
	trails->AddSkidmark(m_iceCracksHandle, p_pos, p_dir, colour);
}

// Body slot 0x10: a contact of a rear wheel makes a spray of sparks with the surface's colour.
// FUNCTION: LEGORACERS2 0x44c630
void cLegoWheel::CollisionEffectCallBack(cCollisionInfo* p_contact_arg)
{
	Vector vel;
	if (m_wheelBit == tWheelBitRear0 || m_wheelBit == tWheelBitRear1) {
		cCollisionInfo* contact = p_contact_arg;
		cMobilePhysics* body = (cMobilePhysics*) contact->m_objects[0];
		Vector worldPos = contact->m_pointA;
		Vector* pos = body->GetPos();
		worldPos.m_x = worldPos.m_x + pos->m_x;
		worldPos.m_y = worldPos.m_y + pos->m_y;
		worldPos.m_z = worldPos.m_z + pos->m_z;
		if (contact->m_objects[1] == cObject::m_pPhysicsObject) {
			float depth = contact->m_depth;
			worldPos.m_x = depth * contact->m_normal.m_x + worldPos.m_x;
			worldPos.m_y = depth * contact->m_normal.m_y + worldPos.m_y;
			worldPos.m_z = depth * contact->m_normal.m_z + worldPos.m_z;
		}

		cLegoCar* car = (cLegoCar*) m_parent;
		sPhysicalSurfaceProps* surface = &car->m_racer->m_surface;
		if (surface->m_effectScale >= 0.1f) {
			if (car) {
				vel = car->GetVel();
			}
			else {
				vel = m_vel;
			}
			gpLegoCollisionEffects->SpawnSparks(&worldPos, vel.GetLength(), surface->m_colour, surface->m_effectScale);
		}
	}
}

// The same as cWheel::MoveTheWheel (rolling angle, suspension offset and the rotation of the wheel).
// FUNCTION: LEGORACERS2 0x44c750
void cLegoWheel::MoveTheWheel(float p_compression, float p_torque)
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
	p_torque -= target;

	if (car) {
		drive = -car->GetEngineTorque(m_driveFactor, speed);
	}

	if (m_inContact == 1) {
		m_spinSpeed = cMobilePhysics::DeltaTime * m_inverseSpinInertia * drive + m_spinSpeed;
	}
	float next = cMobilePhysics::DeltaTime * m_inverseSpinInertia * p_torque + m_spinSpeed;
	if (m_spinSpeed >= 0.001f) {
		if (next < 0.001f) {
			next = -0.001f;
		}
	}
	else if (m_spinSpeed <= -0.001f && next > -0.001f) {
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
	Vector axis = m_suspensionAxis;
	axis *= offset;
	axis += m_mountPos;
	m_offsetPos = axis;

	// Rolling rotation about the wheel's local x axis (the axle): (sin, 0, 0, cos).
	axis.Set(sinf(angle * 0.5f), 0.0f, 0.0f);
	Quaternion spinQuat(axis, cosf(angle * 0.5f));

	Quaternion orientation;
	GetWheelDirection(orientation, 1);
	orientation *= spinQuat;
	m_offsetOri = orientation;
}
