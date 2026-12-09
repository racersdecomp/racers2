#ifndef FIREWORK_H
#define FIREWORK_H

#include "maths.h"
#include "visualise.h"
#include "objectlist.h"
#include "particlepool.h"
#include "soundmanager.h"
#include "stubs.h"
#include "effectsmanager.h"
#include "gmglobals.h"
#include "objectfactory.h"

// Unit 0x4742b0 - 0x475bb0: the firework effect ("cFireWork", also the name of the object factory
// that lets a world description spawn one). A registered effect of the particle pool (the
// five-slot interface: init, update, queue for drawing, draw, shut down) that fires a rocket
// from a position, explodes it into a ring of 256 particles, and plays five sounds ("Launch",
// "Squeal", "Explode1", "Explode2", "Crackle"). The effects manager (cEffectsManager::m_unk0x80)
// owns four of them in a cFireWorkSet (0x475a50).

// Layout of sUnk0x67a318Tex without the sVec2 members: the original's cFireWork constructor only
// clears the texture id (no sVec2 constructor calls).
struct sFireWorkTex {
	sFireWorkTex() : m_unk0x00(0) {}

	int m_unk0x00;
	float m_unk0x04[4];
};

// A particle of the firework as the node pool's 0x68-byte node is used here. The names are
// guesses from behaviour (the dust puffs use the same node differently).
// SIZE 0x68
struct sFireWorkNode {
	Vector m_vel;                // 0x00
	unsigned int m_unk0x0c;     // 0x0c
	Vector m_pos;                // 0x10
	unsigned char m_blue;       // 0x1c
	unsigned char m_green;      // 0x1d
	unsigned char m_red;        // 0x1e
	unsigned char m_alpha;      // 0x1f
	sUnk0x67a318Tex m_tex;      // 0x20
	float m_unk0x34;            // 0x34
	float m_width;              // 0x38
	float m_height;             // 0x3c
	int m_unk0x40;              // 0x40
	int m_unk0x44;              // 0x44
	int m_unk0x48;              // 0x48 sprite mode (4)
	float m_delay;              // 0x4c
	int m_state;                // 0x50 0 unused, 1 fading in, 2 fading out, 3 dying
	float m_size;               // 0x54
	int m_flag;                 // 0x58 1 for the explosion ring, 0 for the rocket trail
	int m_unk0x5c;              // 0x5c
	char m_unk0x60[8];          // 0x60

	// Sizes read by value: the renderer's particle setup receives them through the FPU.
	float FUN_inline_GetXSize() const { return m_width; }
	float FUN_inline_GetMaxSize() const { return m_unk0x34; }
};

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
	void GetParticles(Vector* p_pos);  // launch from a position

	Vector m_pos;                       // 0x04 launch position
	Vector m_rocketPos;                 // 0x10
	Vector m_rocketVel;                 // 0x1c
	sColour m_colour;                  // 0x28
	int m_stage;                       // 0x2c explosion stage (0, 1 or 2)
	int m_crackle;                     // 0x30 the explosion crackles
	float m_unk0x34;                   // 0x34
	int m_next;                        // 0x38 next spark particle
	cSoundVoice* m_voices[5];          // 0x3c launch, squeal, explode1, explode2, crackle
	sFireWorkNode* m_particles[256];   // 0x50
	sFireWorkTex m_tex;                // 0x450
	int m_texture;                     // 0x464
	int m_state;                       // 0x468 0 idle, 1 waiting, 2 and 3 rising, 4 exploding, 5 settling
	float m_delay;                     // 0x46c
};

// SIZE 0x14
class cFireWorkManager {
public:
	cFireWorkManager();
	~cFireWorkManager();     // 0x475a90
	void FUN_00475ab0(); // init
	void FUN_00475ad0(); // shut down
	int FUN_00475af0();  // update
	void FUN_00475b20(); // draw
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
	cObject* MakeGameObj(int p_unused, sObjectDesc* p_desc)
	{
		char* desc = (char*) p_desc;
		g_unk0x55449c->m_unk0x80->MakeFireWork((Vector*) (desc + 0x34), *(float*) (desc + 0x40));
		return (cObject*) 1;
	}
};

#endif // FIREWORK_H
