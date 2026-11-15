#ifndef GAMEVIEW_H
#define GAMEVIEW_H

#include "gmglobals.h"

#include "objectlist.h"
#include "overlay.h"
#include "profile.h"
#include "terrain.h"
#include "startlights.h"
#include "hudwidget.h"
#include "reverb.h"
#include "chatbox.h"
#include "bonusgame.h"
#include "foyerhotspot.h"

// Provisional views of the engine and game objects that the game-mode units (0x4069c0 -
// 0x40b8c0) use. Every class here is a typed window on an object that is decompiled elsewhere
// (or not at all yet); when the real declaration is integrated, replace the include and drop the
// view. The global at 0x554450 selects the current game mode; 0x554470 - 0x5544c4 are pointers
// to the objects of the individual modes (names are guesses).

// ---------------------------------------------------------------------------
// 2D overlay (the real declarations are overlay.h's in the integrated tree)
// ---------------------------------------------------------------------------

// sHudVec2: hudwidget.h.

// Two floats that are assigned from an sHudVec2 temporary.
struct sHudFloat2 {
	sHudFloat2& operator=(const sHudVec2& p_v)
	{
		m_x = p_v.m_x;
		m_y = p_v.m_y;
		return *this;
	}

	float m_x; // 0x00
	float m_y; // 0x04
};

// 4-byte colour.
struct sHudColor {
	sHudColor(unsigned char p_r, unsigned char p_g, unsigned char p_b, unsigned char p_a)
	{
		m_r = p_r;
		m_g = p_g;
		m_b = p_b;
		m_a = p_a;
	}

	unsigned char m_r; // 0x00
	unsigned char m_g; // 0x01
	unsigned char m_b; // 0x02
	unsigned char m_a; // 0x03
};

// Texture handle with an out-of-line constructor that zeroes it (0x40b840, pausescreen.cpp):
// profile.h's cUnk0x40b840.
typedef cUnk0x40b840 cHudTexture;

typedef sFont sHudFont;

// Text description (sOverlayTextDesc in overlay.h).
// SIZE 0x34
struct sHudTextDesc {
	sHudTextDesc()
		: m_font(0), m_color(0xffffffff), m_flags(0), m_layer(0), m_scale(1.0f), m_speed(0), m_viewport(0)
	{
		m_clip0 = sHudVec2(0.0f, 0.0f);
		m_clip1 = sHudVec2(1.0f, 1.0f);
	}

	sHudFont* m_font;      // 0x00
	unsigned int m_color;  // 0x04
	sHudVec2 m_pos;        // 0x08
	sHudVec2 m_clip0;      // 0x10
	sHudVec2 m_clip1;      // 0x18
	unsigned int m_flags;  // 0x20
	int m_layer;           // 0x24
	float m_scale;         // 0x28
	float m_speed;         // 0x2c
	int m_viewport;        // 0x30
};

// Sprite description (sOverlaySpriteDesc in overlay.h).
// SIZE 0x54
struct sHudSpriteDesc {
	sHudSpriteDesc() : m_color(0xffffffff)
	{
		sHudVec2 zero(0.0f, 0.0f);
		m_pos.m_x = zero.m_x;
		m_pos.m_y = zero.m_y;
		m_size.m_x = zero.m_x;
		m_size.m_y = zero.m_y;
		m_clip0 = sHudVec2(0.0f, 0.0f);
		m_clip1 = sHudVec2(1.0f, 1.0f);
		m_unk0x40 = 0;
		m_unk0x44 = 0;
		m_mode = 0;
		m_viewport = 0;
		m_layer = 0;
	}

	sHudVec2 m_pos;          // 0x00
	sHudVec2 m_size;         // 0x08
	sHudVec2 m_clip0;        // 0x10
	sHudVec2 m_clip1;        // 0x18
	sHudFloat2 m_tile;       // 0x20
	unsigned int m_color;    // 0x28
	cHudTexture m_texture;   // 0x2c
	sHudVec2 m_uv0;          // 0x30
	sHudVec2 m_uv1;          // 0x38
	int m_unk0x40;           // 0x40
	int m_unk0x44;           // 0x44
	int m_mode;              // 0x48
	int m_viewport;          // 0x4c
	int m_layer;             // 0x50
};

// The sprite and text handles and the overlay manager are overlay.h's sOverlaySprite, cOverlayText
// and g_overlayManager (0x655228); sHudSpriteDesc / sHudTextDesc are views of sOverlaySpriteDesc /
// sOverlayTextDesc with the constructor shapes these units need (cast when passing them).

// ---------------------------------------------------------------------------
// Game objects
// ---------------------------------------------------------------------------

// The font holder at 0x5544c4.
struct sHudFontHolder {
	sHudFont* m_unk0x00; // 0x00 (the screen printer's font)
	sHudFont* m_font; // 0x04
};

// sInt4 and sGamePlayerSlot (the player slots of the game data): terrain.h.
// The game data at 0x53e3c0 (players at 0x28, the eight sGamePlayerSlot at 0x4c): terrain.h sGameState.
// One entry of the idle demo table at 0x53e390 (five entries).
struct sIdleDemo {
	int m_unk0x00; // 0x00 goes to sGameData::m_unk0x0c
	int m_unk0x04; // 0x04 goes to sGameData::m_unk0x10
};

extern sIdleDemo g_unk0x53e390[];

// The game objects at 0x554470 and 0x5544a8 (only the members used here).
// The object at 0x554470 (state, timer, options): cHudResources (hudwidget.h).

class cOverlayText;
class cMenuItem;
class cUnk0x5544a8 {
public:
	void FUN_0041de70(int p_a);
	float FUN_00423100(int p_unk, cOverlayText* p_text); // width of a text (w/g11)
	int FUN_00423090(sVec2* p_min, sVec2* p_max);        // bounds of the page (0 = none) (w/u28)
	void FUN_004230d0(sVec2* p_min, sVec2* p_max);       // bounds of the extra (w/u28)
	void FUN_004236a0(const sVec2* p_min, const sVec2* p_max); // clip rectangle (w/u28)
	void FUN_00423710(const sVec2* p_min, const sVec2* p_max); // clip rectangle of the extra (w/u28)

	char m_unk0x00[0x19c];
	int m_unk0x19c;                // 0x19c
	int m_unk0x1a0;                // 0x1a0
	int m_unk0x1a4;                // 0x1a4
	char m_unk0x1a8[0x1dc - 0x1a8];
	int m_unk0x1dc;                // 0x1dc
	char m_unk0x1e0[0x1ec - 0x1e0];
	int m_unk0x1ec;                // 0x1ec
	char m_unk0x1f0[0x208 - 0x1f0];
	int m_unk0x208;                // 0x208
	int m_unk0x20c;                // 0x20c
	char m_unk0x210[0x218 - 0x210];
	unsigned int m_unk0x218;       // 0x218 (menuitems.cpp, w/g21)
	char m_unk0x21c[0x26c - 0x21c];
	cMenuItem* m_unk0x26c[18];     // 0x26c
};

// The mode-4 object at 0x554474: sUnk0x554474 (startlights.h).

// The renderer g_unk0x549dfc, as far as the game-mode units use it (stubs.h has a placeholder
// cUnk0x549dfc without virtual functions).
class cHudRendererView {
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
	virtual void VTable0x98() = 0;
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
	virtual void VTable0xf4() = 0;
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
	virtual void VTable0x124() = 0;
	virtual void VTable0x128() = 0;
	virtual void VTable0x12c() = 0;
	virtual void VTable0x130() = 0;
	virtual void VTable0x134() = 0;
	virtual void VTable0x138() = 0;
	virtual void VTable0x13c() = 0;
	virtual void VTable0x140() = 0;
	virtual void VTable0x144() = 0;
	virtual void VTable0x148() = 0;
	virtual void VTable0x14c() = 0;
	virtual void VTable0x150() = 0;
	virtual void VTable0x154() = 0;
	virtual void VTable0x158() = 0;
	virtual void VTable0x15c() = 0;
	virtual void VTable0x160() = 0;
	virtual void VTable0x164() = 0;
	virtual void VTable0x168() = 0;
	virtual void VTable0x16c() = 0;
	virtual void VTable0x170() = 0;
	virtual void VTable0x174() = 0;
	virtual void VTable0x178() = 0;
	virtual void VTable0x17c(int p_enable) = 0;
	virtual void VTable0x180() = 0;
	virtual void VTable0x184() = 0;
	virtual void VTable0x188() = 0;
	virtual void VTable0x18c() = 0;
	virtual void VTable0x190() = 0;
	virtual void VTable0x194() = 0;
	virtual int VTable0x198() = 0;
};

inline cHudRendererView* FUN_inline_HudRenderer()
{
	return (cHudRendererView*) g_unk0x549dfc;
}

// A player (the pointers at sGameData + 0x28).
struct sPlayerInfo {
	int m_unk0x00;
	unsigned int m_flags; // 0x04
};

struct sGamePlayer {
	sPlayerInfo* FUN_0044a520(int p_a);

	char m_unk0x00[0x6c];
	int m_unk0x6c; // 0x6c
};

// The mode objects at 0x554478, 0x55447c, 0x5544a0, 0x5544b0, 0x5544b4 and 0x5544bc (only the
// members used here).
struct cUnk0x554478 {
	char m_unk0x00[0x58];
	int m_state; // 0x58
};

// cUnk0x55447c (0x55447c, state at 0x58): foyerhotspot.h.

struct cUnk0x5544a0 {
	char m_unk0x00[0x58];
	int* m_unk0x58; // 0x58
};

// The object at 0x5544b4 is cBonusGame (bonusgame.h).

// The chat box at 0x5544b0 (sUnk0x5544b0, chatbox.h) is a cObject; this view names its 0x5c.
class cUnk0x5544b0View : public cObject {
public:
	int m_unk0x58; // 0x58
	int m_unk0x5c; // 0x5c
};

// The object at 0x5544bc is cReverbManager (reverb.h).

extern int g_unk0x572f94;

#endif // GAMEVIEW_H
