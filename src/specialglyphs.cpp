#include "speedconv.h"
#include "specialglyphs.h"

#include "maths.h"

// 0x4c4e90 / 0x4c4ea0: maths.h initialiser thunk (not annotated).

// FUNCTION: LEGORACERS2 0x4c4eb0
void cSpecialCharManager::AddSpecialCharIcon(sSpecialCharIcon* p_glyph)
{
	m_pSpecialCharIcons[m_numSpecialCharIcons] = p_glyph;
	m_numSpecialCharIcons++;
}

// FUNCTION: LEGORACERS2 0x4c4ed0
void cSpecialCharManager::SetNewSpecialCharIconTexture(int p_glyph, cTextureRect& p_texture)
{
	m_pSpecialCharIcons[p_glyph]->m_texture = p_texture;
}

// FUNCTION: LEGORACERS2 0x4c4ef0
int cSpecialCharManager::GetSpecialCharIconTextureIndex(int p_glyph)
{
	return m_pSpecialCharIcons[p_glyph]->m_texture.m_page;
}

// FUNCTION: LEGORACERS2 0x4c4f00
void cSpecialCharManager::AddSpecialCharString(sSpecialCharString* p_string)
{
	m_pSpecialCharStrings[m_numSpecialCharStrings] = p_string;
	m_numSpecialCharStrings++;
}

// FUNCTION: LEGORACERS2 0x4c4f20
void cSpecialCharManager::SetNewSpecialCharString(int p_index, sSpecialCharString* p_string)
{
	m_pSpecialCharStrings[p_index] = p_string;
}

// FUNCTION: LEGORACERS2 0x4c4f30
int cSpecialCharManager::CompareCodeWithString(const wchar_t* p_name, const wchar_t* p_text, int* p_length)
{
	int length = 0;
	while (1) {
		if (!*p_name) {
			*p_length = length;
			return 1;
		}

		if (*p_name++ != *p_text++) {
			return 0;
		}

		length++;
	}
}

// FUNCTION: LEGORACERS2 0x4c4f70
int cSpecialCharManager::IsCharASpecialCharIcon(wchar_t* p_text, int& p_length)
{
	for (int i = 0; i < m_numSpecialCharIcons; i++) {
		if (CompareCodeWithString(m_pSpecialCharIcons[i]->m_code, p_text, &p_length)) {
			return 1;
		}
	}

	return 0;
}

// FUNCTION: LEGORACERS2 0x4c4fc0
void cSpecialCharManager::SetSpecialCharOverlayInfo(int p_glyph, cTextString* p_text, sOverlayProps& p_quad, float& p_width)
{
	sSpecialCharIcon* glyph = m_pSpecialCharIcons[p_glyph];
	float scale = p_text->GetScale();
	cFont* font = p_text->m_desc.m_font;
	float fontHeight = font->GetHeight();
	float height = fontHeight * glyph->m_scale;
	p_width = height * glyph->m_aspectRatio;
	p_quad.m_rect[0].m_y += (fontHeight - height) * scale * 0.5f;
	p_quad.m_rect[1].m_x = p_quad.m_rect[0].m_x + p_width;
	p_quad.m_rect[1].m_y = p_quad.m_rect[0].m_y + height;
	p_quad.m_texture = glyph->m_texture;
}

// FUNCTION: LEGORACERS2 0x4c5030
float cSpecialCharManager::GetSpecialCharIconWidth(wchar_t* p_text, int& p_length, cFont* p_font)
{
	for (int i = 0; i < m_numSpecialCharIcons; i++) {
		sSpecialCharIcon* glyph = m_pSpecialCharIcons[i];
		if (CompareCodeWithString(glyph->m_code, p_text, &p_length)) {
			return FUN_inline_GlyphWidth(glyph, p_font);
		}
	}

	return 0.0f;
}

// FUNCTION: LEGORACERS2 0x4c5090
float cSpecialCharManager::GetSpecialCharIconWidth(int p_glyph, cFont* p_font)
{
	return FUN_inline_GlyphWidth(m_pSpecialCharIcons[p_glyph], p_font);
}

// FUNCTION: LEGORACERS2 0x4c50b0
int cSpecialCharManager::GetSpecialCharIconIndex(wchar_t* p_text, int& p_length)
{
	for (int i = 0; i < m_numSpecialCharIcons; i++) {
		sSpecialCharIcon* glyph = m_pSpecialCharIcons[i];
		if (CompareCodeWithString(glyph->m_code, p_text, &p_length)) {
			return i;
		}
	}

	return -1;
}

// FUNCTION: LEGORACERS2 0x4c5100
sSpecialCharIcon* cSpecialCharManager::GetSpecialCharIconCode(int p_glyph)
{
	return m_pSpecialCharIcons[p_glyph];
}

// FUNCTION: LEGORACERS2 0x4c5110
int cSpecialCharManager::IsCharASpecialCharString(wchar_t* p_text, int& p_length, wchar_t*& p_out)
{
	for (int i = 0; i < m_numSpecialCharStrings; i++) {
		if (CompareCodeWithString(m_pSpecialCharStrings[i]->m_code, p_text, &p_length)) {
			for (const wchar_t* s = m_pSpecialCharStrings[i]->m_string; *s; s++) {
				*p_out = *s;
				(p_out)++;
			}
			return 1;
		}
	}

	return 0;
}
