#ifndef FADE_H
#define FADE_H

#include "profile.h" // sUnk0x4b33b0Desc, cRGBA (placeholder overlay descriptions)

// Sprite description as this unit builds it (cf. sUnk0x4b33b0Desc in profile.h): plain colour and
// texture fields and only the uv pair is constructed (vector constructor).
// SIZE 0x08 (two floats; the pairs of sFadeSpriteDesc sit 8 apart: 0x00 0x08 0x10 0x18 0x20)
struct sFadePair {
	void operator=(const sVec2& p_v)
	{
		m_x = p_v.m_x;
		m_y = p_v.m_y;
	}

	float m_x;
	float m_y;
};

struct sFadeUv {
	sVec2 m_v[2];
};

struct sFadeSpriteDesc {
	sFadeSpriteDesc() : m_color(0xffffffff), m_texture(0)
	{
		m_clip0 = *(sFadePair*) &sVec2(0.0f, 0.0f);
		m_clip1 = *(sFadePair*) &sVec2(1.0f, 1.0f);
		m_unk0x40 = 0;
		m_unk0x44 = 0;
		m_unk0x48 = 0;
		m_unk0x4c = 0;
		m_unk0x50 = 0;
	}

	sFadePair m_rect0;    // 0x00
	sFadePair m_rect1;    // 0x08
	sFadePair m_clip0;    // 0x10
	sFadePair m_clip1;    // 0x18
	sFadePair m_tile;     // 0x20
	unsigned int m_color;  // 0x28
	int m_texture;         // 0x2c
	sFadeUv m_uv[1];        // 0x30
	float m_unk0x40;       // 0x40 rotation (sOverlaySpriteDesc)
	int m_unk0x44;         // 0x44
	int m_unk0x48;         // 0x48
	int m_unk0x4c;         // 0x4c
	int m_unk0x50;         // 0x50
};

// Full-screen fade (0x478bc0 - 0x478f10, follows cLaserEffect): one black overlay sprite whose alpha is
// ramped over a duration. The class name is a guess; there is no constructor in this unit.
// SIZE 0x18 or more
class cEffectScreenFades {
public:
	// Constructed inline by cSecondaryEffectsManager (its m_unk0x58).
	cEffectScreenFades() : m_mode(0), m_sprite(0), m_speed(1.0f) {}
	~cEffectScreenFades() {}

	void Initialise();                        // m_mode = 0 (PS2 name; FOLDED 0x40b340)
	void FUN_00478be0();                           // shut down
	void GetOverlay();                           // create the sprite if there is none
	void ReturnOverlay();                           // free the sprite
	void Update(float p_dt);                 // advance the fade
	void ScreenFade(int p_mode, float p_time);   // 0 off, 1 black, 2 fade in, 3 fade out

	int m_mode;            // 0x00 0 idle, 2 fading in, 3 fading out
	cOverlay* m_sprite; // 0x04
	float m_elapsed;       // 0x08
	float m_duration;      // 0x0c
	float m_rate;          // 0x10 1 / m_duration
	float m_speed;         // 0x14 time scale
};

#endif // FADE_H
