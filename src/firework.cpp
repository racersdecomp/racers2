// This unit's pi (maths.h's g_pi is made an alias of it: one copy in .rdata, rule D3).
// GLOBAL: LEGORACERS2 0x532ec8
static const float c_pi = 3.1415927f;
#define LR2_UNIT_PI c_pi

#include "firework.h"

#include "dustpuffs.h"
#include "effectsmanager.h"
#include "flare.h"
#include "maths.h"
#include "random.h"
#include "sounddesc.h"

#include <math.h>

// match-only: one class-static data member DECLARATION ahead of the functions = +1 on the unit-wide
// $S/$E counter (rule D35), which gives the init guards the original numbers and so the original .bss
// order of this unit (tools/staticorder.py solve). Missing habit: the original headers declare class
// statics (cMobilePhysics::DeltaTime and friends) that ours model as plain globals. No storage, no code.
struct sFireWorkGuardCount {
	static int s_counter;
};


// Compiler-generated: the maths.h 2 pi initialiser (0x4742b0/0x4742c0, g_twoPi at 0x5723d0), the
// initialiser of the factory below (0x4742d0/0x4742e0) and the atexit destructors of the
// function-local statics of cFireWork::Initialise (0x474c80 - 0x474d10, empty). The statics carry the
// original names (SFXFile1-5, SFXLaunch..): their .bss order is a hash walk over the names (rule D17).

// The unit's own constants (right after pi and the two vtables).
// GLOBAL: LEGORACERS2 0x532ef8
const float g_fwDrag = 0.975f;

// GLOBAL: LEGORACERS2 0x532efc
extern const float g_fwGravity = 0.025f;

// GLOBAL: LEGORACERS2 0x532f00
const float g_fwRise = 0.045f;

// GLOBAL: LEGORACERS2 0x532f04
const float g_fwMaxRise = 1.545f;

// match-only name (original unknown): its bare name enters the .bss hash walk and puts it between
// SFXLaunch and SFXSqueal, as in the original (rules D10/D17; tools/staticorder.py names; b213).
// GLOBAL: LEGORACERS2 0x572180
cRegisterFireWork fireWorkFactory = cRegisterFireWork("cFireWork");

// GLOBAL: LEGORACERS2 0x5475d0
cObjectFactory* g_unk0x5475d0 = &fireWorkFactory;

// FUNCTION: LEGORACERS2 0x474300
cObject* cRegisterFireWork::MakeGameObj(int p_unused, sObjectDesc* p_desc)
{
	char* desc = (char*) p_desc;
	g_unk0x55449c->m_unk0x80->FUN_00475b40((sVec3*) (desc + 0x34), *(float*) (desc + 0x40));
	return (cObject*) 1;
}

// FUNCTION: LEGORACERS2 0x474330
cFireWork::cFireWork()
{
}

// FUNCTION: LEGORACERS2 0x474350
void cFireWork::Initialise()
{
	cPS2SoundInterface* sm = FUN_004af2f0(1);
	String24 launchName("Launch");
	String24 squealName("Squeal");
	String24 explode1Name("Explode1");
	String24 explode2Name("Explode2");
	String24 crackleName("Crackle");
	static sFileName SFXFile1("Game Data\\sounds\\Firework\\launch01.vag");
	static sFileName SFXFile2("Game Data\\sounds\\Firework\\squeal01.vag");
	static sFileName SFXFile3("Game Data\\sounds\\Firework\\bang04.vag");
	static sFileName SFXFile4("Game Data\\sounds\\Firework\\bang03.vag");
	static sFileName SFXFile5("Game Data\\sounds\\Firework\\bang02.vag");
	static sInitSoundEffect SFXLaunch(String24("NON C OBJECT"), launchName, SFXFile1);
	static sInitSoundEffect SFXSqueal(String24("NON C OBJECT"), squealName, SFXFile2);
	static sInitSoundEffect SFXExplode1(String24("NON C OBJECT"), explode1Name, SFXFile3);
	static sInitSoundEffect SFXExplode2(String24("NON C OBJECT"), explode2Name, SFXFile4);
	static sInitSoundEffect SFXCrackle(String24("NON C OBJECT"), crackleName, SFXFile5);

	sm->VTable0x34((sSoundDesc*) &SFXLaunch, (cObject*) this, 0);
	sm->VTable0x34((sSoundDesc*) &SFXSqueal, (cObject*) this, 0);
	sm->VTable0x34((sSoundDesc*) &SFXExplode1, (cObject*) this, 0);
	sm->VTable0x34((sSoundDesc*) &SFXExplode2, (cObject*) this, 0);
	sm->VTable0x34((sSoundDesc*) &SFXCrackle, (cObject*) this, 0);

	m_voices[0] = sm->VTable0x44((cObject*) this, &launchName);
	m_voices[0]->VTable0x18(1.0f, 1.0f);
	m_voices[0]->VTable0x1c(1.0f);
	m_voices[0]->VTable0x08(0x80);
	m_voices[0]->VTable0x28(1.0f, 0.0f, 0.0f);

	m_voices[1] = sm->VTable0x44((cObject*) this, &squealName);
	m_voices[1]->VTable0x18(1.0f, 1.0f);
	m_voices[1]->VTable0x1c(1.0f);
	m_voices[1]->VTable0x08(0x80);
	m_voices[1]->VTable0x28(1.0f, 0.0f, 0.0f);

	m_voices[2] = sm->VTable0x44((cObject*) this, &explode1Name);
	m_voices[2]->VTable0x18(1.0f, 1.0f);
	m_voices[2]->VTable0x1c(1.0f);
	m_voices[2]->VTable0x08(0x80);
	m_voices[2]->VTable0x28(1.0f, 0.0f, 0.0f);

	m_voices[3] = sm->VTable0x44((cObject*) this, &explode2Name);
	m_voices[3]->VTable0x18(1.0f, 1.0f);
	m_voices[3]->VTable0x1c(1.0f);
	m_voices[3]->VTable0x08(0x80);
	m_voices[3]->VTable0x28(1.0f, 0.0f, 0.0f);

	m_voices[4] = sm->VTable0x44((cObject*) this, &crackleName);
	m_voices[4]->VTable0x18(1.0f, 1.0f);
	m_voices[4]->VTable0x1c(1.0f);
	m_voices[4]->VTable0x08(0x80);
	m_voices[4]->VTable0x28(1.0f, 0.0f, 0.0f);

	m_texture = g_renderer->LoadTexture("game data\\common\\textures\\Firework_ember.tga", 0, -1, 1, 1);
	sUnk0x67a318Tex tex(m_texture, sVec2(0.0f, 1.0f), sVec2(1.0f, 0.0f));
	*(sUnk0x67a318Tex*) &m_tex = tex;
	sVec3 zero;
	zero.m_x = 0.0f;
	zero.m_y = 0.0f;
	zero.m_z = 0.0f;
	m_pos = zero;
	for (int i = 0; i < 256; i++) {
		m_particles[i] = 0;
	}

	m_state = 0;
}

// FUNCTION: LEGORACERS2 0x474d20
void cFireWork::VTable0x10()
{
	sFireWorkNode** slot = m_particles;
	cPS2SoundInterface* sm = FUN_004af2f0(1);
	sm->VTable0x3c(m_voices[4]);
	sm->VTable0x3c(m_voices[3]);
	sm->VTable0x3c(m_voices[2]);
	sm->VTable0x3c(m_voices[1]);
	sm->VTable0x3c(m_voices[0]);
	for (int i = 0x100; i != 0; i--) {
		g_unk0x67a318.FreeParticle((sUnk0x67a318Node*) *slot);
		*slot = 0;
		slot++;
	}

	FUN_inline_EffectView()->UnloadTexture(m_texture, 1);
}

// Spawns one spark of the rocket's trail from the ring of 256 particles.
// FUNCTION: LEGORACERS2 0x474db0
void cFireWork::SetNextTrailParticle(sVec3 p_pos)
{
	sFireWorkNode* node = m_particles[m_next];
	m_next++;
	cRandomInt* rnd = &GetRandomWrapper()->m_int1;
	rnd->m_seed = rnd->m_seed * rnd->m_mul + rnd->m_add;
	unsigned int green = rnd->m_seed & 0x7f;
	if (m_next >= 0x100) {
		m_next = 0;
	}

	unsigned char bytes[4];
	bytes[0] = 0x34;
	bytes[1] = (unsigned char) green;
	bytes[2] = 0xfc;
	bytes[3] = 0xff;
	if (node) {
		*(unsigned int*) &node->m_blue = *(unsigned int*) bytes;
		node->m_delay = g_unk0x5790d4;
		node->m_flag = 0;
		node->m_pos = p_pos;
		node->m_state = 1;
		node->m_size = 0.15f;
		node->m_vel = FUN_inline_Vec3(0.0f, 0.0f, 0.0f);
	}
}

// Length from three components passed by value (the original keeps them on the FPU).
inline float FUN_inline_FireWorkLength(float p_x, double p_y, double p_z)
{
	return (float) sqrt((p_x * p_x + p_y * p_y) + p_z * p_z);
}

// Sprite size of a particle (the original reloads the source float for each store: fld / fstp twice).
static inline void FUN_inline_FwSize(sFireWorkNode* p_node, float p_w, float p_h)
{
	p_node->m_width = p_w;
	p_node->m_height = p_h;
}

// FUNCTION: LEGORACERS2 0x474e70
int cFireWork::VTable0x04()
{
	sFireWorkNode** slot = m_particles;
	if (!*slot) {
		return 0;
	}

	// One vector for the old rocket position / the particle velocity (the original's slot at esp+0x2c);
	// the launch velocity, the spark direction and the two positions are separate locals that share the
	// slot at esp+0x38 (c2 packs them into one group; as one variable it took the lower slot).
	sVec3 w;
	sVec3 vel;
	float r1 = GetRandomWrapper()->m_float1.FUN_inline_Next();
	float r2 = GetRandomWrapper()->m_float1.FUN_inline_Next();
	vel.m_x = (r1 - 1.0f) * 0.3f - 0.15f;
	vel.m_y = 0.0f;
	vel.m_z = (r2 - 1.0f) * 0.3f - 0.15f;

	switch (m_state) {
	case 1:
		if (m_delay > 0.0f) {
			m_delay -= g_unk0x5790d4;
			return 0;
		}

		{
		sColour c; // the colour of this rocket, copied out per case (88.5 vs 86.3 with argument temporaries)
		switch (GetRandomWrapper()->m_int1.FUN_inline_Next() & 3) {
		case 0:
			c = sColour(0xc0, 0xc0, 0xc0, 0xff);
			m_colour = c;
			break;
		case 1:
			c = sColour(0x40, 0xc0, 0xc0, 0xff);
			m_colour = c;
			break;
		case 2:
			c = sColour(0x40, 0xc0, 0x40, 0xff);
			m_colour = c;
			break;
		case 3:
			c = sColour(0x40, 0x40, 0xc0, 0xff);
			m_colour = c;
			break;
		}
		}

		m_voices[0]->VTable0x34();
		m_voices[1]->VTable0x34();
		m_rocketPos = m_pos;
		m_rocketVel = vel;
		m_state++;
		// fall through
	case 2:
	case 3:
		if (m_state == 2) {
			if (m_rocketVel.m_y < g_fwMaxRise) {
				m_rocketVel.m_y += g_fwRise;
			}
			else {
				m_state = 3;
			}
		}

		if (!(m_rocketVel.m_y < 0.0f)) {
			break;
		}

		m_state++;
		// fall through
	case 4: {
		int burst = 0;
		switch (m_stage) {
		case 0:
			m_voices[2]->VTable0x34();
			m_crackle = 0;
			m_stage = 1;
			burst = 1;
			break;
		case 1:
			m_voices[2]->VTable0x34();
			m_voices[3]->VTable0x34();
			m_stage = 2;
			g_unk0x55449c->m_unk0x64->InitiateHotFragments(&m_rocketPos, 4.0f, 12.0f, 0x200, m_colour, 3.0f);
			m_state = 1;
			break;
		case 2:
			m_voices[3]->VTable0x34();
			m_crackle = 1;
			m_stage = 0;
			burst = 1;
			break;
		}

		if (burst) {
			sColour colour = m_colour;
			float step2 = (c_pi + c_pi) * 0.0625f;
			float step1 = c_pi * 0.0625f;
			for (int i = 0; i < 16; i++) {
				float angle1 = i * step1;
				float s1 = (float) sin(angle1);
				GetRandomWrapper()->m_int1.FUN_inline_Next();
				for (int j = 0; j < 32; j++) {
					if (((j ^ i) & 1) == 0) {
						float r = GetRandomWrapper()->m_float1.FUN_inline_Next();
						float angle2 = j * step2;
						sVec3 dir;
						dir.m_x = (float) sin(angle2) * s1;
						dir.m_y = -(float) cos(angle1);
						dir.m_z = -((float) cos(angle2) * s1);
						dir.FUN_004a4c80();
						*(sColour*) &(*slot)->m_blue = colour;
						(*slot)->m_pos = m_rocketPos;
						slot++;
						slot[-1]->m_vel = dir;
						slot[-1]->m_delay = (r - 1.0f) * 2.0f;
						slot[-1]->m_state = 1;
						slot[-1]->m_size = 0.5f;
						slot[-1]->m_flag = 1;
					}
				}
			}

			m_state++;
		}
	}
		// fall through
	case 5: {
		sFireWorkNode** scan = m_particles;
		int i = 0;
		while (i < 0x100 && (*scan)->m_state == 0) {
			i++;
			scan++;
		}

		if (i == 0x100) {
			m_state = 1;
		}
	}
	}

	if (m_state != 0 && m_state < 4) {
		m_rocketVel.m_y -= g_fwGravity;
		sVec3* rp = &m_rocketPos;
		w = *rp;
		*rp += m_rocketVel;
		sVec3 v = *rp;
		float r = GetRandomWrapper()->m_float1.FUN_inline_Next();
		float size = (r - 1.0f) * 0.3f + 0.2f;
		g_unk0x55449c->m_unk0x78->MakeDustParticle(&v, (unsigned int*) &sColour(0x80, 0x80, 0x80, 0x80), 0.1f, size);

		w -= *rp;
		float length = FUN_inline_FireWorkLength(w.m_x, w.m_y, w.m_z);
		w.FUN_004a4c80();
		float travelled = 0.0f;
		if (0.0f < length) {
			float step = length * 0.25f;
			do {
				float jitterX = GetRandomWrapper()->m_float1.FUN_inline_Next();
				float jitterZ = GetRandomWrapper()->m_float1.FUN_inline_Next();
				SetNextTrailParticle(v);
				v.m_x = ((jitterX - 1.0f) * 0.3f - 0.15f) + v.m_x;
				v.m_z = ((jitterZ - 1.0f) * 0.3f - 0.15f) + v.m_z;
				v += w;
				travelled += step;
			} while (travelled < length);
		}

		m_voices[0]->VTable0x20(m_rocketPos.m_x, m_rocketPos.m_y, m_rocketPos.m_z);
		m_voices[1]->VTable0x20(m_rocketPos.m_x, m_rocketPos.m_y, m_rocketPos.m_z);
		m_voices[2]->VTable0x20(m_pos.m_x, m_pos.m_y, m_pos.m_z);
		m_voices[3]->VTable0x20(m_pos.m_x, m_pos.m_y, m_pos.m_z);
		m_voices[4]->VTable0x20(m_pos.m_x, m_pos.m_y, m_pos.m_z);
		m_voices[0]->VTable0x24(m_rocketVel.m_x, m_rocketVel.m_y, m_rocketVel.m_z);
		m_voices[1]->VTable0x24(m_rocketVel.m_x, m_rocketVel.m_y, m_rocketVel.m_z);
		m_voices[2]->VTable0x24(0.0f, 0.0f, 0.0f);
		m_voices[3]->VTable0x24(0.0f, 0.0f, 0.0f);
		m_voices[4]->VTable0x24(0.0f, 0.0f, 0.0f);
	}

	slot = m_particles;
	for (int k = 0; k < 0x100; k++, slot++) {
		sFireWorkNode* p = *slot;
		if (!p || p->m_state == 0) {
			continue;
		}

		int red = p->m_red;
		int green = p->m_green;
		int blue = p->m_blue;
		sVec3 v = p->m_pos;
		w = p->m_vel;
		v += w;
		int count;
		switch (p->m_state) {
		case 1:
			count = 0;
			if (p->m_flag == 0) {
				green += 0x10;
			}
			else {
				red += 4;
				green += 4;
				blue += 4;
			}

			if (p->m_size < 0.3f) {
				p->m_size += 0.04f;
			}

			if (red < 0xff) {
				count = 1;
			}
			else {
				red = 0xff;
			}

			if (green < 0xff) {
				count++;
			}
			else {
				green = 0xff;
			}

			if (blue < 0xff) {
				count++;
			}
			else {
				blue = 0xff;
			}

			if ((unsigned int) count < 3) {
				p->m_state = 2;
			}
			break;
		case 2:
			count = 0;
			if (p->m_flag == 0) {
				red -= 0x10;
				green -= 0x10;
				blue -= 0x10;
			}
			else {
				red -= 2;
				green -= 2;
				blue -= 2;
			}

			if (p->m_size > 0.0f) {
				p->m_size -= 0.001f;
			}

			if (red > 0) {
				count = 1;
			}
			else {
				red = 0;
			}

			if (green > 0) {
				count++;
			}
			else {
				green = 0;
			}

			if (blue > 0) {
				count++;
			}
			else {
				blue = 0;
			}

			if (count == 0) {
				p->m_delay -= g_unk0x5790d4;
				if (p->m_delay < 0.0f) {
					if (m_crackle != 0 && p->m_flag == 1 && (GetRandomWrapper()->m_int1.FUN_inline_Next() & 3) == 0) {
						red = 0xfa;
						green = 0xfa;
						blue = 0xfa;
						p->m_size = 2.0f;
						p->m_state++;
						if (k & 1) {
							m_voices[4]->VTable0x34();
						}

						g_unk0x55449c->m_unk0x78->MakeDustParticle(&p->m_pos, (unsigned int*) &sColour(0x40, 0x40, 0x40, 0x40), 1.0f, 1.0f);
						p->m_delay = 0.0f;
					}
					else {
						p->m_state = 0;
						p->m_delay = 0.0f;
					}
				}
			}
			break;
		case 3:
			p->m_size -= 0.2f;
			red -= 0x19;
			green -= 0x19;
			blue -= 0x19;
			if (p->m_size <= 0.0f) {
				p->m_state = 0;
			}
			break;
		}

		if (p->m_flag == 0) {
			w.m_y -= 0.0005f;
		}
		else {
			w *= g_fwDrag;
			w.m_y -= 0.005f;
		}

		p->m_pos = v;
		FUN_inline_FwSize(p, p->m_size, p->m_size);
		p->m_vel = w;
		p->m_red = (unsigned char) red;
		p->m_green = (unsigned char) green;
		p->m_blue = (unsigned char) blue;
	}

	return 1;
}

// FUNCTION: LEGORACERS2 0x4758d0
void cFireWork::VTable0x08()
{
	if (m_particles[0]) {
		int h = FUN_inline_EffectView()->FUN_004bdf00(&m_pos);
		FUN_inline_EffectView()->m_unk0x7c->VTable0x00(4, 0, this, h);
	}
}

// FUNCTION: LEGORACERS2 0x475900
void cFireWork::VTable0x0c(int p_a)
{
	sFireWorkNode** slot = m_particles;
	FUN_inline_EffectView()->VTable0x124(5);
	int i;
	for (i = 0; i < 0x100; i++, slot++) {
		if (*slot && (*slot)->m_state != 0) {
			sFireWorkNode* first = *slot;
			FUN_inline_EffectView()->FUN_inline_SetSprite(first->m_tex.m_unk0x00, first->m_unk0x48, first->m_width, first->m_unk0x34);
			for (; i < 0x100; i++, slot++) {
				if (*slot && (*slot)->m_state != 0) {
					FUN_inline_EffectView()->VTable0x148((sUnk0x67a318Node*) *slot);
				}
			}
			break;
		}
	}

	FUN_inline_EffectView()->VTable0x124(6);
}

// FUNCTION: LEGORACERS2 0x4759a0
void cFireWork::FUN_004759a0(sVec3* p_pos)
{
	m_state = 0;
	m_pos = *p_pos;
	m_stage = 0;
	m_next = 0;
	m_crackle = 0;
	if (!m_particles[0]) {
		sFireWorkNode** slot = m_particles;
		for (int i = 0x100; i != 0; i--) {
			sFireWorkNode* node = (sFireWorkNode*) g_unk0x67a318.GetParticle();
			*slot = node;
			if (node) {
				node->m_delay = 0.0f;
				node->m_state = 0;
				node->m_size = 0.0f;
				node->m_flag = 0;
				node->m_unk0x5c = 0;
				node->m_unk0x48 = 4;
				node->m_unk0x34 = 1.0f;
				node->m_tex = *(sUnk0x67a318Tex*) &m_tex;
			}

			slot++;
		}
	}
}

// FUNCTION: LEGORACERS2 0x475a50
cFireWorkManager::cFireWorkManager()
{
	for (int i = 0; i < 4; i++) {
		m_FireWorkSubManagers[i] = new cFireWork;
	}
}

// FUNCTION: LEGORACERS2 0x475a90
cFireWorkManager::~cFireWorkManager()
{
	for (int i = 3; i >= 0; i--) {
		delete m_FireWorkSubManagers[i];
	}
}

// FUNCTION: LEGORACERS2 0x475ab0
void cFireWorkManager::FUN_00475ab0()
{
	cFireWork** p = m_FireWorkSubManagers;
	m_enabled = 0;
	for (int i = 0; i < 4; i++, p++) {
		(*p)->Initialise();
	}
}

// FUNCTION: LEGORACERS2 0x475ad0
void cFireWorkManager::FUN_00475ad0()
{
	for (int i = 0; i < 4; i++) {
		m_FireWorkSubManagers[i]->VTable0x10();
	}
}

// FUNCTION: LEGORACERS2 0x475af0
int cFireWorkManager::FUN_00475af0()
{
	if (m_enabled == 0) {
		return 1;
	}

	for (int i = 0; i < 4; i++) {
		m_FireWorkSubManagers[i]->VTable0x04();
	}

	return 1;
}

// FUNCTION: LEGORACERS2 0x475b20
void cFireWorkManager::FUN_00475b20()
{
	if (m_enabled != 0) {
		for (int i = 0; i < 4; i++) {
			m_FireWorkSubManagers[i]->VTable0x08();
		}
	}
}

// FUNCTION: LEGORACERS2 0x475b40
void cFireWorkManager::FUN_00475b40(sVec3* p_pos, float p_delay)
{
	cFireWork** p = m_FireWorkSubManagers;
	for (int i = 0; i < 4; i++, p++) {
		if ((*p)->m_state == 0) {
			(*p)->m_delay = p_delay;
			(*p)->FUN_004759a0(p_pos);
			return;
		}
	}
}

// FUNCTION: LEGORACERS2 0x475b80
void cFireWorkManager::SwitchFireWorks(int p_enable)
{
	cFireWork** p = m_FireWorkSubManagers;
	m_enabled = p_enable;
	for (int i = 0; i < 4; i++, p++) {
		(*p)->m_state = p_enable != 0;
	}
}
