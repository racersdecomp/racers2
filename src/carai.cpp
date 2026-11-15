#include "carai.h"

#include "maths.h"
#include <math.h>
#include "objectfactory.h"

// Unit 0x455ae0 - 0x4597b0. 0x455ae0 / 0x455af0 are the maths.h initialiser; 0x455b00 .. 0x455c50
// are the dynamic initialisers of the globals below.

// GLOBAL: LEGORACERS2 0x56f800
static sName24 g_unk0x56f800("noname");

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

// GLOBAL: LEGORACERS2 0x533838
extern const float g_unk0x533838 = 6.0f;

// GLOBAL: LEGORACERS2 0x5320ac
static const float k_unk0x5320ac = 6.0f;

// GLOBAL: LEGORACERS2 0x5320b0
static const float k_unk0x5320b0 = 4096.0f;

// GLOBAL: LEGORACERS2 0x532208
static const float k_unk0x532208 = 0.014285714f;

// GLOBAL: LEGORACERS2 0x5320b4
static const float k_unk0x5320b4 = 0.1f;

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
cCarAIObjectFactory g_carAIObjectFactory("cCarAIObject");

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
int FUN_00458680()
{
	if (g_unk0x53e3c0->m_unk0x08 != 6) {
		return 0;
	}

	if (g_unk0x53e3c0->m_unk0x0c == 2 || g_unk0x53e3c0->m_unk0x0c == 4) {
		return g_unk0x53e3c0->m_unk0x10 == 5;
	}

	return 0;
}

// FUNCTION: LEGORACERS2 0x458be0
void cCarAIObject::FUN_00458be0()
{
	cAIEvents* events = g_unk0x5544a4;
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
		g_unk0x5544a4->VTable0x3c(&g_unk0x576ff8, &rec);
		g_unk0x5544a4->VTable0x3c(&g_unk0x577010, m_unk0x58->m_unk0x1bc);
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
	int mode = g_unk0x554474->m_unk0x58;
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
void cCarAIObject::FUN_004595c0(int p_unused)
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

// STUB: LEGORACERS2 0x455d80
void cCarAIObject::VTable0x50() {}

// STUB: LEGORACERS2 0x4560f0
int cCarAIObject::VTable0x18(float p_time)
{
	return 0;
}

// STUB: LEGORACERS2 0x4586b0
void cCarAIObject::VTable0x60() {}

// STUB: LEGORACERS2 0x457ab0
void cCarAIObject::FUN_00457ab0() {}

// STUB: LEGORACERS2 0x459180
void cCarAIObject::FUN_00459180() {}
