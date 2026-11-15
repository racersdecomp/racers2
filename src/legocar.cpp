#include "legocar.h"
#include <math.h>
#include <string.h>

// Static initialisers: 0x440610/0x440620 (2 pi, from maths.h), 0x440630 (g_noname), 0x440650,
// 0x440680, 0x4406b0, 0x4406e0 (float constants), 0x440710 (wheel model names), 0x440800 (factory).

const float g_unk0x53157c = 0.25f;
const float g_unk0x531588 = 0.8f;
const float g_unk0x53158c = 0.25f;

// GLOBAL: LEGORACERS2 0x531584
const float g_unk0x531584 = 25.0f;
// GLOBAL: LEGORACERS2 0x531590
const float g_unk0x531590 = 5.0f;
// GLOBAL: LEGORACERS2 0x531594
const float g_unk0x531594 = 8.0f;
// GLOBAL: LEGORACERS2 0x531598
const float g_unk0x531598 = 0.3f;

// GLOBAL: LEGORACERS2 0x56d980
sName24 g_noname("noname");

// GLOBAL: LEGORACERS2 0x56d998
sFileName g_wheelModels[14] = {
	sFileName("Game Data\\Arctic\\Cars\\Models\\buggy_wheel.MD2"),
	sFileName("Game Data\\objects\\bricks\\adventures\\wheel jeep.MD2"),
	sFileName("Game Data\\objects\\bricks\\car_craze\\wheels\\chill_wheel.MD2"),
	sFileName("Game Data\\objects\\bricks\\car_craze\\wheels\\freeze_wheel.MD2"),
	sFileName("Game Data\\objects\\bricks\\car_craze\\wheels\\lightor_wheel.MD2"),
	sFileName("Game Data\\objects\\bricks\\car_craze\\wheels\\warrior_wheel.MD2"),
	sFileName("Game Data\\objects\\bricks\\car_craze\\wheels\\duster_wheel.MD2"),
	sFileName("Game Data\\objects\\bricks\\car_craze\\wheels\\ghost_wheel.MD2"),
	sFileName("Game Data\\objects\\bricks\\car_craze\\wheels\\snake_wheel.MD2"),
	sFileName("Game Data\\Arctic\\Cars\\Models\\buggy_wheel.MD2"),
	sFileName("Game Data\\Arctic\\Cars\\Models\\buggy_wheel.MD2"),
	sFileName("Game Data\\Arctic\\Cars\\Models\\buggy_wheel.MD2"),
	sFileName("Game Data\\Arctic\\Cars\\Models\\buggy_wheel.MD2"),
	sFileName("Game Data\\Arctic\\Cars\\Models\\buggy_wheel.MD2")};

// GLOBAL: LEGORACERS2 0x56d6b8
cLegoCarFactory g_legoCarFactory("cLegoCar");

// FUNCTION: LEGORACERS2 0x440830
cObject* cLegoCarFactory::FUN_004a3e60(int p_unused, sObjectDesc* p_desc)
{
	sLegoCarDesc* desc = (sLegoCarDesc*) p_desc;
	*(sVec3*) &((sGeneralMobileDesc*) desc)->m_unk0x60 = FUN_inline_Vec3(0.44036695f, 0.35294116f, 1.0666666f);
	desc->m_unk0xf8 = 0.5f;
	return new cLegoCar(desc);
}

// FUNCTION: LEGORACERS2 0x4408a0
cLegoCar::cLegoCar(sLegoCarDesc* p_desc)
	: cCar(p_desc), m_unk0x1bc(p_desc->m_unk0x104), m_unk0x1d4(0), m_unk0x1f4(0), m_unk0x204(0),
	  m_unk0x214(0), m_unk0x218(0), m_unk0x21c(0), m_unk0x25c(0), m_unk0x260(0), m_unk0x264(0),
	  m_unk0x268(0), m_unk0x290(0), m_unk0x294(p_desc->m_unk0x108), m_unk0x29c(0), m_unk0x2c4(0),
	  m_unk0x2c8(0), m_unk0x2cc(0)
{
	for (int i = 0; i < 4; i++) {
		m_wheels[i] = 0;
	}
}

// FUNCTION: LEGORACERS2 0x440950
int cLegoCar::VTable0x50()
{
	return sizeof(cLegoCar);
}

// SYNTHETIC: LEGORACERS2 0x440960
// cLegoCar::`scalar deleting destructor'

// FUNCTION: LEGORACERS2 0x440980
cUnk0x5308d0::~cUnk0x5308d0()
{
}

// The cMobileBody at +0x58 of an object, without the null check of a pointer conversion.
inline cMobileBody* FUN_inline_BodyOf(cObject* p_object)
{
	return (cMobileBody*) ((char*) p_object + 0x58);
}

// The car that owns this body: the body is the cMobileBody at +0x58.
inline cLegoCar* FUN_inline_BodyCar(cLegoCarBody* p_body)
{
	return (cLegoCar*) ((char*) p_body - 0x58);
}

inline float FUN_inline_AbsBits(float p_value)
{
	int bits = *(int*) &p_value & 0x7fffffff;
	return *(float*) &bits;
}

// STUB: LEGORACERS2 0x4409a0
void cLegoCar::FUN_004a2f10()
{
	// 6916 bytes: builds the car (wheels, sounds, shell manager) from the description
}

// FUNCTION: LEGORACERS2 0x4425a0
void cLegoCar::FUN_004a2fe0()
{
	FUN_00445a80(0, m_unk0x48);
	cLegoWheel** wheel = &m_wheels[3];
	int n = 4;
	do {
		cLegoWheel* w = *wheel;
		if (m_unk0x1bc->FUN_0044b060() == 1) {
			g_unk0x5543f8.FUN_0045e960(w->m_unk0x48);
		}
		if (*m_unk0x1d0 <= 8) {
			if (g_renderer->VTable0x190() == 1) {
				w->m_unk0x48->FUN_004aa260(0, 0, 1);
			}
		}
		w->FUN_004a2fe0();
		wheel--;
		n--;
	} while (n != 0);
	m_unk0x298->FUN_004a2fe0();
	if (m_unk0x1bc->FUN_0044b060() == 1) {
		g_unk0x5543f8.FUN_0045e960(m_unk0x48);
	}
	cGeneralMobile::FUN_004a2fe0();
	cSoundManager* sound = FUN_004af2f0(1);
	sound->VTable0x3c(m_voices[8]);
	sound->VTable0x3c(m_voices[7]);
	sound->VTable0x3c(m_voices[6]);
	sound->VTable0x3c(m_voices[5]);
	sound->VTable0x3c(m_voices[4]);
	sound->VTable0x3c(m_voices[3]);
	sound->VTable0x3c(m_voices[2]);
	sound->VTable0x3c(m_voices[1]);
	sound->VTable0x3c(m_voices[0]);
	if (m_unk0x298) {
		delete m_unk0x298;
	}
	cLegoWheel** wheel2 = &m_wheels[3];
	int n2 = 4;
	do {
		if (m_unk0x248) {
			delete m_unk0x24c[wheel2 - m_wheels];
			int* body = **(int***) ((char*) *wheel2 + 0x60);
			body[3] = 0;
			body[5] = 0;
		}
		if (*wheel2) {
			delete *wheel2;
		}
		wheel2--;
		n2--;
	} while (n2 != 0);
}

// STUB: LEGORACERS2 0x442730
int cLegoCar::VTable0x18(float p_time)
{
	return 0; // 2022 bytes: per-frame update
}

// STUB: LEGORACERS2 0x442f20
int cLegoCar::VTable0x24()
{
	return 0; // 628 bytes
}

// FUNCTION: LEGORACERS2 0x4431a0
int cLegoCar::VTable0x20()
{
	unsigned int& flags = m_unk0x1ac;
	float v = m_unk0x18c;
	flags &= ~8;
	if (v == 0.0f && (m_unk0x1b4 & 0xf0) == 0xf0 && ((sVec3*) ((char*) this + 0x118))->FUN_inline_LengthSq() < 0.15f) {
		*(sVec3*) ((char*) this + 0x118) = FUN_inline_Vec3(0, 0, 0);
		*(sVec3*) ((char*) this + 0x100) = FUN_inline_Vec3(0, 0, 0);
		*(sVec3*) ((char*) this + 0x154) = FUN_inline_Vec3(0, 0, 0);
		*(sVec3*) ((char*) this + 0x160) = FUN_inline_Vec3(0, 0, 0);
		*(sVec3*) ((char*) this + 0x10c) = FUN_inline_Vec3(0, 0, 0);
		*(sVec3*) ((char*) this + 0x124) = FUN_inline_Vec3(0, 0, 0);
		flags |= 8;
	}
	return cGeneralMobile::VTable0x20();
}

// STUB: LEGORACERS2 0x443360
void FUN_00443360(int p_a, int p_b, int* p_c)
{
	// 816 bytes
}

// FUNCTION: LEGORACERS2 0x4436e0
void cLegoCar::FUN_004a3010(int p_pos, int p_rot)
{
	sVec3 pos = *(sVec3*) p_pos;
	sLegoCarParams* params = m_unk0x1bc;
	sVec3 offset = params->m_unk0x130;
	pos += offset;
	sQuat rot = *(sQuat*) p_rot;
	rot.FUN_004a5500(params->m_unk0x13c);
	cObject::FUN_004a3010((int) &pos, (int) &rot);
}

// FUNCTION: LEGORACERS2 0x443790
void cLegoCar::FUN_00443790(float p_a)
{
	p_a = (g_unk0x531584 * p_a) * *(float*) ((char*) this + 0x178);
	sMatrix33 m = *FUN_inline_BodyOf(this)->GetMatrix();
	sVec3 dir;
	dir.m_x = m.m_m[0][2];
	dir.m_y = m.m_m[1][2];
	dir.m_z = m.m_m[2][2];
	dir *= p_a;
	*(sVec3*) ((char*) this + 0x100) += dir;
}

// FUNCTION: LEGORACERS2 0x443830
void cLegoCar::FUN_00443830(sVec3* p_out)
{
	*p_out = *FUN_inline_BodyOf(m_wheels[2])->GetPos();
	sVec3* b = FUN_inline_BodyOf(m_wheels[3])->GetPos();
	p_out->m_x = b->m_x + p_out->m_x;
	p_out->m_y = b->m_y + p_out->m_y;
	p_out->m_z = b->m_z + p_out->m_z;
	p_out->m_x = p_out->m_x * 0.5f;
	p_out->m_y = p_out->m_y * 0.5f;
	p_out->m_z = p_out->m_z * 0.5f;
}

// FUNCTION: LEGORACERS2 0x4438b0
void cLegoCar::FUN_004438b0(sVec3* p_out)
{
	*p_out = m_wheels[2]->FUN_inline_Vec0xd4();
	sVec3 v = m_wheels[3]->FUN_inline_Vec0xd4();
	p_out->m_x = (v.m_x + p_out->m_x) * 0.5f;
	p_out->m_y = (v.m_y + p_out->m_y) * 0.5f;
	p_out->m_z = (v.m_z + p_out->m_z) * 0.5f;
}

// FUNCTION: LEGORACERS2 0x443930
void cLegoCar::FUN_00443930(sVec3* p_out, sQuat* p_rot)
{
	sVec3 mid;
	sVec3 offset;
	sMatrix33 m1;
	sMatrix33 m2;
	FUN_004438b0(&offset);
	m1.FUN_004a4d30(p_rot);
	offset.FUN_004a4e00(m1);
	m2.FUN_004a4d30(FUN_inline_BodyOf(this)->GetRot());
	offset.FUN_004a4e00(m2);
	FUN_00443830(&mid);
	mid -= *FUN_inline_BodyOf(this)->GetPos();
	mid -= offset;
	*p_out += mid;
}

// FUNCTION: LEGORACERS2 0x4439f0
void cLegoCar::VTable0x3c(int p_name, int p_value)
{
	sName24* name = (sName24*) p_name;
	if (name->FUN_inline_Equals(&g_unk0x577078)) {
		m_unk0x1bc->VTable0x3c(&g_unk0x577078, p_value);
		return;
	}
	if (name->FUN_inline_Equals(&g_unk0x577030)) {
		m_unk0x1bc->VTable0x3c(&g_unk0x577030, p_value);
		return;
	}
	if (name->FUN_inline_Equals(&g_unk0x577060)) {
		m_unk0x1bc->VTable0x3c(&g_unk0x577060, p_value);
		return;
	}
	if (name->FUN_inline_Equals(&g_unk0x576f50)) {
		m_unk0x1bc->VTable0x3c(&g_unk0x576f50, p_value);
		return;
	}
	if (name->FUN_inline_Equals(&g_unk0x576fc8)) {
		m_unk0x1bc->VTable0x3c(&g_unk0x576fc8, p_value);
	}
	if (name->FUN_inline_Equals(&g_unk0x577048)) {
		m_unk0x1bc->VTable0x3c(&g_unk0x577048, p_value);
	}
	if (name->FUN_inline_Equals(&g_unk0x576fe0)) {
		m_unk0x1bc->VTable0x3c(&g_unk0x576fe0, p_value);
	}
	if (name->FUN_inline_Equals(&g_unk0x576f68)) {
		m_unk0x1bc->VTable0x3c(&g_unk0x576f68, p_value);
	}
	if (name->FUN_inline_Equals(&g_unk0x576f98)) {
		m_unk0x1bc->VTable0x3c(&g_unk0x576f98, p_value);
	}
	if (name->FUN_inline_Equals(&g_unk0x576fb0)) {
		FUN_004445e0(*(float*) p_value);
	}
}

// FUNCTION: LEGORACERS2 0x443c00
int cLegoCar::VTable0x44(int p_a, int p_b)
{
	float limit = g_unk0x531590;
	if (m_unk0x214 & 4) {
		limit = g_unk0x531594;
	}
	limit = limit * m_unk0x244;
	float scale = m_unk0x244;
	if (limit > m_unk0x240) {
		m_unk0x240 = g_unk0x5790d4 * 10.0f + m_unk0x240;
		if (m_unk0x240 > limit) {
			m_unk0x240 = limit;
		}
	}
	else if (limit < m_unk0x240) {
		m_unk0x240 = m_unk0x240 - g_unk0x5790d4 * 3.0f;
		if (m_unk0x240 < limit) {
			m_unk0x240 = limit;
		}
	}
	m_unk0x1bc->FUN_00449750(p_a, p_b, m_unk0x240, scale);
	return 1;
}

// Show / hide of an object (bit 3 of its flags; 0x2000000 is set whenever it is cleared).
inline void FUN_inline_Changed(cObject* p_object)
{
	unsigned int& flags = p_object->m_flags;
	if (!(flags & 8)) {
		flags |= 0x2000000;
	}
}

inline void FUN_inline_Show(cObject* p_object)
{
	unsigned int& flags = p_object->m_flags;
	if ((flags & 8) != 8) {
		flags |= 8;
		FUN_inline_Changed(p_object);
	}
}

inline void FUN_inline_Hide(cObject* p_object)
{
	unsigned int& flags = p_object->m_flags;
	if (flags & 8) {
		flags &= ~8;
		FUN_inline_Changed(p_object);
	}
}

inline void FUN_inline_SetBit2(cObject* p_object)
{
	unsigned int& flags = p_object->m_flags;
	if ((flags & 2) != 2) {
		flags |= 2;
	}
}

inline void FUN_inline_SetBit4(cObject* p_object)
{
	unsigned int& flags = p_object->m_flags;
	if ((flags & 4) != 4) {
		flags |= 4;
	}
}

inline void FUN_inline_ClearBit2(cObject* p_object)
{
	unsigned int& flags = p_object->m_flags;
	if (flags & 2) {
		flags &= ~2;
	}
}

inline void FUN_inline_ClearBit4(cObject* p_object)
{
	unsigned int& flags = p_object->m_flags;
	if (flags & 4) {
		flags &= ~4;
	}
}

// FUNCTION: LEGORACERS2 0x444370
void cLegoCar::FUN_00444370()
{
	FUN_inline_Show(this);
	FUN_inline_SetBit2(this);
	FUN_inline_SetBit4(this);
	FUN_004b9830((cUnk0x4d7eb0*) *(int*) ((char*) this + 0x60));
	cLegoWheel** wheel = m_wheels;
	for (int i = 0; i < 4; i++, wheel++) {
		cLegoWheel* w = *wheel;
		FUN_inline_Show(w);
		FUN_inline_SetBit2(w);
		FUN_inline_SetBit4(w);
		FUN_004b9830((cUnk0x4d7eb0*) *(int*) ((char*) w + 0x60));
	}
	FUN_00445160();
}

// FUNCTION: LEGORACERS2 0x444440
void cLegoCar::FUN_00444440()
{
	FUN_inline_Hide(this);
	FUN_inline_ClearBit2(this);
	FUN_inline_ClearBit4(this);
	FUN_004b9850(*(int*) ((char*) this + 0x60));
	cLegoWheel** wheel = m_wheels;
	for (int i = 0; i < 4; i++, wheel++) {
		cLegoWheel* w = *wheel;
		if (*m_unk0x1d0 <= 8) {
			FUN_inline_Hide(w);
		}
		FUN_inline_ClearBit2(w);
		FUN_inline_ClearBit4(w);
		FUN_004b9850(*(int*) ((char*) w + 0x60));
	}
	cMobileBody* body = FUN_inline_BodyOf(this);
	body->SetRot(m_unk0x1bc->VTable0x58());
	body->SetPos(m_unk0x1bc->VTable0x54());
	VTable0x54(g_unk0x5790d0 * 4.0f);
}

// STUB: LEGORACERS2 0x443cd0
void cLegoCar::FUN_00443cd0()
{
	// 1456 bytes
}

// FUNCTION: LEGORACERS2 0x444280
void cLegoCar::FUN_00444280()
{
	if (m_unk0x204) {
		m_unk0x25c = 0;
		return;
	}

	float best = 0;
	cLegoWheel** wheel = m_wheels;
	for (int i = 0; i < 4; i++, wheel++) {
		float v = FUN_inline_AbsBits((*wheel)->FUN_inline_Slip());
		if (v < 12.0f) {
			v = 12.0f;
		}
		if (v > best) {
			best = v;
		}
	}
	m_unk0x25c = best;
}

// FUNCTION: LEGORACERS2 0x444310
void cLegoCar::FUN_00444310()
{
	if (m_unk0x204) {
		m_unk0x260 = 0;
		return;
	}

	float best = 0.0f;
	cLegoWheel** wheel = &m_wheels[2];
	for (int i = 0; i < 2; i++, wheel++) {
		float v = (*wheel)->m_unk0x284;
		if (v > best) {
			best = v;
		}
	}
	m_unk0x260 = best;
}

// FUNCTION: LEGORACERS2 0x444530
void cLegoCar::FUN_00444530(float p_a)
{
	m_unk0x2bc -= p_a;
	if (m_unk0x2bc <= 0.0f) {
		m_unk0x2bc = 0;
		m_unk0x298->FUN_0043f4a0(5.0f);
		m_voices[8]->VTable0x34();
	}
}

// FUNCTION: LEGORACERS2 0x4445a0
void cLegoCar::FUN_004445a0()
{
	float v = 3.0f;
	m_unk0x2bc = m_unk0x2b0;
	int again;
	do {
		again = m_unk0x298->FUN_0043f520(v);
		v += 0.3f;
	} while (again);
}

// FUNCTION: LEGORACERS2 0x4445e0
void cLegoCar::FUN_004445e0(float p_a)
{
	if (m_unk0x2ac == 0.0f) {
		m_voices[5]->VTable0x34();
	}
	m_unk0x2ac = g_unk0x531598;
	if (m_unk0x2a8 == 0.0f) {
		m_unk0x2a8 = 0.1f;
		m_unk0x2a4 = p_a;
		FUN_00444650(p_a);
	}
}

// FUNCTION: LEGORACERS2 0x444580
void cLegoCar::FUN_00444580(float p_a)
{
	m_unk0x2bc = p_a + m_unk0x2bc;
}

// FUNCTION: LEGORACERS2 0x444650
void cLegoCar::FUN_00444650(float p_a)
{
	if (m_unk0x2bc != m_unk0x2b0) {
		if (m_unk0x2bc < m_unk0x2b8) {
			float step = p_a;
			if (m_unk0x2b8 < p_a + m_unk0x2bc) {
				step = m_unk0x2b8 - m_unk0x2bc;
			}
			FUN_00444580(step);
			p_a = p_a - step;
		}
		if (p_a != 0.0f) {
			float cur = m_unk0x2bc;
			float end = cur + p_a;
			if (end > m_unk0x2b0) {
				end = m_unk0x2b0;
			}
			p_a = cur - m_unk0x2b8;
			float v = 3.0f;
			float target = end - m_unk0x2b8;
			float limit = (float) m_unk0x298->m_unk0x70 * m_unk0x2c0;
			while (p_a != target) {
				float chunk = target - p_a;
				if (m_unk0x2c0 < chunk) {
					chunk = m_unk0x2c0;
				}
				p_a = chunk + p_a;
				if (p_a > limit) {
					m_unk0x298->FUN_0043f520(v);
					limit = limit + m_unk0x2c0;
					v = v + 0.1f;
				}
			}
			m_unk0x2bc = end;
		}
	}
}

// FUNCTION: LEGORACERS2 0x4447f0
void cLegoCar::FUN_004447f0(float p_a)
{
	if (m_unk0x2bc > 0.0f && m_unk0x2a8 == 0.0f) {
		float end = m_unk0x2bc - p_a;
		float rest = 0.0f;
		if (m_unk0x2bc >= m_unk0x2b8) {
			if (end < m_unk0x2b8) {
				rest = m_unk0x2b8 - end;
				end = m_unk0x2b8;
			}
			p_a = m_unk0x2bc - m_unk0x2b8;
			float target = end - m_unk0x2b8;
			float limit = (float) (m_unk0x298->m_unk0x70 - 1) * m_unk0x2c0;
			while (p_a != target) {
				float chunk = p_a - target;
				if (m_unk0x2c0 < chunk) {
					chunk = m_unk0x2c0;
				}
				p_a = p_a - chunk;
				if (p_a <= limit) {
					m_unk0x298->FUN_0043f4e0(5.0f);
					limit = limit - m_unk0x2c0;
				}
			}
			m_unk0x2bc = end;
		}
		else {
			rest = p_a;
		}
		if (rest != 0.0f) {
			FUN_00444530(rest);
		}
	}
}

// FUNCTION: LEGORACERS2 0x444960
void cLegoCar::FUN_00444960()
{
	if (m_unk0x2bc >= m_unk0x2b8) {
		float diff = m_unk0x2bc - m_unk0x2b8;
		FUN_004447f0(diff);
		FUN_00444650(diff);
	}
}

// FUNCTION: LEGORACERS2 0x4449a0
void cLegoCarBody::VTable0x4c()
{
	FUN_004c80d0();
	cLegoCar* car = FUN_inline_BodyCar(this);
	cLegoWheel** wheel = car->m_wheels;
	for (int i = 0; i < 4; i++, wheel++) {
		FUN_inline_BodyOf(*wheel)->VTable0x4c();
	}
	car->m_unk0x1f4 = 0;
}

// FUNCTION: LEGORACERS2 0x4449e0
void cLegoCar::VTable0x54(float p_value)
{
	*(int*) &m_unk0x1b0 = *(int*) &p_value;
	FUN_inline_BodyOf(this)->VTable0x4c();
}

// STUB: LEGORACERS2 0x444a00
void cLegoCarBody::FUN_00444a00(float p_a, int p_b)
{
	// 815 bytes
}

// FUNCTION: LEGORACERS2 0x444d30
int cLegoCarBody::VTable0x34(int p_a)
{
	int params = *(int*) ((char*) this + 0x164);
	cLegoCar* car = FUN_inline_BodyCar(this);
	sLegoCarContact* contact = (sLegoCarContact*) p_a;
	cObject* other = contact->m_a->m_owner;
	if (car == other) {
		other = contact->m_b->m_owner;
	}
	other->VTable0x3c((int) &g_unk0x577030, params);
	return 0;
}

// FUNCTION: LEGORACERS2 0x444d70
float cLegoCar::FUN_00444d70()
{
	float cutoff = m_unk0x1bc->m_unk0x110;
	float v = (1.0f - cutoff) * *m_unk0x1d4 + m_unk0x21c * 0.5f;
	if (v > 1.2f) {
		v = 1.2f;
	}
	return v;
}

// STUB: LEGORACERS2 0x444db0
void cLegoCar::FUN_00444db0()
{
	// 943 bytes
}

// FUNCTION: LEGORACERS2 0x445160
void cLegoCar::FUN_00445160()
{
	m_voices[0]->VTable0x38();
	m_voices[1]->VTable0x38();
	m_voices[2]->VTable0x38();
	m_voices[3]->VTable0x38();
	m_voices[5]->VTable0x38();
	m_unk0x264 = 0;
}

// FUNCTION: LEGORACERS2 0x4451b0
cCarShellManager::cCarShellManager()
	: m_count(0), m_items(0), m_unk0x08(0), m_unk0x0c(0), m_unk0x10(0), m_unk0x14(0), m_unk0x30(0)
{
}

// FUNCTION: LEGORACERS2 0x4451e0
void cCarShellManager::FUN_004451e0()
{
	if (m_items || m_count || m_unk0x14 || m_unk0x0c) {
		FUN_004ab2a0("cCarShellManager Is Not Shutdown.");
	}
}

// FUNCTION: LEGORACERS2 0x445210
void cCarShellManager::FUN_00445210()
{
	if (!m_items && !m_count && !m_unk0x14 && !m_unk0x0c) {
		FUN_004ab2a0("cCarShellManager Is Not Initialised.");
	}
}

// FUNCTION: LEGORACERS2 0x445240
void cCarShellManager::FUN_00445240(cLegoShellBrick** p_bricks, int p_count)
{
	m_count = p_count + 1;
	m_items = (int*) operator new(m_count * 4);
	m_items[p_count] = m_unk0x10;
	for (int i = 0; i < p_count; i++) {
		cLegoShellBrick* brick = p_bricks[i];
		sMatrix33 m;
		m.FUN_004a4d30(brick->FUN_00440070());
		g_unk0x679e34->VTable0x10((cUnk0x4d7eb0*) *(int*) ((char*) brick + 0x60), brick->FUN_00440060(), (int) &m, 1);
		m_items[i] = *(int*) ((char*) p_bricks[i] + 0x60);
	}
}

// FUNCTION: LEGORACERS2 0x4452e0
void cCarShellManager::FUN_004452e0()
{
	delete m_items;
}

// FUNCTION: LEGORACERS2 0x4452f0
void cCarShellManager::FUN_004452f0(cLegoCar* p_car)
{
	FUN_004451e0();
	m_unk0x18 = FUN_inline_Vec3(-2.0f, 0.0f, -2.0f);
	m_unk0x24 = FUN_inline_Vec3(2.0f, 3.0f, 2.0f);
	m_unk0x08 = *(int*) ((char*) p_car + 0x60);
	m_unk0x0c = *(int*) (*(int*) ((char*) p_car->m_unk0x48 + 8) + 0x40);
	m_unk0x10 = FUN_004b9810(m_unk0x0c, 0);
	FUN_004b9830((cUnk0x4d7eb0*) m_unk0x10);
	cUnk0x43eb40* sub = p_car->m_unk0x298;
	FUN_00445240(*(cLegoShellBrick***) ((char*) sub + 0x64), *(int*) ((char*) sub + 0x60));
	FUN_004b98d0(&m_unk0x14, (int) m_items, m_count, (int) &m_unk0x18, (int) &m_unk0x24);
	FUN_00445560();
	g_unk0x679e34->FUN_004b9900((int*) m_unk0x08, (int) m_unk0x14);
	FUN_004b9830((cUnk0x4d7eb0*) m_unk0x08);
	FUN_004b9850(m_unk0x08);
}

// FUNCTION: LEGORACERS2 0x4453f0
void cCarShellManager::FUN_004453f0()
{
	FUN_00445210();
	FUN_004b9890(&m_unk0x14);
	FUN_004452e0();
	FUN_004b9870(&m_unk0x10);
	g_unk0x679e34->FUN_004b9900((int*) m_unk0x08, m_unk0x0c);
	m_unk0x14 = 0;
	m_items = 0;
	m_count = 0;
	m_unk0x08 = 0;
	m_unk0x0c = 0;
	m_unk0x10 = 0;
}

// FUNCTION: LEGORACERS2 0x445450
void cCarShellManager::FUN_00445450(int p_index)
{
	if (p_index < 0 || p_index > m_count + 1) {
		FUN_004ab2a0("Bad Brick Index.");
	}
	m_items[p_index] = 0;
	FUN_004b98d0(&m_unk0x14, (int) m_items, m_count, (int) &m_unk0x18, (int) &m_unk0x24);
	FUN_00445560();
}

// FUNCTION: LEGORACERS2 0x4454b0
void cCarShellManager::FUN_004454b0(int p_index, cLegoShellBrick* p_brick)
{
	if (p_index < 0 || p_index > m_count + 1) {
		FUN_004ab2a0("Bad Brick Index.");
	}
	m_items[p_index] = *(int*) ((char*) p_brick + 0x60);
	sMatrix33 m;
	m.FUN_004a4d30(p_brick->FUN_00440070());
	g_unk0x679e34->VTable0x10((cUnk0x4d7eb0*) m_items[p_index], p_brick->FUN_00440060(), (int) &m, 1);
	FUN_004b98d0(&m_unk0x14, (int) m_items, m_count, (int) &m_unk0x18, (int) &m_unk0x24);
	FUN_00445560();
	FUN_004b9830((cUnk0x4d7eb0*) m_unk0x08);
	FUN_004b9850(m_unk0x08);
}

// FUNCTION: LEGORACERS2 0x445560
void cCarShellManager::FUN_00445560()
{
	float* box = *(float**) ((char*) m_unk0x14 + 0x10);
	sVec3 ext = *(sVec3*) (box + 12);
	sVec3 lo = *(sVec3*) box;
	lo -= ext;
	sVec3 hi = *(sVec3*) box;
	hi += ext;
	float a = lo.FUN_inline_LengthSq();
	float b = hi.FUN_inline_LengthSq();
	if (a > b) {
		b = a;
	}
	m_unk0x30 = (float) sqrt(b);
}

// STUB: LEGORACERS2 0x445640
unsigned int cLegoCar::FUN_00445640(float p_a)
{
	return 0; // 843 bytes
}

// STUB: LEGORACERS2 0x445990
void cLegoCarBody::FUN_00445990(int p_a)
{
	// 228 bytes: contact response (impulse along the contact normal, impact info for the other body)
}

// FUNCTION: LEGORACERS2 0x445a80
void cLegoCar::FUN_00445a80(int p_a, cUnk0x48* p_model)
{
	int count;
	char* base = *(char**) ((char*) p_model + 8);
	char tracks[] = "TRACKS";
	count = *(int*) (base + 0x20);
	for (int i = 0; i < count; i++) {
		char* group = *(char**) (base + 0xc) + i * 0x14;
		int n = *(int*) (group + 8);
		char* entry = *(char**) (group + 0x10);
		for (; n > 0; n--, entry += 0x3c) {
			sUnk0x4c06d0* material = g_renderer->FUN_004c06d0(*(short*) (entry + 4));
			if (material && !strcmp((char*) material + 0x4c, tracks)) {
				if (p_a == 1) {
					g_unk0x5543f8.FUN_0045edf0((int) p_model, this ? (cMobileBody*) this : 0, *(short*) (entry + 0x20));
				}
				else {
					g_unk0x5543f8.FUN_0045ee30((int) p_model);
				}
				return;
			}
		}
	}
}
