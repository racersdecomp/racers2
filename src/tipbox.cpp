#include "speedconv.h"
#include "tipbox.h"

#include "maths.h"
#include "gameview.h"
#include "menuitems.h"
#include "menulist.h"
#include "textpair.h"
#include "gameflow.h"
#include "frontend.h"

// 0x417a00 (jmp thunk) / 0x417a10: dynamic initialiser of this unit's DOUBLE_PI (0x5611c0, maths.h).
// Not annotated. The initialisers of the globals below (0x417a30 - 0x417cf0, each behind a jmp
// thunk) are not annotated either.
// match-only: eleven of the globals below have stand-in names chosen so the D10 hash buckets give
// the original's .bss order (0x561160 - 0x5611d8, DOUBLE_PI at 0x5611c0); the controlconfig loop end
// 0x561170 (0x4167e0) then names TipExtraTime as in the original. No PS2 names exist for this unit.

// GLOBAL: LEGORACERS2 0x5301d4
const float c_tipHalf = 0.5f;


// Phase durations (seconds).
// GLOBAL: LEGORACERS2 0x561170
const float TipExtraTime = c_tipHalf * 0.15f;

// GLOBAL: LEGORACERS2 0x56118c
const float g_tipMainTime = c_tipHalf * 0.35f;

// GLOBAL: LEGORACERS2 0x5611d0
const float g_tipStart = c_tipHalf;

// GLOBAL: LEGORACERS2 0x561188
const float TipBoxMainStartMark = g_tipStart - TipExtraTime;

// GLOBAL: LEGORACERS2 0x5611a0
const float s_tipGrowStartSecs = TipBoxMainStartMark - g_tipMainTime;

// GLOBAL: LEGORACERS2 0x5611b0
const float TipBoxGrowEnd = s_tipGrowStartSecs - g_tipMainTime;

// Corner sizes of the frame styles (style 2, 3, others) and of the extra frame, shadow offsets and
// the margins of the extra frame.
// GLOBAL: LEGORACERS2 0x5611d8
sVec2 g_TipBoxShadowDefaultVal(1.0f / 16.0f, 1.0f / 12.0f);

// GLOBAL: LEGORACERS2 0x561160
sVec2 g_tipCornerDefault(0.04f, 0.04f);

// GLOBAL: LEGORACERS2 0x5611b8
sVec2 TipBoxShadowStyle2Vec(0.125f, 1.0f / 6.0f);

// GLOBAL: LEGORACERS2 0x561168
sVec2 g_tipBoxCornerStyle2(0.1f, 0.1f);

// GLOBAL: LEGORACERS2 0x561198
sVec2 s_tipBoxShadowStyle3(1.0f / 32.0f, 1.0f / 24.0f);

// GLOBAL: LEGORACERS2 0x5611c8
sVec2 g_tipCornerStyle3(0.01f, 0.01f);

// GLOBAL: LEGORACERS2 0x561178
sVec2 g_tipExtraCorner(1.0f / 16.0f, 1.0f / 12.0f);

// GLOBAL: LEGORACERS2 0x5611a8
sVec2 g_TipBoxExtraSizeDef(0.02f, 0.02f);

// GLOBAL: LEGORACERS2 0x561180
sVec2 g_TipBoxExtraOffsetDef = sVec2(-0.01f, 0.0f);

// GLOBAL: LEGORACERS2 0x561190
sVec2 g_TipBoxShadowScaleDef(0.015f, 0.015f);

// FUNCTION: LEGORACERS2 0x417d10
cMenuBox::cMenuBox()
{
	m_type = 6;
	for (int i = 0; i < 9; i++) {
		m_pOverlays[i] = 0;
		m_shadow[i] = 0;
		m_extra[i] = 0;
		m_pTabShadowOverlays[i] = 0;
	}
}

// FUNCTION: LEGORACERS2 0x417d40
void cMenuBox::ShutDown()
{
	m_kind = tMenuBoxModeOff;
	m_source = 0;
	m_phase = tMenuBoxFadeModeOff;
	m_velocity = sVec2(0.0f, 0.0f);
	m_timer = 0.0f;
	m_unk0x64 = -1;
	m_style = -1;
	m_NextMenuBoxType = -1;
	m_pos = sVec2(0.0f, 0.0f);
	m_NextMenuBoxPos = sVec2(0.0f, 0.0f);
	m_size = sVec2(0.0f, 0.0f);
	m_NextMenuBoxSize = sVec2(0.0f, 0.0f);
	m_CurrMenuTrans = 0;
	m_NextMenuTrans = 0;
	m_CurrTabActive = 0;
	m_NextTabActive = 0;
	m_CurrTabPos = sVec2(0.0f, 0.0f);
	m_NextTabPos = sVec2(0.0f, 0.0f);
	m_extraSize = sVec2(0.0f, 0.0f);
	m_NextTabSize = sVec2(0.0f, 0.0f);
}

// FUNCTION: LEGORACERS2 0x417e30
void cMenuBox::FUN_00417e30()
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
		int flag = item->m_unk0x24;
		cUnk0x5544a8* mgr = g_unk0x5544a8;
		if (flag == 0) {
			m_NextMenuBoxType = 3;
		}
		else if ((~mgr->m_unk0x218 & 1) == 0) {
			m_NextMenuBoxType = 0;
		}
		else {
			m_NextMenuBoxType = 1;
		}
		m_NextTabActive = item->m_unk0x20;
		int type = 6;
		if (flag == 0) {
			type = 7;
		}
		m_type = type;
		GetMenuBoxPosAndSize(m_NextMenuBoxType, &m_NextMenuBoxPos, &m_NextMenuBoxSize, &m_NextTabPos, &m_NextTabSize, &m_NextMenuTrans);
		m_timer = s_tipGrowStartSecs;
		m_phase = tMenuBoxFadeModeGrowBox;
		SetUpShrinkGrow(tMenuBoxFadeModeGrowBox);
		main = 1;
		extra = m_NextTabActive;
		break;
	}
	case tMenuBoxModeYesNoSubMenu:
		m_NextMenuBoxType = 0;
		m_NextTabActive = 0;
		m_type = 10;
		GetMenuBoxPosAndSize(0, &m_NextMenuBoxPos, &m_NextMenuBoxSize, &m_NextTabPos, &m_NextTabSize, &m_NextMenuTrans);
		m_timer = s_tipGrowStartSecs;
		m_phase = tMenuBoxFadeModeGrowBox;
		SetUpShrinkGrow(tMenuBoxFadeModeGrowBox);
		main = 1;
		extra = 0;
		break;
	case tMenuBoxModeMessageBox:
		m_NextMenuBoxType = 0;
		m_NextTabActive = 0;
		GetMenuBoxPosAndSize(0, &m_NextMenuBoxPos, &m_NextMenuBoxSize, &m_NextTabPos, &m_NextTabSize, &m_NextMenuTrans);
		m_timer = s_tipGrowStartSecs;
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
		sSpriteDescPod desc;
		desc.m_unk0x44 = 7;
		*(sColor*) &desc.m_color = sColor(0xff, 0xff, 0xff, 0xc8);
		if (p_main) {
			for (int i = 0; i < 9; i++) {
				if (!m_pOverlays[i]) {
					m_pOverlays[i] = g_overlayManager.GetOverlay((const sOverlaySpriteDesc*) &desc);
					m_pOverlays[i]->SetVisibility(0);
					m_pOverlays[i]->SetLayer(m_type);
				}
				if (!m_shadow[i]) {
					m_shadow[i] = g_overlayManager.GetOverlay((const sOverlaySpriteDesc*) &desc);
					m_shadow[i]->SetVisibility(0);
					m_shadow[i]->SetLayer(5);
					m_shadow[i]->SetColour((unsigned int*) &sColor(0, 0, 0, 0x80));
				}
			}
		}
		if (p_extra) {
			for (int i = 0; i < 9; i++) {
				if (!m_extra[i]) {
					m_extra[i] = g_overlayManager.GetOverlay((const sOverlaySpriteDesc*) &desc);
					m_extra[i]->SetVisibility(0);
					m_extra[i]->SetLayer(7);
				}
				if (!m_pTabShadowOverlays[i]) {
					m_pTabShadowOverlays[i] = g_overlayManager.GetOverlay((const sOverlaySpriteDesc*) &desc);
					m_pTabShadowOverlays[i]->SetVisibility(0);
					m_pTabShadowOverlays[i]->SetLayer(5);
					m_pTabShadowOverlays[i]->SetColour((unsigned int*) &sColor(0, 0, 0, 0x80));
				}
			}
		}
	}
}

// FUNCTION: LEGORACERS2 0x4181c0
void cMenuBox::ReturnOverlays()
{
	cOverlay** p = &m_extra[8];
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
			m_timer = g_tipStart;
			SetUpShrinkGrow(tMenuBoxFadeModeShrinkTab);
		}
	}
}

// FUNCTION: LEGORACERS2 0x418260
void cMenuBox::End()
{
	m_kind = tMenuBoxModeOff;
	m_phase = tMenuBoxFadeModeOff;
	FUN_004189a0();
}

// FUNCTION: LEGORACERS2 0x418280
void cMenuBox::Update(float p_time)
{
	eMenuBoxMode kind = m_kind;
	eMenuBoxFadeMode phase;
	float dt;
	float step;
	int page;
	sPoint2 pos;
	sPoint2 size;
	sPoint2 curPos;
	sPoint2 curSize;
	if (kind == tMenuBoxModeOff) {
		return;
	}
	if (kind == tMenuBoxModeMenu) {
		page = GetNextMenuType(&m_NextMenuBoxType, &m_NextTabActive);
		if (page != m_unk0x64 && g_unk0x5544a8->m_unk0x1a4 != 0) {
			m_unk0x64 = page;
			m_phase = tMenuBoxFadeModeShrinkTab;
			m_timer = g_tipStart;
			SetUpShrinkGrow(tMenuBoxFadeModeShrinkTab);
		}
	}
	else if ((kind == tMenuBoxModeMessageBox || kind == tMenuBoxModeYesNoSubMenu) && *(int*) m_source != 0) {
		GetMenuBoxPosAndSize(m_NextMenuBoxType, &pos, &size, &m_NextTabPos, &m_NextTabSize, &m_NextMenuTrans);
		if (m_phase == tMenuBoxFadeModeOff) {
			curPos = m_pos;
			curSize = m_size;
		}
		else {
			curPos = m_NextMenuBoxPos;
			curSize = m_NextMenuBoxSize;
		}
		if (FUN_inline_AbsBits(curPos.m_x - pos.m_x) <= 0.0001f && FUN_inline_AbsBits(curPos.m_y - pos.m_y) <= 0.0001f
			&& FUN_inline_AbsBits(curSize.m_x - size.m_x) <= 0.0001f
			&& FUN_inline_AbsBits(curSize.m_y - size.m_y) <= 0.0001f) {
		}
		else {
			m_NextMenuBoxPos = pos;
			m_NextMenuBoxSize = size;
			m_timer = s_tipGrowStartSecs;
			m_phase = tMenuBoxFadeModeGrowBox;
			SetUpShrinkGrow(tMenuBoxFadeModeGrowBox);
		}
	}
	dt = m_timer - p_time;
	phase = m_phase;
	m_timer = dt;
	if (phase == tMenuBoxFadeModeShrinkTab) {
		step = p_time;
		if (dt < TipBoxMainStartMark) {
			step = (dt - TipBoxMainStartMark) + p_time;
		}
		if (m_CurrTabActive) {
			sPoint2 v = m_velocity;
			v *= step;
			m_extraSize += v;
			if (m_extraSize.m_x < 0.0f) {
				m_extraSize.m_x = 0.0f;
			}
			if (m_extraSize.m_y < 0.0f) {
				m_extraSize.m_y = 0.0f;
			}
			SetUpMenuBoxOverlays(m_style, &m_CurrTabPos, &m_extraSize, 1);
		}
		p_time = p_time - step;
		if (m_timer <= TipBoxMainStartMark) {
			m_phase = tMenuBoxFadeModeShrinkBox;
			SetUpShrinkGrow(tMenuBoxFadeModeShrinkBox);
		}
	}
	if (m_phase == tMenuBoxFadeModeShrinkBox) {
		step = p_time;
		if (m_timer < s_tipGrowStartSecs) {
			step = (m_timer - s_tipGrowStartSecs) + p_time;
		}
		if (m_style != -1) {
			sPoint2 v = m_velocity;
			v *= step;
			m_size += v;
			if (m_size.m_x < 0.0f) {
				m_size.m_x = 0.0f;
			}
			if (m_size.m_y < 0.0f) {
				m_size.m_y = 0.0f;
			}
			SetUpMenuBoxOverlays(m_style, &m_pos, &m_size, 0);
		}
		p_time = p_time - step;
		if (m_timer <= s_tipGrowStartSecs) {
			if (m_kind == tMenuBoxModeMenu) {
				if (GetMenuBoxPosAndSize(m_NextMenuBoxType, &m_NextMenuBoxPos, &m_NextMenuBoxSize, &m_NextTabPos, &m_NextTabSize, &m_NextMenuTrans)) {
					m_phase = tMenuBoxFadeModeGrowBox;
					SetUpShrinkGrow(tMenuBoxFadeModeGrowBox);
					ReturnOverlays();
					GrabOverlays(m_NextMenuBoxType != -1, m_NextTabActive);
				}
			}
			else {
				End();
			}
		}
	}
	if (m_phase == tMenuBoxFadeModeGrowBox) {
		step = p_time;
		if (m_timer < TipBoxGrowEnd) {
			step = (m_timer - TipBoxGrowEnd) + p_time;
		}
		if (m_style != -1) {
			sPoint2 v = m_velocity;
			v *= step;
			m_size += v;
			SetUpMenuBoxOverlays(m_style, &m_pos, &m_size, 0);
		}
		p_time = p_time - step;
		if (m_timer <= TipBoxGrowEnd) {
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
			sPoint2 v = m_velocity;
			v *= step;
			m_extraSize += v;
			SetUpMenuBoxOverlays(m_style, &m_CurrTabPos, &m_extraSize, 1);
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
	sVec2 min = m_size;
	min *= -0.5f;
	min += m_pos;
	sVec2 max = min;
	max += m_size;
	sVec2 corner;
	switch (m_style) {
	case 2:
		corner = g_tipBoxCornerStyle2;
		break;
	case 3:
		corner = g_tipCornerStyle3;
		break;
	default:
		corner = g_tipCornerDefault;
		break;
	}
	min += corner;
	max -= corner;
	switch (m_kind) {
	case tMenuBoxModeMenu: {
		cUnk0x5544a8* mgr = (cUnk0x5544a8*) m_source;
		mgr->SetMenuClipWindow(&min, &max);
		if (m_CurrTabActive) {
			sVec2 extraMin = m_CurrTabPos;
			sVec2 extraMax = extraMin;
			extraMax += m_extraSize;
			mgr->SetTabClipWindow(&extraMin, &extraMax);
		}
		break;
	}
	case tMenuBoxModeMenuItem:
	case tMenuBoxModeYesNoSubMenu:
		((cMenuItem*) m_source)->SetClipWindow(&min, &max);
		break;
	case tMenuBoxModeMessageBox:
		((cMessageBox*) m_source)->SetClipWindow(&min, &max);
		break;
	}
}

// FUNCTION: LEGORACERS2 0x4189a0
void cMenuBox::FUN_004189a0()
{
	ReturnOverlays();
	m_unk0x64 = -1;
	m_style = -1;
	m_size = sVec2(0.0f, 0.0f);
	m_CurrTabActive = 0;
	m_extraSize = sVec2(0.0f, 0.0f);
}

// FUNCTION: LEGORACERS2 0x418a10
void cMenuBox::SetUpShrinkGrow(eMenuBoxFadeMode p_phase)
{
	sVec2 target;
	sVec2 cur;
	float inv;
	switch (p_phase) {
	case tMenuBoxFadeModeShrinkTab:
		target = sVec2(0.0f, m_extraSize.m_y);
		cur = m_extraSize;
		inv = 1.0f / TipExtraTime;
		break;
	case tMenuBoxFadeModeShrinkBox:
		target = sVec2(m_size.m_x, 0.0f);
		cur = m_size;
		inv = 1.0f / g_tipMainTime;
		break;
	case tMenuBoxFadeModeGrowBox:
		if (m_size.m_y < 0.01f) {
			m_size.m_x = m_NextMenuBoxSize.m_x;
		}
		target = m_NextMenuBoxSize;
		cur = m_size;
		inv = 1.0f / g_tipMainTime;
		m_style = m_NextMenuBoxType;
		m_pos = m_NextMenuBoxPos;
		m_CurrMenuTrans = m_NextMenuTrans;
		m_CurrTabActive = m_NextTabActive;
		m_CurrTabPos = m_NextTabPos;
		break;
	case tMenuBoxFadeModeGrowTab:
		if (m_extraSize.m_x < 0.01f) {
			m_extraSize.m_y = m_NextTabSize.m_y;
		}
		target = m_NextTabSize;
		cur = m_extraSize;
		inv = 1.0f / TipExtraTime;
		break;
	default:
		return;
	}
	m_velocity = target;
	m_velocity -= cur;
	m_velocity *= inv;
}

// FUNCTION: LEGORACERS2 0x418ba0
void cMenuBox::SetUpMenuBoxOverlays(int p_style, sPoint2* p_pos, sPoint2* p_size, int p_second)
{
	sVec2 corner;
	sVec2 origin;
	cOverlay** mainp;
	cOverlay** shadowp;
	int base;
	int j;
	sSpriteTexEntry* entry;
	if (p_second != 0) {
		corner = g_tipExtraCorner;
		mainp = &m_extra[0];
		shadowp = &m_pTabShadowOverlays[0];
		origin = *p_pos;
		base = p_style == 1 ? 0xe0 : 0xd7;
	}
	else {
		switch (p_style) {
		case 2:
			corner = TipBoxShadowStyle2Vec;
			break;
		case 3:
			corner = s_tipBoxShadowStyle3;
			break;
		default:
			corner = g_TipBoxShadowDefaultVal;
			break;
		}
		mainp = &m_pOverlays[0];
		shadowp = &m_shadow[0];
		origin = *p_size;
		// match-only (rsr1, ilsolve callname + merge from the restored clamp form, 91.97 -> 93.84): the scaled
		// origin's reference is held in the variable that later holds the texture entry (dead value, reassigned below).
		entry = (sSpriteTexEntry*) &(origin *= -0.5f);
		origin += *p_pos;
		switch (p_style) {
		case 1:
			base = 0xbc;
			break;
		case 2:
			base = 0xc5;
			break;
		case 3:
			base = 0xce;
			break;
		default:
			base = 0xb3;
			break;
		}
	}
	if (corner.m_x > p_size->m_x * 0.5f) {
		corner.m_x = p_size->m_x * 0.5f;
	}
	// match-only (rsr1): only the test reads the named height; deep10's form named it in the clamp arm instead
	// (a local optimum, 91.97); re-searching from the unnamed form found this plus the entry merge above.
	float h = p_size->m_y;
	if (corner.m_y > h * 0.5f) {
		corner.m_y = p_size->m_y * 0.5f;
	}
	sVec2 inner(p_size->m_x - (corner.m_x + corner.m_x), p_size->m_y - (corner.m_y + corner.m_y));
	j = -1;
	entry = &g_unk0x554488->m_entries[base];
	sVec2 shadow = *p_size;
	sVec2 pos(0.0f, 0.0f);
	sVec2 size(0.0f, 0.0f);
	shadow.m_x = g_TipBoxShadowScaleDef.m_x * shadow.m_x;
	shadow.m_y = g_TipBoxShadowScaleDef.m_y * shadow.m_y;
	for (; j + 1 < 9; j++) {
		switch (j) {
		case 0:
			pos.m_x = (p_size->m_x - corner.m_x) + pos.m_x;
			break;
		case 1:
			pos.m_y = (p_size->m_y - corner.m_y) + pos.m_y;
			break;
		case 2:
			pos.m_x = pos.m_x - (p_size->m_x - corner.m_x);
			break;
		case 3:
			pos = origin;
			pos.m_x = origin.m_x + corner.m_x;
			size.m_x = inner.m_x;
			size.m_y = corner.m_y;
			break;
		case 4:
			pos = origin;
			pos.m_x = (p_size->m_x - corner.m_x) + origin.m_x;
			size.m_x = corner.m_x;
			size.m_y = inner.m_y;
			pos.m_y += corner.m_y;
			break;
		case 5:
			pos = origin;
			pos.m_x = origin.m_x + corner.m_x;
			pos.m_y = (p_size->m_y - corner.m_y) + pos.m_y;
			size.m_x = inner.m_x;
			size.m_y = corner.m_y;
			break;
		case 6:
			pos = origin;
			pos.m_y = origin.m_y + corner.m_y;
			size.m_x = corner.m_x;
			size.m_y = inner.m_y;
			break;
		case 7:
			pos = origin;
			pos.m_x = origin.m_x + corner.m_x;
			size = inner;
			pos.m_y += corner.m_y;
			break;
		default:
			pos = origin;
			size = corner;
			break;
		}
		(*mainp)->SetPosition(&pos);
		(*mainp)->SetSize(&size);
		*(sSpriteTexEntry*) ((char*) *mainp + 0x30) = *entry;
		(*mainp)->SetVisibility(1);
		if (m_CurrMenuTrans != 0) {
			(*mainp)->SetAlpha(200);
		}
		else {
			(*mainp)->SetAlpha(0xff);
		}
		sVec2 shadowPos = pos;
		shadowPos += shadow;
		(*shadowp)->SetPosition(&shadowPos);
		(*shadowp)->SetSize(&size);
		*(sSpriteTexEntry*) ((char*) *shadowp + 0x30) = *entry;
		(*shadowp)->SetVisibility(1);
		entry++;
		mainp++;
		shadowp++;
	}
}

// FUNCTION: LEGORACERS2 0x418fd0
int cMenuBox::GetNextMenuType(int* p_style, int* p_extra)
{
	cUnk0x5544a8* menu = (cUnk0x5544a8*) m_source;
	int page = menu->m_target;
	if (page >= 1 && page <= 0x22) {
		// char local + if/else (as 0x410d70): the if/else folds to `and 1` after the char's movsx is fixed
		char c = ~menu->m_unk0x218;
		if (c & 1) {
			*p_style = 1;
		}
		else {
			*p_style = 0;
		}
		*p_extra = menu->m_unk0x1dc;
		return page;
	}
	if ((page >= 0x23 && page <= 0x28) || page == 0x29) {
		*p_style = 2;
		*p_extra = menu->m_unk0x1dc;
		return page;
	}
	if (page == 0x2b || page == 0x2d || page == 0x2e || page == 0x2f || page == 0x30) {
		*p_style = 0;
		*p_extra = menu->m_unk0x1dc;
		return page;
	}
	*p_style = page != 0x2a ? -1 : 0;
	*p_extra = menu->m_unk0x1dc;
	return page;
}

// FUNCTION: LEGORACERS2 0x419090
int cMenuBox::GetMenuBoxPosAndSize(int p_style, sPoint2* p_pos, sPoint2* p_size, sPoint2* p_extraPos,
	sPoint2* p_extraSize, int* p_dim)
{
	sPoint2 corner;
	sPoint2 min;
	sPoint2 max;
	sPoint2 extraMin;
	sPoint2 extraMax;
	int hasExtra;
	if (p_style != -1) {
		switch (p_style) {
		case 2:
			corner = g_tipBoxCornerStyle2;
			break;
		case 3:
			corner = g_tipCornerStyle3;
			break;
		default:
			corner = g_tipCornerDefault;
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
			cUnk0x5544a8* menu = (cUnk0x5544a8*) m_source;
			if (!menu->FindMenuMaxStringWidth((float*) &min, (float*) &max)) {
				return 0;
			}
			if (menu->m_unk0x1dc != 0) {
				hasExtra = 1;
				menu->GetMenuBounds((float*) &extraMin, (float*) &extraMax);
			}
			*p_dim = menu->m_unk0x1ec;
			break;
		}
		case tMenuBoxModeMenuItem:
		case tMenuBoxModeYesNoSubMenu: {
			cMenuItem* item = (cMenuItem*) m_source;
			min = item->m_boundsMin;
			max = item->m_boundsMax;
			if (item->m_unk0x20 != 0) {
				hasExtra = 1;
				extraMin = item->m_unk0x38;
				extraMax = item->m_unk0x40;
			}
			*p_dim = (p_style == 3);
			break;
		}
		case tMenuBoxModeMessageBox:
			((cMessageBox*) m_source)->GetBounds((sVec2*) &min, (sVec2*) &max);
			*p_dim = 0;
			break;
		}
		min.m_x = min.m_x - corner.m_x;
		min.m_y = min.m_y - corner.m_y;
		*p_pos = min;
		float mx = max.m_x;
		max.m_x = mx + corner.m_x;
		float my = max.m_y;
		max.m_y = my + corner.m_y;
		p_pos->m_x = (max.m_x + p_pos->m_x) * 0.5f;
		p_pos->m_y = (max.m_y + p_pos->m_y) * 0.5f;
		*p_size = max;
		p_size->m_x = p_size->m_x - min.m_x;
		p_size->m_y = p_size->m_y - min.m_y;
		if (hasExtra) {
			*p_extraPos = extraMin;
			*p_extraSize = extraMax;
			p_extraSize->m_x = p_extraSize->m_x - p_extraPos->m_x;
			p_extraSize->m_y = p_extraSize->m_y - p_extraPos->m_y;
			p_extraPos->m_x = g_TipBoxExtraOffsetDef.m_x + p_extraPos->m_x;
			p_extraPos->m_y = g_TipBoxExtraOffsetDef.m_y + p_extraPos->m_y;
			p_extraSize->m_x = p_extraSize->m_x - g_TipBoxExtraOffsetDef.m_x;
			p_extraPos->m_y = p_extraPos->m_y - g_TipBoxExtraSizeDef.m_y;
			p_extraSize->m_x = g_TipBoxExtraSizeDef.m_x + p_extraSize->m_x;
			p_extraSize->m_y = g_TipBoxExtraSizeDef.m_y + p_extraSize->m_y;
			p_extraSize->m_y = p_extraSize->m_y + g_TipBoxExtraSizeDef.m_y;
			return 1;
		}
		*p_extraPos = sVec2(0.0f, 0.0f);
		*p_extraSize = sVec2(0.0f, 0.0f);
		return 1;
	}
	else {
		*p_pos = sVec2(0.0f, 0.0f);
		*p_size = sVec2(0.0f, 0.0f);
		*p_extraPos = sVec2(0.0f, 0.0f);
		*p_extraSize = sVec2(0.0f, 0.0f);
		*p_dim = 0;
		return 1;
	}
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
		g_unk0x554488->RemoveMenuBoxTextures(m_Mode);
	}
	cMenuBox** box = &m_boxes[5];
	for (int i = 6; i; i--) {
		if (*box) {
			(*box)->FUN_00417e30();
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
		g_unk0x554488->LoadMenuBoxTextures(p_hud);
		SwitchOnOff(1);
	}
}

// FUNCTION: LEGORACERS2 0x4194f0
void cMenuBoxManager::End()
{
	if (m_Mode) {
		g_unk0x554488->RemoveMenuBoxTextures(m_Mode);
		SwitchOnOff(0);
		m_Mode = tMBMModeOff;
	}
}

// FUNCTION: LEGORACERS2 0x419520
void cMenuBoxManager::Update(float p_time)
{
	if (m_enabled && m_Mode) {
		cUnk0x5544a8* menu = g_unk0x5544a8;
		if (menu->m_screen != m_CurrMenuType) {
			m_CurrMenuType = menu->m_screen;
			int count = 3;
			cMenuBox** box = &m_boxes[3];
			cMenuItem** item = menu->pMenuItems;
			for (int i = 18; i; i--) {
				cMenuItem* it = *item;
				if (it && it->m_active && it->m_unk0x1c) {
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
		if (menu->m_unk0x208 != 0) {
			if (box2->m_kind == tMenuBoxModeOff) {
				box2->Begin(tMenuBoxModeYesNoSubMenu, (void*) menu->m_unk0x20c);
			}
		}
		else if (box2->m_kind != tMenuBoxModeOff) {
			box2->End();
		}
		cMessageBox* pair = g_unk0x554470->m_unk0x8c;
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
			m_boxes[0]->Begin(tMenuBoxModeMenu, g_unk0x5544a8);
			return;
		}
		cMenuBox** box = m_boxes;
		for (int i = 6; i; i--) {
			(*box)->End();
			box++;
		}
	}
}
