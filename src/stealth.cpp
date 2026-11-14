#include "stealth.h"

#include "maths.h"

#include <math.h>

// Unit 0x48da50 - 0x48e470: the stealth weapon. The 2 pi initialiser is 0x48da50/0x48da60; each
// global initialiser below has its own jmp thunk (0x48da70, 0x48da90, ...). 0x48dfa0 - 0x48dfd0
// are the atexit destructors of the statics in FUN_0048dbf0. 0x48e460 is the compiler's
// this-adjusting thunk for the destructor in the cMobileBody vtable.

// GLOBAL: LEGORACERS2 0x533d58
const float g_unk0x533d58 = 3.0f;
// GLOBAL: LEGORACERS2 0x533d5c
const float g_unk0x533d5c = 5.0f;
// GLOBAL: LEGORACERS2 0x533d60
const float g_unk0x533d60 = 0.5f;
// GLOBAL: LEGORACERS2 0x533d54
const float g_unk0x533d54 = 0.25f;
extern const float g_unk0x52f2d0;
extern const float g_unk0x52f408;
extern cUnk0x5544a4* g_unk0x5544a4;
extern sName24 g_unk0x577030;

// GLOBAL: LEGORACERS2 0x548dfc
float g_unk0x548dfc = 0.5f;

// GLOBAL: LEGORACERS2 0x576908
sName24 g_unk0x576908("noname");

// GLOBAL: LEGORACERS2 0x5766dc
float g_unk0x5766dc = g_unk0x52f2d0 / g_unk0x548dfc;

// GLOBAL: LEGORACERS2 0x576760
float g_unk0x576760 = g_unk0x52f2d0 / g_unk0x533d54;

// GLOBAL: LEGORACERS2 0x576920
float g_unk0x576920 = g_unk0x52f2d0 / g_unk0x533d58;

// GLOBAL: LEGORACERS2 0x5766d8
float g_unk0x5766d8 = g_unk0x52f2d0 / g_unk0x533d60;

// FUNCTION: LEGORACERS2 0x48db50
cStealth::cStealth(sGeneralMobileDesc* p_desc) : cWeapon(p_desc)
{
	m_unk0x180 = 7;
}

// FUNCTION: LEGORACERS2 0x48db80
int cStealth::VTable0x50()
{
	return sizeof(cStealth);
}

// FUNCTION: LEGORACERS2 0x48db90
float cStealth::VTable0x54()
{
	float r = g_unk0x533d60;
	r += g_unk0x533d5c;
	r += g_unk0x533d58;
	return r;
}

// FUNCTION: LEGORACERS2 0x48dbd0 (the scalar deleting destructor 0x48dbb0 is generated)
cStealth::~cStealth()
{
}

// STUB: LEGORACERS2 0x48dbf0
void cStealth::FUN_004a2f10()
{
}

// STUB: LEGORACERS2 0x48e120
int cStealth::VTable0x18(float p_time)
{
	return 0;
}

// FUNCTION: LEGORACERS2 0x48dfe0
void cStealth::FUN_004a2fe0()
{
	cGeneralMobile::FUN_004a2fe0();
	cUnk0x4af2f0* sm = FUN_004af2f0(1);
	sm->VTable0x3c(m_unk0x1ac);
	sm->VTable0x3c(m_unk0x1a8);
}

// FUNCTION: LEGORACERS2 0x48e020
void cStealth::VTable0x58(int p_a)
{
	cWeapon::VTable0x58(p_a);
}

// FUNCTION: LEGORACERS2 0x48e030
void cStealth::VTable0x5c()
{
	m_unk0x184 = 5;
	m_unk0x188 = 0;
	m_unk0x190->m_unk0x70 = 0;
	m_unk0x190->m_unk0xd8 |= 0x80;
	m_unk0x194 = 0;
	m_unk0x198 = 0;
	m_unk0x19c = 0;
	m_unk0x1a0 = 0;
	m_unk0x1a4 = 0;
	m_unk0x1a8->VTable0x34();
}

// FUNCTION: LEGORACERS2 0x48e090
void cStealth::VTable0x60()
{
	if ((m_flags & 8) != 8) {
		m_flags |= 8;
		if (!(m_flags & 8)) {
			m_flags |= 0x2000000;
		}
	}
	if ((m_flags & 2) != 2) {
		m_flags |= 2;
	}
	cWeapon::VTable0x60();
	if (m_unk0x190) {
		m_unk0x190->m_unk0x70 = 0;
		m_unk0x190->m_unk0x80 = 1;
	}
	m_unk0x190->m_unk0xd8 &= ~0x80;
	m_unk0x1a8->VTable0x38();
	m_unk0x1ac->VTable0x38();
}

// FUNCTION: LEGORACERS2 0x48e360
float __stdcall FUN_0048e360(float p_a, float p_b, float p_t)
{
	return (float) sin((p_t - g_unk0x52f408) * 3.1415927f) * ((p_b - p_a) * g_unk0x52f408) + (p_a + p_b) * g_unk0x52f408;
}

// FUNCTION: LEGORACERS2 0x48e3a0
void cStealth::VTable0x3c(int p_name, int p_a)
{
	if (m_unk0x184 == 5) {
		const char* p = (const char*) p_name;
		int d = g_unk0x577030.m_name - p;
		int i = 0;
		do {
			char c = *p;
			if (p[d] == c) {
				if (c) {
					i++;
					p++;
				} else {
					break;
				}
			} else {
				return;
			}
		} while (i < 0x18);
		{
			if (m_unk0x188 == 1 && !m_unk0x1a4) {
				cStealthVictim* v = g_unk0x5544a4->FUN_00490130(p_a);
				if (v && v->FUN_00481540()) {
					m_unk0x1a4 = v;
					m_unk0x188 = 2;
					m_unk0x194 = 0;
					m_unk0x19c = m_unk0x190->m_unk0x70;
					m_unk0x1a0 = 0;
					m_unk0x190->m_unk0x80 = 1;
					m_unk0x1a8->VTable0x38();
					m_unk0x1ac->VTable0x34();
				}
			}
		}
	}
}
