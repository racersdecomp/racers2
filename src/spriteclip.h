#ifndef SPRITECLIP_H
#define SPRITECLIP_H

// A screen quad with its clip rectangle and texture rectangle, as cDisplay's sprite draw
// (0x4df260) copies it (0x54 bytes read; names are guesses).
struct sSpriteQuad {
	float m_x0;        // 0x00
	float m_y0;        // 0x04
	float m_x1;        // 0x08
	float m_y1;        // 0x0c
	float m_clipX0;    // 0x10
	float m_clipY0;    // 0x14
	float m_clipX1;    // 0x18
	float m_clipY1;    // 0x1c
	char m_unk0x20[0x10]; // 0x20
	float m_u0;        // 0x30
	float m_v0;        // 0x34
	float m_u1;        // 0x38
	float m_v1;        // 0x3c
	float m_unk0x40;   // 0x40 only an unrotated quad (0) is clipped
};

// cDisplay::FUN_004fb880 (display.h) clips the quad to its clip rectangle, moving the texture
// coordinates with it. Returns 0 when nothing is left (or the quad is rotated). A thiscall member:
// the caller 0x4df260 sets ecx to the display (the body never reads it).

#endif // SPRITECLIP_H
