#include "speedconv.h"
#include "overlay.h"

#include "display.h"
#include "image.h"
#include "maths.h"
#include "memmanager.h"
#include "memops.h"
#include "model.h"
#include "profile.h"
#include "specialglyphs.h"

#include <math.h>

// Unit 0x4c3450 - 0x4c3f30: the bitmap font (cFont, overlay.h). The unit starts with maths.h's
// DOUBLE_PI initialiser (0x4c3450, not annotated).
//
// The constructor loads a .tga strip of glyph cells (one fixed width, p_cellWidth, per glyph,
// separated by transparent / 0xff columns), trims every cell to its used columns and packs the
// glyphs into power-of-two textures of at most the device's maximum size. The character set (or the
// default order, which uses the table at 0x54a69c for the punctuation) gives each character its
// glyph index. With p_caseMode 1 the upper and lower case variants share a glyph.

// The display of gpRenderer.
#define FONT_DISPLAY ((cDisplay*) gpRenderer)

// Layout of cTGABitmap (image.h). The image the font is loaded into has an out-of-line constructor
// (0x4c3d70) and the cTGABitmap destructor; the surface description passed to the texture upload is
// the same layout with an inline constructor and no destructor.
// sFontTga (the image with the out-of-line constructor 0x4c3d70): image.h.

// SIZE 0x14
struct sFontSurface {
	sFontSurface()
	{
		m_palette = 0;
		m_data = 0;
		m_width = 0;
		m_height = 0;
		m_bpp = 0;
		m_levels = 1;
		m_flags.m_unk0 = 0x100;
		m_flags.m_bit9 = 0;
		m_flags.m_bit10 = 1;
		m_kind = -1;
	}

	unsigned char* m_palette; // 0x00
	unsigned char* m_data;    // 0x04
	short m_width;            // 0x08
	short m_height;           // 0x0a
	unsigned char m_bpp;      // 0x0c
	unsigned char m_levels;   // 0x0d
	sTgaImageFlags m_flags;   // 0x0e
	int m_kind;               // 0x10
};

// GLOBAL: LEGORACERS2 0x54a69c
const unsigned char g_unk0x54a69c[0x31] = {
	0x28, 0x29, 0x3f, 0x2e, 0x2c, 0x27, 0x3a, 0x21, 0x2d, 0xa1, 0xbf, 0xe1, 0xe0, 0xe4, 0xe9, 0xe8, 0xeb,
	0xea, 0xed, 0xec, 0xef, 0xf3, 0xf2, 0xf6, 0xf4, 0xf9, 0x40, 0x2f, 0x5c, 0x5f, 0x2b, 0x23, 0x25, 0xb0,
	0x2a, 0xc8, 0x7e, 0xdf, 0xfa, 0xfc, 0xe2, 0xee, 0xc1, 0xf1, 0xc4, 0xd6, 0xdc, 0x5e, 0x3c};

// Scans a bitmap of 8 bit (alpha = 0xff means empty) or 32 bit (alpha = 0 means empty) pixels,
// p_rows lines of p_cols pixels, starting at p_data and stepping by p_rowStep and p_colStep
// pixels. Returns the index of the first line that has a pixel, or -1.
// FUNCTION: LEGORACERS2 0x4c3460
int FindFirstPixelInCharacter(int p_bpp, unsigned char* p_data, int p_rowStep, int p_rows, int p_colStep, int p_cols)
{
	int line = 0;

	switch (p_bpp) {
	case 8:
			while (p_rows-- > 0) {
				unsigned char* p = p_data;
				int n = p_cols;
				while (n-- > 0) {
					if (*p != 0xff) {
						return line;
					}
					p += p_colStep;
				}
				p_data += p_rowStep;
				line++;
			}
		break;
	case 32: {
			int rowStep = p_rowStep * 4;
			while (p_rows-- > 0) {
				unsigned char* p = p_data;
				int n = p_cols;
				while (n-- > 0) {
					if (p[3] != 0) {
						return line;
					}
					p += p_colStep * 4;
				}
				p_data += rowStep;
				line++;
			}
		break;
	}
	}

	return -1;
}

// match-only: the font unit fills its bitmap with an int-valued copy of memops.h MemSet (the constant
// fill value is folded into the asm: `mov ecx, 0`).
inline void FUN_inline_FontMemSet(void* p_dst, int p_val, int p_size)
{
	__asm {
		mov edx, p_size
		mov ecx, p_val
		and ecx, 0xff
		mov eax, ecx
		shl ecx, 8
		or eax, ecx
		shl ecx, 8
		or eax, ecx
		shl ecx, 8
		or eax, ecx
		mov ecx, edx
		mov edi, p_dst
		shr ecx, 2
		jecxz fill_tail
		rep stosd
fill_tail:
		mov ecx, edx
		and ecx, 3
		je fill_done
		rep stosb
fill_done:
	}
}

// match-only: the glyph scans go through two inline wrappers of FindFirstPixelInCharacter (FindFirstPixelInCharacter).
// The original's frame and loads need (fx37): the cell scans read the cell pointer through a reference
// (the compiler stores it to its home and reloads it for the push), the strip scans read the bit depth
// through a reference to the surface (reloaded from the surface instead of the value just copied in).
// The real helper names / shapes are unknown; the PS2 build calls FindFirstPixelInCharacter directly.
inline int FontScanCell(int p_bpp, unsigned char* const& p_data, int p_rowStep, int p_rows, int p_colStep, int p_cols)
{
	return FindFirstPixelInCharacter(p_bpp, p_data, p_rowStep, p_rows, p_colStep, p_cols);
}

inline int FontScanStrip(const sFontSurface& p_surf, unsigned char* p_data, int p_rowStep, int p_rows, int p_colStep, int p_cols)
{
	return FindFirstPixelInCharacter(p_surf.m_bpp & 0xff, p_data, p_rowStep, p_rows, p_colStep, p_cols);
}

// The font image: the TGA image with a bit-depth accessor.
struct sFontImage : public sFontTga {
	unsigned char GetBitsPerPixel() const { return m_bpp; }
};

// The surface flags with the palette size taken from another image's flags.
static inline sTgaImageFlags FontPaletteFlags(sTgaImageFlags p_flags, const sTgaImageFlags& p_src)
{
	p_flags.m_unk0 = p_src.m_unk0;
	return p_flags;
}

// FUNCTION: LEGORACERS2 0x4c3540
int cFont::Load(int p_id, const char* p_file, const char* p_charset, int p_cellWidth, int p_caseMode)
{
	int maxCell = 0;
	int numGlyphs = 0;
	int cursorX;
	int cursorY;
	int outId;
	int ok;
	int i;
	int n;
	unsigned char charmap[0x100];
	sFontSurface surf;
	sFontImage image;

	for (i = 0; i < 0x40; i++) {
		((int*) charmap)[i] = -1;
	}

	if (p_charset == 0) {
		unsigned char next = 0;
		i = 0x41;
		do {
			charmap[i] = next;
			i++;
			next++;
		} while (i <= 0x5a);
		i = 0x61;
		do {
			charmap[i] = next;
			i++;
			next++;
		} while (i <= 0x7a);
		i = 0x30;
		do {
			charmap[i] = next;
			i++;
			next++;
		} while (i <= 0x39);
		unsigned int j = 0;
		do {
			charmap[g_unk0x54a69c[j]] = next;
			j++;
			next++;
		} while (j < 0x31);
	}
	else {
		int length = strlen(p_charset);
		unsigned char index = 0;
		for (i = 0; i < length; i++, index++) {
			charmap[(unsigned char) p_charset[i]] = index;
			char c = p_charset[i];
			if (p_caseMode == 1) {
				int delta;
				if (c >= 'a' && c <= 'z') {
					delta = -0x20;
				}
				else if (c >= 'A' && c <= 'Z') {
					delta = 0x20;
				}
				else if (c >= (char) 0xe0 && c <= (char) 0xff) {
					delta = -0x20;
				}
				else if (c >= (char) 0xc0 && c <= (char) 0xdf) {
					delta = 0x20;
				}
				else if (c == (char) 0x8c) {
					delta = 0x10;
				}
				else if (c == (char) 0x9c) {
					delta = -0x10;
				}
				else if (c == (char) 0xb0) {
					delta = 10;
				}
				else if (c == (char) 0xba) {
					delta = -10;
				}
				else {
					continue;
				}
				charmap[(unsigned char) (delta + c)] = index;
			}
		}
	}

	NumTextures = 0;
	int tex = g_renderer->LoadTexture(g_unk0x553888, 0, 0, 0, 1);
	cursorY = 0;
	cursorX = 0;
	m_ids[NumTextures] = tex;
	NumTextures++;

	((cTGABitmap*) &image)->LoadFile(p_file, 1);

	float w = image.m_width;
	float root = (float) sqrt(w * image.m_height);
	TextureSize = FUN_inline_FloatToInt(root);
	int pow2 = Power2(TextureSize);
	if (TextureSize < (pow2 >> 3) + (pow2 >> 1)) {
		TextureSize = pow2 >> 1;
	}
	else {
		TextureSize = pow2;
	}

	TextureSize = TextureSize < (int) FONT_DISPLAY->GetMaxTextureSize() ? TextureSize : (int) FONT_DISPLAY->GetMaxTextureSize();

	int bytes = (image.m_bpp & 0xff) >> 3;
	cMemorySystem* mm = cMemorySystem::GetMemorySys();
	unsigned char* bitmap = (unsigned char*) mm->GetMemoryHigh(TextureSize * TextureSize * bytes, "Temp Font Bitmap");
	FUN_inline_FontMemSet(bitmap, 0, TextureSize * TextureSize * bytes);

	const sFontTga& img = image; // match-only: the format copy reads the image through a reference (fx40, +0.14)
	surf.m_palette = img.m_palette;
	surf.m_kind = img.m_kind;
	// match-only (sf1, STORE-FWD-KILL): the bit depth is copied through the image's accessor and the palette
	// size through a by-value flags helper. Both make the stored value a computed one, which c2 does not
	// forward into the later reads of the surface (the original reloads [surf+0xc] for every scan).
	surf.m_bpp = image.GetBitsPerPixel();
	surf.m_flags = FontPaletteFlags(surf.m_flags, img.m_flags);
	surf.m_data = bitmap;
	int ts = TextureSize;
	surf.m_width = ts;
	surf.m_height = ts;
	m_numGlyphs = image.m_width / p_cellWidth;
	surf.m_levels = 1;

	unsigned char* src = image.m_data;
	int top = FontScanStrip(surf, src, image.m_width, image.m_height - 1, 1, image.m_width);
	// match-only (fx40): one variable holds the bottom scan and later the glyph width (ilsolve merge, +0.85:
	// the shared symbol's ranges put the glyph width's reload first at the copy loop exit, as in the original).
	int size = FontScanStrip(surf, src + (image.m_height - 1) * image.m_width * bytes, -image.m_width, image.m_height - 1, 1, image.m_width);
	int lastRow = image.m_height - size - 1;
	int rowSpan = lastRow - top;
	int cellH = rowSpan + 3;
	sFontGlyph* glyph;

	for (n = 0, glyph = m_glyphs; n < m_numGlyphs; n++, glyph++) {
		// Indexed: the original's column offset is VC6's strength-reduced n * cell width * bytes (LS1).
		src = image.m_data + n * p_cellWidth * bytes;
		int first = FontScanCell(surf.m_bpp & 0xff, src, 1, p_cellWidth - 1, image.m_width, image.m_height - 1);
		if (first == -1) {
			break;
		}
		int last = FontScanCell(surf.m_bpp & 0xff, src + (p_cellWidth - 1) * bytes, -1, p_cellWidth - 1, image.m_width, image.m_height - 1);
		size = p_cellWidth - last - 1 - first;
		int cellW = size + 3;
		if (maxCell < cellW) {
			maxCell = cellW;
		}
		if (cellW + cursorX > TextureSize) {
			cursorY += cellH;
			cursorX = 0;
		}
		if (cellH + cursorY > TextureSize) {
			ok = FONT_DISPLAY->VTable0x0d4(surf.m_kind, tex, surf.m_width, surf.m_height, 1, &outId, 0);
			if (!ok) {
				((cTGABitmap*) &image)->~cTGABitmap();
				return 0;
			}
			FONT_DISPLAY->GetTexture(tex)->FUN_004da540((int) &surf); // slot 0x24: upload the pixels
			FUN_inline_FontMemSet(bitmap, 0, TextureSize * TextureSize * bytes);
			tex = g_renderer->LoadTexture(g_unk0x553888, 0, 0, 0, 1);
			cursorY = 0;
			cursorX = 0;
			m_ids[NumTextures] = tex;
			NumTextures++;
		}

		int h2 = cellH - 2;
		for (int k = 0; k < h2; k++) {
			unsigned char* from = src + (image.m_width * (lastRow - k) + first) * bytes;
			unsigned char* to = bitmap + (((cursorY + 1 + k) * TextureSize + cursorX + 1) * bytes);
			MemCopy(to, from, (cellW - 2) * bytes);
		}

		glyph->m_texture = tex;
		glyph->m_u = (float) (cursorX + 1);
		glyph->m_v = (float) (cursorY + 1);
		glyph->m_w = (float) (size + 1);
		glyph->m_h = (float) h2;
		cursorX += cellW;
		numGlyphs++;
	}

	if (cursorX > 0 || cursorY > 0) {
		int height = 1;
		if (cellH + cursorY > 1) {
			do {
				height <<= 1;
			} while (height < cellH + cursorY);
		}
		surf.m_height = (short) height;
		ok = FONT_DISPLAY->VTable0x0d4(surf.m_kind, tex, surf.m_width, surf.m_height, 1, &outId, 0);
		if (!ok) {
			((cTGABitmap*) &image)->~cTGABitmap();
			return 0;
		}
		FONT_DISPLAY->GetTexture(tex)->FUN_004da540((int) &surf); // slot 0x24: upload the pixels
	}

	cMemorySystem::GetMemorySys()->Free(bitmap);
	((cTGABitmap*) &image)->FUN_004f59c0();

	glyph = m_glyphs;
	for (n = numGlyphs; n > 0; n--) {
		glyph->m_u = 0.49f / (float) TextureSize + (1.0f / (float) TextureSize) * glyph->m_u;
		glyph->m_du = (glyph->m_w - 1.0f) * (1.0f / (float) TextureSize);
		if (glyph->m_texture == tex) {
			float height = (float) surf.m_height;
			glyph->m_v = 0.49f / height + glyph->m_v / height;
			glyph->m_dv = (1.0f / height) * (glyph->m_h - 1.0f);
			glyph++;
		}
		else {
			glyph->m_v = 0.49f / (float) TextureSize + (1.0f / (float) TextureSize) * glyph->m_v;
			glyph->m_dv = (glyph->m_h - 1.0f) * (1.0f / (float) TextureSize);
			glyph++;
		}
	}

	m_id = p_id;
	m_bits = bytes * 8;
	m_numGlyphs = numGlyphs;
	m_unk0x14 = 0.0015625f;
	m_unk0x18 = 0.0020833334f;
	m_unk0x2c = 1.0f;
	m_unk0x1c = (float) (maxCell - 2);
	m_unk0x20 = (float) rowSpan;
	m_unk0x0c = 0;
	m_unk0x24 = 0.0f;
	m_unk0x28 = (float) (maxCell - 2) * 0.25f;

	unsigned char* digit = &charmap[0x30];
	for (i = 10; i != 0; i--) {
		if (*digit != 0xff) {
			float w = m_glyphs[*digit].m_w;
			if (w > m_unk0x24) {
				m_unk0x24 = w;
			}
		}
		digit++;
	}

	MemCopy(CharacterLookup, charmap, 0x100);
	((cTGABitmap*) &image)->~cTGABitmap();
	return 1;
}

// FUNCTION: LEGORACERS2 0x4c3d70
sFontTga::sFontTga()
{
	m_palette = 0;
	m_data = 0;
	m_width = 0;
	m_height = 0;
	m_bpp = 0;
	m_levels = 1;
	m_flags.m_unk0 = 0x100;
	m_flags.m_bit9 = 0;
	m_flags.m_bit10 = 1;
	m_kind = -1;
}

// Sets the texture, the texture coordinates and the screen rectangle of the quad p_quad (its
// position must already be set) for character p_char and returns its width.
// FUNCTION: LEGORACERS2 0x4c3db0
int cFont::GetCharacter(wchar_t p_char, sOverlaySpriteDesc* p_quad, float* p_width)
{
	sFontGlyph* glyph = &m_glyphs[CharacterLookup[p_char]];

	p_quad->m_mat.m_texture = glyph->m_texture;
	p_quad->m_uv[0].m_x = glyph->m_u;
	p_quad->m_uv[0].m_y = glyph->m_v;
	p_quad->m_uv[1].m_x = glyph->m_du + glyph->m_u;
	p_quad->m_uv[1].m_y = glyph->m_dv + glyph->m_v;
	*p_width = (m_unk0x2c + glyph->m_w) * m_unk0x14;
	p_quad->m_rect[1].m_x = glyph->m_w * m_unk0x14 + p_quad->m_rect[0].m_x;
	p_quad->m_rect[1].m_y = glyph->m_h * m_unk0x18 + p_quad->m_rect[0].m_y;
	return 1;
}

// Width of the character (or special glyph) at p_text; the length of a glyph name goes to p_length.
// FUNCTION: LEGORACERS2 0x4c3e30
int cFont::GetCharacterWidth(const wchar_t* p_text, int* p_length, float* p_width)
{
	if (*p_text == ' ') {
		float w = m_unk0x28 * m_unk0x14;
		*p_width = w;
		return 1;
	}

	cSpecialCharManager* glyphs = g_unk0x679b74;
	if (glyphs) {
		if (glyphs->IsCharASpecialCharIcon(p_text, p_length)) {
			*p_width = glyphs->FUN_004c5030(p_text, p_length, this);
			return 1;
		}
	}

	*p_width = (m_glyphs[CharacterLookup[*p_text]].m_w + m_unk0x2c) * m_unk0x14;
	return 1;
}

// A font that shares the textures of p_parent (their use counts go up).
// FUNCTION: LEGORACERS2 0x4c3ed0
void cFont::FUN_004c3ed0(int p_id, cFont* p_parent)
{
	*this = *p_parent;
	m_id = p_id;

	for (int i = 0; i < NumTextures; i++) {
		g_renderer->FUN_004c0ec0(m_ids[i]);
	}
}
