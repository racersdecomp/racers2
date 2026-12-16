#ifndef WORLDRAIN_H
#define WORLDRAIN_H

class cSoundVoice;

#include "effectsmanager.h"
#include "objectfactory.h"

struct cOverlay;

// Unit 0x46b300 - 0x46d7d0: the rain weather effect. cWorldRainManager (0x532a6c, registered as
// "cWorldRain") is a game object that makes one cWorldRain per active camera (up to four); each cWorldRain
// draws its own view of the rain as lines (and small quads on higher detail levels) from a ring
// of drop positions around the camera, plus 32 screen-space splash sprite pairs and thunder
// (a screen flash sprite and three sounds). The class names are guesses from the strings.

class cCamera;
struct cRenderGroup;

// Material description passed to the renderer's LoadMaterial (7 ints, the first is 2): a view of sMaterialParams (model.h).
// SIZE 0x1c
struct sRainMaterialDesc {
	int m_type;     // 0x00
	int m_unk[6];   // 0x04
};

// One splash: two screen sprites that jump to a random place and fade out.
// SIZE 0x1c
struct sRainSplash {
	sRainSplash() : m_a(0), m_b(0) {}

	void FUN_0046b310(float p_aspect); // restart at a random position; absent from PS2 function list (PS2 Update expands it)

	cOverlay* m_a; // 0x00
	cOverlay* m_b; // 0x04
	int m_age;           // 0x08
	int m_cur;           // 0x0c
	int m_target;        // 0x10
	int m_life;          // 0x14 remaining updates, also the sprite alpha
	int m_active;        // 0x18
};

// Description of a cWorldRainManager record: the common head followed by the number of drops (PS2 sInitRain, the
// cWorldRain constructor parameter).
// SIZE 0x38
struct sInitRain : public sInitCObject {
	sInitRain() : sInitCObject(cObjectControl(0, 0, 0, 0, 0, 0, 0, 0, 0, 0), &String24("NoName"), &String24(g_emptyName)) {}

	int m_numDrops; // 0x34
};

// VTABLE: LEGORACERS2 0x532a28
// SIZE 0x40c
class cWorldRain : public cEffectRenderer {
public:
	cWorldRain(sInitRain* p_desc, cCamera* p_owner); // PS2 cWorldRain::cWorldRain(sInitRain*,cCamera*)
	~cWorldRain() {}

	void Initialise();        // 0x46b4d0 init
	int Update();         // VTable0x04: 0x46c360 update
	void Render();        // VTable0x08: 0x46cad0 queue for drawing
	void RenderDirectly(void* p_a); // 0x46cba0 draw
	void Shutdown();        // 0x46d2d0 shut down

	void SetupRainDrops(); // scatter the drops around the camera

	cCamera* m_owner;          // 0x004 the camera this rain is drawn for
	int m_material;            // 0x008
	int m_texScale;            // 0x00c "rain scale.tga"
	int m_texDrop1;            // 0x010 "raindrop1.tga"
	int m_texDrop2;            // 0x014 "raindrop2.tga"
	Vector m_pos;               // 0x018 point in front of the camera
	Vector m_prevPos;           // 0x024 camera position at the last update
	Vector m_vel;               // 0x030 drop velocity per update
	Vector m_gust;              // 0x03c change of m_vel per update while a gust lasts
	int m_gustTimer;           // 0x048 -300 = idle, counts down from 400
	float m_speed;             // 0x04c camera speed
	sRainSplash m_splash[32];  // 0x050
	Vector* m_drops;            // 0x3d0
	int m_numDrops;            // 0x3d4
	cOverlay* m_flash;   // 0x3d8 full-screen lightning flash
	cRenderGroup* m_lines;       // 0x3dc
	cRenderGroup* m_quads;       // 0x3e0
	int m_thunderTimer;        // 0x3e4 counts down; thunder sounds play at 0 and -120
	int m_flashing;            // 0x3e8 index of the thunder sound, 1 = flash visible
	cSoundVoice* m_sounds[3];  // 0x3ec
	int m_outside;             // 0x3f8 not in a covered area
	int m_detail;              // 0x3fc high detail: draws the quads too
	int m_lineMode;            // 0x400
	float m_intensity;         // 0x404 0 - 1
	float m_aspect;            // 0x408 camera aspect ratio times 1.3
};

// VTABLE: LEGORACERS2 0x532a6c
// SIZE 0xa4
class cWorldRainManager : public cObject {
public:
	// FUNCTION: LEGORACERS2 0x403910 FOLDED
	int ReInitialisable() { return 0; } // VTable0x14
	cWorldRainManager(sObjectDesc* p_desc); // absent from PS2 function list (expanded in cRegisterWorldRain::MakeGameObj, 476 B)

	void InitialiseObject();             // slot 4 (0x46d5d0): create the cRains
	int UpdateObject(float p_time);    // VTable0x18: slot 6 (0x46d6f0): update them
	void ShutDownObject();             // slot 7 (0x46d730): destroy them
	void Render();             // slot 12 (0x46ead0, shared with the snow): queue them for drawing

	cWorldRain* m_rain[4];            // 0x58
	int m_count;                 // 0x68
	sInitRain m_desc;       // 0x6c
};

// VTABLE: LEGORACERS2 0x532abc
class cRegisterWorldRain : public cObjectFactory {
public:
	cRegisterWorldRain(const char* p_name) : cObjectFactory(p_name) {}

	// FUNCTION: LEGORACERS2 0x46d7a0
	cObject* MakeGameObj(int p_unused, void* p_desc) { return new cWorldRainManager((sObjectDesc*) p_desc); }
};

extern cObjectFactory* g_unk0x546fc4;

#endif // WORLDRAIN_H
