#include "menuscreens.h"

#include "maths.h"

#include <stdio.h>

// Compilation unit 0x426410 - 0x4267a0. It starts with the maths.h 2 pi initialiser
// (0x426410 / 0x426420).

// GLOBAL: LEGORACERS2 0x561a28
static char g_unk0x561a28[8];

// GLOBAL: LEGORACERS2 0x530488
static const float k_unk0x530488 = 0.05f;

// GLOBAL: LEGORACERS2 0x53048c
static const float k_unk0x53048c = 0.15f;

// GLOBAL: LEGORACERS2 0x530490
static const float k_unk0x530490 = 0.2f;

// GLOBAL: LEGORACERS2 0x530494
static const float k_unk0x530494 = 1.0f;

static inline void SetPoint(sPoint2* p_p, sVec2 p_v)
{
	p_p->m_x = p_v.m_x;
	p_p->m_y = p_v.m_y;
}

// FUNCTION: LEGORACERS2 0x426430
cMenuPair::cMenuPair() : cMenuItem(-1)
{
	for (int i = 0; i < 6; i++) {
		m_texts[i] = 0;
	}
}

// FUNCTION: LEGORACERS2 0x426460
void cMenuPair::FUN_00426460(int p_id, sVec2* p_pos)
{
	FUN_00419740();
	int i = 0;
	m_id = p_id;
	sMenuTextDesc desc;
	desc.m_color = 0xffffffff;
	desc.m_flags = 0;
	desc.m_scale = 1.0f;
	desc.m_speed = 0;
	desc.m_viewport = 0;
	desc.m_clip[0] = sVec2(0.0f, 0.0f);
	desc.m_clip[1] = sVec2(1.0f, 1.0f);
	desc.m_font = m_font;
	desc.m_layer = 9;
	switch (g_unk0x53e3c0->m_unk0x08) {
	case 2: {
		sVec2 pos = *p_pos;
		m_texts[0] = g_overlayManager.FUN_004b3470((sOverlayTextDesc*) &desc, -1);
		m_texts[0]->FUN_004b3e50(k_unk0x530494);
		int id;
		if (g_unk0x53e3c0->m_unk0x1a70[0] < g_unk0x53e3c0->m_unk0x1a6c) {
			id = 0x143;
		}
		else {
			id = 0x142;
		}
		m_texts[0]->FUN_004b3b10(id, 1, 0);
		m_texts[0]->FUN_004b3d40(&pos, -1);
		cOverlayText** text = &m_texts[1];
		do {
			pos.m_y = k_unk0x530488 + pos.m_y;
			pos.m_x = p_pos->m_x - k_unk0x53048c;
			*text = g_overlayManager.FUN_004b3470((sOverlayTextDesc*) &desc, -1);
			(*text)->FUN_004b3e50(k_unk0x530494);
			(*text)->FUN_004b3980(g_unk0x53e3bc->m_controls.m_names[i].m_chars, 1, 0);
			(*text)->FUN_004b3d40(&pos, -1);
			pos.m_x = k_unk0x530490 + p_pos->m_x;
			text++;
			*text = g_overlayManager.FUN_004b3470((sOverlayTextDesc*) &desc, -1);
			(*text)->FUN_004b3e50(k_unk0x530494);
			int n;
			if (i == 0) {
				n = g_unk0x53e3c0->m_unk0x1a70[1];
			}
			else {
				n = g_unk0x53e3c0->m_unk0x1a70[0] - g_unk0x53e3c0->m_unk0x1a70[1];
			}
			sprintf(g_unk0x561a28, "%d", n);
			(*text)->FUN_004b3b70(g_unk0x561a28, 4, 0);
			(*text)->FUN_004b3d40(&pos, -1);
			text++;
			i++;
		} while (i < 2);
		break;
	}
	}
	VTable0x00();
}

// FUNCTION: LEGORACERS2 0x426660
void cMenuPair::VTable0x0c()
{
	cOverlayText** text = &m_texts[5];
	int i = 6;
	do {
		if (*text) {
			(*text)->FUN_004b3920();
			*text = 0;
		}
		text--;
		i--;
	} while (i);
	cMenuItem::VTable0x0c();
}

// FUNCTION: LEGORACERS2 0x426690
void cMenuPair::VTable0x14(const sVec2* p_min, const sVec2* p_max)
{
	cMenuItem::VTable0x14(p_min, p_max);
	cOverlayText** text = m_texts;
	int i = 6;
	do {
		if (*text) {
			(*text)->FUN_004b3ee0(p_min, p_max);
		}
		text++;
		i--;
	} while (i);
}

// FUNCTION: LEGORACERS2 0x4266d0
void cMenuPair::VTable0x00()
{
	m_boundsMin = sVec2(1.0f, 1.0f);
	m_boundsMax = sVec2(0.0f, 0.0f);
	sPoint2 min;
	sPoint2 max;
	cOverlayText** text = m_texts;
	int i = 6;
	do {
		if (*text && (*text)->m_text[0] != 0) {
			(*text)->FUN_004b3f30((sVec2*) &min, (sVec2*) &max);
			if (min.m_x < m_boundsMin.m_x) {
				m_boundsMin.m_x = min.m_x;
			}
			if (min.m_y < m_boundsMin.m_y) {
				m_boundsMin.m_y = min.m_y;
			}
			if (max.m_x > m_boundsMax.m_x) {
				m_boundsMax.m_x = max.m_x;
			}
			if (max.m_y > m_boundsMax.m_y) {
				m_boundsMax.m_y = max.m_y;
			}
		}
		text++;
		i--;
	} while (i);
}
