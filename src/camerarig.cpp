#include "speedconv.h"
#include "gamestatics.h"
#include "camerarig.h"

#include "maths.h"
#include "unk447190.h"
#include "skeleton.h"
#include "splineskeleton.h"
#include "objflags.h"
#include "carbuilderwheel.h"
#include "mobilebody.h"
#include "anmcache.h"

// The player is the AI object (cLegoNormalRacer, unk447190.h).

#include "random.h"
#include "sharedchars.h"
#include "checkpoint.h"
#include "chardb.h"

// Unit 0x47bf90 - 0x47ca60. 0x47bf90 / 0x47bfa0 is the 2 pi initialiser pair; 0x47bfb0 / 0x47bfc0,
// 0x47bfd0 / 0x47bfe0, 0x47c000 / 0x47c010 and 0x47c030 / 0x47c040 are the jmp thunk + dynamic
// initialiser pairs of the globals below (compiler-generated, not annotated).

// Sets the fade level: p_value counts up for slot 1 and down for the other slot.
static inline void SetRigFade(cAnimMaster* p_display, float p_value, int p_slot)
{
	p_display->SetManualBlend(p_slot == 1 ? p_value : 1.0f - p_value);
}

// UNSURE-NAME
// GLOBAL: LEGORACERS2 0x5331b8
extern const float g_rigFadeTime = 0.4f;

// UNSURE-NAME
// GLOBAL: LEGORACERS2 0x572b30
float g_rigFadeRate = 1.0f / g_rigFadeTime;

// GLOBAL: LEGORACERS2 0x572b58
float cScriptActor::m_Speed;

// FUNCTION: LEGORACERS2 0x47c060
cScriptActor::cScriptActor() : m_owner(0), m_mode(0), m_nameA(), m_faceTexturesRequired(0), m_nameB()
{
}

// The description the rig builds for its camera object: the header and the two names of a
// cSplineSkeleton description, then three zeroed fields and a fourth one (0x70) that the
// constructor reads and the original leaves unset (0x74 bytes).

struct sRigCameraDesc : public sInitCObject {
	sRigCameraDesc()
		: sInitCObject(cObjectControl(1, 1, 0, 0, 0, 0, 0, 0, 0, 0), &String24("NoName"), &String24(g_emptyName)),
		  m_splineName(g_emptyName), m_targetName(g_emptyName)
	{
	}

	String24 m_splineName; // 0x34
	String24 m_targetName; // 0x4c
	float m_unk0x64;      // 0x64 orientation quaternion x, y, z (float zero stores: rule CR1)
	float m_unk0x68;      // 0x68
	float m_unk0x6c;      // 0x6c
	int m_unk0x70;        // 0x70 w: read by the constructor, not initialised in the original
};

// Create the camera object (a cSplineSkeleton with an empty description), mark it, get the shared
// character for the rig's mode and load the face textures of the character's group.
// FUNCTION: LEGORACERS2 0x47c090
void cScriptActor::Initialise()
{
	sRigCameraDesc desc;
	desc.m_unk0x64 = 0.0f;
	desc.m_unk0x68 = 0.0f;
	desc.m_unk0x6c = 0.0f;

	cSplineSkeleton* camera = new cSplineSkeleton((sSplineSkeletonDesc*) &desc);
	m_camera = camera;
	camera->InitialiseObject();
	camera->GetControl().SetNoAutoDelete(1);
	// Through a pointer to the field: the original reloads m_flags after this store (may-alias edge).
	unsigned int* state = &camera->m_unk0x9c;
	*state &= ~2;
	camera->GetControl().SetUpdateSleep(1);

	if (m_mode) {
		m_owner = cActorFactory::Instance()->NewActor(m_mode);
	}

	if (m_faceTexturesRequired) {
		m_nextExpression = ((cLegoSkeleton*) m_owner)->m_unk0x39c;
		int group = m_nextExpression->m_unk0x84;
		cBodypartManager* db = gTheGameManager.m_pBodypartManager;
		for (int i = 0; i < 8; i++) {
			db->CacheFace(group, i, 1);
		}
	}
}

// FUNCTION: LEGORACERS2 0x47c1f0
void cScriptActor::Shutdown()
{
	if (m_faceTexturesRequired) {
		int faceId = m_nextExpression->m_unk0x84;
		cBodypartManager* bodyParts = gTheGameManager.m_pBodypartManager;

		if (bodyParts) {
			for (int i = 7; i >= 0; i--) {
				bodyParts->CacheFace(faceId, i, 0);
			}
		}
	}

	if (m_mode) {
		cActorFactory::Instance()->DeleteActor(m_mode);
	}

	m_camera->ShutDownObject();

	delete m_camera;

	m_camera = 0;
}

// FUNCTION: LEGORACERS2 0x47c260
void cScriptActor::SetSkeleton(cSkeleton* p_owner)
{
	m_owner = p_owner;
}

// FUNCTION: LEGORACERS2 0x47c270
void cScriptActor::SetFaceTexturesRequired()
{
	m_faceTexturesRequired = 1;
}

// FUNCTION: LEGORACERS2 0x47c280
void cScriptActor::StartScript()
{
	if (m_mode == tActorSecondPlace || m_mode == tActorThirdPlace) {
		SetupPodiumActor();
	}

	m_animPending = 0;
	m_slot = 0;
	m_elapsed = 0.0f;
	m_state = tExpressionNone;

	cAnimMaster* display = m_owner->m_unk0x1e4;
	display->m_mode = 1;
	display->InitAnimIntoSlot(m_nameA.m_name, 0);
	float rate0 = display->m_tracks[0]->m_speed;
	m_rate[0] = rate0;
	m_scale[0] = 1.0f;
	display->InitAnimIntoSlot(m_nameA.m_name, 1);
	float rate1 = display->m_tracks[1]->m_speed;
	m_rate[1] = rate1;
	m_scale[1] = 1.0f;
	float duration = display->m_tracks[0]->m_entry->m_unk0x144;
	m_duration = duration;
	display->SetManualParameters(0, 1.0f, 0.0f, 0);
	display->SetManualParameters(1, 1.0f, 1.0f, 0);
	display->SetManualBlend(0.0f);
	display->SetAnimBlend(0.0f, 2);
	display->SetAnimBlend(0.0f, 3);
	m_owner->HeadOverride(0);
	m_following = 0;

	m_camera->GetControl().SetUpdateSleep(0);
}

// FUNCTION: LEGORACERS2 0x47c370
void cScriptActor::EndScript()
{
	StopMotion();

	cAnimMaster* display = m_owner->m_unk0x1e4;
	display->InitAnimIntoSlot(m_nameA.m_name, 0);
	display->InitAnimIntoSlot(m_nameA.m_name, 1);
	display->SetManualSpeed(0, m_rate[0]);
	display->SetManualSpeed(1, m_rate[1]);

	m_camera->GetControl().SetUpdateSleep(1);
}

// FUNCTION: LEGORACERS2 0x47c3d0
void cScriptActor::Update(float p_dt)
{
	cAnimMaster* display = m_owner->m_unk0x1e4;
	m_owner->m_skeletonDisplayOff |= 0x4000;

	m_elapsed = p_dt + m_elapsed;

	if (m_elapsed < g_rigFadeTime) {
		SetRigFade(display, g_rigFadeRate * m_elapsed, m_slot);
	} else if (m_elapsed < m_duration) {
		display->StopAnim(m_slot);

		if (m_animPending) {
			m_animPending = 0;
			SetNextAnim(m_nameB, m_nextSpeed, m_nextDuration);
		}
	} else {
		SetNextAnim(m_nameA, 1.0f, 3.4028235e38f);
	}

	display->SetManualSpeed(0, cScriptActor::m_Speed * m_scale[0]);
	display->SetManualSpeed(1, cScriptActor::m_Speed * m_scale[1]);

	if (m_state != tExpressionNone) {
		float st = p_dt + m_stateTime;
		m_stateTime = st;

		if (st < m_stateLength) {
			if (m_state == tExpressionTalk) {
				if (st > m_nextTime) {
					m_toggle = m_toggle == 0;
					cRandqfloat* rf = &cRandom::GetRandomWrapper()->m_float1;
					float r = rf->FUN_inline_Next01();
					int v = r < 0.65f ? tExpressionHappy2 : tExpressionSurprised1;

					m_nextExpression->PickExpression(m_toggle * v);

					if (m_toggle) {
						m_nextTime = cRandom::GetRandomWrapper()->m_float1.GetScaledRand(0.2f) + m_nextTime + 0.1f;
					} else {
						m_nextTime = cRandom::GetRandomWrapper()->m_float1.GetScaledRand(0.2f) + m_nextTime + 0.05f;
					}
				}
			} else if (m_state == tExpressionTalkSad && st > m_nextTime) {
				m_toggle = m_toggle == 0;
				cRandqfloat* rf = &cRandom::GetRandomWrapper()->m_float1;
				int v = rf->FUN_inline_Next01() < 0.65f ? 1 : 4;

				if (m_toggle) {
					v = tExpressionSad1;
				} else {
					v += 2;
				}

				m_nextExpression->PickExpression(v);

				if (m_toggle) {
					rf = &cRandom::GetRandomWrapper()->m_float1;
					m_nextTime = rf->FUN_inline_Next01() * 0.2f + m_nextTime + 0.1f;
				} else {
					m_nextTime = cRandom::GetRandomWrapper()->m_float1.GetScaledRand(0.2f) + m_nextTime + 0.05f;
				}
			}
		} else {
			m_state = tExpressionNone;
			m_nextExpression->PickExpression(tExpressionHappy1);
		}
	}

	if (m_following) {
		Quaternion* rot = m_target->GetRot();
		Vector v = m_offset;
		Matrix m;
		m = *rot;
		v *= m;
		const Vector* pos = m_target->GetPos();
		v += *pos;
		m_owner->SetPos(v);
		m_owner->SetRot(*rot);
	}
}

// FUNCTION: LEGORACERS2 0x47c780
void cScriptActor::SetNextAnim(String24& p_name, float p_speed, float p_duration)
{
	if (m_elapsed < g_rigFadeTime) {
		m_nameB = p_name;
		m_nextSpeed = p_speed;
		m_nextDuration = p_duration;
		m_animPending = 1;
		return;
	}

	cAnimMaster* display = m_owner->m_unk0x1e4;
	display->InitAnimIntoSlot(p_name.m_name, m_slot);
	display->SetManualBlend(m_slot == 1 ? 1.0f : 0.0f);

	if (p_duration == 0.0f) {
		m_duration = display->m_tracks[m_slot]->m_entry->m_unk0x144 / p_speed - g_rigFadeTime;
	} else {
		m_duration = p_duration;
	}

	m_elapsed = 0.0f;
	display->SetManualSpeed(m_slot, p_speed);
	m_scale[m_slot] = p_speed;
	m_slot = m_slot == 0;
}

// FUNCTION: LEGORACERS2 0x47c870
void cScriptActor::SetNextExpression(int p_state, float p_length)
{
	m_state = p_state;
	m_stateLength = p_length;
	m_stateTime = 0.0f;
	m_nextExpression = ((cLegoSkeleton*) m_owner)->m_unk0x39c;

	if (p_state == tExpressionTalk || p_state == tExpressionTalkSad) {
		m_toggle = 0;
		m_nextTime = cRandom::GetRandomWrapper()->m_float1.FUN_inline_Next01() * 0.2f + 0.1f;
		m_nextExpression->PickExpression(tExpressionHappy1);
		return;
	}

	m_nextExpression->PickExpression(p_state);
}

// FUNCTION: LEGORACERS2 0x47c900
void cScriptActor::StartMotion(cSpline* p_spline)
{
	m_camera->SetSplineAndSkeleton(p_spline, m_owner);
	m_camera->StartMotion();
	m_following = 0;
}

// FUNCTION: LEGORACERS2 0x47c930
void cScriptActor::StopMotion()
{
	m_camera->StopMotion();
}

// FUNCTION: LEGORACERS2 0x47c940
void cScriptActor::SetPosition(const Vector& p_pos)
{
	m_following = 0;
	StopMotion();
	m_owner->SetPos(p_pos);
}

// FUNCTION: LEGORACERS2 0x47c970
void cScriptActor::SetOrientation(const Quaternion& p_rot)
{
	m_owner->SetRot(p_rot);

	Vector forward;
	forward.m_x = 0.0f;
	forward.m_y = 0.0f;
	forward.m_z = 1.0f;
	Matrix matrix;
	matrix = p_rot;
	forward *= matrix;
}

// FUNCTION: LEGORACERS2 0x47c9c0
void cScriptActor::LinkToMobile(const cMobilePhysics* p_target, const Vector& p_offset)
{
	m_target = p_target;
	m_offset = p_offset;
	m_following = 1;
	StopMotion();
}

// FUNCTION: LEGORACERS2 0x47ca00
void cScriptActor::SetupPodiumActor()
{
	sRaceData* params = gpRaceData;
	int want = (m_mode != tActorSecondPlace) + 2;
	int count = params->m_numberOfRacers;

	for (int i = 0; i < count; i++) {
		cLegoNormalRacer* player = (cLegoNormalRacer*) params->m_pRacer[i];

		if (player->m_unk0x120->GetRacePosition() == want) {
			m_owner = player->m_unk0x1f4->m_unk0x64;
			player->SetModeStanding();
			return;
		}
	}
}
