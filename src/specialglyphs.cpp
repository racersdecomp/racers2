#include "speedconv.h"
#include "specialglyphs.h"

#include "maths.h"

// 0x4c4e90 / 0x4c4ea0: maths.h initialiser thunk (not annotated).

// FUNCTION: LEGORACERS2 0x4c4eb0
void cSpecialCharManager::AddSpecialCharIcon(sSpecialGlyph* p_glyph)
{
	m_glyphs[m_numGlyphs] = p_glyph;
	m_numGlyphs++;
}

// FUNCTION: LEGORACERS2 0x4c4ed0
void cSpecialCharManager::SetNewSpecialCharIconTexture(int p_glyph, const sGlyphTexture* p_texture)
{
	m_glyphs[p_glyph]->m_texture = *p_texture;
}

// FUNCTION: LEGORACERS2 0x4c4ef0
int cSpecialCharManager::GetSpecialCharIconTextureIndex(int p_glyph)
{
	return m_glyphs[p_glyph]->m_texture.m_texture;
}

// FUNCTION: LEGORACERS2 0x4c4f00
void cSpecialCharManager::AddSpecialCharString(sSpecialString* p_string)
{
	m_strings[m_numStrings] = p_string;
	m_numStrings++;
}

// FUNCTION: LEGORACERS2 0x4c4f20
void cSpecialCharManager::SetNewSpecialCharString(int p_index, sSpecialString* p_string)
{
	m_strings[p_index] = p_string;
}

// FUNCTION: LEGORACERS2 0x4c4f30
int cSpecialCharManager::FUN_004c4f30(const wchar_t* p_name, const wchar_t* p_text, int* p_length)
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
int cSpecialCharManager::IsCharASpecialCharIcon(const wchar_t* p_text, int* p_length)
{
	for (int i = 0; i < m_numGlyphs; i++) {
		if (FUN_004c4f30(m_glyphs[i]->m_name, p_text, p_length)) {
			return 1;
		}
	}

	return 0;
}

// FUNCTION: LEGORACERS2 0x4c4fc0
void cSpecialCharManager::SetSpecialCharOverlayInfo(int p_glyph, cTextString* p_text, sOverlaySpriteDesc* p_quad, float* p_width)
{
	sSpecialGlyph* glyph = m_glyphs[p_glyph];
	float scale = p_text->GetScale();
	cFont* font = p_text->m_desc.m_font;
	float fontHeight = font->m_unk0x20 * font->m_unk0x18;
	float height = fontHeight * glyph->m_size;
	*p_width = height * glyph->m_aspect;
	p_quad->m_rect[0].m_y += (fontHeight - height) * scale * 0.5f;
	p_quad->m_rect[1].m_x = p_quad->m_rect[0].m_x + *p_width;
	p_quad->m_rect[1].m_y = p_quad->m_rect[0].m_y + height;
	*(sGlyphTexture*) &p_quad->m_mat.m_texture = glyph->m_texture;
}

// FUNCTION: LEGORACERS2 0x4c5030
float cSpecialCharManager::FUN_004c5030(const wchar_t* p_text, int* p_length, cFont* p_font)
{
	for (int i = 0; i < m_numGlyphs; i++) {
		sSpecialGlyph* glyph = m_glyphs[i];
		if (FUN_004c4f30(glyph->m_name, p_text, p_length)) {
			return FUN_inline_GlyphWidth(glyph, p_font);
		}
	}

	return 0.0f;
}

// FUNCTION: LEGORACERS2 0x4c5090
float cSpecialCharManager::FUN_004c5090(int p_glyph, cFont* p_font)
{
	return FUN_inline_GlyphWidth(m_glyphs[p_glyph], p_font);
}

// FUNCTION: LEGORACERS2 0x4c50b0
int cSpecialCharManager::GetSpecialCharIconIndex(const wchar_t* p_text, int* p_length)
{
	for (int i = 0; i < m_numGlyphs; i++) {
		sSpecialGlyph* glyph = m_glyphs[i];
		if (FUN_004c4f30(glyph->m_name, p_text, p_length)) {
			return i;
		}
	}

	return -1;
}

// FUNCTION: LEGORACERS2 0x4c5100
sSpecialGlyph* cSpecialCharManager::GetSpecialCharIconCode(int p_glyph)
{
	return m_glyphs[p_glyph];
}

// FUNCTION: LEGORACERS2 0x4c5110
int cSpecialCharManager::IsCharASpecialCharString(const wchar_t* p_text, int* p_length, wchar_t** p_out)
{
	for (int i = 0; i < m_numStrings; i++) {
		if (FUN_004c4f30(m_strings[i]->m_name, p_text, p_length)) {
			for (const wchar_t* s = m_strings[i]->m_text; *s; s++) {
				**p_out = *s;
				(*p_out)++;
			}
			return 1;
		}
	}

	return 0;
}
