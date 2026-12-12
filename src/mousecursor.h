#ifndef MOUSECURSOR_H
#define MOUSECURSOR_H

#include "inputstate.h"
#include "overlay.h"
#include "hudgraphics.h" // cOverlayTextureManager

// Formerly a separate plain struct (sVec2's default constructor was out of line); the original's
// default constructor is inline and empty, so these are plain sVec2.
typedef sVec2 sPoint2;

// The sprite / texture table at 0x554488 (the Game Manager's m_unk0x90, PS2 pOverlayTextureManager) is
// hudgraphics.h cOverlayTextureManager; its records are cTextureRect.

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
	void Update(const sRawInput& p_input);
	void SetCursorPosition(const sVec2& p_pos);
	void GetCursorPosition(sVec2& p_pos) const;           // position of the hot spot
	void SetCursorActive(int p_pressed);          // select the texture
	int IsCursorWithinStringBounds(const cTextString* p_text) const;    // is the pointer over the text
	int IsCursorWithinOverlayBounds(const cOverlay* p_sprite) const;

	int m_enabled;               // 0x00
	cOverlay* m_sprite;    // 0x04
	unsigned int m_buttons;      // 0x08
	unsigned int m_pressed;      // 0x0c newly pressed buttons
};

#endif // MOUSECURSOR_H
