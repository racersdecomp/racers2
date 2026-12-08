#ifndef MOUSECURSOR_H
#define MOUSECURSOR_H

#include "inputstate.h"
#include "overlay.h"
#include "hudgraphics.h" // cOverlayTextureManager

// Formerly a separate plain struct (sVec2's default constructor was out of line); the original's
// default constructor is inline and empty, so these are plain sVec2.
typedef sVec2 sPoint2;

// The description of a sprite as the front-end code builds it. The original's rectangles and clip
// are plain floats (only the uv pair is built by the sVec2 constructor), so the layout of
// sOverlaySpriteDesc is redeclared here; it is passed to the overlay manager by cast.
struct sPodUv {
	sVec2 m_v[2];
};

// One constructor for every user: the PS2 build's out-of-line sOverlayProps::sOverlayProps() stores the
// colour and texture, then the scalars, the rectangle pair, then the clip pair (b184). Users that look
// different set members again after it (0x426a30 re-sets m_rect[0] and m_layer).
struct sSpriteDescPod {
	sSpriteDescPod() : m_color(0xffffffff), m_texture(0)
	{
		m_unk0x40 = 0.0f;
		m_unk0x44 = 0;
		m_mode = 0;
		m_viewport = 0;
		m_layer = 0;
		*(sVec2*) &m_rect[0] = *(sVec2*) &m_rect[1] = sVec2(0.0f, 0.0f);
		*(sVec2*) &m_clip[0] = sVec2(0.0f, 0.0f);
		*(sVec2*) &m_clip[1] = sVec2(1.0f, 1.0f);
	}

	sPoint2 m_rect[2]; // 0x00
	sPoint2 m_clip[2]; // 0x10
	float m_tileW;     // 0x20
	float m_tileH;     // 0x24
	unsigned int m_color; // 0x28
	int m_texture;     // 0x2c
	sPodUv m_uv[1];    // 0x30 (an array of a struct holding the pair gives the vector constructor iterator call)
	float m_unk0x40;   // 0x40: rotation angle (float: sOverlaySpriteDesc; the original stores an immediate 0 here in 0x417fd0)
	int m_unk0x44;     // 0x44
	int m_mode;        // 0x48
	int m_viewport;    // 0x4c
	int m_layer;       // 0x50
};

// Texture rectangle in the table of the global 0x554488 (20 byte records starting at 0x04).
// SIZE 0x14
struct sSpriteTexEntry {
	int m_texture;  // 0x00
	sVec2 m_uv[2];  // 0x04
};

// The sprite sheet / texture table global at 0x554488 (the Game Manager's m_unk0x90, gmglobals.h;
// 0x15ec bytes, ctor 0x434240).
// SIZE 0x15ec
class sUnk0x554488 {
public:
	// The object is hudgraphics.h's cOverlayTextureManager (w/u15; its functions are real there). This view
	// keeps the names the UI code uses and forwards to it.
	cOverlayTextureManager* FUN_inline_Gfx() { return (cOverlayTextureManager*) this; }
	void LoadSecondaryBackGroundTextures() { FUN_inline_Gfx()->LoadSecondaryBackGroundTextures(); } // acquire
	void RemoveSecondaryBackGroundTextures() { FUN_inline_Gfx()->RemoveSecondaryBackGroundTextures(); } // release
	void LoadTextBoxTextures() { FUN_inline_Gfx()->LoadTextBoxTextures(); }
	void RemoveTextBoxTextures() { FUN_inline_Gfx()->RemoveTextBoxTextures(); }
	void FUN_00435b40(void* p_flags) { FUN_inline_Gfx()->FUN_00435b40((int*) p_flags); }
	void RemovePlayerFaceTextures(void* p_flags) { FUN_inline_Gfx()->RemovePlayerFaceTextures((int*) p_flags); }
	void LoadMouseCursorTextures() { FUN_inline_Gfx()->LoadMouseCursorTextures(); } // (w/g38)
	void RemoveMouseCursorTextures() { FUN_inline_Gfx()->RemoveMouseCursorTextures(); }
	void LoadLoadingScreenTextures(int p_a) { FUN_inline_Gfx()->LoadLoadingScreenTextures(p_a); }
	void RemoveLoadingScreenTextures(int p_a) { FUN_inline_Gfx()->RemoveLoadingScreenTextures(p_a); }
	void LoadCharacterFaceTextures(int p_speaker) { FUN_inline_Gfx()->LoadCharacterFaceTextures(p_speaker); }
	void RemoveCharacterFaceTextures(int p_speaker) { FUN_inline_Gfx()->RemoveCharacterFaceTextures(p_speaker); }
	void RemoveHUDTextures(void* p_owner) { FUN_inline_Gfx()->RemoveHUDTextures(p_owner); } // (hud.cpp)
	void LoadHUDTextures(void* p_owner) { FUN_inline_Gfx()->LoadHUDTextures(p_owner); } // (hud.cpp)
	void LoadMenuTextures(int p_flag) { FUN_inline_Gfx()->LoadMenuTextures(p_flag); } // (frontend.cpp)
	void RemoveMenuTextures(int p_flag) { FUN_inline_Gfx()->RemoveMenuTextures(p_flag); } // (frontend.cpp)
	void LoadMenuBoxTextures(int p_a) { FUN_inline_Gfx()->LoadMenuBoxTextures(p_a); } // (tipbox.cpp)
	void RemoveMenuBoxTextures(int p_a) { FUN_inline_Gfx()->RemoveMenuBoxTextures(p_a); }

	sSpriteTexEntry* FUN_inline_Entry(int p_index) { return &m_entries[p_index]; }

	int m_unk0x00;
	sSpriteTexEntry m_entries[0x116]; // 0x04
	char m_unk0x15e0[0x15ec - 0x15e0];
};

// The mouse pointer sprite, 0x10 bytes (the pointer is at +0x7c of the global at 0x554470).
// The name is a guess from the behaviour (a sprite moved by relative x / y bytes and clamped to
// the screen).
class cMouseControl {
public:
	cMouseControl() : m_enabled(0), m_sprite(0), m_buttons(0), m_pressed(0) {}
	void Initialise(); // PS2 name (no PC body; return type not attested)
	void ShutDown(); // PS2 name (no PC body; return type not attested)
	void Begin();                       // create the sprite
	void End();                       // free it
	void Update(const sRawInput* p_input);
	void SetCursorPosition(const sVec2* p_pos);
	void GetCursorPosition(sVec2* p_pos);           // position of the hot spot
	void SetCursorActive(int p_pressed);          // select the texture
	int IsCursorWithinStringBounds(cTextString* p_text);    // is the pointer over the text
	int IsCursorWithinOverlayBounds(cOverlay* p_sprite);

	int m_enabled;               // 0x00
	cOverlay* m_sprite;    // 0x04
	unsigned int m_buttons;      // 0x08
	unsigned int m_pressed;      // 0x0c newly pressed buttons
};

#endif // MOUSECURSOR_H
