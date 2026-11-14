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

// FUNCTION: LEGORACERS2 0x450c10
void cMiniFig::FUN_00450c10()
{
	m_state = 5;
	FUN_004b9830(m_unk0x64->m_unk0x60);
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

// STUB: LEGORACERS2 0x44f960
void cMiniFig::FUN_0044f960()
{
}

// STUB: LEGORACERS2 0x44fec0
void cMiniFig::FUN_0044fec0()
{
}

// STUB: LEGORACERS2 0x4503e0
void cMiniFig::FUN_004503e0()
{
}

// STUB: LEGORACERS2 0x450500
void cMiniFig::FUN_00450500()
{
}

// STUB: LEGORACERS2 0x450c30
void cMiniFig::FUN_00450c30()
{
}
