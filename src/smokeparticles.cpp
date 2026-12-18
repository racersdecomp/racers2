#include "speedconv.h"
#include "smokeparticles.h"

#include "boulderspitter.h"
#include "flare.h" // gTheGameManager.m_pEffectsManager
#include "mathmacros.h"
#include "random.h"

#include <math.h>

// Static initialisers: 0x4700f0/0x470100 (2 pi, from maths.h).


// FUNCTION: LEGORACERS2 0x470110
void cEffectCarSmoke::Initialise()
{
	m_texture = gpRenderer->LoadTexture("game data\\common\\effects\\common\\textures\\smoke1.tga", tMapTypeBase, -1, 1, 1);
	m_count = 0;
}

// FUNCTION: LEGORACERS2 0x470140
void cEffectCarSmoke::Shutdown()
{
	cParticle** slot = m_particles;
	for (int i = m_count; i > 0; i--) {
		gParticleManager.FreeParticle(*slot);
		*slot = 0;
		slot++;
	}

	m_count = 0;
	gpRenderer->UnloadTexture(m_texture, 1);
}

// FUNCTION: LEGORACERS2 0x470190
int cEffectCarSmoke::Update()
{
	cEffectWind* camera = gTheGameManager.m_pEffectsManager->m_pFXWind;
	Vector oldPos = camera->GetOldWindVel();
	Vector newPos = camera->GetWindVel();

	cParticle** slot = m_particles;
	for (int i = 0; i < m_count; i++) {
		cParticle* node = *slot;

		Vector d = node->GetVelocity();
		float grownA = node->FUN_inline_GetXSize() + 0.005f;
		float grownB = node->m_ySize + 0.005f;
		node->m_xSize = grownA;
		node->m_ySize = grownB;
		d -= oldPos;
		d += newPos;
		node->GetVelocity() = d;

		if (node->m_userInts[2] == tSmokePhaseDelayed) {
			node->m_userFloats[0] = node->m_userFloats[0] - cAtomPhysics::PhysicsDeltaTime;
			if (node->m_userFloats[0] <= 0.0f) {
				node->m_userInts[2] = tSmokePhaseDying;
				node->m_userFloats[0] = node->m_userFloats[1];
			}
		}
		else if (node->m_userInts[2] == tSmokePhaseDying) {
			float t = node->m_userFloats[0] - cAtomPhysics::PhysicsDeltaTime;
			node->m_userFloats[0] = t;
			if (t <= 0.0f) {
				m_count--;
				*slot = m_particles[m_count];
				gParticleManager.FreeParticle(node);
				continue;
			}

			cBGRA c = node->GetColourStore();
			float scaled = (t / node->m_userFloats[1]) * 255.0f;
			int a;
			__asm fld scaled
			__asm fistp a
			unsigned int alpha = a;
			if (alpha & 0x80000000) {
				alpha = 0;
			}
			else if (alpha > 0xff) {
				alpha = 0xff;
			}

			c.m_red = (c.m_red * alpha) >> 8;
			c.m_green = (c.m_green * alpha) >> 8;
			c.m_blue = (c.m_blue * alpha) >> 8;
			c.m_alpha = (c.m_alpha * alpha) >> 8;
			node->m_colour = c;
		}

		slot++;
		node->GetPosition().m_x = node->GetVelocity().m_x + node->GetPosition().m_x;
		node->GetPosition().m_y = node->GetVelocity().m_y + node->GetPosition().m_y;
		node->GetPosition().m_z = node->GetVelocity().m_z + node->GetPosition().m_z;
	}

	return 1;
}

// FUNCTION: LEGORACERS2 0x470390
void cEffectCarSmoke::Render()
{
	if (m_count != 0) {
		gpRenderer->m_caches[0]->Add(tEffectRenderer, 0, this, 0);
	}
}

// FUNCTION: LEGORACERS2 0x4703b0
void cEffectCarSmoke::RenderDirectly(void* p_a)
{
	cParticle** slot = m_particles;

	gpRenderer->SetRenderPipeline(tParticleRendering);
	cParticle* first = *slot;
	gpRenderer->SetupParticleRendering(first->m_texture.m_page, first->m_transparency, first->FUN_inline_GetXSize(), first->FUN_inline_GetMaxSize());

	for (int i = 0; i < m_count; i++, slot++) {
		gpRenderer->RenderParticle(**slot);
	}

	gpRenderer->SetRenderPipeline(tUndoParticleRendering);
}

// FUNCTION: LEGORACERS2 0x470430
int cEffectCarSmoke::StartSmokeParticle(Vector& p_pos, float p_life, unsigned int p_color)
{
	int count = m_count;
	if (count == 0x100) {
		return 0;
	}

	cParticle* node = gParticleManager.GetParticle();
	if (node == 0) {
		return 0;
	}

	m_particles[m_count] = node;
	m_count++;

	cRandom* random = cRandom::GetRandomWrapper();
	// Two statements: in one expression c2 folds r * 0.5f + 0.5f into (r + 1) * 0.5f.
	float size = random->FUN_inline_Scaled(0.5f);
	size += 0.5f;
	node->m_colour = cBGRA(p_color);
	node->m_colourStore = cBGRA(p_color);
	node->m_transparency = tAdditiveColour;
	node->GetPosition() = p_pos;
	node->m_xSize = size;
	node->m_ySize = size;
	node->m_maxSize = 1.0f / 3.0f;

	node->m_texture = cTextureRect(m_texture, cTextureUV(0.0f, 1.0f), cTextureUV(1.0f, 0.0f));

	cEffectsManager* effects = gTheGameManager.m_pEffectsManager;
	Vector* offset = effects->m_pFXWind->GetGust(3.0f);
	Vector v = *offset;
	v.m_y = v.m_y + 0.01f;
	node->GetVelocity() = v;

	if (p_life == 0.0f) {
		float r = cRandom::GetRandomWrapper()->m_float1.FUN_inline_Next01();
		node->m_userFloats[1] = 3.0f;
		node->m_userInts[2] = tSmokePhaseDying;
		node->m_userFloats[0] = r * 4.0f + 2.0f;
		return 1;
	}

	node->m_userFloats[1] = p_life;
	float half = p_life * 0.5f;
	float r = cRandom::GetRandomWrapper()->m_float1.FUN_inline_Next01();
	node->m_userInts[2] = tSmokePhaseDying;
	float t = r * half;
	node->m_userFloats[0] = t + half;
	return 1;
}

// FUNCTION: LEGORACERS2 0x470630
void cEffectCarSmoke::MakeSmokeCloud(Vector& p_center)
{
	float angle = 0.0f;
	float step = (g_pi + g_pi) * 0.015625f;
	for (int i = 0x40; i != 0; i--) {
		Vector pos = p_center;
		pos.m_x = sinf(angle) * 3.0f + pos.m_x;
		pos.m_z = cosf(angle) * 3.0f + pos.m_z;
		StartSmokeParticle(pos, 0.0f, 0x7f7f7f7f);
		angle = step + angle;
	}
}

// FUNCTION: LEGORACERS2 0x4706d0
int cEffectCarSmoke::MakeSmokeMask(Vector& p_pos, float p_life, unsigned int p_color)
{
	return StartSmokeParticle(p_pos, p_life, p_color);
}
