#include "speedconv.h"
#include "gamestatics.h"
#include "startlights.h"
#include "bergai.h"
#include "descinit.h"
#include "maths.h"
#include "soundmanager.h"
#include "unk679e34.h"

// Static initialisers of this unit: 0x43ddd0/0x43dde0 (2 pi, from maths.h), 0x43ddf0/0x43de00
// ("noname"), 0x43de10/0x43de20, 0x43de40/0x43de50, 0x43de70/0x43de80, 0x43dea0/0x43deb0 (the
// derived constants below), 0x43ded0/0x43dee0 (the Berg's description BergInitSkel, descinit.h).

// Per-unit constants (loaded from this unit's .rdata, not folded).
// The object's own name, an array of this unit (the pooled literal belongs to aicontroller.cpp, D14).
// GLOBAL: LEGORACERS2 0x542298
char g_unk0x542298[] = "cBergAIObject";

// GLOBAL: LEGORACERS2 0x56cdb8
sBodyDescInit BergInitSkel = sBodyDescInit(
	sInitGeneralMobile(sInitCObject(cObjectControl(0, 0, 0, 0, 0, 0, 0, 0, 0, 0), &String24("BIG BERG RACER"), &String24(g_emptyName)),
		sInitMobilePhysics(sPlacementDesc(Vector(0.0f, 0.0f, 0.0f), sDescQuat(Vector(0.0f, 0.0f, 0.0f), 1.0f),
			0.8f, 0.1f, 0), 1000.0f, MatDiag(0.005f, 0.005f, 0.005f)),
		sDescFileName("game data\\animation\\theberg\\theberg.md2"), 1),
	sDescFileName("game data\\animation\\theberg\\theberg.bsb"),
	sDescFileName("game data\\animation\\theberg\\theberg.skn"));

// GLOBAL: LEGORACERS2 0x531310
const float cLegoBergRacer::m_MinRunScale = 0.3f;
// GLOBAL: LEGORACERS2 0x531314
const float cLegoBergRacer::m_MaxRunScale = 1.1f;
// GLOBAL: LEGORACERS2 0x531318
const float cLegoBergRacer::m_RunScaleAddition = 0.05f;
// GLOBAL: LEGORACERS2 0x53131c
const float cLegoBergRacer::m_IdleToRunFade = 1.2f;

// FUNCTION: LEGORACERS2 0x43e0c0
cBergBody::cBergBody(sSkeletonDesc* p_desc) : cWalkerSkeleton(*p_desc)
{
}

// FUNCTION: LEGORACERS2 0x43e0e0
cLegoBergRacer::cLegoBergRacer(sObjectDesc* p_desc) : cLegoRacer(p_desc)
{
}

// FUNCTION: LEGORACERS2 0x43e100
void cLegoBergRacer::InitialiseObject()
{
	int created = 0;
	if (!(GetControl().GetMemAlloced())) {
		created = 1;
		m_body = new cBergBody((sSkeletonDesc*) &BergInitSkel);
		m_body->GetControl().SetNoAutoDelete(1);
		m_body->m_ai = this;
		SetupFootsteps();
	}
	m_body->InitialiseObject();
	m_currentMobile = m_body;
	if (created == 1) {
		cRenderObject* instance = m_body->m_pRenderObject;
		cModel* model = instance->m_pModel;
		instance->SetShadowable(1, "game data\\common\\effects\\shadow\\mini_shadow.tga", 0);
		model->m_shadow->SetDimensions(*model->m_bounds, 0.8f, 1.25f);
		model->m_shadow->SetNoOffset();
	}
	*(int*) ((char*) m_body + 0xf4) = m_unk0x60;
	cObjectControl* flags = &m_body->GetControl();
	flags->SetAIData(6);
	cCollisionSystem::EnableCollisions(m_body->GetCollisionObject());
	{
		String24 name(g_unk0x542298);
		m_unk0x90 = name;
	}
	m_anim = (cAnimMaster*) m_body->m_unk0x1e4;
	m_anim->m_mode = 1;
	m_unk0x1fc = m_anim->FindAnimationID("IDLE_LOOP", 1);
	m_unk0x204 = m_anim->FindAnimationID("RUN_LOOP", 1);
	m_anim->InitAnimIDIntoSlot(m_unk0x1fc, 0);
	m_anim->InitAnimIDIntoSlot(m_unk0x204, 1);
	m_anim->SetManualParameters(0, 1.0f, 1.0f, 0);
	m_anim->SetManualParameters(1, 1.0f, 0.0f, 0);
	m_unk0x220 = cLegoBergRacer::m_MinRunScale;
	m_unk0x224 = 0.0f;
	m_unk0x214 = MakeVector(0.0f, 0.0f, 0.0f);
	m_body->InitialiseWalkingValues(0, 0);
	cLegoRacer::InitialiseObject();
	SetDefaultMode();
	m_body->m_pRenderObject->SetFading(0);
}

// FUNCTION: LEGORACERS2 0x43e330
void cLegoBergRacer::ShutDownObject()
{
	cLegoRacer::ShutDownObject();
	((cBergBody*) m_currentMobile)->m_pRenderObject->SetShadowable(0, 0, 1);
	m_body->ShutDownObject();
	ShutdownFootsteps();
	if (m_body) {
		delete m_body;
	}
}

// FUNCTION: LEGORACERS2 0x43e370
int cLegoBergRacer::UpdateObject(float p_time)
{
	int result = cLegoRacer::UpdateObject(p_time);
	switch (m_unk0xdc) {
	case 9:
		ModeStanding(p_time);
		break;
	case 10:
		ModeRunning(p_time);
		break;
	}
	float axis = (float) (signed char) GetControlData(0)->m_unk0x02 * (1.0f / 127.0f);
	float turn = 0.0f;
	if (axis > 0.1f) {
		turn = 100.0f;
	} else if (axis < -0.1f) {
		turn = -100.0f;
	}
	m_body->SteerWalkerSkeletonByAngle(turn);
	m_body->MoveWalkerSkeleton(3.5f, 0);
	SetPosition(*(((cUnk0x58Part*) ((char*) m_body + 0x58))->GetPos()), 1);
	SetOrientation(*(((cUnk0x58Part*) ((char*) m_body + 0x58))->GetRot()), 1);
	return result;
}

// FUNCTION: LEGORACERS2 0x43e450
int cBergBody::SpecialCameraControl(cCamera* p_camera, int& p_result)
{
	m_ai->ProcessNormalRacerCamera(p_camera, p_result, 8.0f, 1.0f);
	return 1;
}

// FUNCTION: LEGORACERS2 0x43e480
void cLegoBergRacer::ChangeBergMode(int p_state)
{
	if (p_state != 10) {
		InitModeStanding();
	} else {
		FUN_0043e5b0();
	}
}

// FUNCTION: LEGORACERS2 0x43e4a0
void cLegoBergRacer::SetDefaultMode()
{
	Quaternion rot = *GetOrientation();
	m_body->SetForwardDirFromQuat(rot);
	ChangeCurrentMobile((cGeneralMobile*) m_currentMobile, (cGeneralMobile*) m_body);
	InitModeStanding();
}

// FUNCTION: LEGORACERS2 0x43e500
void cLegoBergRacer::InitModeStanding()
{
	m_unk0xdc = 9;
}

// FUNCTION: LEGORACERS2 0x43e510
void cLegoBergRacer::ModeStanding(float p_time)
{
	sAIInput input = *GetControlData(0);
	if (input.m_flags & 1) {
		ChangeBergMode(10);
	}
	if (m_unk0x224 > 0.0f) {
		m_unk0x224 = m_unk0x224 - cLegoBergRacer::m_IdleToRunFade * p_time;
		if (m_unk0x224 < 0.0f) {
			m_unk0x224 = 0.0f;
		}
	}
	m_anim->SetManualParameters(0, 1.0f, 1.0f - m_unk0x224, 0);
	m_anim->SetManualParameters(1, m_unk0x220, m_unk0x224, 0);
}

// FUNCTION: LEGORACERS2 0x43e5b0
void cLegoBergRacer::FUN_0043e5b0()
{
	m_unk0xdc = 10;
}

// FUNCTION: LEGORACERS2 0x43e5c0
void cLegoBergRacer::ModeRunning(float p_time)
{
	if (m_unk0x224 < 1.0f) {
		m_unk0x224 = cLegoBergRacer::m_IdleToRunFade * p_time + m_unk0x224;
		if (m_unk0x224 > 1.0f) {
			m_unk0x224 = 1.0f;
		}
		m_anim->SetManualParameters(0, 1.0f, 1.0f - m_unk0x224, 0);
	}
	unsigned int flags = *(unsigned int*) GetControlData(0);
	if (flags & 0x200) {
		m_unk0x220 = m_unk0x220 - cLegoBergRacer::m_RunScaleAddition * 3.0f;
	} else if (flags & 0x100) {
		if (m_unk0x220 < cLegoBergRacer::m_MaxRunScale) {
			m_unk0x220 = cLegoBergRacer::m_RunScaleAddition + m_unk0x220;
			if (m_unk0x220 > cLegoBergRacer::m_MaxRunScale) {
				m_unk0x220 = cLegoBergRacer::m_MaxRunScale;
			}
		}
	} else {
		m_unk0x220 = m_unk0x220 - cLegoBergRacer::m_RunScaleAddition * 0.2f;
	}
	if (m_unk0x220 < cLegoBergRacer::m_MinRunScale) {
		m_unk0x220 = cLegoBergRacer::m_MinRunScale;
		ChangeBergMode(9);
	}
	m_anim->SetManualParameters(1, m_unk0x220, m_unk0x224, 0);
	if (m_unk0x220 > 0.1f) {
		m_body->ProcessFootsteps(1);
	}
}

// FUNCTION: LEGORACERS2 0x43e710 FOLDED
void cLegoBergRacer::SetOrientation(const Quaternion& p_rot, int p_update)
{
	((cUnk0x58Part*) ((char*) m_body + 0x58))->SetRot((Quaternion*) &p_rot);
	if (p_update) {
		(Quaternion&) m_orientation = *((cUnk0x58Part*) ((char*) m_body + 0x58))->GetRot();
		m_orientation *= m_tilt;
	}
}

// FUNCTION: LEGORACERS2 0x43e770
void cLegoBergRacer::SetupFootsteps()
{
	cBergBody* body = m_body;
	sBergVoice* voice = body->FUN_inline_Voice();
	voice->m_unk0x00 = 1;
	cPS2SoundInterface* sound = cSoundInterface::GetSoundSystem(1);
	String24* owner = &m_body->m_name;
	// static local at 0x56cfd8 (not a reccmp GLOBAL: D8)
	static sInitSoundEffect BergSound1("Thud", "game data\\sounds\\footstep\\grass07.vag", *owner);
	sound->SfxAddSound(&BergSound1, m_body, 0);
	voice->m_voice = sound->SfxGetSound(m_body, &String24("Thud"));
	voice->m_unk0x04 = 1;
	voice->m_voice->SetVol(0.5f, 0.5f);
	voice->m_voice->SetPitch(1.0f);
	voice->m_voice->SetFlags(0x80);
	voice->m_voice->StopSound();
	voice->m_unk0x3c = 1.0f;
	voice->m_unk0x48 = 1.0f;
	voice->m_unk0x34 = 2;
	voice->m_unk0x38 = 0;
	voice->m_unk0x40 = 0;
	voice->m_unk0x44 = 15.0f;
	voice->m_unk0x4c = 0;
}

// FUNCTION: LEGORACERS2 0x43e980
void cLegoBergRacer::ShutdownFootsteps()
{
	cPS2SoundInterface* sound = cSoundInterface::GetSoundSystem(1);
	sound->SfxRemoveSound(m_body->FUN_inline_Voice()->m_voice);
}

// FUNCTION: LEGORACERS2 0x43e9b0
void* cLegoBergRacer::GetLastGroundContact()
{
	return (char*) m_body + 0x2dc;
}

// FUNCTION: LEGORACERS2 0x43e9c0
void* cLegoBergRacer::GetSurfaceNormal()
{
	return (char*) m_body + 0x2ac;
}

// FUNCTION: LEGORACERS2 0x446640 FOLDED
void cLegoBergRacer::SetPosition(const Vector& p_pos, int p_flag)
{
	((cUnk0x58Part*) ((char*) m_body + 0x58))->SetPos((Vector*) &p_pos);
	if (p_flag) {
		Vector* dst = &m_position;
		Vector* pos = ((cUnk0x58Part*) ((char*) m_body + 0x58))->GetPos();
		*dst = *pos;
		dst->m_x = m_unk0x130.m_x + dst->m_x;
		dst->m_y = m_unk0x130.m_y + dst->m_y;
		dst->m_z = m_unk0x130.m_z + dst->m_z;
	}
}

// FUNCTION: LEGORACERS2 0x489970 FOLDED
void cBergBody::ProcessMessage(String24& p_event, void* p_data)
{
}

// FUNCTION: LEGORACERS2 0x4ef550 FOLDED
void cLegoBergRacer::TurboBoost(float p_a)
{
}

// FUNCTION: LEGORACERS2 0x4ef550 FOLDED
void cLegoBergRacer::StopPlayerMoving(int p_flag)
{
}

// FUNCTION: LEGORACERS2 0x479030 FOLDED
void cLegoBergRacer::KillPlayerMotion()
{
}
