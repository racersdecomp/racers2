#include "speedconv.h"
#include "starfx.h"

// Static initialiser: 0x47a9d0 (2 pi, from maths.h).

// FUNCTION: LEGORACERS2 0x47a9e0
void cEffectSparkles::Initialise()
{
	m_tex = ((cRendererView*) gpRenderer)->LoadTexture("game data\\common\\effects\\common\\textures\\star.tga", 0, -1, 1, 1);
	m_count = 0;
}

// FUNCTION: LEGORACERS2 0x47aa10
void cEffectSparkles::Shutdown()
{
	cParticle** node = m_nodes;
	for (int i = m_count; i > 0; i--, node++) {
		g_unk0x67a318.FreeParticle(*node);
	}
	m_count = 0;
	((cRendererView*) gpRenderer)->UnloadTexture(m_tex, 1);
}

// FUNCTION: LEGORACERS2 0x47aa60
int cEffectSparkles::Update()
{
	int i = 0;
	cParticle** slot = m_nodes;
	if (m_count > 0) {
		do {
			cParticle* node = *slot;
			float age = *(float*) &g_unk0x5790d0 + *(float*) &node->m_unk0x4c;
			*(float*) &node->m_unk0x4c = age;
			if (age > 0.5f) {
				m_count--;
				*slot = m_nodes[m_count];
				g_unk0x67a318.FreeParticle(node);
			}
			else {
				float intensity;
				if (age < 0.1f) {
					intensity = age * 10.0f;
				}
				else {
					intensity = (0.4f - (age - 0.1f)) * 2.5f;
				}
				sStarColor colour;
				*(unsigned int*) &colour = 0xfffae01e;
				unsigned int alpha = FloatToInt(intensity * 255.0f);
				if ((alpha & 0x80000000) != 0) {
					alpha = 0;
				}
				else if (alpha > 0xff) {
					alpha = 0xff;
				}
				colour.m_r = (unsigned char) ((colour.m_r * alpha) >> 8);
				colour.m_g = (unsigned char) ((colour.m_g * alpha) >> 8);
				colour.m_b = (unsigned char) ((colour.m_b * alpha) >> 8);
				colour.m_a = (unsigned char) ((colour.m_a * alpha) >> 8);
				*(sStarColor*) &node->m_unk0x1c = colour;
				Vector& pos = node->m_unk0x10;
				pos.m_x = pos.m_x + node->m_unk0x00.m_x;
				pos.m_y = node->m_unk0x00.m_y + pos.m_y;
				pos.m_z = node->m_unk0x00.m_z + pos.m_z;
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
		((cRendererView*) gpRenderer)->m_drawer->VTable0x00(4, 0, this, 0);
	}
}

// FUNCTION: LEGORACERS2 0x47abc0
void cEffectSparkles::RenderDirectly(int)
{
	cParticle** slot = m_nodes;
	((cRendererView*) gpRenderer)->VTable0x124(5);
	cParticle* node = *slot;
	((cRendererView*) gpRenderer)->VTable0x144(node->m_unk0x20.m_unk0x00, node->m_unk0x48, node->FUN_inline_GetXSize(), node->FUN_inline_GetMaxSize());
	for (int i = m_count; i > 0; i--, slot++) {
		((cRendererView*) gpRenderer)->VTable0x148(*slot);
	}
	((cRendererView*) gpRenderer)->VTable0x124(6);
}

// FUNCTION: LEGORACERS2 0x47ac40
void cEffectSparkles::StartSparkle(const Vector* p_pos)
{
	if (((cRendererView*) gpRenderer)->m_unk0x4d0 > 3 && m_count != 500) {
		cParticle* node = g_unk0x67a318.GetParticle();
		if (node) {
			m_nodes[m_count] = node;
			m_count++;
			node->m_unk0x1c = 0xfffae01e;
			node->m_unk0x48 = 2;
			node->m_unk0x10 = *p_pos;
			node->m_unk0x34 = 0.1f;
			node->m_unk0x00 = FUN_inline_Vec3(0.0f, 0.01f, 0.0f);
			node->m_unk0x38 = 0.2f;
			node->m_unk0x3c = 0.2f;
			sUnk0x67a318Pair uv0 = FUN_inline_Pair(0.0f, 1.0f);
			sUnk0x67a318Pair uv1 = FUN_inline_Pair(1.0f, 0.0f);
			sStarTex tex;
			tex.m_unk0x00 = m_tex;
			tex.m_unk0x04[0] = uv0;
			tex.m_unk0x04[1] = uv1;
			*(sStarTex*) &node->m_unk0x20 = tex;
			node->m_unk0x4c = 0;
		}
	}
}
