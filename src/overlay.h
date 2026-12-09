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
	// Both components in place (no temporary): texture corners (0x40b6f0, the 0x47e3e0 node texture) and the
	// whole-texture uv pairs; the original stores the constants straight into the member.
	void Set(float p_x, float p_y)
	{
		m_x = p_x;
		m_y = p_y;
	}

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

// A texture page and the two corners of the area used (PS2 cTextureRect, size 0x14; Coords is cTextureUV[2],
// here sVec2). The constructor is inline; where the inliner declines it, callers call its COMDAT copy 0x40b840
// (PS2 sOverlayProps::sOverlayProps runs it for Texture after Colour's). One type for every texture handle +
// rectangle record: the HUD sprite table (PS2 cOverlayTextureManager::TextureInfo), particle nodes, geysers, fireworks.
// SIZE 0x14
struct cTextureRect {
	// FUNCTION: LEGORACERS2 0x40b840
	cTextureRect() : m_page(0) {}
	cTextureRect(int p_page, const sVec2& p_uv0, const sVec2& p_uv1) : m_page(p_page)
	{
		m_uv[0] = p_uv0;
		m_uv[1] = p_uv1;
	}

	void FUN_00434b00(); // whole texture: (0, 1) - (1, 0); hudgraphics.cpp

	int m_page;     // 0x00 PS2 Index
	sVec2 m_uv[2];  // 0x04 PS2 Coords
};

// Description of a sprite; also the quad passed to the renderer (PS2 sOverlayProps, size 0x54). PS2 has the
// constructor out of line in Overlay.cpp (192 bytes): member constructors (Positions / ClipWindow sPoint loops,
// Colour white, Texture), then Angle .. Layer zeroed, Positions[0] = Positions[1] = (0, 0), ClipWindow (0, 0) -
// (1, 1). On PC it is inline.
// SIZE 0x54
struct sOverlayProps {
	sOverlayProps() : m_color(0xffffffff)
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

	sVec2 m_rect[2];        // 0x00 PS2 Positions: top left, bottom right (screen fractions)
	sVec2 m_clip[2];        // 0x10 PS2 ClipWindow: drawn only when m_rect overlaps this
	sVec2 m_tile;           // 0x20 PS2 TileSize: tile size for m_mode 2
	unsigned int m_color;   // 0x28 PS2 Colour (cBGRA): ARGB, alpha at 0x2b
	cTextureRect m_texture; // 0x2c PS2 Texture
	float m_unk0x40;        // 0x40 PS2 Angle
	int m_unk0x44;          // 0x44 PS2 Transparency
	int m_mode;             // 0x48 PS2 OverlayFlags: bit 0 position is the centre; 2: tiled
	int m_viewport;         // 0x4c PS2 OverlayCamera: 3 = all viewports
	int m_layer;            // 0x50 PS2 Layer: 0 - 15
};

// SIZE 0x58
struct cOverlay {
	cOverlay() : m_flags(0) {}

	void ReInitialise(const sOverlayProps* p_desc);                  // init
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
	sOverlayProps m_desc; // 0x04
};

// Description of a text (PS2 sTextStringProps, size 0x34; no out-of-line constructor in the PS2 build).
// SIZE 0x34
struct sTextStringProps {
	sTextStringProps() : m_font(0), m_color(0xffffffff)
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
	sVec2 m_pos;           // 0x08 PS2 Position
	sVec2 m_clip[2];       // 0x10 PS2 ClipWindow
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

	int GetCharacter(wchar_t p_char, sOverlayProps* p_quad, float* p_width);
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

	void ReInitialise(int p_id, const sTextStringProps* p_desc); // init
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
	sTextStringProps m_desc;        // 0x208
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

	cOverlay* GetOverlay(const sOverlayProps* p_desc);     // allocate
	void UpdateOverlayLists(cOverlay* p_item, int p_from, int p_to);    // move between layers, -1 = free list
	cTextString* GetTextString(const sTextStringProps* p_desc, int p_id);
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

class cSpecialCharManager; // special glyph table: specialglyphs.h

// 0x679b6c / 0x679b70 / 0x679b74 are the last members of g_overlayManager (0x655228 + 0x24944 / 0x24948 /
// 0x2494c), read by absolute address all over the game; separate globals were never set (the overlay
// manager's setters write its members): null localisation in the standalone build (notes/workers/sb1.md).
#define g_unk0x679b6c (g_overlayManager.m_unk0x24944)
#define g_unk0x679b70 ((cLocalisationStringsManager*) g_overlayManager.m_unk0x24948)
#define g_unk0x679b74 ((cSpecialCharManager*) g_overlayManager.m_unk0x2494c)

#endif // OVERLAY_H
