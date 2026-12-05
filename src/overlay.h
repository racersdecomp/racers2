#ifndef OVERLAY_H
#define OVERLAY_H

#include "camera.h" // gpCurrentCamera (viewport)
#include "objectlist.h"

#include <stddef.h>

// 2D overlay: sprites and text drawn over the 3D view (0x4b2d10 - 0x4b4670). One global manager
// object, named "Global Overlay Manager", owns fixed pools of 300 sprites and 200 texts, each kept
// in 16 layers. All names except cOverlayManager's object name are guesses.

class cLocalisationStringsManager;

// 2D vector. The default constructor is out of line (0x409190, not in this unit): arrays of
// sVec2 are built with the compiler's vector constructor iterator (0x401020).
// SIZE 0x08
struct sVec2 {
	// The shared empty constructor: emitted (and folded with every other empty constructor) where
	// the vector constructor iterator needs its address; inlined, i.e. no code, everywhere else.
	// FUNCTION: LEGORACERS2 0x409190 FOLDED
	sVec2() {}
	sVec2(float p_x, float p_y) : m_x(p_x), m_y(p_y) {}

	sVec2& operator+=(const sVec2& p_other)
	{
		m_x += p_other.m_x;
		m_y += p_other.m_y;
		return *this;
	}
	sVec2& operator-=(const sVec2& p_other)
	{
		m_x -= p_other.m_x;
		m_y -= p_other.m_y;
		return *this;
	}
	sVec2& operator*=(float p_s)
	{
		m_x *= p_s;
		m_y *= p_s;
		return *this;
	}

	float m_x; // 0x00
	float m_y; // 0x04
};

// One texture stage of sOverlayRenderState.
// SIZE 0x08
struct sOverlayRenderStage {
	sOverlayRenderStage() : m_unk0x00(-1), m_texture(-1), m_unk0x06(0xf), m_unk0x07(3) {}

	int m_unk0x00;           // 0x00
	short m_texture;         // 0x04
	unsigned char m_unk0x06; // 0x06
	unsigned char m_unk0x07; // 0x07
};

// Render state passed to the renderer's quad drawing call (renderer vtable +0xf4).
// SIZE 0x28
struct sOverlayRenderState {
	sOverlayRenderState() : m_unk0x06(0) {}

	int m_unk0x00;                     // 0x00
	short m_unk0x04;                   // 0x04
	unsigned char m_unk0x06;           // 0x06
	unsigned char m_unk0x07;           // 0x07
	sOverlayRenderStage m_stages[4];   // 0x08
};

// Colour and texture of a sprite: an embedded struct with its own constructor (its `this` is the
// strength-reduced base of cOverlayManager's sprite-array loop, 0x4b30c0). The PS2 build's sOverlayProps
// has the same offsets: a 4-byte colour class (cBGRA) at 0x28, set to white with the members, and the
// texture page int at 0x2c; it does not show whether the two were wrapped in one struct.
// SIZE 0x08
struct sOverlaySpriteMat {
	sOverlaySpriteMat() : m_color(0xffffffff), m_texture(0) {}

	// Used by cOverlay::SetAlpha. Rule G10: this struct (+11 front-end symbols), this setter (+5) and
	// the removed duplicate sObjectDescHead (-16) leave the symbol count after overlay.h unchanged; 0x4e2850,
	// 0x434ed0, 0x4360d0, 0x446790 and 0x4297d0 move when it changes (tools/g10predict.py before editing).
	void SetAlpha(unsigned char p_alpha) { ((unsigned char*) &m_color)[3] = p_alpha; }

	unsigned int m_color; // 0x00 ARGB, alpha at 0x03
	int m_texture;        // 0x04 the low 16 bits go to the render state
};

// Description of a sprite; also the quad passed to the renderer.
// SIZE 0x54
struct sOverlaySpriteDesc {
	sOverlaySpriteDesc()
	{
		m_unk0x40 = 0;
		m_unk0x44 = 0;
		m_mode = 0;
		m_viewport = 0;
		m_layer = 0;
		m_rect[0] = m_rect[1] = sVec2(0.0f, 0.0f);
		m_clip[0] = sVec2(0.0f, 0.0f);
		m_clip[1] = sVec2(1.0f, 1.0f);
	}

	sVec2 m_rect[2];        // 0x00 top left, bottom right (screen fractions)
	sVec2 m_clip[2];        // 0x10 drawn only when m_rect overlaps this
	float m_tileW;          // 0x20 tile size for m_mode 2
	float m_tileH;          // 0x24
	sOverlaySpriteMat m_mat; // 0x28
	sVec2 m_uv[2];          // 0x30
	float m_unk0x40;        // 0x40: rotation angle
	int m_unk0x44;          // 0x44
	int m_mode;             // 0x48 bit 0: position is the centre; 2: tiled
	int m_viewport;         // 0x4c 3 = all viewports
	int m_layer;            // 0x50 0 - 15
};

// SIZE 0x58
struct cOverlay {
	cOverlay() : m_flags(0) {}

	void ReInitialise(const sOverlaySpriteDesc* p_desc);                  // init
	void Free();                                                  // free
	void SetVisibility(int p_visible);
	void SetPosition(const sVec2* p_pos);
	void MovePosition(const sVec2* p_delta);
	void SetSize(const sVec2* p_size);                               // negative components are kept
	void GetSize(sVec2* p_size);
	void GetOverlayBounds(sVec2* p_min, sVec2* p_max);
	void SetTexture(const sVec2* p_uv0, const sVec2* p_uv1, int p_texture); // texture -1: keep
	void SetTexturePage(int p_texture);
	void SetColour(const unsigned int* p_color);
	void SetAlpha(unsigned char p_alpha);
	void SetAngle(float p_unk);
	void SetLayer(int p_layer);
	void SetClipWindow(const sVec2* p_min, const sVec2* p_max);           // clip rectangle

	unsigned int m_flags;      // 0x00 bit 0: in use, bit 1: visible
	sOverlaySpriteDesc m_desc; // 0x04
};

// Description of a text.
// SIZE 0x34
struct sOverlayTextDesc {
	sOverlayTextDesc() : m_font(0), m_color(0xffffffff)
	{
		m_flags = 0;
		m_layer = 0;
		m_scale = 1.0f;
		m_speed = 0;
		m_viewport = 0;
		m_clip[0] = sVec2(0.0f, 0.0f);
		m_clip[1] = sVec2(1.0f, 1.0f);
	}

	struct cFont* m_font;  // 0x00
	unsigned int m_color;  // 0x04 ARGB, alpha at 0x07
	float m_x;             // 0x08
	float m_y;             // 0x0c
	sVec2 m_clip[2];       // 0x10
	unsigned int m_flags;  // 0x20 bits 0-1: alignment (1 centre, 2 right), 2: fixed width digits,
	                       //      3: scaled, 4: typewriter, 5: wave, 6: pulse
	int m_layer;           // 0x24
	float m_scale;         // 0x28
	float m_speed;         // 0x2c
	int m_viewport;        // 0x30
};

// One glyph of a font: its place in a font texture. The u / v / du / dv values are texture
// coordinates after the constructor has finished; w / h are pixel sizes.
// SIZE 0x1c
struct sFontGlyph {
	int m_texture; // 0x00
	float m_u;     // 0x04
	float m_v;     // 0x08
	float m_w;     // 0x0c
	float m_h;     // 0x10
	float m_du;    // 0x14
	float m_dv;    // 0x18
};

// Font used by cTextString and the on-screen fonts (unit 0x4c3450, font.cpp). Built from a .tga
// strip of glyph cells that is repacked into one or more power-of-two textures.
// SIZE 0x1d54
struct cFont {
	// The original's constructors are inline and call out-of-line initialisers: 0x4c3540 returns
	// 1 / 0 (ignored by every caller) and 0x4c3ed0 returns nothing, so neither is a real
	// constructor (a constructor would return this in eax; the callers keep the new result in ebx).
	cFont(int p_id, const char* p_file, const char* p_charset, int p_cellWidth, int p_caseMode)
	{
		Load(p_id, p_file, p_charset, p_cellWidth, p_caseMode);
	}
	cFont(int p_id, cFont* p_parent) { FUN_004c3ed0(p_id, p_parent); }
	// PS2 line table: `delete font` in the font manager carries the texture-unload loop on its own line, so the
	// destructor is inline (defined in fontset.cpp, its only user).
	inline ~cFont();

	int Load(int p_id, const char* p_file, const char* p_charset, int p_cellWidth, int p_caseMode);
	void FUN_004c3ed0(int p_id, cFont* p_parent); // derived font

	int GetCharacter(wchar_t p_char, sOverlaySpriteDesc* p_quad, float* p_width);
	int GetCharacterWidth(const wchar_t* p_text, int* p_length, float* p_width);

	int m_id;                       // 0x00
	int m_bits;                     // 0x04 bits per pixel of the glyph bitmaps
	int m_numGlyphs;                // 0x08
	int m_unk0x0c;                  // 0x0c
	int TextureSize;                  // 0x10 width and height of each font texture
	float m_unk0x14;                // 0x14 character width scale
	float m_unk0x18;                // 0x18 character height scale
	float m_unk0x1c;                // 0x1c widest glyph - 2
	float m_unk0x20;                // 0x20 glyph row height
	float m_unk0x24;                // 0x24 widest digit
	float m_unk0x28;                // 0x28 width of a space
	float m_unk0x2c;                // 0x2c 1.0 (gap added to every width)
	sFontGlyph m_glyphs[0x100];     // 0x30
	unsigned char CharacterLookup[0x100]; // 0x1c30 character -> glyph index (0xff: none)
	int m_ids[8];                   // 0x1d30 texture ids
	int NumTextures;                   // 0x1d50
};

// SIZE 0x254
// VTABLE: LEGORACERS2 0x535ca0
class cTextString {
public:
	cTextString() : m_flags(0), m_width(0)
	{
		m_text[0] = 0;
	}
	~cTextString() {}

	virtual float CalcStringWidth();                                 // 0x4b44e0: width
	virtual void Update(float p_dt);                        // 0x4b43d0: update
	virtual void Render(sOverlayRenderState* p_state);      // 0x4b3fd0: draw

	void ReInitialise(int p_id, const sOverlayTextDesc* p_desc); // init
	void Free();                                         // free
	void SetVisibility(int p_visible);
	void FUN_004b3980(const wchar_t* p_text, unsigned int p_flags, float p_speed);
	void FUN_004b3b10(int p_id, unsigned int p_flags, float p_speed);
	void FUN_004b3b70(const char* p_text, unsigned int p_flags, float p_speed);
	void FUN_004b3bb0(const wchar_t* p_text, int p_space);       // append
	void FUN_004b3cc0(int p_id, int p_space);
	void FUN_004b3d00(const char* p_text, int p_space);
	void SetPosition(const sVec2* p_pos, int p_align);          // align -1: keep
	void MovePosition(const sVec2* p_delta);
	void SetColour(const unsigned int* p_color);
	void FUN_004b3e00(unsigned char p_alpha);
	void SetLayer(int p_layer);
	void SetFont(cFont* p_font);
	void SetScale(float p_scale);
	float GetScale();                                        // scale
	float GetStringHeight();                                        // height
	void SetClipWindow(const sVec2* p_min, const sVec2* p_max);   // clip rectangle
	int GetNumChars();                                          // length
	void GetStringBounds(sVec2* p_min, sVec2* p_max);               // bounds

	wchar_t m_text[0x100];          // 0x004
	unsigned int m_flags;           // 0x204 bit 0: in use, bit 1: visible
	sOverlayTextDesc m_desc;        // 0x208
	unsigned char m_markers[8];     // 0x23c positions of the special glyphs in m_text
	int m_numMarkers;               // 0x244
	float m_time;                   // 0x248
	int StringWidth;                    // 0x24c typewriter position
	float m_width;                  // 0x250
};

// SIZE 0x08
struct sOverlaySpriteNode {
	cOverlay* m_item;     // 0x00
	sOverlaySpriteNode* m_next; // 0x04
};

// SIZE 0x08
struct sOverlayTextNode {
	cTextString* m_item;     // 0x00
	sOverlayTextNode* m_next; // 0x04
};

// SIZE 0x24950
// VTABLE: LEGORACERS2 0x535cac
class cOverlayManager : public cObject {
public:
	cOverlayManager(sObjectDesc* p_desc);

	int UpdateObject(float p_time); // VTable0x18: update the texts
	// FUNCTION: LEGORACERS2 0x4b3320
	virtual int GetObjectSize() { return sizeof(cOverlayManager); }

	cOverlay* GetOverlay(const sOverlaySpriteDesc* p_desc);     // allocate
	void UpdateOverlayLists(cOverlay* p_item, int p_from, int p_to);    // move between layers, -1 = free list
	cTextString* GetTextString(const sOverlayTextDesc* p_desc, int p_id);
	void UpdateTextStringLists(cTextString* p_item, int p_from, int p_to);
	void SetNumLayersOnTop(int p_count);
	void RenderOverlay(int p_front);                                     // draw
	void RegisterLocalisationManager(int p_unk);
	void UnregisterLocalisationManager(int p_unk);
	void RegisterSpecialCharManager(int p_unk);

	cOverlay m_sprites[300];          // 0x00058
	sOverlaySpriteNode m_spriteNodes[300];  // 0x06778
	sOverlaySpriteNode* m_spriteFree;       // 0x070d8
	sOverlaySpriteNode* m_spriteLayers[16]; // 0x070dc
	cTextString m_texts[200];              // 0x0711c
	sOverlayTextNode m_textNodes[200];      // 0x242bc
	sOverlayTextNode* m_textFree;           // 0x248fc
	sOverlayTextNode* m_textLayers[16];     // 0x24900
	int m_numFrontLayers;                   // 0x24940 layers drawn by RenderOverlay(1)
	int m_unk0x24944;                       // 0x24944
	int m_unk0x24948;                       // 0x24948
	int m_unk0x2494c;                       // 0x2494c
};

extern cOverlayManager g_overlayManager;

// ---------------------------------------------------------------------------
// Not decompiled yet; provisional declarations for this unit.
// ---------------------------------------------------------------------------

// The renderer gpRenderer, as far as this unit uses it (stubs.h has a placeholder
// cUnk0x549dfc without virtual functions).
class cUnk0x549dfcOverlayView {
public:
	virtual void VTable0x00() = 0;
	virtual void VTable0x04() = 0;
	virtual void VTable0x08() = 0;
	virtual void VTable0x0c() = 0;
	virtual void VTable0x10() = 0;
	virtual void VTable0x14() = 0;
	virtual void VTable0x18() = 0;
	virtual void VTable0x1c() = 0;
	virtual void VTable0x20() = 0;
	virtual void VTable0x24() = 0;
	virtual void VTable0x28() = 0;
	virtual void VTable0x2c() = 0;
	virtual void VTable0x30() = 0;
	virtual void VTable0x34() = 0;
	virtual void VTable0x38() = 0;
	virtual void VTable0x3c() = 0;
	virtual void VTable0x40() = 0;
	virtual void VTable0x44() = 0;
	virtual void VTable0x48() = 0;
	virtual void VTable0x4c() = 0;
	virtual void VTable0x50() = 0;
	virtual void VTable0x54() = 0;
	virtual void VTable0x58() = 0;
	virtual void VTable0x5c() = 0;
	virtual void VTable0x60() = 0;
	virtual void VTable0x64() = 0;
	virtual void VTable0x68() = 0;
	virtual void VTable0x6c() = 0;
	virtual void VTable0x70() = 0;
	virtual void VTable0x74() = 0;
	virtual void VTable0x78() = 0;
	virtual void VTable0x7c() = 0;
	virtual void VTable0x80() = 0;
	virtual void VTable0x84() = 0;
	virtual void VTable0x88() = 0;
	virtual void VTable0x8c() = 0;
	virtual void VTable0x90() = 0;
	virtual void VTable0x94() = 0;
	virtual void VTable0x98(int p_enable) = 0;
	virtual void VTable0x9c() = 0;
	virtual void VTable0xa0() = 0;
	virtual void VTable0xa4() = 0;
	virtual void VTable0xa8() = 0;
	virtual void VTable0xac() = 0;
	virtual void VTable0xb0() = 0;
	virtual void VTable0xb4() = 0;
	virtual void VTable0xb8() = 0;
	virtual void VTable0xbc() = 0;
	virtual void VTable0xc0() = 0;
	virtual void VTable0xc4() = 0;
	virtual void VTable0xc8() = 0;
	virtual void VTable0xcc() = 0;
	virtual void VTable0xd0() = 0;
	virtual void VTable0xd4() = 0;
	virtual void VTable0xd8() = 0;
	virtual void VTable0xdc() = 0;
	virtual void VTable0xe0() = 0;
	virtual void VTable0xe4() = 0;
	virtual void VTable0xe8() = 0;
	virtual void VTable0xec() = 0;
	virtual void VTable0xf0() = 0;
	virtual void VTable0xf4(const sOverlaySpriteDesc* p_quad, sOverlayRenderState* p_state) = 0; // draw quad
	virtual void VTable0xf8() = 0;
	virtual void VTable0xfc() = 0;
	virtual void VTable0x100() = 0;
	virtual void VTable0x104() = 0;
	virtual void VTable0x108() = 0;
	virtual void VTable0x10c() = 0;
	virtual void VTable0x110() = 0;
	virtual void VTable0x114() = 0;
	virtual void VTable0x118() = 0;
	virtual void VTable0x11c() = 0;
	virtual void VTable0x120() = 0;
	virtual void VTable0x124(int p_mode) = 0;
};

inline cUnk0x549dfcOverlayView* FUN_inline_OverlayRenderer()
{
	return (cUnk0x549dfcOverlayView*) gpRenderer;
}

class cSpecialCharManager; // special glyph table: specialglyphs.h

// 0x679b6c / 0x679b70 / 0x679b74 are the last members of g_overlayManager (0x655228 + 0x24944 / 0x24948 /
// 0x2494c), read by absolute address all over the game; separate globals were never set (the overlay
// manager's setters write its members): null localisation in the standalone build (notes/workers/sb1.md).
#define g_unk0x679b6c (g_overlayManager.m_unk0x24944)
#define g_unk0x679b70 ((cLocalisationStringsManager*) g_overlayManager.m_unk0x24948)
#define g_unk0x679b74 ((cSpecialCharManager*) g_overlayManager.m_unk0x2494c)

#endif // OVERLAY_H
