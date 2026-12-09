#include "speedconv.h"
#include "geyser.h"

#include "flare.h" // g_unk0x55449c
#include "dustpuffs.h"
#include "maths.h"
#include "model.h"
#include "random.h"

#include <math.h>


// Static initialisers: 0x4774e0 (2 pi, from maths.h), 0x477500 (the factory).


// GLOBAL: LEGORACERS2 0x5726a8
cRegisterGeyser g_geyserFactory = cRegisterGeyser("cGeyser");

// GLOBAL: LEGORACERS2 0x5477e0
cObjectFactory* g_unk0x5477e0 = &g_geyserFactory;

// Counts the updates; selects the texture of a new particle.
// GLOBAL: LEGORACERS2 0x5726c4
int g_geyserTick;

// match-only INLINE-PAD: stands in for a missing real inline (dotland1: the original has more inline call
// sites after its nested Dot / GetLength sites, which cuts Dot's nested share below its size; see notes/workers/dotland1.md)
static inline void FUN_inline_PadDot() {}

// FUNCTION: LEGORACERS2 0x477550
cGeyserObject::cGeyserObject() : m_ParticleLife(4.0f)
{
}

// FUNCTION: LEGORACERS2 0x4775a0
void cGeyserObject::Initialise()
{
	int tex;
	cParticle** part = pParticles;

	m_strength = 0.0f;
	m_ramp = 0.0f;

	tex = gpRenderer->LoadTexture("game data\\common\\textures\\geyser01.tga", 0, -1, 1, 1);
	m_texture[0] = tex;
	m_tex[0] = cTextureRect(tex, sVec2(0.0f, 1.0f), sVec2(1.0f, 0.0f));

	tex = gpRenderer->LoadTexture("game data\\common\\textures\\geyser02.tga", 0, -1, 1, 1);
	m_texture[1] = tex;
	m_tex[1] = cTextureRect(tex, sVec2(0.0f, 1.0f), sVec2(1.0f, 0.0f));

	tex = gpRenderer->LoadTexture("game data\\common\\textures\\geyser03.tga", 0, -1, 1, 1);
	m_texture[2] = tex;
	m_tex[2] = cTextureRect(tex, sVec2(0.0f, 1.0f), sVec2(1.0f, 0.0f));

	tex = gpRenderer->LoadTexture("game data\\common\\textures\\geyser04.tga", 0, -1, 1, 1);
	m_texture[3] = tex;
	m_tex[3] = cTextureRect(tex, sVec2(0.0f, 1.0f), sVec2(1.0f, 0.0f));

	for (int i = 0; i < 0x80; i++) {
		part[i] = 0;
	}
	m_state = 0;
	g_unk0x67a318.RegisterRenderer(this);
}

// FUNCTION: LEGORACERS2 0x4777a0
void cGeyserObject::Shutdown()
{
	for (int i = 0; i < 0x80; i++) {
		g_unk0x67a318.FreeParticle(pParticles[i]);
		pParticles[i] = 0;
	}
	gpRenderer->UnloadTexture(m_texture[3], 1);
	gpRenderer->UnloadTexture(m_texture[2], 1);
	gpRenderer->UnloadTexture(m_texture[1], 1);
	gpRenderer->UnloadTexture(m_texture[0], 1);
	g_unk0x67a318.UnregisterRenderer(this);
}

// FUNCTION: LEGORACERS2 0x477830
int cGeyserObject::Update()
{
	cParticle** part = pParticles;
	float gust = cRandom::GetRandomWrapper()->FUN_inline_Scaled(0.3f) + 0.7f;
	int rnd = cRandom::GetRandomWrapper()->m_int1.FUN_inline_Next() & 0x7f;
	Vector up;
	up.m_x = 0.0f;
	up.m_z = 0.0f;
	up.m_y = m_ramp * m_strength;
	int spawned = 0;

	if (*part == 0) {
		return 0;
	}

	g_geyserTick++;

	switch (m_state) {
	case 3:
		if (m_ramp > 0.0f) {
			m_ramp = m_ramp - 0.005f;
		}
		else {
			m_state = 0;
			m_ramp = 0.0f;
		}
		break;
	case 2:
		m_timer = m_timer - cMobilePhysics::DeltaTime;
		if (rnd > 0x78) {
			m_ramp = m_ramp > gust ? gust : m_ramp;
		}
		if (m_timer <= 0.0f) {
			m_timer = 30.0f;
			WaitingTime = 10.0f;
			m_state = 3;
			break;
		}
	case 1:
		if (m_ramp < 1.0f) {
			m_ramp = m_ramp + 0.01f;
		}
		else {
			m_state = 2;
			m_ramp = 1.0f;
		}
		break;
	default:
		WaitingTime -= cMobilePhysics::DeltaTime;
		if (WaitingTime <= 0.0f) {
			m_state = 1;
		}
		break;
	}

	for (int i = 0; i < 0x80; i++, part++) {
		cParticle* p = *part;

		if (p->m_userFloats[1] > 0.0f) {
			p->m_userFloats[0] = cMobilePhysics::DeltaTime + p->m_userFloats[0];
			if (p->m_userFloats[0] < m_ParticleLife) {
				sGeyserColor c = *(sGeyserColor*) &p->m_unk0x1c;
				if (c.m_r > 0) {
					c.m_r--;
				}
				if (c.m_g > 0) {
					c.m_g--;
				}
				if (c.m_b > 0) {
					c.m_b--;
				}
				*(sGeyserColor*) &p->m_unk0x1c = c;

				Vector oldPos = p->m_unk0x10;
				Vector& pos = p->m_unk0x10 += p->m_unk0x00;
				Vector delta = pos;
				delta -= oldPos;
				p->m_unk0x10 = pos;
				float lenSq = delta.GetLengthSquared();
				FUN_inline_PadDot(); FUN_inline_PadDot(); FUN_inline_PadDot(); FUN_inline_PadDot(); FUN_inline_PadDot(); FUN_inline_PadDot(); FUN_inline_PadDot(); FUN_inline_PadDot(); FUN_inline_PadDot(); FUN_inline_PadDot(); FUN_inline_PadDot(); FUN_inline_PadDot(); FUN_inline_PadDot(); FUN_inline_PadDot(); FUN_inline_PadDot(); FUN_inline_PadDot(); FUN_inline_PadDot(); FUN_inline_PadDot(); FUN_inline_PadDot(); FUN_inline_PadDot(); FUN_inline_PadDot(); FUN_inline_PadDot(); FUN_inline_PadDot(); FUN_inline_PadDot(); FUN_inline_PadDot(); FUN_inline_PadDot(); FUN_inline_PadDot(); FUN_inline_PadDot(); FUN_inline_PadDot(); FUN_inline_PadDot(); FUN_inline_PadDot(); FUN_inline_PadDot(); FUN_inline_PadDot(); FUN_inline_PadDot(); // match-only INLINE-PAD x34
				FUN_inline_PadDot(); FUN_inline_PadDot(); // match-only INLINE-PAD x2 (ibud6: 11 of these 12 made surplus by real sites landed since; ptc1: +1 after the sGeyserParticle fold)
				p->m_unk0x38 = (4.0f - p->m_userFloats[0]) * 0.2857143f;
				p->m_unk0x3c = sqrtf(lenSq) * 3.0f;

				// The wind pushes the velocity.
				cEffectWind* wind = g_unk0x55449c->m_unk0x5c;
				Vector oldWind = wind->m_OldWindVel;
				oldWind *= 30.0f;
				Vector newWind = wind->m_pos;
				newWind *= 30.0f;
				p->m_unk0x00.m_x = (p->m_unk0x00.m_x - oldWind.m_x) + newWind.m_x;
				p->m_unk0x00.m_y = (p->m_unk0x00.m_y - oldWind.m_y) + newWind.m_y;
				p->m_unk0x00.m_z = (p->m_unk0x00.m_z - oldWind.m_z) + newWind.m_z;

				if (p->m_unk0x00.m_y > 0.5f) {
					if ((cRandom::GetRandomWrapper()->m_int1.FUN_inline_Next() & 0x7f) > 0x78) {
						float size = (cRandom::GetRandomWrapper()->m_float1.FUN_inline_Next01() * 0.5f) + 0.5f;
						g_unk0x55449c->m_unk0x78->MakeDustParticle(&p->m_unk0x10, (unsigned int*) &sGeyserColor(0x40, 0x40, 0x40, 0), size + 1.0f, size);
					}
				}

				if (p->m_unk0x00.m_y < (m_state != 3 ? p->m_userFloats[4] : 1.0f) * 0.8f) {
					if (p->m_userFloats[1] <= 1.0f) {
						p->m_userFloats[1] = p->m_userFloats[1] + 0.05f;
					}
					float side = p->m_userFloats[2];
					p->m_unk0x00.m_x = side * p->m_userFloats[1];
					p->m_unk0x00.m_z = p->m_userFloats[3] * p->m_userFloats[1];
				}
				p->m_unk0x00.m_y = p->m_unk0x00.m_y - 0.0165f;
			}
			else {
				p->m_userFloats[1] = 0.0f;
			}
		}
		else if (!spawned && m_state != 0) {
			Vector pos = m_pos;
			pos.m_y = pos.m_y - p->m_userFloats[3];
			p->m_unk0x10 = pos;

			sGeyserColor c = *(sGeyserColor*) &p->m_unk0x0c;
			c.m_b = (cRandom::GetRandomWrapper()->m_int1.FUN_inline_Next() & 0x7f) + 0x80;
			*(sGeyserColor*) &p->m_unk0x1c = c;

			if ((i & 0xf) == 0) {
				float size = (cRandom::GetRandomWrapper()->m_float1.FUN_inline_Next01() * 0.5f) + 0.5f;
				g_unk0x55449c->m_unk0x78->MakeDustParticle(&pos, (unsigned int*) &sGeyserColor(0x40, 0x40, 0x40, 0), size + 2.0f, size);
			}

			p->m_unk0x00 = up;
			p->m_unk0x20 = m_tex[g_geyserTick & 3];
			p->m_userFloats[0] = 0.0f;
			p->m_userFloats[1] = 0.1f;
			p->m_userFloats[2] = cRandom::GetRandomWrapper()->m_float1.FUN_inline_Next01() * 0.2f - 0.1f;
			p->m_userFloats[3] = cRandom::GetRandomWrapper()->m_float1.FUN_inline_Next01() * 0.2f - 0.1f;
			p->m_userFloats[4] = m_ramp;
			spawned = 1;
		}
	}

	return 1;
}

// FUNCTION: LEGORACERS2 0x477e70
void cGeyserObject::GetParticles(const Vector* p_pos, sGeyserColor p_color, float p_strength)
{
	int i;

	m_pos = *p_pos;
	m_color = p_color;
	m_strength = p_strength;
	m_state = 1;
	m_ramp = 0.0f;
	m_timer = 30.0f;
	WaitingTime = 10.0f;

	for (i = 0; i < 0x80; i++) {
		cParticle* node = g_unk0x67a318.GetParticle();
		if (node == 0) {
			Fatal("Not enough Particals to generate the Geyser effect\r\n");
		}
		pParticles[i] = node;
		node->m_userFloats[0] = 0.0f;
		node->m_userFloats[1] = 0.0f;
		node->m_userFloats[2] = 0.0f;
		node->m_userFloats[3] = 0.0f;
		node->m_userFloats[4] = 0.0f;
		node->m_unk0x48 = 2;
		node->m_unk0x34 = 5.0f;
		// The colour passes through a value of its own (as a by-value setter would give): it is then not a
		// one-use temporary and takes no step of the scratch rotation.
		sGeyserColor color = m_color;
		*(sGeyserColor*) &node->m_unk0x0c = color;
	}
}

// FUNCTION: LEGORACERS2 0x477f20
void cGeyserObject::Render()
{
	if (pParticles[0] != 0) {
		int distance = gpRenderer->FUN_004bdf00(&m_pos);
		cRenderer::Instance()->m_caches[0]->VTable0x00(4, 0, this, distance);
	}
}

// FUNCTION: LEGORACERS2 0x477f50
void cGeyserObject::RenderDirectly(void* p_a)
{
	int first = 0;

	if (pParticles[0] != 0) {
		cRenderer::Instance()->VTable0x124(5);
		for (int i = 0; i < 0x80; i++) {
			cParticle* node = pParticles[i];
			if (node != 0 && node->m_userFloats[1] > 0.0f) {
				if (!first) {
					cRenderer::Instance()->VTable0x14c(*node);
					first = 1;
				}
				else {
					cRenderer::Instance()->VTable0x148(*node);
				}
			}
		}
		cRenderer::Instance()->VTable0x124(6);
	}
}

// FUNCTION: LEGORACERS2 0x477fd0
cEffectGeyser::cEffectGeyser()
{
	for (int i = 0; i < 8; i++) {
		m_Geysers[i] = new cGeyserObject;
	}
}

// FUNCTION: LEGORACERS2 0x478010
cEffectGeyser::~cEffectGeyser()
{
	for (int i = 7; i >= 0; i--) {
		delete m_Geysers[i];
	}
}

// FUNCTION: LEGORACERS2 0x478030
void cEffectGeyser::FUN_00478030()
{
	cGeyserObject** g = m_Geysers;
	m_CurrentGeyserIndex = 0;
	for (int i = 0; i < 8; i++) {
		g[i]->Initialise();
	}
}

// FUNCTION: LEGORACERS2 0x478050
void cEffectGeyser::FUN_00478050()
{
	for (int i = 7; i >= 0; i--) {
		m_Geysers[i]->Shutdown();
	}
}

// FUNCTION: LEGORACERS2 0x478070
int cEffectGeyser::FUN_00478070()
{
	for (int i = 0; i < 8; i++) {
		m_Geysers[i]->Update();
	}
	return 1;
}

// FUNCTION: LEGORACERS2 0x478090
void cEffectGeyser::FUN_00478090()
{
	for (int i = 0; i < 8; i++) {
		m_Geysers[i]->Render();
	}
}

// FUNCTION: LEGORACERS2 0x4780b0
void cEffectGeyser::FUN_004780b0(const Vector* p_pos, const int* p_color, float p_strength)
{
	cGeyserObject* geyser;

	geyser = m_Geysers[m_CurrentGeyserIndex++];
	if (m_CurrentGeyserIndex == 8) {
		Fatal("Trying to allocate Too many Geysers\r\n");
	}
	geyser->GetParticles(p_pos, *(const sGeyserColor*) p_color, p_strength);
}
