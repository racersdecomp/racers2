#ifndef SUNFLARE_H
#define SUNFLARE_H

#include "objectlist.h"
#include "overlay.h"

// Unit 0x46ebb0 - 0x46f720: cSunFlare, a game object that draws a lens flare (a string of 21 sprites
// along the line from the sun's screen position through the screen centre, plus a screen glow)
// when the sun direction (the object's quaternion rotating (0, 0, 8192)) is visible.
// Textures: game data\common\effects\common\textures\flares\{big_flare,sml_flare,sml_flare2,sml_flare3}.tga

// SIZE 0x1dc
// VTABLE: LEGORACERS2 0x532b60
class cSunFlare : public cObject {
public:
	// FUNCTION: LEGORACERS2 0x403910 FOLDED
	int VTable0x14() { return 0; }
	cSunFlare(sObjectDesc* p_desc); // 0x46ebc0

	void FUN_004a2f10();           // 0x46ec10 init: textures, 22 sprites
	int VTable0x18(float p_time);  // 0x46f0a0 update: fade the flare in and out
	void FUN_004a2fe0();           // 0x46f670 shut down
	void FUN_004aa790();           // 0x46f130 draw

	sQuat m_rot;                   // 0x58 orientation of the sun
	float m_maxFade;               // 0x68
	float m_fade;                  // 0x6c
	int m_texture[4];              // 0x70
	sOverlaySprite* m_sprite[22];  // 0x80 21 flares and the glow
	float m_size[21][2];           // 0xd8
	unsigned int m_color[21];      // 0x180
	int m_visible;                 // 0x1d4 the sun is not hidden
	int m_time;                    // 0x1d8
};

// VTABLE: LEGORACERS2 0x532bb0
class cSunFlareFactory : public cObjectFactory {
public:
	cSunFlareFactory(const char* p_name) : cObjectFactory(p_name) {}

	cObject* FUN_004a3e60(int p_unused, sObjectDesc* p_desc);
};

#endif // SUNFLARE_H
