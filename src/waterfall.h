#ifndef WATERFALL_H
#define WATERFALL_H

#include "objectlist.h"
#include "particlepool.h"
#include "rgba.h"

class cMobilePhysics;

// Unit 0x4ce3a0 - 0x4d0b40: two effect objects, cWaterFall and cSteamPoint (factory strings
// "cWaterFall" at 0x54aaf8 and "cSteamPoint" at 0x54ab1c, particle allocation tag
// "Steam point particles"). Both draw sprites from the particle pool (gParticleManager). Member
// names are UNSURE-NAME from behaviour.

#include "objflags.h"
// sInitWaterFall::m_mode: the direction the texture scrolls (cWaterFall::UpdateModel). UNSURE-NAME
enum eWaterFallScroll {
	tWaterFallScrollU = 0,
	tWaterFallScrollV = 1,
	tWaterFallScrollReverseU = 2,
	tWaterFallScrollReverseV = 3
};

// SIZE 0x7c
struct sInitWaterFall : public sInitCObject {
	sInitWaterFall()
		: sInitCObject(cObjectControl(0, 0, 0, 0, 0, 0, 0, 0, 0, 0), &String24("NoName"), &String24(g_emptyName))
	{
	}

	String24 m_source;            // 0x34 name of the object whose model gives the path of the fall
	int m_mode;                  // 0x4c 0 - 3: direction in which the texture scrolls
	cRGBA m_color;                // 0x50 r, g, b, a (PS2 cRGBA)
	float m_intensity;           // 0x54 0 - 1
	float m_scroll[2];           // 0x58 texture scroll per update
	String24 m_second;            // 0x60 name of the water sheet the fall lands in
	float m_scale;               // 0x78
};

// A vertex of the path of the fall, with the direction it faces and the distance to the previous one.
// SIZE 0x1c
struct sWaterFallPoint {
	Vector m_pos;   // 0x00
	Vector m_dir;   // 0x0c
	float m_dist;  // 0x18
};

// SIZE 0x4dc
// VTABLE: LEGORACERS2 0x5368fc
class cWaterFall : public cObject {
public:
	// FUNCTION: LEGORACERS2 0x403910 FOLDED
	int ReInitialisable() { return 0; } // VTable0x14
	cWaterFall(sInitWaterFall* p_desc);

	void InitialiseObject();           // slot 4 (0x4ce500): create the textures, find the model, build the path
	int UpdateObject(float p_time);  // VTable0x18: slot 6 (0x4ce6c0): update
	void ShutDownObject();           // slot 7 (0x4ce5f0): release the particles and textures
	void Render();           // slot 12 (0x4cfc00): queue for drawing
	void RenderDirectly(void* p_a);      // VTable0x34: slot 13 (0x4cfcf0): draw the particles

	void FreeParticles();
	void FindWaterfallEdges(int p_unused);
	void UpdateModel();
	void GetEdgePosition(float p_distance, int& p_segment, float& p_fraction);
	void CreateWaterSplashes();
	void UpdateWaterSplashes();
	void CreateWaterDrops();
	void UpdateWaterDrops();

	sInitWaterFall m_desc;                // 0x058
	cObject* m_target;                    // 0x0d4 object found by m_desc.m_source
	cObject* m_target2;                   // 0x0d8 object found by m_desc.m_second
	cParticle* m_spray[0x20];      // 0x0dc
	cParticle* m_drops[0x20];      // 0x15c
	cParticle* m_splash[0x40];     // 0x1dc
	sWaterFallPoint m_points[16];         // 0x2dc
	int m_numPoints;                      // 0x49c
	int m_texDrop;                        // 0x4a0 water droplet texture
	int m_texSmoke;                       // 0x4a4 smoke texture
	float m_minY;                         // 0x4a8
	float m_length;                       // 0x4ac total length of the path
	float m_scrollU;                      // 0x4b0
	float m_scrollV;                      // 0x4b4
	float m_radius;                       // 0x4b8
	int m_numSpray;                       // 0x4bc
	int m_numDrops;                       // 0x4c0
	int m_numSplash;                      // 0x4c4
	cBGRA m_color;                   // 0x4c8
	Vector m_centre;                       // 0x4cc
	int m_isEditor;                      // 0x4d8 1 in the editor: the targets are re-fetched every update
};

// Description of a steam point, 0xa0 bytes (the object keeps a copy at +0x58).
// SIZE 0xa0
struct sInitSteamPoint : public sInitCObject {
	sInitSteamPoint()
		: sInitCObject(cObjectControl(0, 0, 0, 0, 0, 0, 0, 0, 0, 0), &String24("NoName"), &String24(g_emptyName))
	{
	}

	Vector m_pos;              // 0x34
	Quaternion m_rot;          // 0x40
	cRGBA m_color;             // 0x50 r, g, b, a (PS2 cRGBA)
	float m_lifetime;          // 0x54 seconds a particle lives; the fade ticks and scales are fractions of it
	float m_sizeGrowth;        // 0x58 size added per unit of particle age
	float m_baseSize;          // 0x5c size at age 0
	float m_emitRadius;        // 0x60 radius the particles are emitted in
	float m_height;            // 0x64 height of the cone
	float m_unk0x68;           // 0x68 particle count / 16
	float m_speed;             // 0x6c emission speed
	float m_spin;              // 0x70 spin per unit of age
	float m_opacity;           // 0x74 opacity of the colour
	String24 m_target;         // 0x78 name of the object the point is attached to
	Vector m_offset;           // 0x90 offset from that object
	int m_startAsleep;         // 0x9c nonzero = the point starts with render and update asleep. UNSURE-NAME
};

// SIZE 0x150
// VTABLE: LEGORACERS2 0x53696c
class cSteamPoint : public cObject {
public:
	// FUNCTION: LEGORACERS2 0x403910 FOLDED
	int ReInitialisable() { return 0; } // VTable0x14
	cSteamPoint(sInitSteamPoint* p_desc);

	void InitialiseObject();           // slot 4 (0x4d02e0)
	int UpdateObject(float p_time);  // VTable0x18: slot 6 (0x4d0480): update
	void ShutDownObject();           // slot 7 (0x4d0400)
	void Render();           // slot 12 (0x4d0890): queue for drawing
	void RenderDirectly(void* p_a);      // VTable0x34: slot 13 (0x4d0940): draw the particles

	void AttachToObject(cMobilePhysics* p_object, Vector& p_offset); // attach to the physics part of an object
	void UpdatePosAndOri();

	sInitSteamPoint m_desc;               // 0x058
	cParticle** m_particles;       // 0x0f8
	int m_numParticles;                   // 0x0fc
	int m_texture;                        // 0x100
	cBGRA m_color;                   // 0x104
	cBGRA m_color2;                  // 0x108
	Vector m_velocity;                     // 0x10c
	Vector m_velocity2;                    // 0x118
	Vector m_centre;                       // 0x124
	float m_radius;                       // 0x130
	float m_rate;                         // 0x134
	int m_fadeInEnd;                     // 0x138 age (x256) at which the fade-in ends
	int m_fadeOutStart;                  // 0x13c age at which the fade-out starts
	int m_fadeOutEnd;                    // 0x140 age at which the particle is freed
	int m_fadeInScale;                   // 0x144 opacity scale of the fade-in
	int m_fadeOutScale;                  // 0x148 opacity scale of the fade-out
	cAtomPhysics* m_attached;                 // 0x14c
};

class cObjectFactory;
extern cObjectFactory* pRegisterWaterFall;

#endif // WATERFALL_H
