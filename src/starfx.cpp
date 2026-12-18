#include "speedconv.h"
#include "starfx.h"
#include "renderer.h"

// Static initialiser: 0x47a9d0 (2 pi, from maths.h).

// FUNCTION: LEGORACERS2 0x47a9e0
void cEffectSparkles::Initialise()
{
	m_tex = gpRenderer->LoadTexture("game data\\common\\effects\\common\\textures\\star.tga", tMapTypeBase, -1, 1, 1);
	m_count = 0;
}

// FUNCTION: LEGORACERS2 0x47aa10
void cEffectSparkles::Shutdown()
{
	cParticle** node = m_nodes;
	for (int i = m_count; i > 0; i--, node++) {
		gParticleManager.FreeParticle(*node);
	}
	m_count = 0;
	gpRenderer->UnloadTexture(m_tex, 1);
}

// FUNCTION: LEGORACERS2 0x47aa60
int cEffectSparkles::Update()
{
	int i = 0;
	cParticle** slot = m_nodes;
	if (m_count > 0) {
		do {
			cParticle* node = *slot;
			float age = cAtomPhysics::PhysicsDeltaTime + node->m_userFloats[0];
			node->m_userFloats[0] = age;
			if (age > 0.5f) {
				m_count--;
				*slot = m_nodes[m_count];
				gParticleManager.FreeParticle(node);
			}
			else {
				float intensity;
				if (age < 0.1f) {
					intensity = age * 10.0f;
				}
				else {
					intensity = (0.4f - (age - 0.1f)) * 2.5f;
				}
				cBGRA colour(0xfffae01e);
				unsigned int alpha = FloatToInt(intensity * 255.0f);
				if ((alpha & 0x80000000) != 0) {
					alpha = 0;
				}
				else if (alpha > 0xff) {
					alpha = 0xff;
				}
				colour.m_red = (unsigned char) ((colour.m_red * alpha) >> 8);
				colour.m_green = (unsigned char) ((colour.m_green * alpha) >> 8);
				colour.m_blue = (unsigned char) ((colour.m_blue * alpha) >> 8);
				colour.m_alpha = (unsigned char) ((colour.m_alpha * alpha) >> 8);
				node->m_colour = colour;
				Vector& pos = node->GetPosition(); // UNSURE-REF: reference local reproduces original order; author intent unverified
				pos.m_x = pos.m_x + node->GetVelocity().m_x;
				pos.m_y = node->GetVelocity().m_y + pos.m_y;
				pos.m_z = node->GetVelocity().m_z + pos.m_z;
				slot++;
			}
			i++;
		} while (i < m_count);
	}
	return 1;
}

// FUNCTION: LEGORACERS2 0x47aba0
void cEffectSparkles::Render()
{
	if (m_count > 0) {
		gpRenderer->m_caches[0]->Add(tEffectRenderer, 0, this, 0);
	}
}

// FUNCTION: LEGORACERS2 0x47abc0
void cEffectSparkles::RenderDirectly(void*)
{
	cParticle** slot = m_nodes;
	gpRenderer->SetRenderPipeline(tParticleRendering);
	cParticle* node = *slot;
	gpRenderer->SetupParticleRendering(node->m_texture.m_page, node->m_transparency, node->FUN_inline_GetXSize(), node->FUN_inline_GetMaxSize());
	for (int i = m_count; i > 0; i--, slot++) {
		gpRenderer->RenderParticle(**slot);
	}
	gpRenderer->SetRenderPipeline(tUndoParticleRendering);
}

// FUNCTION: LEGORACERS2 0x47ac40
void cEffectSparkles::StartSparkle(Vector& p_pos)
{
	if (gpRenderer->m_detailLevel > 3 && m_count != 500) {
		cParticle* node = gParticleManager.GetParticle();
		if (node) {
			m_nodes[m_count] = node;
			m_count++;
			node->m_colour = cBGRA(0xfffae01e);
			node->m_transparency = tAdditiveColour;
			node->GetPosition() = p_pos;
			node->m_maxSize = 0.1f;
			node->GetVelocity() = Vector(0.0f, 0.01f, 0.0f);
			node->m_xSize = 0.2f;
			node->m_ySize = 0.2f;
			cTextureUV uv0(0.0f, 1.0f);
			cTextureUV uv1(1.0f, 0.0f);
			cTextureRect tex;
			tex.m_page = m_tex;
			tex.m_uv[0] = uv0;
			tex.m_uv[1] = uv1;
			node->m_texture = tex;
			node->m_userFloats[0] = 0.0f;
		}
	}
}
