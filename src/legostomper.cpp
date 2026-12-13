#include "speedconv.h"
#include "gamestatics.h"
#include "legostomper.h"

#include "flare.h"
#include "maths.h"
#include "engineconsts.h"
#include "soundmanager.h" // sInitSoundEffect
#include "unk0x684.h"

#include <string.h>

// Static initialisers: 0x4919d0 (2 pi, maths.h), 0x4919f0 (name), 0x491a10 / 0x491a40 (floats),
// 0x4933d0 (the factory). 0x493160 - 0x493230 are the (empty) destructors of the fourteen static
// sound descriptions in the slot 4 function; 0x493420 / 0x493430 / 0x493440 are compiler thunks.

// Defined further down, where the original has its initialiser 0x4933d0: its name string follows the
// strings of the functions before it (D14).
extern cRegisterLegoStomperMech g_legoStomperMechFactory;

// GLOBAL: LEGORACERS2 0x5490ec
cObjectFactory* g_unk0x5490ec = &g_legoStomperMechFactory;

// View of the animation state at cSkeleton::m_unk0x1e4 + 0x90 (the current animation).
struct sStomperAnimSrc {
	char m_unk0x00[0x138];
	float m_rate; // 0x138 frames per second
};

struct sStomperAnim {
	int m_unk0x00;
	sStomperAnimSrc* m_src; // 0x04
	char m_unk0x08[0x0c];
	float m_frame; // 0x14
};

// FUNCTION: LEGORACERS2 0x491a60
cLegoStomperMech::cLegoStomperMech(sSkeletonDesc* p_desc)
	: cSkeleton(*p_desc), m_stepCount(0), m_stepIndex(0), m_unk0x2b0(0), m_wrapped(0), m_wrapTime(0)
{
}

// FUNCTION: LEGORACERS2 0x491aa0
int cLegoStomperMech::GetObjectSize()
{
	return sizeof(cLegoStomperMech);
}

// FUNCTION: LEGORACERS2 0x491ab0
void cLegoStomperMech::InitialiseObject()
{
	int created = 0;
	if (!(m_flags.FUN_inline_Bits() & 0x800000)) {
		created = 1;
		cPS2SoundInterface* sm = cSoundInterface::GetSoundSystem(1);

		char buf[256];
		strcpy(buf, m_name.m_name);
		strupr(buf);
		char first = buf[0];
		char second = buf[1];
		if (first == 'B' && second == 'L' && buf[2] == 'U' && buf[3] == 'E') {
			m_type = 1;
		}
		else if (buf[0] == 'H' && buf[1] == 'O' && buf[2] == 'P' && buf[3] == 'P' && buf[4] == 'E' && buf[5] == 'R') {
			m_type = 2;
		}
		else if (first == 'B' && second == 'E' && buf[2] == 'A' && buf[3] == 'S' && buf[4] == 'T') {
			m_type = 3;
		}
		else if (buf[0] == 'T' && buf[1] == 'R' && buf[2] == 'E' && buf[3] == 'X') {
			m_type = 4;
		}
		else if (buf[0] == 'S' && buf[1] == 'T' && buf[2] == 'E' && buf[3] == 'G') {
			m_type = 5;
		}
		else {
			m_type = 0;
		}

		switch (m_type) {
		case 1: {
			m_stepCount = 6;
			static sStomperSound thud(m_name, "Thud", "game data\\sounds\\mars\\bluemech\\foot.vag");
			static sStomperSound piston(m_name, "Piston", "game data\\sounds\\mars\\bluemech\\pressure.vag");
			static sStomperSound swivel(m_name, "Swivel", "game data\\sounds\\mars\\bluemech\\turner.vag");
			static sStomperSound thud2(m_name, "Thud2", "game data\\sounds\\mars\\bluemech\\foot.vag");
			static sStomperSound piston2(m_name, "Piston2", "game data\\sounds\\mars\\bluemech\\pressure.vag");
			static sStomperSound swivel2(m_name, "Swivel2", "game data\\sounds\\mars\\bluemech\\turner.vag");
			sm->SfxAddSound((sInitSoundEffect*) &thud, this, 0);
			sm->SfxAddSound((sInitSoundEffect*) &piston, this, 0);
			sm->SfxAddSound((sInitSoundEffect*) &swivel, this, 0);
			sm->SfxAddSound((sInitSoundEffect*) &thud2, this, 0);
			sm->SfxAddSound((sInitSoundEffect*) &piston2, this, 0);
			sm->SfxAddSound((sInitSoundEffect*) &swivel2, this, 0);
			cSoundVoice* sound0 = sm->SfxGetSound(this, &String24("Thud"));
			cSoundVoice* sound1 = sm->SfxGetSound(this, &String24("Piston"));
			cSoundVoice* sound2 = sm->SfxGetSound(this, &String24("Swivel"));
			cSoundVoice* sound3 = sm->SfxGetSound(this, &String24("Thud2"));
			cSoundVoice* sound4 = sm->SfxGetSound(this, &String24("Piston2"));
			cSoundVoice* sound5 = sm->SfxGetSound(this, &String24("Swivel2"));
			m_steps[0].m_time = 0.0f;
			m_steps[0].m_sound = sound0;
			m_steps[0].m_dust = 8.0f;
			m_steps[1].m_time = 2.0f;
			m_steps[1].m_sound = sound1;
			m_steps[1].m_dust = 0.0f;
			m_steps[2].m_time = 5.0f;
			m_steps[2].m_sound = sound2;
			m_steps[2].m_dust = 0.0f;
			m_steps[3].m_time = 15.0f;
			m_steps[3].m_sound = sound3;
			m_steps[3].m_dust = 8.0f;
			m_steps[4].m_time = 17.0f;
			m_steps[4].m_sound = sound4;
			m_steps[4].m_dust = 0.0f;
			m_steps[5].m_time = 20.0f;
			m_steps[5].m_sound = sound5;
			m_steps[5].m_dust = 0.0f;
			break;
		}
		case 3: {
			m_stepCount = 4;
			static sStomperSound lift(m_name, "BLift", "game data\\sounds\\mars\\scorleg.vag");
			static sStomperSound bthud(m_name, "BThud", "game data\\sounds\\mars\\bluemech\\foot.vag");
			static sStomperSound lift2(m_name, "BLift2", "game data\\sounds\\mars\\scorleg.vag");
			static sStomperSound bthud2(m_name, "BThud2", "game data\\sounds\\mars\\bluemech\\foot.vag");
			sm->SfxAddSound((sInitSoundEffect*) &lift, this, 0);
			sm->SfxAddSound((sInitSoundEffect*) &bthud, this, 0);
			sm->SfxAddSound((sInitSoundEffect*) &lift2, this, 0);
			sm->SfxAddSound((sInitSoundEffect*) &bthud2, this, 0);
			cSoundVoice* sound0 = sm->SfxGetSound(this, &String24("BLift"));
			cSoundVoice* sound1 = sm->SfxGetSound(this, &String24("BThud"));
			cSoundVoice* sound2 = sm->SfxGetSound(this, &String24("BLift2"));
			cSoundVoice* sound3 = sm->SfxGetSound(this, &String24("BThud2"));
			m_steps[0].m_time = 1.0f;
			m_steps[0].m_sound = sound0;
			m_steps[0].m_dust = 0.0f;
			m_steps[1].m_time = 40.0f;
			m_steps[1].m_sound = sound1;
			m_steps[1].m_dust = 10.0f;
			m_steps[2].m_time = 51.0f;
			m_steps[2].m_sound = sound2;
			m_steps[2].m_dust = 0.0f;
			m_steps[3].m_time = 90.0f;
			m_steps[3].m_sound = sound3;
			m_steps[3].m_dust = 10.0f;
			break;
		}
		case 2: {
			m_stepCount = 2;
			static sStomperSound hop(m_name, "FHop", "game data\\sounds\\mars\\froghop.vag");
			static sStomperSound fthud(m_name, "FThud", "game data\\sounds\\mars\\frogfoot.vag");
			sm->SfxAddSound((sInitSoundEffect*) &hop, this, 0);
			sm->SfxAddSound((sInitSoundEffect*) &fthud, this, 0);
			cSoundVoice* sound0 = sm->SfxGetSound(this, &String24("FHop"));
			cSoundVoice* sound1 = sm->SfxGetSound(this, &String24("FThud"));
			m_steps[0].m_time = 16.0f;
			m_steps[0].m_sound = sound0;
			m_steps[0].m_dust = 0.0f;
			m_steps[1].m_time = 30.0f;
			m_steps[1].m_sound = sound1;
			m_steps[1].m_dust = 4.0f;
			break;
		}
		case 4: {
			m_stepCount = 2;
			static sStomperSound foot(m_name, "Foot", "game data\\sounds\\mars\\bluemech\\foot.vag");
			sm->SfxAddSound((sInitSoundEffect*) &foot, this, 0);
			cSoundVoice* sound0 = sm->SfxGetSound(this, &String24("Foot"));
			m_steps[0].m_time = 3.0f;
			m_steps[0].m_sound = sound0;
			m_steps[0].m_dust = 5.0f;
			m_steps[1].m_time = 17.0f;
			m_steps[1].m_sound = sound0;
			m_steps[1].m_dust = 5.0f;
			break;
		}
		case 5: {
			m_stepCount = 2;
			static sStomperSound foot(m_name, "Foot", "game data\\sounds\\mars\\bluemech\\foot.vag");
			sm->SfxAddSound((sInitSoundEffect*) &foot, this, 0);
			cSoundVoice* sound0 = sm->SfxGetSound(this, &String24("Foot"));
			m_steps[0].m_time = 0.0f;
			m_steps[0].m_sound = sound0;
			m_steps[0].m_dust = 6.0f;
			m_steps[1].m_time = 30.0f;
			m_steps[1].m_sound = sound0;
			m_steps[1].m_dust = 6.0f;
			break;
		}
		default:
			m_stepCount = 0;
			break;
		}
	}

	cSkeleton::InitialiseObject();
	if (created == 1) {
		cRenderObject* inst = m_pRenderObject;
		cModel* model = inst->m_pModel;
		inst->SetShadowable(1, "game data\\common\\effects\\shadow\\mini_shadow.tga", 0);
		model->m_shadow->SetDimensions(*model->m_bounds, 1.5f, 1.25f);
		model->m_shadow->SetNoOffset();
	}
}

// FUNCTION: LEGORACERS2 0x493240
void cLegoStomperMech::ShutDownObject()
{
	m_pRenderObject->SetShadowable(0, 0, 1);
	cSkeleton::ShutDownObject();
}

// FUNCTION: LEGORACERS2 0x493260
int cLegoStomperMech::UpdateObject(float p_time)
{
	int result = cSkeleton::UpdateObject(p_time);
	if (m_type) {
		sStomperAnim* anim = *(sStomperAnim**) ((char*) m_unk0x1e4 + 0x90);
		float frame = anim->m_frame;
		float rate = anim->m_src ? anim->m_src->m_rate : 30.0f;
		float animTime = (30.0f / rate) * frame;
		if (m_wrapped && animTime < m_wrapTime) {
			m_wrapped = 0;
		}

		int whole = FloatToInt(animTime);
		(void) whole;
		sStomperStep* step = &m_steps[m_stepIndex];
		if (animTime >= step->m_time && !m_wrapped) {
			Vector pos = *GetPos();
			m_stepIndex++;
			if (m_stepIndex >= m_stepCount) {
				m_stepIndex = 0;
				m_wrapped = 1;
				m_wrapTime = animTime;
			}

			if (step->m_sound) {
				step->m_sound->StartSound();
			}

			float dust = step->m_dust;
			if (dust != 0.0f) {
				gTheGameManager.m_pEffectsManager->m_pCameraShaker->MakeAShake(3, pos, 0.2f, 45.0f, dust, 0);
			}
		}

		result = 1;
	}

	return result;
}

// GLOBAL: LEGORACERS2 0x5773d8
cRegisterLegoStomperMech g_legoStomperMechFactory = cRegisterLegoStomperMech("cLegoStomperMech");

