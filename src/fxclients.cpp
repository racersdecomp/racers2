#include "fxclients.h"

#include "maths.h"

#include <math.h>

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

// FUNCTION: LEGORACERS2 0x471450
void cFxBurst::VTable0x00()
{
	sUnk0x67a318Node** node = m_nodes;
	for (int i = 0; i < m_count; i++, node++) {
		*node = 0;
	}

	m_count = 0;
}

// FUNCTION: LEGORACERS2 0x471480
void cFxBurst::VTable0x14()
{
	sUnk0x67a318Node** node = m_nodes;
	for (int i = 0; i < m_count; i++, node++) {
		g_unk0x67a318.FUN_004bd590(*node);
		*node = 0;
	}

	m_count = 0;
}

// FUNCTION: LEGORACERS2 0x4714d0
int cFxBurst::VTable0x04()
{
	m_time = m_time + 1.0f;
	if (m_time >= m_duration) {
		sUnk0x67a318Node** freeNode = m_nodes;
		for (int j = 0; j < m_count; j++, freeNode++) {
			g_unk0x67a318.FUN_004bd590(*freeNode);
			*freeNode = 0;
		}

		m_count = 0;
		return 0;
	}

	for (int i = 0; i < m_count; i++) {
		sUnk0x67a318Node* node = m_nodes[i];
		node->m_unk0x10.m_x += node->m_unk0x00.m_x;
		node->m_unk0x10.m_y = node->m_unk0x00.m_y + node->m_unk0x10.m_y;
		node->m_unk0x10.m_z = node->m_unk0x00.m_z + node->m_unk0x10.m_z;
		node = m_nodes[i];
		node->m_unk0x00.m_x = node->m_unk0x00.m_x * 0.99f;
		node->m_unk0x00.m_y = node->m_unk0x00.m_y * 0.99f;
		node->m_unk0x00.m_z = node->m_unk0x00.m_z * 0.99f;
		node = m_nodes[i];
		float y = node->m_unk0x00.m_y - 0.0005f;
		*(volatile int*) &node->m_unk0x00.m_x = *(volatile int*) &node->m_unk0x00.m_x;
		*(volatile int*) &node->m_unk0x00.m_z = *(volatile int*) &node->m_unk0x00.m_z;
		node->m_unk0x00.m_y = y;
	}

	m_phase = m_phaseStep + m_phase;
	return 1;
}

// FUNCTION: LEGORACERS2 0x4715d0
void cFxBurst::VTable0x08()
{
	if (m_count > 0) {
		sVec3 delta = m_pos;
		sUnk0x67a318Node* node = m_nodes[0];
		delta -= node->m_unk0x10;
		float size = node->m_unk0x3c < node->m_unk0x38 ? node->m_unk0x38 : node->m_unk0x3c;
		float radius = -(sqrt(delta.m_z * delta.m_z + delta.m_y * delta.m_y + delta.m_x * delta.m_x) + size);
		cFrustum* frustum = &g_unk0x679ef0->m_frustum;
		for (sVec3* normal = frustum->m_normals; normal < frustum->m_normalsEnd; normal++) {
			sVec3* point = normal + 6;
			float dist = (m_pos.m_x - point->m_x) * normal->m_x;
			dist += (m_pos.m_y - point->m_y) * normal->m_y;
			dist += (m_pos.m_z - point->m_z) * normal->m_z;
			if (dist <= radius) {
				return;
			}
		}

		int key = ((cUnk0x549dfcView*) g_unk0x549dfc)->FUN_004bdf00(&m_pos);
		((cUnk0x549dfcView*) g_unk0x549dfc)->m_unk0x7c->VTable0x00(4, 0, (sModelMesh*) this, key);
	}
}

// STUB: LEGORACERS2 0x4716e0
void cFxBurst::VTable0x0c(int p_a)
{
}

// FUNCTION: LEGORACERS2 0x471b80
void cFxTrail::VTable0x00()
{
	for (int i = 0; i < 24; i++) {
		sFxTrailEntry* entry = &m_entries[i];
		entry->m_unk0x08 = -1;
		entry->m_unk0x1c = 0;
		entry->m_unk0x34 = 1.0f;
		entry->m_unk0x4c = 0.0f;
		entry->m_unk0x64 = 1.0f;
		entry->m_unk0x20 = 0;
		entry->m_unk0x38 = 0.0f;
		entry->m_unk0x50 = 1.0f;
		entry->m_unk0x68 = 1.0f;
		entry->m_unk0x00 = 4;
	}
}

// FUNCTION: LEGORACERS2 0x471bc0
int cFxTrail::VTable0x04()
{
	m_unk0xa94 = m_unk0xaa0 + m_unk0xa94;
	m_unk0xaac += m_unk0xab0;
	m_unk0xaa4 = m_unk0xaa8 + m_unk0xaa4;
	if (m_unk0xaac >= m_unk0xab4) {
		m_unk0xaac -= m_unk0xab4;
	}

	if (m_unk0xa94 >= m_unk0xa98) {
		return 0;
	}

	return 1;
}

// STUB: LEGORACERS2 0x471c30
void cFxTrail::VTable0x08()
{
}

// FUNCTION: LEGORACERS2 0x472110
void cFxHosted::VTable0x00()
{
	for (int i = 0; i < 110; i++) {
		m_nodes[i] = 0;
	}
}

// FUNCTION: LEGORACERS2 0x472120
void cFxHosted::VTable0x14()
{
	for (int i = 0; i < 110; i++) {
		g_unk0x67a318.FUN_004bd590(m_nodes[i]);
		m_nodes[i] = 0;
	}

	unsigned int* flags = &m_host->m_flags;
	if ((*flags & 1) != 1) {
		*flags = (*flags & 0xfffffffe) ^ 1;
	}

	m_host->FUN_004a2f10();
	cFxHost* host = m_host;
	host->m_unk0x180 = 0;
	host->m_unk0x184 = 0;
	flags = &m_host->m_flags;
	*flags = *flags | 0x400000;
	FUN_00472c80(0);
}

// FUNCTION: LEGORACERS2 0x472490
void cFxHosted::VTable0x08()
{
	int key = ((cUnk0x549dfcView*) g_unk0x549dfc)->FUN_004bdf00(m_host->m_part.VTable0x14());
	((cUnk0x549dfcView*) g_unk0x549dfc)->m_unk0x7c->VTable0x00(4, 0, (sModelMesh*) this, key);
}

// FUNCTION: LEGORACERS2 0x4725a0
void cFxHosted::VTable0x10()
{
	for (int i = 0; i < 110; i++) {
		g_unk0x67a318.FUN_004bd590(m_nodes[i]);
		m_nodes[i] = 0;
	}
}

// FUNCTION: LEGORACERS2 0x472c80
void cFxHosted::FUN_00472c80(int p_a)
{
	cFxHost* host = m_host;
	int id = host->m_unk0x60;
	unsigned int flags = host->m_flags;
	if (p_a == 1) {
		if ((flags & 8) != 0) {
			host->m_flags = flags & 0xfffffff7;
			host->m_flags = (flags & 0xfffffff7) | 0x2000000;
		}

		unsigned int* ptr = &m_host->m_flags;
		flags = *ptr;
		if ((flags & 4) != 0) {
			*ptr = flags & 0xfffffffb;
		}

		ptr = &m_host->m_flags;
		flags = *ptr;
		if ((flags & 2) != 0) {
			*ptr = flags & 0xfffffffd;
		}

		FUN_004b9850(id);
		host = m_host;
		host->m_unk0x180 = 0;
		host->m_unk0x184 = 0;
		return;
	}

	if ((flags & 8) != 8) {
		host->m_flags = flags | 8;
	}

	unsigned int* ptr = &m_host->m_flags;
	flags = *ptr;
	if ((flags & 4) != 4) {
		*ptr = flags | 4;
	}

	ptr = &m_host->m_flags;
	flags = *ptr;
	if ((flags & 2) != 2) {
		*ptr = flags | 2;
	}

	FUN_004b9830((cUnk0x4d7eb0*) id);
}
