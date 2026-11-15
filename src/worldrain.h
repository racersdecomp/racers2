#ifndef WORLDRAIN_H
#define WORLDRAIN_H

#include "effectsmanager.h"
#include "mobilebody.h"
#include "overlay.h"

// Unit 0x46b300 - 0x46d7d0: the rain weather effect. cWorldRain (0x532a6c, registered as
// "cWorldRain") is a game object that makes one cRain per active camera (up to four); each cRain
// draws its own view of the rain as lines (and small quads on higher detail levels) from a ring
// of drop positions around the camera, plus 32 screen-space splash sprite pairs and thunder
// (a screen flash sprite and three sounds). The class names are guesses from the strings.

class cCamera;
struct sModelMesh;

// Material description passed to the renderer's FUN_004be050 (7 ints, the first is 2).
// SIZE 0x1c
struct sRainMaterialDesc {
	int m_type;     // 0x00
	int m_unk[6];   // 0x04
};

// Renderer functions used by the rain that model.h does not declare.
class cRainRenderer {
public:
	int FUN_004be050(const sRainMaterialDesc* p_desc, int p_unused); // create a material
};

// One splash: two screen sprites that jump to a random place and fade out.
// SIZE 0x1c
struct sRainSplash {
	sRainSplash() : m_a(0), m_b(0) {}

	void FUN_0046b310(float p_aspect); // restart at a random position

	sOverlaySprite* m_a; // 0x00
	sOverlaySprite* m_b; // 0x04
	int m_age;           // 0x08
	int m_cur;           // 0x0c
	int m_target;        // 0x10
	int m_life;          // 0x14 remaining updates, also the sprite alpha
	int m_active;        // 0x18
};

// Description of a cWorldRain record: the common head followed by the number of drops.
// SIZE 0x38
struct sWorldRainDesc : public sObjectDescHeader {
	sWorldRainDesc() : sObjectDescHeader(0, sName24("NoName"), sName24(g_unk0x553888)) {}

	int m_numDrops; // 0x34
};

// VTABLE: LEGORACERS2 0x532a28 (0x532a3c is the base's)
// SIZE 0x40c
class cRain : public cUnk0x67a318Client {
public:
	cRain(sWorldRainDesc* p_desc, cObject* p_owner);
	~cRain() {}

	void VTable0x00();        // 0x46b4d0 init
	int VTable0x04();         // 0x46c360 update
	void VTable0x08();        // 0x46cad0 queue for drawing
	void VTable0x0c(int p_a); // 0x46cba0 draw
	void VTable0x10();        // 0x46d2d0 shut down

	void FUN_0046d3c0(); // scatter the drops around the camera

	cCamera* m_owner;          // 0x004 the camera this rain is drawn for
	int m_material;            // 0x008
	int m_texScale;            // 0x00c "rain scale.tga"
	int m_texDrop1;            // 0x010 "raindrop1.tga"
	int m_texDrop2;            // 0x014 "raindrop2.tga"
	sVec3 m_pos;               // 0x018 point in front of the camera
	sVec3 m_prevPos;           // 0x024 camera position at the last update
	sVec3 m_vel;               // 0x030 drop velocity per update
	sVec3 m_gust;              // 0x03c change of m_vel per update while a gust lasts
	int m_gustTimer;           // 0x048 -300 = idle, counts down from 400
	float m_speed;             // 0x04c camera speed
	sRainSplash m_splash[32];  // 0x050
	sVec3* m_drops;            // 0x3d0
	int m_numDrops;            // 0x3d4
	sOverlaySprite* m_flash;   // 0x3d8 full-screen lightning flash
	sModelMesh* m_lines;       // 0x3dc
	sModelMesh* m_quads;       // 0x3e0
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
class cWorldRain : public cObject {
public:
	cWorldRain(sObjectDesc* p_desc);

	void FUN_004a2f10();             // slot 4 (0x46d5d0): create the cRains
	int VTable0x18(float p_time);    // slot 6 (0x46d6f0): update them
	void FUN_004a2fe0();             // slot 7 (0x46d730): destroy them
	void FUN_004aa790();             // slot 12 (0x46ead0, shared with the snow): queue them for drawing

	cRain* m_rain[4];            // 0x58
	int m_count;                 // 0x68
	sWorldRainDesc m_desc;       // 0x6c
};

// VTABLE: LEGORACERS2 0x532abc
class cWorldRainFactory : public cObjectFactory {
public:
	cWorldRainFactory(const char* p_name) : cObjectFactory(p_name) {}

	cObject* FUN_004a3e60(int p_unused, sObjectDesc* p_desc);
};

#endif // WORLDRAIN_H
