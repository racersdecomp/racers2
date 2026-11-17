#ifndef SPRITEDESCV_H
#define SPRITEDESCV_H

#include "profile.h" // cUnk0x40b840, sVec2

// Sprite description as most menu code builds it (layout of sOverlaySpriteDesc): position, size,
// tile and uv corners are single vectors, the texture handle is built by the out-of-line
// constructor 0x40b840, the integer zeros come first in the constructor (see notes/workers/L3h.md).
// SIZE 0x54
struct sSpriteDescV {
	sSpriteDescV() : m_color(0xffffffff)
	{
		m_unk0x40 = 0.0f;
		m_unk0x44 = 0;
		m_mode = 0;
		m_viewport = 0;
		m_layer = 0;
		m_pos = m_size = sVec2(0.0f, 0.0f);
		m_clip[0] = sVec2(0.0f, 0.0f);
		m_clip[1] = sVec2(1.0f, 1.0f);
	}

	sVec2 m_pos;            // 0x00
	sVec2 m_size;           // 0x08
	sVec2 m_clip[2];        // 0x10
	sVec2 m_tile;           // 0x20
	unsigned int m_color;   // 0x28
	cUnk0x40b840 m_texture; // 0x2c
	sVec2 m_uv0;            // 0x30
	sVec2 m_uv1;            // 0x38
	float m_unk0x40;        // 0x40 rotation (sOverlaySpriteDesc; typeaudit DUP)
	int m_unk0x44;          // 0x44
	int m_mode;             // 0x48
	int m_viewport;         // 0x4c
	int m_layer;            // 0x50
};

// The same description where the original constructs the clip pair through the vector-constructor
// iterator (0x401020): the pair sits inside its own struct, as in worldrain.cpp's sRainSpriteDesc.
// match-only: stand-in for the extra inline level the original has (notes/workers/L3h.md).
struct sSpriteClipPair {
	sVec2 m_v[2];
};

// SIZE 0x54
struct sSpriteDescN {
	sSpriteDescN() : m_color(0xffffffff)
	{
		m_unk0x40 = 0.0f;
		m_unk0x44 = 0;
		m_mode = 0;
		m_viewport = 0;
		m_layer = 0;
		m_pos = m_size = sVec2(0.0f, 0.0f);
		m_clip.m_v[0] = sVec2(0.0f, 0.0f);
		m_clip.m_v[1] = sVec2(1.0f, 1.0f);
	}

	sVec2 m_pos;            // 0x00
	sVec2 m_size;           // 0x08
	sSpriteClipPair m_clip; // 0x10
	sVec2 m_tile;           // 0x20
	unsigned int m_color;   // 0x28
	cUnk0x40b840 m_texture; // 0x2c
	sVec2 m_uv0;            // 0x30
	sVec2 m_uv1;            // 0x38
	float m_unk0x40;        // 0x40: rotation (float: the original zeroes it with an immediate store)
	int m_unk0x44;          // 0x44
	int m_mode;             // 0x48
	int m_viewport;         // 0x4c
	int m_layer;            // 0x50
};

#endif
