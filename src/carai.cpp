#include "speedconv.h"
#include "gamestatics.h"
#include "racestart.h"
#include "carai.h"

#include "aisupervisor.h"
#include "maths.h"
#include "engineconsts.h"
#include <math.h>
#include "objectfactory.h"
#include "legocar.h"
#include "tornado.h"

// ci-ui merge: views of other units forward inline to the real classes.
#include "inputstate.h"


inline void cCarAICar::PinkEffectRepair() { ((cLegoCar*) this)->PinkEffectRepair(); }

extern float g_unk0x5790d4; // frame time (camera.h)

// Raw access to the members that have no name yet.
#define AT(T, p, off) (*(T*) ((char*) (p) + (off)))
#define F(T, off) AT(T, this, off)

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
static const int PerceptPriority[6] = {2, 5, 3, 4, 6, 0};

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

// GLOBAL: LEGORACERS2 0x56f7c8
static float g_unk0x56f7c8 = k_unk0x5320ac * k_unk0x5320ac;

// GLOBAL: LEGORACERS2 0x56f7dc
static float PickupMaxDotP = (float) cos((float) (g_pi * 0.0055555557f) * 20.0f);

// A random float in [0, 1) from the shared generator (0 when it is not enabled).
static inline float FUN_inline_RandFloat(cRandom* p_random)
{
	if (p_random->m_unk0x48 == 0) {
		return 0.0f;
	}
	unsigned int seed = p_random->m_float0.m_mul * p_random->m_float0.m_seed + p_random->m_float0.m_add;
	p_random->m_float0.m_seed = seed;
	union {
		unsigned int m_bits;
		float m_float;
	} u;
	u.m_bits = (p_random->m_float0.m_mask & seed) | *(unsigned int*) &p_random->m_float0.m_scale;
	return u.m_float - 1.0f;
}

static inline float FUN_inline_RandFloatE(cRandom* p_random)
{
	if (p_random->m_unk0x48 == 0) {
		return 0.0f;
	}
	cRandomFloat* f = &p_random->m_float0;
	f->m_seed = f->m_mul * f->m_seed + f->m_add;
	unsigned int seed = f->m_seed;
	union {
		unsigned int m_bits;
		float m_float;
	} u;
	u.m_bits = (f->m_mask & seed) | *(unsigned int*) &f->m_scale;
	return u.m_float - 1.0f;
}

// Same step without the enable test, through a pointer to the generator (the pointer local is one of the
// named values that set the RNG imul operand tie, matching_rules X15).
static inline float FUN_inline_RandFloatB(cRandom* p_random)
{
	cRandomFloat* f = &p_random->m_float0;
	unsigned int seed = f->m_mul * f->m_seed + f->m_add;
	f->m_seed = seed;
	union {
		unsigned int m_bits;
		float m_float;
	} u;
	u.m_bits = (f->m_mask & seed) | *(unsigned int*) &f->m_scale;
	return u.m_float - 1.0f;
}

// VTABLE: LEGORACERS2 0x532170
class cRegisterCarAIObject : public cObjectFactory {
public:
	cRegisterCarAIObject(const char* p_name) : cObjectFactory(p_name) {}
	// FUNCTION: LEGORACERS2 0x455c70
	virtual cObject* MakeGameObj(int p_unused, sObjectDesc* p_desc) { return new cCarAIObject(p_desc); }
};

// GLOBAL: LEGORACERS2 0x56f7e0
cRegisterCarAIObject g_carAIObjectFactory = cRegisterCarAIObject("cCarAIObject");

// GLOBAL: LEGORACERS2 0x543590
cObjectFactory* g_unk0x543590 = &g_carAIObjectFactory;

// GLOBAL: LEGORACERS2 0x56f818
int cCarAIObject::s_count = 0;

// match-only INLINE-PAD: stands in for a missing real inline (dotland1: the original has more inline call
// sites after its nested Dot / GetLength sites, which cuts Dot's nested share below its size; see notes/workers/dotland1.md)
static inline void FUN_inline_PadDot() {}

// FUNCTION: LEGORACERS2 0x455ca0
cCarAIObject::cCarAIObject(sObjectDesc* p_desc) : cObject(9, p_desc, 0)
{
	m_unk0x2a8 = ++s_count;
}

// FUNCTION: LEGORACERS2 0x455d60
void cCarAIObject::InitialiseObject()
{
	cObject::InitialiseObject();
	ResetObject();
}

// An object is a car when the type byte in its flags is 3.
static inline int FUN_inline_IsCar(cObject* p_object)
{
	return (char) (p_object->m_flags >> 13) == 3;
}

// The AI object that drives a car (cars of the player have it directly, others through +0x39c).
static inline char* FUN_inline_Driver(cCarAICar* p_car)
{
	if (!FUN_inline_IsCar(p_car)) {
		return AT(char*, AT(char*, p_car, 0x39c), 0x5c);
	}
	return (char*) p_car->m_unk0x1bc;
}

// One value of a car's tuning row, read through a float-returning getter: the original copies the plain values
// with fld / fstp (a plain `row[1]` copy is an integer move) and indexes the table from the car number each time.
static inline float FUN_inline_AIParam(int p_car, int p_i)
{
	return AIProfiles[p_car - 1][p_i];
}

// FUNCTION: LEGORACERS2 0x455d80
void cCarAIObject::ResetObject()
{
	if (FUN_inline_IsCar(m_unk0x58)) {
		F(int, 0x324) = AT(int, m_unk0x58->m_unk0x1bc, 0x64) == 5;
	}
	m_unk0x70 = 2100.0f;
	if (m_unk0x60->m_unk0x58 > 0) {
		m_unk0x68 = (sCarAITrack*) AT(int, m_unk0x60, 0x5c);
		m_unk0x6c = 0;
	}
	float f = k_unk0x5320a0;
	f *= 0.5f;
	float v = f * FUN_inline_AIGame()->m_unk0x20; // loaded before the 0x320 store in the listing
	m_unk0x320 = 10000.0f;
	m_unk0x2e0 = 0.0f;
	m_unk0x2d0 = 0.0f;
	m_unk0x2e4 = 0.0f;
	v += f;
	m_unk0x254 = v;
	m_unk0x2c8 = 0;
	m_unk0x278 = Vector(0.0f, 0.0f, 1.0f);
	F(int, 0x1f8) = m_unk0x2a8;
	m_unk0x2b0 = 1;
	F(int, 0x2ac) = 0;
	m_unk0x2cc = 0.0f;
	m_unk0x2ec = Vector(0.0f, 0.0f, 0.0f);
	m_unk0x26c = 1;
	m_unk0x2a4 = 1;
	m_unk0x2c0 = 10000.0f;
	F(float, 0x2d8) = 0.0f;
	m_unk0x2c4 = 0.0f;
	F(int, 0x2dc) = 0;
	F(float, 0x2e8) = 0.0f;
	m_unk0x2d4 = 0.0f;
	F(int, 0x2b8) = 0;
	m_unk0x304 = 0;
	F(int, 0x23c) = 0;
	F(int, 0x30c) = 0;
	m_unk0x310 = 10001.0f;
	m_unk0x314 = 0.0f;
	m_unk0x31c = 0;
	m_unk0x318 = 0;
	F(int, 0x218) = 0;
	F(int, 0x238) = 0;
	m_unk0x284 = 0;
	F(int, 0x328) = 0;
	sCarAINear* entry = m_unk0x74;
	for (; entry != (sCarAINear*) &m_unk0x1f4; entry++) {
		entry->m_unk0x00 = 0;
		entry->m_unk0x04 = 0;
		entry->m_unk0x08 = 0;
	}
	m_unk0x1f4 = 0;
	int p = m_unk0x2a8;
	m_unk0x240 = FUN_inline_AIParam(p, 0) * FUN_inline_AIGame()->m_unk0x20;
	m_unk0x244 = FUN_inline_AIParam(p, 1);
	F(float, 0x248) = FUN_inline_AIParam(p, 2);
	m_unk0x24c = FUN_inline_AIParam(p, 3) * FUN_inline_AIGame()->m_unk0x20;
	m_unk0x250 = FUN_inline_AIParam(p, 4);
	m_unk0x5c.m_unk0x02 = 0;
	m_unk0x5c.m_unk0x03 = 0;
	m_unk0x5c.SetBit0(0);
	m_unk0x5c.SetBit1(0);
	m_unk0x5c.SetBit2(0);
	Vector* position = m_unk0x58->m_body.VTable0x14();
	m_unk0x1fc = *position;
	m_unk0x2f8 = *position;
	m_unk0x208 = *m_unk0x58->m_body.VTable0x1c();
}

// FUNCTION: LEGORACERS2 0x456010
void cCarAIObject::StartSequenceInitiated()
{
	float base = RS_PowerWindowTime + RS_PowerWindowTime;
	cRandom* random = GetRandomWrapper();
	float roll = FUN_inline_RandFloat(random);
	if (roll < m_unk0x24c) {
		cRandom* random2 = GetRandomWrapper();
		float jitter;
		if (random2->m_unk0x48 == 0) {
			jitter = -1.0f;
		}
		else {
			// `* 2.0f` (emitted as fadd st,st) rather than `g + g`: one arithmetic node less, which sets
			// the RNG imul operand tie (matching_rules X15).
			jitter = FUN_inline_RandFloatB(random2) * 2.0f - 1.0f;
		}
		m_unk0x2c0 = RS_PowerStepTime * jitter + base;
		m_unk0x320 = k_unk0x53208c;
		return;
	}
	m_unk0x2c0 = RS_PowerStepTime + base;
	m_unk0x320 = k_unk0x53208c;
}

// Whether the car is NOT driven by this AI (its driving mode, +0x68 of the car's driver, is not 2); cars of the
// player have the driver directly, others through +0x39c. The compare is in each arm: the original's two arms each
// clear the setne register and tail-merge into one `cmp eax, 2; setne bl`.
static inline int FUN_inline_NotDriven(cCarAICar* p_car)
{
	if (FUN_inline_IsCar(p_car)) {
		return AT(int, p_car->m_unk0x1bc, 0x68) != 2;
	}
	return AT(int, AT(char*, AT(char*, p_car, 0x39c), 0x5c), 0x68) != 2;
}

// The checkpoint record of a car in the supervisor's table (0 if it has none).
static inline char* FUN_inline_CarRecord(char* p_supervisor, cCarAICar* p_car)
{
	for (int i = 0; i < AT(int, p_supervisor, 0x138); i++) {
		if (AT(cCarAICar*, p_supervisor, 0x140 + i * 0x44) == p_car) {
			return p_supervisor + 0x140 + i * 0x44;
		}
	}
	return 0;
}

// Squared length of three floats passed by value (loaded z, y, x; summed (x x + y y) + z z).
static inline float FUN_inline_LenSq3(float p_x, float p_y, float p_z)
{
	return (p_x * p_x + p_y * p_y) + p_z * p_z;
}

// FUNCTION: LEGORACERS2 0x4560f0
int cCarAIObject::UpdateObject(float p_time)
{
	cCarAICar* car = m_unk0x58;
	m_unk0x5c.m_unk0x02 = 0;
	m_unk0x5c.m_unk0x03 = 0;
	m_unk0x5c.m_flags = 0;
	m_unk0x5c.m_unk0x00 = 0;
	int other = FUN_inline_NotDriven(car);
	if (F(int, 0x324) != 0) {
		F(float, 0x31c) += p_time;
		if (F(float, 0x31c) > m_unk0x320) {
			MrHatesHatesYouAll();
		}
	}
	m_unk0x2d4 += p_time;
	F(float, 0x23c) = F(float, 0x23c) - p_time;
	if (F(float, 0x23c) < 0.0f) {
		unsigned int flags = 0;
		int mode = 0;
		if (FUN_inline_IsCar(m_unk0x58)) {
			mode = AT(int, m_unk0x58, 0x1d8);
			flags = AT(unsigned int, m_unk0x58->m_unk0x1bc, 0xd8) & 4;
		}
		if (mode == 4 && !flags) {
			if (g_unk0x554450 != 4) {
				Matrix* matrix = m_unk0x58->m_body.VTable0x18();
				// Built with the inline Vector constructor: the inlined call also sets the x87 operand tie of the
				// velocity length-squared below (matching_rules X15).
				Vector up(matrix->m_m[0][1], matrix->m_m[1][1], matrix->m_m[2][1]);
				up.Normalise();
				if (up.m_y > 0.95f) {
					m_unk0x1fc = *m_unk0x58->m_body.VTable0x14();
					m_unk0x208 = *m_unk0x58->m_body.VTable0x1c();
				}
			}
			else {
				sCarAINode* node = &m_unk0x68->m_nodes[m_unk0x6c];
				m_unk0x1fc = node->m_pos;
				Vector dir = node->m_dir;
				if (m_unk0x2b0 == 0) {
					dir.m_x = -dir.m_x;
					dir.m_y = -dir.m_y;
					dir.m_z = -dir.m_z;
				}
				m_unk0x208.CreateLineOfSightOri(dir, Vector(0.0f, 0.0f, 0.0f), Vector(0.0f, 1.0f, 0.0f), 0);
			}
			F(float, 0x23c) = 2.0f;
		}
	}
	if (++F(int, 0x1f8) & 1) {
		Matrix* matrix = m_unk0x58->m_body.VTable0x18();
		Vector facing;
		float fx = matrix->m_m[0][2];
		facing.m_x = fx;
		float fy = matrix->m_m[1][2];
		facing.m_y = fy;
		float fz = matrix->m_m[2][2];
		facing.m_z = fz;
		Vector& velocity = m_unk0x2ec;
		velocity = m_unk0x58->m_unk0x118;
		if (velocity.GetLengthSquared() < 0.0001f) {
			m_unk0x2cc = 0.0f;
		}
		else {
			float speed = velocity.Normalise();
			facing = velocity;
			m_unk0x2cc = speed;
		}
		if (m_unk0x60->m_unk0x58 > 0 && m_unk0x68 != 0) {
			m_unk0x270 = (int) m_unk0x68;
			m_unk0x274 = m_unk0x6c;
			((cAISupervisor*) m_unk0x60)->FindNextPoint((cAISection**) &m_unk0x68, &m_unk0x6c,
													 (float*) m_unk0x58->m_body.VTable0x14(), (float*) &facing,
													 m_unk0x2b0, F(int, 0x2ac), F(int, 0x328));
		}
	}
	if (F(int, 0x1f8) == 25) {
		F(int, 0x1f8) = 0;
	}
	if (m_unk0x60->m_unk0x58 > 0 && m_unk0x68 != 0) {
		float limit = m_unk0x68->m_unk0xa4;
		if (m_unk0x58->m_body.VTable0x14()->m_y < limit) {
			m_unk0x270 = (int) m_unk0x68;
			m_unk0x274 = m_unk0x6c;
			((cAISupervisor*) m_unk0x60)->FindWhereIAm((cAISection**) &m_unk0x68, &m_unk0x6c,
													 (float*) m_unk0x58->m_body.VTable0x14());
			limit = m_unk0x68->m_unk0xa4;
			if (m_unk0x58->m_body.VTable0x14()->m_y < limit - 100.0f) {
				PinkMe();
			}
		}
	}
	if (FUN_inline_AIGame()->m_unk0x08 == 3 || other) {
		return 1;
	}
	if (F(int, 0x1f8) == 1) {
		PerceiveEnvironment();
	}
	if (F(int, 0x1f8) == 9) {
		if (g_unk0x554450 == 4) {
			CheckpointTest(m_unk0x2d4);
		}
		m_unk0x2d4 = 0.0f;
	}
	if (F(int, 0x1f8) == 17) {
		if (FUN_inline_IsCar(m_unk0x58) && m_unk0x26c == 0) {
			cAIEntity* entity = FUN_inline_AIEvents()->DoesRacerHaveAWeapon(m_unk0x58->m_unk0x1bc);
			if (entity != 0) {
				DoWeaponUsage(entity);
			}
			DoRageUsage();
		}
		cCarAICar* c = m_unk0x58;
		if (!FUN_inline_IsCar(c)) {
			F(int, 0x2ac) = 1;
		}
		else if (AT(float, c, 0x2bc) / AT(float, c, 0x2b0) < m_unk0x244 * 0.5f) {
			F(int, 0x2ac) = 1;
		}
		else {
			F(int, 0x2ac) = 0;
		}
		if (m_unk0x26c == 0) {
			ExaminePerception();
		}
		else {
			UpdateLockedState();
		}
	}
	switch (m_unk0x2c8) {
	case 7:
		Recovering();
		break;
	case 5:
		m_unk0x2c0 = m_unk0x2c0 - p_time;
		if (m_unk0x2c0 < 0.0f) {
			F(float, 0x2d8) = k_unk0x53207c + 1.0f;
			if (IsTrackAIIsCrapAt() != 0) {
				IAmStuckHelpMe();
			}
		}
		break;
	case 2:
	case 6:
		m_unk0x2c0 = m_unk0x2c0 - p_time;
		if (m_unk0x2c0 < 0.0f) {
			m_unk0x2c8 = 1;
			m_unk0x26c = 0;
		}
		break;
	case 10:
		m_unk0x2c0 = m_unk0x2c0 - p_time;
		if (m_unk0x2c0 < 0.0f) {
			m_unk0x2c8 = 9;
		}
		break;
	case 3:
		Following(p_time);
		break;
	case 9:
		DoMoveToPoint(p_time);
		break;
	}
	if (F(int, 0x238) >= 2) {
		IAmStuckHelpMe();
		F(int, 0x238) = 0;
	}
	int state = m_unk0x2c8;
	if (state == 5) {
		F(float, 0x2d8) += p_time;
	}
	if (m_unk0x2c8 == 0) {
		m_unk0x2c0 = m_unk0x2c0 - p_time;
		if (m_unk0x2c0 < 0.0f) {
			m_unk0x2c8 = 1;
			m_unk0x26c = 0;
			DecideWhereToGo(p_time);
		}
	}
	else if (F(float, 0x2d8) > k_unk0x53207c) {
		switch (state) {
		case 6:
			IAmStuckHelpMe();
			break;
		case 5:
			m_unk0x5c.m_unk0x02 = 0;
			m_unk0x5c.SetBit0(0);
			m_unk0x5c.SetBit1(0);
			m_unk0x5c.SetBit2(1);
			m_unk0x2c8 = 6;
			F(int, 0x238) = F(int, 0x238) + 1;
			*(int*) &m_unk0x2c0 = *(int*) &k_unk0x532080;
			m_unk0x26c = 1;
			F(float, 0x2d8) = 0.0f;
			break;
		default:
			m_unk0x5c.m_unk0x02 = 0;
			m_unk0x5c.SetBit1(1);
			m_unk0x5c.SetBit0(0);
			m_unk0x5c.SetBit2(1);
			m_unk0x2c8 = 5;
			m_unk0x2c0 = 1.0f;
			m_unk0x26c = 1;
			F(float, 0x2d8) = 0.0f;
			break;
		}
	}
	else {
		DecideWhereToGo(p_time);
	}
	if (m_unk0x2c8 != 0 && m_unk0x2c8 != 7 && m_unk0x60->m_unk0x58 > 0 && m_unk0x68 != 0) {
		if (m_unk0x270 == (int) m_unk0x68 && m_unk0x274 == m_unk0x6c) {
			F(float, 0x2d8) += p_time;
		}
		else {
			F(float, 0x2d8) = 0.0f;
		}
	}
	cAIEntity* entity = FUN_inline_AIEvents()->DoesRacerHaveAWeapon(m_unk0x58->m_unk0x1bc);
	if (entity != 0 && m_unk0x2e4 <= 0.0f) {
		F(float, 0x2e8) += p_time;
	}
	else {
		F(float, 0x2e8) = 0.0f;
	}
	if (F(float, 0x2e8) > k_unk0x532088) {
		F(float, 0x2e8) = 0.0f;
		*(int*) &m_unk0x2e4 = *(int*) &k_unk0x5320b4;
		m_unk0x5c.SetBit3(1);
	}
	if (m_unk0x2e4 > 0.0f) {
		m_unk0x2e4 = m_unk0x2e4 - p_time;
	}
	else {
		m_unk0x5c.SetBit3(0);
	}
	if (g_unk0x554450 == 4 && FUN_inline_AIMode()->m_unk0x64 != 0) {
		char* record = FUN_inline_CarRecord((char*) FUN_inline_AIMode()->m_unk0x64, m_unk0x58);
		if (record != 0 && AT(int, record, 0x2c) > AT(int, record, 0x30)) {
			F(int, 0x218) = 0;
			m_unk0x5c.SetBit4(0);
			m_unk0x5c.SetBit3(0);
		}
	}
	char* owner = FUN_inline_Driver(m_unk0x58);
	if (((AT(unsigned int, owner, 0xd8) & 1) == 1 && m_unk0x2c8 != 0) || g_unk0x572f94 != 0) {
		m_unk0x5c.m_unk0x02 = 0;
		m_unk0x5c.m_unk0x03 = 0;
		m_unk0x5c.m_unk0x00 = 0;
		m_unk0x5c.m_flags = 0;
	}
	return 1;
}

static inline float FUN_inline_MGet(Matrix* p_m, int p_r, int p_c) { return p_m->m_m[p_r][p_c]; }

// FUNCTION: LEGORACERS2 0x456a00
void cCarAIObject::DecideWhereToGo(float p_time)
{
	sCarAINode* node = 0;
	if (0 < m_unk0x60->m_unk0x58 && m_unk0x68 != 0) {
		node = &m_unk0x68->m_nodes[m_unk0x6c];
	}
	Vector target;
	if (m_unk0x2c8 == 1) {
		Vector ref;
		if (m_unk0x2ec.m_x == 0.0f && m_unk0x2ec.m_z == 0.0f) {
			Matrix* matrix = m_unk0x58->m_body.VTable0x18();
			ref.m_x = FUN_inline_MGet(matrix, 0, 2);
			ref.m_y = FUN_inline_MGet(matrix, 1, 2);
			ref.m_z = FUN_inline_MGet(matrix, 2, 2);
		}
		else {
			ref = m_unk0x2ec;
		}
		if (m_unk0x60->m_unk0x58 > 0 && m_unk0x68 != 0) {
			((cAISupervisor*) m_unk0x60)->GetAverageCurve((cAISection**) &m_unk0x68, &m_unk0x6c, (float*) m_unk0x58->m_body.VTable0x14(), m_unk0x2b0,
									(float*) &target, F(int, 0x2ac), ref);
		}
		else {
			target = m_unk0x278;
		}
	}
	else {
		target = m_unk0x278;
	}
	// one vector for the facing column, the right column and the offset to the node (orig [esp+0x20])
	Vector axis;
	cCarAIBody* body = &m_unk0x58->m_body;
	Matrix* matrix = body->VTable0x18();
	axis.m_y = FUN_inline_MGet(matrix, 1, 2);
	axis.m_z = FUN_inline_MGet(matrix, 2, 2);
	axis.m_x = FUN_inline_MGet(matrix, 0, 2);
	if (target.GetLengthSquared() < 0.001f) {
		target = Vector(0.0f, 0.0f, 1.0f);
	}
	if (axis.GetLengthSquared() < 0.001f) {
		axis = Vector(0.0f, 0.0f, 1.0f);
	}
	axis.Normalise();
	target.Normalise();
	float dot = (axis.m_z * target.m_z + axis.m_x * target.m_x) + axis.m_y * target.m_y;
	if (dot > 1.0f) {
		dot = 1.0f;
	}
	else if (dot < -1.0f) {
		dot = -1.0f;
	}
	float steer = (float) sqrt(1.0f - dot);
	body = &m_unk0x58->m_body;
	matrix = body->VTable0x18();
	axis.m_x = FUN_inline_MGet(matrix, 0, 0);
	axis.m_y = FUN_inline_MGet(matrix, 1, 0);
	axis.m_z = FUN_inline_MGet(matrix, 2, 0);
	if (axis.GetLengthSquared() < 0.001f) {
		axis = Vector(1.0f, 0.0f, 0.0f);
	}
	axis.Normalise();
	float side = (axis.m_z * target.m_z + axis.m_x * target.m_x) + axis.m_y * target.m_y;
	if (steer < 0.2f) {
		m_unk0x2e0 += p_time;
	}
	else {
		m_unk0x2e0 = 0.0f;
	}
	if (side < 0.0f) {
		steer = -steer;
	}
	if (m_unk0x2c8 == 1 && node != 0) {
		axis = node->m_pos;
		axis -= *m_unk0x58->m_body.VTable0x14();
		matrix = m_unk0x58->m_body.VTable0x18();
		Vector up(matrix->m_m[0][1], matrix->m_m[1][1], matrix->m_m[2][1]);
		Vector dir = node->m_dir;
		if (m_unk0x2b0 == 0) {
			dir.m_x = -dir.m_x;
			dir.m_z = -dir.m_z;
		}
		Vector cross;
		cross.FUN_inline_Cross(up, dir);
		if (cross.GetLengthSquared() < 0.001f) {
			cross = Vector(0.0f, 1.0f, 0.0f);
		}
		else {
			cross.Normalise();
		}
		float lat = (axis.m_z * cross.m_z + axis.m_x * cross.m_x) + axis.m_y * cross.m_y;
		float right18 = node->m_unk0x18;
		float right1c = node->m_unk0x1c;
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
			body = &m_unk0x58->m_body;
			m_unk0x2f8 = *body->VTable0x14();
			m_unk0x310 = m_unk0x30c;
		}
		steer = steer - (m_unk0x310 - m_unk0x30c) * 0.6f;
		UpdateDesiredPathOffset();
		lat = m_unk0x30c;
		if (lat < 0.0f) {
			lat = -lat;
		}
		if (absLat < 10.0f && lat > k_unk0x532068 && m_unk0x2cc > k_unk0x532090) {
			m_unk0x5c.m_flags = m_unk0x5c.m_flags | 2;
			steer = (m_unk0x244 + 1.0f) * steer;
			m_unk0x2c0 += p_time;
		}
		else if (lat > 1.0f) {
			// the original clears bit 0 and jumps into the branch above at its STORE (0x456fbc, past
			// `or al, 2`): bit 1 is NOT set here (rt7, REAL BUG: we set it - AI racer 3 braked at race
			// frame 2565, the hooked race's and the demo's first divergence)
			m_unk0x5c.SetBit0(0);
			steer = (m_unk0x244 + 1.0f) * steer;
			m_unk0x2c0 += p_time;
		}
		else {
			m_unk0x5c.SetBit1(0);
			m_unk0x5c.SetBit0(1);
			m_unk0x5c.SetBit2(0);
			m_unk0x2c0 = 0.0f;
		}
		if (lat > 0.5f) {
			m_unk0x2e0 = 0.0f;
		}
		unsigned short extra = AT(unsigned short, node, 0x20);
		float speedScale = (float) extra * 0.01f;
		if (FUN_inline_IsCar(m_unk0x58)) {
			speedScale = (AT(float, m_unk0x58->m_unk0x1bc, 0x7c) + 1.0f) * speedScale;
		}
		speedScale = 1.0f - speedScale;
		float low;
		float high;
		if (FUN_inline_AIGame()->m_unk0x0c == 1) {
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
				m_unk0x5c.SetBit1(1);
			}
			else if (low < m_unk0x2cc) {
				m_unk0x5c.SetBit0(0);
			}
		}
		if (FUN_inline_IsCar(m_unk0x58) && low < m_unk0x2cc && AT(float, m_unk0x58, 0x260) > 4.0f) {
			m_unk0x5c.SetBit0(0);
		}
		if ((m_unk0x5c.m_flags & 0x10) == 0 && m_unk0x2cc > m_unk0x254) {
			m_unk0x5c.SetBit0(0);
		}
		if (m_unk0x2c0 > k_unk0x532074) {
			m_unk0x270 = (int) m_unk0x68;
			m_unk0x274 = m_unk0x6c;
			((cAISupervisor*) m_unk0x60)->FindWhereIAm((cAISection**) &m_unk0x68, &m_unk0x6c, (float*) m_unk0x58->m_body.VTable0x14());
			m_unk0x2c8 = 7;
		}
	}
	if (!FUN_inline_IsCar(m_unk0x58)) {
		if (steer > 0.1f) {
			steer = 1.0f;
		}
		else if (steer < -0.1f) {
			steer = -1.0f;
		}
		m_unk0x5c.SetBit1(0);
		m_unk0x5c.SetBit0(1);
		m_unk0x314 = 0.0f;
	}
	float out = steer;
	if (steer < -1.0f) {
		out = -1.0f;
	}
	else if (steer > 1.0f) {
		out = 1.0f;
	}
	m_unk0x5c.m_unk0x02 = (char) (int) (out * 127.0f);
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

		Matrix* matrix = m_unk0x58->m_body.VTable0x18();
		Vector right(matrix->m_m[0][2], matrix->m_m[1][2], matrix->m_m[2][2]);
		matrix = m_unk0x58->m_body.VTable0x18();
		Vector up(matrix->m_m[0][1], matrix->m_m[1][1], matrix->m_m[2][1]);
		for (int i = 0; i < m_unk0x1f4 && !found; i++) {
			if (FUN_inline_IsCar(m_unk0x74[i].m_unk0x08->m_unk0x04) && m_unk0x74[i].m_unk0x00 < g_unk0x56f7c8) {
				Vector toOther = *m_unk0x74[i].m_unk0x08->VTable0x14();
				toOther -= *m_unk0x58->m_body.VTable0x14();
				int quadrant = FindQuadrant(&right, &toOther, &up);
				if ((left && quadrant == 3) || (!left && quadrant == 1)) {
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
	F(float, 0x2d8) = g_unk0x5790d4 * 0.3f + F(float, 0x2d8);
	if (0 < m_unk0x60->m_unk0x58 && m_unk0x68 != 0) {
		sCarAINode* node = &m_unk0x68->m_nodes[m_unk0x6c];
		float* n = (float*) node;
		m_unk0x278 = node->m_pos;
		m_unk0x278 -= *m_unk0x58->m_body.VTable0x14();
		const Vector& tv = m_unk0x278;
		if (FUN_inline_LenSq3(tv.m_x, tv.m_y, tv.m_z) < 0.001f) {
			m_unk0x278 = Vector(0.0f, 0.0f, 1.0f);
		}
		float dist = m_unk0x278.Normalise();
		float smaller = __min(n[6], n[7]);
		if (dist < smaller) {
			m_unk0x2c8 = 1;
			m_unk0x2d8 = 0;
		}
		else if (smaller * 4.0f > dist) {
			{
				float t = (dist - smaller) / (smaller * 3.0f);
				Matrix* matrix = m_unk0x58->m_body.VTable0x18();
				Vector out;
				((cAISupervisor*) m_unk0x60)->GetAverageCurve((cAISection**) &m_unk0x68, &m_unk0x6c, (float*) m_unk0x58->m_body.VTable0x14(), m_unk0x2b0, (float*) &out, 0,
										FUN_inline_Vec3(matrix->m_m[0][2], matrix->m_m[1][2], matrix->m_m[2][2]));
				float rest;
				out.m_x *= (rest = 1.0f - t);
				out.m_y *= rest;
				out.m_z *= rest;
				m_unk0x278 *= t;
				m_unk0x278 += out;
			}
		}
	}
	m_unk0x5c.SetBit0(1);
	m_unk0x5c.SetBit1(0);
	m_unk0x5c.SetBit2(0);
}

// FUNCTION: LEGORACERS2 0x457670
void cCarAIObject::Following(float p_time)
{
	Vector* target = &m_unk0x278;
	*target = *m_unk0x284->VTable0x14();
	Vector* position = m_unk0x58->m_body.VTable0x14();
	target->m_x = target->m_x - position->m_x;
	target->m_y = target->m_y - position->m_y;
	target->m_z = target->m_z - position->m_z;
	if (m_unk0x278.GetLengthSquared() < 0.001f) {
		*target = FUN_inline_Vec3(0.0f, 0.0f, 1.0f);
	}
	float len = target->Normalise();
	if (len > m_unk0x2c4 || m_unk0x304 != 0) {
		m_unk0x2c0 = m_unk0x2c0 - p_time;
	}
	m_unk0x2c4 = len;
	if (m_unk0x2c0 < 0.0f) {
		m_unk0x2c8 = 1;
		m_unk0x26c = 0;
		if (m_unk0x304 != 0) {
			m_unk0x5c.SetBit3(1);
			*(int*) &m_unk0x2e4 = *(int*) &k_unk0x5320b4;
			m_unk0x304 = 0;
		}
	}
	m_unk0x5c.SetBit0(1);
	m_unk0x5c.SetBit1(0);
	m_unk0x5c.SetBit2(0);
}

// FUNCTION: LEGORACERS2 0x4577b0
void cCarAIObject::ExaminePerception()
{
	if (!FUN_inline_IsCar(m_unk0x58) || m_unk0x1f4 == 0) {
		return;
	}
	if (m_unk0x1f4 > 1) {
		m_unk0x308 = 0;
		int swapped;
		do {
			swapped = 0;
			for (int i = 0; i < m_unk0x1f4 - 1; i++) {
				if (m_unk0x74[i].m_unk0x04 < m_unk0x74[i + 1].m_unk0x04) {
					swapped = 1;
					sCarAINear tmp = m_unk0x74[i + 1];
					m_unk0x74[i + 1] = m_unk0x74[i];
					m_unk0x74[i] = tmp;
				}
			}
		} while (swapped);
	}
	cCarAIOther* saved = m_unk0x284;
	int selected = -1;
	int found = 0;
	for (int j = 0; j < 6;) {
		found = 0;
		for (int i = 0; i < m_unk0x1f4;) {
			m_unk0x284 = m_unk0x74[i].m_unk0x08;
			int type = (char) (m_unk0x284->m_unk0x04->m_flags >> 13);
			if (type == PerceptPriority[j]) {
				switch (type) {
				case 4: {
					cRandom* r = GetRandomWrapper();
					if (FUN_inline_RandFloatE(r) >= m_unk0x250) {
						break;
					}
				}
				case 0:
					if (m_unk0x70 * 0.5f > m_unk0x74[i].m_unk0x00) {
						found = DoObstacleAvoid();
					}
					break;
				case 3:
					if (m_unk0x70 * 0.5f > m_unk0x74[i].m_unk0x00) {
						found = DoCarInteraction();
					}
					break;
				case 5:
					if (m_unk0x70 * 0.5f > m_unk0x74[i].m_unk0x00) {
						found = DoCheckpointInteraction();
					}
					break;
				case 2:
					if (m_unk0x74[i].m_unk0x04 > PickupMaxDotP) {
						found = DoPowerupCollect();
					}
					break;
				case 6:
					if (m_unk0x2c8 == 9 && m_unk0x70 * 0.5f > m_unk0x74[i].m_unk0x00) {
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
				i = m_unk0x1f4;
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
		m_unk0x284 = saved;
		return;
	}
	if (m_unk0x284 != saved) {
		F(int, 0x328) = 0;
		if (FUN_inline_IsCar(m_unk0x74[selected].m_unk0x08->m_unk0x04)) {
			cRandom* r = GetRandomWrapper();
			if (FUN_inline_RandFloat(r) < m_unk0x250) {
				F(int, 0x328) = (int) m_unk0x284->m_unk0x04;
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
	Vector position = *m_unk0x284->VTable0x14();
	// one float local for the radius argument and, later, the closeness (orig [esp+8] for both)
	float closeness = m_unk0x284->m_unk0x04->m_unk0x50;
	float hitFrac = ApproxCollisionPredict(&position, closeness);
	if (hitFrac > 1.0f) {
		return 0;
	}
	closeness = 1.0f - hitFrac;
	position = *m_unk0x284->VTable0x14();
	Vector* own = m_unk0x58->m_body.VTable0x14();
	position.m_x = position.m_x - own->m_x;
	position.m_y = position.m_y - own->m_y;
	position.m_z = position.m_z - own->m_z;
	Vector aim;
	{
		Matrix* matrix = m_unk0x58->m_body.VTable0x18();
		Vector forward;
		{ float t = matrix->m_m[0][2]; forward.m_x = t; }
		{ float t = matrix->m_m[1][2]; forward.m_y = t; }
		{ float t = matrix->m_m[2][2]; forward.m_z = t; }
		if (m_unk0x2c8 == 1 && m_unk0x60->m_unk0x58 > 0 && m_unk0x68 != 0) {
			((cAISupervisor*) m_unk0x60)->GetAverageCurve((cAISection**) &m_unk0x68, &m_unk0x6c, (float*) m_unk0x58->m_body.VTable0x14(), m_unk0x2b0, (float*) &aim, 0, forward);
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
	side.FUN_inline_Cross(axis, position);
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
	RotVectorAroundAnAxis(&aim, &axis, ((closeness * 0.5f) + 0.5f) * angle, 0);
	m_unk0x278 = aim;
	m_unk0x2c8 = (m_unk0x2c8 != 9) ? 2 : 10;
	m_unk0x2c0 = k_unk0x532078;
	m_unk0x5c.SetBit0(1);
	m_unk0x5c.SetBit1(0);
	m_unk0x5c.SetBit2(0);
	if (m_unk0x2cc > k_unk0x532094) {
		if (closeness > 0.5f) {
			m_unk0x5c.SetBit0(0);
		}
		if (closeness > 0.8f) {
			m_unk0x5c.SetBit1(1);
		}
	}
	return 1;
}

// The other car's collision shape (+0x48 -> +8): +8 is its radius.
struct sCarAIShapeRadius {
	int m_unk0x00[2];
	float m_radius; // 0x08
};

// FUNCTION: LEGORACERS2 0x457dd0
int cCarAIObject::DoCarInteraction()
{
	int result = 0;
	float diff = m_unk0x314 - m_unk0x310;
	if (diff > 0.05f || diff < -0.05f
		|| (FUN_inline_IsCar(m_unk0x58) && AT(int, AT(char*, m_unk0x284->m_unk0x04, 0x1bc), 0x80) == 0)) {
		return 0;
	}
	Vector other = *m_unk0x284->VTable0x14();
	float r = ((sCarAIShapeRadius*) AT(void*, m_unk0x284->m_unk0x04->m_unk0x48, 8))->m_radius;
	r = ApproxCollisionPredict(&other, r);
	Vector* velocity = &m_unk0x58->m_unk0x118;
	m_unk0x2ec = *velocity;
	Vector own = *velocity;
	if (own.GetLengthSquared() > 0.001f) {
		own.Normalise();
	}
	Vector theirs = ((cCarAICar*) m_unk0x284->m_unk0x04)->m_unk0x118;
	// The original takes the other car's velocity for the closing speed BEFORE normalising it (the normalised
	// copy is not used afterwards).
	float relative = m_unk0x2cc - own.Dot(theirs);
	if (theirs.GetLengthSquared() >= 0.001f) {
		theirs.Normalise();
	}
	if (r < 1.0) {
		Vector position = *m_unk0x58->m_body.VTable0x14();
		other -= position;
		float dist = other.Normalise();
		cRandom* rnd = GetRandomWrapper();
		if (FUN_inline_RandFloat(rnd) >= m_unk0x240) {
			if ((relative > k_unk0x5320a4 && dist < 20.0f) || (relative > k_unk0x5320a8 && dist < 5.0f)) {
				result = DoObstacleAvoid();
			}
			else if (relative > 0.0f && relative < k_unk0x5320a8 && dist < k_unk0x5320ac) {
				if (m_unk0x314 > 0.05f) {
					*(int*) &m_unk0x314 = *(int*) &k_unk0x532070;
				}
				else if (m_unk0x314 < -0.05f) {
					m_unk0x314 = -k_unk0x532070;
				}
				else {
					cRandom* r2 = GetRandomWrapper();
					if (r2->m_unk0x48 != 0 && FUN_inline_RandFloat(r2) > 0.5f) {
						*(int*) &m_unk0x314 = *(int*) &k_unk0x532070;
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
	Matrix* matrix = m_unk0x58->m_body.VTable0x18();
	Vector right;
	{ float t = matrix->m_m[0][2]; right.m_x = t; }
	{ float t = matrix->m_m[1][2]; right.m_y = t; }
	{ float t = matrix->m_m[2][2]; right.m_z = t; }
	matrix = m_unk0x58->m_body.VTable0x18();
	Vector up;
	{ float t = matrix->m_m[0][1]; up.m_x = t; }
	{ float t = matrix->m_m[1][1]; up.m_y = t; }
	{ float t = matrix->m_m[2][1]; up.m_z = t; }
	Vector toTarget = *m_unk0x284->VTable0x14();
	Vector* position = m_unk0x58->m_body.VTable0x14();
	toTarget.m_x = toTarget.m_x - position->m_x;
	toTarget.m_y = toTarget.m_y - position->m_y;
	toTarget.m_z = toTarget.m_z - position->m_z;
	if (FindQuadrant(&right, &toTarget, &up) == 0) {
		matrix = m_unk0x284->VTable0x18();
		Vector right2;
		{ float t = matrix->m_m[0][2]; right2.m_x = t; }
		{ float t = matrix->m_m[1][2]; right2.m_y = t; }
		{ float t = matrix->m_m[2][2]; right2.m_z = t; }
		matrix = m_unk0x284->VTable0x18();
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
		if (FindQuadrant(&right2, &back, &up) == 0) {
			Vector other = *m_unk0x284->VTable0x14();
			float distance = ((sCarAIShapeRadius*) AT(void*, m_unk0x284->m_unk0x04->m_unk0x48, 8))->m_radius;
			distance = ApproxCollisionPredict(&other, distance);
			if (distance <= 1.0f && distance < 0.8f) {
				return 0;
			}
			result = 1;
			F(float, 0x314) = 0.0f;
			F(int, 0x308) = 1;
		}
	}
	return result;
}

// The original's in-place `t = up x t` (0x458340): only b's z is saved; y is stored first and z and x then read
// the NEW y (the original keeps `0.0 - t.x` and `t.z - 0.0` unfolded: the 0.0 is the propagated y, x87d).
// Exact only when p_b's new y does not change the z / x terms (here p_a = (0, 1, 0)); Vector::FUN_inline_Cross
// (x, y locals, z first) is right for its 30+ other users (L3g).
static inline void FUN_inline_CrossInPlace(Vector& p_t, const Vector& p_a, const Vector& p_b)
{
	float z = p_b.m_z;
	p_t.m_y = (p_a.m_z * p_b.m_x) - (p_a.m_x * p_b.m_z);
	p_t.m_z = (p_a.m_x * p_b.m_y) - (p_a.m_y * p_b.m_x);
	p_t.m_x = (p_a.m_y * z) - (p_a.m_z * p_b.m_y);
}

// FUNCTION: LEGORACERS2 0x458340
int cCarAIObject::DoPowerupCollect()
{
	if (FUN_inline_AIEvents()->DoesRacerHaveAWeapon(m_unk0x58->m_unk0x1bc) != 0) {
		return 0;
	}
	int result = 0;
	sCarAITrack* track = m_unk0x68;
	int index = m_unk0x6c;
	Vector position = *m_unk0x284->VTable0x14();
	((cAISupervisor*) m_unk0x60)->FindWhereIAm((cAISection**) &track, &index, (float*) &position);
	if (((cAISupervisor*) m_unk0x60)->IsPointInFront((cAISection*) m_unk0x68, m_unk0x6c, (cAISection*) track, index, m_unk0x2b0, 1) != 0) {
		sCarAINode* node = &track->m_nodes[index];
		Vector d = node->m_pos;
		d.m_x = d.m_x - position.m_x;
		d.m_z = d.m_z - position.m_z;
		Vector t = node->m_dir;
		if (m_unk0x2b0 == 0) {
			t.m_x = -t.m_x;
			t.m_z = -t.m_z;
		}
		FUN_inline_CrossInPlace(t, Vector(0.0f, 1.0f, 0.0f), t);
		float zz = t.m_z * t.m_z;
		if ((zz + t.m_y * t.m_y) + t.m_x * t.m_x < 0.001f) {
			t = Vector(0.0f, 1.0f, 0.0f);
		}
		else {
			t.Normalise();
		}
		float vz = t.m_z * d.m_z;
		float v = vz + t.m_x * d.m_x;
		float k18 = node->m_unk0x18;
		float k1c = node->m_unk0x1c;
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
		m_unk0x26c = 1;
	}
	return result;
}

// FUNCTION: LEGORACERS2 0x458540
void cCarAIObject::IAmStuckHelpMe()
{
	int mode = FUN_inline_AIMode()->m_unk0x58;
	if (g_unk0x554450 == 4 && m_unk0x60->m_unk0x58 > 0 && m_unk0x68 != 0 && mode >= 2 && mode <= 6) {
		sCarAINode* node = &m_unk0x68->m_nodes[m_unk0x6c];
		m_unk0x1fc = node->m_pos;
		m_unk0x1fc.m_y += 2.0f;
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
		m_unk0x208.CreateLineOfSightOri(dir, none, up, 0);
		m_unk0x318 = 1;
		PinkMe();
		m_unk0x2c8 = 1;
		m_unk0x2d8 = 0;
	}
}

// FUNCTION: LEGORACERS2 0x458680
int cCarAIObject::IsTrackAIIsCrapAt()
{
	if (FUN_inline_AIGame()->m_unk0x08 != 6) {
		return 0;
	}

	if (FUN_inline_AIGame()->m_unk0x0c == 2 || FUN_inline_AIGame()->m_unk0x0c == 4) {
		return FUN_inline_AIGame()->m_unk0x10 == 5;
	}

	return 0;
}

// FUNCTION: LEGORACERS2 0x4586b0
void cCarAIObject::PinkMe()
{
	Vector position;
	Quaternion rotation;
	if (g_unk0x554450 == 4 && m_unk0x318 == 0) {
		if (F(int, 0x218) != 0) {
			position = F(Vector, 0x21c);
			rotation = F(Quaternion, 0x228);
		}
		else {
			position = m_unk0x1fc;
			rotation = m_unk0x208;
		}
	}
	else {
		m_unk0x318 = 0;
		position = m_unk0x1fc;
		rotation = m_unk0x208;
	}
	float radius = m_unk0x58->m_unk0x50;
	Vector* own = m_unk0x58->m_body.VTable0x14();
	float dx = position.m_x - own->m_x;
	Vector d = position;
	d.m_x = dx;
	d.m_y = position.m_y - own->m_y;
	d.m_z = d.m_z - own->m_z;
	float lenSq = d.GetLengthSquared();
	FUN_inline_PadDot(); FUN_inline_PadDot(); FUN_inline_PadDot(); FUN_inline_PadDot(); FUN_inline_PadDot(); FUN_inline_PadDot(); FUN_inline_PadDot(); FUN_inline_PadDot(); FUN_inline_PadDot(); FUN_inline_PadDot(); FUN_inline_PadDot(); FUN_inline_PadDot(); FUN_inline_PadDot(); FUN_inline_PadDot(); FUN_inline_PadDot(); FUN_inline_PadDot(); FUN_inline_PadDot(); FUN_inline_PadDot(); FUN_inline_PadDot(); FUN_inline_PadDot(); FUN_inline_PadDot(); // match-only INLINE-PAD x21
	FUN_inline_PadDot(); FUN_inline_PadDot(); FUN_inline_PadDot(); FUN_inline_PadDot(); FUN_inline_PadDot(); FUN_inline_PadDot(); FUN_inline_PadDot(); FUN_inline_PadDot(); FUN_inline_PadDot(); FUN_inline_PadDot(); // match-only INLINE-PAD x10
	if (radius < 100.0f && lenSq < radius * radius) {
		d = position;
		own = m_unk0x58->m_body.VTable0x14();
		d.m_x = d.m_x - own->m_x;
		d.m_y = d.m_y - own->m_y;
		d.m_z = d.m_z - own->m_z;
		d.Normalise();
		d *= radius;
		position += d;
	}
	cAIWorld* world = g_unk0x5544b8;
	if (world != 0 && world->TestPosition(&position) != 0) {
		position = m_unk0x2f8;
	}
	if (F(int, 0x218) == 0) {
		position.m_y = position.m_y + 2.0f;
		if (world != 0 && world->TestPosition(&position) != 0) {
			position.m_y = position.m_y - 2.0f;
		}
	}
	cCarAICar* car = m_unk0x58;
	char* driver;
	if (!FUN_inline_IsCar(car)) {
		m_unk0x58->m_body.VTable0x20(&position);
		m_unk0x58->m_body.VTable0x24(&rotation);
		m_unk0x58->m_body.VTable0x4c();
		driver = AT(char*, AT(char*, m_unk0x58, 0x39c), 0x5c);
	}
	else {
		cLegoRacer* ai = (cLegoRacer*) car->m_unk0x1bc;
		driver = (char*) ai;
		ai->SetPosition(&position, 0);
		ai->SetOrientation(&rotation, 0);
		car->m_body.VTable0x20(&position);
		car->m_body.VTable0x24(&rotation);
		car->DamageChassis(g_unk0x5790d0 * 4.0f);
		car->PinkEffectRepair();
	}
	if (g_unk0x554450 == 4 && 0 < m_unk0x60->m_unk0x58) {
		if (m_unk0x68 != 0) {
			m_unk0x274 = m_unk0x6c;
			m_unk0x270 = (int) m_unk0x68;
			((cAISupervisor*) m_unk0x60)->FindWhereIAm((cAISection**) &m_unk0x68, &m_unk0x6c, (float*) m_unk0x58->m_body.VTable0x14());
		}
	}
	m_unk0x2c8 = 1;
	m_unk0x26c = 0;
	m_unk0x5c.SetBit0(0);
	m_unk0x5c.SetBit1(0);
	m_unk0x5c.SetBit2(0);
	if (AT(int, driver, 0xa8) != 0) {
		AT(int, AT(char*, driver, 0xa8), 0x348) = 2;
	}
}

// FUNCTION: LEGORACERS2 0x458a70
void cCarAIObject::CheckpointTest(float p_time)
{
	if (m_unk0x60->m_unk0x58 <= 0) {
		return;
	}
	if (m_unk0x68 == 0) {
		return;
	}
	char* supervisor = (char*) FUN_inline_AIMode()->m_unk0x64;
	if (supervisor == 0) {
		return;
	}
	char* record = FUN_inline_CarRecord(supervisor, m_unk0x58);
	if (record == 0) {
		return;
	}
	if (AT(int, record, 0x2c) > AT(int, record, 0x30)) {
		m_unk0x2b0 = 1;
		return;
	}
	int slot = AT(int, record, 0x14);
	if (slot == 0) {
		return;
	}
	sCarAITrack* track = m_unk0x68;
	int index = m_unk0x6c;
	cCarAICar* ahead = AT(cCarAICar*, supervisor, 0x68 + slot * 4);
	Vector position = *ahead->m_body.VTable0x14();
	((cAISupervisor*) m_unk0x60)->FindWhereIAm((cAISection**) &track, &index, (float*) &position);
	int inFront = ((cAISupervisor*) m_unk0x60)->IsPointInFront((cAISection*) m_unk0x68, m_unk0x6c, (cAISection*) track, index, m_unk0x2b0, 0);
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
	cCarAICar* car = m_unk0x58;
	cAIEntity* aux = FUN_inline_AIEvents()->DoesRacerHaveAWeapon(car->m_unk0x1bc);
	if (aux && aux->m_unk0x180 == 4 && (m_unk0x5c.m_flags & 8)) {
		// The count of named locals sets the RNG imul operand tie (matching_rules X15).
		float roll = FUN_inline_RandFloat(GetRandomWrapper());
		if (roll < 0.2f) {
			m_unk0x5c.SetBit3(0);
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
			&& ((m_unk0x58->m_unk0x1bc->m_unk0x190)) > m_unk0x24c * 0.5f) { // match-only DOUBLE-PAREN: macro unknown
			m_unk0x2bc = 1;
		}
	}
	if (m_unk0x2bc != 0) {
		m_unk0x5c.SetBit4(1);
	}
	else {
		m_unk0x5c.SetBit4(0);
	}
}

// FUNCTION: LEGORACERS2 0x458cf0
void cCarAIObject::SwitchingToAIControl()
{
	if (m_unk0x60->m_unk0x58 > 0) {
		if (m_unk0x68 != 0) {
			m_unk0x270 = (int) m_unk0x68;
			m_unk0x274 = m_unk0x6c;
			((cAISupervisor*) m_unk0x60)->FindWhereIAm((cAISection**) &m_unk0x68, &m_unk0x6c, (float*) m_unk0x58->m_body.VTable0x14());
		}
	}
	m_unk0x2c8 = 1;
	m_unk0x2b0 = 1;
	m_unk0x26c = 0;
	sCarAINear* entry = m_unk0x74;
	for (; entry != (sCarAINear*) &m_unk0x1f4; entry++) {
		entry->m_unk0x00 = 0;
		entry->m_unk0x04 = 0;
		entry->m_unk0x08 = 0;
	}
	m_unk0x1f4 = 0;
}

// FUNCTION: LEGORACERS2 0x458d70
void cCarAIObject::UpdateLockedState()
{
	int ok = 1;
	if (m_unk0x2c8 == 1 || m_unk0x2c8 == 3) {
		int n = m_unk0x1f4 - 1;
		if (n > 0) {
			int* entry = (int*) &m_unk0x74[0].m_unk0x08;
			do {
				if (*entry == (int) m_unk0x284) {
					ok = 0;
				}
				entry += 3;
				n--;
			} while (n != 0);
			if (!ok) {
				m_unk0x26c = 0;
				m_unk0x2c8 = 1;
			}
		}
	}
}

// FUNCTION: LEGORACERS2 0x458dc0
void cCarAIObject::DoWeaponUsage(cAIEntity* p_aux)
{
	if (!(m_unk0x5c.m_flags & 8)) {
		int big = m_unk0x24c > 0.6f;
		switch (p_aux->m_unk0x180) {
		case 1:
			UseNemesis(big);
			return;
		case 2:
			UseShockwave(big);
			return;
		case 3:
			UseBloodhound(big);
			return;
		case 4:
			UseCorkscrew(big);
			return;
		case 5:
			UseSlizer(big);
			return;
		case 6:
			UseThunderball(big);
			return;
		case 7:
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
	if (m_unk0x1f4 > 0) {
		sCarAINear* entry = m_unk0x74;
		int n = m_unk0x1f4;
		do {
			if ((char) (entry->m_unk0x08->m_unk0x04->m_flags >> 13) == 3) {
				if (entry->m_unk0x00 < k_unk0x5320b0) {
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
	float limit = quarter + m_unk0x240 * 0.25f;
	if ((near2 * 10.0f + far2 * 5.0f) * k_unk0x532208 > limit) {
		m_unk0x5c.SetBit3(1);
		if (p_flag != 0) {
			cRandom* rand = GetRandomWrapper();
			if (rand->m_unk0x48 != 0 && FUN_inline_RandFloat(rand) >= 0.3f) {
				// the inline's 0.0f return is not folded: orig `fld 0.0; fadd 1.0` on that path
				m_unk0x2e4 = FUN_inline_RandFloat(GetRandomWrapper()) + 1.0f;
				return;
			}
		}
		*(int*) &m_unk0x2e4 = *(int*) &k_unk0x5320b4;
	}
}

// FUNCTION: LEGORACERS2 0x458fc0
void cCarAIObject::UseBloodhound(int p_flag)
{
	m_unk0x5c.SetBit3(1);
	*(int*) &m_unk0x2e4 = *(int*) &k_unk0x5320b4;
}

// FUNCTION: LEGORACERS2 0x458fe0
void cCarAIObject::UseCorkscrew(int p_flag)
{
	StandardProjectileUsage();
	float scaled = k_unk0x532084 * m_unk0x244;
	if (p_flag && !(m_unk0x5c.m_flags & 8) && scaled + k_unk0x532084 * 0.75f < m_unk0x2e0) {
		m_unk0x5c.SetBit3(1);
		m_unk0x2e4 = 1.0f;
	}
}

// FUNCTION: LEGORACERS2 0x459040
void cCarAIObject::UseStealth(int p_flag)
{
	if (p_flag == 0) {
		m_unk0x5c.SetBit3(1);
		*(int*) &m_unk0x2e4 = *(int*) &k_unk0x5320b4;
		return;
	}
	int n = m_unk0x1f4;
	int i = 0;
	if (0 < n) {
		do {
			unsigned int type = (m_unk0x74[i].m_unk0x08->m_unk0x04->m_flags >> 13) & 0xff;
			if (type == 3 || type == 4) {
				m_unk0x5c.SetBit3(1);
				n = m_unk0x1f4;
				*(int*) &m_unk0x2e4 = *(int*) &k_unk0x5320b4;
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
		m_unk0x5c.SetBit3(1);
		if (p_flag == 0) {
			*(int*) &m_unk0x2e4 = *(int*) &k_unk0x5320b4;
			return;
		}
		float f = 1.0f - m_unk0x24c;
		cRandom* r = GetRandomWrapper();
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
	m_unk0x5c.SetBit3(1);
	*(int*) &m_unk0x2e4 = *(int*) &k_unk0x5320b4;
}

// FUNCTION: LEGORACERS2 0x459180
void cCarAIObject::StandardProjectileUsage()
{
	int count = 0;
	int i;
	cCarAICar* others[8];
	Vector forward;
	Vector unit; // one variable for both fallback directions (they share a frame slot in the original)
	Vector up;
	Matrix* matrix = m_unk0x58->m_body.VTable0x18();
	forward.m_x = matrix->FUN_inline_Get(2);
	forward.m_y = matrix->FUN_inline_Get(5);
	forward.m_z = matrix->FUN_inline_Get(8);
	matrix = m_unk0x58->m_body.VTable0x18();
	up.m_x = matrix->FUN_inline_Get(1);
	up.m_y = matrix->FUN_inline_Get(4);
	up.m_z = matrix->FUN_inline_Get(7);

	// The live cars in front of this one.
	for (i = 0; i < FUN_inline_AIGame()->m_unk0x18; i++) {
		cCarAICar* car = (cCarAICar*) AT(cObject*, FUN_inline_AIGame()->m_unk0x28[i], 0x1e8);
		Vector position = *car->m_body.VTable0x14();
		int blocked = FindQuadrant(&forward, &position, &up);
		int alive = 1;
		cLegoRacer* player = FUN_inline_AIGame()->m_unk0x28[i];
		int type = AT(int, player, 0x64);
		if (type != 4 && type != 2) {
			alive = AT(int, player, 0x80);
		}
		if (blocked == 0 && car != m_unk0x58 && alive != 0) {
			others[count] = car;
			count++;
		}
	}

	if (count != 0) {
		matrix = m_unk0x58->m_body.VTable0x18();
		forward.m_x = matrix->FUN_inline_Get(2);
		forward.m_y = matrix->FUN_inline_Get(5);
		forward.m_z = matrix->FUN_inline_Get(8);
		forward.m_y = 0.0f;
		if (forward.m_x * forward.m_x + forward.m_z * forward.m_z < 0.001f) {
			unit.FUN_inline_Set(0.0f, 0.0f, 1.0f);
			forward = unit;
		}
		else {
			forward.Normalise();
		}

		// Is one of them nearly straight ahead?
		for (i = 0; i < count; i++) {
			Vector toOther = *others[i]->m_body.VTable0x14();
			toOther -= *m_unk0x58->m_body.VTable0x14();
			if (toOther.m_x * toOther.m_x + (toOther.m_y * toOther.m_y + toOther.m_z * toOther.m_z) < 0.001f) {
				unit.FUN_inline_Set(0.0f, 0.0f, 1.0f);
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
				m_unk0x5c.m_flags = m_unk0x5c.m_flags | 8;
				F(float, 0x2e4) = k_unk0x5320b4;
				return;
			}
		}
	}
}

// FUNCTION: LEGORACERS2 0x459460
void cCarAIObject::MrHatesHatesYouAll()
{
	if ((char) (m_unk0x58->m_flags >> 13) == 3) {
		sCarAIEventRecord rec;
		rec.m_unk0x00 = m_unk0x58->m_unk0x1bc;
		rec.m_unk0x04 = 8;
		FUN_inline_AIEvents()->VTable0x3c(&LRMSG_PlayerDemandsWeapon, &rec);
		FUN_inline_AIEvents()->VTable0x3c(&LRMSG_PlayerFiresWeapon, m_unk0x58->m_unk0x1bc);
	}
	float scale = m_unk0x320 - 0.05f;
	m_unk0x31c = 0;
	m_unk0x320 = scale;
	if (scale < 1.0f) {
		m_unk0x320 = 1.0f;
	}
}

// FUNCTION: LEGORACERS2 0x4594f0
void cCarAIObject::BeginCutScene(Vector* p_pos, Vector* p_dir)
{
	Vector dir = *p_dir;
	m_unk0x294 = *p_pos;
	m_unk0x288 = *p_pos;
	m_unk0x294.m_y = 0.0f;
	m_unk0x288.m_y = 0.0f;
	dir.Normalise();
	dir.m_x *= 15.0f;
	dir.m_z *= 15.0f;
	m_unk0x294 -= dir;
	m_unk0x2a0 = 1;
	m_unk0x26c = 1;
	m_unk0x2c8 = 9;
	m_unk0x2a4 = 0;
}

// FUNCTION: LEGORACERS2 0x4595c0
void cCarAIObject::DoMoveToPoint(float p_time)
{
	float low;
	float high;
	Vector* target = &m_unk0x278;
	if (m_unk0x2a0 != 0) {
		low = 12.0f;
		high = 17.0f;
		*target = m_unk0x294;
	}
	else {
		low = 7.0f;
		high = 12.0f;
		*target = m_unk0x288;
	}
	Vector position = *m_unk0x58->m_body.VTable0x14();
	position.m_y = 0.0f;
	*target -= position;
	if (m_unk0x278.GetLengthSquared() < 0.001f) {
		*target = FUN_inline_Vec3(0.0f, 0.0f, 1.0f);
	}
	float dist = target->Normalise();
	m_unk0x5c.SetBit0(1);
	m_unk0x5c.SetBit1(0);
	m_unk0x5c.SetBit2(0);
	int i = 0;
	if (0 < m_unk0x1f4) {
		sCarAINear* entry = m_unk0x74;
		do {
			if (entry->m_unk0x04 > PickupMaxDotP && entry->m_unk0x00 < dist) {
				m_unk0x284 = entry->m_unk0x08;
				DoObstacleAvoid();
			}
			i++;
			entry++;
		} while (i < m_unk0x1f4);
	}
	if (m_unk0x2cc > high) {
		m_unk0x5c.m_flags = m_unk0x5c.m_flags | 2;
	}
	else if (m_unk0x2cc > low) {
		m_unk0x5c.m_flags = m_unk0x5c.m_flags & 0xfe;
	}
	if (m_unk0x2a0 != 0) {
		if (dist < 8.0f) {
			m_unk0x2a0 = 0;
		}
	}
	else {
		if (dist < 4.0f) {
			m_unk0x5c.SetBit1(1);
			m_unk0x2a4 = 1;
		}
	}
}

// SYNTHETIC: LEGORACERS2 0x455d20
// cCarAIObject::`scalar deleting destructor'
