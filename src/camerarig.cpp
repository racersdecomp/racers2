#include "speedconv.h"
#include "camerarig.h"

#include "maths.h"
#include "unk447190.h"
#include "skeleton.h"
#include "splineskeleton.h"
#include "objflags.h"
#include "carbuilderwheel.h"

// The player is the AI object (cLegoNormalRacer, unk447190.h).
inline void sCamOwner::HeadOverride(int p_a) { ((cSkeleton*) this)->HeadOverride(p_a); }
inline void cCamPlayer::SetModeStanding() { ((cLegoNormalRacer*) this)->SetModeStanding(); }
inline void sCamSub::PickExpression(int p_a) { ((cLegoMiniFig*) this)->PickExpression(p_a); }
#include "random.h"
#include "sharedchars.h"

// Unit 0x47bf90 - 0x47ca60. 0x47bf90 / 0x47bfa0 is the 2 pi initialiser pair; 0x47bfb0 / 0x47bfc0,
// 0x47bfd0 / 0x47bfe0, 0x47c000 / 0x47c010 and 0x47c030 / 0x47c040 are the jmp thunk + dynamic
// initialiser pairs of the globals below (compiler-generated, not annotated).

// The shared random float in [0, 1): the mantissa bits of a float in [1, 2) minus one.
static inline float FUN_inline_RandomB()
{
	cRandomFloat* r = &GetRandomWrapper()->m_float1;
	unsigned int seed = r->m_mul * r->m_seed + r->m_add;
	r->m_seed = seed;
	unsigned int bits = r->m_mask & seed;
	bits |= *(unsigned int*) &r->m_scale;
	return *(float*) &bits - 1.0f;
}

// The same with the multiplication operands the other way round.
static inline float FUN_inline_RandomA()
{
	cRandomFloat* r = &GetRandomWrapper()->m_float1;
	unsigned int seed = r->m_seed * r->m_mul + r->m_add;
	r->m_seed = seed;
	unsigned int bits = r->m_mask & seed;
	bits |= *(unsigned int*) &r->m_scale;
	return *(float*) &bits - 1.0f;
}

// Sets the fade level: p_value counts up for slot 1 and down for the other slot.
static inline void FUN_inline_SetFade(cUnk0x4c55f0* p_display, float p_value, int p_slot)
{
	p_display->SetManualBlend(p_slot == 1 ? p_value : 1.0f - p_value);
}

// GLOBAL: LEGORACERS2 0x572b40
String24 g_unk0x572b40 = String24("noname");

// GLOBAL: LEGORACERS2 0x547ad4
float g_unk0x547ad4 = 0.5f;

// GLOBAL: LEGORACERS2 0x5331b4
extern const float g_unk0x5331b4 = 0.25f;

// GLOBAL: LEGORACERS2 0x5331b8
extern const float g_unk0x5331b8 = 0.4f;

// GLOBAL: LEGORACERS2 0x572b34
float g_unk0x572b34 = 1.0f / g_unk0x547ad4;

// GLOBAL: LEGORACERS2 0x572b38
float g_unk0x572b38 = 1.0f / g_unk0x5331b4;

// GLOBAL: LEGORACERS2 0x572b30
float g_unk0x572b30 = 1.0f / g_unk0x5331b8;

// FUNCTION: LEGORACERS2 0x47c060
cScriptActor::cScriptActor() : m_owner(0), m_mode(0), m_nameA(), m_unk0x24(0), m_nameB()
{
}

// The description the rig builds for its camera object: the header and the two names of a
// cSplineSkeleton description, then three zeroed fields and a fourth one (0x70) that the
// constructor reads and the original leaves unset (0x74 bytes).
struct sRigCameraHead {
	sRigCameraHead(const sObjectFlags& p_flags, const String24& p_name, const String24& p_parentName)
		: m_flags(p_flags.FUN_inline_Bits()), m_name(p_name), m_parentName(p_parentName)
	{
	}

	unsigned int m_flags; // 0x00
	String24 m_name;       // 0x04
	String24 m_parentName; // 0x1c
};

struct sRigCameraDesc : public sRigCameraHead {
	sRigCameraDesc()
		: sRigCameraHead(sObjectFlags(1, 1, 0, 0, 0, 0, 0, 0, 0, 0), String24("NoName"), String24(g_unk0x553888)),
		  m_splineName(g_unk0x553888), m_targetName(g_unk0x553888)
	{
	}

	String24 m_splineName; // 0x34
	String24 m_targetName; // 0x4c
	int m_unk0x64;        // 0x64
	int m_unk0x68;        // 0x68
	int m_unk0x6c;        // 0x6c
	int m_unk0x70;        // 0x70 read by the constructor, not initialised in the original
};

// Create the camera object (a cSplineSkeleton with an empty description), mark it, get the shared
// character for the rig's mode and load the face textures of the character's group.
// FUNCTION: LEGORACERS2 0x47c090
void cScriptActor::Initialise()
{
	sRigCameraDesc desc;
	desc.m_unk0x64 = 0;
	desc.m_unk0x68 = 0;
	desc.m_unk0x6c = 0;

	cSplineSkeleton* camera = new cSplineSkeleton((sSplineSkeletonDesc*) &desc);
	m_camera = (cUnk0x4d62b0*) camera;
	camera->InitialiseObject();
	camera->m_flags |= 0x400000;
	((cUnk0x4d62b0*) camera)->m_unk0x9c &= ~2;
	if ((camera->m_flags & 4) != 4) {
		camera->m_flags |= 4;
	}

	if (m_mode) {
		m_owner = (sCamOwner*) cActorFactory::Instance()->NewActor(m_mode);
	}

	if (m_unk0x24) {
		m_unk0x08 = m_owner->m_unk0x39c;
		int group = m_unk0x08->m_unk0x84;
		cBodypartManager* db = g_unk0x554494;
		for (int i = 0; i < 8; i++) {
			db->CacheFace(group, i, 1);
		}
	}
}

// FUNCTION: LEGORACERS2 0x47c1f0
void cScriptActor::Shutdown()
{
	if (m_unk0x24) {
		int v = m_unk0x08->m_unk0x84;
		cBodypartManager* db = g_unk0x554494;

		if (db) {
			for (int i = 7; i >= 0; i--) {
				db->CacheFace(v, i, 0);
			}
		}
	}

	if (m_mode) {
		cActorFactory::Instance()->FUN_0047b670(m_mode);
	}

	m_camera->ShutDownObject();

	if (m_camera) {
		m_camera->VTable0x00(1);
	}

	m_camera = 0;
}

// FUNCTION: LEGORACERS2 0x47c260
void cScriptActor::SetSkeleton(sCamOwner* p_owner)
{
	m_owner = p_owner;
}

// FUNCTION: LEGORACERS2 0x47c270
void cScriptActor::FUN_0047c270()
{
	m_unk0x24 = 1;
}

// FUNCTION: LEGORACERS2 0x47c280
void cScriptActor::StartScript()
{
	if (m_mode == 7 || m_mode == 8) {
		SetupPodiumActor();
	}

	m_unk0x48 = 0;
	m_slot = 0;
	m_elapsed = 0.0f;
	m_state = 10;

	cUnk0x4c55f0* display = m_owner->m_display;
	display->m_mode = 1;
	display->InitAnimIntoSlot(m_nameA.m_name, 0);
	float rate0 = display->m_tracks[0]->m_speed;
	m_rate[0] = rate0;
	m_scale[0] = 1.0f;
	display->InitAnimIntoSlot(m_nameA.m_name, 1);
	float rate1 = display->m_tracks[1]->m_speed;
	m_rate[1] = rate1;
	m_scale[1] = 1.0f;
	float duration = FUN_inline_TrackInfo(display->m_tracks[0])->m_unk0x144;
	m_duration = duration;
	display->SetManualParameters(0, 1.0f, 0.0f, 0);
	display->SetManualParameters(1, 1.0f, 1.0f, 0);
	display->SetManualBlend(0.0f);
	display->SetAnimBlend(0.0f, 2);
	display->SetAnimBlend(0.0f, 3);
	m_owner->HeadOverride(0);
	m_following = 0;

	unsigned int& flags = m_camera->m_flags;

	if (flags & 4) {
		flags &= ~4;
	}
}

// FUNCTION: LEGORACERS2 0x47c370
void cScriptActor::EndScript()
{
	FUN_0047c930();

	cUnk0x4c55f0* display = m_owner->m_display;
	display->InitAnimIntoSlot(m_nameA.m_name, 0);
	display->InitAnimIntoSlot(m_nameA.m_name, 1);
	display->SetManualSpeed(0, m_rate[0]);
	display->SetManualSpeed(1, m_rate[1]);

	unsigned int& flags = m_camera->m_flags;

	if ((flags & 4) != 4) {
		flags |= 4;
	}
}

// FUNCTION: LEGORACERS2 0x47c3d0
void cScriptActor::Update(float p_dt)
{
	cUnk0x4c55f0* display = m_owner->m_display;
	m_owner->m_flags |= 0x4000;

	m_elapsed = p_dt + m_elapsed;

	if (m_elapsed < g_unk0x5331b8) {
		FUN_inline_SetFade(display, g_unk0x572b30 * m_elapsed, m_slot);
	} else if (m_elapsed < m_duration) {
		display->StopAnim(m_slot);

		if (m_unk0x48) {
			m_unk0x48 = 0;
			SetNextAnim(&m_nameB, m_unk0x40, m_unk0x44);
		}
	} else {
		SetNextAnim(&m_nameA, 1.0f, 3.4028235e38f);
	}

	display->SetManualSpeed(0, g_unk0x572b58 * m_scale[0]);
	display->SetManualSpeed(1, g_unk0x572b58 * m_scale[1]);

	int state = m_state;

	if (state != 10) {
		float st = p_dt + m_stateTime;
		m_stateTime = st;

		if (st < m_stateLength) {
			if (state == 8) {
				if (st > m_nextTime) {
					m_toggle = m_toggle == 0;
					int v = FUN_inline_RandomB() < 0.65f ? 1 : 6;

					m_unk0x08->PickExpression(m_toggle * v);

					if (m_toggle) {
						m_nextTime = FUN_inline_RandomA() * 0.2f + m_nextTime + 0.1f;
					} else {
						m_nextTime = FUN_inline_RandomB() * 0.2f + m_nextTime + 0.05f;
					}
				}
			} else if (state == 9 && st > m_nextTime) {
				m_toggle = m_toggle == 0;
				int v = FUN_inline_RandomA() < 0.65f ? 1 : 4;

				if (m_toggle) {
					v = 2;
				} else {
					v += 2;
				}

				m_unk0x08->PickExpression(v);

				if (m_toggle) {
					m_nextTime = FUN_inline_RandomA() * 0.2f + m_nextTime + 0.1f;
				} else {
					m_nextTime = FUN_inline_RandomB() * 0.2f + m_nextTime + 0.05f;
				}
			}
		} else {
			m_state = 10;
			m_unk0x08->PickExpression(0);
		}
	}

	if (m_following) {
		Quaternion* rot = m_target->FUN_GetRot();
		Vector v = m_offset;
		Matrix m;
		m.FUN_004a4d30(rot);
		v.FUN_004a4e00(m);
		v += *m_target->FUN_GetPos();
		m_owner->m_host.FUN_SetPos(&v);
		m_owner->m_host.FUN_SetRot(rot);
	}
}

// FUNCTION: LEGORACERS2 0x47c780
void cScriptActor::SetNextAnim(String24* p_name, float p_a, float p_b)
{
	if (m_elapsed < g_unk0x5331b8) {
		m_nameB = *p_name;
		m_unk0x40 = p_a;
		m_unk0x44 = p_b;
		m_unk0x48 = 1;
		return;
	}

	cUnk0x4c55f0* display = m_owner->m_display;
	display->InitAnimIntoSlot(p_name->m_name, m_slot);
	display->SetManualBlend(m_slot == 1 ? 1.0f : 0.0f);

	if (p_b == 0.0f) {
		m_duration = FUN_inline_TrackInfo(display->m_tracks[m_slot])->m_unk0x144 / p_a - g_unk0x5331b8;
	} else {
		m_duration = p_b;
	}

	m_elapsed = 0.0f;
	display->SetManualSpeed(m_slot, p_a);
	m_scale[m_slot] = p_a;
	m_slot = m_slot == 0;
}

// FUNCTION: LEGORACERS2 0x47c870
void cScriptActor::SetNextExpression(int p_state, float p_length)
{
	m_state = p_state;
	m_stateLength = p_length;
	m_stateTime = 0.0f;
	m_unk0x08 = m_owner->m_unk0x39c;

	if (p_state == 8 || p_state == 9) {
		m_toggle = 0;
		m_nextTime = FUN_inline_RandomA() * 0.2f + 0.1f;
		m_unk0x08->PickExpression(0);
		return;
	}

	m_unk0x08->PickExpression(p_state);
}

// FUNCTION: LEGORACERS2 0x47c900
void cScriptActor::StartMotion(int p_a)
{
	m_camera->FUN_004d64d0(p_a, m_owner);
	m_camera->FUN_004d6530();
	m_following = 0;
}

// FUNCTION: LEGORACERS2 0x47c930
void cScriptActor::FUN_0047c930()
{
	m_camera->FUN_004d65a0();
}

// FUNCTION: LEGORACERS2 0x47c940
void cScriptActor::FUN_0047c940(const Vector* p_pos)
{
	m_following = 0;
	FUN_0047c930();
	m_owner->m_host.FUN_SetPos(p_pos);
}

// FUNCTION: LEGORACERS2 0x47c970
void cScriptActor::SetOrientation(const Quaternion* p_rot)
{
	m_owner->m_host.FUN_SetRot(p_rot);

	Vector v;
	v.m_x = 0.0f;
	v.m_y = 0.0f;
	v.m_z = 1.0f;
	Matrix m;
	m.FUN_004a4d30(p_rot);
	v.FUN_004a4e00(m);
}

// FUNCTION: LEGORACERS2 0x47c9c0
void cScriptActor::FUN_0047c9c0(cCamTarget* p_target, const Vector* p_offset)
{
	m_target = p_target;
	m_offset = *p_offset;
	m_following = 1;
	FUN_0047c930();
}

// FUNCTION: LEGORACERS2 0x47ca00
void cScriptActor::SetupPodiumActor()
{
	sCamParams* params = gpRaceData;
	int want = (m_mode != 7) + 2;
	int count = params->m_count;

	for (int i = 0; i < count; i++) {
		cCamPlayer* player = params->m_camPlayers[i];

		if (player->m_info->m_unk0x3c == want) {
			m_owner = player->m_sub->m_owner;
			player->SetModeStanding();
			return;
		}
	}
}
