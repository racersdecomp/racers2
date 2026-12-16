#include "speedconv.h"
#include "firework.h"

#include "dustpuffs.h"
#include "effectsmanager.h"
#include "flare.h"
#include "maths.h"
#include "random.h"
#include "soundmanager.h" // sInitSoundEffect
#include "mobilebody.h"

#include <math.h>

// Compiler-generated: the maths.h 2 pi initialiser (0x4742b0/0x4742c0, DOUBLE_PI at 0x5723d0), the
// initialiser of the factory below (0x4742d0/0x4742e0) and the atexit destructors of the
// function-local statics of cFireWork::Initialise (0x474c80 - 0x474d10, empty). The statics carry the
// original names (SFXFile1-5, SFXLaunch..): their .bss order is a hash walk over the names (rule D17).

// UNSURE-NAME: the phase of a spark in cParticle::m_userInts[1] (this effect's meaning of the user slot): trail and
// ring sparks brighten to white, fade to black, then die or (crackling rockets, ring sparks only) flash once.
enum eFireWorkSpark { tSparkOff = 0, tSparkBrighten = 1, tSparkFade = 2, tSparkFlash = 3 };

// The unit's own constants (right after pi and the two vtables).
// GLOBAL: LEGORACERS2 0x532ef8
const float g_fwDrag = 0.975f;

// 0x532efc (0.025f) is a pooled float literal shared with waterfall.cpp (rule X2); left unannotated.

// GLOBAL: LEGORACERS2 0x532f04
const float g_fwMaxRise = 1.545f;

// NECESSARY name (original unknown): its bare name enters the .bss hash walk and puts it between
// SFXLaunch and SFXSqueal, as in the original (rules D10/D17; tools/staticorder.py names; b213).
// GLOBAL: LEGORACERS2 0x572180
cRegisterFireWork fireWorkFactory = cRegisterFireWork("cFireWork");

// GLOBAL: LEGORACERS2 0x5475d0
cObjectFactory* g_unk0x5475d0 = &fireWorkFactory;

// FUNCTION: LEGORACERS2 0x474330
cFireWork::cFireWork()
{
}

// FUNCTION: LEGORACERS2 0x474350
void cFireWork::Initialise()
{
	cPS2SoundInterface* sm = cSoundInterface::GetSoundSystem(1);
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
	static sInitSoundEffect SFXLaunch(launchName, SFXFile1, String24("NON C OBJECT"));
	static sInitSoundEffect SFXSqueal(squealName, SFXFile2, String24("NON C OBJECT"));
	static sInitSoundEffect SFXExplode1(explode1Name, SFXFile3, String24("NON C OBJECT"));
	static sInitSoundEffect SFXExplode2(explode2Name, SFXFile4, String24("NON C OBJECT"));
	static sInitSoundEffect SFXCrackle(crackleName, SFXFile5, String24("NON C OBJECT"));

	sm->SfxAddSound((sInitSoundEffect*) &SFXLaunch, (cObject*) this, 0);
	sm->SfxAddSound((sInitSoundEffect*) &SFXSqueal, (cObject*) this, 0);
	sm->SfxAddSound((sInitSoundEffect*) &SFXExplode1, (cObject*) this, 0);
	sm->SfxAddSound((sInitSoundEffect*) &SFXExplode2, (cObject*) this, 0);
	sm->SfxAddSound((sInitSoundEffect*) &SFXCrackle, (cObject*) this, 0);

	m_voices[0] = sm->SfxGetSound((cObject*) this, &launchName);
	m_voices[0]->SetVol(1.0f, 1.0f);
	m_voices[0]->SetPitch(1.0f);
	m_voices[0]->SetFlags(0x80);
	m_voices[0]->SetDirection(1.0f, 0.0f, 0.0f);

	m_voices[1] = sm->SfxGetSound((cObject*) this, &squealName);
	m_voices[1]->SetVol(1.0f, 1.0f);
	m_voices[1]->SetPitch(1.0f);
	m_voices[1]->SetFlags(0x80);
	m_voices[1]->SetDirection(1.0f, 0.0f, 0.0f);

	m_voices[2] = sm->SfxGetSound((cObject*) this, &explode1Name);
	m_voices[2]->SetVol(1.0f, 1.0f);
	m_voices[2]->SetPitch(1.0f);
	m_voices[2]->SetFlags(0x80);
	m_voices[2]->SetDirection(1.0f, 0.0f, 0.0f);

	m_voices[3] = sm->SfxGetSound((cObject*) this, &explode2Name);
	m_voices[3]->SetVol(1.0f, 1.0f);
	m_voices[3]->SetPitch(1.0f);
	m_voices[3]->SetFlags(0x80);
	m_voices[3]->SetDirection(1.0f, 0.0f, 0.0f);

	m_voices[4] = sm->SfxGetSound((cObject*) this, &crackleName);
	m_voices[4]->SetVol(1.0f, 1.0f);
	m_voices[4]->SetPitch(1.0f);
	m_voices[4]->SetFlags(0x80);
	m_voices[4]->SetDirection(1.0f, 0.0f, 0.0f);

	m_texture = gpRenderer->LoadTexture("game data\\common\\textures\\Firework_ember.tga", 0, -1, 1, 1);
	cTextureRect tex(m_texture, sVec2(0.0f, 1.0f), sVec2(1.0f, 0.0f));
	m_tex = tex;
	Vector zero;
	zero.m_x = 0.0f;
	zero.m_y = 0.0f;
	zero.m_z = 0.0f;
	m_pos = zero;
	for (int i = 0; i < 256; i++) {
		m_particles[i] = 0;
	}

	m_state = tFireworkIdle;
}

// FUNCTION: LEGORACERS2 0x474d20
void cFireWork::Shutdown()
{
	cParticle** slot = m_particles;
	cPS2SoundInterface* sm = cSoundInterface::GetSoundSystem(1);
	sm->SfxRemoveSound(m_voices[4]);
	sm->SfxRemoveSound(m_voices[3]);
	sm->SfxRemoveSound(m_voices[2]);
	sm->SfxRemoveSound(m_voices[1]);
	sm->SfxRemoveSound(m_voices[0]);
	for (int i = 0x100; i != 0; i--) {
		gParticleManager.FreeParticle(*slot);
		*slot = 0;
		slot++;
	}

	cRenderer::Instance()->UnloadTexture(m_texture, 1);
}

// Spawns one spark of the rocket's trail from the ring of 256 particles.
// FUNCTION: LEGORACERS2 0x474db0
void cFireWork::SetNextTrailParticle(Vector p_pos)
{
	cParticle* node = m_particles[m_next];
	m_next++;
	cRandomInt* rnd = &cRandom::GetRandomWrapper()->m_int1;
	rnd->m_seed = rnd->m_seed * rnd->m_mul + rnd->m_add;
	unsigned int green = rnd->m_seed & 0x7f;
	if (m_next >= 0x100) {
		m_next = 0;
	}

	cBGRA colour;
	colour.m_blue = 0x34;
	colour.m_green = (unsigned char) green;
	colour.m_red = 0xfc;
	colour.m_alpha = 0xff;
	if (node) {
		node->m_colour = colour;
		node->m_userFloats[0] = cMobilePhysics::DeltaTime;
		node->m_userInts[3] = 0;
		node->GetPosition() = p_pos;
		node->m_userInts[1] = tSparkBrighten;
		node->m_userFloats[2] = 0.15f;
		node->GetVelocity() = Vector(0.0f, 0.0f, 0.0f);
	}
}

// FUNCTION: LEGORACERS2 0x474e70
int cFireWork::Update()
{
	cParticle** slot = m_particles;
	int i;
	if (!*slot) {
		return 0;
	}

	// One vector for the old rocket position / the particle velocity (the original's slot at esp+0x2c);
	// the launch velocity, the spark direction and the two positions are separate locals that share the
	// slot at esp+0x38 (c2 packs them into one group; as one variable it took the lower slot).
	Vector w;
	Vector vel;
	// The pointer locals around the random draws give each draw the original's imul operand order
	// (IMUL-OPERAND-ORDER: c2 decides it per pointer symbol).
	cRandqfloat* stream;
	cRandom* random = cRandom::GetRandomWrapper();
	float velX = random->m_float1.FUN_inline_Range(-0.15f, 0.15f);
	float velZ = cRandom::GetRandomWrapper()->m_float1.FUN_inline_Range(-0.15f, 0.15f);
	vel.m_x = velX;
	vel.m_y = 0.0f;
	vel.m_z = velZ;

	int state = m_state;
	switch (state) {
	case tFireworkWaiting:
		if (m_delay > 0.0f) {
			m_delay -= cMobilePhysics::DeltaTime;
			return 0;
		}

		{
		cBGRA c; // the colour of this rocket, copied out per case (88.5 vs 86.3 with argument temporaries)
		cRandomInt* colourStream = &cRandom::GetRandomWrapper()->m_int1;
		switch (colourStream->FUN_inline_Next() & 3) {
		case 0:
			c = cBGRA(0xc0, 0xc0, 0xc0, 0xff);
			m_colour = c;
			break;
		case 1:
			c = cBGRA(0xc0, 0xc0, 0x40, 0xff);
			m_colour = c;
			break;
		case 2:
			c = cBGRA(0x40, 0xc0, 0x40, 0xff);
			m_colour = c;
			break;
		case 3:
			c = cBGRA(0xc0, 0x40, 0x40, 0xff);
			m_colour = c;
			break;
		}
		}

		m_voices[0]->StartSound();
		m_voices[1]->StartSound();
		m_rocketPos = m_pos;
		m_rocketVel = vel;
		m_state++;
		// fall through
	case tFireworkRising:
	case tFireworkRising2:
		if (m_state == tFireworkRising) {
			if (m_rocketVel.m_y < g_fwMaxRise) {
				m_rocketVel.m_y += 0.045f;
			}
			else {
				m_state = tFireworkRising2;
			}
		}

		if (!(m_rocketVel.m_y < 0.0f)) {
			break;
		}

		m_state++;
		// fall through
	case tFireworkExploding: {
		int burst = 0;
		switch (m_stage) {
		case tFireWorkBurst:
			m_voices[2]->StartSound();
			m_crackle = 0;
			m_stage = tFireWorkFragments;
			burst = 1;
			break;
		case tFireWorkFragments:
			m_voices[2]->StartSound();
			m_voices[3]->StartSound();
			m_stage = tFireWorkBanger;
			gTheGameManager.m_pEffectsManager->m_pExplosionManager->InitiateHotFragments(m_rocketPos, 4.0f, 12.0f, 0x200, m_colour, 3.0f);
			m_state = tFireworkWaiting;
			break;
		case tFireWorkBanger:
			m_voices[3]->StartSound();
			m_crackle = 1;
			m_stage = tFireWorkBurst;
			burst = 1;
			break;
		}

		if (burst) {
			float step2 = (g_pi + g_pi) * 0.0625f;
			float step1 = g_pi * 0.0625f;
			cBGRA colour = m_colour; // PS2: copied once, before the ring loop
			for (i = 0; i < 16; i++) {
				float angle1 = i * step1;
				float s1 = sinf(angle1);
				cRandom* skip = cRandom::GetRandomWrapper();
				skip->m_int1.FUN_inline_Next();
				for (int j = 0; j < 32; j++) {
					if (((j ^ i) & 1) == 0) {
						stream = &cRandom::GetRandomWrapper()->m_float1;
						float r = stream->FUN_inline_Next();
						float angle2 = j * step2;
						Vector dir;
						dir.m_x = sinf(angle2) * s1;
						dir.m_y = -cosf(angle1);
						dir.m_z = -(cosf(angle2) * s1);
						dir.Normalise();
						(*slot)->FUN_0048b0c0(colour); // PS2 SetColour (by-value copy, then the store)
						(*slot)->m_position = m_rocketPos;
						(*slot)->m_velocity = dir;
						slot++;
						slot[-1]->m_userFloats[0] = (r - 1.0f) * 2.0f;
						slot[-1]->m_userInts[1] = tSparkBrighten;
						slot[-1]->m_userFloats[2] = 0.5f;
						slot[-1]->m_userInts[3] = 1;
					}
				}
			}

			m_state++;
		}
	}
		// fall through
	case tFireworkSettling: {
		cParticle** scan = m_particles;
		i = 0;
		while (i < 0x100 && (*scan)->m_userInts[1] == tSparkOff) {
			i++;
			scan++;
		}

		if (i == 0x100) {
			m_state = tFireworkWaiting;
		}
	}
	}

	if (m_state != tFireworkIdle && m_state < tFireworkExploding) {
		m_rocketVel.m_y -= 0.025f;
		Vector* rp = &m_rocketPos;
		w = *rp;
		*rp += m_rocketVel;
		Vector v = *rp;
		float r = cRandom::GetRandomWrapper()->m_float1.FUN_inline_Next();
		float size = (r - 1.0f) * 0.3f + 0.2f;
		gTheGameManager.m_pEffectsManager->m_pDustPuffs->MakeDustParticle(v, cBGRA(0x80, 0x80, 0x80, 0x80), 0.1f, size);

		w -= *rp;
		float length = w.GetLength();
		w.Normalise();
		float travelled = 0.0f;
		if (0.0f < length) {
			float step = length * 0.25f;
			do {
				stream = &cRandom::GetRandomWrapper()->m_float1;
				float jitterX = stream->GetScaledRand(0.3f);
				float jitterZ = cRandom::GetRandomWrapper()->m_float1.GetScaledRand(0.3f);
				SetNextTrailParticle(v);
				v.m_x += jitterX - 0.15f;
				v.m_z += jitterZ - 0.15f;
				v += w;
				travelled += step;
			} while (travelled < length);
		}

		m_voices[0]->SetPosition(m_rocketPos.m_x, m_rocketPos.m_y, m_rocketPos.m_z);
		m_voices[1]->SetPosition(m_rocketPos.m_x, m_rocketPos.m_y, m_rocketPos.m_z);
		m_voices[2]->SetPosition(m_pos.m_x, m_pos.m_y, m_pos.m_z);
		m_voices[3]->SetPosition(m_pos.m_x, m_pos.m_y, m_pos.m_z);
		m_voices[4]->SetPosition(m_pos.m_x, m_pos.m_y, m_pos.m_z);
		m_voices[0]->SetVelocity(m_rocketVel.m_x, m_rocketVel.m_y, m_rocketVel.m_z);
		m_voices[1]->SetVelocity(m_rocketVel.m_x, m_rocketVel.m_y, m_rocketVel.m_z);
		m_voices[2]->SetVelocity(0.0f, 0.0f, 0.0f);
		m_voices[3]->SetVelocity(0.0f, 0.0f, 0.0f);
		m_voices[4]->SetVelocity(0.0f, 0.0f, 0.0f);
	}

	slot = m_particles;
	for (i = 0; i < 0x100; i++, slot++) {
		cParticle* p = *slot;
		if (!p || p->m_userInts[1] == tSparkOff) {
			continue;
		}

		int red = p->m_colour.m_red;
		int green = p->m_colour.m_green;
		int blue = p->m_colour.m_blue;
		Vector v = p->GetPosition();
		w = p->GetVelocity();
		v += w;
		int count;
		switch (p->m_userInts[1]) {
		case tSparkBrighten:
			count = 0;
			if (p->m_userInts[3] == 0) {
				green += 0x10;
			}
			else {
				red += 4;
				green += 4;
				blue += 4;
			}

			if (p->m_userFloats[2] < 0.3f) {
				p->m_userFloats[2] += 0.04f;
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
				p->m_userInts[1] = tSparkFade;
			}
			break;
		case tSparkFade:
			count = 0;
			if (p->m_userInts[3] == 0) {
				red -= 0x10;
				green -= 0x10;
				blue -= 0x10;
			}
			else {
				red -= 2;
				green -= 2;
				blue -= 2;
			}

			if (p->m_userFloats[2] > 0.0f) {
				p->m_userFloats[2] -= 0.001f;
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
				p->m_userFloats[0] -= cMobilePhysics::DeltaTime;
				if (p->m_userFloats[0] < 0.0f) {
					if (m_crackle != 0 && p->m_userInts[3] == 1 && (cRandom::GetRandomWrapper()->m_int1.FUN_inline_Next() & 3) == 0) {
						green = 0xfa;
						blue = 0xfa;
						red = 0xfa;
						p->m_userFloats[2] = 2.0f;
						p->m_userInts[1]++; // tSparkFade -> tSparkFlash
						if (i & 1) {
							m_voices[4]->StartSound();
						}

						gTheGameManager.m_pEffectsManager->m_pDustPuffs->MakeDustParticle(p->GetPosition(), cBGRA(0x40, 0x40, 0x40, 0x40), 1.0f, 1.0f);
					}
					else {
						p->m_userInts[1] = tSparkOff;
					}
					p->m_userFloats[0] = 0.0f;
				}
			}
			break;
		case tSparkFlash:
			p->m_userFloats[2] -= 0.2f;
			red -= 0x19;
			green -= 0x19;
			blue -= 0x19;
			if (p->m_userFloats[2] <= 0.0f) {
				p->m_userInts[1] = tSparkOff;
			}
			break;
		}

		if (p->m_userInts[3] == 0) {
			w.m_y -= 0.0005f;
		}
		else {
			w *= g_fwDrag;
			w.m_y -= 0.005f;
		}

		p->GetPosition() = v;
		p->FUN_inline_SetSize(p->m_userFloats[2], p->m_userFloats[2]);
		p->GetVelocity() = w;
		p->m_colour.m_red = (unsigned char) red;
		p->m_colour.m_green = (unsigned char) green;
		p->m_colour.m_blue = (unsigned char) blue;
	}

	return 1;
}

// FUNCTION: LEGORACERS2 0x4758d0
void cFireWork::Render()
{
	if (m_particles[0]) {
		int h = cRenderer::Instance()->GetZOrder(&m_pos);
		cRenderer::Instance()->m_caches[0]->Add(tEffectRenderer, 0, this, h);
	}
}

// FUNCTION: LEGORACERS2 0x475900
void cFireWork::RenderDirectly(void* p_a)
{
	cParticle** slot = m_particles;
	cRenderer::Instance()->SetRenderPipeline(tParticleRendering);
	int i;
	for (i = 0; i < 0x100; i++, slot++) {
		if (*slot && (*slot)->m_userInts[1] != tSparkOff) {
			cParticle* first = *slot;
			cRenderer::Instance()->SetupParticleRendering(first->m_texture.m_page, first->m_transparency, first->FUN_inline_GetXSize(), first->FUN_inline_GetMaxSize());
			for (; i < 0x100; i++, slot++) {
				if (*slot && (*slot)->m_userInts[1] != tSparkOff) {
					cRenderer::Instance()->RenderParticle(**slot);
				}
			}
			break;
		}
	}

	cRenderer::Instance()->SetRenderPipeline(tUndoParticleRendering);
}

// FUNCTION: LEGORACERS2 0x4759a0
void cFireWork::GetParticles(const Vector& p_pos)
{
	m_state = tFireworkIdle;
	m_pos = p_pos;
	m_stage = tFireWorkBurst;
	m_next = 0;
	m_crackle = 0;
	if (!m_particles[0]) {
		cParticle** slot = m_particles;
		for (int i = 0x100; i != 0; i--) {
			cParticle* node = gParticleManager.GetParticle();
			*slot = node;
			if (node) {
				node->m_userFloats[0] = 0.0f;
				node->m_userInts[1] = tSparkOff;
				node->m_userFloats[2] = 0.0f;
				node->m_userInts[3] = 0;
				node->m_userInts[4] = 0;
				node->m_transparency = tSaturativeColour;
				node->m_maxSize = 1.0f;
				node->m_texture = m_tex;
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
void cFireWorkManager::Initialise()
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
		m_FireWorkSubManagers[i]->Shutdown();
	}
}

// FUNCTION: LEGORACERS2 0x475af0
int cFireWorkManager::FUN_00475af0()
{
	if (m_enabled == 0) {
		return 1;
	}

	for (int i = 0; i < 4; i++) {
		m_FireWorkSubManagers[i]->Update();
	}

	return 1;
}

// FUNCTION: LEGORACERS2 0x475b20
void cFireWorkManager::Render()
{
	if (m_enabled != 0) {
		for (int i = 0; i < 4; i++) {
			m_FireWorkSubManagers[i]->Render();
		}
	}
}

// FUNCTION: LEGORACERS2 0x475b40
void cFireWorkManager::MakeFireWork(Vector* p_pos, float p_delay)
{
	cFireWork** p = m_FireWorkSubManagers;
	for (int i = 0; i < 4; i++, p++) {
		if ((*p)->m_state == tFireworkIdle) {
			(*p)->m_delay = p_delay;
			(*p)->GetParticles(*p_pos);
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
