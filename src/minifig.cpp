#include "minifig.h"

#include "gamestatics.h"
#include "maths.h"

#include <math.h>

// Static initialisers: 0x44e330 (2 pi, maths.h), 0x44e350 / 0x44e370 / 0x44e3a0 (gamestatics.h),
// 0x44e3d0 and 0x44e400 below, 0x44e4c0 / 0x44e6b0 / 0x44e850 / 0x44ea40 (model description
// statics, not reproduced), 0x4515c0 (the default cUnk0x54 at 0x56f638).

// GLOBAL: LEGORACERS2 0x531b1c
const float g_unk0x531b1c = 2.237f; // metres per second to miles per hour

// GLOBAL: LEGORACERS2 0x531b20
const float g_unk0x531b20 = 3.6f;

// GLOBAL: LEGORACERS2 0x531b28
const float g_unk0x531b28 = 0.8f;

// GLOBAL: LEGORACERS2 0x531b2c
const float g_unk0x531b2c = 0.25f;

// GLOBAL: LEGORACERS2 0x56f210
float g_unk0x56f210 = g_unk0x531b28 * 3.0f - g_unk0x531b28;

// GLOBAL: LEGORACERS2 0x56ef00
float g_unk0x56ef00 = 1.0f / g_unk0x531b2c;

inline void FUN_inline_InitHead(sMiniFigDesc* p_desc, const sName24& p_name, const sName24& p_parent)
{
	p_desc->m_flags = 2;
	p_desc->m_name = FUN_inline_NameData(p_name);
	p_desc->m_parentName = FUN_inline_NameData(p_parent);
}

// FUNCTION: LEGORACERS2 0x44e420
sMiniFigDesc::sMiniFigDesc(int p_a, int p_b, int p_c, int p_d, int p_e, const sName24& p_name)
{
	FUN_inline_InitHead(this, sName24("NoName"), sName24(g_unk0x553888));
	m_unk0x34 = p_a;
	m_unk0x38 = p_b;
	m_unk0x3c = p_c;
	m_unk0x40 = 0;
	m_unk0x44 = p_d;
	m_unk0x48 = p_e;
	m_unk0x4c = FUN_inline_NameData(p_name);
}

// FUNCTION: LEGORACERS2 0x44f0d0
void cMiniFig::FUN_004a2fe0()
{
	if (m_unk0x6c) {
		m_unk0x68->m_unk0x48->m_unk0x08 = m_unk0x6c;
	}

	m_unk0x68->FUN_004a2fe0();
	FUN_004513f0();
	m_unk0x64->m_unk0x48->FUN_004aa260(0, 0, 1);
	m_unk0x64->FUN_004a2fe0();
	cObject::FUN_004a2fe0();
	FUN_00451210();
	if (m_unk0x80 <= 0 || m_unk0x80 > 2) {
		g_renderer->FUN_004c0ee0(m_unk0xe0, 1);
		g_renderer->FUN_004c0ee0(m_unk0xdc, 1);
	}

	g_renderer->FUN_004c0ee0(m_unk0xd8, 1);
	cUnk0x554494* db = g_unk0x554494;
	if (db) {
		if (m_unk0x5c) {
			int index = m_unk0x5c->m_unk0x58;
			if (m_unk0x80 == 0) {
				db->FUN_0044e190(g_unk0x53e3c0->m_entries[index].m_unk0x14, 0, 0);
				db->FUN_0044dfe0(g_unk0x53e3c0->m_entries[index].m_unk0x1c, 0);
			}

			db->FUN_0044e060(g_unk0x53e3c0->m_entries[index].m_unk0x18, m_unk0x80, 0);
		}
		else {
			if (m_unk0x80 == 0) {
				db->FUN_0044e190(m_unk0x74, 0, 0);
				db->FUN_0044dfe0(m_unk0x7c, 0);
			}

			db->FUN_0044e060(m_unk0x78, m_unk0x80, 0);
		}
	}

	if (m_unk0x68) {
		delete m_unk0x68;
	}

	if (m_unk0x64) {
		delete m_unk0x64;
	}
}

// FUNCTION: LEGORACERS2 0x44f250
int cMiniFig::VTable0x18(float p_time)
{
	float speed = 0.0f;
	int a = 0;
	int c = 1;
	int b = c;
	if (m_unk0x5c) {
		if (g_unk0x572f94 == 0) {
			speed = m_unk0x5c->m_unk0x70;
		}

		int mode = m_unk0x5c->m_unk0xdc;
		a = m_unk0x5c->m_unk0x84;
		b = m_unk0x5c->m_unk0x80;
		if (mode == 1) {
			c = 0;
		}
	}

	m_unk0x64->m_unk0x48->m_unk0x08->m_shadow->m_unk0x10 = c;
	m_unk0x68->m_unk0x180 = speed;
	m_unk0x64->m_unk0x180 = speed;
	m_unk0x68->m_unk0x48->m_unk0xa8 = (short) m_unk0x188;
	m_unk0x68->m_unk0x48->FUN_0043ff70();
	m_unk0x68->m_unk0x48->FUN_004aa2a0(&m_unk0x180);
	m_unk0x68->m_unk0x48->m_flags |= 0x20;
	cUnk0x48* instance = m_unk0x64->m_unk0x48;
	int id = (short) m_unk0x188;
	instance->m_unk0xa8 = id;
	if (id == -1 && instance->m_unk0xac.m_unk0x00 == -1) {
		instance->m_flags &= ~0x10;
	}
	else {
		instance->m_flags |= 0x10;
	}

	m_unk0x64->m_unk0x48->FUN_004aa2a0(&m_unk0x180);
	m_unk0x64->m_unk0x48->m_flags |= 0x20;
	FUN_00451440();
	if (b != 0) {
		m_unk0x68->m_unk0x184 = 1;
		m_unk0x64->m_unk0x184 = 1;
	}
	else {
		m_unk0x68->m_unk0x188 = a;
		m_unk0x68->m_unk0x184 = 0;
		m_unk0x64->m_unk0x188 = a;
		m_unk0x64->m_unk0x184 = 0;
	}

	switch (m_state) {
	case 1:
		FUN_0044fac0(p_time);
		return 1;
	case 2:
		FUN_00450070(p_time);
		return 1;
	case 3:
		FUN_004504a0(p_time);
		return 1;
	case 4:
		FUN_00450720(p_time);
		return 1;
	case 5:
		FUN_00450d10(p_time);
		return 1;
	case 6:
	default:
		((cSoundManager*) this)->FUN_004ef550(*(int*) &p_time);
		return 1;
	}
}


// FUNCTION: LEGORACERS2 0x44f450
cMiniFig::cMiniFig(sMiniFigDesc* p_desc)
	: cObject(10, (sObjectDesc*) p_desc, 0), m_state(p_desc->m_unk0x38), m_unk0x5c((cMiniFigCar*) p_desc->m_unk0x34),
	  m_unk0x70(p_desc->m_unk0x3c), m_unk0x74(p_desc->m_unk0x40), m_unk0x78(p_desc->m_unk0x44),
	  m_unk0x7c(p_desc->m_unk0x48), m_unk0xa4(p_desc->m_unk0x4c)
{
}

// FUNCTION: LEGORACERS2 0x44f560
cMiniFig::~cMiniFig()
{
}

// FUNCTION: LEGORACERS2 0x44f570
void cMiniFig::FUN_0044f570(int p_a)
{
	cUnk0x554494* db = g_unk0x554494;
	if (!m_unk0x6c) {
		m_unk0x6c = m_unk0x68->m_unk0x48->m_unk0x08;
	}

	m_unk0x68->m_unk0x48->m_unk0x08->FUN_004a95b0(m_unk0xa0, m_unk0xdc);
	m_unk0x68->m_unk0x48->m_unk0x08 = (cModel*) db->FUN_0044da70(p_a);
	m_unk0xa0 = m_unk0xdc;
}

// FUNCTION: LEGORACERS2 0x44f5d0
void cMiniFig::FUN_0044f5d0(int p_a, int p_b)
{
	cUnk0x554494* db = g_unk0x554494;
	int r = db->FUN_0044d8c0(p_a, p_b);
	cModel* model = m_unk0x64->m_unk0x48->m_unk0x08;
	model->FUN_004a95b0(m_unk0x98, r);
	m_unk0x98 = r;
}

// FUNCTION: LEGORACERS2 0x44f610
void cMiniFig::FUN_0044f610(int p_a)
{
	int r = g_unk0x554494->FUN_0044d920(p_a);
	m_unk0x64->m_unk0x48->m_unk0x08->FUN_004a95b0(m_unk0x9c, r);
	m_unk0x9c = r;
}

// FUNCTION: LEGORACERS2 0x44f650
void cMiniFig::FUN_0044f650(int p_a)
{
	cUnk0x554494* db = g_unk0x554494;
	int r = db->FUN_0044d940(m_unk0x90, p_a);
	cModel* model = m_unk0x68->m_unk0x48->m_unk0x08;
	model->FUN_004a95b0(m_unk0xa0, r);
	m_unk0xa0 = r;
}

// FUNCTION: LEGORACERS2 0x44f690
void cMiniFig::FUN_0044f690(int p_a)
{
	int r = g_unk0x554494->FUN_0044d940(p_a, 0);
	m_unk0x68->m_unk0x48->m_unk0x08->FUN_004a95b0(m_unk0xa0, r);
	m_unk0xa0 = r;
	m_unk0x90 = p_a;
}

// FUNCTION: LEGORACERS2 0x44f6e0
void cMiniFig::FUN_0044f6e0(int p_state)
{
	if (p_state == 5) {
		m_unk0x64->FUN_004c1e10(1);
		m_unk0x68->FUN_inline_Flags()->FUN_inline_Show();
	}
	else {
		m_unk0x64->FUN_004c1e10(0);
		m_unk0x68->FUN_inline_Flags()->FUN_inline_Hide();
	}

	cUnk0x54* body = m_unk0x64->FUN_inline_Body();
	body->m_unk0x0c.m_bit0 = 0;

	switch (p_state) {
	case 1:
		FUN_0044f960();
		return;
	case 2:
		FUN_00450500();
		return;
	case 3:
		FUN_0044fec0();
		return;
	case 4:
		FUN_004503e0();
		return;
	case 6:
		FUN_00450c30();
		return;
	case 5:
	default:
		FUN_00450c10();
		return;
	}
}

// FUNCTION: LEGORACERS2 0x44f7c0
void cMiniFig::FUN_0044f7c0(const sVec3* p_pos)
{
	sVec3 pos = *p_pos;
	if (m_state == 1) {
		FUN_0044f820(&pos);
		FUN_0044f920();
	}
	else {
		m_unk0x64->FUN_inline_Body()->VTable0x20(p_pos);
		FUN_0044f920();
	}
}

// FUNCTION: LEGORACERS2 0x44f820
void cMiniFig::FUN_0044f820(const sVec3* p_pos)
{
	sQuat rot = *m_unk0x5c->VTable0x58();
	sUnk0x53e3c0Entry* entry = &g_unk0x53e3c0->m_entries[m_unk0x5c->m_unk0x58];
	sVec3 pos = entry->m_unk0x00;
	pos.m_y += 0.2f;
	pos.m_z -= 0.1f;
	sMatrix33 matrix;
	matrix.FUN_004a4d30(&rot);
	pos.FUN_004a4e00(matrix);
	if (!p_pos) {
		p_pos = m_unk0x5c->VTable0x54();
	}

	pos.m_x += p_pos->m_x;
	pos.m_y += p_pos->m_y;
	pos.m_z += p_pos->m_z;
	m_unk0x64->FUN_inline_Body()->VTable0x20(&pos);
	m_unk0x64->FUN_inline_Body()->VTable0x24(&rot);
}

// FUNCTION: LEGORACERS2 0x44f920
void cMiniFig::FUN_0044f920()
{
	sVec3 pos;
	sQuat rot;
	m_unk0x64->FUN_004c2b60(&pos, &rot);
	m_unk0x68->FUN_inline_Body()->VTable0x20(&pos);
	m_unk0x68->FUN_inline_Body()->VTable0x24(&rot);
}

inline float FUN_inline_RandomFloat(cRandomFloat* p_random)
{
	p_random->m_seed = p_random->m_seed * p_random->m_mul + p_random->m_add;
	unsigned int bits = (p_random->m_seed & p_random->m_mask) | (unsigned int&) p_random->m_scale;
	return (float&) bits;
}

// FUNCTION: LEGORACERS2 0x44f960
void cMiniFig::FUN_0044f960()
{
	m_state = 1;
	m_unk0xec = 0;
	m_unk0xe4 = 0.0f;
	m_unk0xe8 = 0.0f;
	m_unk0x10c = 0.0f;
	m_unk0x108 = 0.0f;
	cUnk0x4c5560* anim = m_unk0x64->m_unk0x1e4;
	anim->m_unk0x84 = 1;
	m_unk0xf8 = anim->FUN_004c5560("CRASH_FRONT", 1);
	m_unk0xfc = anim->FUN_004c5560("CRASH_REAR", 1);
	m_unk0x100 = anim->FUN_004c5560("DRIVE_LEFT", 1);
	m_unk0x104 = anim->FUN_004c5560("DRIVE_RIGHT", 1);
	m_unk0x118 = anim->FUN_004c5560("RUN_LOOP", 1);
	m_unk0x110 = anim->FUN_004c5560("RUN_LEFTTURN_LOOP", 1);
	m_unk0x114 = anim->FUN_004c5560("RUN_RIGHTTURN_LOOP", 1);
	anim->FUN_004c55f0("DRIVE_CENTRE", 0);
	anim->FUN_004c5640(m_unk0x104, 1);
	anim->FUN_004c5640(m_unk0xf8, 2);
	anim->FUN_004c56a0(0, 1.0f, 1.0f, 0);
	anim->FUN_004c56a0(1, 1.0f, 0.0f, 0);
	anim->FUN_004c56a0(2, 1.0f, 0.0f, 0);
	anim->FUN_004c56a0(3, 1.0f, 0.0f, 0);
	m_unk0xf4 = 1;
	m_unk0xf0 = 1;
	m_unk0x64->m_unk0xf4 = m_unk0x5c->m_unk0x60;
	FUN_004b9830(m_unk0x64->m_unk0x60);
}

// FUNCTION: LEGORACERS2 0x44fe60
void cMiniFig::FUN_0044fe60(const sVec3* p_vec)
{
	sVec3 v = *p_vec;
	if (v.m_z > 0.0f) {
		m_unk0x108 = 0.2f;
		m_unk0x10c = 0.2f;
	}
	else {
		m_unk0x108 = -0.2f;
		m_unk0x10c = 0.2f;
	}
}

// FUNCTION: LEGORACERS2 0x44fec0
void cMiniFig::FUN_0044fec0()
{
	m_state = 3;
	cUnk0x4c5560* anim = m_unk0x64->m_unk0x1e4;
	anim->m_unk0x84 = 1;
	anim->FUN_004c55f0("IDLE_LOOP", 0);
	anim->FUN_004c56a0(0, 1.0f, 0.0f, 0);
	anim->FUN_004c56a0(1, 1.0f, 1.0f, 0);
	anim->FUN_004c5720(0.0f);
	sVec3 v;
	v.m_x = 0.0f;
	v.m_y = 0.0f;
	v.m_z = 0.0f;
	m_unk0x64->FUN_inline_Body()->VTable0x20(&v);
	FUN_0044f920();
	m_unk0x148 = 0;
	m_unk0x140 = 0;
	m_unk0x144 = 1;
	m_unk0x138 = 100.0f;
	m_unk0x16c = 0;
	FUN_00450300("IDLE_LOOP", 1.0f, 1);
	m_unk0x14c = 0;
	m_unk0x150 = 0;
	m_unk0x154 = 1.0f;
	m_unk0x164 = 0;
	m_unk0x168 = 1.3f;
	float a = FUN_inline_RandomFloat(&FUN_004b99b0()->m_float1);
	float b = FUN_inline_RandomFloat(&FUN_004b99b0()->m_float1);

	v.m_x = (b - 1.0f) * 0.5f - 0.25f;
	m_unk0x64->m_unk0x1cc = 1.0f;
	v.m_y = (a - 1.0f) * 0.3f - 0.25f;
	v.m_z = 1.0f;
	m_unk0x64->m_unk0x19c = v;
	FUN_004b9830(m_unk0x64->m_unk0x60);
}

// FUNCTION: LEGORACERS2 0x450300
void cMiniFig::FUN_00450300(const char* p_name, float p_a, int p_b)
{
	if (m_unk0x138 <= 0.25f) {
		m_unk0x140 = p_name;
		return;
	}

	cUnk0x4c5560* anim = m_unk0x64->m_unk0x1e4;
	anim->FUN_004c55f0(p_name, m_unk0x144);
	float on = 1.0f;
	if (m_unk0x144 != 1) {
		on = 0.0f;
	}

	anim->FUN_004c5720(on);
	m_unk0x138 = 0.0f;
	m_unk0x13c = anim->m_unk0x90[m_unk0x144]->m_unk0x04->m_unk0x144 / p_a - 0.25f;
	anim->FUN_004c56c0(m_unk0x144, p_a);
	m_unk0x144 = m_unk0x144 == 0;
	if (p_b != m_unk0x16c) {
		m_unk0x64->FUN_004c26e0(p_b);
		m_unk0x16c = p_b;
	}
}

// FUNCTION: LEGORACERS2 0x4503e0
void cMiniFig::FUN_004503e0()
{
	cUnk0x4c5560* anim = m_unk0x64->m_unk0x1e4;
	m_state = 4;
	anim->m_unk0x84 = 1;
	anim->FUN_004c55f0("DRIVE_CENTRE", 0);
	anim->FUN_004c56a0(0, 1.0f, 1.0f, 0);
	anim->FUN_004c56a0(1, 1.0f, 0.0f, 0);
	anim->FUN_004c56a0(2, 1.0f, 0.0f, 0);
	anim->FUN_004c56a0(3, 1.0f, 0.0f, 0);
	sVec3 pos;
	pos.m_x = 0.0f;
	pos.m_y = 0.0f;
	pos.m_z = 0.0f;
	m_unk0x64->FUN_inline_Body()->VTable0x20(&pos);
	FUN_0044f920();
	FUN_004b9830(m_unk0x64->m_unk0x60);
}

// GLOBAL: LEGORACERS2 0x531c38
const float g_unk0x531c38 = 0.16f;

// FUNCTION: LEGORACERS2 0x4504a0
void cMiniFig::FUN_004504a0(float p_time)
{
	sVec3 v;
	g_unk0x554470->m_unk0x6c->FUN_0046a100(&v);
	v.m_y += g_unk0x531c38;
	v.m_z -= 0.1f;
	m_unk0x64->FUN_inline_Body()->VTable0x20(&v);
	FUN_0044f920();
}

// FUNCTION: LEGORACERS2 0x450500
void cMiniFig::FUN_00450500()
{
	m_state = 2;
	cUnk0x4c5560* anim = m_unk0x64->m_unk0x1e4;
	anim->m_unk0x84 = 1;
	anim->FUN_004c55f0("IDLE_LOOP", 0);
	anim->FUN_004c55f0("INAIR_LOOP", 1);
	anim->FUN_004c56a0(0, 1.0f, 1.0f, 0);
	anim->FUN_004c56a0(1, 1.0f, 0.0f, 0);
	anim->FUN_004c5720(0.0f);
	m_unk0x11c = 1;
	m_unk0x120 = 0;
	m_unk0x128 = 0;
	sVec3 pos = *m_unk0x5c->VTable0x54();
	pos.m_y += 1.0f;
	m_unk0x64->FUN_inline_Body()->VTable0x20(&pos);
	sQuat rot = *m_unk0x5c->VTable0x58();
	sMatrix33 matrix;
	matrix.FUN_004a4d30(&rot);
	sVec3 dir;
	float x = matrix.m_m[0][2];
	dir.m_x = x;
	dir.m_z = matrix.m_m[2][2];
	dir.m_y = 0.0f;
	if (x == 0.0f && dir.m_z == 0.0f) {
		dir.m_z = 1.0f;
	}

	dir.FUN_004a4c80();
	m_unk0x64->m_unk0x2b8 = dir;
	m_unk0x64->m_unk0x18c |= 0x60000;
	sVec3 up;
	up.m_x = 0.0f;
	up.m_y = 20000.0f;
	up.m_z = 0.0f;
	m_unk0x64->FUN_004c24b0(&up);
	sVec3 zero = FUN_inline_Vec3(0.0f, 0.0f, 0.0f);
	m_unk0x64->m_unk0x118 = zero;
	m_unk0x64->m_unk0x100 = zero;
	FUN_004b9850((int) m_unk0x64->m_unk0x60);
}

// FUNCTION: LEGORACERS2 0x450c10
void cMiniFig::FUN_00450c10()
{
	m_state = 5;
	FUN_004b9830(m_unk0x64->m_unk0x60);
}

// FUNCTION: LEGORACERS2 0x450c30
void cMiniFig::FUN_00450c30()
{
	cUnk0x4c5560* anim = m_unk0x64->m_unk0x1e4;
	m_state = 6;
	anim->m_unk0x84 = 1;
	anim->FUN_004c55f0("IDLE_LOOP", 0);
	anim->FUN_004c55f0("IDLE_LOOP", 1);
	anim->FUN_004c55f0("IDLE_LOOP", 2);
	anim->FUN_004c56a0(0, 1.0f, 0.0f, 0);
	anim->FUN_004c56a0(1, 1.0f, 1.0f, 0);
	anim->FUN_004c5720(1.0f);
	FUN_004b9850((int) m_unk0x64->m_unk0x60);
	cUnk0x54* body = m_unk0x64->FUN_inline_Body();
	int ok = 1;
	if (!body->VTable0x00(0)) {
		ok = 0;
	}

	body->m_unk0x0c.m_bit0 = ok;
	m_unk0x64->FUN_inline_Flags()->FUN_inline_SetBit2();
	m_unk0x64->FUN_00452a40(&m_unk0xc8);
}

// FUNCTION: LEGORACERS2 0x450d10
void cMiniFig::FUN_00450d10(float p_time)
{
	FUN_0044f920();
	if (g_unk0x554450 == 6) {
		cUnk0x53e3c0* manager = g_unk0x53e3c0;
		int value = g_unk0x5544b4->m_unk0xf8;
		if (manager->m_unk0x0c == 0 && m_unk0x5c == 0) {
			if (value == 1 || value == 2) {
				m_unk0x64->FUN_004525b0(1.0f, 1);
			}
		}
	}
}

// FUNCTION: LEGORACERS2 0x450d60
void cMiniFig::FUN_00450d60()
{
	m_unk0x64->FUN_004c26e0(0);
	if (g_unk0x554450 == 3) {
		sVec3 v;
		if (g_unk0x55447c->FUN_0043abf0(&v)) {
			cMiniFigPart* part = m_unk0x64;
			part->m_unk0x19c = v;
			part->m_unk0x1cc = 1.0f;
			part->FUN_004c26e0(1);
		}
	}
	else if (g_unk0x554450 == 4) {
		sCarLink* link = m_unk0x5c->m_unk0x120;
		if (link) {
			int index = link->m_unk0x14;
			cUnk0x554474* tracks = g_unk0x554474;
			if (!index) {
				index = tracks->m_unk0x64->m_unk0x134;
			}

			sVec3* p = &tracks->m_unk0x64->m_unk0x68[index]->m_unk0x168;
			sVec3 v = *p;
			m_unk0x64->FUN_004c26e0(1);
			cMiniFigPart* part = m_unk0x64;
			part->m_unk0x1cc = 1.0f;
			part->m_unk0x19c = v;
		}
	}
}

// FUNCTION: LEGORACERS2 0x450e40
int cMiniFig::VTable0x44(int p_a, int p_b)
{
	m_unk0x5c->FUN_00449750(p_a, p_b, 6.0f, 1.0f);
	return 1;
}

// FUNCTION: LEGORACERS2 0x451210
void cMiniFig::FUN_00451210()
{
	cUnk0x4af2f0* sound = FUN_004af2f0(1);
	cSoundVoice** p = &m_unk0x64->m_unk0x304[0];
	sound->VTable0x3c(p[3]);
	sound->VTable0x3c(p[2]);
}

// FUNCTION: LEGORACERS2 0x451250
void cMiniFig::FUN_00451250(const sUnk0x08* p_a)
{
	m_unk0x180 = *p_a;
}

// FUNCTION: LEGORACERS2 0x451270
void cMiniFig::FUN_00451270(int p_a)
{
	m_unk0x188 = p_a;
}

// FUNCTION: LEGORACERS2 0x451280
void cMiniFig::FUN_00451280()
{
	m_unk0x180.m_unk0x00 = -1;
}

// FUNCTION: LEGORACERS2 0x451290
void cMiniFig::FUN_00451290()
{
	m_unk0x188 = -1;
}

// FUNCTION: LEGORACERS2 0x4513f0
void cMiniFig::FUN_004513f0()
{
	g_unk0x5543f8.FUN_0045e960(m_unk0x64->m_unk0x48);
	g_unk0x5543f8.FUN_0045e960(m_unk0x68->m_unk0x48);
	g_renderer->FUN_004c0ee0(m_unk0x178, 1);
	g_renderer->FUN_004c1050(m_unk0x17c);
}

// FUNCTION: LEGORACERS2 0x451440
void cMiniFig::FUN_00451440()
{
	if (m_unk0x170 > 0.0f) {
		if (g_unk0x572f94 != 1) {
			float t;
			if (m_unk0x174 - 0.2f < m_unk0x170) {
				t = 1.0f - (m_unk0x174 - m_unk0x170) * 5.0f;
			}
			else {
				float h = m_unk0x174 - 2.0f;
				if (h < m_unk0x170) {
					t = 0.0f;
				}
				else {
					t = (h - m_unk0x170) / h;
				}
			}

			g_unk0x5543f8.FUN_0045e9b0(m_unk0x68->m_unk0x48, t);
			g_unk0x5543f8.FUN_0045e9b0(m_unk0x64->m_unk0x48, t);
			m_unk0x170 = m_unk0x170 - g_unk0x579128 * 0.033333335f;
			if (m_unk0x170 >= 0.0f) {
				return;
			}

			m_unk0x170 = 0.0f;
		}

		FUN_00451280();
		FUN_00451290();
	}
}

struct sMiniFigAnimId {
	int m_unk0x00;
	short m_unk0x04;
	char m_unk0x06;
	char m_unk0x07;
};

// FUNCTION: LEGORACERS2 0x451540
void cMiniFig::FUN_00451540(float p_a)
{
	if (g_unk0x572f94 != 1 && m_unk0x170 <= 0.0f) {
		sMiniFigAnimId id;
		id.m_unk0x00 = 1;
		id.m_unk0x04 = (short) m_unk0x178;
		id.m_unk0x06 = 0;
		id.m_unk0x07 = 0;
		FUN_00451250((const sUnk0x08*) &id);
		FUN_00451270(m_unk0x17c);
		FUN_00451440();
		m_unk0x170 = p_a;
		m_unk0x174 = p_a;
	}
}

// SYNTHETIC: LEGORACERS2 0x451600
// cUnk0x54::`scalar deleting destructor'

// The default cUnk0x54. The original has the initialiser 0x4515c0 (call 0x4515d0, then atexit
// through 0x451620 with 0x451630 as the destructor); our build inlines the constructor, so those
// four are not matched.
// GLOBAL: LEGORACERS2 0x56f638
cUnk0x54 g_unk0x56f638;

// FUNCTION: LEGORACERS2 0x451800
void cMiniFigPart::FUN_00451800(float p_speed)
{
	if (m_unk0x39c) {
		cMiniFigCar* car = m_unk0x39c->m_unk0x5c;
		if (car && car->m_unk0x68 == 1) {
			cControllerRecord* record = g_unk0x54a330->FUN_004b7f60(car, 0, 0, 1);
			if (record) {
				cMiniFigDevice* device = (cMiniFigDevice*) record->FUN_004b7dd0();
				if (device && device->VTable0x24()) {
					device->VTable0x2c(0.5f);
					device->VTable0x30(0);
					cMiniFigCar* owner = m_unk0x39c->m_unk0x5c;
					cMiniFigDevice* effect = owner->m_unk0x1f0;
					if (effect) {
						if (owner->m_unk0x194 <= 0.0f) {
							effect->VTable0x54();
							owner->m_unk0x1ec = 0;
							return;
						}

						if (!owner->m_unk0x1ec) {
							effect->VTable0x38(100.0f, 0.5f);
							owner->m_unk0x1ec = 1;
						}
					}
				}
			}
		}
	}
}

// FUNCTION: LEGORACERS2 0x4518d0
void cMiniFigPart::FUN_004518d0()
{
	if (!m_unk0x300) {
		cMiniFigCar* car = m_unk0x39c->m_unk0x5c;
		if (car && m_unk0x39c->m_state == 2) {
			car->m_unk0xf4 = 0;
			car->m_unk0xe8 = 1.0f;
			car->m_unk0xe4 = 1.0f;
			car = m_unk0x39c->m_unk0x5c;
			if (car) {
				sVec3* velocity = &car->m_unk0x1e8->m_unk0x118;
				float speed = (float) sqrt(velocity->FUN_inline_LengthSq());
				FUN_00451800(speed * g_unk0x531b1c);
			}
		}
	}

	FUN_00452fc0();
}

// FUNCTION: LEGORACERS2 0x451960
void cMiniFigPart::FUN_00451960(const sName24* p_name, int* p_value)
{
	if (p_name->FUN_inline_Equals((const sName24*) g_unk0x576fb0)) {
		m_unk0x39c->m_unk0x5c->VTable0x68(*p_value);
	}
	else if (p_name->FUN_inline_Equals((const sName24*) g_unk0x577078)) {
	}
	else if (p_name->FUN_inline_Equals((const sName24*) g_unk0x577030)) {
		cMiniFigCar* car = m_unk0x39c->m_unk0x5c;
		if (car) {
			car->VTable0x3c((int) g_unk0x577030, (int) p_value);
		}
	}
	else if (p_name->FUN_inline_Equals((const sName24*) g_unk0x577060)) {
		m_unk0x39c->m_unk0x5c->VTable0x3c((int) g_unk0x577060, (int) p_value);
	}
	else if (p_name->FUN_inline_Equals((const sName24*) g_unk0x576f50)) {
		m_unk0x39c->m_unk0x5c->VTable0x3c((int) g_unk0x576f50, (int) p_value);
	}
}
