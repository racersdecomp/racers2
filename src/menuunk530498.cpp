#include "speedconv.h"
#include "menuscreens.h"

#include "maths.h"
#include "gamemanager.h"
#include "terrain.h"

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

// FUNCTION: LEGORACERS2 0x426430
cPostRaceInfo::cPostRaceInfo() : cMenuItem(-1)
{
	for (int i = 0; i < 6; i++) {
		m_texts[i] = 0;
	}
}

// FUNCTION: LEGORACERS2 0x426460
void cPostRaceInfo::Begin(int p_id, const sVec2& p_pos)
{
	cMenuItem::Begin();
	int i = 0;
	m_id = p_id;
	sTextStringProps desc;
	desc.m_color = 0xffffffff;
	desc.m_flags = 0;
	desc.m_scale = 1.0f;
	desc.m_speed = 0;
	desc.m_viewport = tOverlayCameraFull;
	desc.m_clip[0] = sVec2(0.0f, 0.0f);
	desc.m_clip[1] = sVec2(1.0f, 1.0f);
	desc.m_font = m_font;
	desc.m_layer = 9;
	switch (gpRaceData->m_raceType) {
	case tRaceTypeLeague: {
		sVec2 pos = p_pos;
		m_texts[0] = g_overlayManager.GetTextString(desc, -1);
		m_texts[0]->SetScale(k_unk0x530494);
		int id;
		if (gpRaceData->m_currLeagueRace < gpRaceData->m_numLeagueRaces) {
			id = 0x143;
		}
		else {
			id = 0x142;
		}
		m_texts[0]->SetText(id, 1, 0);
		m_texts[0]->SetPosition(pos, -1);
		cTextString** text = &m_texts[1];
		do {
			pos.m_y = k_unk0x530488 + pos.m_y;
			pos.m_x = p_pos.m_x - k_unk0x53048c;
			*text = g_overlayManager.GetTextString(desc, -1);
			(*text)->SetScale(k_unk0x530494);
			(*text)->SetText(gpGameData->m_controls.m_names[i].m_chars, 1, 0);
			(*text)->SetPosition(pos, -1);
			pos.m_x = k_unk0x530490 + p_pos.m_x;
			text++;
			*text = g_overlayManager.GetTextString(desc, -1);
			(*text)->SetScale(k_unk0x530494);
			int n;
			if (i == 0) {
				n = gpRaceData->m_numLeagueWins;
			}
			else {
				n = gpRaceData->m_currLeagueRace - gpRaceData->m_numLeagueWins;
			}
			sprintf(g_unk0x561a28, "%d", n);
			(*text)->SetText((unsigned char*) g_unk0x561a28, 4, 0);
			(*text)->SetPosition(pos, -1);
			text++;
			i++;
		} while (i < 2);
		break;
	}
	}
	FindMenuItemBounds();
}

// FUNCTION: LEGORACERS2 0x426660
void cPostRaceInfo::End()
{
	cTextString** text = &m_texts[5];
	int i = 6;
	do {
		if (*text) {
			(*text)->Free();
			*text = 0;
		}
		text--;
		i--;
	} while (i);
	cMenuItem::End();
}

// FUNCTION: LEGORACERS2 0x426690
void cPostRaceInfo::SetClipWindow(const sVec2& p_min, const sVec2& p_max)
{
	cMenuItem::SetClipWindow(p_min, p_max);
	cTextString** text = m_texts;
	int i = 6;
	do {
		if (*text) {
			(*text)->SetClipWindow(p_min, p_max);
		}
		text++;
		i--;
	} while (i);
}

// FUNCTION: LEGORACERS2 0x4266d0
void cPostRaceInfo::FindMenuItemBounds()
{
	m_boundsMin = sVec2(1.0f, 1.0f);
	m_boundsMax = sVec2(0.0f, 0.0f);
	sPoint2 min;
	sPoint2 max;
	cTextString** text = m_texts;
	int i = 6;
	do {
		if (*text && (*text)->m_text[0] != 0) {
			(*text)->GetStringBounds(*((sVec2*) &min), *((sVec2*) &max));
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

// FUNCTION: LEGORACERS2 0x479030 FOLDED
void cPostRaceInfo::ShutDown()
{
}

// FUNCTION: LEGORACERS2 0x416b80 FOLDED
void cPostRaceInfo::Initialise(cFont* p_font)
{
	m_font = p_font;
}
