#include "speedconv.h"
#include "gamestatics.h"
#include "startlights.h"
#include "carai.h"

#include "aisupervisor.h"
#include "maths.h"
#include <math.h>
#include "legocar.h"
#include "tornado.h"

#include "inputstate.h"
#include "cutscene.h"
#include "pickup.h"
#include "mathmacros.h"
#include "random.h"
#include "eventnames.h"
#include "gamemanager.h"
#include "checkpoint.h"
#include "racemanager.h"
#include "minifig.h"
#include "camera.h"





// Unit 0x455ae0 - 0x4597b0. 0x455ae0 / 0x455af0 are the maths.h initialiser; 0x455b00 .. 0x455c50
// are the dynamic initialisers of the globals below.

// GLOBAL: LEGORACERS2 0x53205c
static const float k_unk0x53205c = 0.05f;

// GLOBAL: LEGORACERS2 0x532068
static const float k_unk0x532068 = 0.9f;

// GLOBAL: LEGORACERS2 0x532070
static const float k_unk0x532070 = 0.3f;

// GLOBAL: LEGORACERS2 0x532074
static const float k_unk0x532074 = 1.5f;

// GLOBAL: LEGORACERS2 0x532078
static const float k_unk0x532078 = 0.21f;

// GLOBAL: LEGORACERS2 0x53207c
static const float k_unk0x53207c = 4.0f;

// GLOBAL: LEGORACERS2 0x532080
static const float k_unk0x532080 = 0.6f;

// GLOBAL: LEGORACERS2 0x532084
static const float k_unk0x532084 = 1.0f;

// GLOBAL: LEGORACERS2 0x532088
static const float k_unk0x532088 = 10.0f;

// GLOBAL: LEGORACERS2 0x53208c
static const float k_unk0x53208c = 10.0f;

// GLOBAL: LEGORACERS2 0x532090
static const float k_unk0x532090 = 20.0f;

// GLOBAL: LEGORACERS2 0x532094
static const float k_unk0x532094 = 35.0f;

// GLOBAL: LEGORACERS2 0x532098
static const float k_unk0x532098 = 15.0f;

// GLOBAL: LEGORACERS2 0x53209c
static const float k_unk0x53209c = 25.0f;

// GLOBAL: LEGORACERS2 0x5320a0
static const float k_unk0x5320a0 = 60.0f;

// GLOBAL: LEGORACERS2 0x5320a4
static const float k_unk0x5320a4 = 26.0f;

// GLOBAL: LEGORACERS2 0x5320a8
static const float k_unk0x5320a8 = 10.0f;

// GLOBAL: LEGORACERS2 0x5320ac
static const float k_unk0x5320ac = 6.0f;

// GLOBAL: LEGORACERS2 0x5320b0
static const float k_unk0x5320b0 = 4096.0f;

// GLOBAL: LEGORACERS2 0x532208
static const float k_unk0x532208 = 0.014285714f;

// GLOBAL: LEGORACERS2 0x5320b4
static const float k_unk0x5320b4 = 0.1f;

// GLOBAL: LEGORACERS2 0x5320b8
static const int PerceptPriority[6] = {tAIDataPickup, tAIDataCheckpoint, tAIDataRacerCar,
	tAIDataWeapon, tAIDataWalker, tAIDataObstacle};

// Per-car AI tuning (rows for cars 1 to 8, five floats each; indexed by the car's number).
// rt7, REAL BUG: we had only the first 3 rows, so cars 4 - 8 read whatever followed (standalone exe only: the
// hook harness redirects the table to the original's): the standalone race's first divergence (frame 1238).
// GLOBAL: LEGORACERS2 0x5320d0
static const float AIProfiles[8][5] = {
	{0.9f, 0.9f, 0.9f, 0.9f, 0.9f},
	{0.3f, 0.8f, 0.6f, 0.9f, 0.9f},
	{0.4f, 0.8f, 0.6f, 0.8f, 0.6f},
	{0.9f, 0.5f, 0.2f, 0.4f, 0.5f},
	{0.8f, 0.4f, 0.6f, 0.8f, 0.8f},
	{0.9f, 0.3f, 0.6f, 0.6f, 0.6f},
	{0.8f, 0.8f, 0.8f, 0.8f, 0.8f},
	{0.6f, 0.9f, 0.8f, 0.8f, 0.8f},
};

// UNSURE-NAME
// GLOBAL: LEGORACERS2 0x56f7c8
static float g_nearCarRangeSq = k_unk0x5320ac * k_unk0x5320ac;

// GLOBAL: LEGORACERS2 0x56f7dc
static float PickupMaxDotP = (float) cos((float) (g_pi * 0.0055555557f) * 20.0f);

// VTABLE: LEGORACERS2 0x532170
class cRegisterCarAIObject : public cObjectFactory {
public:
	cRegisterCarAIObject(const char* p_name) : cObjectFactory(p_name) {}
	// FUNCTION: LEGORACERS2 0x455c70
	virtual cObject* MakeGameObj(int p_unused, void* p_desc) { return new cCarAIObject((sObjectDesc*) p_desc); }
};

// GLOBAL: LEGORACERS2 0x56f7e0
cRegisterCarAIObject g_carAIObjectFactory = cRegisterCarAIObject("cCarAIObject");

// GLOBAL: LEGORACERS2 0x543590
cObjectFactory* g_unk0x543590 = &g_carAIObjectFactory;

// GLOBAL: LEGORACERS2 0x56f818
int cCarAIObject::RefCount = 0;

// FUNCTION: LEGORACERS2 0x455ca0
cCarAIObject::cCarAIObject(sObjectDesc* p_desc) : cLegoAIObject(p_desc)
{
	m_unk0x2a8 = ++RefCount;
}

// FUNCTION: LEGORACERS2 0x455d60 FOLDED
void cCarAIObject::InitialiseObject()
{
	cObject::InitialiseObject();
	ResetObject();
}

// An object is a car when the type byte in its flags is 3.
static inline int IsCar(cObject* p_object)
{
	return (char) p_object->GetControl().GetAIData() == tAIDataRacerCar;
}

// The racer that drives a mobile: a car has it directly; otherwise the mobile is the on-foot figure's skeleton
// (cLegoSkeleton), whose minifig holds the racer.
static inline cLegoRacer* Driver(cGeneralMobile* p_car)
{
	if (!IsCar(p_car)) {
		return ((cLegoSkeleton*) p_car)->m_miniFig->m_racer;
	}
	return ((cLegoCar*) p_car)->m_racer;
}

// One value of a car's tuning row, read through a float-returning getter: the original copies the plain values
// with fld / fstp (a plain `row[1]` copy is an integer move) and indexes the table from the car number each time.
static inline float AIParam(int p_car, int p_i)
{
	return AIProfiles[p_car - 1][p_i];
}

// FUNCTION: LEGORACERS2 0x455d80
void cCarAIObject::ResetObject()
{
	if (IsCar(m_car)) {
		m_unk0x324 = ((cLegoCar*) m_car)->m_racer->m_racerType == tRacerTypeDinoBoss;
	}
	m_radiusSq = 2100.0f;
	if (m_supervisor->m_count > 0) {
		m_section = m_supervisor->m_sections[0];
		m_quad = 0;
	}
	// Store order follows PS2 cCarAIObject::ResetObject; VC6 hoists the constant stores itself.
	float f = k_unk0x5320a0 * 0.5f;
	float scaled = f * gpRaceData->m_currentDifficulty; // named: c2 folds f * x + f into (x + 1) * f
	m_maxSpeed = scaled + f;
	m_unk0x2c8 = tCarAIStateWaiting;
	m_unk0x2c0 = 10000.0f;
	m_dir = Vector(0.0f, 0.0f, 1.0f);
	m_unk0x2b0 = 1;
	m_unk0x2ac = 0;
	m_unk0x2cc = 0.0f;
	m_unk0x2ec = Vector(0.0f, 0.0f, 0.0f);
	m_unk0x2d8 = 0.0f;
	m_unk0x2c4 = 0.0f;
	m_unk0x2e0 = 0.0f;
	m_unk0x2d0 = 0.0f;
	m_unk0x2dc = 0;
	m_unk0x2e4 = 0.0f;
	m_unk0x2e8 = 0.0f;
	m_unk0x2d4 = 0.0f;
	m_unk0x2b8 = 0;
	m_locked = 1;
	m_unk0x304 = 0;
	m_aiReachedTarget = 1;
	m_saveTimer = 0.0f;
	m_unk0x30c = 0.0f;
	m_unk0x310 = 10001.0f;
	m_unk0x314 = 0.0f;
	m_unk0x31c = 0;
	m_unk0x320 = 10000.0f;
	m_unk0x318 = 0;
	m_hasSaved2 = 0;
	m_reverseCount = 0;
	m_target = 0;
	m_unk0x328 = 0;
	m_tick = m_unk0x2a8;
	sAINear* entry = m_near;
	for (; entry != m_near + 32; entry++) {
		entry->m_dist = 0;
		entry->m_dot = 0;
		entry->m_body = 0;
	}
	m_nearCount = 0;
	int p = m_unk0x2a8;
	m_skill = AIParam(p, 0) * gpRaceData->m_currentDifficulty;
	m_unk0x244 = AIParam(p, 1);
	m_unk0x248 = AIParam(p, 2);
	m_powerSkill = AIParam(p, 3) * gpRaceData->m_currentDifficulty;
	m_unk0x250 = AIParam(p, 4);
	m_input.m_d[0] = 0;
	m_input.m_d[1] = 0;
	m_input.SetBit0(0);
	m_input.SetBit1(0);
	m_input.SetBit2(0);
	Vector* position = m_car->GetPos();
	m_savedPos = *position;
	m_unk0x2f8 = *position;
	m_savedRot = *m_car->GetRot();
}

// FUNCTION: LEGORACERS2 0x456010
void cCarAIObject::StartSequenceInitiated()
{
	float base = RS_PowerWindowTime + RS_PowerWindowTime;
	cRandom* random = cRandom::GetRandomWrapper();
	float roll = random->FUN_inline_RandFloat();
	if (roll < m_powerSkill) {
		cRandom* random2 = cRandom::GetRandomWrapper();
		float jitter;
		if (random2->m_unk0x48 == 0) {
			jitter = -1.0f;
		}
		else {
			// `* 2.0f` (emitted as fadd st,st) rather than `g + g`: one arithmetic node less, which sets
			// the RNG imul operand tie (matching_rules X15).
			cRandqfloat* stream = &random2->m_float0;
			jitter = stream->FUN_inline_Next01() * 2.0f - 1.0f;
		}
		m_unk0x2c0 = RS_PowerStepTime * jitter + base;
		m_unk0x320 = k_unk0x53208c;
		return;
	}
	m_unk0x2c0 = RS_PowerStepTime + base;
	m_unk0x320 = k_unk0x53208c;
}

// Whether the car is NOT driven by this AI (the driver's control type, +0x68, is not tRacerControlComputer); cars of the
// player have the driver directly, others through +0x39c. The compare is in each arm: the original's two arms each
// clear the setne register and tail-merge into one `cmp eax, 2; setne bl`.
static inline int NotDriven(cGeneralMobile* p_car)
{
	if (IsCar(p_car)) {
		return ((cLegoCar*) p_car)->m_racer->m_racerControl != tRacerControlComputer;
	}
	return ((cLegoSkeleton*) p_car)->m_miniFig->m_racer->m_racerControl != tRacerControlComputer;
}


// FUNCTION: LEGORACERS2 0x4560f0
int cCarAIObject::UpdateObject(float p_time)
{
	cLegoCar* car = (cLegoCar*) m_car;
	m_input.m_d[0] = 0;
	m_input.m_d[1] = 0;
	m_input.m_buttons[1] = 0;
	m_input.m_buttons[0] = 0;
	int other = NotDriven(car);
	if (m_unk0x324 != 0) {
		m_unk0x31c += p_time;
		if (m_unk0x31c > m_unk0x320) {
			MrHatesHatesYouAll();
		}
	}
	m_unk0x2d4 += p_time;
	m_saveTimer = m_saveTimer - p_time;
	if (m_saveTimer < 0.0f) {
		unsigned int flags = 0;
		int mode = 0;
		if (IsCar(m_car)) {
			mode = ((cLegoCar*) m_car)->m_wheelsOnGround;
			flags = ((cLegoCar*) m_car)->m_racer->m_racerFlags & 4;
		}
		if (mode == 4 && !flags) {
			if (gTheGameManager.m_gameState != tGSRace) {
				Matrix* matrix = m_car->GetMatrix();
				// Matrix column 1, element by element (like `facing` below).
				Vector up;
				float ux = matrix->m_m[0][1];
				up.m_x = ux;
				float uy = matrix->m_m[1][1];
				up.m_y = uy;
				float uz = matrix->m_m[2][1];
				up.m_z = uz;
				up.Normalise();
				if (up.Dot(Vector(0.0f, 1.0f, 0.0f)) > 0.95f) {
					m_savedPos = *m_car->GetPos();
					m_savedRot = *m_car->GetRot();
				}
			}
			else {
				sAIQuadRec* node = &m_section->m_quads[m_quad];
				m_savedPos = node->m_pos;
				Vector dir = node->m_dir;
				if (m_unk0x2b0 == 0) {
					dir.m_x = -dir.m_x;
					dir.m_y = -dir.m_y;
					dir.m_z = -dir.m_z;
				}
				m_savedRot.CreateLineOfSightOri(dir, Vector(0.0f, 0.0f, 0.0f), Vector(0.0f, 1.0f, 0.0f), 0);
			}
			m_saveTimer = 2.0f;
		}
	}
	if (++m_tick & 1) {
		Matrix* matrix = m_car->GetMatrix();
		Vector facing;
		float fx = matrix->m_m[0][2];
		facing.m_x = fx;
		float fy = matrix->m_m[1][2];
		facing.m_y = fy;
		float fz = matrix->m_m[2][2];
		facing.m_z = fz;
		Vector& velocity = m_unk0x2ec; // UNSURE-REF: reference local reproduces original order; author intent unverified
		velocity = m_car->GetVel();
		if (velocity.GetLengthSquared() < 0.0001f) {
			m_unk0x2cc = 0.0f;
		}
		else {
			float speed = velocity.Normalise();
			facing = velocity;
			m_unk0x2cc = speed;
		}
		if (m_supervisor->m_count > 0 && m_section != 0) {
			m_lastSection = m_section;
			m_lastQuad = m_quad;
			((cAISupervisor*) m_supervisor)->FindNextPoint(&m_section, &m_quad,
													 *m_car->GetPos(), facing,
													 m_unk0x2b0, m_unk0x2ac, m_unk0x328);
		}
	}
	if (m_tick == 25) {
		m_tick = 0;
	}
	if (m_supervisor->m_count > 0 && m_section != 0) {
		float limit = m_section->m_speedLimit;
		if (m_car->GetPos()->m_y < limit) {
			m_lastSection = m_section;
			m_lastQuad = m_quad;
			((cAISupervisor*) m_supervisor)->FindWhereIAm(&m_section, &m_quad,
													 *m_car->GetPos());
			limit = m_section->m_speedLimit;
			if (m_car->GetPos()->m_y < limit - 100.0f) {
				PinkMe();
			}
		}
	}
	if (gpRaceData->m_raceType == tRaceTypeBattle || other) {
		return 1;
	}
	if (m_tick == 1) {
		PerceiveEnvironment();
	}
	if (m_tick == 9) {
		if (gTheGameManager.m_gameState == tGSRace) {
			CheckpointTest(m_unk0x2d4);
		}
		m_unk0x2d4 = 0.0f;
	}
	if (m_tick == 17) {
		if (IsCar(m_car) && m_locked == 0) {
			cLegoWeapon* entity = FUN_inline_AIEvents()->DoesRacerHaveAWeapon(((cLegoCar*) m_car)->m_racer);
			if (entity != 0) {
				DoWeaponUsage(entity);
			}
			DoRageUsage();
		}
		cLegoCar* c = (cLegoCar*) m_car;
		if (!IsCar(c)) {
			m_unk0x2ac = 1;
		}
		else if (c->m_health / c->m_maxHealth < m_unk0x244 * 0.5f) {
			m_unk0x2ac = 1;
		}
		else {
			m_unk0x2ac = 0;
		}
		if (m_locked == 0) {
			ExaminePerception();
		}
		else {
			UpdateLockedState();
		}
	}
	switch (m_unk0x2c8) {
	case tCarAIStateRecovering:
		Recovering();
		break;
	case tCarAIStateStopping:
		m_unk0x2c0 = m_unk0x2c0 - p_time;
		if (m_unk0x2c0 < 0.0f) {
			m_unk0x2d8 = k_unk0x53207c + 1.0f;
			if (IsTrackAIIsCrapAt() != 0) {
				IAmStuckHelpMe();
			}
		}
		break;
	case tCarAIStateAvoiding:
	case tCarAIStateReversing:
		m_unk0x2c0 = m_unk0x2c0 - p_time;
		if (m_unk0x2c0 < 0.0f) {
			m_unk0x2c8 = tCarAIStateDriving;
			m_locked = 0;
		}
		break;
	case tCarAIStateAvoidingToPoint:
		m_unk0x2c0 = m_unk0x2c0 - p_time;
		if (m_unk0x2c0 < 0.0f) {
			m_unk0x2c8 = tCarAIStateMovingToPoint;
		}
		break;
	case tCarAIStateFollowing:
		Following(p_time);
		break;
	case tCarAIStateMovingToPoint:
		DoMoveToPoint(p_time);
		break;
	}
	if (m_reverseCount >= 2) {
		IAmStuckHelpMe();
		m_reverseCount = 0;
	}
	int state = m_unk0x2c8;
	if (state == tCarAIStateStopping) {
		m_unk0x2d8 += p_time;
	}
	if (m_unk0x2c8 == tCarAIStateWaiting) {
		m_unk0x2c0 = m_unk0x2c0 - p_time;
		if (m_unk0x2c0 < 0.0f) {
			m_unk0x2c8 = tCarAIStateDriving;
			m_locked = 0;
			DecideWhereToGo(p_time);
		}
	}
	else if (m_unk0x2d8 > k_unk0x53207c) {
		switch (state) {
		case tCarAIStateReversing:
			IAmStuckHelpMe();
			break;
		case tCarAIStateStopping:
			m_input.m_d[0] = 0;
			m_input.SetBit0(0);
			m_input.SetBit1(0);
			m_input.SetBit2(1);
			m_unk0x2c8 = tCarAIStateReversing;
			m_reverseCount = m_reverseCount + 1;
			m_unk0x2c0 = k_unk0x532080;
			m_locked = 1;
			m_unk0x2d8 = 0.0f;
			break;
		default:
			m_input.m_d[0] = 0;
			m_input.SetBit1(1);
			m_input.SetBit0(0);
			m_input.SetBit2(1);
			m_unk0x2c8 = tCarAIStateStopping;
			m_unk0x2c0 = 1.0f;
			m_locked = 1;
			m_unk0x2d8 = 0.0f;
			break;
		}
	}
	else {
		DecideWhereToGo(p_time);
	}
	if (m_unk0x2c8 != tCarAIStateWaiting && m_unk0x2c8 != tCarAIStateRecovering && m_supervisor->m_count > 0 && m_section != 0) {
		if (m_lastSection == m_section && m_lastQuad == m_quad) {
			m_unk0x2d8 += p_time;
		}
		else {
			m_unk0x2d8 = 0.0f;
		}
	}
	cLegoCar* racerCar = (cLegoCar*) m_car;
	cWeaponsManager* weapons = FUN_inline_AIEvents();
	cLegoWeapon* entity = weapons->DoesRacerHaveAWeapon(racerCar->m_racer);
	if (entity != 0 && m_unk0x2e4 <= 0.0f) {
		m_unk0x2e8 += p_time;
	}
	else {
		m_unk0x2e8 = 0.0f;
	}
	if (m_unk0x2e8 > k_unk0x532088) {
		m_unk0x2e8 = 0.0f;
		m_unk0x2e4 = k_unk0x5320b4;
		m_input.SetBit3(1);
	}
	if (m_unk0x2e4 > 0.0f) {
		m_unk0x2e4 = m_unk0x2e4 - p_time;
	}
	else {
		m_input.SetBit3(0);
	}
	if (gTheGameManager.m_gameState == tGSRace && gTheGameManager.m_pRaceManager->m_checkPointSupervisor != 0) {
		cCheckPointObjectInfo* record = gTheGameManager.m_pRaceManager->m_checkPointSupervisor->FUN_inline_Find(m_car);
		if (record != 0 && record->GetLap() > record->GetNumLaps()) {
			m_hasSaved2 = 0;
			m_input.SetBit4(0);
			m_input.SetBit3(0);
		}
	}
	cLegoRacer* owner = Driver(m_car);
	if (((owner->m_racerFlags & 1) == 1 && m_unk0x2c8 != tCarAIStateWaiting) || cEventList::m_bAnyScriptActive != 0) {
		m_input.m_d[0] = 0;
		m_input.m_d[1] = 0;
		m_input.m_buttons[0] = 0;
		m_input.m_buttons[1] = 0;
	}
	return 1;
}

// FUNCTION: LEGORACERS2 0x456a00
void cCarAIObject::DecideWhereToGo(float p_time)
{
	sAIQuadRec* node = 0;
	if (0 < m_supervisor->m_count && m_section != 0) {
		node = &m_section->m_quads[m_quad];
	}
	Vector target;
	if (m_unk0x2c8 == tCarAIStateDriving) {
		Vector ref;
		if (m_unk0x2ec.m_x == 0.0f && m_unk0x2ec.m_z == 0.0f) {
			Matrix* matrix = m_car->GetMatrix();
			ref.m_x = cAIObject::FUN_inline_MGet(matrix, 0, 2);
			ref.m_y = cAIObject::FUN_inline_MGet(matrix, 1, 2);
			ref.m_z = cAIObject::FUN_inline_MGet(matrix, 2, 2);
		}
		else {
			ref = m_unk0x2ec;
		}
		if (m_supervisor->m_count > 0 && m_section != 0) {
			((cAISupervisor*) m_supervisor)->GetAverageCurve(&m_section, &m_quad, *m_car->GetPos(), m_unk0x2b0,
									target, m_unk0x2ac, ref);
		}
		else {
			target = m_dir;
		}
	}
	else {
		target = m_dir;
	}
	// The parens round the x products below are paren layers: they set the x87 term order (SUMWALK).
	// one vector for the facing column, the right column and the offset to the node (orig [esp+0x20])
	Vector axis;
	cMobilePhysics* body = m_car->FUN_inline_MobileBody();
	Matrix* matrix = body->GetMatrix();
	axis.m_x = cAIObject::FUN_inline_MGet(matrix, 0, 2);
	axis.m_y = cAIObject::FUN_inline_MGet(matrix, 1, 2);
	axis.m_z = cAIObject::FUN_inline_MGet(matrix, 2, 2);
	if (target.GetLengthSquared() < 0.001f) {
		target = Vector(0.0f, 0.0f, 1.0f);
	}
	if ((axis.m_x * axis.m_x) + axis.m_y * axis.m_y + axis.m_z * axis.m_z < 0.001f) {
		axis = Vector(0.0f, 0.0f, 1.0f);
	}
	axis.Normalise();
	target.Normalise();
	float dot = axis.m_y * target.m_y + axis.m_z * target.m_z + (axis.m_x * target.m_x);
	if (dot > 1.0f) {
		dot = 1.0f;
	}
	else if (dot < -1.0f) {
		dot = -1.0f;
	}
	float steer = (float) sqrt(1.0f - dot);
	body = m_car->FUN_inline_MobileBody();
	matrix = body->GetMatrix();
	axis.m_x = cAIObject::FUN_inline_MGet(matrix, 0, 0);
	axis.m_y = cAIObject::FUN_inline_MGet(matrix, 1, 0);
	axis.m_z = cAIObject::FUN_inline_MGet(matrix, 2, 0);
	if ((axis.m_x * axis.m_x) + axis.m_y * axis.m_y + axis.m_z * axis.m_z < 0.001f) {
		axis = Vector(1.0f, 0.0f, 0.0f);
	}
	axis.Normalise();
	float side = axis.m_y * target.m_y + axis.m_z * target.m_z + (axis.m_x * target.m_x);
	if (steer < 0.2f) {
		m_unk0x2e0 += p_time;
	}
	else {
		m_unk0x2e0 = 0.0f;
	}
	if (side < 0.0f) {
		steer = -steer;
	}
	if (m_unk0x2c8 == tCarAIStateDriving && node != 0) {
		axis = node->m_pos;
		axis -= *m_car->GetPos();
		matrix = m_car->GetMatrix();
		Vector up(matrix->m_m[0][1], matrix->m_m[1][1], matrix->m_m[2][1]);
		Vector dir = node->m_dir;
		if (m_unk0x2b0 == 0) {
			dir.m_x = -dir.m_x;
			dir.m_z = -dir.m_z;
		}
		Vector cross;
		cross.Cross(up, dir);
		if (cross.GetLengthSquared() < 0.001f) {
			cross = Vector(0.0f, 1.0f, 0.0f);
		}
		else {
			cross.Normalise();
		}
		float lat = axis.m_y * cross.m_y + axis.m_z * cross.m_z + (axis.m_x * cross.m_x);
		float right18 = node->m_width0;
		float right1c = node->m_width1;
		float absLat;
		if (lat >= 0.0f) {
			absLat = lat;
			if (m_unk0x2b0 == 0) {
				lat = lat / right1c;
			}
			else {
				lat = lat / right18;
			}
		}
		else {
			absLat = -lat;
			if (m_unk0x2b0 != 0) {
				lat = lat / right1c;
			}
			else {
				lat = lat / right18;
			}
		}
		m_unk0x30c = lat;
		if (m_unk0x310 > 5.0f) {
			body = m_car->FUN_inline_MobileBody();
			m_unk0x2f8 = *body->GetPos();
			m_unk0x310 = m_unk0x30c;
		}
		steer = steer - (m_unk0x310 - m_unk0x30c) * 0.6f;
		UpdateDesiredPathOffset();
		lat = m_unk0x30c;
		if (lat < 0.0f) {
			lat = -lat;
		}
		if (absLat < 10.0f && lat > k_unk0x532068 && m_unk0x2cc > k_unk0x532090) {
			m_input.m_buttons[1] = m_input.m_buttons[1] | 2;
			steer = (m_unk0x244 + 1.0f) * steer;
			m_unk0x2c0 += p_time;
		}
		else if (lat > 1.0f) {
			// the original clears bit 0 and jumps into the branch above at its STORE (0x456fbc, past
			// `or al, 2`): bit 1 is NOT set here (rt7, REAL BUG: we set it - AI racer 3 braked at race
			// frame 2565, the hooked race's and the demo's first divergence)
			m_input.SetBit0(0);
			steer = (m_unk0x244 + 1.0f) * steer;
			m_unk0x2c0 += p_time;
		}
		else {
			m_input.SetBit1(0);
			m_input.SetBit0(1);
			m_input.SetBit2(0);
			m_unk0x2c0 = 0.0f;
		}
		if (lat > 0.5f) {
			m_unk0x2e0 = 0.0f;
		}
		unsigned short extra = node->m_slowDown;
		float speedScale = (float) extra * 0.01f;
		if (IsCar(m_car)) {
			speedScale = (((cLegoCar*) m_car)->m_racer->m_engineUpgrade + 1.0f) * speedScale;
		}
		speedScale = 1.0f - speedScale;
		float low;
		float high;
		if (gpRaceData->m_worldID == tWorldArctic) {
			low = (k_unk0x5320a0 - k_unk0x532098) * speedScale + k_unk0x532098;
			high = (k_unk0x5320a0 - k_unk0x53209c) * speedScale + k_unk0x53209c;
		}
		else {
			low = (k_unk0x5320a0 - k_unk0x532090) * speedScale + k_unk0x532090;
			high = (k_unk0x5320a0 - k_unk0x532094) * speedScale + k_unk0x532094;
		}
		if (extra > 0) {
			if (extra > 0x32) {
				m_unk0x2e0 = 0.0f;
			}
			if (high < m_unk0x2cc) {
				m_input.SetBit1(1);
			}
			else if (low < m_unk0x2cc) {
				m_input.SetBit0(0);
			}
		}
		if (IsCar(m_car) && low < m_unk0x2cc && ((cLegoCar*) m_car)->m_sndWheelSlip > 4.0f) {
			m_input.SetBit0(0);
		}
		if ((m_input.m_buttons[1] & 0x10) == 0 && m_unk0x2cc > m_maxSpeed) {
			m_input.SetBit0(0);
		}
		if (m_unk0x2c0 > k_unk0x532074) {
			m_lastSection = m_section;
			m_lastQuad = m_quad;
			((cAISupervisor*) m_supervisor)->FindWhereIAm(&m_section, &m_quad, *m_car->GetPos());
			m_unk0x2c8 = tCarAIStateRecovering;
		}
	}
	if (!IsCar(m_car)) {
		if (steer > 0.1f) {
			steer = 1.0f;
		}
		else if (steer < -0.1f) {
			steer = -1.0f;
		}
		m_input.SetBit1(0);
		m_input.SetBit0(1);
		m_unk0x314 = 0.0f;
	}
	float out = steer;
	if (steer < -1.0f) {
		out = -1.0f;
	}
	else if (steer > 1.0f) {
		out = 1.0f;
	}
	m_input.m_d[0] = (char) (int) (out * 127.0f);
}

// FUNCTION: LEGORACERS2 0x457260
void cCarAIObject::UpdateDesiredPathOffset()
{
	int found = 0;
	if (m_unk0x314 > k_unk0x532068) {
		m_unk0x314 = k_unk0x532068;
	}
	else if (-k_unk0x532068 > m_unk0x314) {
		m_unk0x314 = -k_unk0x532068;
	}

	float diff = m_unk0x314 - m_unk0x310;
	if (diff > 0.05f || diff < -0.05f) {
		int left;
		if (m_unk0x314 < m_unk0x310) {
			left = 1;
		}
		else {
			left = 0;
		}

		Matrix* matrix = m_car->GetMatrix();
		Vector right;
		right.m_x = matrix->Get(2);
		right.m_y = matrix->Get(5);
		right.m_z = matrix->Get(8);
		matrix = m_car->GetMatrix();
		Vector up;
		up.m_x = matrix->Get(1);
		up.m_y = matrix->Get(4);
		up.m_z = matrix->Get(7);
		for (int i = 0; i < m_nearCount && !found; i++) {
			if (IsCar(m_near[i].m_body->m_owner) && m_near[i].m_dist < g_nearCarRangeSq) {
				Vector toOther = *m_near[i].m_body->GetPos();
				toOther -= *m_car->GetPos();
				int quadrant = FindQuadrant(right, toOther, up);
				if ((left && quadrant == tAIQuadrantRight) || (!left && quadrant == tAIQuadrantLeft)) {
					found = 1;
				}
			}
		}

		if (found) {
			return;
		}
	}

	m_unk0x310 -= (m_unk0x310 - m_unk0x314) * k_unk0x53205c;
}

// FUNCTION: LEGORACERS2 0x457430
void cCarAIObject::Recovering()
{
	m_unk0x2d8 = cMobilePhysics::DeltaTime * 0.3f + m_unk0x2d8;
	if (0 < m_supervisor->m_count && m_section != 0) {
		sAIQuadRec* node = &m_section->m_quads[m_quad];
		float* n = (float*) node;
		m_dir = node->m_pos;
		m_dir -= *m_car->GetPos();
		const Vector& tv = m_dir; // UNSURE-REF: reference local reproduces original order; author intent unverified
		if (tv.GetLengthSquared() < 0.001f) {
			m_dir = Vector(0.0f, 0.0f, 1.0f);
		}
		float dist = m_dir.Normalise();
		float smaller = __min(n[6], n[7]);
		if (dist < smaller) {
			m_unk0x2c8 = tCarAIStateDriving;
			m_unk0x2d8 = 0;
		}
		else if (smaller * 4.0f > dist) {
			{
				float t = (dist - smaller) / (smaller * 3.0f);
				Matrix* matrix = m_car->GetMatrix();
				Vector out;
				((cAISupervisor*) m_supervisor)->GetAverageCurve(&m_section, &m_quad, *m_car->GetPos(), m_unk0x2b0, out, 0,
										Vector(matrix->m_m[0][2], matrix->m_m[1][2], matrix->m_m[2][2]));
				float rest;
				out.m_x *= (rest = 1.0f - t);
				out.m_y *= rest;
				out.m_z *= rest;
				m_dir *= t;
				m_dir += out;
			}
		}
	}
	m_input.SetBit0(1);
	m_input.SetBit1(0);
	m_input.SetBit2(0);
}

// FUNCTION: LEGORACERS2 0x457670
void cCarAIObject::Following(float p_time)
{
	Vector* target = &m_dir;
	*target = *m_target->GetPos();
	Vector* position = m_car->GetPos();
	target->m_x = target->m_x - position->m_x;
	target->m_y = target->m_y - position->m_y;
	target->m_z = target->m_z - position->m_z;
	if (m_dir.GetLengthSquared() < 0.001f) {
		*target = Vector(0.0f, 0.0f, 1.0f);
	}
	float len = target->Normalise();
	if (len > m_unk0x2c4 || m_unk0x304 != 0) {
		m_unk0x2c0 = m_unk0x2c0 - p_time;
	}
	m_unk0x2c4 = len;
	if (m_unk0x2c0 < 0.0f) {
		m_unk0x2c8 = tCarAIStateDriving;
		m_locked = 0;
		if (m_unk0x304 != 0) {
			m_input.SetBit3(1);
			m_unk0x2e4 = k_unk0x5320b4;
			m_unk0x304 = 0;
		}
	}
	m_input.SetBit0(1);
	m_input.SetBit1(0);
	m_input.SetBit2(0);
}

// FUNCTION: LEGORACERS2 0x4577b0
void cCarAIObject::ExaminePerception()
{
	if (!IsCar(m_car) || m_nearCount == 0) {
		return;
	}
	if (m_nearCount > 1) {
		m_unk0x308 = 0;
		int swapped;
		do {
			swapped = 0;
			for (int i = 0; i < m_nearCount - 1; i++) {
				if (m_near[i].m_dot < m_near[i + 1].m_dot) {
					swapped = 1;
					sAINear tmp = m_near[i + 1];
					m_near[i + 1] = m_near[i];
					m_near[i] = tmp;
				}
			}
		} while (swapped);
	}
	cAtomPhysics* saved = m_target;
	int selected = -1;
	int found = 0;
	for (int j = 0; j < 6;) {
		found = 0;
		for (int i = 0; i < m_nearCount;) {
			cAtomPhysics* body = m_near[i].m_body;
			char type = (char) body->m_owner->GetControl().GetAIData();
			m_target = body;
			if (type == PerceptPriority[j]) {
				switch (type) {
				case tAIDataWeapon:
					if (FUN_inline_ScaledRandFloat(1.0f) >= m_unk0x250) {
						break;
					}
				case tAIDataObstacle:
					if (m_radiusSq * 0.5f > m_near[i].m_dist) {
						found = DoObstacleAvoid();
					}
					break;
				case tAIDataRacerCar:
					if (m_radiusSq * 0.5f > m_near[i].m_dist) {
						found = DoCarInteraction();
					}
					break;
				case tAIDataCheckpoint:
					if (m_radiusSq * 0.5f > m_near[i].m_dist) {
						found = DoCheckpointInteraction();
					}
					break;
				case tAIDataPickup:
					if (m_near[i].m_dot > PickupMaxDotP) {
						found = DoPowerupCollect();
					}
					break;
				case tAIDataWalker:
					if (m_unk0x2c8 == tCarAIStateMovingToPoint && m_radiusSq * 0.5f > m_near[i].m_dist) {
						DoObstacleAvoid();
					}
					found = 0;
					break;
				default:
					found = 0;
					break;
				}
			}
			if (found != 0) {
				selected = i;
				i = m_nearCount;
			}
			else {
				i++;
			}
		}
		if (found) {
			j = 6;
		}
		else {
			j++;
		}
	}
	if (!found) {
		m_target = saved;
		return;
	}
	if (m_target != saved) {
		m_unk0x328 = 0;
		if (IsCar(m_near[selected].m_body->m_owner)) {
			float r = FUN_inline_ScaledRandFloat(1.0f);
			if (r < m_unk0x250) {
				m_unk0x328 = (cGeneralMobile*) m_target->m_owner;
			}
		}
	}
}

// FUNCTION: LEGORACERS2 0x457ab0
int cCarAIObject::DoObstacleAvoid()
{
	if (m_unk0x2cc < k_unk0x5320a8) {
		return 0;
	}
	Vector position = *m_target->GetPos();
	// one float local for the radius argument and, later, the closeness (orig [esp+8] for both)
	float closeness = m_target->m_owner->m_radius;
	float hitFrac = ApproxCollisionPredict(position, closeness);
	if (hitFrac > 1.0f) {
		return 0;
	}
	closeness = 1.0f - hitFrac;
	position = *m_target->GetPos();
	Vector* own = m_car->GetPos();
	position.m_x = position.m_x - own->m_x;
	position.m_y = position.m_y - own->m_y;
	position.m_z = position.m_z - own->m_z;
	Vector aim;
	{
		Matrix* matrix = m_car->GetMatrix();
		Vector forward;
		{ float t = matrix->m_m[0][2]; forward.m_x = t; }
		{ float t = matrix->m_m[1][2]; forward.m_y = t; }
		{ float t = matrix->m_m[2][2]; forward.m_z = t; }
		if (m_unk0x2c8 == tCarAIStateDriving && m_supervisor->m_count > 0 && m_section != 0) {
			((cAISupervisor*) m_supervisor)->GetAverageCurve(&m_section, &m_quad, *m_car->GetPos(), m_unk0x2b0, aim, 0, forward);
		}
		else {
			aim = forward;
		}
	}
	Vector side;
	Vector axis;
	axis.m_x = 0.0f;
	axis.m_y = 1.0f;
	axis.m_z = 0.0f;
	side.Cross(axis, position);
	if (side.GetLengthSquared() < 0.001f) {
		side = Vector(0.0f, 1.0f, 0.0f);
	}
	else {
		side.Normalise();
	}
	float angle;
	if (side.Dot(aim) < 0.0f) {
		angle = -((g_pi * 0.0055555557f) * 50.0f);
	}
	else {
		angle = (g_pi * 0.0055555557f) * 50.0f;
	}
	RotVectorAroundAnAxis(aim, axis, ((closeness * 0.5f) + 0.5f) * angle, 0);
	m_dir = aim;
	m_unk0x2c8 = (m_unk0x2c8 != tCarAIStateMovingToPoint) ? tCarAIStateAvoiding : tCarAIStateAvoidingToPoint;
	m_unk0x2c0 = k_unk0x532078;
	m_input.SetBit0(1);
	m_input.SetBit1(0);
	m_input.SetBit2(0);
	if (m_unk0x2cc > k_unk0x532094) {
		if (closeness > 0.5f) {
			m_input.SetBit0(0);
		}
		if (closeness > 0.8f) {
			m_input.SetBit1(1);
		}
	}
	return 1;
}

// FUNCTION: LEGORACERS2 0x457dd0
int cCarAIObject::DoCarInteraction()
{
	int result = 0;
	float diff = m_unk0x314 - m_unk0x310;
	if (diff > 0.05f || diff < -0.05f
		|| (IsCar(m_car) && ((cLegoCar*) m_target->m_owner)->m_racer->m_renderInAllCameras == 0)) {
		return 0;
	}
	Vector other = *m_target->GetPos();
	float r = m_target->m_owner->m_pRenderObject->m_pModel->m_radius;
	r = ApproxCollisionPredict(other, r);
	Vector* velocity = &m_car->GetVel();
	m_unk0x2ec = *velocity;
	Vector own = *velocity;
	if (own.GetLengthSquared() > 0.001f) {
		own.Normalise();
	}
	Vector theirs = ((cGeneralMobile*) m_target->m_owner)->GetVel();
	// The original takes the other car's velocity for the closing speed BEFORE normalising it (the normalised
	// copy is not used afterwards).
	float relative = m_unk0x2cc - own.Dot(theirs);
	if (theirs.GetLengthSquared() >= 0.001f) {
		theirs.Normalise();
	}
	if (r < 1.0) {
		Vector position = *m_car->GetPos();
		other -= position;
		float dist = other.Normalise();
		cRandom* rnd = cRandom::GetRandomWrapper();
		if (rnd->FUN_inline_RandFloat() >= m_skill) {
			if ((relative > k_unk0x5320a4 && dist < 20.0f) || (relative > k_unk0x5320a8 && dist < 5.0f)) {
				result = DoObstacleAvoid();
			}
			else if (relative > 0.0f && relative < k_unk0x5320a8 && dist < k_unk0x5320ac) {
				if (m_unk0x314 > 0.05f) {
					m_unk0x314 = k_unk0x532070;
				}
				else if (m_unk0x314 < -0.05f) {
					m_unk0x314 = -k_unk0x532070;
				}
				else {
					cRandom* r2 = cRandom::GetRandomWrapper();
					if (r2->m_unk0x48 != 0 && r2->FUN_inline_RandFloat() > 0.5f) {
						m_unk0x314 = k_unk0x532070;
					}
					else {
						m_unk0x314 = -k_unk0x532070;
					}
				}
			}
		}
	}
	else {
		m_unk0x314 = 0.0f;
	}
	if (result != 0) {
		m_unk0x308 = 1;
	}
	return result;
}

// FUNCTION: LEGORACERS2 0x458160
int cCarAIObject::DoCheckpointInteraction()
{
	int result = 0;
	Matrix* matrix = m_car->GetMatrix();
	Vector right;
	{ float t = matrix->m_m[0][2]; right.m_x = t; }
	{ float t = matrix->m_m[1][2]; right.m_y = t; }
	{ float t = matrix->m_m[2][2]; right.m_z = t; }
	matrix = m_car->GetMatrix();
	Vector up;
	{ float t = matrix->m_m[0][1]; up.m_x = t; }
	{ float t = matrix->m_m[1][1]; up.m_y = t; }
	{ float t = matrix->m_m[2][1]; up.m_z = t; }
	Vector toTarget = *m_target->GetPos();
	Vector* position = m_car->GetPos();
	toTarget.m_x = toTarget.m_x - position->m_x;
	toTarget.m_y = toTarget.m_y - position->m_y;
	toTarget.m_z = toTarget.m_z - position->m_z;
	if (FindQuadrant(right, toTarget, up) == tAIQuadrantAhead) {
		matrix = m_target->GetMatrix();
		Vector right2;
		{ float t = matrix->m_m[0][2]; right2.m_x = t; }
		{ float t = matrix->m_m[1][2]; right2.m_y = t; }
		{ float t = matrix->m_m[2][2]; right2.m_z = t; }
		matrix = m_target->GetMatrix();
		{ float t = matrix->m_m[0][1]; up.m_x = t; }
		{ float t = matrix->m_m[1][1]; up.m_y = t; }
		{ float t = matrix->m_m[2][1]; up.m_z = t; }
		if (m_unk0x2b0 != 0) {
			right2.m_x = -right2.m_x;
			right2.m_y = -right2.m_y;
			right2.m_z = -right2.m_z;
		}
		Vector back;
		back.m_x = -toTarget.m_x;
		back.m_y = -toTarget.m_y;
		back.m_z = -toTarget.m_z;
		if (FindQuadrant(right2, back, up) == tAIQuadrantAhead) {
			Vector other = *m_target->GetPos();
			float distance = m_target->m_owner->m_pRenderObject->m_pModel->m_radius;
			distance = ApproxCollisionPredict(other, distance);
			if (distance <= 1.0f && distance < 0.8f) {
				return 0;
			}
			result = 1;
			m_unk0x314 = 0.0f;
			m_unk0x308 = 1;
		}
	}
	return result;
}

// UNSURE-NAME file-local helper (R2, restored from history: writing it out at the site does not reproduce it).
static inline void CrossInPlace(Vector& p_t, const Vector& p_a, const Vector& p_b) // HELPER-FIT
{
	float z = p_b.m_z;
	p_t.m_y = (p_a.m_z * p_b.m_x) - (p_a.m_x * p_b.m_z);
	p_t.m_z = (p_a.m_x * p_b.m_y) - (p_a.m_y * p_b.m_x);
	p_t.m_x = (p_a.m_y * z) - (p_a.m_z * p_b.m_y);
}

// FUNCTION: LEGORACERS2 0x458340
int cCarAIObject::DoPowerupCollect()
{
	cLegoCar* car = (cLegoCar*) m_car;
	cWeaponsManager* weapons = FUN_inline_AIEvents();
	if (weapons->DoesRacerHaveAWeapon(car->m_racer) != 0) {
		return 0;
	}
	int result = 0;
	cAISection* track = m_section;
	int index = m_quad;
	Vector position = *m_target->GetPos();
	((cAISupervisor*) m_supervisor)->FindWhereIAm(&track, &index, position);
	if (((cAISupervisor*) m_supervisor)->IsPointInFront((cAISection*) m_section, m_quad, (cAISection*) track, index, m_unk0x2b0, 1) != 0) {
		sAIQuadRec* node = &track->m_quads[index];
		Vector d = node->m_pos;
		d.m_x = d.m_x - position.m_x;
		d.m_z = d.m_z - position.m_z;
		Vector t = node->m_dir;
		if (m_unk0x2b0 == 0) {
			t.m_x = -t.m_x;
			t.m_z = -t.m_z;
		}
		CrossInPlace(t, Vector(0.0f, 1.0f, 0.0f), t);
		float zz = t.m_z * t.m_z;
		if ((zz + t.m_y * t.m_y) + t.m_x * t.m_x < 0.001f) {
			t = Vector(0.0f, 1.0f, 0.0f);
		}
		else {
			t.Normalise();
		}
		float vz = t.m_z * d.m_z;
		float v = vz + t.m_x * d.m_x;
		float k18 = node->m_width0;
		float k1c = node->m_width1;
		if (v >= 0.0f) {
			if (m_unk0x2b0 == 0) {
				v = v / k1c;
			}
			else {
				v = v / k18;
			}
		}
		else {
			if (m_unk0x2b0 != 0) {
				v = v / k1c;
			}
			else {
				v = v / k18;
			}
		}
		m_unk0x314 = v;
		result = 1;
		m_locked = 1;
	}
	return result;
}

// FUNCTION: LEGORACERS2 0x458540
void cCarAIObject::IAmStuckHelpMe()
{
	int mode = gTheGameManager.m_pRaceManager->m_state;
	if (gTheGameManager.m_gameState == tGSRace && m_supervisor->m_count > 0 && m_section != 0 && mode >= tRaceManagerStateRacing && mode <= tRaceManagerStatePostRaceWait) {
		sAIQuadRec* node = &m_section->m_quads[m_quad];
		m_savedPos = node->m_pos;
		m_savedPos.m_y += 2.0f;
		Vector dir = node->m_dir;
		if (m_unk0x2b0 == 0) {
			dir.m_x = -dir.m_x;
			dir.m_y = -dir.m_y;
			dir.m_z = -dir.m_z;
		}
		Vector up;
		Vector none;
		up.m_x = 0.0f;
		up.m_y = 1.0f;
		up.m_z = 0.0f;
		none.m_x = 0.0f;
		none.m_y = 0.0f;
		none.m_z = 0.0f;
		m_savedRot.CreateLineOfSightOri(dir, none, up, 0);
		m_unk0x318 = 1;
		PinkMe();
		m_unk0x2c8 = tCarAIStateDriving;
		m_unk0x2d8 = 0;
	}
}

// FUNCTION: LEGORACERS2 0x458680
int cCarAIObject::IsTrackAIIsCrapAt()
{
	if (gpRaceData->m_raceType != tRaceTypeAdventureRace) {
		return 0;
	}

	if (gpRaceData->m_worldID == tWorldDino || gpRaceData->m_worldID == tWorldXalax) {
		return gpRaceData->m_trackID == 5;
	}

	return 0;
}

// FUNCTION: LEGORACERS2 0x4586b0
void cCarAIObject::PinkMe()
{
	Vector position;
	Quaternion rotation;
	if (gTheGameManager.m_gameState == tGSRace && m_unk0x318 == 0) {
		if (m_hasSaved2 != 0) {
			position = m_savedPos2;
			rotation = m_savedRot2;
		}
		else {
			position = m_savedPos;
			rotation = m_savedRot;
		}
	}
	else {
		m_unk0x318 = 0;
		position = m_savedPos;
		rotation = m_savedRot;
	}
	float radius = m_car->cObject::m_radius;
	// PS2: the distance test goes through Vector::DistanceSquared (its local d shares the frame slot of the
	// block's d below), the block is `Vector d = position; d -= pos;` (one vector op per line).
	float lenSq = position.DistanceSquared(*m_car->GetPos());
	if (radius < 100.0f && lenSq < radius * radius) {
		Vector d = position;
		d -= *m_car->GetPos();
		d.Normalise();
		d *= radius;
		position += d;
	}
	cAIWorld* world = ((cAIWorld*) gTheGameManager.m_pKillSphereSupervisor);
	if (world != 0 && world->TestPosition(&position) != 0) {
		position = m_unk0x2f8;
	}
	if (m_hasSaved2 == 0) {
		position.m_y = position.m_y + 2.0f;
		if (world != 0 && world->TestPosition(&position) != 0) {
			position.m_y = position.m_y - 2.0f;
		}
	}
	cLegoCar* car = (cLegoCar*) m_car;
	cLegoRacer* driver;
	if (!IsCar(car)) {
		m_car->FUN_inline_MobileBody()->SetPos(position);
		m_car->FUN_inline_MobileBody()->SetRot(rotation);
		m_car->FUN_inline_MobileBody()->ZeroKineticEnergy();
		driver = ((cLegoSkeleton*) m_car)->m_miniFig->m_racer;
	}
	else {
		cLegoRacer* ai = car->m_racer;
		driver = ai;
		ai->SetPosition(position, 0);
		ai->SetOrientation(rotation, 0);
		car->FUN_inline_MobileBody()->SetPos(position);
		car->FUN_inline_MobileBody()->SetRot(rotation);
		car->RequestKillMotion(cAtomPhysics::PhysicsDeltaTime * 4.0f);
		car->PinkEffectRepair();
	}
	if (gTheGameManager.m_gameState == tGSRace && 0 < m_supervisor->m_count) {
		if (m_section != 0) {
			m_lastQuad = m_quad;
			m_lastSection = m_section;
			((cAISupervisor*) m_supervisor)->FindWhereIAm(&m_section, &m_quad, *m_car->GetPos());
		}
	}
	m_unk0x2c8 = tCarAIStateDriving;
	m_locked = 0;
	m_input.SetBit0(0);
	m_input.SetBit1(0);
	m_input.SetBit2(0);
	if (driver->m_camera != 0) {
		driver->m_camera->m_justTeleported = 2;
	}
}

// FUNCTION: LEGORACERS2 0x458a70
void cCarAIObject::CheckpointTest(float p_time)
{
	if (m_supervisor->m_count <= 0) {
		return;
	}
	if (m_section == 0) {
		return;
	}
	cCheckPointSupervisor* supervisor = gTheGameManager.m_pRaceManager->m_checkPointSupervisor;
	if (supervisor == 0) {
		return;
	}
	cCheckPointObjectInfo* record = supervisor->FUN_inline_Find(m_car);
	if (record == 0) {
		return;
	}
	if (record->GetLap() > record->GetNumLaps()) {
		m_unk0x2b0 = 1;
		return;
	}
	int slot = record->NearestCPIndex;
	if (slot == 0) {
		return;
	}
	cAISection* track = m_section;
	int index = m_quad;
	cCheckPoint* ahead = supervisor->m_checkPoints[slot - 1];
	Vector position = *ahead->GetPos();
	((cAISupervisor*) m_supervisor)->FindWhereIAm(&track, &index, position);
	int inFront = ((cAISupervisor*) m_supervisor)->IsPointInFront((cAISection*) m_section, m_quad, (cAISection*) track, index, m_unk0x2b0, 0);
	if ((m_unk0x2b0 != 0 && inFront == 0) || (m_unk0x2b0 == 0 && inFront != 0)) {
		m_unk0x2d0 = p_time + m_unk0x2d0;
	}
	else {
		m_unk0x2d0 = 0.0f;
	}
	if (m_unk0x2d0 > k_unk0x532074) {
		m_unk0x2b0 = (m_unk0x2b0 == 0);
		m_unk0x2d0 = 0.0f;
	}
}

// FUNCTION: LEGORACERS2 0x458be0
void cCarAIObject::DoRageUsage()
{
	cLegoCar* car = (cLegoCar*) m_car;
	cLegoRacer* racer = car->m_racer;
	cWeaponsManager* weapons = FUN_inline_AIEvents();
	cLegoWeapon* aux = weapons->DoesRacerHaveAWeapon(racer);
	if (aux && aux->m_unk0x180 == tWeaponCorkscrew && (m_input.m_buttons[1] & 8)) {
		// The count of named locals sets the RNG imul operand tie (matching_rules X15).
		float roll = cRandom::GetRandomWrapper()->FUN_inline_RandFloat();
		if (roll < 0.2f) {
			m_input.SetBit3(0);
		}
	}
	if (m_unk0x2bc != 0) {
		if (m_unk0x2e0 < k_unk0x532084) {
			m_unk0x2bc = 0;
		}
	}
	else {
		float scaled = k_unk0x532084 * m_unk0x244;
		if (scaled + k_unk0x532084 * 0.5f < m_unk0x2e0
			&& ((cLegoCar*) m_car)->m_racer->GetRage() > m_powerSkill * 0.5f) {
			m_unk0x2bc = 1;
		}
	}
	if (m_unk0x2bc != 0) {
		m_input.SetBit4(1);
	}
	else {
		m_input.SetBit4(0);
	}
}

// FUNCTION: LEGORACERS2 0x458cf0
void cCarAIObject::SwitchingToAIControl()
{
	if (m_supervisor->m_count > 0) {
		if (m_section != 0) {
			m_lastSection = m_section;
			m_lastQuad = m_quad;
			((cAISupervisor*) m_supervisor)->FindWhereIAm(&m_section, &m_quad, *m_car->GetPos());
		}
	}
	m_unk0x2c8 = tCarAIStateDriving;
	m_unk0x2b0 = 1;
	m_locked = 0;
	sAINear* entry = m_near;
	for (; entry != m_near + 32; entry++) {
		entry->m_dist = 0;
		entry->m_dot = 0;
		entry->m_body = 0;
	}
	m_nearCount = 0;
}

// FUNCTION: LEGORACERS2 0x458d70
void cCarAIObject::UpdateLockedState()
{
	int ok = 1;
	if (m_unk0x2c8 == tCarAIStateDriving || m_unk0x2c8 == tCarAIStateFollowing) {
		int n = m_nearCount - 1;
		if (n > 0) {
			sAINear* entry = m_near;
			do {
				if (entry->m_body == m_target) {
					ok = 0;
				}
				entry++;
				n--;
			} while (n != 0);
			if (!ok) {
				m_locked = 0;
				m_unk0x2c8 = tCarAIStateDriving;
			}
		}
	}
}

// FUNCTION: LEGORACERS2 0x458dc0
void cCarAIObject::DoWeaponUsage(cLegoWeapon* p_aux)
{
	if (!(m_input.m_buttons[1] & 8)) {
		int big = m_powerSkill > 0.6f;
		switch (p_aux->m_unk0x180) {
		case tWeaponTornado:
			UseNemesis(big);
			return;
		case tWeaponShockwave:
			UseShockwave(big);
			return;
		case tWeaponBloodhound:
			UseBloodhound(big);
			return;
		case tWeaponCorkscrew:
			UseCorkscrew(big);
			return;
		case tWeaponSlizerDisk:
			UseSlizer(big);
			return;
		case tWeaponThunderBall:
			UseThunderball(big);
			return;
		case tWeaponStealth:
			UseStealth(big);
		}
	}
}

// FUNCTION: LEGORACERS2 0x458e60
void cCarAIObject::UseSlizer(int p_flag)
{
	StandardProjectileUsage();
}

// FUNCTION: LEGORACERS2 0x458e70
void cCarAIObject::UseThunderball(int p_flag)
{
	float near2 = 0.0f;
	float far2 = 0.0f;
	if (m_nearCount > 0) {
		sAINear* entry = m_near;
		int n = m_nearCount;
		do {
			if ((char) entry->m_body->m_owner->GetControl().GetAIData() == tAIDataRacerCar) {
				if (entry->m_dist < k_unk0x5320b0) {
					near2 = near2 + 1.0f;
				}
				else {
					far2 = far2 + 1.0f;
				}
			}
			entry++;
			n--;
		} while (n != 0);
	}
	float quarter = m_unk0x250 * 0.25f;
	float limit = quarter + m_skill * 0.25f;
	if ((near2 * 10.0f + far2 * 5.0f) * k_unk0x532208 > limit) {
		m_input.SetBit3(1);
		if (p_flag != 0) {
			cRandom* rand = cRandom::GetRandomWrapper();
			if (rand->m_unk0x48 != 0 && rand->FUN_inline_RandFloat() >= 0.3f) {
				// the inline's 0.0f return is not folded: orig `fld 0.0; fadd 1.0` on that path
				m_unk0x2e4 = cRandom::GetRandomWrapper()->FUN_inline_RandFloat() + 1.0f;
				return;
			}
		}
		m_unk0x2e4 = k_unk0x5320b4;
	}
}

// FUNCTION: LEGORACERS2 0x458fc0
void cCarAIObject::UseBloodhound(int p_flag)
{
	m_input.SetBit3(1);
	m_unk0x2e4 = k_unk0x5320b4;
}

// FUNCTION: LEGORACERS2 0x458fe0
void cCarAIObject::UseCorkscrew(int p_flag)
{
	StandardProjectileUsage();
	float scaled = k_unk0x532084 * m_unk0x244;
	if (p_flag && !(m_input.m_buttons[1] & 8) && scaled + k_unk0x532084 * 0.75f < m_unk0x2e0) {
		m_input.SetBit3(1);
		m_unk0x2e4 = 1.0f;
	}
}

// FUNCTION: LEGORACERS2 0x459040
void cCarAIObject::UseStealth(int p_flag)
{
	if (p_flag == 0) {
		m_input.SetBit3(1);
		m_unk0x2e4 = k_unk0x5320b4;
		return;
	}
	int n = m_nearCount;
	int i = 0;
	if (0 < n) {
		do {
			unsigned int type = m_near[i].m_body->m_owner->GetControl().GetAIData() & 0xff;
			if (type == tAIDataRacerCar || type == tAIDataWeapon) {
				m_input.SetBit3(1);
				n = m_nearCount;
				m_unk0x2e4 = k_unk0x5320b4;
				i = n;
			}
			i++;
		} while (i < n);
	}
}

// FUNCTION: LEGORACERS2 0x4590b0
void cCarAIObject::UseNemesis(int p_flag)
{
	if (m_unk0x308 != 0) {
		m_input.SetBit3(1);
		if (p_flag == 0) {
			m_unk0x2e4 = k_unk0x5320b4;
			return;
		}
		float f = 1.0f - m_powerSkill;
		cRandom* r = cRandom::GetRandomWrapper();
		float lo = -f;
		if (r->m_unk0x48 != 0) {
			lo = (f - lo) * r->m_float0.FUN_inline_Next01() + lo;
		}
		float t = lo * 4.0f;
		t += cWeaponNemesis::m_ReleaseTime - 1.0f;
		m_unk0x2e4 = t;
	}
}

// FUNCTION: LEGORACERS2 0x459160
void cCarAIObject::UseShockwave(int p_flag)
{
	m_input.SetBit3(1);
	m_unk0x2e4 = k_unk0x5320b4;
}

// FUNCTION: LEGORACERS2 0x459180
void cCarAIObject::StandardProjectileUsage()
{
	int count = 0;
	int i;
	cGeneralMobile* others[8];
	Vector forward;
	Vector unit; // one variable for both fallback directions (they share a frame slot in the original)
	Vector up;
	Matrix* matrix = m_car->GetMatrix();
	forward.m_x = matrix->Get(2);
	forward.m_y = matrix->Get(5);
	forward.m_z = matrix->Get(8);
	matrix = m_car->GetMatrix();
	up.m_x = matrix->Get(1);
	up.m_y = matrix->Get(4);
	up.m_z = matrix->Get(7);

	// The live cars in front of this one.
	for (i = 0; i < gpRaceData->m_numberOfRacers; i++) {
		cGeneralMobile* car = gpRaceData->m_pRacer[i]->m_currentMobile;
		Vector position = *car->GetPos();
		int blocked = FindQuadrant(forward, position, up);
		int alive = 1;
		cLegoRacer* player = gpRaceData->m_pRacer[i];
		int type = player->m_racerType;
		if (type != tRacerTypeArcticBoss && type != tRacerTypeMarsBoss) {
			alive = player->m_renderInAllCameras;
		}
		if (blocked == tAIQuadrantAhead && car != m_car && alive != 0) {
			others[count] = car;
			count++;
		}
	}

	if (count != 0) {
		matrix = m_car->GetMatrix();
		forward.m_x = matrix->Get(2);
		forward.m_y = matrix->Get(5);
		forward.m_z = matrix->Get(8);
		forward.m_y = 0.0f;
		if (forward.m_x * forward.m_x + forward.m_z * forward.m_z < 0.001f) {
			unit.Set(0.0f, 0.0f, 1.0f);
			forward = unit;
		}
		else {
			forward.Normalise();
		}

		// Is one of them nearly straight ahead?
		for (i = 0; i < count; i++) {
			Vector toOther = *others[i]->GetPos();
			toOther -= *m_car->GetPos();
			if (toOther.m_x * toOther.m_x + (toOther.m_y * toOther.m_y + toOther.m_z * toOther.m_z) < 0.001f) {
				unit.Set(0.0f, 0.0f, 1.0f);
				toOther = unit;
			}
			else {
				toOther.Normalise();
			}
			float dot = toOther.m_x * forward.m_x + (toOther.m_y * forward.m_y + toOther.m_z * forward.m_z);
			if (dot > 1.0f) {
				dot = 1.0f;
			}
			else if (dot < -1.0f) {
				dot = -1.0f;
			}
			if (dot > PickupMaxDotP) {
				m_input.m_buttons[1] = m_input.m_buttons[1] | 8;
				m_unk0x2e4 = k_unk0x5320b4;
				return;
			}
		}
	}
}

// FUNCTION: LEGORACERS2 0x459460
void cCarAIObject::MrHatesHatesYouAll()
{
	if ((char) m_car->GetControl().GetAIData() == tAIDataRacerCar) {
		sCarAIEventRecord rec;
		rec.m_unk0x00 = ((cLegoCar*) m_car)->m_racer;
		rec.m_unk0x04 = 8;
		FUN_inline_AIEvents()->ProcessMessage(LRMSG_PlayerDemandsWeapon, &rec);
		FUN_inline_AIEvents()->ProcessMessage(LRMSG_PlayerFiresWeapon, ((cLegoCar*) m_car)->m_racer);
	}
	float scale = m_unk0x320 - 0.05f;
	m_unk0x31c = 0;
	m_unk0x320 = scale;
	if (scale < 1.0f) {
		m_unk0x320 = 1.0f;
	}
}

// FUNCTION: LEGORACERS2 0x4594f0
void cCarAIObject::BeginCutScene(Vector& p_pos, Vector& p_dir)
{
	Vector dir = p_dir;
	m_cutSceneApproachPoint = p_pos;
	m_cutScenePoint = p_pos;
	m_cutSceneApproachPoint.m_y = 0.0f;
	m_cutScenePoint.m_y = 0.0f;
	dir.Normalise();
	dir.m_x *= 15.0f;
	dir.m_z *= 15.0f;
	m_cutSceneApproachPoint -= dir;
	m_toApproachPoint = 1;
	m_locked = 1;
	m_unk0x2c8 = tCarAIStateMovingToPoint;
	m_aiReachedTarget = 0;
}

// FUNCTION: LEGORACERS2 0x4595c0
void cCarAIObject::DoMoveToPoint(float p_time)
{
	float low;
	float high;
	Vector* target = &m_dir;
	if (m_toApproachPoint != 0) {
		low = 12.0f;
		high = 17.0f;
		*target = m_cutSceneApproachPoint;
	}
	else {
		low = 7.0f;
		high = 12.0f;
		*target = m_cutScenePoint;
	}
	Vector position = *m_car->GetPos();
	position.m_y = 0.0f;
	*target -= position;
	if (m_dir.GetLengthSquared() < 0.001f) {
		*target = Vector(0.0f, 0.0f, 1.0f);
	}
	float dist = target->Normalise();
	m_input.SetBit0(1);
	m_input.SetBit1(0);
	m_input.SetBit2(0);
	int i = 0;
	if (0 < m_nearCount) {
		sAINear* entry = m_near;
		do {
			if (entry->m_dot > PickupMaxDotP && entry->m_dist < dist) {
				m_target = entry->m_body;
				DoObstacleAvoid();
			}
			i++;
			entry++;
		} while (i < m_nearCount);
	}
	if (m_unk0x2cc > high) {
		m_input.m_buttons[1] = m_input.m_buttons[1] | 2;
	}
	else if (m_unk0x2cc > low) {
		m_input.m_buttons[1] = m_input.m_buttons[1] & 0xfe;
	}
	if (m_toApproachPoint != 0) {
		if (dist < 8.0f) {
			m_toApproachPoint = 0;
		}
	}
	else {
		if (dist < 4.0f) {
			m_input.SetBit1(1);
			m_aiReachedTarget = 1;
		}
	}
}

// SYNTHETIC: LEGORACERS2 0x455d20
// cCarAIObject::`scalar deleting destructor'
