#include "pickupmanager.h"
#include "unk447190.h"

#include "maths.h"

#include <string.h>

// Unit 0x447190 - 0x4483b0. 0x447190 / 0x4471a0 are the maths.h initialiser; the following
// 5-byte-thunk + initialiser pairs (0x4471b0 ... 0x4472a0) are dynamic initialisers of the globals
// below. The next unit's initialiser pair starts at 0x4483b0.

// GLOBAL: LEGORACERS2 0x56eb68
static sName24 g_unk0x56eb68("noname");

// GLOBAL: LEGORACERS2 0x542c54
static const float k_unk0x542c54 = 0.5f;

// GLOBAL: LEGORACERS2 0x5317ec
static const float k_unk0x5317ec = 0.25f;

// GLOBAL: LEGORACERS2 0x5317f0
static const float k_unk0x5317f0 = 0.8f;

// GLOBAL: LEGORACERS2 0x5317f4
static const float k_unk0x5317f4 = 0.25f;

// GLOBAL: LEGORACERS2 0x531808
static const float k_unk0x531808 = 0.5f;

// GLOBAL: LEGORACERS2 0x531800
static const float k_unk0x531800 = 0.2f;

// GLOBAL: LEGORACERS2 0x56eb58
static float g_unk0x56eb58 = 1.0f / k_unk0x542c54;

// GLOBAL: LEGORACERS2 0x56eb60
static float g_unk0x56eb60 = 1.0f / k_unk0x5317ec;

// GLOBAL: LEGORACERS2 0x56eb5c
static float g_unk0x56eb5c = k_unk0x5317f0 * 3.0f - k_unk0x5317f0;

// GLOBAL: LEGORACERS2 0x56eb54
static float g_unk0x56eb54 = 1.0f / k_unk0x5317f4;

// GLOBAL: LEGORACERS2 0x56eb50
static float g_unk0x56eb50 = 1.0f / k_unk0x531808;

// FUNCTION: LEGORACERS2 0x4472c0
cUnk0x53180c::cUnk0x53180c(sObjectDesc* p_desc)
	: cAIObject(p_desc), m_unk0x1fc(0), m_unk0x200(0), m_unk0x204(0)
{
}

// FUNCTION: LEGORACERS2 0x4472f0
int cUnk0x53180c::VTable0x50()
{
	return 0x208;
}

// FUNCTION: LEGORACERS2 0x447300
void cUnk0x53180c::FUN_004a2f10()
{
	if (!(m_flags & 0x800000)) {
		sMiniFigDesc desc((int) this, 1, 0, 0, 0, g_unk0x56eb68);
		m_unk0x1f4 = (cUnk0x1f4Obj*) new cMiniFig(&desc);
		char name[24];
		strcpy(name, m_name.m_name);
		strcat(name, " Car");
		sVec3 pos;
		pos.m_x = 0.0f;
		pos.m_y = 0.0f;
		pos.m_z = 7.0f;
		cObject* car = FUN_00443360((sLegoCarParams*) this, name, &pos);
		m_unk0x1f8 = (cUnk0x1f8Obj*) car;
		m_unk0x1e8 = car;
	}
	m_unk0x1f4->FUN_004a2f10();
	m_unk0x1f4->m_flags |= 0x400000;
	m_unk0x1f8->FUN_004a2f10();
	m_unk0x1f8->m_flags |= 0x400000;
	m_unk0x1f8->m_flags = (m_unk0x1f8->m_flags & 0xffe07fff) | 0x6000;
	*(int*) ((char*) m_unk0x1f8 + 0x264) = 0;
	m_unk0x1e8 = m_unk0x1f8;
	m_unk0x1fc = 0;
	m_unk0x200 = 0;
	if (m_unk0x64 == 1 || m_unk0x64 == 5 || m_unk0x64 == 6) {
		m_unk0x90 = sName24("cCarAIObject");
	} else if (m_unk0x64 == 3) {
		m_unk0x90 = sName24("cBonusAIObject");
	}
	cAIObject::FUN_004a2f10();
	VTable0x70();
}


// FUNCTION: LEGORACERS2 0x4474d0
void cUnk0x53180c::FUN_004a2fe0()
{
	cAIObject::FUN_004a2fe0();
	if (m_unk0x204) {
		m_unk0x204->FUN_inline_Sub()->FUN_004bed30(0);
		delete m_unk0x204;
		m_unk0x204 = 0;
	}
	m_unk0x1f8->FUN_004a2fe0();
	m_unk0x1f4->FUN_004a2fe0();
	delete m_unk0x1f8;
	delete m_unk0x1f4;
}

// STUB: LEGORACERS2 0x447540
int cUnk0x53180c::VTable0x18(float p_time)
{
	return 1;
}

// FUNCTION: LEGORACERS2 0x447920
void cUnk0x53180c::VTable0x70()
{
	FUN_00447990();
}

// FUNCTION: LEGORACERS2 0x447930
void cUnk0x53180c::FUN_00447930()
{
	m_unk0x1f8->FUN_00444370();
	m_unk0x1f4->FUN_0044f6e0(2);
	m_unk0xdc = 2;
	FUN_004496d0((cGeneralMobile*) m_unk0x1e8, (cGeneralMobile*) m_unk0x1f4->m_unk0x64);
	if (m_unk0xa8) {
		((sUnk0xa8*) m_unk0xa8)->m_unk0x180 = m_unk0x1f4;
	}
}

// FUNCTION: LEGORACERS2 0x447990
void cUnk0x53180c::FUN_00447990()
{
	m_unk0x1f8->FUN_00444580(1.0f);
	m_unk0x1f8->FUN_00444440();
	m_unk0x1f4->FUN_0044f6e0(1);
	FUN_004496d0((cGeneralMobile*) m_unk0x1e8, (cGeneralMobile*) m_unk0x1f8);
	m_unk0xdc = 1;
	if (m_unk0xa8) {
		((sUnk0xa8*) m_unk0xa8)->m_unk0x180 = m_unk0x1f8;
	}
}

// FUNCTION: LEGORACERS2 0x447a00
void cUnk0x53180c::FUN_00447a00()
{
	m_unk0x1f4->FUN_0044f6e0(6);
	m_unk0xdc = 4;
	FUN_004496d0((cGeneralMobile*) m_unk0x1e8, (cGeneralMobile*) m_unk0x1f4->m_unk0x64);
}

// FUNCTION: LEGORACERS2 0x447a40
void cUnk0x53180c::VTable0x5c(sVec3* p_a, int p_b)
{
	m_unk0x1f8->FUN_inline_Body()->VTable0x20(p_a);
	m_unk0x1f4->FUN_0044f7c0(p_a);
	if (p_b) {
		sVec3* dst = &m_unk0x14c;
		sVec3* pos = m_unk0x1f8->FUN_inline_Body()->VTable0x14();
		*dst = *pos;
		dst->m_x = m_unk0x130.m_x + dst->m_x;
		dst->m_y = m_unk0x130.m_y + dst->m_y;
		dst->m_z = m_unk0x130.m_z + dst->m_z;
	}
}

// FUNCTION: LEGORACERS2 0x447ac0
void cUnk0x53180c::VTable0x60(sQuat* p_a, int p_b)
{
	m_unk0x1f8->FUN_inline_Body()->VTable0x24(p_a);
	if (p_b) {
		sQuat* dst = &m_unk0x158;
		sQuat* rot = m_unk0x1f8->FUN_inline_Body()->VTable0x1c();
		*dst = *rot;
		dst->FUN_004a5500(m_unk0x13c);
	}
}

// FUNCTION: LEGORACERS2 0x447b20
void cUnk0x53180c::VTable0x74(int p_a)
{
	unsigned int flags = m_unk0x1f8->m_unk0x1ac;
	if (p_a) {
		flags |= 2;
	} else {
		flags &= ~2;
	}
	m_unk0x1f8->m_unk0x1ac = flags;
	if (p_a) {
		m_unk0x1f8->m_unk0x1ac |= 4;
	} else {
		m_unk0x1f8->m_unk0x1ac &= ~4;
	}
}

// FUNCTION: LEGORACERS2 0x447b70
void cUnk0x53180c::VTable0x78()
{
	m_unk0x1f8->VTable0x54(g_unk0x5790d0 * 4.0f);
}

// FUNCTION: LEGORACERS2 0x447b90
void cUnk0x53180c::VTable0x64()
{
	if (m_unk0xdc != 1) {
		FUN_00447990();
	}
	m_unk0x1f8->FUN_004445a0();
}

// FUNCTION: LEGORACERS2 0x447bb0
void cUnk0x53180c::VTable0x6c(float p_a)
{
	cUnk0x1f8Obj* car = m_unk0x1f8;
	car->m_unk0x1f4 = p_a + car->m_unk0x1f4;
	if (car->m_unk0x1f4 > 1.0f) {
		car->m_unk0x1f4 = 1.0f;
	}
	m_unk0x1f8->FUN_00443790(p_a);
	FUN_00447c50(5.0f * p_a);
}

// FUNCTION: LEGORACERS2 0x447c10
void cUnk0x53180c::VTable0x68(float p_a)
{
	m_unk0x1f8->FUN_004445e0(p_a);
	if (m_unk0x1a4 == 0.0f) {
		m_unk0x1a4 = 3.0f;
	}
}

// FUNCTION: LEGORACERS2 0x447c50
void cUnk0x53180c::FUN_00447c50(float p_a)
{
	m_unk0x1fc = p_a;
}

// FUNCTION: LEGORACERS2 0x447c60
void cUnk0x53180c::FUN_00447c60(float p_a)
{
	m_unk0x1fc = p_a + m_unk0x1fc;
}

// FUNCTION: LEGORACERS2 0x447c80
void cUnk0x53180c::FUN_00447c80(float p_a)
{
	cUnk0x1f8Obj* car = m_unk0x1f8;
	sVec3 v = car->m_unk0x208;
	v.FUN_004a4e00(*car->FUN_inline_Body()->VTable0x18());
	m_unk0x130 = v;
	if (m_unk0x200 != 0.0f || m_unk0x1fc != 0.0f) {
		float f = g_unk0x56eb50 * p_a;
		if (m_unk0x1fc > 0.0f) {
			p_a = m_unk0x1fc - p_a;
			m_unk0x1fc = p_a;
			if (p_a < 0.0f) {
				m_unk0x1fc = 0.0f;
			}
			f = f + m_unk0x200;
			m_unk0x200 = f;
			if (f > 1.0f) {
				m_unk0x200 = 1.0f;
			}
		} else {
			f = m_unk0x200 - f;
			m_unk0x200 = f;
			if (f < 0.0f) {
				m_unk0x13c = FUN_inline_Quat(0.0f, 0.0f, 0.0f, 1.0f);
				m_unk0x200 = 0.0f;
			}
		}
		sQuat* q = &m_unk0x13c;
		*q = FUN_inline_Quat(-(k_unk0x531800 * m_unk0x200), 0.0f, 0.0f, 0.9f);
		q->FUN_004a5310();
		m_unk0x1f8->FUN_00443930(&m_unk0x130, q);
	}
}

// STUB: LEGORACERS2 0x447e50
void cUnk0x53180c::VTable0x80(int p_a, float p_b, int* p_c) {}

// FUNCTION: LEGORACERS2 0x448330
void cUnk0x53180c::FUN_00448330()
{
	sUnk0x490130* o = (sUnk0x490130*) g_unk0x5544a4->FUN_00490130((cObject*) this);
	if (!o) {
		m_unk0x1a0 = 0.0f;
		return;
	}
	switch (o->m_unk0x180) {
	case 6:
		m_unk0x1a0 = 7.0f;
		return;
	case 2:
		m_unk0x1a0 = 5.0f;
		return;
	case 5:
		m_unk0x1a0 = 1.0f;
		return;
	default:
		m_unk0x1a0 = 3.0f;
		return;
	case 7:
		m_unk0x1a0 = 0.0f;
		return;
	}
}
