// This unit's pi (maths.h's g_pi is made an alias of it: one copy in .rdata, rule D3).
// GLOBAL: LEGORACERS2 0x5331e4
static const float g_unk0x5331e4 = 3.1415927f;
#define LR2_UNIT_PI g_unk0x5331e4

#include "speedconv.h"
#include "unk5331f0.h"

#include <math.h>

// Static initialisers: 0x47e140 (2 pi, maths.h), 0x47e160 (g_unk0x572bf0), 0x47e290 (g_unk0x572bb8).


// GLOBAL: LEGORACERS2 0x548620
const char* g_unk0x548620 = "game data\\sounds\\common\\looped\\fastfwrd.vag";

// GLOBAL: LEGORACERS2 0x548624
const char* g_unk0x548624 = "game data\\common\\textures\\speech bubble.ifl";

// GLOBAL: LEGORACERS2 0x572bb8
sObjectDescHeadG6 g_unk0x572bb8 = sObjectDescHeadG6(2, "NoName", g_unk0x553888);

// GLOBAL: LEGORACERS2 0x572bf0
sSoundDescInline g_unk0x572bf0 = sSoundDescInline("FFSND", g_unk0x548620, "noname");

// GLOBAL: LEGORACERS2 0x572d08
cTriggerManager* g_unk0x572d08;

// FUNCTION: LEGORACERS2 0x47e2f0
cTriggerManager::cTriggerManager() : cObject(9, (sObjectDesc*) &g_unk0x572bb8, 0), m_active(0), m_time(0), m_phase(0)
{
}

// SYNTHETIC: LEGORACERS2 0x47e330
// cTriggerManager::`scalar deleting destructor'

// FUNCTION: LEGORACERS2 0x47e350
cTriggerManager::~cTriggerManager()
{
}

// FUNCTION: LEGORACERS2 0x47e360
cTriggerManager* FUN_0047e360()
{
	if (g_unk0x572d08 == 0) {
		g_unk0x572d08 = new cTriggerManager();
		g_unk0x572d08->InitialiseObject();
	}

	return g_unk0x572d08;
}

// FUNCTION: LEGORACERS2 0x47e3b0
void FUN_0047e3b0()
{
	if (g_unk0x572d08 != 0) {
		g_unk0x572d08->ShutDownObject();
		if (g_unk0x572d08 != 0) {
			delete g_unk0x572d08;
		}

		g_unk0x572d08 = 0;
	}
}

// Sets the two floats at 0x38 of a pool node through one pointer.
inline void FUN_inline_FlashNodeSize(cParticle* p_node, float p_w, float p_h)
{
	p_node->m_unk0x38 = p_w;
	p_node->m_unk0x3c = p_h;
}

// match-only: one more inline level around the clip pair gives the original's vector constructor
// iterator call (see sRainClip in worldrain.cpp).
// SIZE 0x10
struct sFlashClip {
	sVec2 m_v[2];
};

// Sprite description as this unit builds it (layout of sOverlaySpriteDesc; the shapes of
// worldrain.cpp's): the clip rectangle is a struct of its own (vector constructor iterator), the
// texture handle is built by the out-of-line constructor 0x40b840.
// SIZE 0x54
struct sFlashSpriteDesc {
	sFlashSpriteDesc() : m_color(0xffffffff)
	{
		m_unk0x40 = 0.0f;
		m_unk0x44 = 0;
		m_mode = 0;
		m_viewport = 0;
		m_layer = 0;
		m_pos = m_size = sVec2(0.0f, 0.0f);
		m_clip.m_v[0] = sVec2(0.0f, 0.0f);
		m_clip.m_v[1] = sVec2(1.0f, 1.0f);
	}

	sVec2 m_pos;            // 0x00
	sVec2 m_size;           // 0x08
	sFlashClip m_clip;      // 0x10
	float m_tileW;          // 0x20
	float m_tileH;          // 0x24
	unsigned int m_color;   // 0x28
	cUnk0x40b840 m_texture; // 0x2c
	sVec2 m_uv0;            // 0x30
	sVec2 m_uv1;            // 0x38
	float m_unk0x40;        // 0x40
	int m_unk0x44;          // 0x44
	int m_mode;             // 0x48
	int m_viewport;         // 0x4c
	int m_layer;            // 0x50
};

// FUNCTION: LEGORACERS2 0x47e3e0
void cTriggerManager::InitialiseObject()
{
	if (!(m_flags & 0x800000)) {
		int i;
		sFlashSpriteDesc desc;
		desc.m_color = *(unsigned int*) &sColor(0xff, 0xff, 0xff, 0x20);
		desc.m_mode = 0;
		desc.m_unk0x44 = 1;
		desc.m_pos = sVec2(0.0f, 0.0f);
		desc.m_size = sVec2(1.0f, 0.1f);
		desc.m_uv0 = sVec2(0.0f, 1.0f);
		desc.m_uv1 = sVec2(1.0f, 0.0f);
		desc.m_texture.m_unk0x00 = -1;

		for (i = 0; i < 3; i++) {
			cOverlay* s = g_overlayManager.GetOverlay((sOverlaySpriteDesc*) &desc);
			s->SetVisibility(0);
			s->SetLayer(0);
			m_sprites[i] = s;
		}

		cSoundManagerBase* sound = (cSoundManagerBase*) FUN_004af2f0(1);
		g_unk0x572bf0.m_unk0xd8 = 0;
		g_unk0x572bf0.m_unk0xf0 = 1;
		sound->VTable0x34((sSoundDesc*) &g_unk0x572bf0, this, 0);
		m_voice = sound->VTable0x44(this, &String24("FFSND"));
		m_voice->VTable0x18(0.25f, 0.25f);

		m_node = g_unk0x67a318.GetParticle();
		m_node->m_unk0x1c = -1;
		*((unsigned char*) m_node + 0x1f) = 0xff;
		sUnk0x67a318Tex tex;
		tex.m_unk0x04[0].m_x = 0.0f;
		m_node->m_unk0x40 = 0;
		tex.m_unk0x04[1].m_y = 0.0f;
		FUN_inline_FlashNodeSize(m_node, 1.0f, 1.0f);
		tex.m_unk0x04[0].m_y = 1.0f;
		tex.m_unk0x04[1].m_x = 1.0f;
		m_node->m_unk0x48 = 0;
		tex.m_unk0x00 = g_renderer->LoadTexture(g_unk0x548624, 0, -1, 1, 1);
		m_texture = tex.m_unk0x00;
		m_node->m_unk0x20 = tex;
	}

	cObject::InitialiseObject();
}

// FUNCTION: LEGORACERS2 0x47e620
void cTriggerManager::ShutDownObject()
{
	cObject::ShutDownObject();
	cOverlay** sprite = m_sprites;
	for (int i = 3; i != 0; i--) {
		(*sprite)->Free();
		sprite++;
	}

	cSoundManagerBase* sound = (cSoundManagerBase*) FUN_004af2f0(1);
	sound->VTable0x40(this);
	g_renderer->UnloadTexture(m_texture, 1);
	g_unk0x67a318.FreeParticle(m_node);
}

// Not model.h's FUN_inline_Abs: this shape goes through an int local.
static inline float FUN_inline_AbsBitsFx(float p_x)
{
	int bits = *(int*) &p_x & 0x7fffffff;
	return *(float*) &bits;
}

// FUNCTION: LEGORACERS2 0x47e680
int cTriggerManager::VTable0x18(float p_dt)
{
	if (m_active != 0) {
		m_time = p_dt + m_time;
		float phase = FUN_inline_AbsBitsFx((float) sin(m_time * g_unk0x5331e4 * 0.25f) * 0.05f) + m_phase;
		m_phase = phase;
		if (phase < 0.0f) {
			m_phase = phase + 1.0f;
		} else if (phase > 1.0f) {
			m_phase = phase - 1.0f;
		}

		float t = m_phase;
		cOverlay** sprite = m_sprites;
		for (int i = 3; i != 0; i--) {
			sPoint2 pos;
			pos.m_x = 0.0f;
			*(int*) &pos.m_y = *(int*) &t;
			(*sprite)->SetPosition((sVec2*) &pos);
			t += 0.33333334f;
			if (t > 1.0f) {
				t -= 1.0f;
			}

			sprite++;
		}

		return 1;
	}

	return 1;
}

// FUNCTION: LEGORACERS2 0x47e770
void cTriggerManager::SetFFEffectEnabled(int p_active)
{
	m_active = p_active;
	cOverlay** sprite = m_sprites;
	for (int i = 3; i != 0; i--) {
		(*sprite)->SetVisibility(p_active);
		sprite++;
	}

	if (p_active != 0) {
		m_voice->VTable0x34();
	} else {
		m_voice->VTable0x38();
	}
}

// FUNCTION: LEGORACERS2 0x47e7c0
void cTriggerManager::FUN_0047e7c0(float p_pitch)
{
	m_voice->VTable0x1c(p_pitch);
}
