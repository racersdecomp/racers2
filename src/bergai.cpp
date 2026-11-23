#include "speedconv.h"
#include "bergai.h"
#include "descinit.h"
#include "maths.h"

// Static initialisers of this unit: 0x43ddd0/0x43dde0 (2 pi, from maths.h), 0x43ddf0/0x43de00
// ("noname"), 0x43de10/0x43de20, 0x43de40/0x43de50, 0x43de70/0x43de80, 0x43dea0/0x43deb0 (the
// derived constants below), 0x43ded0/0x43dee0 (the Berg's description BergInitSkel, descinit.h).

// This unit's copy of the shared header's "noname" name (the PS2 header static NoName).
// GLOBAL: LEGORACERS2 0x56cfc0
static String24 g_noName = String24("noname");

// Per-unit constants (loaded from this unit's .rdata, not folded).
// GLOBAL: LEGORACERS2 0x542294
static const float g_half = 0.5f;
// The object's own name, an array of this unit (the pooled literal belongs to aicontroller.cpp, D14).
// GLOBAL: LEGORACERS2 0x542298
char g_unk0x542298[] = "cBergAIObject";
// GLOBAL: LEGORACERS2 0x56cfac
static float g_invHalf = 1.0f / g_half; // 0x56cfac
// GLOBAL: LEGORACERS2 0x531304
const float g_unk0x531304 = 0.25f;
// GLOBAL: LEGORACERS2 0x56cfb4
static float g_invQuarter = 1.0f / g_unk0x531304; // 0x56cfb4
// GLOBAL: LEGORACERS2 0x531308
const float g_unk0x531308 = 0.8f;
static float g_unkBlend = g_unk0x531308 * 3.0f - g_unk0x531308; // 0x56cfb0
// GLOBAL: LEGORACERS2 0x53130c
const float g_unk0x53130c = 0.25f;
// GLOBAL: LEGORACERS2 0x56cfa8
static float g_invQuarter2 = 1.0f / g_unk0x53130c; // 0x56cfa8

// GLOBAL: LEGORACERS2 0x56cdb8
sBodyDescInit BergInitSkel = sBodyDescInit(
	sMobileDescInit(sObjectDescHeader(0, String24("BIG BERG RACER"), String24(g_unk0x553888)),
		sMobilePlaceInit(sDescPlacement(sDescVec3(0.0f, 0.0f, 0.0f), sDescQuat(sDescVec3(0.0f, 0.0f, 0.0f), 1.0f),
			0.8f, 0.1f, 0.0f), 1000.0f, sDescVec3(0.005f, 0.005f, 0.005f)),
		sDescFileName("game data\\animation\\theberg\\theberg.md2"), 1),
	sDescFileName("game data\\animation\\theberg\\theberg.bsb"),
	sDescFileName("game data\\animation\\theberg\\theberg.skn"));

// GLOBAL: LEGORACERS2 0x531310
const float g_unk0x531310 = 0.3f;
// GLOBAL: LEGORACERS2 0x531314
const float g_unk0x531314 = 1.1f;
// GLOBAL: LEGORACERS2 0x531318
const float g_unk0x531318 = 0.05f;
// GLOBAL: LEGORACERS2 0x53131c
const float g_unk0x53131c = 1.2f;

// FUNCTION: LEGORACERS2 0x43e0c0
cBergBody::cBergBody(sSkeletonDesc* p_desc) : cWalkerSkeleton(p_desc)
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
	if (!(m_flags & 0x800000)) {
		created = 1;
		m_body = new cBergBody((sSkeletonDesc*) &BergInitSkel);
		m_body->m_flags |= 0x400000;
		m_body->m_ai = this;
		SetupFootsteps();
	}
	m_body->InitialiseObject();
	m_unk0x1e8 = m_body;
	if (created == 1) {
		cRenderObject* instance = m_body->m_unk0x48;
		cModel* model = instance->m_unk0x08;
		instance->SetShadowable(1, (int) "game data\\common\\effects\\shadow\\mini_shadow.tga", 0);
		model->m_shadow->SetDimensions(model->m_bounds, 0.8f, 1.25f);
		model->m_shadow->SetNoOffset();
	}
	*(int*) ((char*) m_body + 0xf4) = m_unk0x60;
	unsigned int* flags = &m_body->m_flags;
	*flags = (*flags & 0xffe0dfff) | 0xc000;
	FUN_004b9850(m_body->cMobilePhysics::m_unk0x08);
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
	m_unk0x220 = g_unk0x531310;
	m_unk0x224 = 0.0f;
	m_unk0x214 = FUN_inline_Vec3(0.0f, 0.0f, 0.0f);
	m_body->InitialiseWalkingValues(0, 0);
	cLegoRacer::InitialiseObject();
	VTable0x70();
	m_body->m_unk0x48->SetFading(0);
}

// FUNCTION: LEGORACERS2 0x43e330
void cLegoBergRacer::ShutDownObject()
{
	cLegoRacer::ShutDownObject();
	((cBergBody*) m_unk0x1e8)->m_unk0x48->SetShadowable(0, 0, 1);
	m_body->ShutDownObject();
	ShutdownFootsteps();
	if (m_body) {
		delete m_body;
	}
}

// FUNCTION: LEGORACERS2 0x43e370
int cLegoBergRacer::VTable0x18(float p_time)
{
	int result = cLegoRacer::VTable0x18(p_time);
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
	VTable0x5c(((cUnk0x58Part*) ((char*) m_body + 0x58))->VTable0x14(), 1);
	VTable0x60(((cUnk0x58Part*) ((char*) m_body + 0x58))->VTable0x1c(), 1);
	return result;
}

// FUNCTION: LEGORACERS2 0x43e450
int cBergBody::VTable0x44(int p_a, int p_b)
{
	m_ai->ProcessNormalRacerCamera((cCamera*) p_a, (int*) p_b, 8.0f, 1.0f);
	return 1;
}

// FUNCTION: LEGORACERS2 0x43e480
void cLegoBergRacer::FUN_0043e480(int p_state)
{
	if (p_state != 10) {
		FUN_0043e500();
	} else {
		FUN_0043e5b0();
	}
}

// FUNCTION: LEGORACERS2 0x43e4a0
void cLegoBergRacer::VTable0x70()
{
	Quaternion rot = *VTable0x58();
	m_body->SetForwardDirFromQuat(&rot);
	ChangeCurrentMobile((cGeneralMobile*) m_unk0x1e8, (cGeneralMobile*) m_body);
	FUN_0043e500();
}

// FUNCTION: LEGORACERS2 0x43e500
void cLegoBergRacer::FUN_0043e500()
{
	m_unk0xdc = 9;
}

// FUNCTION: LEGORACERS2 0x43e510
void cLegoBergRacer::ModeStanding(float p_time)
{
	sAIInput input = *GetControlData(0);
	if (input.m_flags & 1) {
		FUN_0043e480(10);
	}
	if (m_unk0x224 > 0.0f) {
		m_unk0x224 = m_unk0x224 - g_unk0x53131c * p_time;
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
		m_unk0x224 = g_unk0x53131c * p_time + m_unk0x224;
		if (m_unk0x224 > 1.0f) {
			m_unk0x224 = 1.0f;
		}
		m_anim->SetManualParameters(0, 1.0f, 1.0f - m_unk0x224, 0);
	}
	unsigned int flags = *(unsigned int*) GetControlData(0);
	if (flags & 0x200) {
		m_unk0x220 = m_unk0x220 - g_unk0x531318 * 3.0f;
	} else if (flags & 0x100) {
		if (m_unk0x220 < g_unk0x531314) {
			m_unk0x220 = g_unk0x531318 + m_unk0x220;
			if (m_unk0x220 > g_unk0x531314) {
				m_unk0x220 = g_unk0x531314;
			}
		}
	} else {
		m_unk0x220 = m_unk0x220 - g_unk0x531318 * 0.2f;
	}
	if (m_unk0x220 < g_unk0x531310) {
		m_unk0x220 = g_unk0x531310;
		FUN_0043e480(9);
	}
	m_anim->SetManualParameters(1, m_unk0x220, m_unk0x224, 0);
	if (m_unk0x220 > 0.1f) {
		m_body->ProcessFootsteps(1);
	}
}

// FUNCTION: LEGORACERS2 0x43e710 FOLDED
void cLegoBergRacer::VTable0x60(Quaternion* p_rot, int p_update)
{
	((cUnk0x58Part*) ((char*) m_body + 0x58))->VTable0x24(p_rot);
	if (p_update) {
		(Quaternion&) m_unk0x158 = *((cUnk0x58Part*) ((char*) m_body + 0x58))->VTable0x1c();
		m_unk0x158.FUN_004a5500(m_unk0x13c);
	}
}

// FUNCTION: LEGORACERS2 0x43e770
void cLegoBergRacer::SetupFootsteps()
{
	cBergBody* body = m_body;
	sBergVoice* voice = body->FUN_inline_Voice();
	voice->m_unk0x00 = 1;
	cPS2SoundInterface* sound = FUN_004af2f0(1);
	String24* owner = &m_body->m_name;
	// static local at 0x56cfd8 (not a reccmp GLOBAL: D8)
	static sSoundDesc BergSound1("Thud", "game data\\sounds\\footstep\\grass07.vag", *owner);
	sound->VTable0x34(&BergSound1, m_body, 0);
	voice->m_voice = sound->VTable0x44(m_body, &String24("Thud"));
	voice->m_unk0x04 = 1;
	voice->m_voice->VTable0x18(0.5f, 0.5f);
	voice->m_voice->VTable0x1c(1.0f);
	voice->m_voice->VTable0x08(0x80);
	voice->m_voice->VTable0x38();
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
	cPS2SoundInterface* sound = FUN_004af2f0(1);
	sound->VTable0x3c(m_body->FUN_inline_Voice()->m_voice);
}

// FUNCTION: LEGORACERS2 0x43e9b0
void* cLegoBergRacer::FUN_0043e9b0()
{
	return (char*) m_body + 0x2dc;
}

// FUNCTION: LEGORACERS2 0x43e9c0
void* cLegoBergRacer::FUN_0043e9c0()
{
	return (char*) m_body + 0x2ac;
}

// FUNCTION: LEGORACERS2 0x446640 FOLDED
void cLegoBergRacer::VTable0x5c(Vector* p_pos, int p_flag)
{
	((cUnk0x58Part*) ((char*) m_body + 0x58))->VTable0x20(p_pos);
	if (p_flag) {
		Vector* dst = &m_unk0x14c;
		Vector* pos = ((cUnk0x58Part*) ((char*) m_body + 0x58))->VTable0x14();
		*dst = *pos;
		dst->m_x = m_unk0x130.m_x + dst->m_x;
		dst->m_y = m_unk0x130.m_y + dst->m_y;
		dst->m_z = m_unk0x130.m_z + dst->m_z;
	}
}
