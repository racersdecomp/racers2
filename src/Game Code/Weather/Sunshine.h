#ifndef SUNFLARE_H
#define SUNFLARE_H

#include "Engine/Render/BGRA.h"
#include "Engine/Core/Vec2.h"
#include "Engine/Objects/Object Control.h"
#include "Engine/Core/ClassRegister.h"

struct cOverlay;

// The sun's description: the orientation follows the common head, where sObjectDesc has its placement. UNSURE-NAME
struct sInitSunFlare : public sInitCObject {
	Quaternion m_Rot; // 0x34
};

// Unit 0x46ebb0 - 0x46f720: cSunFlare, a game object that draws a lens flare (a string of 21 sprites
// along the line from the sun's screen position through the screen centre, plus a screen glow)
// when the sun direction (the object's quaternion rotating (0, 0, 8192)) is visible.
// Textures: game data\common\effects\common\textures\flares\{big_flare,sml_flare,sml_flare2,sml_flare3}.tga

// A 4-byte colour as the init function builds it: the static flare colour table (dword constants, the
// unused entries zeroed byte by byte) and the zero colour of the sprite descriptions.
// (sSunFlareInitColor was a cBGRA twin with a dtor; the original's table has no init or atexit function,
// so it is plain cBGRA.)

// SIZE 0x1dc
// VTABLE: LEGORACERS2 0x532b60
class cSunFlare : public cObject {
public:
	// FUNCTION: LEGORACERS2 0x403910 FOLDED
	int ReInitialisable() { return 0; } // VTable0x14
	cSunFlare(sInitSunFlare* p_desc); // 0x46ebc0

	void InitialiseObject();           // 0x46ec10 init: textures, 22 sprites
	int UpdateObject(float p_time);  // VTable0x18: 0x46f0a0 update: fade the flare in and out
	void ShutDownObject();           // 0x46f670 shut down
	void Render();           // 0x46f130 draw

	Quaternion m_Rot;                   // 0x58 orientation of the sun
	float m_maxFade;               // 0x68
	float m_Fade;                  // 0x6c
	int m_Texture[4];              // 0x70
	cOverlay* m_Sprite[22];  // 0x80 21 flares and the glow
	sPoint m_Size[21];              // 0xd8
	cBGRA m_Color[21];             // 0x180
	int m_Visible;                 // 0x1d4 the sun is not hidden
	int m_Time;                    // 0x1d8
};

// VTABLE: LEGORACERS2 0x532bb0
class cRegisterSunFlare : public cObjectFactory {
public:
	cRegisterSunFlare(const char* p_name) : cObjectFactory(p_name) {}

	// FUNCTION: LEGORACERS2 0x46f6f0
	cObject* MakeGameObj(int p_unused, void* p_desc) { return new cSunFlare((sInitSunFlare*) p_desc); }
};

extern cObjectFactory* pRegisterSunFlare;

extern cRegisterSunFlare gRegisterSunFlare;

#endif // SUNFLARE_H
