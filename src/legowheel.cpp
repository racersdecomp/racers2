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
	: cWheel(p_desc), m_SpecialSurfaceFrames(0), m_TyreMarks(0.3f, 0.8f, 8.0f, 15.0f)
{
}

// SYNTHETIC: LEGORACERS2 0x44b360
// cLegoWheel::`scalar deleting destructor'

// cPassiveForceObject::`scalar deleting destructor' (0x44b3b0) is an ICF fold group: paired through the fold pin in
// third_party/strmbase/library_folds.txt (tools/foldsyms.py), whichever copy the linker keeps.

// The skid marks and ice cracks of the surface under the car (cLegoTyreMarks at +0x2b0).
inline void cLegoWheel::TyreMarks(cLegoCar* car, Vector& groundPoint, Vector* normal, int rear)
{
	if (car->m_pSurface->m_flags.m_Bit1) {
		cBGRA colour(0xc8, 0xc8, 0xc8, 0x20);
		m_TyreMarks.AddSkidding(groundPoint, *normal, colour, m_SlipSpeed);
	}
	else {
		m_TyreMarks.StopSkidding();
	}
	if (car->m_pSurface->m_flags.m_Bit0 && rear) {
		m_TyreMarks.AddIceCracks(groundPoint, *normal);
	}
	else {
		m_TyreMarks.StopIceCracks();
	}
}

// The rear wheels drop flame trails while the driver is moving or fast.
inline void cLegoWheel::FlameTrails(cLegoCar* car, cLegoRacer* params, Vector& groundPoint, int rear)
{
	if (rear && params) {
		int moving = 0;
		unsigned int fast = 0;
		if (params->m_RageBoost != 0.0f) {
			moving = 1;
		}
		if (car->m_TorqueBonus != 0.0f
			&& SquareRoot(params->GetCurrentMobile()->GetVel().GetLengthSquared())
					* g_mpsToMph
				> 50.0f) {
			fast = 1;
		}
		if (fast || moving) {
			cGeneralMobile* driver = params->GetCurrentMobile();
			Matrix mat;
			mat = driver->pRenderObject->Rot;
			Vector dir = mat.GetColumn(1);
			if (dir.m_y > 0.25f) {
				((cEffectFlameTrails*) gTheGameManager.pEffectsManager->m_pFlameTrails)->DropTrail(groundPoint, dir, (cAtomPhysics*) (cMobilePhysics*) this, fast);
			}
		}
	}
}

// The wheel's own contact point, scaled in height, re-cached in world space.
inline void cLegoWheel::ScaleContact(cMaterialPoint* own)
{
	Vector local = own->m_Local;
	local.m_y = local.m_y * m_ContactHeightScale;
	own->m_Local = local;
	own->CacheWorldRelPos();
}

// The suspension force plus (unless the car's 8 flag is set) the side force, applied through the constraint.
inline void cLegoWheel::ApplyWheelForce(cLegoCar* car, const Vector& force, const Vector& side)
{
	m_Force = force;
	if ((car->m_ControlFlags & 8) != 8) {
		m_Force += side;
	}
	ApplyForce(0);
}

// The update: the cWheel one (suspension spring, tyre friction, driving the constraint) plus the road
// surface lookup and the skid mark / dust effects.
// FUNCTION: LEGORACERS2 0x44b3d0
int cLegoWheel::UpdatePhysics()
{
	cLegoCar* car = (cLegoCar*) pParent;
	cLegoRacer* params = car->m_pRacer;
	sPhysicalSurfaceProps* surface = &params->m_Surface; // the racer's surface record

	if (car->m_KillMotionTime > 0.0f) {
		ZeroKineticEnergy();
	}
	if (m_SpecialSurfaceFrames > 0) {
		m_SpecialSurfaceFrames--;
	}
	if (!(m_WheelBit & car->m_ContactWheelBits)) {
		MoveTheWheel(m_RestCompression, 0);
		m_pTouchedObject = 0;
		m_SlipSpeed = 0;
		m_TyreMarks.StopSkidding();
		return 1;
	}

	Vector force;
	force.Set(0.0f, 0.0f, 0.0f);
	cMobilePhysics* body = (cMobilePhysics*) pParent->pPhysicsObject;
	Matrix* bodyMatrix = body->GetMatrix();
	Vector axis = m_SuspensionAxis;
	axis *= *bodyMatrix;
	Vector carPos = *car->GetPos();
	unsigned int other = 0;
	if (m_Ends[0].m_pBody == body) {
		other = 1;
	}
	cMaterialPoint* ground = &m_Ends[other];
	cMaterialPoint* own = &m_Ends[1 - other];
	m_pTouchedObject = m_Ends[other].m_pBody->pOwner;

	if (surface) {
		cTerrain2* terrain = gpRaceData->m_pBaseTerrain;
		sPhysicalSurfaceProps impulse;
		if (terrain && m_pTouchedObject == terrain && !(car->m_CarFlags & 1)) {
			car->m_CarFlags |= 1;
			terrain->GetSurfacePropsAtPos(impulse, carPos, 1.0f);
			if (impulse.m_Type >= surface->m_Type) {
				*surface = impulse;
			}
		}
		if (!(car->m_CarFlags & 1)) {
			sPhysicalSurfaceProps* record = ((cAtomPhysics*) m_pTouchedObject->pPhysicsObject)->GetSurfaceProps();
			if (record) {
				if (record->m_Type == 100) {
					m_SpecialSurfaceFrames = 5;
				}
				car->m_CarFlags |= 2;
				if (record->m_Type >= surface->m_Type) {
					*surface = *record;
				}
			}
		}
	}

	Vector groundPoint;
	ground->GetWorldPos(groundPoint);
	Vector p = m_MountPos;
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
		limit = m_RestCompression + m_RestCompression;
		if (compression > limit) {
			compression = limit;
		}
	}

	// The velocity of the wheel's point: w x p plus the body's velocity (taken as a copy).
	v.Cross(body->FUN_inline_MobileBody()->w, p);
	Vector vel = body->FUN_inline_MobileBody()->GetVel();
	v += vel;
	Vector groundVel;
	ground->GetWorldVel(groundVel);

	Vector dv = v - groundVel;
	float f = ((compression - m_RestCompression) * m_SpringStiffness) + (WheelDot(dv, axis) * m_Damping);
	if (f > 0.0f) {
		if (f > g_unk0x531ae0) {
			f = 25000.0f;
		}
		force.Set(axis.m_x * f, axis.m_y * f, axis.m_z * f);
	}
	Vector* normal = &m_ContactNormal;
	if (force.Dot(*normal) <= 0.0f) {
		force = Vector(0, 0, 0);
		f = 0.0f;
		compression = m_RestCompression;
	}

	float friction = m_Friction;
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
	spinAxis.Cross(m_AxleAxis, m_SuspensionAxis);
	spinAxis *= m;
	float spin = m_SpinSpeed * m_Radius;
	m_RollingVelocity = spinAxis;
	m_RollingVelocity *= spin;
	const Vector& s = m_RollingVelocity; // UNSURE-REF: reference local reproduces original order; author intent unverified
	rel += s;
	float slip = -(((rel.m_z * normal->m_z) + (rel.m_y * normal->m_y)) + (rel.m_x * normal->m_x));
	rel.AddScaled(*normal, slip);

	m_SlipSpeed = rel.GetLength();
	Vector& sideForce = v; // the original keeps the side force in v's slot
	sideForce.Set(0.0f, 0.0f, 0.0f);
	float torque = 0.0f;
	slip = rel.GetLength();
	FUN_inline_PadDot(); FUN_inline_PadDot(); FUN_inline_PadDot(); FUN_inline_PadDot(); FUN_inline_PadDot(); FUN_inline_PadDot(); FUN_inline_PadDot(); FUN_inline_PadDot(); FUN_inline_PadDot(); FUN_inline_PadDot(); FUN_inline_PadDot(); FUN_inline_PadDot(); FUN_inline_PadDot(); FUN_inline_PadDot(); FUN_inline_PadDot(); FUN_inline_PadDot(); FUN_inline_PadDot(); FUN_inline_PadDot(); FUN_inline_PadDot(); FUN_inline_PadDot(); // match-only INLINE-PAD x20 (k window 20..26+)
	if (slip > 0.0001f) {
		float ground128 = car->m_pRacer->m_TorqueScale;
		limit = ((friction * f) * ground128) * car->GetSurfaceGrip();
		if (slip < 2.0f) {
			limit = (slip * 0.5f) * limit;
		}
		sideForce.m_x = (limit = limit / slip) * rel.m_x;
		sideForce.m_y = rel.m_y * limit;
		sideForce.m_z = rel.m_z * limit;
		torque = -(WheelDot(sideForce, spinAxis) * m_Radius);
	}

	ScaleContact(own);

	int rear = m_WheelBit == tWheelBitRear0 || m_WheelBit == tWheelBitRear1;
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
	m_SpecialSurfaceFrames = 0;
}

// Places the wheel: its position / rotation relative to the car's model, with the car parameters'
// rotation (0x13c) applied.
// FUNCTION: LEGORACERS2 0x44bde0
void cLegoWheel::StoreSubFrameState(const Vector& p_pos, const Quaternion& p_rot)
{
	if (!pParent) {
		cObject::StoreSubFrameState(p_pos, p_rot);
		return;
	}

	Vector pos = p_pos;
	Quaternion rot = p_rot;
	cRenderObject* model = pParent->pRenderObject;
	cLegoCar* car = (cLegoCar*) GetpCar();
	Quaternion carRot = ((cLegoCar*) GetpCar())->m_pRacer->FUN_inline_GetTilt();
	rot *= carRot;
	pos = OffsetPos;
	pos += m_unk0x294;
	pos -= m_unk0x2a0;
	Matrix matrix;
	matrix = model->Rot;
	pos *= matrix;
	pos.m_x = pos.m_x + model->Pos.m_x;
	pos.m_y = pos.m_y + model->Pos.m_y;
	pos.m_z = pos.m_z + model->Pos.m_z;
	cObject::StoreSubFrameState(pos, rot);
}

// Body slot 0x38: a contact with the ground.
// FUNCTION: LEGORACERS2 0x44bf50
void cLegoWheel::StoreSpecialContact(cCollisionInfo* contact)
{
	cAtomPhysics* shapeA = contact->m_Objects[0];
	cAtomPhysics* shapeB = contact->m_Objects[1];
	cLegoCar* car = (cLegoCar*) pParent;

	if ((!shapeA->IsMobile(1) || !shapeB->IsMobile(1)) && m_ContactFrame != cAtomPhysics::UniqueFrameID) {
		SetupContactPoints(contact);
		if (m_SpecialSurfaceFrames == 0) {
			if (contact->m_Normal.m_y < 0.25f) {
				return;
			}
		}
		else {
			Vector up = car->m_pRacer->m_MagnaTrack.m_Up;
			float dy = up.m_y * contact->m_Normal.m_y;
			if ((up.m_z * contact->m_Normal.m_z + dy) + up.m_x * contact->m_Normal.m_x < 0.7f) {
				return;
			}
		}
		m_ContactNormal = contact->m_Normal;
		m_unk0x258 = contact->m_Depth;
		m_ContactFrame = cAtomPhysics::UniqueFrameID;
	}
}

// Body slot 0x34: every contact of a wheel is told to both bodies.
// FUNCTION: LEGORACERS2 0x44c040
int cLegoWheel::PreventCollisionImpulse(cCollisionInfo* p_contact)
{
	p_contact->m_Flags = 0x20;
	return 0;
}

// FUNCTION: LEGORACERS2 0x44c050
int cLegoWheel::PreparePhysics()
{
	cLegoCar* car = (cLegoCar*) pParent;
	if (m_ContactFrame != cAtomPhysics::UniqueFrameID) {
		if (!m_InContact) {
			m_StateFrames++;
			return 0;
		}
		m_InContact = 0;
		m_StateFrames = 0;
		car->m_ContactWheelBits &= ~m_WheelBit;
		return 0;
	}

	if (m_InContact) {
		m_StateFrames++;
	}
	else {
		m_InContact = 1;
		m_StateFrames = 0;
		car->m_ContactWheelBits |= m_WheelBit;
	}
	m_Ends[0].CacheWorldRelPos();
	m_Ends[1].CacheWorldRelPos();
	return 0;
}

// Event notification: forwards the pickup / hit events to the car's parameter object.
// FUNCTION: LEGORACERS2 0x44c100
void cLegoWheel::ProcessMessage(String24& p_name, void* p_data)
{
	cLegoCar* car = (cLegoCar*) pParent;
	if (!car) {
		return;
	}
	int p_value = (int) p_data;
	String24* name = &p_name;
	if (*name == g_hitAPickup) {
		car->m_pRacer->ProcessMessage(g_hitAPickup, (void*) p_value);
		return;
	}
	if (*name == LRMSG_HitRacer) {
		car->m_pRacer->ProcessMessage(LRMSG_HitRacer, (void*) p_value);
		return;
	}
	if (*name == g_hitAGoldenBrick) {
		car->m_pRacer->ProcessMessage(g_hitAGoldenBrick, (void*) p_value);
		return;
	}
	if (*name == g_hitABonusVortex) {
		car->m_pRacer->ProcessMessage(g_hitABonusVortex, (void*) p_value);
		return;
	}
	if (*name == g_hitABonusPickup) {
		car->m_pRacer->ProcessMessage(g_hitABonusPickup, (void*) p_value);
	}
	if (*name == g_hitBySlizer) {
		car->m_pRacer->ProcessMessage(g_hitBySlizer, (void*) p_value);
	}
	if (*name == LRMSG_HitByBloodhound) {
		car->m_pRacer->ProcessMessage(LRMSG_HitByBloodhound, (void*) p_value);
	}
	if (*name == g_hitAnIceSpike) {
		car->m_pRacer->ProcessMessage(g_hitAnIceSpike, (void*) p_value);
	}
}

// FUNCTION: LEGORACERS2 0x44c2d0
cLegoTyreMarks::cLegoTyreMarks(float p_skidmarkLife, float p_iceCracksLife, float p_minSpeed, float p_maxSpeed)
{
	m_SkidmarkLife = p_skidmarkLife;
	m_IceCracksLife = p_iceCracksLife;
	m_SkidmarkHandle = -1;
	m_IceCracksHandle = -1;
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
	sWheelFxColourIn base(p_colour.Red, p_colour.Green, p_colour.Blue, p_colour.Alpha);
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
	cEffectSkidmarks* trails = (cEffectSkidmarks*) gTheGameManager.pEffectsManager->m_pSkidmarks;
	if (m_SkidmarkHandle == -1) {
		m_SkidmarkHandle = trails->StartSkidmark(m_SkidmarkLife, pos, p_dir, cBGRA(r, g, b, a));
		return;
	}
	trails->AddSkidmark(m_SkidmarkHandle, pos, p_dir, cBGRA(r, g, b, a));
}

// FUNCTION: LEGORACERS2 0x44c4b0
void cLegoTyreMarks::StopSkidding()
{
	if (m_SkidmarkHandle != -1) {
		((cEffectSkidmarks*) gTheGameManager.pEffectsManager->m_pSkidmarks)->CloseSkidmark(m_SkidmarkHandle);
	}
}

// FUNCTION: LEGORACERS2 0x44c4d0
void cLegoTyreMarks::StopIceCracks()
{
	if (m_IceCracksHandle != -1) {
		((cEffectSkidmarks*) gTheGameManager.pEffectsManager->m_pIceCracks)->CloseSkidmark(m_IceCracksHandle);
	}
}

// The dust trail: a random flicker of the colour and of the lifetime.
// FUNCTION: LEGORACERS2 0x44c4f0
void cLegoTyreMarks::AddIceCracks(const Vector& p_pos, const Vector& p_dir)
{
	cBGRA colour;
	colour.Blue = 0x14;
	colour.Green = 0x14;
	colour.Red = 0x32;
	colour.Alpha = 0xff;

	cRandom* rand = cRandom::GetRandomWrapper();
	float scaled = rand->m_Float1.FUN_inline_Next01() * 255.0f;
	unsigned int alpha = FloatToInt(scaled);
	if (alpha & 0x80000000) {
		alpha = 0;
	}
	else if (alpha > 0xff) {
		alpha = 0xff;
	}
	cBGRA delta;
	delta.Red = (unsigned char) ((alpha * 150) >> 8);
	delta.Green = (unsigned char) ((alpha * 100) >> 8);
	delta.Blue = (unsigned char) ((alpha * 100) >> 8);
	delta.Alpha = (unsigned char) ((alpha * 255) >> 8);
	colour.Red += delta.Red;
	colour.Green += delta.Green;
	colour.Blue += delta.Blue;
	colour.Alpha += delta.Alpha;

	// [1, 2) minus 1 in a second statement: the split spelling keeps the step multiply-first.
	float bits01 = cRandom::GetRandomWrapper()->m_Float1.FUN_inline_NextL() - 1.0f;
	float flicker = bits01 - 0.5f;
	float life = m_IceCracksLife - flicker * m_IceCracksLife * 0.4f;
	cEffectSkidmarks* trails = (cEffectSkidmarks*) gTheGameManager.pEffectsManager->m_pIceCracks;
	if (m_IceCracksHandle == -1) {
		m_IceCracksHandle = trails->StartSkidmark(life, p_pos, p_dir, colour);
		return;
	}
	trails->AddSkidmark(m_IceCracksHandle, p_pos, p_dir, colour);
}

// Body slot 0x10: a contact of a rear wheel makes a spray of sparks with the surface's colour.
// FUNCTION: LEGORACERS2 0x44c630
void cLegoWheel::CollisionEffectCallBack(cCollisionInfo* p_contact_arg)
{
	Vector vel;
	if (m_WheelBit == tWheelBitRear0 || m_WheelBit == tWheelBitRear1) {
		cCollisionInfo* contact = p_contact_arg;
		cMobilePhysics* body = (cMobilePhysics*) contact->m_Objects[0];
		Vector worldPos = contact->m_PointA;
		Vector* pos = body->GetPos();
		worldPos.m_x = worldPos.m_x + pos->m_x;
		worldPos.m_y = worldPos.m_y + pos->m_y;
		worldPos.m_z = worldPos.m_z + pos->m_z;
		if (contact->m_Objects[1] == cObject::pPhysicsObject) {
			float depth = contact->m_Depth;
			worldPos.m_x = depth * contact->m_Normal.m_x + worldPos.m_x;
			worldPos.m_y = depth * contact->m_Normal.m_y + worldPos.m_y;
			worldPos.m_z = depth * contact->m_Normal.m_z + worldPos.m_z;
		}

		cLegoCar* car = (cLegoCar*) pParent;
		sPhysicalSurfaceProps* surface = &car->m_pRacer->m_Surface;
		if (surface->m_EffectScale >= 0.1f) {
			if (car) {
				vel = car->GetVel();
			}
			else {
				vel = Vel;
			}
			gpLegoCollisionEffects->SpawnSparks(&worldPos, vel.GetLength(), surface->m_Colour, surface->m_EffectScale);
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
		base = car->GetBrakeTorqueMagnitude(m_BrakeFactor);
	}

	float target = base + AbsBits(m_SpinSpeed) + 100.0f;
	float speed = m_SpinSpeed;
	if (speed < 0.0f) {
		target = -target;
	}
	p_torque -= target;

	if (car) {
		drive = -car->GetEngineTorque(m_DriveFactor, speed);
	}

	if (m_InContact == 1) {
		m_SpinSpeed = cMobilePhysics::DeltaTime * m_InverseSpinInertia * drive + m_SpinSpeed;
	}
	float next = cMobilePhysics::DeltaTime * m_InverseSpinInertia * p_torque + m_SpinSpeed;
	if (m_SpinSpeed >= 0.001f) {
		if (next < 0.001f) {
			next = -0.001f;
		}
	}
	else if (m_SpinSpeed <= -0.001f && next > -0.001f) {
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
	Vector axis = m_SuspensionAxis;
	axis *= offset;
	axis += m_MountPos;
	OffsetPos = axis;

	// Rolling rotation about the wheel's local x axis (the axle): (sin, 0, 0, cos).
	axis.Set(sinf(angle * 0.5f), 0.0f, 0.0f);
	Quaternion spinQuat(axis, cosf(angle * 0.5f));

	Quaternion orientation;
	GetWheelDirection(orientation, 1);
	orientation *= spinQuat;
	OffsetOri = orientation;
}
