#include "fxclients.h"

#include "maths.h"

// Compiler-generated: the maths.h 2 pi initialiser pair (0x471160 thunk, 0x471170).

// FUNCTION: LEGORACERS2 0x471190
void cFxFlipbook::VTable0x14()
{
	g_unk0x67a318.FUN_004bd590(m_node);
	m_node = 0;
}

// FUNCTION: LEGORACERS2 0x4711b0
int cFxFlipbook::VTable0x04()
{
	sFxTex tex;
	tex.m_tex = 0;
	sUnk0x67a318Node* node = m_node;
	if (node == 0) {
		return 0;
	}

	m_age++;
	if (m_age == m_life) {
		g_unk0x67a318.FUN_004bd590(node);
		m_node = 0;
		return 0;
	}

	m_phase += m_step;
	if (m_phase >= m_limit) {
		m_phase -= m_limit;
	}

	tex.m_tex = m_tex;
	tex.m_u0 = (float) ((m_phase >> 16) & 3) * 0.25f;
	tex.m_v0 = 1.0f - (float) (m_phase >> 18) * 0.25f;
	tex.m_u1 = tex.m_u0 + 0.25f;
	tex.m_v1 = tex.m_v0 - 0.25f;
	*(sFxTex*) &node->m_unk0x20 = tex;
	return 1;
}

// FUNCTION: LEGORACERS2 0x471280
void cFxFlipbook::VTable0x08()
{
	if (m_node != 0) {
		int key = ((cUnk0x549dfcView*) g_unk0x549dfc)->FUN_004bdf00(&m_pos);
		((cUnk0x549dfcView*) g_unk0x549dfc)->m_unk0x7c->VTable0x00(2, 0, (sModelMesh*) m_node, key);
	}
}
