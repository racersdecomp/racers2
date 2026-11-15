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
cTextPair::cTextPair()
{
	for (int i = 0; i < 2; i++) {
		m_texts[i] = 0;
	}
}

// FUNCTION: LEGORACERS2 0x423a00
void cTextPair::FUN_00423a00()
{
	cOverlayText** text = &m_texts[1];
	int i = 2;
	do {
		if (*text) {
			(*text)->FUN_004b3920();
			*text = 0;
		}
		text--;
		i--;
	} while (i);
}

// FUNCTION: LEGORACERS2 0x423a30
void cTextPair::FUN_00423a30(int p_id, sVec2* p_pos, float p_maxWidth)
{
	cOverlayText** text = m_texts;
	int i = 2;
	sMenuTextDesc desc;
	sPoint2 pos;
	sPoint2 c0;
	sPoint2 c1;
	do {
		if (*text == 0) {
			desc.m_font = 0;
			desc.m_color = 0xffffffff;
			c0.m_x = 0.0f;
			c0.m_y = 0.0f;
			desc.m_clip[0] = c0;
			c1.m_x = 1.0f;
			c1.m_y = 1.0f;
			desc.m_clip[1] = c1;
			desc.m_flags = 0;
			desc.m_layer = 0;
			desc.m_scale = 1.0f;
			desc.m_speed = 0;
			desc.m_viewport = 0;
			desc.m_layer = 0xb;
			desc.m_font = g_unk0x5544c4->m_font;
			*text = g_overlayManager.FUN_004b3470((sOverlayTextDesc*) &desc, -1);
		}
		(*text)->FUN_004b3b10(-1, 0, 0);
		text++;
		i--;
	} while (i);

	wchar_t* str = 0;
	g_unk0x55446c->FUN_004b78c0(p_id, &str);
	if (str) {
		pos = *p_pos;
		float& scale = *(float*) &p_id;
		scale = k_unk0x5303b8;
		m_texts[0]->FUN_004b3e50(scale);
		m_texts[0]->FUN_004b3d40((sVec2*) &pos, -1);
		m_texts[0]->FUN_004b3980(str, 9, 0);
		if (m_texts[0]->m_width > p_maxWidth) {
			int len = 0;
			wchar_t* p = str;
			if (*p != 0) {
				do {
					p++;
					len++;
				} while (*p != 0);
			}
			int& split = *(int*) &p_pos;
			split = len >> 1;
			int j = 0;
			wchar_t* fwd = str + split;
			if (split >= 0) {
				wchar_t* back = fwd;
				do {
					if (*fwd == 0x20) {
						split += j;
						break;
					}
					if (*back == 0x20) {
						split -= j;
						break;
					}
					j++;
					fwd++;
					back--;
				} while (j <= split);
			}
			wchar_t* dst = g_unk0x561760;
			wchar_t* src = str;
			if (split >= 0) {
				int n = split + 1;
				do {
					*dst++ = *src++;
					n--;
				} while (n);
			}
			*dst = 0;
			dst++;
			m_texts[0]->FUN_004b3e50(scale);
			m_texts[0]->FUN_004b3980(g_unk0x561760, 9, 0);
			float w0 = m_texts[0]->m_width;
			if (w0 > p_maxWidth) {
				scale = (p_maxWidth / w0) * scale;
			}
			wchar_t* second = dst;
			if (split + 1 < len) {
				int n = len - (split + 1);
				do {
					*dst++ = *src++;
					n--;
				} while (n);
			}
			*dst = 0;
			m_texts[1]->FUN_004b3e50(scale);
			m_texts[1]->FUN_004b3980(second, 9, 0);
			float w1 = m_texts[1]->m_width;
			if (w1 > p_maxWidth) {
				scale = (p_maxWidth / w1) * scale;
			}
			m_texts[0]->FUN_004b3e50(scale);
			m_texts[0]->FUN_004b3d40((sVec2*) &pos, -1);
			m_texts[0]->FUN_004b3980(g_unk0x561760, 9, 0);
			pos.m_y = k_unk0x5303bc * scale + pos.m_y;
			m_texts[1]->FUN_004b3e50(scale);
			m_texts[1]->FUN_004b3d40((sVec2*) &pos, -1);
			m_texts[1]->FUN_004b3980(second, 9, 0);
		}
	}
}

// FUNCTION: LEGORACERS2 0x423d00
void cTextPair::FUN_00423d00(const sVec2* p_min, const sVec2* p_max)
{
	cOverlayText** text = m_texts;
	int i = 2;
	do {
		if (*text) {
			(*text)->FUN_004b3ee0(p_min, p_max);
		}
		text++;
		i--;
	} while (i);
}

// FUNCTION: LEGORACERS2 0x423d30
void cTextPair::FUN_00423d30(sVec2* p_min, sVec2* p_max)
{
	if (m_texts[0] == 0) {
		*p_min = sVec2(1.0f, 1.0f);
		*p_max = sVec2(0.0f, 0.0f);
		return;
	}

	cOverlayText** text = m_texts;
	int i = 2;
	do {
		if (*text && (*text)->m_text[0]) {
			sPoint2 tmin;
			sPoint2 tmax;
			(*text)->FUN_004b3f30((sVec2*) &tmin, (sVec2*) &tmax);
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

