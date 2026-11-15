#include "pickupmanager.h"
#include "unk447190.h"

#include "maths.h"

#include <string.h>
#include "mobilebody.h"
#include "terrain2.h"
#include "terrain.h"
#include "aicommon.h"
#include "eventnames.h"

// Unit 0x447190 - 0x4483b0. 0x447190 / 0x4471a0 are the maths.h initialiser; the following
// 5-byte-thunk + initialiser pairs (0x4471b0 ... 0x4472a0) are dynamic initialisers of the globals
// below. The next unit's initialiser pair starts at 0x4483b0.

// GLOBAL: LEGORACERS2 0x56eb68
static sName24 g_unk0x56eb68 = sName24("noname");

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

// GLOBAL: LEGORACERS2 0x531804
static const float k_unk0x531804 = 5.0f;

// GLOBAL: LEGORACERS2 0x531800
static const float k_unk0x531800 = 0.2f;

// shared pool constant at 0x5317f8 (not annotated)
static const float k_unk0x5317f8 = 8.0f;

// shared pool constant at 0x5317fc (not annotated)
static const float k_unk0x5317fc = 20.0f;

// shared pool constant at 0x531890 (not annotated)
static const float k_unk0x531890 = 0.029297162f;

// shared pool constant at 0x531894 (not annotated)
static const float k_unk0x531894 = 20.0f;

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
		sName24 name("cCarAIObject");
		m_unk0x90 = name;
	} else if (m_unk0x64 == 3) {
		sName24 name("cBonusAIObject");
		m_unk0x90 = name;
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

// FUNCTION: LEGORACERS2 0x447540
int cUnk0x53180c::VTable0x18(float p_time)
{
	int lit = 0;
	sVec3 dir;
	cAIObject::VTable0x18(p_time);
	FUN_00447c80(p_time);
	cUnk0x1f8Obj* mover;
	if (m_unk0xdc == 2) {
		mover = (cUnk0x1f8Obj*) m_unk0x1f4->m_unk0x64;
		sVec3* dst = &m_unk0x14c;
		sVec3* pos = mover->FUN_inline_Body()->VTable0x14();
		*dst = *pos;
		dst->m_x = m_unk0x130.m_x + dst->m_x;
		dst->m_y = m_unk0x130.m_y + dst->m_y;
		dst->m_z = m_unk0x130.m_z + dst->m_z;
		mover = (cUnk0x1f8Obj*) m_unk0x1f4->m_unk0x64;
	} else {
		sVec3* dst = &m_unk0x14c;
		sVec3* pos = m_unk0x1f8->FUN_inline_Body()->VTable0x14();
		*dst = *pos;
		dst->m_x = m_unk0x130.m_x + dst->m_x;
		dst->m_y = m_unk0x130.m_y + dst->m_y;
		dst->m_z = m_unk0x130.m_z + dst->m_z;
		mover = m_unk0x1f8;
	}
	sQuat* dstRot = &m_unk0x158;
	sQuat* rot = mover->FUN_inline_Body()->VTable0x1c();
	*dstRot = *rot;
	dstRot->FUN_004a5500(m_unk0x13c);
	if (FUN_inline_At<int>(m_unk0x1f8, 0x298) != 0) {
		if (m_unk0xdc != 4 && m_unk0x88) {
			cAIDriver* driver = (cAIDriver*) m_unk0x88->FUN_004b61f0(m_unk0x1e8);
			cAIWorld* world = g_unk0x5544b8;
			if (world) {
				sVec3* pos = ((cUnk0x1f8Obj*) m_unk0x1e8)->FUN_inline_Body()->VTable0x14();
				if (world->FUN_004b55c0(pos)) {
					driver->VTable0x60();
				}
			}
			cTerrain2* terrain = (cTerrain2*) g_unk0x53e3c0->m_unk0x48;
			if (terrain) {
				int xMin;
				int zMin;
				int xMax;
				int zMax;
				sVec3* pos = ((cUnk0x1f8Obj*) m_unk0x1e8)->FUN_inline_Body()->VTable0x14();
				if (!terrain->FUN_004c4d30(pos, 6.0f, &xMin, &zMin, &xMax, &zMax)) {
					driver->VTable0x60();
				}
			}
		}
		int state = m_unk0xdc;
		if (state == 2) {
			if (FUN_inline_At<float>(m_unk0x1f8, 0x2bc) / FUN_inline_At<float>(m_unk0x1f8, 0x2b0) != 0.0f) {
				FUN_00447990();
			}
			if (FUN_0044a4f0(0)->m_flags & 0x10) {
				m_unk0x198 = 1.0f;
			}
		} else if (state < 4 || state > 5) {
			p_time = FUN_inline_At<float>(m_unk0x1f8, 0x230);
			if (p_time != 0.0f) {
				m_unk0x1f4->FUN_inline_Fig()->FUN_0044fe60(&dir);
				FUN_inline_At<float>(m_unk0x1f8, 0x230) = 0.0f;
				m_unk0x1f8->FUN_inline_Car()->FUN_004447f0(p_time);
				m_unk0x1f8->FUN_inline_Car()->m_unk0x1bc->FUN_0044afb0(0.0f);
				FUN_0044a160(0.2f);
			}
			if (FUN_0044a520(0)->m_unk0x04 & 8) {
				FUN_inline_AIEvents()->VTable0x3c(&g_playerFiresWeapon, this);
				FUN_00448330();
			}
			if (FUN_0044a4f0(0)->m_flags & 0x10) {
				m_unk0x198 = 1.0f;
			}
			if (FUN_inline_At<float>(m_unk0x1f8, 0x2bc) / FUN_inline_At<float>(m_unk0x1f8, 0x2b0) == 0.0f) {
				FUN_00447930();
			}
			lit = 1;
		}
		if (m_unk0x204) {
			cSpotLight* light = (cSpotLight*) m_unk0x204;
			sMatrix33 m;
			m.FUN_004a4d30(VTable0x58());
			sVec3 aim;
			aim.m_x = 0.0f;
			aim.m_y = -0.39f;
			aim.m_z = 0.91f;
			sVec3 pos;
			pos.m_x = 0.0f;
			pos.m_y = 0.0f;
			pos.m_z = 3.0f;
			aim.FUN_004a4e00(m);
			light->SetDirection(&aim);
			pos.FUN_004a4e00(m);
			sVec3* base = VTable0x54();
			pos.m_x = pos.m_x + base->m_x;
			pos.m_y = pos.m_y + base->m_y;
			pos.m_z = pos.m_z + base->m_z;
			light->m_position = pos;
			light->FUN_004befe0();
			light->FUN_004bed30(lit);
		}
	}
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
	FUN_00447c50(k_unk0x531804 * p_a);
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

// The sound object at +0x1f0 (only slot 0x40 is used here; the name is a guess).
class cAIEngineSound {
public:
	virtual void VTable0x00();
	virtual void VTable0x04();
	virtual void VTable0x08();
	virtual void VTable0x0c();
	virtual void VTable0x10();
	virtual void VTable0x14();
	virtual void VTable0x18();
	virtual void VTable0x1c();
	virtual void VTable0x20();
	virtual void VTable0x24();
	virtual void VTable0x28();
	virtual void VTable0x2c();
	virtual void VTable0x30();
	virtual void VTable0x34();
	virtual void VTable0x38();
	virtual void VTable0x3c();
	virtual void VTable0x40(float p_a, float p_b, float p_c);
};

// Applies an impulse to the car (p_a is the kind of event; p_c is its data: for kind 1 the first int
// is a mode, the floats from +4 are a scale and a direction). The momentum is velocity * mass.
// FUNCTION: LEGORACERS2 0x447e50
void cUnk0x53180c::VTable0x80(int p_a, float p_b, int* p_c)
{
	if (m_unk0x19c <= 0.0f) {
		switch (p_a) {
		case 1: {
			cUnk0x1f8Obj* car = m_unk0x1f8;
			if (m_unk0x1e8 == car) {
				cMobileBody* body = (cMobileBody*) ((char*) car + 0x58);
				float* data = (float*) p_c;
				if (p_c[0] == 1) {
					float x = FUN_inline_At<float>(car, 0x118) * 0.5f;
					float y = FUN_inline_At<float>(car, 0x11c) * 0.5f + k_unk0x531894;
					float z = FUN_inline_At<float>(car, 0x120) * 0.5f;
					body->m_unk0xa8.m_x = x;
					body->m_unk0xa8.m_y = y;
					body->m_unk0xa8.m_z = z;
					float mass = body->m_unk0x120;
					body->m_unk0xa8.m_x = mass * body->m_unk0xa8.m_x;
					body->m_unk0xa8.m_y = mass * body->m_unk0xa8.m_y;
					body->m_unk0xa8.m_z = mass * body->m_unk0xa8.m_z;
					body->FUN_004a64c0();
					m_unk0x19c = m_unk0x19c + 2.0f;
					m_unk0xd8 |= 2;
					return;
				}
				float scale = data[1];
				float x = FUN_inline_At<float>(car, 0x118) + data[2] * scale;
				float y = FUN_inline_At<float>(car, 0x11c) + data[3] * scale;
				float z = FUN_inline_At<float>(car, 0x120) + scale * data[4];
				body->m_unk0xa8.m_x = x;
				body->m_unk0xa8.m_y = y;
				body->m_unk0xa8.m_z = z;
				float mass = body->m_unk0x120;
				body->m_unk0xa8.m_x = mass * body->m_unk0xa8.m_x;
				body->m_unk0xa8.m_y = mass * body->m_unk0xa8.m_y;
				body->m_unk0xa8.m_z = mass * body->m_unk0xa8.m_z;
				body->FUN_004a64c0();
				return;
			}
			break;
		}
		default:
			if (m_unk0x1e8 == m_unk0x1f8) {
				m_unk0x1f8->FUN_inline_Car()->FUN_004447f0(1.0f);
			}
			break;
		case 3:
		case 4:
		case 6:
			if (m_unk0x1f0) {
				((cAIEngineSound*) m_unk0x1f0)->VTable0x40(80.0f, 1.0f, 1.0f);
			}
			if (m_unk0x1e8 == m_unk0x1f8) {
				cUnk0x1f8Obj* car = m_unk0x1f8;
				p_b = p_b * k_unk0x531890;
				sVec3 vel = FUN_inline_At<sVec3>(car, 0x118);
				car->FUN_inline_Car()->FUN_004447f0(p_b);
				m_unk0x1f8->FUN_inline_Car()->m_unk0x1bc->FUN_0044afb0(0.0f);
				vel.m_x = vel.m_x * 0.5f;
				cMobileBody* body = (cMobileBody*) ((char*) m_unk0x1f8 + 0x58);
				vel.m_y = (p_b + p_b) + vel.m_y;
				vel.m_z = vel.m_z * 0.5f;
				m_unk0x19c = m_unk0x19c + 2.0f;
				body->m_unk0xa8 = vel;
				float mass = body->m_unk0x120;
				body->m_unk0xa8.m_x = mass * body->m_unk0xa8.m_x;
				body->m_unk0xa8.m_y = mass * body->m_unk0xa8.m_y;
				body->m_unk0xa8.m_z = mass * body->m_unk0xa8.m_z;
				body->FUN_004a64c0();
				return;
			}
			break;
		case 5:
			if (m_unk0x1e8 == m_unk0x1f8) {
				cUnk0x1f8Obj* car = m_unk0x1f8;
				sVec3 vel = FUN_inline_At<sVec3>(car, 0x118);
				car->FUN_inline_Car()->FUN_004447f0(k_unk0x5317f8);
				m_unk0x1f8->FUN_inline_Car()->m_unk0x1bc->FUN_0044afb0(0.0f);
				vel.m_x = vel.m_x * 0.5f;
				cMobileBody* body = (cMobileBody*) ((char*) m_unk0x1f8 + 0x58);
				vel.m_z = vel.m_z * 0.5f;
				vel.m_y = vel.m_y + k_unk0x5317fc;
				body->m_unk0xa8 = vel;
				float mass = body->m_unk0x120;
				body->m_unk0xa8.m_x = mass * body->m_unk0xa8.m_x;
				body->m_unk0xa8.m_y = mass * body->m_unk0xa8.m_y;
				body->m_unk0xa8.m_z = mass * body->m_unk0xa8.m_z;
				body->FUN_004a64c0();
				m_unk0x19c = m_unk0x19c + 2.0f;
				m_unk0xd8 |= 2;
				return;
			}
			break;
		case 9:
			if (m_unk0x1e8 == m_unk0x1f8) {
				cUnk0x1f8Obj* car = m_unk0x1f8;
				p_b = p_b * k_unk0x531890;
				sVec3 vel = FUN_inline_At<sVec3>(car, 0x118);
				car->FUN_inline_Car()->FUN_004447f0(p_b * 0.1f);
				m_unk0x1f8->FUN_inline_Car()->m_unk0x1bc->FUN_0044afb0(0.0f);
				vel.m_x = vel.m_x * 0.5f;
				cMobileBody* body = (cMobileBody*) ((char*) m_unk0x1f8 + 0x58);
				vel.m_y = (p_b + p_b) + vel.m_y;
				vel.m_z = vel.m_z * 0.5f;
				m_unk0x19c = m_unk0x19c + 2.0f;
				body->m_unk0xa8 = vel;
				float mass = body->m_unk0x120;
				body->m_unk0xa8.m_x = mass * body->m_unk0xa8.m_x;
				body->m_unk0xa8.m_y = mass * body->m_unk0xa8.m_y;
				body->m_unk0xa8.m_z = mass * body->m_unk0xa8.m_z;
				body->FUN_004a64c0();
				return;
			}
			break;
		}
	}
}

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
