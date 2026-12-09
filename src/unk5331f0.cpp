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
cTriggerManager* cTriggerManager::m_pInstance;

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
cTriggerManager* cTriggerManager::Instance()
{
	if (cTriggerManager::m_pInstance == 0) {
		cTriggerManager::m_pInstance = new cTriggerManager();
		cTriggerManager::m_pInstance->InitialiseObject();
	}

	return cTriggerManager::m_pInstance;
}

// FUNCTION: LEGORACERS2 0x47e3b0
void cTriggerManager::Delete()
{
	if (cTriggerManager::m_pInstance != 0) {
		cTriggerManager::m_pInstance->ShutDownObject();
		if (cTriggerManager::m_pInstance != 0) {
			delete cTriggerManager::m_pInstance;
		}

		cTriggerManager::m_pInstance = 0;
	}
}

// Sets the two floats at 0x38 of a pool node through one pointer.
inline void FUN_inline_FlashNodeSize(cParticle* p_node, float p_w, float p_h)
{
	p_node->m_unk0x38 = p_w;
	p_node->m_unk0x3c = p_h;
}

// FUNCTION: LEGORACERS2 0x47e3e0
void cTriggerManager::InitialiseObject()
{
	if (!(m_flags.FUN_inline_Bits() & 0x800000)) {
		int i;
		sOverlayProps desc;
		desc.m_color = *(unsigned int*) &cRGBA(0xff, 0xff, 0xff, 0x20);
		desc.m_mode = 0;
		desc.m_unk0x44 = 1;
		desc.m_rect[0] = sVec2(0.0f, 0.0f);
		desc.m_rect[1] = sVec2(1.0f, 0.1f);
		desc.m_texture.m_uv[0] = sVec2(0.0f, 1.0f);
		desc.m_texture.m_uv[1] = sVec2(1.0f, 0.0f);
		desc.m_texture.m_page = -1;

		for (i = 0; i < 3; i++) {
			cOverlay* s = g_overlayManager.GetOverlay(&desc);
			s->SetVisibility(0);
			s->SetLayer(0);
			m_sprites[i] = s;
		}

		cSoundInterface* sound = (cSoundInterface*) cSoundInterface::GetSoundSystem(1);
		g_unk0x572bf0.m_unk0xd8 = 0;
		g_unk0x572bf0.m_unk0xf0 = 1;
		sound->SfxAddSound((sInitSoundEffect*) &g_unk0x572bf0, this, 0);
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
		tex.m_unk0x00 = gpRenderer->LoadTexture(g_unk0x548624, 0, -1, 1, 1);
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

	cSoundInterface* sound = (cSoundInterface*) cSoundInterface::GetSoundSystem(1);
	sound->VTable0x40(this);
	gpRenderer->UnloadTexture(m_texture, 1);
	g_unk0x67a318.FreeParticle(m_node);
}

// FUNCTION: LEGORACERS2 0x47e680
int cTriggerManager::UpdateObject(float p_dt)
{
	if (m_active != 0) {
		m_time = p_dt + m_time;
		float phase = FUN_inline_AbsBits(sinf(m_time * g_pi * 0.25f) * 0.05f) + m_phase;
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
void cTriggerManager::SetFFSoundPitch(float p_pitch)
{
	m_voice->VTable0x1c(p_pitch);
}
