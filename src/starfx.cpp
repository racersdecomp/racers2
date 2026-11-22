#include "starfx.h"

// Static initialiser: 0x47a9d0 (2 pi, from maths.h).

// FUNCTION: LEGORACERS2 0x47a9e0
void cEffectSparkles::Initialise()
{
	m_tex = ((cRendererView*) gpRenderer)->FUN_004c0b70("game data\\common\\effects\\common\\textures\\star.tga", 0, -1, 1, 1);
	m_count = 0;
}

// FUNCTION: LEGORACERS2 0x47aa10
void cEffectSparkles::VTable0x10()
{
	sUnk0x67a318Node** p = m_nodes;
	for (int i = m_count; i > 0; i--, p++) {
		g_unk0x67a318.FUN_004bd590(*p);
	}
	m_count = 0;
	((cRendererView*) gpRenderer)->FUN_004c0ee0(m_tex, 1);
}

// FUNCTION: LEGORACERS2 0x47aa60
int cEffectSparkles::VTable0x04()
{
	int i = 0;
	sUnk0x67a318Node** p = m_nodes;
	if (m_count > 0) {
		do {
			sUnk0x67a318Node* n = *p;
			float t = *(float*) &g_unk0x5790d0 + *(float*) &n->m_unk0x4c;
			*(float*) &n->m_unk0x4c = t;
			if (t > 0.5f) {
				m_count--;
				*p = m_nodes[m_count];
				g_unk0x67a318.FUN_004bd590(n);
			}
			else {
				float f;
				if (t < 0.1f) {
					f = t * 10.0f;
				}
				else {
					f = (0.4f - (t - 0.1f)) * 2.5f;
				}
				sStarColor c;
				*(unsigned int*) &c = 0xfffae01e;
				unsigned int u = FUN_inline_FloatToInt(f * 255.0f);
				if ((u & 0x80000000) != 0) {
					u = 0;
				}
				else if (u > 0xff) {
					u = 0xff;
				}
				c.m_r = (unsigned char) ((c.m_r * u) >> 8);
				c.m_g = (unsigned char) ((c.m_g * u) >> 8);
				c.m_b = (unsigned char) ((c.m_b * u) >> 8);
				c.m_a = (unsigned char) ((c.m_a * u) >> 8);
				*(sStarColor*) &n->m_unk0x1c = c;
				sVec3& pos = n->m_unk0x10;
				pos.m_x = pos.m_x + n->m_unk0x00.m_x;
				pos.m_y = n->m_unk0x00.m_y + pos.m_y;
				pos.m_z = n->m_unk0x00.m_z + pos.m_z;
				p++;
			}
			i++;
		} while (i < m_count);
	}
	return 1;
}

// FUNCTION: LEGORACERS2 0x47aba0
void cEffectSparkles::VTable0x08()
{
	if (m_count > 0) {
		((cRendererView*) gpRenderer)->m_drawer->VTable0x00(4, 0, this, 0);
	}
}

// FUNCTION: LEGORACERS2 0x47abc0
void cEffectSparkles::VTable0x0c(int)
{
	sUnk0x67a318Node** p = m_nodes;
	((cRendererView*) gpRenderer)->VTable0x124(5);
	sUnk0x67a318Node* n = *p;
	FUN_inline_SetSpriteState(n->m_unk0x20.m_unk0x00, n->m_unk0x48, n->m_unk0x38, n->m_unk0x34);
	for (int i = m_count; i > 0; i--, p++) {
		((cRendererView*) gpRenderer)->VTable0x148(*p);
	}
	((cRendererView*) gpRenderer)->VTable0x124(6);
}

// FUNCTION: LEGORACERS2 0x47ac40
void cEffectSparkles::FUN_0047ac40(const sVec3* p_pos)
{
	if (((cRendererView*) gpRenderer)->m_unk0x4d0 > 3 && m_count != 500) {
		sUnk0x67a318Node* n = g_unk0x67a318.FUN_004bd4f0();
		if (n) {
			m_nodes[m_count] = n;
			m_count++;
			n->m_unk0x1c = 0xfffae01e;
			n->m_unk0x48 = 2;
			n->m_unk0x10 = *p_pos;
			n->m_unk0x34 = 0.1f;
			n->m_unk0x00 = FUN_inline_Vec3(0.0f, 0.01f, 0.0f);
			n->m_unk0x38 = 0.2f;
			n->m_unk0x3c = 0.2f;
			sUnk0x67a318Pair a = FUN_inline_Pair(0.0f, 1.0f);
			sUnk0x67a318Pair b = FUN_inline_Pair(1.0f, 0.0f);
			sStarTex t;
			t.m_unk0x00 = m_tex;
			t.m_unk0x04[0] = a;
			t.m_unk0x04[1] = b;
			*(sStarTex*) &n->m_unk0x20 = t;
			n->m_unk0x4c = 0;
		}
	}
}
