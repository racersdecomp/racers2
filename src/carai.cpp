#include "carai.h"

#include "aisupervisor.h"
#include "maths.h"
#include "engineconsts.h"
#include <math.h>
#include "objectfactory.h"
#include "legocar.h"

// ci-ui merge: views of other units forward inline to the real classes.
#include "inputstate.h"

inline void cCarAICar::FUN_00444960() { ((cLegoCar*) this)->FUN_00444960(); }

extern float g_unk0x5790d4; // frame time (camera.h)

// Raw access to the members that have no name yet.
#define AT(T, p, off) (*(T*) ((char*) (p) + (off)))
#define F(T, off) AT(T, this, off)

// Unit 0x455ae0 - 0x4597b0. 0x455ae0 / 0x455af0 are the maths.h initialiser; 0x455b00 .. 0x455c50
// are the dynamic initialisers of the globals below.

// GLOBAL: LEGORACERS2 0x56f800
static sName24 g_unk0x56f800 = sName24("noname");

// GLOBAL: LEGORACERS2 0x54358c
static float g_unk0x54358c = 0.5f;

// GLOBAL: LEGORACERS2 0x532050
static const float k_unk0x532050 = 0.25f;

// GLOBAL: LEGORACERS2 0x532054
static const float k_unk0x532054 = 0.8f;

// GLOBAL: LEGORACERS2 0x532058
static const float k_unk0x532058 = 0.25f;

// GLOBAL: LEGORACERS2 0x532084
static const float k_unk0x532084 = 1.0f;

// GLOBAL: LEGORACERS2 0x53208c
static const float k_unk0x53208c = 10.0f;

// 0x533838 (6.0) is the tornado unit's constant (tornado.cpp).
extern const float g_unk0x533838;

// GLOBAL: LEGORACERS2 0x5320ac
static const float k_unk0x5320ac = 6.0f;

// GLOBAL: LEGORACERS2 0x5320b0
static const float k_unk0x5320b0 = 4096.0f;

// GLOBAL: LEGORACERS2 0x532208
static const float k_unk0x532208 = 0.014285714f;

// GLOBAL: LEGORACERS2 0x5320b4
static const float k_unk0x5320b4 = 0.1f;

// GLOBAL: LEGORACERS2 0x5320b8
static const int k_unk0x5320b8[6] = {2, 5, 3, 4, 6, 0};

// Per-car AI tuning (rows for cars 1 to 3, five floats each; indexed by the car's number).
// GLOBAL: LEGORACERS2 0x5320d0
static const float k_unk0x5320d0[3][5] = {
	{0.9f, 0.9f, 0.9f, 0.9f, 0.9f},
	{0.3f, 0.8f, 0.6f, 0.9f, 0.9f},
	{0.4f, 0.8f, 0.6f, 0.8f, 0.6f},
};

// GLOBAL: LEGORACERS2 0x56f7d0
static float g_unk0x56f7d0 = 1.0f / g_unk0x54358c;

// GLOBAL: LEGORACERS2 0x56f7d8
static float g_unk0x56f7d8 = 1.0f / k_unk0x532050;

// GLOBAL: LEGORACERS2 0x56f7d4
static float g_unk0x56f7d4 = k_unk0x532054 * 3.0f - k_unk0x532054;

// GLOBAL: LEGORACERS2 0x56f7cc
static float g_unk0x56f7cc = 1.0f / k_unk0x532058;

// GLOBAL: LEGORACERS2 0x56f7c8
static float g_unk0x56f7c8 = k_unk0x5320ac * k_unk0x5320ac;

// GLOBAL: LEGORACERS2 0x56f7dc
static float g_unk0x56f7dc = (float) cos(g_pi * 0.0055555557f * 20.0f);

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

// Same, with the seed multiplied by the multiplier.
static inline float FUN_inline_RandFloatB(cRandom* p_random)
{
	unsigned int* p = (unsigned int*) p_random;
	unsigned int seed = p[4] * p[0] + p[1];
	p[4] = seed;
	union {
		unsigned int m_bits;
		float m_float;
	} u;
	u.m_bits = (p[3] & seed) | p[2];
	return u.m_float - 1.0f;
}

class cCarAIObjectFactory : public cObjectFactory {
public:
	cCarAIObjectFactory(const char* p_name) : cObjectFactory(p_name) {}
	virtual cObject* FUN_004a3e60(int p_unused, sObjectDesc* p_desc);
};

// GLOBAL: LEGORACERS2 0x56f7e0
cCarAIObjectFactory g_carAIObjectFactory = cCarAIObjectFactory("cCarAIObject");

// GLOBAL: LEGORACERS2 0x543590
cObjectFactory* g_unk0x543590 = &g_carAIObjectFactory;

// GLOBAL: LEGORACERS2 0x56f818
int cCarAIObject::s_count = 0;

// FUNCTION: LEGORACERS2 0x455c70
cObject* cCarAIObjectFactory::FUN_004a3e60(int p_unused, sObjectDesc* p_desc)
{
	return new cCarAIObject(p_desc);
}

// FUNCTION: LEGORACERS2 0x455ca0
cCarAIObject::cCarAIObject(sObjectDesc* p_desc) : cObject(9, p_desc, 0)
{
	m_unk0x2a8 = ++s_count;
}

// FUNCTION: LEGORACERS2 0x455ce0
int cCarAIObject::VTable0x54()
{
	return sizeof(*this);
}

// FUNCTION: LEGORACERS2 0x455cf0
void cCarAIObject::VTable0x68()
{
	m_unk0x2c8 = 1;
	m_unk0x26c = 0;
}

// FUNCTION: LEGORACERS2 0x455d10
int cCarAIObject::VTable0x6c()
{
	return m_unk0x2a4;
}

// FUNCTION: LEGORACERS2 0x455d60
void cCarAIObject::FUN_004a2f10()
{
	cObject::FUN_004a2f10();
	VTable0x50();
}

// FUNCTION: LEGORACERS2 0x456010
void cCarAIObject::VTable0x5c()
{
	float base = k_unk0x532054 + k_unk0x532054;
	cRandom* r = FUN_004b99b0();
	float f = FUN_inline_RandFloat(r);
	if (f < m_unk0x24c) {
		r = FUN_004b99b0();
		float g;
		if (r->m_unk0x48 == 0) {
			g = -1.0f;
		}
		else {
			g = FUN_inline_RandFloatB(r);
			g = (g + g) - 1.0f;
		}
		m_unk0x2c0 = k_unk0x532058 * g + base;
		m_unk0x320 = k_unk0x53208c;
		return;
	}
	m_unk0x2c0 = k_unk0x532058 + base;
	m_unk0x320 = k_unk0x53208c;
}

// FUNCTION: LEGORACERS2 0x458680
int cCarAIObject::FUN_00458680()
{
	if (FUN_inline_AIGame()->m_unk0x08 != 6) {
		return 0;
	}

	if (FUN_inline_AIGame()->m_unk0x0c == 2 || FUN_inline_AIGame()->m_unk0x0c == 4) {
		return FUN_inline_AIGame()->m_unk0x10 == 5;
	}

	return 0;
}

// FUNCTION: LEGORACERS2 0x458be0
void cCarAIObject::FUN_00458be0()
{
	cAIEvents* events = FUN_inline_AIEvents();
	cCarAICar* car = m_unk0x58;
	cAIEntity* aux = events->FUN_00490130(car->m_unk0x1bc);
	if (aux && aux->m_unk0x180 == 4 && (m_unk0x5c.m_flags & 8)) {
		cRandom* r = FUN_004b99b0();
		float f = 0.0f;
		if (r->m_unk0x48 != 0) {
			f = FUN_inline_RandFloat(r);
		}
		if (f < 0.2f) {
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
			&& (double) m_unk0x58->m_unk0x1bc->m_unk0x190 > m_unk0x24c * 0.5f) {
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
void cCarAIObject::VTable0x58()
{
	if (m_unk0x60->m_unk0x58 > 0) {
		if (m_unk0x68 != 0) {
			m_unk0x270 = (int) m_unk0x68;
			m_unk0x274 = m_unk0x6c;
			m_unk0x60->FUN_004b6930(&m_unk0x68, &m_unk0x6c, m_unk0x58->m_body.VTable0x14());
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
void cCarAIObject::FUN_00458d70()
{
	int ok = 1;
	if (m_unk0x2c8 == 1 || m_unk0x2c8 == 3) {
		int n = m_unk0x1f4 - 1;
		if (n > 0) {
			int* e = (int*) &m_unk0x74[0].m_unk0x08;
			do {
				if (*e == (int) m_unk0x284) {
					ok = 0;
				}
				e += 3;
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
void cCarAIObject::FUN_00458dc0(cAIEntity* p_aux)
{
	if (!(m_unk0x5c.m_flags & 8)) {
		int big = m_unk0x24c > 0.6f;
		switch (p_aux->m_unk0x180) {
		case 1:
			FUN_004590b0(big);
			return;
		case 2:
			FUN_00459160(big);
			return;
		case 3:
			FUN_00458fc0(big);
			return;
		case 4:
			FUN_00458fe0(big);
			return;
		case 5:
			FUN_00458e60(big);
			return;
		case 6:
			FUN_00458e70(big);
			return;
		case 7:
			FUN_00459040(big);
		}
	}
}

// FUNCTION: LEGORACERS2 0x458e60
void cCarAIObject::FUN_00458e60(int p_flag)
{
	FUN_00459180();
}

// FUNCTION: LEGORACERS2 0x458fc0
void cCarAIObject::FUN_00458fc0(int p_flag)
{
	m_unk0x5c.SetBit3(1);
	*(int*) &m_unk0x2e4 = *(int*) &k_unk0x5320b4;
}

// FUNCTION: LEGORACERS2 0x458fe0
void cCarAIObject::FUN_00458fe0(int p_flag)
{
	FUN_00459180();
	float scaled = k_unk0x532084 * m_unk0x244;
	if (p_flag && !(m_unk0x5c.m_flags & 8) && scaled + k_unk0x532084 * 0.75f < m_unk0x2e0) {
		m_unk0x5c.SetBit3(1);
		m_unk0x2e4 = 1.0f;
	}
}

// FUNCTION: LEGORACERS2 0x458e70
void cCarAIObject::FUN_00458e70(int p_flag)
{
	float near2 = 0.0f;
	float far2 = 0.0f;
	int n = m_unk0x1f4;
	if (n > 0) {
		sCarAINear* entry = m_unk0x74;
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
	if ((near2 * 10.0f + far2 * 5.0f) * k_unk0x532208 > quarter + m_unk0x240 * 0.25f) {
		m_unk0x5c.SetBit3(1);
		if (p_flag != 0) {
			cRandom* r = FUN_004b99b0();
			if (r->m_unk0x48 != 0 && FUN_inline_RandFloat(r) >= 0.3f) {
				r = FUN_004b99b0();
				if (r->m_unk0x48 == 0) {
					m_unk0x2e4 = 0.0f + 1.0f;
				}
				else {
					m_unk0x2e4 = FUN_inline_RandFloat(r) + 1.0f;
				}
				return;
			}
		}
		*(int*) &m_unk0x2e4 = *(int*) &k_unk0x5320b4;
	}
}

// FUNCTION: LEGORACERS2 0x459040
void cCarAIObject::FUN_00459040(int p_flag)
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
void cCarAIObject::FUN_004590b0(int p_flag)
{
	if (m_unk0x308 != 0) {
		m_unk0x5c.SetBit3(1);
		if (p_flag == 0) {
			*(int*) &m_unk0x2e4 = *(int*) &k_unk0x5320b4;
			return;
		}
		float f = 1.0f - m_unk0x24c;
		cRandom* r = FUN_004b99b0();
		float lo = -f;
		if (r->m_unk0x48 != 0) {
			lo = (f - lo) * FUN_inline_RandFloat(r) + lo;
		}
		m_unk0x2e4 = lo * 4.0f + (g_unk0x533838 - 1.0f);
	}
}

// FUNCTION: LEGORACERS2 0x459160
void cCarAIObject::FUN_00459160(int p_flag)
{
	m_unk0x5c.SetBit3(1);
	*(int*) &m_unk0x2e4 = *(int*) &k_unk0x5320b4;
}

// FUNCTION: LEGORACERS2 0x459460
void cCarAIObject::FUN_00459460()
{
	if ((char) (m_unk0x58->m_flags >> 13) == 3) {
		sCarAIEventRecord rec;
		rec.m_unk0x00 = m_unk0x58->m_unk0x1bc;
		rec.m_unk0x04 = 8;
		FUN_inline_AIEvents()->VTable0x3c(&g_playerDemandsWeapon, &rec);
		FUN_inline_AIEvents()->VTable0x3c(&g_playerFiresWeapon, m_unk0x58->m_unk0x1bc);
	}
	float f = m_unk0x320 - 0.05f;
	m_unk0x31c = 0;
	m_unk0x320 = f;
	if (f < 1.0f) {
		m_unk0x320 = 1.0f;
	}
}

// FUNCTION: LEGORACERS2 0x457670
void cCarAIObject::FUN_00457670(float p_time)
{
	sVec3* target = &m_unk0x278;
	*target = *m_unk0x284->VTable0x14();
	sVec3* position = m_unk0x58->m_body.VTable0x14();
	target->m_x = target->m_x - position->m_x;
	target->m_y = target->m_y - position->m_y;
	target->m_z = target->m_z - position->m_z;
	if (m_unk0x278.FUN_inline_LengthSq() < 0.001f) {
		*target = FUN_inline_Vec3(0.0f, 0.0f, 1.0f);
	}
	float len = target->FUN_004a4c80();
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

// FUNCTION: LEGORACERS2 0x458540
void cCarAIObject::FUN_00458540()
{
	int mode = FUN_inline_AIMode()->m_unk0x58;
	if (g_unk0x554450 == 4 && m_unk0x60->m_unk0x58 > 0 && m_unk0x68 != 0 && mode >= 2 && mode <= 6) {
		sCarAINode* node = &m_unk0x68->m_nodes[m_unk0x6c];
		m_unk0x1fc = node->m_pos;
		m_unk0x1fc.m_y += 2.0f;
		sVec3 dir = node->m_dir;
		if (m_unk0x2b0 == 0) {
			dir.m_x = -dir.m_x;
			dir.m_y = -dir.m_y;
			dir.m_z = -dir.m_z;
		}
		sVec3 up;
		sVec3 none;
		up.m_x = 0.0f;
		up.m_y = 1.0f;
		up.m_z = 0.0f;
		none.m_x = 0.0f;
		none.m_y = 0.0f;
		none.m_z = 0.0f;
		m_unk0x208.FUN_004a5850(dir, none, up, 0);
		m_unk0x318 = 1;
		VTable0x60();
		m_unk0x2c8 = 1;
		m_unk0x2d8 = 0;
	}
}

// FUNCTION: LEGORACERS2 0x4595c0
void cCarAIObject::FUN_004595c0(float p_time)
{
	float low;
	float high;
	sVec3* target = &m_unk0x278;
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
	sVec3 position = *m_unk0x58->m_body.VTable0x14();
	target->m_x = target->m_x - position.m_x;
	target->m_z = target->m_z - position.m_z;
	if (m_unk0x278.FUN_inline_LengthSq() < 0.001f) {
		*target = FUN_inline_Vec3(0.0f, 0.0f, 1.0f);
	}
	float dist = target->FUN_004a4c80();
	m_unk0x5c.SetBit0(1);
	m_unk0x5c.SetBit1(0);
	m_unk0x5c.SetBit2(0);
	int i = 0;
	if (0 < m_unk0x1f4) {
		sCarAINear* entry = m_unk0x74;
		do {
			if (entry->m_unk0x04 > g_unk0x56f7dc && entry->m_unk0x00 < dist) {
				m_unk0x284 = entry->m_unk0x08;
				FUN_00457ab0();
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

// FUNCTION: LEGORACERS2 0x4594f0
void cCarAIObject::VTable0x64(sVec3* p_a, sVec3* p_b)
{
	sVec3 d = *p_b;
	m_unk0x294 = *p_a;
	m_unk0x288 = *p_a;
	m_unk0x294.m_y = 0.0f;
	m_unk0x288.m_y = 0.0f;
	d.FUN_004a4c80();
	float x = d.m_x * 15.0f;
	float z = d.m_z * 15.0f;
	m_unk0x294.m_x -= x;
	m_unk0x294.m_y -= d.m_y;
	m_unk0x294.m_z -= z;
	m_unk0x2a0 = 1;
	m_unk0x26c = 1;
	m_unk0x2c8 = 9;
	m_unk0x2a4 = 0;
}

// An object is a car when the type byte in its flags is 3.
static inline int FUN_inline_IsCar(cObject* p_object)
{
	return (char) (p_object->m_flags >> 13) == 3;
}

// The AI object that drives a car (cars of the player have it directly, others through +0x39c).
static inline char* FUN_inline_Driver(cCarAICar* p_car)
{
	if (FUN_inline_IsCar(p_car)) {
		return (char*) p_car->m_unk0x1bc;
	}
	return AT(char*, AT(char*, p_car, 0x39c), 0x5c);
}

// FUNCTION: LEGORACERS2 0x455d80
void cCarAIObject::VTable0x50()
{
	if (FUN_inline_IsCar(m_unk0x58)) {
		F(int, 0x324) = AT(int, m_unk0x58->m_unk0x1bc, 0x64) == 5;
	}
	m_unk0x70 = 2100.0f;
	if (m_unk0x60->m_unk0x58 > 0) {
		m_unk0x68 = (sCarAITrack*) AT(int, m_unk0x60, 0x5c);
		m_unk0x6c = 0;
	}
	float f = 60.0f * 0.5f;
	float scale = FUN_inline_AIGame()->m_unk0x20;
	F(float, 0x320) = 10000.0f;
	F(float, 0x2e0) = 0.0f;
	F(float, 0x2d0) = 0.0f;
	F(float, 0x2e4) = 0.0f;
	F(float, 0x254) = (f * scale) + f;
	F(int, 0x2c8) = 0;
	F(float, 0x2c0) = 10000.0f;
	F(float, 0x278) = 0.0f;
	F(float, 0x27c) = 0.0f;
	F(int, 0x1f8) = m_unk0x2a8;
	F(float, 0x280) = 1.0f;
	F(int, 0x2b0) = 1;
	F(int, 0x2ac) = 0;
	F(float, 0x2cc) = 0.0f;
	F(float, 0x2ec) = 0.0f;
	F(int, 0x26c) = 1;
	F(int, 0x2a4) = 1;
	F(float, 0x2f0) = 0.0f;
	F(float, 0x2f4) = 0.0f;
	F(float, 0x2d8) = 0.0f;
	F(float, 0x2c4) = 0.0f;
	F(int, 0x2dc) = 0;
	F(float, 0x2e8) = 0.0f;
	F(float, 0x2d4) = 0.0f;
	F(int, 0x2b8) = 0;
	F(int, 0x304) = 0;
	F(int, 0x23c) = 0;
	F(int, 0x30c) = 0;
	F(float, 0x310) = 10001.0f;
	F(float, 0x314) = 0.0f;
	F(int, 0x31c) = 0;
	F(int, 0x318) = 0;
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
	const float* row = k_unk0x5320d0[m_unk0x2a8 - 1];
	m_unk0x240 = row[0] * scale;
	m_unk0x244 = row[1];
	F(float, 0x248) = row[2];
	m_unk0x24c = row[3] * scale;
	m_unk0x250 = row[4];
	m_unk0x5c.m_unk0x02 = 0;
	m_unk0x5c.m_unk0x03 = 0;
	m_unk0x5c.SetBit0(0);
	m_unk0x5c.SetBit1(0);
	m_unk0x5c.SetBit2(0);
	sVec3* position = m_unk0x58->m_body.VTable0x14();
	m_unk0x1fc = *position;
	F(sVec3, 0x2f8) = *position;
	m_unk0x208 = *m_unk0x58->m_body.VTable0x1c();
}

// FUNCTION: LEGORACERS2 0x4560f0
int cCarAIObject::VTable0x18(float p_time)
{
	cCarAICar* car = m_unk0x58;
	m_unk0x5c.m_unk0x02 = 0;
	m_unk0x5c.m_unk0x03 = 0;
	m_unk0x5c.m_flags = 0;
	m_unk0x5c.m_unk0x00 = 0;
	int driver;
	if (FUN_inline_IsCar(car)) {
		driver = AT(int, car->m_unk0x1bc, 0x68);
	}
	else {
		driver = AT(int, AT(char*, AT(char*, car, 0x39c), 0x5c), 0x68);
	}
	if (F(int, 0x324) != 0) {
		float old = F(float, 0x31c);
		F(float, 0x31c) = p_time + old;
		if (F(float, 0x320) < p_time + old) {
			FUN_00459460();
		}
	}
	F(float, 0x2d4) = p_time + F(float, 0x2d4);
	float timer = F(float, 0x23c);
	F(float, 0x23c) = timer - p_time;
	if (timer - p_time < 0.0f && FUN_inline_IsCar(m_unk0x58) && AT(int, m_unk0x58, 0x1d8) == 4
		&& (AT(unsigned int, m_unk0x58->m_unk0x1bc, 0xd8) & 4) == 0) {
		if (g_unk0x554450 == 4) {
			sCarAINode* node = &m_unk0x68->m_nodes[m_unk0x6c];
			m_unk0x1fc = node->m_pos;
			sVec3 dir = node->m_dir;
			if (m_unk0x2b0 == 0) {
				dir.m_x = -dir.m_x;
				dir.m_y = -dir.m_y;
				dir.m_z = -dir.m_z;
			}
			sVec3 up;
			sVec3 none;
			up.m_x = 0.0f;
			up.m_y = 1.0f;
			up.m_z = 0.0f;
			none.m_x = 0.0f;
			none.m_y = 0.0f;
			none.m_z = 0.0f;
			m_unk0x208.FUN_004a5850(dir, none, up, 0);
		}
		else {
			sMatrix33* matrix = m_unk0x58->m_body.VTable0x18();
			sVec3 up;
			up.m_x = matrix->m_m[0][1];
			up.m_y = matrix->m_m[1][1];
			up.m_z = matrix->m_m[2][1];
			up.FUN_004a4c80();
			if (0.95f < up.m_y) {
				m_unk0x1fc = *m_unk0x58->m_body.VTable0x14();
				m_unk0x208 = *m_unk0x58->m_body.VTable0x1c();
			}
		}
		F(float, 0x23c) = 2.0f;
	}
	int tick = F(int, 0x1f8);
	F(int, 0x1f8) = tick + 1;
	if ((unsigned int) (tick + 1) & 1) {
		sMatrix33* matrix = m_unk0x58->m_body.VTable0x18();
		sVec3 facing;
		facing.m_x = matrix->m_m[0][2];
		facing.m_y = matrix->m_m[1][2];
		facing.m_z = matrix->m_m[2][2];
		sVec3* velocity = &F(sVec3, 0x2ec);
		*velocity = m_unk0x58->m_unk0x118;
		if (0.0001f <= velocity->FUN_inline_LengthSqXyz()) {
			float speed = velocity->FUN_004a4c80();
			facing = *velocity;
			F(float, 0x2cc) = speed;
		}
		else {
			F(float, 0x2cc) = 0.0f;
		}
		if (m_unk0x60->m_unk0x58 > 0) {
			if (m_unk0x68 != 0) {
				F(int, 0x270) = (int) m_unk0x68;
				F(int, 0x274) = m_unk0x6c;
				m_unk0x60->FUN_004b6230(&m_unk0x68, &m_unk0x6c, m_unk0x58->m_body.VTable0x14(), &facing,
										F(int, 0x2b0), F(int, 0x2ac), F(int, 0x328));
			}
		}
	}
	if (F(int, 0x1f8) == 25) {
		F(int, 0x1f8) = 0;
	}
	if (m_unk0x60->m_unk0x58 > 0) {
		if (m_unk0x68 != 0) {
			float limit = AT(float, m_unk0x68, 0xa4);
			if (m_unk0x58->m_body.VTable0x14()->m_y < limit) {
				F(int, 0x270) = (int) m_unk0x68;
				F(int, 0x274) = m_unk0x6c;
				m_unk0x60->FUN_004b6930(&m_unk0x68, &m_unk0x6c, m_unk0x58->m_body.VTable0x14());
				limit = AT(float, m_unk0x68, 0xa4);
				if (m_unk0x58->m_body.VTable0x14()->m_y < limit - 100.0f) {
					VTable0x60();
				}
			}
		}
	}
	if (FUN_inline_AIGame()->m_unk0x08 == 3) {
		return 1;
	}
	if (driver != 2) {
		return 1;
	}
	if (F(int, 0x1f8) == 1) {
		FUN_004b6fa0();
	}
	if (F(int, 0x1f8) == 9) {
		if (g_unk0x554450 == 4) {
			FUN_00458a70(F(float, 0x2d4));
		}
		F(float, 0x2d4) = 0.0f;
	}
	if (F(int, 0x1f8) == 17) {
		if (FUN_inline_IsCar(m_unk0x58) && m_unk0x26c == 0) {
			cAIEntity* entity = FUN_inline_AIEvents()->FUN_00490130(m_unk0x58->m_unk0x1bc);
			if (entity != 0) {
				FUN_00458dc0(entity);
			}
			FUN_00458be0();
		}
		cCarAICar* c = m_unk0x58;
		if (FUN_inline_IsCar(c)) {
			if (m_unk0x244 * 0.5f <= AT(float, c, 0x2bc) / AT(float, c, 0x2b0)) {
				F(int, 0x2ac) = 0;
			}
			else {
				F(int, 0x2ac) = 1;
			}
		}
		else {
			F(int, 0x2ac) = 1;
		}
		if (m_unk0x26c == 0) {
			FUN_004577b0();
		}
		else {
			FUN_00458d70();
		}
	}
	switch (F(int, 0x2c8)) {
	case 2:
	case 6: {
		float t = F(float, 0x2c0);
		F(float, 0x2c0) = t - p_time;
		if (t - p_time < 0.0f) {
			F(int, 0x2c8) = 1;
			m_unk0x26c = 0;
		}
		break;
	}
	case 3:
		FUN_00457670(p_time);
		break;
	case 5: {
		float t = F(float, 0x2c0);
		F(float, 0x2c0) = t - p_time;
		if (t - p_time < 0.0f) {
			F(float, 0x2d8) = 4.0f + 1.0f;
			if (FUN_00458680() != 0) {
				FUN_00458540();
			}
		}
		break;
	}
	case 7:
		FUN_00457430();
		break;
	case 9:
		FUN_004595c0(p_time);
		break;
	case 10: {
		float t = F(float, 0x2c0);
		F(float, 0x2c0) = t - p_time;
		if (t - p_time < 0.0f) {
			F(int, 0x2c8) = 9;
		}
		break;
	}
	}
	if (1 < F(int, 0x238)) {
		FUN_00458540();
		F(int, 0x238) = 0;
	}
	int state = F(int, 0x2c8);
	if (state == 5) {
		F(float, 0x2d8) = p_time + F(float, 0x2d8);
	}
	int skip = 0;
	if (state == 0) {
		float t = F(float, 0x2c0);
		F(float, 0x2c0) = t - p_time;
		if (0.0f <= t - p_time) {
			skip = 1;
		}
		else {
			F(int, 0x2c8) = 1;
			m_unk0x26c = 0;
		}
	}
	else if (4.0f < F(float, 0x2d8)) {
		if (state == 5) {
			m_unk0x5c.m_unk0x02 = 0;
			m_unk0x5c.SetBit0(0);
			m_unk0x5c.SetBit1(0);
			m_unk0x5c.SetBit2(1);
			F(int, 0x2c8) = 6;
			F(int, 0x238) = F(int, 0x238) + 1;
			F(float, 0x2c0) = 0.6f;
			m_unk0x26c = 1;
			F(float, 0x2d8) = 0.0f;
		}
		else if (state == 6) {
			FUN_00458540();
		}
		else {
			m_unk0x5c.m_unk0x02 = 0;
			m_unk0x5c.SetBit0(0);
			m_unk0x5c.SetBit1(1);
			m_unk0x5c.SetBit2(1);
			F(int, 0x2c8) = 5;
			F(float, 0x2c0) = 1.0f;
			m_unk0x26c = 1;
			F(float, 0x2d8) = 0.0f;
		}
		skip = 1;
	}
	if (!skip) {
		FUN_00456a00(p_time);
	}
	if (F(int, 0x2c8) != 0 && F(int, 0x2c8) != 7 && 0 < m_unk0x60->m_unk0x58 && m_unk0x68 != 0) {
		if (F(int, 0x270) == (int) m_unk0x68 && F(int, 0x274) == m_unk0x6c) {
			F(float, 0x2d8) = p_time + F(float, 0x2d8);
		}
		else {
			F(float, 0x2d8) = 0.0f;
		}
	}
	cAIEntity* entity = FUN_inline_AIEvents()->FUN_00490130(m_unk0x58->m_unk0x1bc);
	if (entity == 0 || 0.0f < F(float, 0x2e4)) {
		F(float, 0x2e8) = 0.0f;
	}
	else {
		F(float, 0x2e8) = p_time + F(float, 0x2e8);
	}
	if (10.0f < F(float, 0x2e8)) {
		F(float, 0x2e8) = 0.0f;
		F(float, 0x2e4) = k_unk0x5320b4;
		m_unk0x5c.SetBit3(1);
	}
	if (F(float, 0x2e4) <= 0.0f) {
		m_unk0x5c.SetBit3(0);
	}
	else {
		F(float, 0x2e4) = F(float, 0x2e4) - p_time;
	}
	if (g_unk0x554450 == 4 && FUN_inline_AIMode()->m_unk0x64 != 0) {
		char* supervisor = (char*) FUN_inline_AIMode()->m_unk0x64;
		int i = 0;
		if (0 < AT(int, supervisor, 0x138)) {
			do {
				if (AT(int, supervisor, 0x140 + i * 0x44) == (int) m_unk0x58) {
					char* record = supervisor + 0x140 + i * 0x44;
					if (record != 0 && AT(int, record, 0x30) < AT(int, record, 0x2c)) {
						F(int, 0x218) = 0;
						m_unk0x5c.SetBit3(0);
						m_unk0x5c.SetBit4(0);
					}
					break;
				}
				i++;
			} while (i < AT(int, supervisor, 0x138));
		}
	}
	char* owner = FUN_inline_Driver(m_unk0x58);
	if (((AT(unsigned int, owner, 0xd8) & 1) == 1 && F(int, 0x2c8) != 0) || g_unk0x572f94 != 0) {
		m_unk0x5c.m_unk0x02 = 0;
		m_unk0x5c.m_unk0x03 = 0;
		m_unk0x5c.m_unk0x00 = 0;
		m_unk0x5c.m_flags = 0;
	}
	return 1;
}

// FUNCTION: LEGORACERS2 0x456a00
void cCarAIObject::FUN_00456a00(float p_time)
{
	sCarAINode* node = 0;
	if (0 < m_unk0x60->m_unk0x58 && m_unk0x68 != 0) {
		node = &m_unk0x68->m_nodes[m_unk0x6c];
	}
	sVec3 target;
	sVec3 aux;
	if (F(int, 0x2c8) == 1) {
		sVec3 ref;
		if (F(float, 0x2ec) == 0.0f && F(float, 0x2f4) == 0.0f) {
			sMatrix33* matrix = m_unk0x58->m_body.VTable0x18();
			ref.m_x = matrix->m_m[0][2];
			ref.m_y = matrix->m_m[1][2];
			ref.m_z = matrix->m_m[2][2];
			aux = ref;
		}
		else {
			ref.m_x = F(float, 0x2ec);
			ref.m_y = F(float, 0x2f0);
			ref.m_z = F(float, 0x2f4);
		}
		if (m_unk0x60->m_unk0x58 < 1 || m_unk0x68 == 0) {
			target = m_unk0x278;
		}
		else {
			m_unk0x60->FUN_004b67f0(&m_unk0x68, &m_unk0x6c, m_unk0x58->m_body.VTable0x14(), F(int, 0x2b0),
									&target, F(int, 0x2ac), ref);
		}
	}
	else {
		target = m_unk0x278;
	}
	sMatrix33* matrix = m_unk0x58->m_body.VTable0x18();
	sVec3 side;
	side.m_x = matrix->m_m[0][2];
	side.m_y = matrix->m_m[1][2];
	side.m_z = matrix->m_m[2][2];
	if (target.FUN_inline_LengthSq() < 0.001f) {
		aux.m_x = 0.0f;
		aux.m_y = 0.0f;
		aux.m_z = 1.0f;
		target.m_x = 0.0f;
		target.m_y = 0.0f;
		target.m_z = 1.0f;
	}
	if (side.FUN_inline_LengthSqXzy() < 0.001f) {
		aux.m_x = 0.0f;
		aux.m_y = 0.0f;
		aux.m_z = 1.0f;
		side.m_x = 0.0f;
		side.m_y = 0.0f;
		side.m_z = 1.0f;
	}
	target.FUN_004a4c80();
	side.FUN_004a4c80();
	float dot = (target.m_x * side.m_x + target.m_z * side.m_z) + target.m_y * side.m_y;
	if (dot <= 1.0f) {
		if (dot < -1.0f) {
			dot = -1.0f;
		}
	}
	else {
		dot = 1.0f;
	}
	float steer = (float) sqrt(1.0f - dot);
	matrix = m_unk0x58->m_body.VTable0x18();
	sVec3 right;
	right.m_x = matrix->m_m[0][0];
	right.m_y = matrix->m_m[1][0];
	right.m_z = matrix->m_m[2][0];
	if (right.FUN_inline_LengthSqXzy() < 0.001f) {
		right.m_x = 1.0f;
		right.m_y = 0.0f;
		right.m_z = 0.0f;
	}
	right.FUN_004a4c80();
	float side_dot = (target.m_x * right.m_x + target.m_z * right.m_z) + target.m_y * right.m_y;
	if (steer < 0.2f) {
		F(float, 0x2e0) = p_time + F(float, 0x2e0);
	}
	else {
		F(float, 0x2e0) = 0.0f;
	}
	if (side_dot < 0.0f) {
		steer = -steer;
	}
	if (F(int, 0x2c8) == 1 && node != 0) {
		sVec3 want = node->m_pos;
		sVec3 cur = *m_unk0x58->m_body.VTable0x14();
		matrix = m_unk0x58->m_body.VTable0x18();
		sVec3 up;
		up.m_x = matrix->m_m[0][1];
		up.m_y = matrix->m_m[1][1];
		up.m_z = matrix->m_m[2][1];
		sVec3 dir = node->m_dir;
		if (F(int, 0x2b0) == 0) {
			dir.m_x = -dir.m_x;
			dir.m_z = -dir.m_z;
		}
		sVec3 cross;
		cross.FUN_inline_Cross(up, dir);
		if (0.001f <= cross.FUN_inline_LengthSqXzy()) {
			cross.FUN_004a4c80();
		}
		else {
			dir.m_x = 0.0f;
			dir.m_y = 1.0f;
			dir.m_z = 0.0f;
			cross.m_x = 0.0f;
			cross.m_y = 1.0f;
			cross.m_z = 0.0f;
		}
		float lat = (cross.m_x * (want.m_x - cur.m_x) + cross.m_z * (want.m_z - cur.m_z))
					+ cross.m_y * (want.m_y - cur.m_y);
		float absLat;
		if (lat < 0.0f) {
			absLat = -lat;
			if (F(int, 0x2b0) == 0) {
				lat = lat / node->m_unk0x18;
			}
			else {
				lat = lat / node->m_unk0x1c;
			}
		}
		else {
			absLat = lat;
			if (F(int, 0x2b0) == 0) {
				lat = lat / node->m_unk0x1c;
			}
			else {
				lat = lat / node->m_unk0x18;
			}
		}
		F(float, 0x30c) = lat;
		if (5.0f < F(float, 0x310)) {
			F(sVec3, 0x2f8) = *m_unk0x58->m_body.VTable0x14();
			F(float, 0x310) = F(float, 0x30c);
		}
		steer = steer - (F(float, 0x310) - F(float, 0x30c)) * 0.6f;
		FUN_00457260();
		lat = F(float, 0x30c);
		if (lat < 0.0f) {
			lat = -lat;
		}
		if (absLat >= 10.0f || lat <= 0.9f || F(float, 0x2cc) <= 20.0f) {
			if (1.0f < lat) {
				// the original jumps into the branch below after clearing bit 0, so bit 1 is set,
				// the steer is scaled and the timer advances as well
				m_unk0x5c.m_flags = m_unk0x5c.m_flags & 0xfe;
				m_unk0x5c.m_flags = m_unk0x5c.m_flags | 2;
				steer = (m_unk0x244 + 1.0f) * steer;
				F(float, 0x2c0) = p_time + F(float, 0x2c0);
			}
			else {
				m_unk0x5c.SetBit1(0);
				m_unk0x5c.SetBit0(1);
				m_unk0x5c.SetBit2(0);
				F(float, 0x2c0) = 0.0f;
			}
		}
		else {
			m_unk0x5c.m_flags = m_unk0x5c.m_flags | 2;
			steer = (m_unk0x244 + 1.0f) * steer;
			F(float, 0x2c0) = p_time + F(float, 0x2c0);
		}
		if (0.5f < lat) {
			F(float, 0x2e0) = 0.0f;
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
			low = (60.0f - 15.0f) * speedScale + 15.0f;
			high = (60.0f - 25.0f) * speedScale + 25.0f;
		}
		else {
			low = (60.0f - 20.0f) * speedScale + 20.0f;
			high = (60.0f - 35.0f) * speedScale + 35.0f;
		}
		if (extra != 0) {
			if (0x32 < extra) {
				F(float, 0x2e0) = 0.0f;
			}
			if (F(float, 0x2cc) <= high) {
				if (low < F(float, 0x2cc)) {
					m_unk0x5c.m_flags = m_unk0x5c.m_flags & 0xfe;
				}
			}
			else {
				m_unk0x5c.m_flags = m_unk0x5c.m_flags | 2;
			}
		}
		if (FUN_inline_IsCar(m_unk0x58) && low < F(float, 0x2cc) && 4.0f < AT(float, m_unk0x58, 0x260)) {
			m_unk0x5c.m_flags = m_unk0x5c.m_flags & 0xfe;
		}
		if ((m_unk0x5c.m_flags & 0x10) == 0 && F(float, 0x254) < F(float, 0x2cc)) {
			m_unk0x5c.m_flags = m_unk0x5c.m_flags & 0xfe;
		}
		if (1.5f < F(float, 0x2c0)) {
			F(int, 0x270) = (int) m_unk0x68;
			F(int, 0x274) = m_unk0x6c;
			m_unk0x60->FUN_004b6930(&m_unk0x68, &m_unk0x6c, m_unk0x58->m_body.VTable0x14());
			F(int, 0x2c8) = 7;
		}
	}
	if (!FUN_inline_IsCar(m_unk0x58)) {
		if (steer <= 0.1f) {
			if (steer < -0.1f) {
				steer = -1.0f;
			}
		}
		else {
			steer = 1.0f;
		}
		m_unk0x5c.SetBit1(0);
		m_unk0x5c.SetBit0(1);
		F(float, 0x314) = 0.0f;
	}
	if (steer < -1.0f) {
		steer = -1.0f;
	}
	else if (steer > 1.0f) {
		steer = 1.0f;
	}
	m_unk0x5c.m_unk0x02 = (char) (int) (steer * 127.0f);
}

// FUNCTION: LEGORACERS2 0x457260
void cCarAIObject::FUN_00457260()
{
	int i = 0;
	int found = 0;
	if (F(float, 0x314) <= 0.9f) {
		if (F(float, 0x314) < -0.9f) {
			F(float, 0x314) = -0.9f;
		}
	}
	else {
		F(float, 0x314) = 0.9f;
	}
	float diff = F(float, 0x314) - F(float, 0x310);
	if (0.05f < diff || diff < -0.05f) {
		float target = F(float, 0x314);
		float current = F(float, 0x310);
		sMatrix33* matrix = m_unk0x58->m_body.VTable0x18();
		sVec3 right;
		right.m_x = matrix->m_m[0][2];
		right.m_y = matrix->m_m[1][2];
		right.m_z = matrix->m_m[2][2];
		matrix = m_unk0x58->m_body.VTable0x18();
		sVec3 up;
		up.m_x = matrix->m_m[0][1];
		up.m_y = matrix->m_m[1][1];
		up.m_z = matrix->m_m[2][1];
		if (0 < m_unk0x1f4) {
			sCarAINear* entry = m_unk0x74;
			do {
				if (found) {
					return;
				}
				if (FUN_inline_IsCar(entry->m_unk0x08->m_unk0x04) && entry->m_unk0x00 < g_unk0x56f7c8) {
					sVec3 d = *entry->m_unk0x08->VTable0x14();
					sVec3* position = m_unk0x58->m_body.VTable0x14();
					d.m_x = d.m_x - position->m_x;
					d.m_y = d.m_y - position->m_y;
					d.m_z = d.m_z - position->m_z;
					int r = FUN_004b73d0(&right, &d, &up);
					if (current <= target) {
						if (r == 1) {
							found = 1;
						}
					}
					else if (r == 3) {
						found = 1;
					}
				}
				i++;
				entry++;
			} while (i < m_unk0x1f4);
			if (found) {
				return;
			}
		}
	}
	F(float, 0x310) = F(float, 0x310) - (F(float, 0x310) - F(float, 0x314)) * 0.05f;
}

// FUNCTION: LEGORACERS2 0x457430
void cCarAIObject::FUN_00457430()
{
	F(float, 0x2d8) = g_unk0x5790d4 * 0.3f + F(float, 0x2d8);
	if (0 < m_unk0x60->m_unk0x58 && m_unk0x68 != 0) {
		sCarAINode* node = &m_unk0x68->m_nodes[m_unk0x6c];
		float* n = (float*) node;
		sVec3* target = &m_unk0x278;
		*target = node->m_pos;
		sVec3* position = m_unk0x58->m_body.VTable0x14();
		target->m_x = target->m_x - position->m_x;
		target->m_y = target->m_y - position->m_y;
		target->m_z = target->m_z - position->m_z;
		if (target->FUN_inline_LengthSq() < 0.001f) {
			target->m_x = 0.0f;
			target->m_y = 0.0f;
			target->m_z = 1.0f;
		}
		float dist = target->FUN_004a4c80();
		float smaller;
		if (n[7] <= n[6]) {
			smaller = n[7];
		}
		else {
			smaller = n[6];
		}
		if (smaller <= dist) {
			if (dist < smaller * 4.0f) {
				float t = (dist - smaller) / (smaller * 3.0f);
				sMatrix33* matrix = m_unk0x58->m_body.VTable0x18();
				sVec3 ref;
				ref.m_x = matrix->m_m[0][2];
				ref.m_y = matrix->m_m[1][2];
				ref.m_z = matrix->m_m[2][2];
				sVec3 out;
				m_unk0x60->FUN_004b67f0(&m_unk0x68, &m_unk0x6c, m_unk0x58->m_body.VTable0x14(), F(int, 0x2b0), &out, 0,
										ref);
				float rest = 1.0f - t;
				target->m_x = t * target->m_x;
				target->m_y = t * target->m_y;
				target->m_z = t * target->m_z;
				target->m_x = rest * out.m_x + target->m_x;
				target->m_y = out.m_y * rest + target->m_y;
				target->m_z = rest * out.m_z + target->m_z;
			}
		}
		else {
			F(int, 0x2c8) = 1;
			F(int, 0x2d8) = 0;
		}
	}
	m_unk0x5c.SetBit0(1);
	m_unk0x5c.SetBit1(0);
	m_unk0x5c.SetBit2(0);
}

// FUNCTION: LEGORACERS2 0x4577b0
void cCarAIObject::FUN_004577b0()
{
	if (!FUN_inline_IsCar(m_unk0x58) || m_unk0x1f4 == 0) {
		return;
	}
	int count = m_unk0x1f4;
	if (1 < count) {
		F(int, 0x308) = 0;
		int swapped;
		do {
			swapped = 0;
			int i = 0;
			if (count - 1 < 1) {
				break;
			}
			sCarAINear* entry = &m_unk0x74[1];
			do {
				if (entry[-1].m_unk0x04 < entry[0].m_unk0x04) {
					swapped = 1;
					sCarAINear tmp = entry[0];
					entry[0] = entry[-1];
					entry[-1] = tmp;
				}
				count = m_unk0x1f4;
				i++;
				entry++;
			} while (i < count - 1);
		} while (swapped);
	}
	cCarAIOther* saved = m_unk0x284;
	int selected = -1;
	const int* priority = k_unk0x5320b8;
	do {
		int found = 0;
		int i = 0;
		if (0 < m_unk0x1f4) {
			do {
				sCarAINear* entry = &m_unk0x74[i];
				cCarAIOther* other = entry->m_unk0x08;
				m_unk0x284 = other;
				int type = (char) (other->m_unk0x04->m_flags >> 13);
				if (type == *priority) {
					switch (type) {
					case 4: {
						cRandom* r = FUN_004b99b0();
						if (FUN_inline_RandFloat(r) >= m_unk0x250) {
							break;
						}
						if (entry->m_unk0x00 < m_unk0x70 * 0.5f) {
							found = FUN_00457ab0();
						}
						break;
					}
					case 0:
						if (entry->m_unk0x00 < m_unk0x70 * 0.5f) {
							found = FUN_00457ab0();
						}
						break;
					case 2:
						if (g_unk0x56f7dc < entry->m_unk0x04) {
							found = FUN_00458340();
						}
						break;
					case 3:
						if (entry->m_unk0x00 < m_unk0x70 * 0.5f) {
							found = FUN_00457dd0();
						}
						break;
					case 5:
						if (entry->m_unk0x00 < m_unk0x70 * 0.5f) {
							found = FUN_00458160();
						}
						break;
					case 6:
						if (m_unk0x2c8 == 9 && entry->m_unk0x00 < m_unk0x70 * 0.5f) {
							FUN_00457ab0();
						}
						found = 0;
						i++;
						continue;
					default:
						found = 0;
						i++;
						continue;
					}
				}
				if (found == 0) {
					i++;
				}
				else {
					selected = i;
					i = m_unk0x1f4;
				}
			} while (i < m_unk0x1f4);
			if (found) {
				if (m_unk0x284 == saved) {
					return;
				}
				F(int, 0x328) = 0;
				if (!FUN_inline_IsCar(m_unk0x74[selected].m_unk0x08->m_unk0x04)) {
					return;
				}
				cRandom* r = FUN_004b99b0();
				if (FUN_inline_RandFloat(r) < m_unk0x250) {
					F(int, 0x328) = (int) m_unk0x284->m_unk0x04;
				}
				return;
			}
		}
		priority++;
		if (priority >= k_unk0x5320b8 + 6) {
			m_unk0x284 = saved;
			return;
		}
	} while (1);
}

// FUNCTION: LEGORACERS2 0x457ab0
int cCarAIObject::FUN_00457ab0()
{
	if (m_unk0x2cc < 10.0f) {
		return 0;
	}
	sVec3 position = *m_unk0x284->VTable0x14();
	float r = FUN_004b7250(&position, m_unk0x284->m_unk0x04->m_unk0x50);
	if (1.0f < r) {
		return 0;
	}
	float closeness = 1.0f - r;
	position = *m_unk0x284->VTable0x14();
	sVec3* own = m_unk0x58->m_body.VTable0x14();
	position.m_x = position.m_x - own->m_x;
	position.m_y = position.m_y - own->m_y;
	position.m_z = position.m_z - own->m_z;
	sMatrix33* matrix = m_unk0x58->m_body.VTable0x18();
	sVec3 forward;
	forward.m_x = matrix->m_m[0][2];
	forward.m_y = matrix->m_m[1][2];
	forward.m_z = matrix->m_m[2][2];
	sVec3 aim;
	if (m_unk0x2c8 == 1 && 0 < m_unk0x60->m_unk0x58 && m_unk0x68 != 0) {
		m_unk0x60->FUN_004b67f0(&m_unk0x68, &m_unk0x6c, m_unk0x58->m_body.VTable0x14(), m_unk0x2b0, &aim, 0, forward);
	}
	else {
		aim = forward;
	}
	sVec3 side;
	side.m_x = position.m_z - 0.0f;
	side.m_y = 0.0f;
	side.m_z = 0.0f - position.m_x;
	sVec3 axis;
	axis.m_x = 0.0f;
	axis.m_y = 1.0f;
	axis.m_z = 0.0f;
	if (0.001f <= side.FUN_inline_LengthSq()) {
		side.FUN_004a4c80();
	}
	else {
		side.m_x = 0.0f;
		side.m_y = 1.0f;
		side.m_z = 0.0f;
	}
	float angle = g_pi * 0.0055555557f * 50.0f;
	if (aim.m_x * side.m_x + side.m_y * aim.m_y + side.m_z * aim.m_z < 0.0f) {
		angle = -angle;
	}
	FUN_004a5d20(&aim, &axis, (closeness * 0.5f + 0.5f) * angle, 0);
	m_unk0x278 = aim;
	m_unk0x2c8 = (m_unk0x2c8 != 9) ? 2 : 10;
	m_unk0x2c0 = 0.21f;
	m_unk0x5c.SetBit0(1);
	m_unk0x5c.SetBit1(0);
	m_unk0x5c.SetBit2(0);
	if (35.0f < m_unk0x2cc) {
		if (0.5f < closeness) {
			m_unk0x5c.m_flags = m_unk0x5c.m_flags & 0xfe;
		}
		if (0.8f < closeness) {
			m_unk0x5c.m_flags = m_unk0x5c.m_flags | 2;
		}
	}
	return 1;
}

// FUNCTION: LEGORACERS2 0x457dd0
int cCarAIObject::FUN_00457dd0()
{
	int result = 0;
	float diff = F(float, 0x314) - F(float, 0x310);
	if (0.05f < diff || diff < -0.05f
		|| (FUN_inline_IsCar(m_unk0x58) && AT(int, AT(char*, m_unk0x284->m_unk0x04, 0x1bc), 0x80) == 0)) {
		return 0;
	}
	sVec3 other = *m_unk0x284->VTable0x14();
	float r = FUN_004b7250(&other, AT(float, AT(void*, m_unk0x284->m_unk0x04->m_unk0x48, 8), 8));
	cCarAICar* car = m_unk0x58;
	F(sVec3, 0x2ec) = car->m_unk0x118;
	sVec3 own = car->m_unk0x118;
	if (0.001f < (own.m_y * own.m_y + own.m_z * own.m_z) + own.m_x * own.m_x) {
		own.FUN_004a4c80();
	}
	cCarAICar* otherCar = (cCarAICar*) m_unk0x284->m_unk0x04;
	sVec3 theirs = otherCar->m_unk0x118;
	// The original takes the other car's velocity for the closing speed BEFORE normalising it (the normalised
	// copy is not used afterwards).
	float relative = m_unk0x2cc - ((own.m_z * theirs.m_z + own.m_y * theirs.m_y) + own.m_x * theirs.m_x);
	if (0.001f <= (theirs.m_z * theirs.m_z + theirs.m_y * theirs.m_y) + theirs.m_x * theirs.m_x) {
		theirs.FUN_004a4c80();
	}
	if (1.0 <= (double) r) {
		F(float, 0x314) = 0.0f;
		return 0;
	}
	sVec3 offset = other;
	sVec3* position = m_unk0x58->m_body.VTable0x14();
	offset.m_x = offset.m_x - position->m_x;
	offset.m_y = offset.m_y - position->m_y;
	offset.m_z = offset.m_z - position->m_z;
	float dist = offset.FUN_004a4c80();
	cRandom* rnd = FUN_004b99b0();
	if (m_unk0x240 <= FUN_inline_RandFloat(rnd)) {
		if ((26.0f < relative && dist < 20.0f) || (10.0f < relative && dist < 5.0f)) {
			result = FUN_00457ab0();
			if (result != 0) {
				F(int, 0x308) = 1;
			}
		}
		else if (0.0f < relative && relative < 10.0f && dist < 6.0f) {
			if (0.05f < F(float, 0x314)) {
				F(float, 0x314) = 0.3f;
				return 0;
			}
			if (-0.05f <= F(float, 0x314)) {
				cRandom* r2 = FUN_004b99b0();
				if (r2->m_unk0x48 != 0 && 0.5f < FUN_inline_RandFloat(r2)) {
					F(float, 0x314) = 0.3f;
					return 0;
				}
			}
			F(float, 0x314) = -0.3f;
			return 0;
		}
	}
	return result;
}

// FUNCTION: LEGORACERS2 0x458160
int cCarAIObject::FUN_00458160()
{
	int result = 0;
	sMatrix33* matrix = m_unk0x58->m_body.VTable0x18();
	sVec3 right;
	{ float t = matrix->m_m[0][2]; right.m_x = t; }
	{ float t = matrix->m_m[1][2]; right.m_y = t; }
	{ float t = matrix->m_m[2][2]; right.m_z = t; }
	matrix = m_unk0x58->m_body.VTable0x18();
	sVec3 up;
	{ float t = matrix->m_m[0][1]; up.m_x = t; }
	{ float t = matrix->m_m[1][1]; up.m_y = t; }
	{ float t = matrix->m_m[2][1]; up.m_z = t; }
	sVec3 d = *m_unk0x284->VTable0x14();
	sVec3* position = m_unk0x58->m_body.VTable0x14();
	d.m_x = d.m_x - position->m_x;
	d.m_y = d.m_y - position->m_y;
	d.m_z = d.m_z - position->m_z;
	if (FUN_004b73d0(&right, &d, &up) == 0) {
		matrix = m_unk0x284->VTable0x18();
		sVec3 right2;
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
		sVec3 back;
		back.m_x = -d.m_x;
		back.m_y = -d.m_y;
		back.m_z = -d.m_z;
		if (FUN_004b73d0(&right2, &back, &up) == 0) {
			sVec3 other = *m_unk0x284->VTable0x14();
			float r = FUN_004b7250(&other, AT(float, AT(void*, m_unk0x284->m_unk0x04->m_unk0x48, 8), 8));
			if (r <= 1.0f && r < 0.8f) {
				return 0;
			}
			result = 1;
			F(float, 0x314) = 0.0f;
			F(int, 0x308) = 1;
		}
	}
	return result;
}

// FUNCTION: LEGORACERS2 0x458340
int cCarAIObject::FUN_00458340()
{
	if (FUN_inline_AIEvents()->FUN_00490130(m_unk0x58->m_unk0x1bc) != 0) {
		return 0;
	}
	sCarAITrack* track = m_unk0x68;
	int index = m_unk0x6c;
	sVec3 position = *m_unk0x284->VTable0x14();
	m_unk0x60->FUN_004b6930(&track, &index, &position);
	if (m_unk0x60->FUN_004b6a60(m_unk0x68, m_unk0x6c, track, index, m_unk0x2b0, 1) == 0) {
		return 0;
	}
	float* n = (float*) &track->m_nodes[index];
	sVec3 d;
	d.m_y = n[1];
	d.m_x = n[0] - position.m_x;
	d.m_z = n[2] - position.m_z;
	float a = n[3];
	float b = n[5];
	if (m_unk0x2b0 == 0) {
		a = -a;
		b = -b;
	}
	sVec3 t;
	t.m_x = b - 0.0f;
	t.m_y = 0.0f;
	t.m_z = 0.0f - a;
	if (0.001f <= t.FUN_inline_LengthSq()) {
		t.FUN_004a4c80();
	}
	else {
		t.m_x = 0.0f;
		t.m_z = 0.0f;
	}
	float v = t.m_x * d.m_x + t.m_z * d.m_z;
	if (v < 0.0f) {
		if (m_unk0x2b0 != 0) {
			v = v / n[7];
			F(float, 0x314) = v;
			m_unk0x26c = 1;
			return 1;
		}
	}
	else if (m_unk0x2b0 == 0) {
		v = v / n[7];
		F(float, 0x314) = v;
		m_unk0x26c = 1;
		return 1;
	}
	v = v / n[6];
	F(float, 0x314) = v;
	m_unk0x26c = 1;
	return 1;
}

// FUNCTION: LEGORACERS2 0x4586b0
void cCarAIObject::VTable0x60()
{
	sVec3 position;
	sQuat rotation;
	if (g_unk0x554450 == 4 && F(int, 0x318) == 0) {
		if (F(int, 0x218) == 0) {
			position = m_unk0x1fc;
			rotation = m_unk0x208;
		}
		else {
			position = F(sVec3, 0x21c);
			rotation = F(sQuat, 0x228);
		}
	}
	else {
		F(int, 0x318) = 0;
		position = m_unk0x1fc;
		rotation = m_unk0x208;
	}
	float radius = m_unk0x58->m_unk0x50;
	sVec3 d = position;
	sVec3* own = m_unk0x58->m_body.VTable0x14();
	d.m_x = d.m_x - own->m_x;
	d.m_y = d.m_y - own->m_y;
	d.m_z = d.m_z - own->m_z;
	double lenSq = d.FUN_00431ef0(d);
	if (radius < 100.0f && lenSq < (double) radius * (double) radius) {
		d = position;
		own = m_unk0x58->m_body.VTable0x14();
		d.m_x = d.m_x - own->m_x;
		d.m_y = d.m_y - own->m_y;
		d.m_z = d.m_z - own->m_z;
		d.FUN_004a4c80();
		d.m_y = d.m_y * radius;
		d.m_z = d.m_z * radius;
		position.m_x = position.m_x + d.m_x * radius;
		position.m_y = d.m_y + position.m_y;
		position.m_z = position.m_z + d.m_z;
	}
	cAIWorld* world = g_unk0x5544b8;
	if (world != 0 && world->FUN_004b55c0(&position) != 0) {
		position = F(sVec3, 0x2f8);
	}
	if (F(int, 0x218) == 0) {
		position.m_y = position.m_y + 2.0f;
		if (world != 0 && world->FUN_004b55c0(&position) != 0) {
			position.m_y = position.m_y - 2.0f;
		}
	}
	cCarAICar* car = m_unk0x58;
	char* driver;
	if (FUN_inline_IsCar(car)) {
		cAIObject* ai = (cAIObject*) car->m_unk0x1bc;
		driver = (char*) ai;
		ai->VTable0x5c(&position, 0);
		ai->VTable0x60(&rotation, 0);
		car->m_body.VTable0x20(&position);
		car->m_body.VTable0x24(&rotation);
		car->VTable0x54(g_unk0x5790d0 * 4.0f);
		car->FUN_00444960();
	}
	else {
		car->m_body.VTable0x20(&position);
		car->m_body.VTable0x24(&rotation);
		car->m_body.VTable0x4c();
		driver = AT(char*, AT(char*, m_unk0x58, 0x39c), 0x5c);
	}
	if (g_unk0x554450 == 4 && 0 < m_unk0x60->m_unk0x58) {
		if (m_unk0x68 != 0) {
			F(int, 0x274) = m_unk0x6c;
			F(int, 0x270) = (int) m_unk0x68;
			m_unk0x60->FUN_004b6930(&m_unk0x68, &m_unk0x6c, m_unk0x58->m_body.VTable0x14());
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
void cCarAIObject::FUN_00458a70(float p_time)
{
	if (m_unk0x60->m_unk0x58 < 1) {
		return;
	}
	sCarAITrack* track = m_unk0x68;
	if (track == 0) {
		return;
	}
	char* supervisor = (char*) FUN_inline_AIMode()->m_unk0x64;
	if (supervisor == 0) {
		return;
	}
	int i = 0;
	if (AT(int, supervisor, 0x138) < 1) {
		return;
	}
	while (AT(int, supervisor, 0x140 + i * 0x44) != (int) m_unk0x58) {
		i++;
		if (AT(int, supervisor, 0x138) <= i) {
			return;
		}
	}
	char* record = supervisor + 0x140 + i * 0x44;
	if (record == 0) {
		return;
	}
	if (AT(int, record, 0x30) < AT(int, record, 0x2c)) {
		m_unk0x2b0 = 1;
		return;
	}
	if (AT(int, record, 0x14) == 0) {
		return;
	}
	int index = m_unk0x6c;
	cCarAICar* ahead = AT(cCarAICar*, supervisor, 0x68 + AT(int, record, 0x14) * 4);
	sVec3 position = *ahead->m_body.VTable0x14();
	m_unk0x60->FUN_004b6930(&track, &index, &position);
	int r = m_unk0x60->FUN_004b6a60(m_unk0x68, m_unk0x6c, track, index, m_unk0x2b0, 0);
	int dir = m_unk0x2b0;
	if ((r != 0) == (dir == 0)) {
		F(float, 0x2d0) = p_time + F(float, 0x2d0);
	}
	else {
		F(float, 0x2d0) = 0.0f;
	}
	if (1.5f < F(float, 0x2d0)) {
		m_unk0x2b0 = (dir == 0);
		F(float, 0x2d0) = 0.0f;
	}
}

// FUNCTION: LEGORACERS2 0x459180
void cCarAIObject::FUN_00459180()
{
	int count = 0;
	sMatrix33* matrix = m_unk0x58->m_body.VTable0x18();
	sVec3 forward;
	forward.m_x = matrix->m_m[0][2];
	forward.m_y = matrix->m_m[1][2];
	forward.m_z = matrix->m_m[2][2];
	matrix = m_unk0x58->m_body.VTable0x18();
	sVec3 up;
	up.m_x = matrix->m_m[0][1];
	up.m_y = matrix->m_m[1][1];
	up.m_z = matrix->m_m[2][1];
	cCarAICar* others[8];
	int players = FUN_inline_AIGame()->m_unk0x18;
	if (0 < players) {
		int i = 0;
		do {
			cAIObject* player = FUN_inline_AIGame()->m_unk0x28[i];
			cCarAICar* car = (cCarAICar*) AT(cObject*, player, 0x1e8);
			sVec3 position = *car->m_body.VTable0x14();
			int blocked = FUN_004b73d0(&forward, &position, &up);
			int alive = 1;
			int type = AT(int, player, 0x64);
			if (type != 4 && type != 2) {
				alive = AT(int, player, 0x80);
			}
			if (blocked == 0 && car != m_unk0x58 && alive != 0) {
				others[count] = car;
				count++;
			}
			i++;
		} while (i < players);
		if (count != 0) {
			matrix = m_unk0x58->m_body.VTable0x18();
			forward.m_x = matrix->m_m[0][2];
			forward.m_z = matrix->m_m[2][2];
			forward.m_y = 0.0f;
			if (0.001f <= forward.m_x * forward.m_x + forward.m_z * forward.m_z) {
				forward.FUN_004a4c80();
			}
			else {
				forward.m_x = 0.0f;
				forward.m_y = 0.0f;
				forward.m_z = 1.0f;
			}
			i = 0;
			if (0 < count) {
				cCarAICar** other = others;
				while (1) {
					sVec3 d = *(*other)->m_body.VTable0x14();
					sVec3* position = m_unk0x58->m_body.VTable0x14();
					d.m_x = d.m_x - position->m_x;
					d.m_y = d.m_y - position->m_y;
					d.m_z = d.m_z - position->m_z;
					if (0.001f <= d.FUN_inline_LengthSq()) {
						d.FUN_004a4c80();
					}
					else {
						d.m_x = 0.0f;
						d.m_y = 0.0f;
						d.m_z = 1.0f;
					}
					float dot = d.FUN_inline_Dot(forward);
					if (dot <= 1.0f) {
						if (dot < -1.0f) {
							dot = -1.0f;
						}
					}
					else {
						dot = 1.0f;
					}
					if (g_unk0x56f7dc < dot) {
						break;
					}
					i++;
					other++;
					if (count <= i) {
						return;
					}
				}
				m_unk0x5c.m_flags = m_unk0x5c.m_flags | 8;
				F(float, 0x2e4) = k_unk0x5320b4;
			}
		}
	}
}
