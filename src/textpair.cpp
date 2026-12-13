#include "speedconv.h"
#include "textpair.h"
#include "fontset.h"

#include "gameview.h"
#include "maths.h"
#include "localisation.h"

// Compilation unit 0x4239d0 - 0x423e10. It starts with the maths.h 2 pi initialiser
// (0x4239d0 / 0x4239e0).

// GLOBAL: LEGORACERS2 0x5303b8
static const float k_unk0x5303b8 = 0.6f;

// GLOBAL: LEGORACERS2 0x5303bc
static const float k_unk0x5303bc = 0.1f;

// GLOBAL: LEGORACERS2 0x561760
static wchar_t MessageTextBuffer[0x100];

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

// FUNCTION: LEGORACERS2 0x423a30
void cMessageBox::Begin(int p_id, const sVec2& p_pos, float p_maxWidth)
{
	cTextString** text = m_texts;
	int i = 2;
	sPoint2 pos;
	do {
		if (*text == 0) {
			sTextStringProps desc;
			desc.m_font = gTheGameManager.m_pFontManager->m_pFonts[FontHandleMenuTitle];
			desc.m_layer = 0xb;
			*text = g_overlayManager.GetTextString(desc, -1);
		}
		(*text)->SetText(-1, 0, 0);
		text++;
		i--;
	} while (i);

	wchar_t* str = 0;
	gTheGameManager.m_pLocalisationStringsManager->GetString(p_id, str);
	if (str) {
		pos = p_pos;
		float scale = k_unk0x5303b8;
		m_texts[0]->SetScale(scale);
		m_texts[0]->SetPosition(*((sVec2*) &pos), -1);
		m_texts[0]->SetText(str, 9, 0);
		if (m_texts[0]->StringWidth > p_maxWidth) {
			int len = 0;
			wchar_t* p = str;
			while (*p++ != 0) {
				len++;
			}
			// Break the line at the space nearest the middle (at the middle itself when there is none).
			int split = len >> 1;
			wchar_t* mid = &str[len >> 1];
			for (int j = 0; j <= (len >> 1); j++) {
				if (mid[j] == 0x20) {
					split = (len >> 1) + j;
					break;
				}
				if (mid[-j] == 0x20) {
					split = (len >> 1) - j;
					break;
				}
			}
			wchar_t* src = str;
			wchar_t* dst = MessageTextBuffer;
			int i;
			for (i = 0; i <= split; i++) {
				*dst++ = *src++;
			}
			*dst = 0;
			dst++;
			m_texts[0]->SetScale(scale);
			m_texts[0]->SetText(MessageTextBuffer, 9, 0);
			float w0 = m_texts[0]->StringWidth;
			if (w0 > p_maxWidth) {
				scale = (p_maxWidth / w0) * scale;
			}
			wchar_t* second = dst;
			for (i = split + 1; i < len; i++) {
				*dst++ = *src++;
			}
			*dst = 0;
			m_texts[1]->SetScale(scale);
			m_texts[1]->SetText(second, 9, 0);
			float w1 = m_texts[1]->StringWidth;
			if (w1 > p_maxWidth) {
				scale = (p_maxWidth / w1) * scale;
			}
			m_texts[0]->SetScale(scale);
			m_texts[0]->SetPosition(*((sVec2*) &pos), -1);
			m_texts[0]->SetText(MessageTextBuffer, 9, 0);
			pos.m_y = k_unk0x5303bc * scale + pos.m_y;
			m_texts[1]->SetScale(scale);
			m_texts[1]->SetPosition(*((sVec2*) &pos), -1);
			m_texts[1]->SetText(second, 9, 0);
		}
	}
}

// FUNCTION: LEGORACERS2 0x423d00
void cMessageBox::SetClipWindow(const sVec2& p_min, const sVec2& p_max)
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
void cMessageBox::GetBounds(sVec2& p_min, sVec2& p_max)
{
	if (m_texts[0] == 0) {
		p_min = sVec2(1.0f, 1.0f);
		p_max = sVec2(0.0f, 0.0f);
		return;
	}

	cTextString** text = m_texts;
	int i = 2;
	do {
		if (*text && (*text)->m_text[0]) {
			sPoint2 tmin;
			sPoint2 tmax;
			(*text)->GetStringBounds(*((sVec2*) &tmin), *((sVec2*) &tmax));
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
		text++;
		i--;
	} while (i);
}

