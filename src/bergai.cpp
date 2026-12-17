#include "speedconv.h"
#include "gamestatics.h"
#include "startlights.h"
#include "bergai.h"
#include "descinit.h"
#include "maths.h"
#include "soundmanager.h"
#include "unk679e34.h"
#include "aicontroller.h"

// Static initialisers of this unit: 0x43ddd0/0x43dde0 (2 pi, from maths.h), 0x43ddf0/0x43de00
// ("noname"), 0x43de10/0x43de20, 0x43de40/0x43de50, 0x43de70/0x43de80, 0x43dea0/0x43deb0 (the
// derived constants below), 0x43ded0/0x43dee0 (the Berg's description BergInitSkel, descinit.h).

// Per-unit constants (loaded from this unit's .rdata, not folded).
// The object's own name, an array of this unit (the pooled literal belongs to aicontroller.cpp, D14).
// GLOBAL: LEGORACERS2 0x542298
char g_unk0x542298[] = "cBergAIObject";

// GLOBAL: LEGORACERS2 0x56cdb8
sInitSkeleton BergInitSkel = sInitSkeleton(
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
cBergBody::cBergBody(sInitSkeleton& p_desc) : cWalkerSkeleton(p_desc)
{
}

// FUNCTION: LEGORACERS2 0x43e0e0
cLegoBergRacer::cLegoBergRacer(sInitLegoRacer* p_desc) : cLegoRacer(p_desc)
{
}

// FUNCTION: LEGORACERS2 0x43e100
void cLegoBergRacer::InitialiseObject()
{
	int created = 0;
	if (!(GetControl().GetMemAlloced())) {
		created = 1;
		m_body = new cBergBody(BergInitSkel);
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
	m_body->m_physicsGroup = m_physicsGroup;
	cObjectControl* flags = &m_body->GetControl();
	flags->SetAIData(tAIDataWalker);
	cCollisionSystem::EnableCollisions(m_body->GetCollisionObject());
	{
		String24 name(g_unk0x542298);
		m_aiObjectClass = name;
	}
	m_anim = (cAnimMaster*) m_body->m_pAnimMaster;
	m_anim->m_mode = 1;
	m_idleAnimID = m_anim->FindAnimationID("IDLE_LOOP", 1);
	m_runAnimID = m_anim->FindAnimationID("RUN_LOOP", 1);
	m_anim->InitAnimIDIntoSlot(m_idleAnimID, 0);
	m_anim->InitAnimIDIntoSlot(m_runAnimID, 1);
	m_anim->SetManualParameters(0, 1.0f, 1.0f, 0);
	m_anim->SetManualParameters(1, 1.0f, 0.0f, 0);
	m_runScale = cLegoBergRacer::m_MinRunScale;
	m_runBlend = 0.0f;
	m_unk0x214 = Vector(0.0f, 0.0f, 0.0f);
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
	switch (m_mode) {
	case tBergModeStanding:
		ModeStanding(p_time);
		break;
	case tBergModeRunning:
		ModeRunning(p_time);
		break;
	}
	float axis = (float) GetControlData(0)->m_d[0] * (1.0f / 127.0f);
	float turn = 0.0f;
	if (axis > 0.1f) {
		turn = 100.0f;
	} else if (axis < -0.1f) {
		turn = -100.0f;
	}
	m_body->SteerWalkerSkeletonByAngle(turn);
	m_body->MoveWalkerSkeleton(3.5f, 0);
	SetPosition(*m_body->GetPos(), 1);
	SetOrientation(*m_body->GetRot(), 1);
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
	if (p_state != tBergModeRunning) {
		InitModeStanding();
	} else {
		InitModeRunning();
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
	m_mode = tBergModeStanding;
}

// FUNCTION: LEGORACERS2 0x43e510
void cLegoBergRacer::ModeStanding(float p_time)
{
	sRawInput input = *GetControlData(0);
	if (input.m_buttons[1] & 1) {
		ChangeBergMode(10);
	}
	if (m_runBlend > 0.0f) {
		m_runBlend = m_runBlend - cLegoBergRacer::m_IdleToRunFade * p_time;
		if (m_runBlend < 0.0f) {
			m_runBlend = 0.0f;
		}
	}
	m_anim->SetManualParameters(0, 1.0f, 1.0f - m_runBlend, 0);
	m_anim->SetManualParameters(1, m_runScale, m_runBlend, 0);
}

// FUNCTION: LEGORACERS2 0x43e5b0
void cLegoBergRacer::InitModeRunning()
{
	m_mode = tBergModeRunning;
}

// FUNCTION: LEGORACERS2 0x43e5c0
void cLegoBergRacer::ModeRunning(float p_time)
{
	if (m_runBlend < 1.0f) {
		m_runBlend = cLegoBergRacer::m_IdleToRunFade * p_time + m_runBlend;
		if (m_runBlend > 1.0f) {
			m_runBlend = 1.0f;
		}
		m_anim->SetManualParameters(0, 1.0f, 1.0f - m_runBlend, 0);
	}
	sRawInput state = *GetControlData(0);
	if (state.m_bit1) {
		m_runScale = m_runScale - cLegoBergRacer::m_RunScaleAddition * 3.0f;
	} else if (state.m_bit0) {
		if (m_runScale < cLegoBergRacer::m_MaxRunScale) {
			m_runScale = cLegoBergRacer::m_RunScaleAddition + m_runScale;
			if (m_runScale > cLegoBergRacer::m_MaxRunScale) {
				m_runScale = cLegoBergRacer::m_MaxRunScale;
			}
		}
	} else {
		m_runScale = m_runScale - cLegoBergRacer::m_RunScaleAddition * 0.2f;
	}
	if (m_runScale < cLegoBergRacer::m_MinRunScale) {
		m_runScale = cLegoBergRacer::m_MinRunScale;
		ChangeBergMode(9);
	}
	m_anim->SetManualParameters(1, m_runScale, m_runBlend, 0);
	if (m_runScale > 0.1f) {
		m_body->ProcessFootsteps(1);
	}
}

// FUNCTION: LEGORACERS2 0x43e710 FOLDED
void cLegoBergRacer::SetOrientation(const Quaternion& p_rot, int p_update)
{
	m_body->SetRot(p_rot);
	if (p_update) {
		m_orientation.Quaternion::operator=(*m_body->GetRot());
		m_orientation *= m_tilt;
	}
}

// FUNCTION: LEGORACERS2 0x43e770
void cLegoBergRacer::SetupFootsteps()
{
	cBergBody* body = m_body;
	sSkelFootsteps* voice = body->FUN_inline_Voice();
	voice->m_on = 1;
	cPS2SoundInterface* sound = cSoundInterface::GetSoundSystem(1);
	String24* owner = &m_body->m_name;
	// static local at 0x56cfd8 (not a reccmp GLOBAL: D8)
	static sInitSoundEffect BergSound1("Thud", "game data\\sounds\\footstep\\grass07.vag", *owner);
	sound->SfxAddSound(&BergSound1, m_body, 0);
	voice->m_voices[0] = sound->SfxGetSound(m_body, &String24("Thud"));
	voice->m_numVoices = 1;
	voice->m_voices[0]->SetVol(0.5f, 0.5f);
	voice->m_voices[0]->SetPitch(1.0f);
	voice->m_voices[0]->SetFlags(0x80);
	voice->m_voices[0]->StopSound();
	voice->m_steps[0].m_unk0x04 = 1.0f;
	voice->m_steps[1].m_unk0x04 = 1.0f;
	voice->m_numSteps = 2;
	voice->m_steps[0].m_frame = 0;
	voice->m_steps[0].m_voiceIndex = 0;
	voice->m_steps[1].m_frame = 15.0f;
	voice->m_steps[1].m_voiceIndex = 0;
}

// FUNCTION: LEGORACERS2 0x43e980
void cLegoBergRacer::ShutdownFootsteps()
{
	cPS2SoundInterface* sound = cSoundInterface::GetSoundSystem(1);
	sound->SfxRemoveSound(m_body->FUN_inline_Voice()->m_voices[0]);
}

// FUNCTION: LEGORACERS2 0x43e9b0
Vector* cLegoBergRacer::GetLastGroundContact()
{
	return &m_body->m_lastGroundContact;
}

// FUNCTION: LEGORACERS2 0x43e9c0
Vector* cLegoBergRacer::GetSurfaceNormal()
{
	return &m_body->m_surfaceNormal;
}

// FUNCTION: LEGORACERS2 0x446640 FOLDED
void cLegoBergRacer::SetPosition(const Vector& p_pos, int p_flag)
{
	m_body->SetPos(p_pos);
	if (p_flag) {
		Vector* dst = &m_position;
		Vector* pos = m_body->GetPos();
		*dst = *pos;
		dst->m_x = m_positionOffset.m_x + dst->m_x;
		dst->m_y = m_positionOffset.m_y + dst->m_y;
		dst->m_z = m_positionOffset.m_z + dst->m_z;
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
