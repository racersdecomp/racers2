#ifndef SHOOTINGSTARS_H
#define SHOOTINGSTARS_H

#include "model.h"
#include "bgra.h"
#include "objectlist.h"
#include "objectfactory.h"

// Unit 0x479050 - 0x479ba0: cShootingStars, a game object that draws streaks across the sky as a
// mesh of quads (four vertices per star, rebuilt every update).

// Description of the object: the sInitCObject head, the number of stars and the spawn rate. UNSURE-NAME: PS2 names no
// cShootingStars ctor or desc type; sInit<Class> deriving sInitCObject is the PS2 pattern. Was sShootingStarsDesc with
// the head as member m_head (op168).
// SIZE 0x3c
struct sInitShootingStars : public sInitCObject {
	sInitShootingStars()
		: sInitCObject(cObjectControl(0, 0, 0, 0, 0, 0, 0, 0, 0, 0), &String24("NoName"), &String24(g_emptyName))
	{
	}

	int m_count;              // 0x34 number of stars
	float m_rate;             // 0x38 spawn rate
};

// One star.
// SIZE 0x20
struct sShootingStar {
	sShootingStar() { m_time = -1.0f; }

	Vector m_pos;   // 0x00 start of the streak (fixed)
	float m_speed; // 0x0c
	Vector m_end;   // 0x10 end of the streak, moving
	float m_time;  // 0x1c negative when the slot is free
};

// SIZE 0xb4
// VTABLE: LEGORACERS2 0x533080
class cShootingStars : public cObject {
public:
	// FUNCTION: LEGORACERS2 0x403910 FOLDED
	int ReInitialisable() { return 0; } // VTable0x14
	cShootingStars(sInitShootingStars* p_desc); // 0x479060

	void InitialiseObject();           // 0x479100 init: material, mesh with count * 4 vertices
	int UpdateObject(float p_time);  // VTable0x18: 0x479540 update: move the stars, rebuild the vertices, spawn
	void ShutDownObject();           // 0x4794d0 shut down
	void Render();           // 0x479a90 queue for drawing
	void RenderDirectly(void* p_unused); // VTable0x34: 0x479ac0 draw

	sInitShootingStars m_params;   // 0x58
	cRenderGroup* m_mesh;            // 0x94
	sShootingStar* m_stars;        // 0x98
	Vector m_dir;                   // 0x9c direction the streaks move in
	int m_material;                // 0xa8
	cBGRA m_color;                 // 0xac UNSURE-NAME type: vertex colour (SetColour)
	float m_threshold;             // 0xb0 a spawn needs a random value above this
};

// VTABLE: LEGORACERS2 0x5330e4
class cRegisterShootingStars : public cObjectFactory {
public:
	cRegisterShootingStars(const char* p_name) : cObjectFactory(p_name) {}

	// FUNCTION: LEGORACERS2 0x479b70
	cObject* MakeGameObj(int p_unused, void* p_desc) { return new cShootingStars((sInitShootingStars*) p_desc); }
};

extern cObjectFactory* pRegisterShootingStars;

extern cRegisterShootingStars g_shootingStarsFactory;

#endif // SHOOTINGSTARS_H
