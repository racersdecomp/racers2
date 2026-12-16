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

// Layout constants; names UNSURE-NAME (from their use in Begin / FindMenuItemBounds).

// GLOBAL: LEGORACERS2 0x53042c
static const float k_raceDetailsIndent = 0.05f;

// GLOBAL: LEGORACERS2 0x530430
static const float k_raceDetailsLineStep = 0.05f;

// GLOBAL: LEGORACERS2 0x530434
static const float k_trackNameScale = 0.5f;

// GLOBAL: LEGORACERS2 0x53043c
static const float k_chatLogLineStep = 0.05f;

// GLOBAL: LEGORACERS2 0x53044c
static const float k_chatEntryWidth = 0.5f;

// GLOBAL: LEGORACERS2 0x530438
static const float k_raceTypeScale = 0.5f;

// GLOBAL: LEGORACERS2 0x530440
static const float k_chatEntryScale = 0.75f;

// GLOBAL: LEGORACERS2 0x530444
static const float k_chatLogScale = 0.65f;

// GLOBAL: LEGORACERS2 0x530450
static const float k_chatLogWidth = 0.5f;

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
void cLobbyDetailsDisplay::Begin(int p_id, const sVec2& p_pos, eLobbyDetailsMode p_state)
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
	spriteDesc.m_mode = tOverlayFlagCentred;
	m_sprite = g_overlayManager.GetOverlay(spriteDesc);
	m_sprite->SetVisibility(0);
	m_sprite->SetLayer(8);

	switch (m_state) {
	case eLobbyDetailsRace: {
		sVec2 pos = p_pos;
		pos.m_x = k_raceDetailsIndent + pos.m_x;
		slot = m_texts;
		i = 8;
		do {
			(*slot++)->SetPosition(pos, -1);
			float stepY = k_raceDetailsLineStep;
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
		textPos += MenuTabOffset;
		cTextString** text = &m_texts[8];
		(*text)->SetPosition(textPos, -1);
		(*text)->SetScale(k_trackNameScale);

		sVec2 labelPos;
		labelPos = p_pos;
		labelPos += RaceTypeStringOffset;
		labelPos += MenuTabOffset;
		m_texts[9]->SetPosition(labelPos, -1);
		m_texts[9]->SetScale(k_raceTypeScale);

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
	case eLobbyDetailsChatEntry:
		m_texts[0]->SetPosition(p_pos, -1);
		m_texts[0]->SetColour(*(const cBGRA*) &NiceRedColour);
		m_texts[0]->SetScale(k_chatEntryScale);
		m_texts[1]->SetPosition(p_pos, -1);
		m_texts[1]->SetColour(*(const cBGRA*) &NiceRedColour);
		m_texts[1]->SetScale(k_chatEntryScale);
		break;
	case eLobbyDetailsChatLog: {
		sVec2 pos = p_pos;
		slot = m_texts;
		i = 10;
		do {
			(*slot)->SetScale(k_chatLogScale);
			(*slot)->SetPosition(pos, -1);
			pos.m_y = k_chatLogLineStep + pos.m_y;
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
	p_changed = -1;
	cNetworkControl* session = FUN_inline_Session();
	int i = 0;
	switch (m_state) {
	case eLobbyDetailsRace: {
		for (int k = 0; k < 8; k++) {
			sPlayerName* name = session->GetPlayerName(k);
			if (name) {
				m_texts[i++]->SetText((wchar_t*) name, 1, 0);
			}
			else {
				m_texts[i++]->SetText((unsigned char*) "---", 1, 0);
			}
		}

		int type = session->m_worldID;
		int rank = session->m_trackID;
		if (type >= 0 && type < 5 && rank >= 1 && rank <= 5) {
			m_sprite->SetTextureRect(*gTheGameManager.m_pOverlayTextureManager->FUN_inline_Entry(262 + type));
			m_sprite->SetVisibility(1);
			int base;
			switch (type) {
			case tWorldArctic:
				base = 0x8d;
				break;
			case tWorldDino:
				base = 0x97;
				break;
			case tWorldMars:
				base = 0x9c;
				break;
			case tWorldXalax:
				base = 0xa1;
				break;
			default:
				base = 0x92;
			}

			m_texts[i++]->SetText(base + rank - 1, 9, 0);
			int text;
			switch (session->m_raceType) {
			case tRaceTypeArcade:
				text = 0x68;
				break;
			case tRaceTypeLeague:
				text = 0x78;
				break;
			case tRaceTypeBattle:
				text = 0x79;
				break;
			default:
				text = -1;
				break;
			}

			m_texts[i++]->SetText(text, 9, 0);
		}
		else {
			m_sprite->SetVisibility(0);
			m_texts[i++]->SetText(-1, 0, 0);
			m_texts[i++]->SetText(-1, 0, 0);
		}
		break;
	}
	case eLobbyDetailsChatEntry: {
		int n;
		wchar_t* chat = session->m_chat.GetEditLine(n)->m_text;
		m_texts[i++]->SetText(chat, 8, 0);
		n = (n != 0 && (FUN_inline_Session()->m_serverState == eNetServerStateLobby || FUN_inline_Session()->m_clientState == eNetClientStateLobby) &&
			FUN_inline_Session()->m_isChatEntryOpen != 0);
		if (n) {
			cTextString* line = m_texts[1];
			sVec2 cur = line->m_desc.m_pos;
			sVec2 pos = m_texts[0]->m_desc.m_pos;
			float width = m_texts[0]->StringWidth;
			pos.m_x = width + pos.m_x;
			if (line->m_text[0] != (wchar_t) (unsigned char) "-"[0] || AbsBits(cur.m_x - pos.m_x) > 0.0001f ||
				AbsBits(cur.m_y - pos.m_y) > 0.0001f) {
				m_texts[i]->SetPosition(pos, -1);
				m_texts[i]->SetText((unsigned char*) "-", 0x48, 0);
			}
		}
		else {
			m_texts[i++]->SetText(-1, 0, 0);
		}
		break;
	}
	case eLobbyDetailsChatLog: {
		for (int k = 0; k < 10; k++) {
			wchar_t* line = session->m_chat.GetChatLine(k)->m_text;
			m_texts[i++]->SetText(line, 8, 0);
		}
		break;
	}
	default:
		return 0;
	}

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
	for (int i = 0; i < 3; i++) {
		text->SetText(GameModeTextIDs[i], 9, 0);
		text->GetStringBounds(tmin, tmax);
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
	}
	text->SetText(-1, 0, 0);

	text = m_texts[9];
	text->SetText(0x92, 9, 0);
	text->GetStringBounds(tmin, tmax);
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

	float width = gTheGameManager.m_pMenuManager->GetMaxTrackNameWidth(-1, text) * k_trackNameScale;
	tmin = text->m_desc.m_pos;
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
	case eLobbyDetailsChatLog:
		p = m_pos;
		m_boundsMin = p;
		m_boundsMax = p;
		m_boundsMax.m_x = k_chatLogWidth + m_boundsMax.m_x;
		m_boundsMax.m_y = 9.0f * k_chatLogLineStep + m_boundsMax.m_y;
		m_boundsMax.m_y = m_texts[11]->GetStringHeight() + m_boundsMax.m_y;
		break;
	case eLobbyDetailsChatEntry:
		p = m_pos;
		m_boundsMin = p;
		m_boundsMax = p;
		m_boundsMax.m_x = k_chatEntryWidth + m_boundsMax.m_x;
		m_boundsMax.m_y = m_texts[0]->GetStringHeight() + m_boundsMax.m_y;
		break;
	case eLobbyDetailsRace:
		p = m_pos;
		m_boundsMin = p;
		m_boundsMax = p;
		m_boundsMax.m_x = (k_raceDetailsIndent + k_raceDetailsIndent) + m_boundsMax.m_x;
		m_boundsMax.m_y = 8.0f * k_raceDetailsLineStep + m_boundsMax.m_y;
		FindRaceDetailsTabBounds(m_menuItemTabBoundMin, m_menuItemTabBoundMax);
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
