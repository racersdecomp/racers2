#include "speedconv.h"
#include "unk44ca50.h"

#include "maths.h"

// Unit 0x44ca50 - 0x44cc60. Static initialisers in order: 2 pi (0x44ca50/0x44ca60), g_unk0x56ecd0
// (0x44ca70/0x44ca80), then the floats at 0x44ca90, 0x44cac0, 0x44caf0, 0x44cb20 and 0x44cb50.

// GLOBAL: LEGORACERS2 0x531af8
const float g_unk0x531af8 = 0.25f;
// GLOBAL: LEGORACERS2 0x531afc
const float g_unk0x531afc = 0.8f;
// GLOBAL: LEGORACERS2 0x531b00
const float g_unk0x531b00 = 0.25f;
// GLOBAL: LEGORACERS2 0x531b04
const float g_unk0x1000 = 1.0f;

// GLOBAL: LEGORACERS2 0x56ecd0
String24 g_unk0x56ecd0 = String24("noname");

// Divided at start-up from this unit's half (.data) / quarter (.rdata), so the inverse lives in .bss
// (the gamestatics.h pattern, D15).
// GLOBAL: LEGORACERS2 0x542ef8
float g_unk0x542ef8 = 0.5f;

// GLOBAL: LEGORACERS2 0x56ecbc
float g_unk0x56ecbc = 1.0f / g_unk0x542ef8;

// GLOBAL: LEGORACERS2 0x56ecc4
float g_unk0x56ecc4 = 1.0f / g_unk0x531af8;

// GLOBAL: LEGORACERS2 0x56ecc0
float g_unk0x56ecc0 = g_unk0x531afc * 3.0f - g_unk0x531afc;

// GLOBAL: LEGORACERS2 0x56ecb8
float g_unk0x56ecb8 = 1.0f / g_unk0x531b00;

// GLOBAL: LEGORACERS2 0x56ecc8
float g_unk0x56ecc8 = 1.0f / g_unk0x1000;

// FUNCTION: LEGORACERS2 0x44cb80
sUnk0x44cb80::sUnk0x44cb80()
{
	m_x = 0;
	m_y = 0;
	m_z = 0;
}

// FUNCTION: LEGORACERS2 0x44cb90
void sUnk0x44cb90::FUN_0044cb90()
{
	m_unk0x00 = 0;
	m_unk0x04 = 0;
	Vector v;
	v.m_x = 0;
	v.m_y = 1.0f;
	v.m_z = 0;
	m_unk0x0c = v;
}

// FUNCTION: LEGORACERS2 0x44cbe0
void sUnk0x44cbe0::FUN_0044cbe0()
{
	if (m_owner->m_unk0xf4 == 100) {
		m_owner->m_flags |= 4;
		m_timer = g_unk0x1000;
	}

	if (m_timer != 0) {
		m_timer -= g_unk0x5790d4;
		if (m_timer < 0) {
			m_timer = 0;
			if (m_owner) {
				m_owner->m_flags &= ~4;
			}
		}

		m_fade = (m_timer + m_timer) * g_unk0x56ecc8;
		if (m_fade > 1.0f) {
			m_fade = 1.0f;
		}
	}
}
