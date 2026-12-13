#include "speedconv.h"
#include "menuscreens.h"
#include "frontend.h"

#include "maths.h"
#include "chatbox.h"
#include "gamenet.h"
#include "model.h"
#include "mousecursor.h"
#include "spritedescv.h"
#include "hudgraphics.h"

// Compilation unit 0x425820 - 0x426410. It starts with the maths.h 2 pi initialiser
// (0x425820 / 0x425830). The three dynamic initialisers 0x425850 / 0x425880 / 0x4258b0 set the
// sVec2 globals below.

// GLOBAL: LEGORACERS2 0x561a10
const sVec2 WorldIconOffset(0.18f, 0.1f);

// GLOBAL: LEGORACERS2 0x561a20
const sVec2 TrackNameOffset(0.18f, 0.17f);

// GLOBAL: LEGORACERS2 0x561a08
const sVec2 RaceTypeStringOffset(0.18f, 0.0f);

// GLOBAL: LEGORACERS2 0x53042c
static const float k_unk0x53042c = 0.05f;

// GLOBAL: LEGORACERS2 0x530430
static const float k_unk0x530430 = 0.05f;

// GLOBAL: LEGORACERS2 0x530434
static const float k_unk0x530434 = 0.5f;

// GLOBAL: LEGORACERS2 0x53043c
static const float k_unk0x53043c = 0.05f;

// GLOBAL: LEGORACERS2 0x53044c
static const float k_unk0x53044c = 0.5f;

// GLOBAL: LEGORACERS2 0x530438
static const float k_unk0x530438 = 0.5f;

// GLOBAL: LEGORACERS2 0x530440
static const float k_unk0x530440 = 0.75f;

// GLOBAL: LEGORACERS2 0x530444
static const float k_unk0x530444 = 0.65f;

// GLOBAL: LEGORACERS2 0x530450
static const float k_unk0x530450 = 0.5f;

// GLOBAL: LEGORACERS2 0x530454
static const int GameModeTextIDs[3] = {104, 120, 121};


// FUNCTION: LEGORACERS2 0x4258d0
cLobbyDetailsDisplay::cLobbyDetailsDisplay() : cMenuItem(-1)
{
	for (int i = 0; i < 12; i++) {
		m_texts[i] = 0;
	}
	m_sprite = 0;
}

// FUNCTION: LEGORACERS2 0x425900
void cLobbyDetailsDisplay::Begin(int p_id, const sVec2& p_pos, int p_state)
{
	cMenuItem::Begin();
	m_id = p_id;
	m_state = p_state;
	m_pos.m_x = p_pos.m_x;
	m_pos.m_y = p_pos.m_y;

	sTextStringProps textDesc;
	textDesc.m_color = 0xffffffff;
	textDesc.m_flags = 0;
	textDesc.m_speed = 0;
	textDesc.m_viewport = tOverlayCameraFull;
	textDesc.m_clip[0] = sVec2(0.0f, 0.0f);
	textDesc.m_scale = 1.0f;
	textDesc.m_clip[1] = sVec2(1.0f, 1.0f);
	textDesc.m_font = m_font;
	textDesc.m_layer = 9;
	cTextString** slot = m_texts;
	int i = 12;
	do {
		*slot = g_overlayManager.GetTextString(textDesc, -1);
		slot++;
		i--;
	} while (i);

	sOverlayProps spriteDesc;
	spriteDesc.m_mode = 1;
	m_sprite = g_overlayManager.GetOverlay(spriteDesc);
	m_sprite->SetVisibility(0);
	m_sprite->SetLayer(8);

	switch (m_state) {
	case 0: {
		sVec2 pos = p_pos;
		pos.m_x = k_unk0x53042c + pos.m_x;
		slot = m_texts;
		i = 8;
		do {
			(*slot++)->SetPosition(pos, -1);
			float stepY = k_unk0x530430;
			pos.m_y = stepY + pos.m_y;
			i--;
		} while (i);

		// The three positions are declared then assigned and moved with sVec2 inline members: those inline sites
		// are what push the sOverlayProps cTextureRect constructor out of line, as in the original.
		sVec2 spritePos;
		spritePos = p_pos;
		spritePos += WorldIconOffset;
		spritePos.Set(spritePos.m_x + MenuTabOffset.m_x, spritePos.m_y + MenuTabOffset.m_y);
		m_sprite->SetPosition(spritePos);
		sVec2 spriteSize(0.125f, 0.16666667f);
		m_sprite->SetSize(spriteSize);

		sVec2 textPos;
		textPos = p_pos;
		textPos += TrackNameOffset;
		textPos += *(const sVec2*) &MenuTabOffset;
		cTextString** text = &m_texts[8];
		(*text)->SetPosition(textPos, -1);
		(*text)->SetScale(k_unk0x530434);

		sVec2 labelPos;
		labelPos = p_pos;
		labelPos += RaceTypeStringOffset;
		labelPos += *(const sVec2*) &MenuTabOffset;
		m_texts[9]->SetPosition(labelPos, -1);
		m_texts[9]->SetScale(k_unk0x530438);

		FindMenuItemBounds();

		float x = (m_menuItemTabBoundMax.m_x - m_menuItemTabBoundMin.m_x) * 0.5f + m_boundsMax.m_x + MenuTabOffset.m_x;
		sVec2 centre = m_sprite->GetPosition();
		centre.m_x = x;
		centre.m_y = spriteSize.m_y * 0.5f + centre.m_y;
		m_sprite->SetPosition(centre);

		for (int j = 8; j < 10; j++) {
			centre = m_texts[j]->m_desc.m_pos;
			centre.m_x = x;
			m_texts[j]->SetPosition(centre, -1);
		}
		break;
	}
	case 1:
		m_texts[0]->SetPosition(p_pos, -1);
		m_texts[0]->SetColour(*(const cBGRA*) &NiceRedColour);
		m_texts[0]->SetScale(k_unk0x530440);
		m_texts[1]->SetPosition(p_pos, -1);
		m_texts[1]->SetColour(*(const cBGRA*) &NiceRedColour);
		m_texts[1]->SetScale(k_unk0x530440);
		break;
	case 2: {
		sVec2 pos = p_pos;
		slot = m_texts;
		i = 10;
		do {
			(*slot)->SetScale(k_unk0x530444);
			(*slot)->SetPosition(pos, -1);
			pos.m_y = k_unk0x53043c + pos.m_y;
			slot++;
			i--;
		} while (i);

	}
	}

	FindMenuItemBounds();
}

// FUNCTION: LEGORACERS2 0x425d70
void cLobbyDetailsDisplay::End()
{
	if (m_sprite) {
		m_sprite->Free();
		m_sprite = 0;
	}
	cTextString** text = &m_texts[11];
	int i = 12;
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

// FUNCTION: LEGORACERS2 0x425dc0
int cLobbyDetailsDisplay::Update(int& p_changed, const sEdgeControlData& p_input)
{
	int i;
	int k;
	int n;
	cTextString* last;
	p_changed = -1;
	cNetworkControl* session = FUN_inline_Session();
	i = 0;
	k = 0;
	switch (m_state) {
	case 2:
		for (; k < 10; k++) {
			wchar_t* line = (wchar_t*) session->m_chat.GetChatLine(k);
			m_texts[k]->SetText(line, 8, 0);
		}

		return 0;
	case 1:
		wchar_t* chat;
		chat = (wchar_t*) session->m_chat.GetEditLine(*(int*) &n);
		m_texts[0]->SetText(chat, 8, 0);
		if (n != 0 && (FUN_inline_Session()->m_serverState == 2 || FUN_inline_Session()->m_clientState == 4) &&
			FUN_inline_Session()->m_unk0x2a84 != 0) {
			n = 1;
		}
		else {
			n = 0;
		}

		if (n) {
			cTextString* line = m_texts[1];
			sVec2 cur = line->m_desc.m_pos;
			sVec2 pos = m_texts[0]->m_desc.m_pos;
			float width = m_texts[0]->StringWidth;
			pos.m_x = width + pos.m_x;
			if (line->m_text[0] == (wchar_t) (unsigned char) "-"[0] && AbsBits(cur.m_x - pos.m_x) <= 0.0001f &&
				AbsBits(cur.m_y - pos.m_y) <= 0.0001f) {
				return 0;
			}

			line->SetPosition(pos, -1);
			m_texts[1]->SetText((unsigned char*) "-", 0x48, 0);
			return 0;
		}

		last = m_texts[1];
		break;
	case 0: {
		for (k = 0; k < 8; k++) {
			sPlayerName* name = session->GetPlayerName(k);
			if (name) {
				m_texts[i++]->SetText((wchar_t*) name, 1, 0);
			}
			else {
				m_texts[i++]->SetText((unsigned char*) "---", 1, 0);
			}
		}

		n = session->m_unk0x27f4;
		int rank = session->m_unk0x27f8;
		if (n >= 0 && n < 5 && rank >= 1 && rank <= 5) {
			m_sprite->SetTextureRect(*gTheGameManager.m_pOverlayTextureManager->FUN_inline_Entry(262 + n));
			m_sprite->SetVisibility(1);
			int base;
			switch (n) {
			case 1:
				base = 0x8d;
				break;
			case 2:
				base = 0x97;
				break;
			case 3:
				base = 0x9c;
				break;
			case 4:
				base = 0xa1;
				break;
			default:
				base = 0x92;
			}

			m_texts[i++]->SetText(base + rank - 1, 9, 0);
			int text;
			switch (session->m_unk0x27f0) {
			case 0:
				text = 0x68;
				last = m_texts[i];
				break;
			case 2:
				text = 0x78;
				last = m_texts[i];
				break;
			case 3:
				text = 0x79;
				last = m_texts[i];
				break;
			default:
				text = -1;
				last = m_texts[i];
			}

			last->SetText(text, 9, 0);
			return 0;
		}

		m_sprite->SetVisibility(0);
		m_texts[i++]->SetText(-1, 0, 0);
		last = m_texts[i];
		break;
	}
	default:
		return 0;
	}

	last->SetText(-1, 0, 0);
	return 0;
}

// FUNCTION: LEGORACERS2 0x426130
void cLobbyDetailsDisplay::FindRaceDetailsTabBounds(sVec2& p_min, sVec2& p_max)
{
	p_min = sVec2(1.0f, 1.0f);
	p_max = sVec2(0.0f, 0.0f);
	m_sprite->GetOverlayBounds(p_min, p_max);

	cTextString* text = m_texts[8];
	sPoint2 tmin;
	sPoint2 tmax;
	const int* id = GameModeTextIDs;
	do {
		text->SetText(*id, 9, 0);
		text->GetStringBounds(*((sVec2*) &tmin), *((sVec2*) &tmax));
		if (tmin.m_x < p_min.m_x) {
			p_min.m_x = tmin.m_x;
		}
		if (tmin.m_y < p_min.m_y) {
			p_min.m_y = tmin.m_y;
		}
		if (tmax.m_x > p_max.m_x) {
			p_max.m_x = tmax.m_x;
		}
		if (tmax.m_y > p_max.m_y) {
			p_max.m_y = tmax.m_y;
		}
		id++;
	} while ((int) id < (int) &GameModeTextIDs[3]);
	text->SetText(-1, 0, 0);

	text = m_texts[9];
	text->SetText(0x92, 9, 0);
	text->GetStringBounds(*((sVec2*) &tmin), *((sVec2*) &tmax));
	if (tmin.m_x < p_min.m_x) {
		p_min.m_x = tmin.m_x;
	}
	if (tmin.m_y < p_min.m_y) {
		p_min.m_y = tmin.m_y;
	}
	if (tmax.m_x > p_max.m_x) {
		p_max.m_x = tmax.m_x;
	}
	if (tmax.m_y > p_max.m_y) {
		p_max.m_y = tmax.m_y;
	}

	float width = gTheGameManager.m_pMenuManager->GetMaxTrackNameWidth(-1, text) * k_unk0x530434;
	tmin = *(sPoint2*) &text->m_desc.m_pos;
	tmin.m_x -= width * 0.5f;
	tmax = tmin;
	tmax.m_x += width;
	if (tmin.m_x < p_min.m_x) {
		p_min.m_x = tmin.m_x;
	}
	if (tmax.m_x > p_max.m_x) {
		p_max.m_x = tmax.m_x;
	}
	text->SetText(-1, 0, 0);
}

// FUNCTION: LEGORACERS2 0x426330
void cLobbyDetailsDisplay::FindMenuItemBounds()
{
	sPoint2 p;
	switch (m_state) {
	case 2:
		p = m_pos;
		m_boundsMin = p;
		m_boundsMax = p;
		m_boundsMax.m_x = k_unk0x530450 + m_boundsMax.m_x;
		m_boundsMax.m_y = 9.0f * k_unk0x53043c + m_boundsMax.m_y;
		m_boundsMax.m_y = m_texts[11]->GetStringHeight() + m_boundsMax.m_y;
		break;
	case 1:
		p = m_pos;
		m_boundsMin = p;
		m_boundsMax = p;
		m_boundsMax.m_x = k_unk0x53044c + m_boundsMax.m_x;
		m_boundsMax.m_y = m_texts[0]->GetStringHeight() + m_boundsMax.m_y;
		break;
	case 0:
		p = m_pos;
		m_boundsMin = p;
		m_boundsMax = p;
		m_boundsMax.m_x = (k_unk0x53042c + k_unk0x53042c) + m_boundsMax.m_x;
		m_boundsMax.m_y = 8.0f * k_unk0x530430 + m_boundsMax.m_y;
		FindRaceDetailsTabBounds(*((sVec2*) &m_menuItemTabBoundMin), *((sVec2*) &m_menuItemTabBoundMax));
		break;
	}
}

// FUNCTION: LEGORACERS2 0x479030 FOLDED
void cLobbyDetailsDisplay::ShutDown()
{
}

// FUNCTION: LEGORACERS2 0x416b80 FOLDED
void cLobbyDetailsDisplay::Initialise(cFont* p_font)
{
	m_font = p_font;
}
