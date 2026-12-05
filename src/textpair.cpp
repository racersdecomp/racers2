#include "speedconv.h"
#include "textpair.h"

#include "gameview.h"
#include "maths.h"

// Compilation unit 0x4239d0 - 0x423e10. It starts with the maths.h 2 pi initialiser
// (0x4239d0 / 0x4239e0).

// GLOBAL: LEGORACERS2 0x5303b8
static const float k_unk0x5303b8 = 0.6f;

// GLOBAL: LEGORACERS2 0x5303bc
static const float k_unk0x5303bc = 0.1f;

// GLOBAL: LEGORACERS2 0x561760
static wchar_t g_unk0x561760[0x100];

static inline void SetPoint(sPoint2* p_p, sVec2 p_v)
{
	p_p->m_x = p_v.m_x;
	p_p->m_y = p_v.m_y;
}

static inline void SetPointXY(sPoint2* p_p, float p_x, float p_y)
{
	p_p->m_x = p_x;
	p_p->m_y = p_y;
}

// FUNCTION: LEGORACERS2 0x4239f0
cMessageBox::cMessageBox()
{
	for (int i = 0; i < 2; i++) {
		m_texts[i] = 0;
	}
}

// FUNCTION: LEGORACERS2 0x423a00
void cMessageBox::End()
{
	cTextString** text = &m_texts[1];
	int i = 2;
	do {
		if (*text) {
			(*text)->Free();
			*text = 0;
		}
		text--;
		i--;
	} while (i);
}

static inline void FUN_inline_InitDesc(sMenuTextDesc* p_d)
{
	sPoint2 c0;
	sPoint2 c1;
	p_d->m_font = 0;
	p_d->m_color = 0xffffffff;
	c0.m_x = 0.0f;
	c0.m_y = 0.0f;
	p_d->m_clip[0] = c0;
	c1.m_x = 1.0f;
	c1.m_y = 1.0f;
	p_d->m_clip[1] = c1;
	p_d->m_flags = 0;
	p_d->m_layer = 0;
	p_d->m_scale = 1.0f;
	p_d->m_speed = 0;
	p_d->m_viewport = 0;
}

// Index of the space nearest the middle of the string (the middle itself when there is none). An inline with
// three returns in the original: its result lives in a stack temporary that is stored on both arms and reloaded.
inline int FUN_inline_FindSplit(wchar_t* p_str, int p_len)
{
	int split = p_len >> 1;
	for (int j = 0; j <= split; j++) {
		if (p_str[split + j] == 0x20) {
			return split + j;
		}
		if (p_str[split - j] == 0x20) {
			return split - j;
		}
	}
	return split;
}

// FUNCTION: LEGORACERS2 0x423a30
void cMessageBox::FUN_00423a30(int p_id, sVec2* p_pos, float p_maxWidth)
{
	cTextString** text = m_texts;
	int i = 2;
	sMenuTextDesc desc;
	sPoint2 pos;
	do {
		if (*text == 0) {
			FUN_inline_InitDesc(&desc);
			desc.m_font = g_unk0x5544c4->m_font;
			desc.m_layer = 0xb;
			*text = g_overlayManager.GetTextString((sOverlayTextDesc*) &desc, -1);
		}
		(*text)->FUN_004b3b10(-1, 0, 0);
		text++;
		i--;
	} while (i);

	wchar_t* str = 0;
	g_unk0x55446c->GetString(p_id, &str);
	if (str) {
		pos = *p_pos;
		float scale = k_unk0x5303b8;
		m_texts[0]->SetScale(scale);
		m_texts[0]->SetPosition((sVec2*) &pos, -1);
		m_texts[0]->FUN_004b3980(str, 9, 0);
		if (m_texts[0]->m_width > p_maxWidth) {
			int len = 0;
			wchar_t* p = str;
			while (*p++ != 0) {
				len++;
			}
			int split = FUN_inline_FindSplit(str, len);
			wchar_t* src = str;
			wchar_t* dst = g_unk0x561760;
			int i;
			for (i = 0; i <= split; i++) {
				*dst++ = *src++;
			}
			*dst = 0;
			dst++;
			m_texts[0]->SetScale(scale);
			m_texts[0]->FUN_004b3980(g_unk0x561760, 9, 0);
			float w0 = m_texts[0]->m_width;
			if (w0 > p_maxWidth) {
				scale = (p_maxWidth / w0) * scale;
			}
			wchar_t* second = dst;
			for (i = split + 1; i < len; i++) {
				*dst++ = *src++;
			}
			*dst = 0;
			m_texts[1]->SetScale(scale);
			m_texts[1]->FUN_004b3980(second, 9, 0);
			float w1 = m_texts[1]->m_width;
			if (w1 > p_maxWidth) {
				scale = (p_maxWidth / w1) * scale;
			}
			m_texts[0]->SetScale(scale);
			m_texts[0]->SetPosition((sVec2*) &pos, -1);
			m_texts[0]->FUN_004b3980(g_unk0x561760, 9, 0);
			pos.m_y = k_unk0x5303bc * scale + pos.m_y;
			m_texts[1]->SetScale(scale);
			m_texts[1]->SetPosition((sVec2*) &pos, -1);
			m_texts[1]->FUN_004b3980(second, 9, 0);
		}
	}
}

// FUNCTION: LEGORACERS2 0x423d00
void cMessageBox::SetClipWindow(const sVec2* p_min, const sVec2* p_max)
{
	cTextString** text = m_texts;
	int i = 2;
	do {
		if (*text) {
			(*text)->SetClipWindow(p_min, p_max);
		}
		text++;
		i--;
	} while (i);
}

// FUNCTION: LEGORACERS2 0x423d30
void cMessageBox::GetBounds(sVec2* p_min, sVec2* p_max)
{
	if (m_texts[0] == 0) {
		*p_min = sVec2(1.0f, 1.0f);
		*p_max = sVec2(0.0f, 0.0f);
		return;
	}

	cTextString** text = m_texts;
	int i = 2;
	do {
		if (*text && (*text)->m_text[0]) {
			sPoint2 tmin;
			sPoint2 tmax;
			(*text)->GetStringBounds((sVec2*) &tmin, (sVec2*) &tmax);
			if (tmin.m_x < p_min->m_x) {
				p_min->m_x = tmin.m_x;
			}
			if (tmin.m_y < p_min->m_y) {
				p_min->m_y = tmin.m_y;
			}
			if (tmax.m_x > p_max->m_x) {
				p_max->m_x = tmax.m_x;
			}
			if (tmax.m_y > p_max->m_y) {
				p_max->m_y = tmax.m_y;
			}
		}
		text++;
		i--;
	} while (i);
}

