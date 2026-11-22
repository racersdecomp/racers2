#include "attractmode.h"
#include "maths.h"
#include "frontend.h"

// The unit starts with maths.h's g_twoPi initialiser (0x4069c0 jmp -> 0x4069d0, not annotated),
// followed by compiler-generated initialisers of derived constants (0x4069e0 / 0x4069f0,
// 0x406a10 / 0x406a20, not reproduced) and of g_attractDesc (0x406a40 jmp -> 0x406a50).

// Derived constants (loaded from this unit's .rdata, not folded).
// GLOBAL: LEGORACERS2 0x52f4b4
static const float g_attractEight = 0.8f;
// GLOBAL: LEGORACERS2 0x5542b8
static float g_attractBlend = g_attractEight * 3.0f - g_attractEight;
// GLOBAL: LEGORACERS2 0x52f4b8
static const float g_attractQuarter = 0.25f;
// GLOBAL: LEGORACERS2 0x5542b4
static float g_attractInvQuarter = 1.0f / g_attractQuarter;

// GLOBAL: LEGORACERS2 0x52f4bc
const float g_attractDelay = 45.0f;

// GLOBAL: LEGORACERS2 0x554280
sModeObjectDesc g_attractDesc = sModeObjectDesc(10, sName24("NoName"), sName24(g_unk0x553888));

// The idle demo table (see gameview.h sIdleDemo).
// GLOBAL: LEGORACERS2 0x53e390
sIdleDemo g_unk0x53e390[5] = { { 0, 1 }, { 1, 1 }, { 2, 1 }, { 3, 1 }, { 4, 1 } };

// FUNCTION: LEGORACERS2 0x406ab0
cAttractMode::cAttractMode()
	: cObject(9, (sObjectDesc*) &g_attractDesc, 0), m_state(0), m_text(0)
{
	m_demoIndex = (int) FUN_004b2960()->VTable0x08() % 5;
}

// SYNTHETIC: LEGORACERS2 0x406b00
// cAttractMode::`scalar deleting destructor'

// FUNCTION: LEGORACERS2 0x406b20
cAttractMode::~cAttractMode()
{
}

// FUNCTION: LEGORACERS2 0x406b30
int cAttractMode::VTable0x18(float p_dt)
{
	switch (m_state) {
	case 1:
		return FUN_00406b80(p_dt);
	case 3:
		return FUN_00406cd0(*(int*) &p_dt);
	case 2:
		return FUN_00406bb0(p_dt);
	case 0:
		return 0;
	default:
		return 0;
	}
}

// FUNCTION: LEGORACERS2 0x406b80
int cAttractMode::FUN_00406b80(float p_dt)
{
	m_timer = m_timer - p_dt;
	if (m_timer < 0.0f) {
		FUN_00406ce0();
	}
	return 1;
}

// FUNCTION: LEGORACERS2 0x406bb0
int cAttractMode::FUN_00406bb0(float p_dt)
{
	if (g_unk0x554450 != 4) {
		return 0;
	}

	int active = g_unk0x554474->m_state == 3;
	if (m_text == 0 && active) {
		sHudTextDesc desc;
		desc.m_layer = 9;
		desc.m_pos = sHudVec2(0.5f, 0.8f);
		desc.m_scale = 0.5f;
		desc.m_font = g_unk0x5544c4->m_font;
		m_text = g_overlayManager.FUN_004b3470((const sOverlayTextDesc*) &desc, -1);
		m_text->FUN_004b3b10(0x2b, 9, 0);
		m_text->FUN_004b3950(1);
		return 1;
	}

	if (m_text != 0 && !active) {
		m_text->FUN_004b3950(0);
	}
	return 1;
}

// FUNCTION: LEGORACERS2 0x406cd0
int cAttractMode::FUN_00406cd0(int p_a)
{
	return 1;
}

// FUNCTION: LEGORACERS2 0x406ce0
void cAttractMode::FUN_00406ce0()
{
	sIdleDemo* demo = &g_unk0x53e390[m_demoIndex];
	g_unk0x53e3c0->m_unk0x0c = demo->m_unk0x00;
	g_unk0x53e3c0->m_unk0x10 = demo->m_unk0x04;
	g_unk0x53e3c0->m_unk0x08 = 8;
	g_unk0x53e3c0->m_unk0x00 = 0;
	g_unk0x554470->FUN_0042a770(1);
	g_unk0x5544a8->FUN_0041de70(1);
	m_state = 2;
	m_timer = 0;
	m_demoIndex = (m_demoIndex + 1) % 5;
}

// FUNCTION: LEGORACERS2 0x406d60
void cAttractMode::FUN_00406d60()
{
	m_timer = g_attractDelay;
	if (m_text != 0) {
		m_text->FUN_004b3920();
		m_text = 0;
	}
	m_state = 0;
}

// FUNCTION: LEGORACERS2 0x406d90
void cAttractMode::FUN_00406d90()
{
	m_timer = g_attractDelay;
	m_state = 1;
	if (m_text != 0) {
		m_text->FUN_004b3920();
		m_text = 0;
	}
}

// FUNCTION: LEGORACERS2 0x406dc0
void cAttractMode::FUN_00406dc0()
{
	m_timer = g_attractDelay;
}
