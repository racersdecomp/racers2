#ifndef SUNFLARE_H
#define SUNFLARE_H

#include "objectlist.h"
#include "overlay.h"
#include "objectfactory.h"

// Unit 0x46ebb0 - 0x46f720: cSunFlare, a game object that draws a lens flare (a string of 21 sprites
// along the line from the sun's screen position through the screen centre, plus a screen glow)
// when the sun direction (the object's quaternion rotating (0, 0, 8192)) is visible.
// Textures: game data\common\effects\common\textures\flares\{big_flare,sml_flare,sml_flare2,sml_flare3}.tga

// A 4-byte colour as the init function builds it: the static flare colour table (dword constants, the
// unused entries zeroed byte by byte) and the zero colour of the sprite descriptions.
struct sSunFlareInitColor {
	sSunFlareInitColor(unsigned int p_c) { *(unsigned int*) this = p_c; }
	sSunFlareInitColor(unsigned char p_b, unsigned char p_g, unsigned char p_r, unsigned char p_a)
		: m_b(p_b), m_g(p_g), m_r(p_r), m_a(p_a)
	{
	}
	~sSunFlareInitColor() {}

	unsigned char m_b; // 0x00
	unsigned char m_g; // 0x01
	unsigned char m_r; // 0x02
	unsigned char m_a; // 0x03
};

// SIZE 0x1dc
// VTABLE: LEGORACERS2 0x532b60
class cSunFlare : public cObject {
public:
	// FUNCTION: LEGORACERS2 0x403910 FOLDED
	int VTable0x14() { return 0; }
	cSunFlare(sObjectDesc* p_desc); // 0x46ebc0

	void InitialiseObject();           // 0x46ec10 init: textures, 22 sprites
	int UpdateObject(float p_time);  // VTable0x18: 0x46f0a0 update: fade the flare in and out
	void ShutDownObject();           // 0x46f670 shut down
	void Render();           // 0x46f130 draw

	Quaternion m_rot;                   // 0x58 orientation of the sun
	float m_maxFade;               // 0x68
	float m_fade;                  // 0x6c
	int m_texture[4];              // 0x70
	cOverlay* m_sprite[22];  // 0x80 21 flares and the glow
	float m_size[21][2];           // 0xd8
	unsigned int m_color[21];      // 0x180
	int m_visible;                 // 0x1d4 the sun is not hidden
	int m_time;                    // 0x1d8
};

// VTABLE: LEGORACERS2 0x532bb0
class cRegisterSunFlare : public cObjectFactory {
public:
	cRegisterSunFlare(const char* p_name) : cObjectFactory(p_name) {}

	// FUNCTION: LEGORACERS2 0x46f6f0
	cObject* MakeGameObj(int p_unused, sObjectDesc* p_desc) { return new cSunFlare(p_desc); }
};

#endif // SUNFLARE_H
