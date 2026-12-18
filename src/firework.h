#ifndef FIREWORK_H
#define FIREWORK_H

#include "effectsmanager.h"

#include "maths.h"
#include "particlepool.h"
#include "gamemanager.h"
#include "objectfactory.h"
#include "objectlist.h" // sObjectDesc

class cObject;
class cSoundVoice;

// Unit 0x4742b0 - 0x475bb0: the firework effect ("cFireWork", also the name of the object factory
// that lets a world description spawn one). A registered effect of the particle pool (the
// five-slot interface: init, update, queue for drawing, draw, shut down) that fires a rocket
// from a position, explodes it into a ring of 256 particles, and plays five sounds ("Launch",
// "Squeal", "Explode1", "Explode2", "Crackle"). The effects manager (cEffectsManager::m_unk0x80)
// owns four of them in a cFireWorkSet (0x475a50).

// UNSURE-NAME: states of a firework (m_state stays int: it is stepped with ++).
enum eFireworkState { tFireworkIdle = 0, tFireworkWaiting = 1, tFireworkRising = 2, tFireworkRising2 = 3, tFireworkExploding = 4, tFireworkSettling = 5 };

// UNSURE-NAME: the explosion a rocket ends in; m_stage (PS2 FireWorkType) cycles 0 -> 1 -> 2 -> 0 and stays int.
// Burst: Explode1, a ring of sparks. Fragments: Explode1 + Explode2 and hot fragments, no ring. Banger: Explode2,
// a ring of sparks that crackle (PS2 BangerFlag = m_crackle).
enum eFireWorkType { tFireWorkBurst = 0, tFireWorkFragments = 1, tFireWorkBanger = 2 };

// SIZE 0x470
// VTABLE: LEGORACERS2 0x532ee4
class cFireWork : public cEffectRenderer {
public:
	cFireWork();

	void Initialise();        // 0x474350 init
	int Update();         // VTable0x04: 0x474e70 update
	void Render();        // VTable0x08: 0x4758d0 queue for drawing
	void RenderDirectly(void* p_a); // 0x475900 draw
	void Shutdown();        // 0x474d20 shut down

	void SetNextTrailParticle(Vector p_pos);   // spawn a spark particle at the rocket's trail
	void GetParticles(const Vector& p_pos);  // launch from a position

	Vector m_pos;                       // 0x04 launch position
	Vector m_rocketPos;                 // 0x10
	Vector m_rocketVel;                 // 0x1c
	cBGRA m_colour;                    // 0x28
	int m_stage;                       // 0x2c PS2 FireWorkType: next explosion (eFireWorkType)
	int m_crackle;                     // 0x30 the explosion crackles
	float m_fireWorkSize;                   // 0x34
	int m_next;                        // 0x38 next spark particle
	cSoundVoice* m_pSFXLaunch;         // 0x3c (PS2 cSoundEffect*)
	cSoundVoice* m_pSFXSqueal;         // 0x40
	cSoundVoice* m_pSFXExplode1;       // 0x44
	cSoundVoice* m_pSFXExplode2;       // 0x48
	cSoundVoice* m_pSFXCrackle;        // 0x4c
	cParticle* m_particles[256];       // 0x50
	cTextureRect m_tex;                // 0x450
	int m_texture;                     // 0x464
	int m_state;                       // 0x468 0 idle, 1 waiting, 2 and 3 rising, 4 exploding, 5 settling
	float m_delay;                     // 0x46c
};

// SIZE 0x14
class cFireWorkManager {
public:
	cFireWorkManager();
	~cFireWorkManager();     // 0x475a90
	void Initialise(); // init
	void Shutdown(); // PS2 name
	int Update(); // PS2 name
	void Render(); // draw
	void MakeFireWork(Vector* p_pos, float p_delay); // launch the first idle firework
	void SwitchFireWorks(int p_enable);                 // start (or stop) all four

	cFireWork* m_FireWorkSubManagers[4]; // 0x00
	int m_enabled;             // 0x10
};

// The factory (a global at 0x572180, vtable 0x532ed4): its create slot launches a firework at the
// placement of the description instead of making an object.
// VTABLE: LEGORACERS2 0x532ed4
class cRegisterFireWork : public cObjectFactory {
public:
	cRegisterFireWork(const char* p_name) : cObjectFactory(p_name) {}

	// FUNCTION: LEGORACERS2 0x474300
	cObject* MakeGameObj(int p_unused, void* p_desc)
	{
		// PS2 reads the same two fields: the placement position and the float after it (the rotation's x) as the delay.
		sObjectDesc* desc = (sObjectDesc*) p_desc;
		gTheGameManager.m_pEffectsManager->m_pFireWorks->MakeFireWork(&desc->m_placement.m_pos, desc->m_placement.m_rot.V.m_x);
		return (cObject*) 1;
	}
};

extern cObjectFactory* pRegisterFireWork;

#endif // FIREWORK_H
