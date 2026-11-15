#include "unk5331f0.h"

#include <math.h>

// Static initialisers: 0x47e140 (2 pi, maths.h), 0x47e160 (g_unk0x572bf0), 0x47e290 (g_unk0x572bb8).

// GLOBAL: LEGORACERS2 0x5331e4
const float g_unk0x5331e4 = 3.1415927f;

// GLOBAL: LEGORACERS2 0x548620
const char* g_unk0x548620 = "game data\\sounds\\common\\looped\\fastfwrd.vag";

// GLOBAL: LEGORACERS2 0x548624
const char* g_unk0x548624 = "game data\\common\\textures\\speech bubble.ifl";

// GLOBAL: LEGORACERS2 0x572bb8
sObjectDescHeadG6 g_unk0x572bb8 = sObjectDescHeadG6(2, "NoName", g_unk0x553888);

// GLOBAL: LEGORACERS2 0x572bf0
sSoundDescInline g_unk0x572bf0 = sSoundDescInline("noname", "FFSND", g_unk0x548620);

// GLOBAL: LEGORACERS2 0x572d08
cUnk0x5331f0* g_unk0x572d08;

// FUNCTION: LEGORACERS2 0x47e2f0
cUnk0x5331f0::cUnk0x5331f0() : cObject(9, (sObjectDesc*) &g_unk0x572bb8, 0), m_active(0), m_time(0), m_phase(0)
{
}

// FUNCTION: LEGORACERS2 0x47e350
cUnk0x5331f0::~cUnk0x5331f0()
{
}

// FUNCTION: LEGORACERS2 0x47e360
cUnk0x5331f0* FUN_0047e360()
{
	if (g_unk0x572d08 == 0) {
		g_unk0x572d08 = new cUnk0x5331f0();
		g_unk0x572d08->FUN_004a2f10();
	}

	return g_unk0x572d08;
}

// FUNCTION: LEGORACERS2 0x47e3b0
void FUN_0047e3b0()
{
	if (g_unk0x572d08 != 0) {
		g_unk0x572d08->FUN_004a2fe0();
		if (g_unk0x572d08 != 0) {
			delete g_unk0x572d08;
		}

		g_unk0x572d08 = 0;
	}
}

// FUNCTION: LEGORACERS2 0x47e3e0
void cUnk0x5331f0::FUN_004a2f10()
{
	if (!(m_flags & 0x800000)) {
		sSpriteDescG6 desc;
		sColorBytes color;
		color.m_r = 0xff;
		color.m_g = 0xff;
		color.m_b = 0xff;
		color.m_a = 0x20;
		desc.m_color = *(unsigned int*) &color;
		*(sVec2*) &desc.m_rect[0] = sVec2(0.0f, 0.0f);
		*(sVec2*) &desc.m_rect[1] = sVec2(1.0f, 0.1f);
		*(sVec2*) &desc.m_uv[0] = sVec2(0.0f, 1.0f);
		*(sVec2*) &desc.m_uv[1] = sVec2(1.0f, 0.0f);
		desc.m_texture.m_unk0x00 = -1;
		desc.m_unk0x44 = 1;

		sOverlaySprite** sprite = m_sprites;
		for (int i = 3; i != 0; i--, sprite++) {
			sOverlaySprite* s = g_overlayManager.FUN_004b33b0((sOverlaySpriteDesc*) &desc);
			s->FUN_004b2e20(0);
			s->FUN_004b3070(0);
			*sprite = s;
		}

		cSoundManagerBase* sound = (cSoundManagerBase*) FUN_004af2f0(1);
		g_unk0x572bf0.m_unk0xd8 = 0;
		g_unk0x572bf0.m_unk0xf0 = 1;
		sound->VTable0x34((sSoundDesc*) &g_unk0x572bf0, this, 0);
		m_voice = sound->VTable0x44(this, &sName24("FFSND"));
		m_voice->VTable0x18(0.25f, 0.25f);

		m_node = g_unk0x67a318.FUN_004bd4f0();
		m_node->m_unk0x1c = -1;
		*((unsigned char*) m_node + 0x1f) = 0xff;
		sUnk0x67a318Tex tex;
		tex.m_unk0x04[0].m_x = 0.0f;
		m_node->m_unk0x40 = 0;
		tex.m_unk0x04[1].m_y = 0.0f;
		m_node->m_unk0x38 = 1.0f;
		m_node->m_unk0x3c = 1.0f;
		tex.m_unk0x04[0].m_y = 1.0f;
		tex.m_unk0x04[1].m_x = 1.0f;
		m_node->m_unk0x48 = 0;
		tex.m_unk0x00 = g_renderer->FUN_004c0b70(g_unk0x548624, 0, -1, 1, 1);
		m_texture = tex.m_unk0x00;
		m_node->m_unk0x20 = tex;
	}

	cObject::FUN_004a2f10();
}

// FUNCTION: LEGORACERS2 0x47e620
void cUnk0x5331f0::FUN_004a2fe0()
{
	cObject::FUN_004a2fe0();
	sOverlaySprite** sprite = m_sprites;
	for (int i = 3; i != 0; i--) {
		(*sprite)->FUN_004b2e00();
		sprite++;
	}

	cSoundManagerBase* sound = (cSoundManagerBase*) FUN_004af2f0(1);
	sound->VTable0x40(this);
	g_renderer->FUN_004c0ee0(m_texture, 1);
	g_unk0x67a318.FUN_004bd590(m_node);
}

// Not model.h's FUN_inline_Abs: this shape goes through an int local.
static inline float FUN_inline_AbsBitsFx(float p_x)
{
	int bits = *(int*) &p_x & 0x7fffffff;
	return *(float*) &bits;
}

// FUNCTION: LEGORACERS2 0x47e680
int cUnk0x5331f0::VTable0x18(float p_dt)
{
	if (m_active != 0) {
		float& arg = *(float*) &p_dt;
		m_time = arg + m_time;
		float phase = FUN_inline_AbsBitsFx((float) sin(m_time * g_unk0x5331e4 * 0.25f) * 0.05f) + m_phase;
		m_phase = phase;
		if (phase < 0.0f) {
			m_phase = phase + 1.0f;
		} else if (phase > 1.0f) {
			m_phase = phase - 1.0f;
		}

		arg = m_phase;
		sOverlaySprite** sprite = m_sprites;
		for (int i = 3; i != 0; i--) {
			sPoint2 pos;
			pos.m_x = 0.0f;
			*(int*) &pos.m_y = *(int*) &p_dt;
			(*sprite)->FUN_004b2e40((sVec2*) &pos);
			arg += 0.33333334f;
			if (arg > 1.0f) {
				arg -= 1.0f;
			}

			sprite++;
		}

		return 1;
	}

	return 1;
}

// FUNCTION: LEGORACERS2 0x47e770
void cUnk0x5331f0::FUN_0047e770(int p_active)
{
	m_active = p_active;
	sOverlaySprite** sprite = m_sprites;
	for (int i = 3; i != 0; i--) {
		(*sprite)->FUN_004b2e20(p_active);
		sprite++;
	}

	if (p_active != 0) {
		m_voice->VTable0x34();
	} else {
		m_voice->VTable0x38();
	}
}

// FUNCTION: LEGORACERS2 0x47e7c0
void cUnk0x5331f0::FUN_0047e7c0(float p_pitch)
{
	m_voice->VTable0x1c(p_pitch);
}
