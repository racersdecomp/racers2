#include "speedconv.h"
#include "tipbox.h"

#include "maths.h"
#include "gameview.h"
#include "menuitems.h"
#include "menulist.h"
#include "textpair.h"
#include "gameflow.h"
#include "frontend.h"
#include "hudgraphics.h"

// Frame style (m_style / m_NextMenuBoxType; int members on PS2). UNSURE-NAME: Standard / Pause / ViewPort follow the
// PS2 names of the size constants; StandardAlt is ours (standard sizes, a second sprite set).
enum eMenuBoxStyle {
	tMenuBoxStyleNone = -1,
	tMenuBoxStyleStandard = 0,
	tMenuBoxStyleStandardAlt = 1,
	tMenuBoxStylePause = 2,
	tMenuBoxStyleViewPort = 3
};

// The nine frame sprites, by where SetUpMenuBoxOverlays places them. UNSURE-NAME.
enum eMenuBoxPiece {
	tMenuBoxPieceTopLeft = 0,
	tMenuBoxPieceTopRight = 1,
	tMenuBoxPieceBottomRight = 2,
	tMenuBoxPieceBottomLeft = 3,
	tMenuBoxPieceTop = 4,
	tMenuBoxPieceRight = 5,
	tMenuBoxPieceBottom = 6,
	tMenuBoxPieceLeft = 7,
	tMenuBoxPieceCentre = 8
};

// 0x417a00 (jmp thunk) / 0x417a10: dynamic initialiser of this unit's DOUBLE_PI (0x5611c0, maths.h).
// Not annotated. The initialisers of the globals below (0x417a30 - 0x417cf0, each behind a jmp
// thunk) are not annotated either. The ten sPoint constants carry their PS2 Menu Box.cpp names.

// GLOBAL: LEGORACERS2 0x5301d4
const float c_tipHalf = 0.5f;


// Phase durations (seconds).
// GLOBAL: LEGORACERS2 0x561170
const float g_menuBoxTabDuration = c_tipHalf * 0.15f;

// GLOBAL: LEGORACERS2 0x56118c
const float g_menuBoxMainTime = c_tipHalf * 0.35f;

// GLOBAL: LEGORACERS2 0x5611d0
const float g_tipBoxOverallTime = c_tipHalf;

// GLOBAL: LEGORACERS2 0x561188
const float g_menuBoxMainStart = g_tipBoxOverallTime - g_menuBoxTabDuration;

// GLOBAL: LEGORACERS2 0x5611a0
const float g_menuBoxExpandTime = g_menuBoxMainStart - g_menuBoxMainTime;

// GLOBAL: LEGORACERS2 0x5611b0
const float g_menuBoxGrowEndTime = g_menuBoxExpandTime - g_menuBoxMainTime;

// Corner/border sizes of the frame styles (standard, pause, viewport, tab), tab offset and shadow scale
// (PS2 Menu Box.cpp .rodata 0x38c030-0x38c078).
// GLOBAL: LEGORACERS2 0x5611d8
const sPoint MenuBoxStandardCornerSize = sPoint(1.0f / 16.0f, 1.0f / 12.0f);

// GLOBAL: LEGORACERS2 0x561160
const sPoint MenuBoxStandardBorderSize = sPoint(0.04f, 0.04f);

// GLOBAL: LEGORACERS2 0x5611b8
const sPoint MenuBoxPauseCornerSize = sPoint(0.125f, 1.0f / 6.0f);

// GLOBAL: LEGORACERS2 0x561168
const sPoint MenuBoxPauseBorderSize = sPoint(0.1f, 0.1f);

// GLOBAL: LEGORACERS2 0x561198
const sPoint MenuBoxViewPortCornerSize = sPoint(1.0f / 32.0f, 1.0f / 24.0f);

// GLOBAL: LEGORACERS2 0x5611c8
const sPoint MenuBoxViewPortBorderSize = sPoint(0.01f, 0.01f);

// GLOBAL: LEGORACERS2 0x561178
const sPoint MenuBoxTabCornerSize = sPoint(1.0f / 16.0f, 1.0f / 12.0f);

// GLOBAL: LEGORACERS2 0x5611a8
const sPoint MenuBoxTabBorderSize = sPoint(0.02f, 0.02f);

// GLOBAL: LEGORACERS2 0x561180
const sPoint MenuBoxTabOffset = sPoint(-0.01f, 0.0f);

// GLOBAL: LEGORACERS2 0x561190
const sPoint MenuBoxShadowOffsetMult = sPoint(0.015f, 0.015f);

// FUNCTION: LEGORACERS2 0x417d10
cMenuBox::cMenuBox()
{
	m_type = 6;
	for (int i = 0; i < 9; i++) {
		m_pOverlays[i] = 0;
		m_shadow[i] = 0;
		m_pTabOverlays[i] = 0;
		m_pTabShadowOverlays[i] = 0;
	}
}

// FUNCTION: LEGORACERS2 0x417d40
void cMenuBox::ShutDown()
{
	m_kind = tMenuBoxModeOff;
	m_source = 0;
	m_phase = tMenuBoxFadeModeOff;
	m_velocity = sPoint(0.0f, 0.0f);
	m_timer = 0.0f;
	m_currMenuType = tMenuTypeInvalid;
	m_style = tMenuBoxStyleNone;
	m_NextMenuBoxType = tMenuBoxStyleNone;
	m_pos = sPoint(0.0f, 0.0f);
	m_NextMenuBoxPos = sPoint(0.0f, 0.0f);
	m_size = sPoint(0.0f, 0.0f);
	m_NextMenuBoxSize = sPoint(0.0f, 0.0f);
	m_CurrMenuTrans = 0;
	m_NextMenuTrans = 0;
	m_CurrTabActive = 0;
	m_NextTabActive = 0;
	m_CurrTabPos = sPoint(0.0f, 0.0f);
	m_NextTabPos = sPoint(0.0f, 0.0f);
	m_CurrTabSize = sPoint(0.0f, 0.0f);
	m_NextTabSize = sPoint(0.0f, 0.0f);
}

// FUNCTION: LEGORACERS2 0x417e30
void cMenuBox::ReleaseOverlays()
{
	ReturnOverlays();
}

// FUNCTION: LEGORACERS2 0x417e40
void cMenuBox::Begin(eMenuBoxMode p_kind, void* p_source)
{
	m_kind = p_kind;
	int main = 0;
	int extra = 0;
	m_source = p_source;
	switch (p_kind) {
	case tMenuBoxModeMenuItem: {
		cMenuItem* item = (cMenuItem*) p_source;
		int flag = item->m_separateFromMenu;
		cMenuManager* mgr = gTheGameManager.m_pMenuManager;
		if (flag == 0) {
			m_NextMenuBoxType = tMenuBoxStyleViewPort;
		}
		else if ((~mgr->m_activePlayers & 1) == 0) {
			m_NextMenuBoxType = tMenuBoxStyleStandard;
		}
		else {
			m_NextMenuBoxType = tMenuBoxStyleStandardAlt;
		}
		m_NextTabActive = item->m_needsTab;
		int type = 6;
		if (flag == 0) {
			type = 7;
		}
		m_type = type;
		GetMenuBoxPosAndSize(m_NextMenuBoxType, m_NextMenuBoxPos, m_NextMenuBoxSize, m_NextTabPos, m_NextTabSize, m_NextMenuTrans);
		m_timer = g_menuBoxExpandTime;
		m_phase = tMenuBoxFadeModeGrowBox;
		SetUpShrinkGrow(tMenuBoxFadeModeGrowBox);
		main = 1;
		extra = m_NextTabActive;
		break;
	}
	case tMenuBoxModeYesNoSubMenu:
		m_NextMenuBoxType = tMenuBoxStyleStandard;
		m_NextTabActive = 0;
		m_type = 10;
		GetMenuBoxPosAndSize(tMenuBoxStyleStandard, m_NextMenuBoxPos, m_NextMenuBoxSize, m_NextTabPos, m_NextTabSize, m_NextMenuTrans);
		m_timer = g_menuBoxExpandTime;
		m_phase = tMenuBoxFadeModeGrowBox;
		SetUpShrinkGrow(tMenuBoxFadeModeGrowBox);
		main = 1;
		extra = 0;
		break;
	case tMenuBoxModeMessageBox:
		m_NextMenuBoxType = tMenuBoxStyleStandard;
		m_NextTabActive = 0;
		GetMenuBoxPosAndSize(tMenuBoxStyleStandard, m_NextMenuBoxPos, m_NextMenuBoxSize, m_NextTabPos, m_NextTabSize, m_NextMenuTrans);
		m_timer = g_menuBoxExpandTime;
		m_phase = tMenuBoxFadeModeGrowBox;
		SetUpShrinkGrow(tMenuBoxFadeModeGrowBox);
		main = 1;
		extra = 0;
		break;
	}
	GrabOverlays(main, extra);
	SetClipWindow();
}

// FUNCTION: LEGORACERS2 0x417fd0
void cMenuBox::GrabOverlays(int p_main, int p_extra)
{
	if (p_main || p_extra) {
		sOverlayProps desc;
		desc.m_transparency = tAdditiveAlphaOptimised;
		desc.m_color = cBGRA(0xff, 0xff, 0xff, 0xc8);
		if (p_main) {
			for (int i = 0; i < 9; i++) {
				if (!m_pOverlays[i]) {
					m_pOverlays[i] = g_overlayManager.GetOverlay(desc);
					m_pOverlays[i]->SetVisibility(0);
					m_pOverlays[i]->SetLayer(m_type);
				}
				if (!m_shadow[i]) {
					m_shadow[i] = g_overlayManager.GetOverlay(desc);
					m_shadow[i]->SetVisibility(0);
					m_shadow[i]->SetLayer(5);
					m_shadow[i]->SetColour(cBGRA(0, 0, 0, 0x80));
				}
			}
		}
		if (p_extra) {
			for (int i = 0; i < 9; i++) {
				if (!m_pTabOverlays[i]) {
					m_pTabOverlays[i] = g_overlayManager.GetOverlay(desc);
					m_pTabOverlays[i]->SetVisibility(0);
					m_pTabOverlays[i]->SetLayer(7);
				}
				if (!m_pTabShadowOverlays[i]) {
					m_pTabShadowOverlays[i] = g_overlayManager.GetOverlay(desc);
					m_pTabShadowOverlays[i]->SetVisibility(0);
					m_pTabShadowOverlays[i]->SetLayer(5);
					m_pTabShadowOverlays[i]->SetColour(cBGRA(0, 0, 0, 0x80));
				}
			}
		}
	}
}

// FUNCTION: LEGORACERS2 0x4181c0
void cMenuBox::ReturnOverlays()
{
	cOverlay** p = &m_pTabOverlays[8];
	int i = 9;
	do {
		if (p[9]) {
			p[9]->Free();
			p[9] = 0;
		}
		if (*p) {
			(*p)->Free();
			*p = 0;
		}
		p--;
		i--;
	} while (i);
	p = &m_pOverlays[8];
	i = 9;
	do {
		if (p[9]) {
			p[9]->Free();
			p[9] = 0;
		}
		if (*p) {
			(*p)->Free();
			*p = 0;
		}
		p--;
		i--;
	} while (i);
}

// FUNCTION: LEGORACERS2 0x418230
void cMenuBox::Fade()
{
	if (m_kind != tMenuBoxModeOff) {
		m_phase = tMenuBoxFadeModeShrinkTab;
		if (m_kind != tMenuBoxModeMenu) {
			m_phase = tMenuBoxFadeModeShrinkTab;
			m_timer = g_tipBoxOverallTime;
			SetUpShrinkGrow(tMenuBoxFadeModeShrinkTab);
		}
	}
}

// FUNCTION: LEGORACERS2 0x418260
void cMenuBox::End()
{
	m_kind = tMenuBoxModeOff;
	m_phase = tMenuBoxFadeModeOff;
	ClearMenuBox();
}

// FUNCTION: LEGORACERS2 0x418280
void cMenuBox::Update(float p_time)
{
	eMenuBoxMode kind = m_kind;
	eMenuBoxFadeMode phase;
	float dt;
	float step;
	int page;
	sPoint pos;
	sPoint size;
	sPoint curPos;
	sPoint curSize;
	if (kind == tMenuBoxModeOff) {
		return;
	}
	if (kind == tMenuBoxModeMenu) {
		page = GetNextMenuType(m_NextMenuBoxType, m_NextTabActive);
		if (page != m_currMenuType && gTheGameManager.m_pMenuManager->m_menuHasStarted != 0) {
			m_currMenuType = (eMenuType) page;
			m_phase = tMenuBoxFadeModeShrinkTab;
			m_timer = g_tipBoxOverallTime;
			SetUpShrinkGrow(tMenuBoxFadeModeShrinkTab);
		}
	}
	else if ((kind == tMenuBoxModeMessageBox || kind == tMenuBoxModeYesNoSubMenu) && ((cMessageBox*) m_source)->m_texts[0] != 0) {
		GetMenuBoxPosAndSize(m_NextMenuBoxType, pos, size, m_NextTabPos, m_NextTabSize, m_NextMenuTrans);
		if (m_phase == tMenuBoxFadeModeOff) {
			curPos = m_pos;
			curSize = m_size;
		}
		else {
			curPos = m_NextMenuBoxPos;
			curSize = m_NextMenuBoxSize;
		}
		if (AbsBits(curPos.m_x - pos.m_x) <= 0.0001f && AbsBits(curPos.m_y - pos.m_y) <= 0.0001f
			&& AbsBits(curSize.m_x - size.m_x) <= 0.0001f
			&& AbsBits(curSize.m_y - size.m_y) <= 0.0001f) {
		}
		else {
			m_NextMenuBoxPos = pos;
			m_NextMenuBoxSize = size;
			m_timer = g_menuBoxExpandTime;
			m_phase = tMenuBoxFadeModeGrowBox;
			SetUpShrinkGrow(tMenuBoxFadeModeGrowBox);
		}
	}
	dt = m_timer - p_time;
	phase = m_phase;
	m_timer = dt;
	if (phase == tMenuBoxFadeModeShrinkTab) {
		step = p_time;
		if (dt < g_menuBoxMainStart) {
			step = (dt - g_menuBoxMainStart) + p_time;
		}
		if (m_CurrTabActive) {
			sPoint v = m_velocity;
			v *= step;
			m_CurrTabSize += v;
			if (m_CurrTabSize.m_x < 0.0f) {
				m_CurrTabSize.m_x = 0.0f;
			}
			if (m_CurrTabSize.m_y < 0.0f) {
				m_CurrTabSize.m_y = 0.0f;
			}
			SetUpMenuBoxOverlays(m_style, m_CurrTabPos, m_CurrTabSize, 1);
		}
		p_time = p_time - step;
		if (m_timer <= g_menuBoxMainStart) {
			m_phase = tMenuBoxFadeModeShrinkBox;
			SetUpShrinkGrow(tMenuBoxFadeModeShrinkBox);
		}
	}
	if (m_phase == tMenuBoxFadeModeShrinkBox) {
		step = p_time;
		if (m_timer < g_menuBoxExpandTime) {
			step = (m_timer - g_menuBoxExpandTime) + p_time;
		}
		if (m_style != tMenuBoxStyleNone) {
			sPoint v = m_velocity;
			v *= step;
			m_size += v;
			if (m_size.m_x < 0.0f) {
				m_size.m_x = 0.0f;
			}
			if (m_size.m_y < 0.0f) {
				m_size.m_y = 0.0f;
			}
			SetUpMenuBoxOverlays(m_style, m_pos, m_size, 0);
		}
		p_time = p_time - step;
		if (m_timer <= g_menuBoxExpandTime) {
			if (m_kind == tMenuBoxModeMenu) {
				if (GetMenuBoxPosAndSize(m_NextMenuBoxType, m_NextMenuBoxPos, m_NextMenuBoxSize, m_NextTabPos, m_NextTabSize, m_NextMenuTrans)) {
					m_phase = tMenuBoxFadeModeGrowBox;
					SetUpShrinkGrow(tMenuBoxFadeModeGrowBox);
					ReturnOverlays();
					GrabOverlays(m_NextMenuBoxType != tMenuBoxStyleNone, m_NextTabActive);
				}
			}
			else {
				End();
			}
		}
	}
	if (m_phase == tMenuBoxFadeModeGrowBox) {
		step = p_time;
		if (m_timer < g_menuBoxGrowEndTime) {
			step = (m_timer - g_menuBoxGrowEndTime) + p_time;
		}
		if (m_style != tMenuBoxStyleNone) {
			sPoint v = m_velocity;
			v *= step;
			m_size += v;
			SetUpMenuBoxOverlays(m_style, m_pos, m_size, 0);
		}
		p_time = p_time - step;
		if (m_timer <= g_menuBoxGrowEndTime) {
			m_phase = tMenuBoxFadeModeGrowTab;
			SetUpShrinkGrow(tMenuBoxFadeModeGrowTab);
		}
	}
	if (m_phase == tMenuBoxFadeModeGrowTab) {
		step = p_time;
		if (m_timer < 0.0f) {
			step = p_time + m_timer;
		}
		if (m_CurrTabActive) {
			sPoint v = m_velocity;
			v *= step;
			m_CurrTabSize += v;
			SetUpMenuBoxOverlays(m_style, m_CurrTabPos, m_CurrTabSize, 1);
		}
		if (m_timer <= 0.0f) {
			m_phase = tMenuBoxFadeModeOff;
		}
	}
	if (phase != tMenuBoxFadeModeOff) {
		SetClipWindow();
	}
}

// FUNCTION: LEGORACERS2 0x4187f0
void cMenuBox::SetClipWindow()
{
	sPoint min = m_size;
	min *= -0.5f;
	min += m_pos;
	sPoint max = min;
	max += m_size;
	sPoint corner;
	switch (m_style) {
	case tMenuBoxStylePause:
		corner = MenuBoxPauseBorderSize;
		break;
	case tMenuBoxStyleViewPort:
		corner = MenuBoxViewPortBorderSize;
		break;
	default:
		corner = MenuBoxStandardBorderSize;
		break;
	}
	min += corner;
	max -= corner;
	switch (m_kind) {
	case tMenuBoxModeMenu: {
		cMenuManager* mgr = (cMenuManager*) m_source;
		mgr->SetMenuClipWindow(min, max);
		if (m_CurrTabActive) {
			sPoint extraMin = m_CurrTabPos;
			sPoint extraMax = extraMin;
			extraMax += m_CurrTabSize;
			mgr->SetTabClipWindow(extraMin, extraMax);
		}
		break;
	}
	case tMenuBoxModeMenuItem:
	case tMenuBoxModeYesNoSubMenu:
		((cMenuItem*) m_source)->SetClipWindow(min, max);
		break;
	case tMenuBoxModeMessageBox:
		((cMessageBox*) m_source)->SetClipWindow(min, max);
		break;
	}
}

// FUNCTION: LEGORACERS2 0x4189a0
void cMenuBox::ClearMenuBox()
{
	ReturnOverlays();
	m_currMenuType = tMenuTypeInvalid;
	m_style = tMenuBoxStyleNone;
	m_size = sPoint(0.0f, 0.0f);
	m_CurrTabActive = 0;
	m_CurrTabSize = sPoint(0.0f, 0.0f);
}

// FUNCTION: LEGORACERS2 0x418a10
void cMenuBox::SetUpShrinkGrow(eMenuBoxFadeMode p_phase)
{
	sPoint target;
	sPoint cur;
	float inv;
	switch (p_phase) {
	case tMenuBoxFadeModeShrinkTab:
		target = sPoint(0.0f, m_CurrTabSize.m_y);
		cur = m_CurrTabSize;
		inv = 1.0f / g_menuBoxTabDuration;
		break;
	case tMenuBoxFadeModeShrinkBox:
		target = sPoint(m_size.m_x, 0.0f);
		cur = m_size;
		inv = 1.0f / g_menuBoxMainTime;
		break;
	case tMenuBoxFadeModeGrowBox:
		if (m_size.m_y < 0.01f) {
			m_size.m_x = m_NextMenuBoxSize.m_x;
		}
		target = m_NextMenuBoxSize;
		cur = m_size;
		inv = 1.0f / g_menuBoxMainTime;
		m_style = m_NextMenuBoxType;
		m_pos = m_NextMenuBoxPos;
		m_CurrMenuTrans = m_NextMenuTrans;
		m_CurrTabActive = m_NextTabActive;
		m_CurrTabPos = m_NextTabPos;
		break;
	case tMenuBoxFadeModeGrowTab:
		if (m_CurrTabSize.m_x < 0.01f) {
			m_CurrTabSize.m_y = m_NextTabSize.m_y;
		}
		target = m_NextTabSize;
		cur = m_CurrTabSize;
		inv = 1.0f / g_menuBoxTabDuration;
		break;
	default:
		return;
	}
	m_velocity = target;
	m_velocity -= cur;
	m_velocity *= inv;
}

// FUNCTION: LEGORACERS2 0x418ba0
void cMenuBox::SetUpMenuBoxOverlays(int p_style, const sPoint& p_pos, const sPoint& p_size, int p_second)
{
	sPoint corner;
	sPoint origin;
	cOverlay** mainp;
	cOverlay** shadowp;
	int base;
	int i;
	cTextureRect* entry;
	if (p_second != 0) {
		corner = MenuBoxTabCornerSize;
		mainp = &m_pTabOverlays[0];
		shadowp = &m_pTabShadowOverlays[0];
		origin = p_pos;
		base = p_style == tMenuBoxStyleStandardAlt ? 0xe0 : 0xd7;
	}
	else {
		switch (p_style) {
		case tMenuBoxStylePause:
			corner = MenuBoxPauseCornerSize;
			break;
		case tMenuBoxStyleViewPort:
			corner = MenuBoxViewPortCornerSize;
			break;
		default:
			corner = MenuBoxStandardCornerSize;
			break;
		}
		mainp = &m_pOverlays[0];
		shadowp = &m_shadow[0];
		origin = p_size;
		origin *= -0.5f;
		origin += p_pos;
		switch (p_style) {
		case tMenuBoxStyleStandardAlt:
			base = 0xbc;
			break;
		case tMenuBoxStylePause:
			base = 0xc5;
			break;
		case tMenuBoxStyleViewPort:
			base = 0xce;
			break;
		default:
			base = 0xb3;
			break;
		}
	}
	if (corner.m_x > p_size.m_x * 0.5f) {
		corner.m_x = p_size.m_x * 0.5f;
	}
	if (corner.m_y > p_size.m_y * 0.5f) {
		corner.m_y = p_size.m_y * 0.5f;
	}
	sPoint inner(p_size.m_x - (corner.m_x + corner.m_x), p_size.m_y - (corner.m_y + corner.m_y));
	sPoint pos(0.0f, 0.0f);
	sPoint size(0.0f, 0.0f);
	sPoint shadow = p_size;
	shadow.m_x = MenuBoxShadowOffsetMult.m_x * shadow.m_x;
	shadow.m_y = MenuBoxShadowOffsetMult.m_y * shadow.m_y;
	cOverlayTextureManager* mgr = gTheGameManager.m_pOverlayTextureManager;
	for (i = 0; i < 9; i++, mainp++, shadowp++) {
		switch (i) {
		case tMenuBoxPieceTopRight:
			pos.m_x = (p_size.m_x - corner.m_x) + pos.m_x;
			break;
		case tMenuBoxPieceBottomRight:
			pos.m_y = (p_size.m_y - corner.m_y) + pos.m_y;
			break;
		case tMenuBoxPieceBottomLeft:
			pos.m_x = pos.m_x - (p_size.m_x - corner.m_x);
			break;
		case tMenuBoxPieceTop:
			pos = origin;
			pos.m_x = origin.m_x + corner.m_x;
			size.m_x = inner.m_x;
			size.m_y = corner.m_y;
			break;
		case tMenuBoxPieceRight:
			pos = origin;
			pos.m_x = (p_size.m_x - corner.m_x) + origin.m_x;
			size.m_x = corner.m_x;
			size.m_y = inner.m_y;
			pos.m_y += corner.m_y;
			break;
		case tMenuBoxPieceBottom:
			pos = origin;
			pos.m_x = origin.m_x + corner.m_x;
			pos.m_y = (p_size.m_y - corner.m_y) + pos.m_y;
			size.m_x = inner.m_x;
			size.m_y = corner.m_y;
			break;
		case tMenuBoxPieceLeft:
			pos = origin;
			pos.m_y = origin.m_y + corner.m_y;
			size.m_x = corner.m_x;
			size.m_y = inner.m_y;
			break;
		case tMenuBoxPieceCentre:
			pos = origin;
			pos.m_x = origin.m_x + corner.m_x;
			size = inner;
			pos.m_y += corner.m_y;
			break;
		default: // tMenuBoxPieceTopLeft
			pos = origin;
			size = corner;
			break;
		}
		(*mainp)->SetPosition(pos);
		(*mainp)->SetSize(size);
		entry = mgr->FUN_inline_Entry(base + i);
		(*mainp)->SetTextureRect(*entry);
		(*mainp)->SetVisibility(1);
		if (m_CurrMenuTrans != 0) {
			(*mainp)->SetAlpha(200);
		}
		else {
			(*mainp)->SetAlpha(0xff);
		}
		sPoint shadowPos = pos;
		shadowPos += shadow;
		(*shadowp)->SetPosition(shadowPos);
		(*shadowp)->SetSize(size);
		(*shadowp)->SetTextureRect(*entry);
		(*shadowp)->SetVisibility(1);
	}
}

// FUNCTION: LEGORACERS2 0x418fd0
int cMenuBox::GetNextMenuType(int& p_style, int& p_extra)
{
	cMenuManager* menu = (cMenuManager*) m_source;
	int page = menu->m_target;
	if (page >= FirstSecondariesMenu && page <= LastSecondariesMenu) {
		// char local + if/else (as 0x410d70): the if/else folds to `and 1` after the char's movsx is fixed
		char c = ~menu->m_activePlayers;
		if (c & 1) {
			p_style = tMenuBoxStyleStandardAlt;
		}
		else {
			p_style = tMenuBoxStyleStandard;
		}
		p_extra = menu->m_menuHasTab;
		return page;
	}
	if ((page >= FirstPauseMenu && page <= LastPauseMenu) || page == tMenuPostRace) {
		p_style = tMenuBoxStylePause;
		p_extra = menu->m_menuHasTab;
		return page;
	}
	if (page == tMenuBootLoadGame || page == tMenuSparkyFoyer || page == tMenuSparkySaveGame || page == tMenuJumpPoint
		|| page == tMenuBonusAward) {
		p_style = tMenuBoxStyleStandard;
		p_extra = menu->m_menuHasTab;
		return page;
	}
	p_style = page != tMenuLoadSaveYesNo ? tMenuBoxStyleNone : tMenuBoxStyleStandard;
	p_extra = menu->m_menuHasTab;
	return page;
}

// FUNCTION: LEGORACERS2 0x419090
int cMenuBox::GetMenuBoxPosAndSize(int p_style, sPoint& p_pos, sPoint& p_size, sPoint& p_extraPos,
	sPoint& p_extraSize, int& p_dim)
{
	sPoint corner;
	sPoint min;
	sPoint max;
	sPoint extraMin;
	sPoint extraMax;
	int hasExtra;
	if (p_style != tMenuBoxStyleNone) {
		switch (p_style) {
		case tMenuBoxStylePause:
			corner = MenuBoxPauseBorderSize;
			break;
		case tMenuBoxStyleViewPort:
			corner = MenuBoxViewPortBorderSize;
			break;
		default:
			corner = MenuBoxStandardBorderSize;
			break;
		}
		min.m_x = 1.0f;
		min.m_y = 1.0f;
		max.m_x = 0.0f;
		max.m_y = 0.0f;
		extraMin.m_x = 1.0f;
		extraMin.m_y = 1.0f;
		extraMax.m_x = 0.0f;
		extraMax.m_y = 0.0f;
		hasExtra = 0;
		switch (m_kind) {
		case tMenuBoxModeMenu: {
			cMenuManager* menu = (cMenuManager*) m_source;
			if (!menu->GetMenuBounds(min, max)) {
				return 0;
			}
			if (menu->m_menuHasTab != 0) {
				hasExtra = 1;
				menu->GetMenuTabBounds(extraMin, extraMax);
			}
			p_dim = menu->m_menuTransparent;
			break;
		}
		case tMenuBoxModeMenuItem:
		case tMenuBoxModeYesNoSubMenu: {
			cMenuItem* item = (cMenuItem*) m_source;
			min = item->m_boundsMin;
			max = item->m_boundsMax;
			if (item->m_needsTab != 0) {
				hasExtra = 1;
				extraMin = item->m_menuItemTabBoundMin;
				extraMax = item->m_menuItemTabBoundMax;
			}
			p_dim = (p_style == tMenuBoxStyleViewPort);
			break;
		}
		case tMenuBoxModeMessageBox:
			((cMessageBox*) m_source)->GetBounds(min, max);
			p_dim = 0;
			break;
		}
		min.m_x = min.m_x - corner.m_x;
		min.m_y = min.m_y - corner.m_y;
		p_pos = min;
		float mx = max.m_x;
		max.m_x = mx + corner.m_x;
		float my = max.m_y;
		max.m_y = my + corner.m_y;
		p_pos.m_x = (max.m_x + p_pos.m_x) * 0.5f;
		p_pos.m_y = (max.m_y + p_pos.m_y) * 0.5f;
		p_size = max;
		p_size.m_x = p_size.m_x - min.m_x;
		p_size.m_y = p_size.m_y - min.m_y;
		if (hasExtra) {
			p_extraPos = extraMin;
			p_extraSize = extraMax;
			p_extraSize.m_x = p_extraSize.m_x - p_extraPos.m_x;
			p_extraSize.m_y = p_extraSize.m_y - p_extraPos.m_y;
			p_extraPos.m_x = MenuBoxTabOffset.m_x + p_extraPos.m_x;
			p_extraPos.m_y = MenuBoxTabOffset.m_y + p_extraPos.m_y;
			p_extraSize.m_x = p_extraSize.m_x - MenuBoxTabOffset.m_x;
			p_extraPos.m_y = p_extraPos.m_y - MenuBoxTabBorderSize.m_y;
			p_extraSize.m_x = MenuBoxTabBorderSize.m_x + p_extraSize.m_x;
			p_extraSize.m_y = MenuBoxTabBorderSize.m_y + p_extraSize.m_y;
			p_extraSize.m_y = p_extraSize.m_y + MenuBoxTabBorderSize.m_y;
			return 1;
		}
		p_extraPos = sPoint(0.0f, 0.0f);
		p_extraSize = sPoint(0.0f, 0.0f);
		return 1;
	}
	else {
		p_pos = sPoint(0.0f, 0.0f);
		p_size = sPoint(0.0f, 0.0f);
		p_extraPos = sPoint(0.0f, 0.0f);
		p_extraSize = sPoint(0.0f, 0.0f);
		p_dim = 0;
		return 1;
	}
}

// PS2 cMenuBoxManager::cMenuBoxManager() (Menu Box.cpp, out of line). Its code is identical to String24's clearing
// constructor, so the linker folded the two (gameflow.cpp's `new cMenuBoxManager` calls 0x4a2170).
// FUNCTION: LEGORACERS2 0x4a2170 FOLDED
cMenuBoxManager::cMenuBoxManager()
{
	memset(m_boxes, 0, sizeof(m_boxes));
}

// FUNCTION: LEGORACERS2 0x419410
void cMenuBoxManager::Initialise()
{
	m_CurrMenuType = tMenuTypeInvalid;
	m_NextMenuType = tMenuTypeInvalid;
	m_Mode = tMBMModeOff;
	cMenuBox** box = m_boxes;
	for (int i = 6; i; i--) {
		if (*box == 0) {
			cMenuBox* tip = new cMenuBox;
			*box = tip;
			tip->ShutDown();
		}
		box++;
	}
	m_boxes[1]->m_type = 10;
}

// FUNCTION: LEGORACERS2 0x419470
void cMenuBoxManager::ShutDown()
{
	if (m_Mode) {
		gTheGameManager.m_pOverlayTextureManager->RemoveMenuBoxTextures(m_Mode);
	}
	cMenuBox** box = &m_boxes[5];
	for (int i = 6; i; i--) {
		if (*box) {
			(*box)->ReleaseOverlays();
			if (*box) {
				delete *box;
			}
			*box = 0;
		}
		box--;
	}
}

// FUNCTION: LEGORACERS2 0x4194c0
void cMenuBoxManager::Begin(eMBMMode p_hud)
{
	if (m_Mode == tMBMModeOff && p_hud != tMBMModeOff) {
		m_Mode = p_hud;
		gTheGameManager.m_pOverlayTextureManager->LoadMenuBoxTextures(p_hud);
		SwitchOnOff(1);
	}
}

// FUNCTION: LEGORACERS2 0x4194f0
void cMenuBoxManager::End()
{
	if (m_Mode) {
		gTheGameManager.m_pOverlayTextureManager->RemoveMenuBoxTextures(m_Mode);
		SwitchOnOff(0);
		m_Mode = tMBMModeOff;
	}
}

// FUNCTION: LEGORACERS2 0x419520
void cMenuBoxManager::Update(float p_time)
{
	if (m_enabled && m_Mode) {
		cMenuManager* menu = gTheGameManager.m_pMenuManager;
		if (menu->m_screen != m_CurrMenuType) {
			m_CurrMenuType = menu->m_screen;
			int count = 3;
			cMenuBox** box = &m_boxes[3];
			cMenuItem** item = menu->pMenuItems;
			for (int i = 18; i; i--) {
				cMenuItem* it = *item;
				if (it && it->m_active && it->m_needsMenuBox) {
					count++;
					(*box++)->Begin(tMenuBoxModeMenuItem, it);
				}
				item++;
			}
			for (; count <= 5; count++) {
				m_boxes[count]->End();
			}
		}
		if (menu->m_target != m_NextMenuType) {
			m_NextMenuType = menu->m_target;
			cMenuBox** box = &m_boxes[3];
			for (int n = 3; n; n--) {
				(*box)->Fade();
				box++;
			}
		}
		cMenuBox* box2 = m_boxes[2];
		if (menu->m_yesNoSubMenuActive != 0) {
			if (box2->m_kind == tMenuBoxModeOff) {
				box2->Begin(tMenuBoxModeYesNoSubMenu, menu->m_pYesNoSubItem);
			}
		}
		else if (box2->m_kind != tMenuBoxModeOff) {
			box2->End();
		}
		cMessageBox* pair = gTheGameManager.m_pSecondaryManager->m_pMessageBox;
		cMenuBox* box1 = m_boxes[1];
		eMenuBoxMode kind = box1->m_kind;
		if (pair->m_texts[0] != 0) {
			if (kind == tMenuBoxModeOff) {
				box1->Begin(tMenuBoxModeMessageBox, pair);
			}
		}
		else {
			eMenuBoxFadeMode phase = box1->m_phase;
			if (kind != tMenuBoxModeOff && phase != tMenuBoxFadeModeShrinkTab && phase != tMenuBoxFadeModeShrinkBox) {
				box1->Fade();
			}
		}
		cMenuBox** box = m_boxes;
		for (int n = 6; n; n--) {
			(*box)->Update(p_time);
			box++;
		}
	}
}

// FUNCTION: LEGORACERS2 0x419680
void cMenuBoxManager::SwitchOnOff(int p_enable)
{
	// 0x4196a8 is the tail of this function (the hide loop), not a function of its own.
	if (m_Mode != tMBMModeOff || p_enable != 0) {
		m_enabled = p_enable;
		if (p_enable != 0) {
			m_boxes[0]->Begin(tMenuBoxModeMenu, gTheGameManager.m_pMenuManager);
			return;
		}
		cMenuBox** box = m_boxes;
		for (int i = 6; i; i--) {
			(*box)->End();
			box++;
		}
	}
}
