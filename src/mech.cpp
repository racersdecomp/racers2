// match-only: this unit's 2 pi copy is named for its .bss place (rule D10): in the original it sits between
// SetupFootsteps' BlueSound2 and BlueSound6 (0x56e7e0); "DOUBLE_PI" hashes after BlueSound6.
// GLOBAL: LEGORACERS2 0x531690
static const float c_mechPi = 3.1415927f;
#define LR2_UNIT_PI c_mechPi
// GLOBAL: LEGORACERS2 0x56e7e0
static const float c_mechTau = c_mechPi * 2.0f;
#define LR2_UNIT_TWOPI c_mechTau
#include "speedconv.h"
#include "gamestatics.h"
#include "racestart.h"
#include "startlights.h"
#include "mech.h"
#include "descinit.h"

#include "eventnames.h"
#include "maths.h"

// match-only GUARD-PAD (rule D37): class-static declarations advance the unit's $S counter from 105 to 147, which
// puts SetupFootsteps' guard where the original has it (between NoName and BlueSound1, 0x56e918). Remove when real
// header declarations move the counter.
// FRAGILE: the pad size also decides a symbol-count tie (G10) in 0x446790 (100 vs 100*), so it must be re-picked
// when the headers mech.cpp includes change: size = n - 105 with n in 146 147 152 153 187 193 (guard bucket), then
// keep one that gives exact 100 (29 now: hsolve4 racestart.h StartLightRenderGroupIndex +1 G10 -> one pad static fewer; hsolve3: INV_INTERPOLATE_TIME + scAABBtree::TriList replaced 2; the PS2 class statics added by bss8 replaced 5 pads, hsolve2's 5 more:
// RewindFrameID and the 4 cGeneralMobileReplayChecker statics). TEMP-HEADER-PAD row in
// tools/header_pads.tsv.
struct sMechGuardPad {
	static int s_pad00, s_pad01, s_pad02, s_pad03, s_pad04, s_pad05, s_pad06, s_pad07;
	static int s_pad08, s_pad09, s_pad10, s_pad11, s_pad12, s_pad13, s_pad14, s_pad15;
	static int s_pad16, s_pad17, s_pad18, s_pad19, s_pad20, s_pad21, s_pad22, s_pad23;
	static int s_pad24, s_pad25, s_pad26, s_pad27, s_pad28;
};

// The mech's movement modes (m_unk0xdc; ChangeMechMode, PS2).
enum eMechMode {
	c_mechModeStanding = 6,
	c_mechModeRunning = 7,
	c_mechModeJumping = 8
};

// Unit 0x445bd0 - 0x447190. 0x445bd0 / 0x445be0 are the maths.h initialiser; the following 5-byte-thunk + initialiser
// pairs (0x445bf0 ... 0x445cd0) initialise the globals below, 0x445cd0 / 0x445ce0 the description of the body.

// The object's own name, an array of this unit (the pooled literal belongs to mechai.cpp, D14).
// GLOBAL: LEGORACERS2 0x542af0
char g_unk0x542af0[] = "cMechAIObject";

// GLOBAL: LEGORACERS2 0x5316a8
const float cLegoMechRacer::m_MinRunScale = 0.6f;

// GLOBAL: LEGORACERS2 0x5316ac
const float cLegoMechRacer::m_MaxRunScale = 1.3f;

// GLOBAL: LEGORACERS2 0x5316b0
const float cLegoMechRacer::m_RunScaleAddition = 0.05f;

// GLOBAL: LEGORACERS2 0x5316b4
const float cLegoMechRacer::m_IdleToRunFade = 1.2f;

// The description of the body: sMiniFigBodyDesc (skn, bsb, md2) with the object's name.
// GLOBAL: LEGORACERS2 0x56e2a0
sBodyDescInit g_unk0x56e2a0 = sBodyDescInit(
	sInitGeneralMobile(sInitCObject(sObjectFlags(0), &String24("BIG STOMPY MECH RACER"), &String24(g_unk0x553888)),
		sInitMobilePhysics(sPlacementDesc(Vector(0.0f, 0.0f, 0.0f), sDescQuat(Vector(0.0f, 0.0f, 0.0f), 1.0f),
			0.5f, 0.2f, 0), 2000.0f, MatDiag(0.005f, 0.005f, 0.005f)),
		sDescFileName("game data\\animation\\bluemech\\bluemech.md2"), 1),
	sDescFileName("game data\\animation\\bluemech\\bluemech.bsb"),
	sDescFileName("game data\\animation\\bluemech\\bluemech.skn"));

// FUNCTION: LEGORACERS2 0x445ec0
cMechBody::cMechBody(sSkeletonDesc* p_desc) : cWalkerSkeleton(*p_desc)
{
}

// FUNCTION: LEGORACERS2 0x445ef0
cLegoMechRacer::cLegoMechRacer(sObjectDesc* p_desc) : cLegoRacer(p_desc)
{
}

// FUNCTION: LEGORACERS2 0x445f30
int cLegoMechRacer::GetObjectSize()
{
	return sizeof(*this);
}

// FUNCTION: LEGORACERS2 0x445f40
void cLegoMechRacer::InitialiseObject()
{
	int created = 0;
	if (!(m_flags.FUN_inline_Bits() & 0x800000)) {
		created = 1;
		m_unk0x1f4 = new cMechBody((sSkeletonDesc*) &g_unk0x56e2a0);
		m_unk0x1f4->m_flags.m_bit22 = 1;
		m_unk0x1f4->m_unk0x39c = this;
		SetupFootsteps();
	}

	m_unk0x1f4->InitialiseObject();
	m_currentMobile = m_unk0x1f4;
	if (created == 1) {
		cModel* model = m_unk0x1f4->m_pRenderObject->m_pModel;
		m_unk0x1f4->m_pRenderObject->SetShadowable(1, "game data\\common\\effects\\shadow\\mini_shadow.tga", 0);
		model->m_shadow->SetDimensions(*model->m_bounds, 1.5f, 1.25f);
		model->m_shadow->SetNoOffset();
	}

	sObjectFlags& flags = m_unk0x1f4->m_flags; // UNSURE-REF: reference local reproduces original order; author intent unverified
	flags.FUN_inline_SetMask(0xffe0dfff, 0xc000);
	FUN_004b9850(m_unk0x1f4->cMobilePhysics::GetCollisionObject());
	m_unk0x90 = g_unk0x542af0;
	m_unk0x1f8 = m_unk0x1f4->m_unk0x1e4;
	m_unk0x1f8->m_mode = 1;
	m_unk0x1fc = m_unk0x1f8->FindAnimationID("IDLE_LOOP", 1);
	m_unk0x204 = m_unk0x1f8->FindAnimationID("SUPERRUN_LOOP", 1);
	m_unk0x1f8->InitAnimIDIntoSlot(m_unk0x1fc, 0);
	m_unk0x1f8->InitAnimIDIntoSlot(m_unk0x204, 1);
	m_unk0x1f8->SetManualParameters(0, 1.0f, 1.0f, 0);
	m_unk0x1f8->SetManualParameters(1, 1.0f, 0.0f, 0);
	m_unk0x220 = m_MinRunScale;
	m_unk0x224 = 0.0f;
	m_unk0x214 = FUN_inline_Vec3(0.0f, 0.0f, 0.0f);
	m_unk0x1f4->InitialiseWalkingValues(this, 1);
	cLegoRacer::InitialiseObject();
	if (CanHaveShield() == 1) {
		g_unk0x5543f8.AddToShieldAnimator(m_unk0x1f4->m_pRenderObject, 0);
	}

	m_unk0x1f4->m_pRenderObject->SetFading(0);
	SetDefaultMode();
}

// FUNCTION: LEGORACERS2 0x446180
void cLegoMechRacer::ShutDownObject()
{
	if (CanHaveShield() == 1) {
		g_unk0x5543f8.RemoveFromShieldAnimator(m_unk0x1f4->m_pRenderObject);
	}

	cLegoRacer::ShutDownObject();
	m_currentMobile->m_pRenderObject->SetShadowable(0, 0, 1);
	m_unk0x1f4->ShutDownObject();
	ShutdownFootsteps();
	if (m_unk0x1f4) {
		delete m_unk0x1f4;
	}
}

// FUNCTION: LEGORACERS2 0x4461e0
int cLegoMechRacer::UpdateObject(float p_time)
{
	int result = cLegoRacer::UpdateObject(p_time);
	if (CanHaveShield() == 1) {
		cRenderObject* model = m_unk0x1f4->m_pRenderObject;
		int id = (short) m_forcedMaterial;
		model->m_materialIndex = id;
		if (id == -1 && model->m_textureBlend.m_effect == -1) {
			model->m_flags &= ~0x10;
		}
		else {
			model->m_flags |= 0x10;
		}

		m_unk0x1f4->m_pRenderObject->SetForcedTexture(m_forcedTexture);
		m_unk0x1f4->m_pRenderObject->m_flags |= 0x20;
		if (m_unk0x1ac > 0.0f) {
			float fade = m_unk0x1b0; // float local: the orig passes it with fld / fstp [esp] (X6)
			g_unk0x5543f8.SetShieldAnimator(m_unk0x1f4->m_pRenderObject, fade);
		}
	}

	switch (m_unk0xdc) {
	case c_mechModeStanding:
		ModeStanding(p_time);
		break;
	case c_mechModeRunning:
		ModeRunning(p_time);
		break;
	case c_mechModeJumping:
		ModeJumping(p_time);
		break;
	}

	unsigned int bits = *(unsigned int*) GetControlData(0);
	int analog = ((signed char*) &bits)[2];
	float value = analog * 0.007874016f;
	float steer = 0.0f;
	if (value > 0.1f) {
		steer = 100.0f;
	}
	else if (value < -0.1f) {
		steer = -100.0f;
	}

	m_unk0x1f4->SteerWalkerSkeletonByAngle(steer);
	m_unk0x1f4->MoveWalkerSkeleton(1.0f, 0);
	return result;
}

// FUNCTION: LEGORACERS2 0x446350
int cMechBody::SpecialCameraControl(cCamera* p_camera, int& p_result)
{
	m_unk0x39c->ProcessNormalRacerCamera(p_camera, p_result, 20.0f, 1.0f);
	return 1;
}

// FUNCTION: LEGORACERS2 0x446380
void cLegoMechRacer::ChangeMechMode(int p_mode)
{
	switch (p_mode) {
	case c_mechModeStanding:
		InitModeStanding();
		break;
	case c_mechModeRunning:
		FUN_004464c0();
		break;
	case c_mechModeJumping:
		InitModeJumping();
		break;
	}
}

// FUNCTION: LEGORACERS2 0x4463b0
void cLegoMechRacer::SetDefaultMode()
{
	Quaternion rot = *GetOrientation();
	m_unk0x1f4->SetForwardDirFromQuat(rot);
	ChangeCurrentMobile((cGeneralMobile*) m_currentMobile, (cGeneralMobile*) m_unk0x1f4);
	InitModeStanding();
}

// FUNCTION: LEGORACERS2 0x446410
void cLegoMechRacer::InitModeStanding()
{
	m_unk0xdc = 6;
}

// FUNCTION: LEGORACERS2 0x446420
void cLegoMechRacer::ModeStanding(float p_time)
{
	sAIInput in = *GetControlData(0);
	if (in.m_bit0) {
		ChangeMechMode(7);
	}

	if (m_unk0x224 > 0.0f) {
		m_unk0x224 = m_unk0x224 - m_IdleToRunFade * p_time;
		if (m_unk0x224 < 0.0f) {
			m_unk0x224 = 0.0f;
		}
	}

	m_unk0x1f8->SetManualParameters(0, 1.0f, 1.0f - m_unk0x224, 0);
	m_unk0x1f8->SetManualParameters(1, m_unk0x220, m_unk0x224, 0);
}

// FUNCTION: LEGORACERS2 0x4464c0
void cLegoMechRacer::FUN_004464c0()
{
	m_unk0xdc = 7;
}

// FUNCTION: LEGORACERS2 0x4464d0
void cLegoMechRacer::ModeRunning(float p_time)
{
	if (m_unk0x224 < 1.0f) {
		m_unk0x224 = m_IdleToRunFade * p_time + m_unk0x224;
		if (m_unk0x224 > 1.0f) {
			m_unk0x224 = 1.0f;
		}

		m_unk0x1f8->SetManualParameters(0, 1.0f, 1.0f - m_unk0x224, 0);
	}

	unsigned int buttons = *(unsigned int*) GetControlData(0);
	if (buttons & 0x200) {
		m_unk0x220 = m_unk0x220 - m_RunScaleAddition * 3.0f;
	}
	else if (buttons & 0x100) {
		if (m_unk0x220 < m_MaxRunScale) {
			m_unk0x220 = m_RunScaleAddition + m_unk0x220;
			if (m_unk0x220 > m_MaxRunScale) {
				m_unk0x220 = m_MaxRunScale;
			}
		}
	}
	else {
		m_unk0x220 = m_unk0x220 - m_RunScaleAddition * 0.2f;
	}

	if (m_unk0x220 < m_MinRunScale) {
		m_unk0x220 = m_MinRunScale;
		ChangeMechMode(6);
	}

	m_unk0x1f8->SetManualParameters(1, m_unk0x220, m_unk0x224, 0);
	if (m_unk0x220 > 0.0f) {
		m_unk0x1f4->ProcessFootsteps(1);
	}
}

// FUNCTION: LEGORACERS2 0x446620
void cLegoMechRacer::InitModeJumping()
{
	m_unk0xdc = 8;
}

// FUNCTION: LEGORACERS2 0x446630
void cLegoMechRacer::SetIgnorePlayerInputs(int p_flag)
{
	SetIgnoreControllerInputs(p_flag);
}

// FUNCTION: LEGORACERS2 0x446640 FOLDED
void cLegoMechRacer::SetPosition(const Vector& p_pos, int p_flag)
{
	m_unk0x1f4->SetPos(p_pos);
	if (p_flag) {
		Vector* dst = &m_position;
		Vector* pos = m_unk0x1f4->GetPos();
		*dst = *pos;
		dst->m_x = m_unk0x130.m_x + dst->m_x;
		dst->m_y = m_unk0x130.m_y + dst->m_y;
		dst->m_z = m_unk0x130.m_z + dst->m_z;
	}
}

// 0x43e710 (the code is identical to the 0x43e0e0 class's, which the linker folded: not annotated here)
// FUNCTION: LEGORACERS2 0x43e710 FOLDED
void cLegoMechRacer::SetOrientation(const Quaternion& p_rot, int p_flag)
{
	m_unk0x1f4->SetRot(p_rot);
	if (p_flag) {
		Quaternion* dst = &m_orientation;
		Quaternion* rot = m_unk0x1f4->GetRot();
		*dst = *rot;
		*dst *= m_tilt;
	}
}

// FUNCTION: LEGORACERS2 0x4466b0
void cLegoMechRacer::HitRacerWithWeapon(int p_a, float p_b, void* p_c)
{
	TriggerShield(5.0f);
}

// FUNCTION: LEGORACERS2 0x4466c0
void cMechBody::ProcessMessage(String24& p_name, void* p_data)
{
	cLegoRacer* driver = m_unk0x2a4;
	if (driver && driver->m_unk0x64 == 2) {
		if (p_name.FUN_inline_Equals(&g_hitByCorkScrew)) {
			driver->HitRacerWithWeapon(4, 255.0f, 0);
		}

		if (p_name.FUN_inline_Equals(&g_hitBySlizer)) {
			m_unk0x2a4->HitRacerWithWeapon(5, 0.0f, 0);
			((cLegoWeapon*) p_data)->DeactivateWeapon();
		}

		if (p_name.FUN_inline_Equals(&LRMSG_HitByBloodhound)) {
			m_unk0x2a4->HitRacerWithWeapon(3, 170.0f, 0);
		}
	}
}

// FUNCTION: LEGORACERS2 0x446790
void cLegoMechRacer::SetupFootsteps()
{
	cMechBody* body = m_unk0x1f4; // same local as ShutdownFootsteps
	float volume = 0.5f;          // as in cLegoMiniFig::SetupLegodudeFootsteps
	int numVoices = 6;
	sSkelFootsteps* steps = &body->m_footsteps;
	steps->m_on = 1;
	cPS2SoundInterface* sound = cSoundInterface::GetSoundSystem(1);
	String24* owner = &m_unk0x1f4->m_name;
	static sInitSoundEffect BlueSound1("Thud", "game data\\sounds\\mars\\bluemech\\foot.vag", *owner);
	static sInitSoundEffect BlueSound2("Piston", "game data\\sounds\\mars\\bluemech\\pressure.vag", *owner);
	static sInitSoundEffect BlueSound3("Swivel", "game data\\sounds\\mars\\bluemech\\turner.vag", *owner);
	static sInitSoundEffect BlueSound4("Thud2", "game data\\sounds\\mars\\bluemech\\foot.vag", *owner);
	static sInitSoundEffect BlueSound5("Piston2", "game data\\sounds\\mars\\bluemech\\pressure.vag", *owner);
	static sInitSoundEffect BlueSound6("Swivel2", "game data\\sounds\\mars\\bluemech\\turner.vag", *owner);
	sound->SfxAddSound(&BlueSound1, m_unk0x1f4, 0);
	sound->SfxAddSound(&BlueSound2, m_unk0x1f4, 0);
	sound->SfxAddSound(&BlueSound3, m_unk0x1f4, 0);
	sound->SfxAddSound(&BlueSound4, m_unk0x1f4, 0);
	sound->SfxAddSound(&BlueSound5, m_unk0x1f4, 0);
	sound->SfxAddSound(&BlueSound6, m_unk0x1f4, 0);
	steps->m_voices[0] = sound->SfxGetSound(m_unk0x1f4, &String24("Thud"));
	steps->m_voices[1] = sound->SfxGetSound(m_unk0x1f4, &String24("Piston"));
	steps->m_voices[2] = sound->SfxGetSound(m_unk0x1f4, &String24("Swivel"));
	steps->m_voices[3] = sound->SfxGetSound(m_unk0x1f4, &String24("Thud2"));
	steps->m_voices[4] = sound->SfxGetSound(m_unk0x1f4, &String24("Piston2"));
	steps->m_voices[5] = sound->SfxGetSound(m_unk0x1f4, &String24("Swivel2"));
	steps->m_numVoices = numVoices;
	for (int i = 0; i < 6; i++) {
		steps->m_voices[i]->SetVol(volume, volume);
		steps->m_voices[i]->SetPitch(1.0f);
		steps->m_voices[i]->SetFlags(0x80);
		steps->m_voices[i]->StopSound();
	}

	steps->m_numSteps = 6;
	steps->m_steps[0].m_unk0x00 = 0.0f;
	steps->m_steps[0].m_unk0x08 = 0;
	steps->m_steps[0].m_unk0x04 = 8.0f;
	steps->m_steps[1].m_unk0x00 = 2.0f;
	steps->m_steps[1].m_unk0x08 = 1;
	steps->m_steps[1].m_unk0x04 = 0.0f;
	steps->m_steps[2].m_unk0x00 = 5.0f;
	steps->m_steps[2].m_unk0x08 = 2;
	steps->m_steps[2].m_unk0x04 = 0.0f;
	steps->m_steps[3].m_unk0x00 = 15.0f;
	steps->m_steps[3].m_unk0x08 = 3;
	steps->m_steps[3].m_unk0x04 = 8.0f;
	steps->m_steps[4].m_unk0x00 = 17.0f;
	steps->m_steps[4].m_unk0x08 = 4;
	steps->m_steps[4].m_unk0x04 = 0.0f;
	steps->m_steps[5].m_unk0x00 = 20.0f;
	steps->m_steps[5].m_unk0x08 = 5;
	steps->m_steps[5].m_unk0x04 = 0.0f;
}

// FUNCTION: LEGORACERS2 0x447120
void cLegoMechRacer::ShutdownFootsteps()
{
	cPS2SoundInterface* sound = cSoundInterface::GetSoundSystem(1);
	cMechBody* body = m_unk0x1f4;
	sSkelFootsteps* steps = &body->m_footsteps;
	sound->SfxRemoveSound(steps->m_voices[5]);
	sound->SfxRemoveSound(steps->m_voices[4]);
	sound->SfxRemoveSound(steps->m_voices[3]);
	sound->SfxRemoveSound(steps->m_voices[2]);
	sound->SfxRemoveSound(steps->m_voices[1]);
	sound->SfxRemoveSound(steps->m_voices[0]);
}

// Empty on PC (PS2 has a body); the linker shared it with the other empty `ret 4` functions.
// FUNCTION: LEGORACERS2 0x4ef550 FOLDED
void cLegoMechRacer::ModeJumping(float)
{
}

// FUNCTION: LEGORACERS2 0x4ef550 FOLDED
void cLegoMechRacer::TurboBoost(float p_a)
{
}

// FUNCTION: LEGORACERS2 0x4ef550 FOLDED
void cLegoMechRacer::StopPlayerMoving(int p_flag)
{
}

// FUNCTION: LEGORACERS2 0x479030 FOLDED
void cLegoMechRacer::KillPlayerMotion()
{
}
