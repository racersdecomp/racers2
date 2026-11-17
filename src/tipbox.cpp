#include "tipbox.h"

#include "maths.h"
#include "gameview.h"
#include "menuitems.h"
#include "menulist.h"
#include "textpair.h"
#include "gameflow.h"
#include "frontend.h"

// 0x417a00 (jmp thunk) / 0x417a10: dynamic initialiser of this unit's g_twoPi (0x5611c0, maths.h).
// Not annotated. The initialisers of the globals below (0x417a30 - 0x417cf0, each behind a jmp
// thunk) are not annotated either.

// GLOBAL: LEGORACERS2 0x5301d4
const float c_tipHalf = 0.5f;


// Phase durations (seconds).
// GLOBAL: LEGORACERS2 0x561170
const float g_tipExtraTime = c_tipHalf * 0.15f;

// GLOBAL: LEGORACERS2 0x56118c
const float g_tipMainTime = c_tipHalf * 0.35f;

// GLOBAL: LEGORACERS2 0x5611d0
const float g_tipStart = c_tipHalf;

// GLOBAL: LEGORACERS2 0x561188
const float g_tipMainStart = g_tipStart - g_tipExtraTime;

// GLOBAL: LEGORACERS2 0x5611a0
const float g_tipGrowStart = g_tipMainStart - g_tipMainTime;

// GLOBAL: LEGORACERS2 0x5611b0
const float g_tipGrowEnd = g_tipGrowStart - g_tipMainTime;

// Corner sizes of the frame styles (style 2, 3, others) and of the extra frame, shadow offsets and
// the margins of the extra frame.
// GLOBAL: LEGORACERS2 0x5611d8
sVec2 g_tipShadowDefault(1.0f / 16.0f, 1.0f / 12.0f);

// GLOBAL: LEGORACERS2 0x561160
sVec2 g_tipCornerDefault(0.04f, 0.04f);

// GLOBAL: LEGORACERS2 0x5611b8
sVec2 g_tipShadowStyle2(0.125f, 1.0f / 6.0f);

// GLOBAL: LEGORACERS2 0x561168
sVec2 g_tipCornerStyle2(0.1f, 0.1f);

// GLOBAL: LEGORACERS2 0x561198
sVec2 g_tipShadowStyle3(1.0f / 32.0f, 1.0f / 24.0f);

// GLOBAL: LEGORACERS2 0x5611c8
sVec2 g_tipCornerStyle3(0.01f, 0.01f);

// GLOBAL: LEGORACERS2 0x561178
sVec2 g_tipExtraCorner(1.0f / 16.0f, 1.0f / 12.0f);

// GLOBAL: LEGORACERS2 0x5611a8
sVec2 g_tipExtraSize(0.02f, 0.02f);

// GLOBAL: LEGORACERS2 0x561180
sVec2 g_tipExtraOffset = sVec2(-0.01f, 0.0f);

// GLOBAL: LEGORACERS2 0x561190
sVec2 g_tipShadowScale(0.015f, 0.015f);

// FUNCTION: LEGORACERS2 0x417d10
cGfTipBox::cGfTipBox()
{
	m_type = 6;
	for (int i = 0; i < 9; i++) {
		m_main[i] = 0;
		m_shadow[i] = 0;
		m_extra[i] = 0;
		m_extraShadow[i] = 0;
	}
}

// FUNCTION: LEGORACERS2 0x417d40
void cGfTipBox::FUN_00417d40()
{
	m_kind = -1;
	m_source = 0;
	m_phase = 0;
	m_velocity = sVec2(0.0f, 0.0f);
	m_timer = 0.0f;
	m_unk0x64 = -1;
	m_style = -1;
	m_newStyle = -1;
	m_pos = sVec2(0.0f, 0.0f);
	m_newPos = sVec2(0.0f, 0.0f);
	m_size = sVec2(0.0f, 0.0f);
	m_newSize = sVec2(0.0f, 0.0f);
	m_dim = 0;
	m_newDim = 0;
	m_hasExtra = 0;
	m_newHasExtra = 0;
	m_extraPos = sVec2(0.0f, 0.0f);
	m_newExtraPos = sVec2(0.0f, 0.0f);
	m_extraSize = sVec2(0.0f, 0.0f);
	m_newExtraSize = sVec2(0.0f, 0.0f);
}

// FUNCTION: LEGORACERS2 0x417e30
void cGfTipBox::FUN_00417e30()
{
	FUN_004181c0();
}

// FUNCTION: LEGORACERS2 0x417e40
void cGfTipBox::FUN_00417e40(int p_kind, void* p_source)
{
	m_kind = p_kind;
	int main = 0;
	int extra = 0;
	m_source = p_source;
	switch (p_kind) {
	case 1: {
		cMenuItem* item = (cMenuItem*) p_source;
		int flag = item->m_unk0x24;
		cUnk0x5544a8* mgr = g_unk0x5544a8;
		if (flag == 0) {
			m_newStyle = 3;
		}
		else if ((~mgr->m_unk0x218 & 1) == 0) {
			m_newStyle = 0;
		}
		else {
			m_newStyle = 1;
		}
		m_newHasExtra = item->m_unk0x20;
		int type = 6;
		if (flag == 0) {
			type = 7;
		}
		m_type = type;
		FUN_00419090(m_newStyle, &m_newPos, &m_newSize, &m_newExtraPos, &m_newExtraSize, &m_newDim);
		m_timer = g_tipGrowStart;
		m_phase = 3;
		FUN_00418a10(3);
		main = 1;
		extra = m_newHasExtra;
		break;
	}
	case 2:
		m_newStyle = 0;
		m_newHasExtra = 0;
		m_type = 10;
		FUN_00419090(0, &m_newPos, &m_newSize, &m_newExtraPos, &m_newExtraSize, &m_newDim);
		m_timer = g_tipGrowStart;
		m_phase = 3;
		FUN_00418a10(3);
		main = 1;
		extra = 0;
		break;
	case 3:
		m_newStyle = 0;
		m_newHasExtra = 0;
		FUN_00419090(0, &m_newPos, &m_newSize, &m_newExtraPos, &m_newExtraSize, &m_newDim);
		m_timer = g_tipGrowStart;
		m_phase = 3;
		FUN_00418a10(3);
		main = 1;
		extra = 0;
		break;
	}
	FUN_00417fd0(main, extra);
	FUN_004187f0();
}

// The sprite description as this unit builds it: sSpriteDescPod with the rectangle set before the
// clip pair. match-only: 0x426a30 (backdrop) needs the clip pair first with the same members.
struct sTipSpriteDesc {
	sTipSpriteDesc() : m_color(0xffffffff), m_texture(0)
	{
		*(sVec2*) &m_rect[0] = *(sVec2*) &m_rect[1] = sVec2(0.0f, 0.0f);
		*(sVec2*) &m_clip[0] = sVec2(0.0f, 0.0f);
		*(sVec2*) &m_clip[1] = sVec2(1.0f, 1.0f);
		m_unk0x40 = 0.0f;
		m_unk0x44 = 0;
		m_mode = 0;
		m_viewport = 0;
		m_layer = 0;
	}

	sPoint2 m_rect[2];    // 0x00
	sPoint2 m_clip[2];    // 0x10
	float m_tileW;        // 0x20
	float m_tileH;        // 0x24
	unsigned int m_color; // 0x28
	int m_texture;        // 0x2c
	sPodUv m_uv[1];       // 0x30
	float m_unk0x40;      // 0x40
	int m_unk0x44;        // 0x44
	int m_mode;           // 0x48
	int m_viewport;       // 0x4c
	int m_layer;          // 0x50
};

// FUNCTION: LEGORACERS2 0x417fd0
void cGfTipBox::FUN_00417fd0(int p_main, int p_extra)
{
	if (p_main || p_extra) {
		sTipSpriteDesc desc;
		desc.m_unk0x44 = 7;
		*(sColor*) &desc.m_color = sColor(0xff, 0xff, 0xff, 0xc8);
		if (p_main) {
			for (int i = 0; i < 9; i++) {
				if (!m_main[i]) {
					m_main[i] = g_overlayManager.FUN_004b33b0((const sOverlaySpriteDesc*) &desc);
					m_main[i]->FUN_004b2e20(0);
					m_main[i]->FUN_004b3070(m_type);
				}
				if (!m_shadow[i]) {
					m_shadow[i] = g_overlayManager.FUN_004b33b0((const sOverlaySpriteDesc*) &desc);
					m_shadow[i]->FUN_004b2e20(0);
					m_shadow[i]->FUN_004b3070(5);
					m_shadow[i]->FUN_004b3040((unsigned int*) &sColor(0, 0, 0, 0x80));
				}
			}
		}
		if (p_extra) {
			for (int i = 0; i < 9; i++) {
				if (!m_extra[i]) {
					m_extra[i] = g_overlayManager.FUN_004b33b0((const sOverlaySpriteDesc*) &desc);
					m_extra[i]->FUN_004b2e20(0);
					m_extra[i]->FUN_004b3070(7);
				}
				if (!m_extraShadow[i]) {
					m_extraShadow[i] = g_overlayManager.FUN_004b33b0((const sOverlaySpriteDesc*) &desc);
					m_extraShadow[i]->FUN_004b2e20(0);
					m_extraShadow[i]->FUN_004b3070(5);
					m_extraShadow[i]->FUN_004b3040((unsigned int*) &sColor(0, 0, 0, 0x80));
				}
			}
		}
	}
}

// FUNCTION: LEGORACERS2 0x4181c0
void cGfTipBox::FUN_004181c0()
{
	sOverlaySprite** p = &m_extra[8];
	int i = 9;
	do {
		if (p[9]) {
			p[9]->FUN_004b2e00();
			p[9] = 0;
		}
		if (*p) {
			(*p)->FUN_004b2e00();
			*p = 0;
		}
		p--;
		i--;
	} while (i);
	p = &m_main[8];
	i = 9;
	do {
		if (p[9]) {
			p[9]->FUN_004b2e00();
			p[9] = 0;
		}
		if (*p) {
			(*p)->FUN_004b2e00();
			*p = 0;
		}
		p--;
		i--;
	} while (i);
}

// FUNCTION: LEGORACERS2 0x418230
void cGfTipBox::FUN_00418230()
{
	if (m_kind != -1) {
		m_phase = 1;
		if (m_kind != 0) {
			m_phase = 1;
			m_timer = g_tipStart;
			FUN_00418a10(1);
		}
	}
}

// FUNCTION: LEGORACERS2 0x418260
void cGfTipBox::FUN_00418260()
{
	m_kind = -1;
	m_phase = 0;
	FUN_004189a0();
}

// FUNCTION: LEGORACERS2 0x418280
void cGfTipBox::FUN_00418280(float p_time)
{
	int kind = m_kind;
	int phase;
	float dt;
	float step;
	int page;
	sPoint2 pos;
	sPoint2 size;
	sPoint2 curPos;
	sPoint2 curSize;
	if (kind == -1) {
		return;
	}
	if (kind == 0) {
		page = FUN_00418fd0(&m_newStyle, &m_newHasExtra);
		if (page != m_unk0x64 && g_unk0x5544a8->m_unk0x1a4 != 0) {
			m_unk0x64 = page;
			m_phase = 1;
			m_timer = g_tipStart;
			FUN_00418a10(1);
		}
	}
	else if ((kind == 3 || kind == 2) && *(int*) m_source != 0) {
		FUN_00419090(m_newStyle, &pos, &size, &m_newExtraPos, &m_newExtraSize, &m_newDim);
		if (m_phase == 0) {
			curPos = m_pos;
			curSize = m_size;
		}
		else {
			curPos = m_newPos;
			curSize = m_newSize;
		}
		if (FUN_inline_AbsBits(curPos.m_x - pos.m_x) <= 0.0001f && FUN_inline_AbsBits(curPos.m_y - pos.m_y) <= 0.0001f
			&& FUN_inline_AbsBits(curSize.m_x - size.m_x) <= 0.0001f
			&& FUN_inline_AbsBits(curSize.m_y - size.m_y) <= 0.0001f) {
		}
		else {
			m_newPos = pos;
			m_newSize = size;
			m_timer = g_tipGrowStart;
			m_phase = 3;
			FUN_00418a10(3);
		}
	}
	dt = m_timer - p_time;
	phase = m_phase;
	m_timer = dt;
	if (phase == 1) {
		step = p_time;
		if (dt < g_tipMainStart) {
			step = (dt - g_tipMainStart) + p_time;
		}
		if (m_hasExtra) {
			sPoint2 v = m_velocity;
			v *= step;
			m_extraSize += v;
			if (m_extraSize.m_x < 0.0f) {
				m_extraSize.m_x = 0.0f;
			}
			if (m_extraSize.m_y < 0.0f) {
				m_extraSize.m_y = 0.0f;
			}
			FUN_00418ba0(m_style, &m_extraPos, &m_extraSize, 1);
		}
		p_time = p_time - step;
		if (m_timer <= g_tipMainStart) {
			m_phase = 2;
			FUN_00418a10(2);
		}
	}
	if (m_phase == 2) {
		step = p_time;
		if (m_timer < g_tipGrowStart) {
			step = (m_timer - g_tipGrowStart) + p_time;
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
			FUN_00418ba0(m_style, &m_pos, &m_size, 0);
		}
		p_time = p_time - step;
		if (m_timer <= g_tipGrowStart) {
			if (m_kind == 0) {
				if (FUN_00419090(m_newStyle, &m_newPos, &m_newSize, &m_newExtraPos, &m_newExtraSize, &m_newDim)) {
					m_phase = 3;
					FUN_00418a10(3);
					FUN_004181c0();
					FUN_00417fd0(m_newStyle != -1, m_newHasExtra);
				}
			}
			else {
				FUN_00418260();
			}
		}
	}
	if (m_phase == 3) {
		step = p_time;
		if (m_timer < g_tipGrowEnd) {
			step = (m_timer - g_tipGrowEnd) + p_time;
		}
		if (m_style != -1) {
			sPoint2 v = m_velocity;
			v *= step;
			m_size += v;
			FUN_00418ba0(m_style, &m_pos, &m_size, 0);
		}
		p_time = p_time - step;
		if (m_timer <= g_tipGrowEnd) {
			m_phase = 4;
			FUN_00418a10(4);
		}
	}
	if (m_phase == 4) {
		step = p_time;
		if (m_timer < 0.0f) {
			step = p_time + m_timer;
		}
		if (m_hasExtra) {
			sPoint2 v = m_velocity;
			v *= step;
			m_extraSize += v;
			FUN_00418ba0(m_style, &m_extraPos, &m_extraSize, 1);
		}
		if (m_timer <= 0.0f) {
			m_phase = 0;
		}
	}
	if (phase != 0) {
		FUN_004187f0();
	}
}

// FUNCTION: LEGORACERS2 0x4187f0
void cGfTipBox::FUN_004187f0()
{
	sVec2 min = m_size;
	min *= -0.5f;
	min += m_pos;
	sVec2 max = min;
	max += m_size;
	sVec2 corner;
	switch (m_style) {
	case 2:
		corner = g_tipCornerStyle2;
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
	case 0: {
		cUnk0x5544a8* mgr = (cUnk0x5544a8*) m_source;
		mgr->FUN_004236a0(&min, &max);
		if (m_hasExtra) {
			sVec2 extraMin = m_extraPos;
			sVec2 extraMax = extraMin;
			extraMax += m_extraSize;
			mgr->FUN_00423710(&extraMin, &extraMax);
		}
		break;
	}
	case 1:
	case 2:
		((cMenuItem*) m_source)->VTable0x14(&min, &max);
		break;
	case 3:
		((cTextPair*) m_source)->FUN_00423d00(&min, &max);
		break;
	}
}

// FUNCTION: LEGORACERS2 0x4189a0
void cGfTipBox::FUN_004189a0()
{
	FUN_004181c0();
	m_unk0x64 = -1;
	m_style = -1;
	m_size = sVec2(0.0f, 0.0f);
	m_extraSize = sVec2(0.0f, 0.0f);
	m_hasExtra = 0;
}

// FUNCTION: LEGORACERS2 0x418a10
void cGfTipBox::FUN_00418a10(int p_phase)
{
	sVec2 target;
	sVec2 cur;
	float inv;
	switch (p_phase) {
	case 1:
		target = sVec2(0.0f, m_extraSize.m_y);
		cur = m_extraSize;
		inv = 1.0f / g_tipExtraTime;
		break;
	case 2:
		target = sVec2(m_size.m_x, 0.0f);
		cur = m_size;
		inv = 1.0f / g_tipMainTime;
		break;
	case 3:
		if (m_size.m_y < 0.01f) {
			m_size.m_x = m_newSize.m_x;
		}
		target = m_newSize;
		cur = m_size;
		inv = 1.0f / g_tipMainTime;
		m_style = m_newStyle;
		m_pos = m_newPos;
		m_dim = m_newDim;
		m_hasExtra = m_newHasExtra;
		m_extraPos = m_newExtraPos;
		break;
	case 4:
		if (m_extraSize.m_x < 0.01f) {
			m_extraSize.m_y = m_newExtraSize.m_y;
		}
		target = m_newExtraSize;
		cur = m_extraSize;
		inv = 1.0f / g_tipExtraTime;
		break;
	default:
		return;
	}
	m_velocity = target;
	m_velocity -= cur;
	m_velocity *= inv;
}

// FUNCTION: LEGORACERS2 0x418ba0
void cGfTipBox::FUN_00418ba0(int p_style, sPoint2* p_pos, sPoint2* p_size, int p_second)
{
	sVec2 corner;
	sVec2 origin;
	sOverlaySprite** mainp;
	sOverlaySprite** shadowp;
	int base;
	int j;
	sSpriteTexEntry* entry;
	if (p_second != 0) {
		corner = g_tipExtraCorner;
		mainp = &m_extra[0];
		shadowp = &m_extraShadow[0];
		origin = *p_pos;
		base = p_style == 1 ? 0xe0 : 0xd7;
	}
	else {
		switch (p_style) {
		case 2:
			corner = g_tipShadowStyle2;
			break;
		case 3:
			corner = g_tipShadowStyle3;
			break;
		default:
			corner = g_tipShadowDefault;
			break;
		}
		mainp = &m_main[0];
		shadowp = &m_shadow[0];
		origin = *p_size;
		origin *= -0.5f;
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
	if (corner.m_y > p_size->m_y * 0.5f) {
		corner.m_y = p_size->m_y * 0.5f;
	}
	sVec2 inner(p_size->m_x - (corner.m_x + corner.m_x), p_size->m_y - (corner.m_y + corner.m_y));
	sVec2 shadow = *p_size;
	j = -1;
	entry = &g_unk0x554488->m_entries[base];
	sVec2 pos(0.0f, 0.0f);
	sVec2 size(0.0f, 0.0f);
	shadow.m_x = g_tipShadowScale.m_x * shadow.m_x;
	shadow.m_y = g_tipShadowScale.m_y * shadow.m_y;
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
		(*mainp)->FUN_004b2e40(&pos);
		(*mainp)->FUN_004b2f30(&size);
		*(sSpriteTexEntry*) ((char*) *mainp + 0x30) = *entry;
		(*mainp)->FUN_004b2e20(1);
		if (m_dim != 0) {
			(*mainp)->FUN_004b3050(200);
		}
		else {
			(*mainp)->FUN_004b3050(0xff);
		}
		sVec2 shadowPos = pos;
		shadowPos += shadow;
		(*shadowp)->FUN_004b2e40(&shadowPos);
		(*shadowp)->FUN_004b2f30(&size);
		*(sSpriteTexEntry*) ((char*) *shadowp + 0x30) = *entry;
		(*shadowp)->FUN_004b2e20(1);
		mainp++;
		entry++;
		shadowp++;
	}
}

// FUNCTION: LEGORACERS2 0x418fd0
int cGfTipBox::FUN_00418fd0(int* p_style, int* p_extra)
{
	cUnk0x5544a8* menu = (cUnk0x5544a8*) m_source;
	int page = menu->m_target;
	if (page >= 1 && page <= 0x22) {
		int flag = (char) ~menu->m_unk0x218;
		*p_style = flag & 1;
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
	*p_style = (page - 0x2a) ? -1 : 0;
	*p_extra = menu->m_unk0x1dc;
	return page;
}

// FUNCTION: LEGORACERS2 0x419090
int cGfTipBox::FUN_00419090(int p_style, sPoint2* p_pos, sPoint2* p_size, sPoint2* p_extraPos,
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
			corner = g_tipCornerStyle2;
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
		case 0: {
			cUnk0x5544a8* menu = (cUnk0x5544a8*) m_source;
			if (!menu->FUN_00423090((float*) &min, (float*) &max)) {
				return 0;
			}
			if (menu->m_unk0x1dc != 0) {
				hasExtra = 1;
				menu->FUN_004230d0((float*) &extraMin, (float*) &extraMax);
			}
			*p_dim = menu->m_unk0x1ec;
			break;
		}
		case 1:
		case 2: {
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
		case 3:
			((cTextPair*) m_source)->FUN_00423d30((sVec2*) &min, (sVec2*) &max);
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
			p_extraPos->m_x = g_tipExtraOffset.m_x + p_extraPos->m_x;
			p_extraPos->m_y = g_tipExtraOffset.m_y + p_extraPos->m_y;
			p_extraSize->m_x = p_extraSize->m_x - g_tipExtraOffset.m_x;
			p_extraPos->m_y = p_extraPos->m_y - g_tipExtraSize.m_y;
			p_extraSize->m_x = g_tipExtraSize.m_x + p_extraSize->m_x;
			p_extraSize->m_y = g_tipExtraSize.m_y + p_extraSize->m_y;
			p_extraSize->m_y = p_extraSize->m_y + g_tipExtraSize.m_y;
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
void cGfMenuB::FUN_00419410()
{
	m_lastPage = -1;
	m_lastState = -1;
	m_hud = 0;
	cGfTipBox** box = m_boxes;
	for (int i = 6; i; i--) {
		if (*box == 0) {
			cGfTipBox* tip = new cGfTipBox;
			*box = tip;
			tip->FUN_00417d40();
		}
		box++;
	}
	m_boxes[1]->m_type = 10;
}

// FUNCTION: LEGORACERS2 0x419470
void cGfMenuB::FUN_00419470()
{
	if (m_hud) {
		g_unk0x554488->FUN_00436af0(m_hud);
	}
	cGfTipBox** box = &m_boxes[5];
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
void cGfMenuB::FUN_004194c0(int p_hud)
{
	if (m_hud == 0 && p_hud != 0) {
		m_hud = p_hud;
		g_unk0x554488->FUN_004360d0(p_hud);
		FUN_00419680(1);
	}
}

// FUNCTION: LEGORACERS2 0x4194f0
void cGfMenuB::FUN_004194f0()
{
	if (m_hud) {
		g_unk0x554488->FUN_00436af0(m_hud);
		FUN_00419680(0);
		m_hud = 0;
	}
}

// FUNCTION: LEGORACERS2 0x419520
void cGfMenuB::FUN_00419520(float p_time)
{
	if (m_enabled && m_hud) {
		cUnk0x5544a8* menu = g_unk0x5544a8;
		if (menu->m_screen != m_lastPage) {
			m_lastPage = menu->m_screen;
			int count = 3;
			cGfTipBox** box = &m_boxes[3];
			cMenuItem** item = menu->m_pages;
			for (int i = 18; i; i--) {
				cMenuItem* it = *item;
				if (it && it->m_active && it->m_unk0x1c) {
					count++;
					(*box)->FUN_00417e40(1, it);
					box++;
				}
				item++;
			}
			if (count < 6) {
				cGfTipBox** rest = &m_boxes[count];
				for (int n = 6 - count; n; n--) {
					(*rest)->FUN_00418260();
					rest++;
				}
			}
		}
		if (menu->m_target != m_lastState) {
			m_lastState = menu->m_target;
			cGfTipBox** box = &m_boxes[3];
			for (int n = 3; n; n--) {
				(*box)->FUN_00418230();
				box++;
			}
		}
		int kind = m_boxes[2]->m_kind;
		if (menu->m_unk0x208 == 0) {
			if (kind != -1) {
				m_boxes[2]->FUN_00418260();
			}
		}
		else if (kind == -1) {
			m_boxes[2]->FUN_00417e40(2, (void*) menu->m_unk0x20c);
		}
		cTextPair* pair = g_unk0x554470->m_unk0x8c;
		cGfTipBox* box1 = m_boxes[1];
		kind = box1->m_kind;
		if (pair->m_texts[0] == 0) {
			int phase = box1->m_phase;
			if (kind != -1 && phase != 1 && phase != 2) {
				box1->FUN_00418230();
			}
		}
		else if (kind == -1) {
			box1->FUN_00417e40(3, pair);
		}
		cGfTipBox** box = m_boxes;
		for (int n = 6; n; n--) {
			(*box)->FUN_00418280(p_time);
			box++;
		}
	}
}

// FUNCTION: LEGORACERS2 0x419680
void cGfMenuB::FUN_00419680(int p_enable)
{
	// 0x4196a8 is the tail of this function (the hide loop), not a function of its own.
	if (m_hud != 0 || p_enable != 0) {
		m_enabled = p_enable;
		if (p_enable != 0) {
			m_boxes[0]->FUN_00417e40(0, g_unk0x5544a8);
			return;
		}
		cGfTipBox** box = m_boxes;
		for (int i = 6; i; i--) {
			(*box)->FUN_00418260();
			box++;
		}
	}
}
