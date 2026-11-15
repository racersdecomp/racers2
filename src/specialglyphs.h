#ifndef SPECIALGLYPHS_H
#define SPECIALGLYPHS_H

#include "overlay.h"

#include <stddef.h>

// Unit 0x4c4e90 - 0x4c5190: the table of special glyphs that can be embedded in overlay text
// (button icons and the like) and of text macros that expand to other strings. The game fills
// it (0x4334c0: "Special Char Icons" / "Special Char Strings") and the overlay text code looks
// glyphs up while laying out a string. The instance pointer is the global at 0x679b74. The
// class name follows the main checkout's overlay.h; the struct names are guesses.

// Texture and UV rectangle of a glyph.
// SIZE 0x14
struct sGlyphTexture {
	int m_texture; // 0x00
	float m_u0;    // 0x04
	float m_v0;    // 0x08
	float m_u1;    // 0x0c
	float m_v1;    // 0x10
};

// SIZE 0x3c
struct sSpecialGlyph {
	wchar_t m_name[16];      // 0x00 the text that selects this glyph
	sGlyphTexture m_texture; // 0x20
	float m_aspect;          // 0x34 width relative to the height
	float m_size;            // 0x38 height relative to the font height
};

// SIZE 0x40
struct sSpecialString {
	wchar_t m_name[16]; // 0x00 the text that is replaced
	wchar_t m_text[16]; // 0x20 the replacement
};

class cUnk0x679b74 {
public:
	void FUN_004334c0();                                               // fill from the tables at 0x53fcf0 / 0x53fe10 (glyphtable.cpp)
	void FUN_00433640();                                               // reset and free
	void FUN_00433680();                                               // load the glyph textures
	void FUN_00433700();                                               // release the glyph textures
	void FUN_00433750(const wchar_t* p_text, int p_index);             // set string p_index's replacement
	void FUN_004c4eb0(sSpecialGlyph* p_glyph);                         // add a glyph
	void FUN_004c4ed0(int p_glyph, const sGlyphTexture* p_texture);    // set its texture
	int FUN_004c4ef0(int p_glyph);                                     // its texture
	void FUN_004c4f00(sSpecialString* p_string);                       // add a string
	void FUN_004c4f20(int p_index, sSpecialString* p_string);          // replace a string
	int FUN_004c4f30(const wchar_t* p_name, const wchar_t* p_text, int* p_length); // p_text starts with p_name
	int FUN_004c4f70(const wchar_t* p_text, int* p_length);            // any glyph at p_text
	void FUN_004c4fc0(int p_glyph, cOverlayText* p_text, sOverlaySpriteDesc* p_quad, float* p_width);
	float FUN_004c5030(const wchar_t* p_text, int* p_length, sFont* p_font); // width of the glyph at p_text
	float FUN_004c5090(int p_glyph, sFont* p_font);                    // glyph width
	int FUN_004c50b0(const wchar_t* p_text, int* p_length);            // glyph index or -1
	sSpecialGlyph* FUN_004c5100(int p_glyph);
	int FUN_004c5110(const wchar_t* p_text, int* p_length, wchar_t** p_out); // expand a string

	float FUN_inline_GlyphWidth(sSpecialGlyph* p_glyph, sFont* p_font)
	{
		return ((p_font->m_unk0x20 * p_font->m_unk0x18) * p_glyph->m_size) * p_glyph->m_aspect;
	}

	int m_unk0x00;                  // 0x00
	sSpecialGlyph* m_glyphs[20];    // 0x04
	int m_numGlyphs;                // 0x54
	sSpecialString* m_strings[16];  // 0x58
	int m_numStrings;               // 0x98
	sSpecialGlyph* m_glyphStore;    // 0x9c storage allocated by FUN_004334c0
	sSpecialString* m_stringStore;  // 0xa0
};

// The object behind the pointer at 0x53e3bc, as far as the glyph table needs it: two player names.
// Other units type this global differently (g4/g11/g15); placeholder in stubs_sound.cpp.
struct sUnk0x53e3bcNames {
	int m_unk0x00;          // 0x00
	wchar_t m_names[2][10]; // 0x04
};
extern sUnk0x53e3bcNames* g_unk0x53e3bc;
class cLocalisation;
extern cLocalisation* g_unk0x55446c;

#endif // SPECIALGLYPHS_H
