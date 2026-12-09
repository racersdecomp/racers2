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

// The sprite / texture table at 0x554488 (the Game Manager's m_unk0x90, PS2 pOverlayTextureManager) is
// hudgraphics.h cOverlayTextureManager; its records are sHudSprite.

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
