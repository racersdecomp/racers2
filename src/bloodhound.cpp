#include "speedconv.h"
#include "bloodhound.h"
#include "mathmacros.h"

#include "collisiongrid.h"
#include "flare.h"
#include "gamestatics.h"
#include "terrain.h"
#include "startlights.h"
#include "descinit.h"
#include "objflags.h"
#include "racemanager.h"
#include "terrain2.h"
#include "aicontroller.h"
#include "random.h"
#include "eventnames.h"
#include "soundmanager.h"
#include "checkpoint.h"

#include <math.h>

// Unit 0x4815b0 - 0x483540: the bloodhound weapon. The 2 pi initialiser is 0x4815a0/0x4815b0 (maths.h);
// 0x4815c0/0x4815d0 and 0x4815e0 - 0x481630 are the statics of gamestatics.h (a name and two
// divisions); every global initialiser below has its own jmp thunk. 0x4820a0 - 0x4820f0 are the
// atexit destructors of the static sound descriptions in InitialiseObject. 0x483510 and 0x483520 are
// the compiler's this-adjusting thunks for slots 11 and 12 of the cMobilePhysics vtable.

// The mobile body of a racer (cLegoRacer::m_unk0x1e8 is typed cObject*).
static inline cGeneralMobile* FUN_inline_Mobile(cLegoRacer* p_racer)
{
	return (cGeneralMobile*) p_racer->GetCurrentMobile();
}

// GLOBAL: LEGORACERS2 0x53356c
const float cWeaponBloodhound::m_LaunchTime = 1.2f; // PS2 name
// GLOBAL: LEGORACERS2 0x533570
const float cWeaponBloodhound::m_LaunchStartVel = 4.5f;
// GLOBAL: LEGORACERS2 0x533574
const float cWeaponBloodhound::m_MaxEngineFlare = 1.0f;
// GLOBAL: LEGORACERS2 0x533578
const float cWeaponBloodhound::m_MaxFlyTime = 45.0f;
// GLOBAL: LEGORACERS2 0x53357c
const float cWeaponBloodhound::m_MaxSpeed = 90.0f;
// GLOBAL: LEGORACERS2 0x533580
const float cWeaponBloodhound::m_MinSpeed = 10.0f;
// GLOBAL: LEGORACERS2 0x533584
const float cWeaponBloodhound::m_AccelVal = 15.0f;
// GLOBAL: LEGORACERS2 0x533588
const float cWeaponBloodhound::m_StrikeRangeSQ = 2500.0f;
// GLOBAL: LEGORACERS2 0x53358c
const float cWeaponBloodhound::m_MinFlyTime = 2.0f;
// GLOBAL: LEGORACERS2 0x533648
const float g_unk0x533648 = 0.28f;

// GLOBAL: LEGORACERS2 0x573228
float cWeaponBloodhound::m_LaunchVelStep = -(cWeaponBloodhound::m_LaunchStartVel / cWeaponBloodhound::m_LaunchTime);

// GLOBAL: LEGORACERS2 0x573790
float cWeaponBloodhound::m_FlareStartTime = cWeaponBloodhound::m_LaunchTime - 1.0f;

// The exhaust's offset from the missile.
// GLOBAL: LEGORACERS2 0x5736f8
const Vector cWeaponBloodhound::m_FlareOffset = Vector(0.0f, 0.3f, -2.2f);

// The exhaust's colour: a constructed object (the initialiser at 0x481740 stores it).
// GLOBAL: LEGORACERS2 0x5737b4
sBhStaticColour cWeaponBloodhound::m_EngineColour = sBhStaticColour(0xfff88328);

// Description of the weapon object ("Weapon slizer": the name was copied from the slizer disk's).
// GLOBAL: LEGORACERS2 0x573580
sWeaponDescInit g_unk0x573580 = sWeaponDescInit(sInitGeneralMobile(sInitCObject(cObjectControl(1, 1, 0, 0, 0, 0, 0, 0, 0, 0), &String24("NoName"), &String24(g_unk0x553888)),
	sInitMobilePhysics(sPlacementDesc(Vector(0.0f, 0.0f, 0.0f), sDescQuat(Vector(0.0f, 0.0f, 0.0f), 1.0f),
		0.5f, 0.5f, 0), 1.0f, MatDiag(1.0f, 1.0f, 1.0f)),
	sFileName("game data\\common\\weapons\\bloodhound\\models\\bloodhound_weapon.md2"), 0), "Weapon slizer");

// Cosine and sine of the two turn limits (4 and 8 degrees), set by the constructor.
// GLOBAL: LEGORACERS2 0x5737b8
float cWeaponBloodhound::m_BestAngleDot;
// GLOBAL: LEGORACERS2 0x5737bc
float cWeaponBloodhound::m_BestAngleRemainder;
// GLOBAL: LEGORACERS2 0x5737c0
float cWeaponBloodhound::m_FastAngleDot;
// GLOBAL: LEGORACERS2 0x5737c4
float cWeaponBloodhound::m_FastAngleRemainder;

// The frame time scale (engine global).

// FUNCTION: LEGORACERS2 0x481910
cWeaponBloodhound::cWeaponBloodhound(sGeneralMobileDesc* p_desc) : cWeapon(p_desc)
{
	m_unk0x180 = 3;
	float radian = g_pi * 0.0055555557f;
	cWeaponBloodhound::m_BestAngleDot = cosf(radian * 4.0f);
	cWeaponBloodhound::m_BestAngleRemainder = sqrtf(1.0f - cWeaponBloodhound::m_BestAngleDot * cWeaponBloodhound::m_BestAngleDot);
	cWeaponBloodhound::m_FastAngleDot = cosf(radian * 8.0f);
	cWeaponBloodhound::m_FastAngleRemainder = sqrtf(1.0f - cWeaponBloodhound::m_FastAngleDot * cWeaponBloodhound::m_FastAngleDot);
}

// FUNCTION: LEGORACERS2 0x4819f0
void cWeaponBloodhound::InitialiseObject()
{
	int i;
	int fresh = 0;
	if (!(m_flags.FUN_inline_Bits() & 0x800000)) {
		fresh = 1;
		char texture[] = "game data\\common\\textures\\bh_engburst_01.tga";
		for (i = 0; i < 3; i++) {
			texture[39] = (char) ('1' + i);
			m_unk0x4b8[i] = gpRenderer->LoadTexture(texture, 0, -1, 1, 1);
		}
		cPS2SoundInterface* sm = cSoundInterface::GetSoundSystem(1);
		String24 launchName("Launch");
		String24 flyName("FlyLoop");
		String24 explodeName("Explode");
		static sFileName launchFile("Game Data\\sounds\\weapons\\csfire.vag");
		static sFileName flyFile("Game Data\\sounds\\weapons\\loops\\bhfirelp.vag");
		static sFileName explodeFile("Game Data\\sounds\\weapons\\bhhit.vag");
		static sInitSoundEffect launchDesc(launchName, launchFile, m_name);
		static sInitSoundEffect flyDesc(flyName, flyFile, m_name);
		static sInitSoundEffect explodeDesc(explodeName, explodeFile, m_name);
		sm->SfxAddSound((sInitSoundEffect*) &launchDesc, this, 0);
		sm->SfxAddSound((sInitSoundEffect*) &flyDesc, this, 0);
		sm->SfxAddSound((sInitSoundEffect*) &explodeDesc, this, 0);
		m_unk0x4e4 = sm->SfxGetSound(this, &launchName);
		m_unk0x4e4->SetVol(1.0f, 1.0f);
		m_unk0x4e4->SetPitch(1.0f);
		m_unk0x4e4->SetFlags(0x1c0);
		m_unk0x4e4->StopSound();
		m_unk0x4e8 = sm->SfxGetSound(this, &flyName);
		m_unk0x4e8->SetVol(1.0f, 1.0f);
		m_unk0x4e8->SetPitch(1.0f);
		m_unk0x4e8->SetFlags(0x5c0);
		m_unk0x4e8->StopSound();
		m_unk0x4ec = sm->SfxGetSound(this, &explodeName);
		m_unk0x4ec->SetVol(1.0f, 1.0f);
		m_unk0x4ec->SetPitch(1.0f);
		m_unk0x4ec->SetFlags(0x1c0);
		m_unk0x4ec->StopSound();
	}
	cWeapon::InitialiseObject();
	if (fresh == 1) {
		m_pRenderObject->SetShadowable(1, 0, 0);
		cModel* model = m_pRenderObject->m_pModel;
		model->m_shadow->SetDimensions(*model->m_bounds, 1.3f, 1.3f);
	}
	m_flags.FUN_inline_SetFlagNotify(8);
	m_flags.FUN_inline_SetFlag(4);
	m_flags.FUN_inline_SetFlag(2);
	float angle = 0.0f;
	float step = (g_pi + g_pi) * 0.125f;
	for (i = 0; i < 8; i++) {
		float cosA = cosf(angle) * g_unk0x533648;
		m_unk0x1b4[i] = cosA;
		m_unk0x194[i] = cosA;
		angle += step;
	}
	unsigned char byte = (unsigned char) FloatToInt(255.0f);
	unsigned char bytes[4];
	bytes[3] = byte;
	bytes[0] = byte;
	bytes[1] = byte;
	bytes[2] = byte;
	unsigned int colour = *(unsigned int*) bytes;
	sVec2 uv0(0.0f, 1.0f);
	sVec2 uv1(1.0f, 1.0f);
	sVec2 uv2(1.0f, 0.0f);
	for (i = 0; i < 8; i++) {
		sBhQuad* quad = &m_unk0x1f8[i];
		quad->m_v[0].m_uv = uv0;
		quad->m_v[1].m_uv = uv1;
		quad->m_v[2].m_uv = uv2;
		quad->m_unk0x04 = 2;
		quad->m_v[0].m_col = colour;
		quad->m_v[1].m_col = colour;
		quad->m_v[2].m_col = colour;
	}
}

// FUNCTION: LEGORACERS2 0x482100
void cWeaponBloodhound::ShutDownObject()
{
	m_pRenderObject->SetShadowable(0, 0, 1);
	cWeapon::ShutDownObject();
	cPS2SoundInterface* sm = cSoundInterface::GetSoundSystem(1);
	sm->SfxRemoveSound(m_unk0x4ec);
	sm->SfxRemoveSound(m_unk0x4e8);
	sm->SfxRemoveSound(m_unk0x4e4);
	for (int i = 2; i >= 0; i--) {
		gpRenderer->UnloadTexture(m_unk0x4b8[i], 1);
	}
}

// FUNCTION: LEGORACERS2 0x482180
void cWeaponBloodhound::ActivateWeapon(cLegoRacer* p_a)
{
	cWeapon::ActivateWeapon(p_a);
	m_physicsGroup = m_unk0x190->m_unk0x60;
	m_unk0x4cc = 0;
	m_unk0x188 = 1;
	CheckForTargettingChange(1);
	m_unk0x1e8 = -1;
}

// FUNCTION: LEGORACERS2 0x4821d0
void cWeaponBloodhound::UseWeapon()
{
	cLegoWeapon::UseWeapon();
	m_unk0x184 = 4;
	m_flags.FUN_inline_ClearFlagNotify(8);
	m_flags.FUN_inline_ClearFlag(2);
	m_unk0x1d4 = 0;
	m_unk0x1d8 = 0;
	m_unk0x1ec = 0;
	m_unk0x1f0 = 0;
	m_unk0x1f4 = 0;
	cGeneralMobile* kart = (cGeneralMobile*) m_unk0x190->GetCurrentMobile();
	m_vel = kart->GetVel();
	Matrix* matrix = kart->GetMatrix();
	m_unk0x1dc.m_x = matrix->FUN_inline_Get(1);
	m_unk0x1dc.m_y = matrix->FUN_inline_Get(4);
	m_unk0x1dc.m_z = matrix->FUN_inline_Get(7);
	float speed = sqrtf(m_vel.GetLengthSquared());
	m_unk0x4dc = speed;
	SetRot(*kart->GetRot());
	m_matrix = m_rot;
	SetPos(*m_unk0x190->GetPosition());
	{
		cEffectFlares* list = gTheGameManager.m_pEffectsManager->m_pFXFlares;
		sFlareDesc flare;
		flare.m_attach = this;
		flare.m_pos = cWeaponBloodhound::m_FlareOffset;
		int handle = list->StartFlare(flare);
		m_unk0x1e8 = handle;
		if (handle != -1) {
			list->SetBrightness(handle, 0.0f);
		}
	}
	m_unk0x4e4->StartSound();
	m_unk0x4e8->StartSound();
	m_unk0x4e8->SetVol(1.0f, 1.0f);
}

// FUNCTION: LEGORACERS2 0x482380
void cWeaponBloodhound::DeactivateWeapon()
{
	m_flags.FUN_inline_SetFlagNotify(8);
	m_flags.FUN_inline_SetFlag(2);
	m_unk0x4e8->StopSound();
	if (m_unk0x1e8 != -1) {
		gTheGameManager.m_pEffectsManager->m_pFXFlares->StopFlare(m_unk0x1e8);
		m_unk0x1e8 = -1;
	}
	m_unk0x4cc = 0;
	cWeapon::DeactivateWeapon();
}

// FUNCTION: LEGORACERS2 0x482400
int cWeaponBloodhound::UpdateObject(float p_time)
{
	int base = cWeapon::UpdateObject(p_time);
	if (m_unk0x184 < 4) {
		cObject* old = m_unk0x4cc;
		CheckForTargettingChange(0);
		if (base == 0 && m_unk0x4cc == old) {
			return 0;
		}
		return 1;
	}
	switch (m_unk0x188) {
	case 1: {
		Vector pos = *FUN_inline_Mobile(m_unk0x190)->GetPos();
		Quaternion rot = *FUN_inline_Mobile(m_unk0x190)->GetRot();
		pos.m_x = pos.m_x + m_unk0x1dc.m_x;
		pos.m_y = pos.m_y + m_unk0x1dc.m_y;
		pos.m_z = pos.m_z + m_unk0x1dc.m_z;
		SetPos(pos);
		SetRot(rot);
		m_matrix = m_rot;
		m_unk0x1d8 = cWeaponBloodhound::m_LaunchStartVel;
		cAIObject* entity = gTheGameManager.m_pRaceManager->m_unk0x68->GetAIObject(FUN_inline_Mobile(m_unk0x190));
		m_unk0x4c4 = entity->m_section;
		m_unk0x4c8 = entity->m_quad;
		m_unk0x188 = 2;
	}
	case 2:
		if (m_unk0x1d4 > cWeaponBloodhound::m_FlareStartTime) {
			m_unk0x1ec = p_time + m_unk0x1ec;
			if (m_unk0x1ec > cWeaponBloodhound::m_MaxEngineFlare) {
				m_unk0x1ec = cWeaponBloodhound::m_MaxEngineFlare;
			}
		}
		{
			float level = m_unk0x1ec;
			m_unk0x4e8->SetVol(level, level);
		}
		if (!(m_unk0x1d8 > 0.0f)) {
			m_unk0x1d8 = 0;
		} else {
			m_unk0x1d8 = cWeaponBloodhound::m_LaunchVelStep * p_time + m_unk0x1d8;
		}
		SetRot(*FUN_inline_Mobile(m_unk0x190)->GetRot());
		m_matrix = m_rot;
		m_unk0x1d4 = p_time + m_unk0x1d4;
		if (m_unk0x1d4 > m_LaunchTime) {
			cWeapon::WakeWeaponCollision();
			Vector zero;
			zero.m_x = 0;
			zero.m_y = 0;
			zero.m_z = 0;
			m_vel = zero;
			m_unk0x1d8 = 0;
			m_unk0x1d4 = 0;
			m_unk0x188 = 3;
		}
		break;
	case 3: {
		int closeEnough = TrackTarget();
		if (m_unk0x1d4 > cWeaponBloodhound::m_MinFlyTime && closeEnough) {
			m_unk0x188 = 4;
		}
		m_unk0x1d4 = p_time + m_unk0x1d4;
		if (m_unk0x1d4 > cWeaponBloodhound::m_MaxFlyTime) {
			m_unk0x188 = 5;
		}
		break;
	}
	case 4:
		if (AttackTarget()) {
			m_unk0x188 = 5;
		}
		m_unk0x1d4 = p_time + m_unk0x1d4;
		if (m_unk0x1d4 > cWeaponBloodhound::m_MaxFlyTime) {
			m_unk0x188 = 5;
		}
		break;
	case 5:
		((cBhEffects*) gTheGameManager.m_pEffectsManager->m_pExplosionManager)->Initiate(&m_pos, 1.5f, 3);
		m_unk0x4ec->StartSound();
		DeactivateWeapon();
	}
	cRandom* rnd = cRandom::GetRandomWrapper();
	float rand = rnd->m_float1.FUN_inline_Next();
	m_unk0x1f4 = 1;
	m_unk0x1f0 = (((rand - 1.0f) * 0.3f) + 0.7f) * m_unk0x1ec;
	return 1;
}

// FUNCTION: LEGORACERS2 0x4827c0
void cWeaponBloodhound::CheckForTargettingChange(int p_direction)
{
	if (m_unk0x4cc == 0) {
		p_direction = 1;
	} else if (p_direction == 0 && gpRaceData->m_count <= 2) {
		return;
	}
	unsigned int flags = m_unk0x190->GetEdgeControlData(0)->m_unk0x04;
	if (p_direction == 0 && (flags & 0x80) == 0) {
		if ((flags & 0x100) == 0) {
			return;
		}
		p_direction = 1;
	} else {
		p_direction = -1;
	}
	int index;
	if (m_unk0x4cc != 0) {
		index = m_unk0x4cc->m_unk0x120->GetRacePosition();
	} else {
		index = m_unk0x190->m_unk0x120->GetRacePosition();
	}
	sGameState* state = gpRaceData;
	int remaining = state->m_count;
	int steps = remaining;
	do {
		index += p_direction;
		if (index < 1) {
			index = state->m_count;
		} else if (index > state->m_count) {
			index = 1;
		}
		steps--;
		for (int i = 0; i < state->m_count; i++) {
			cLegoRacer* racer = state->m_players[i];
			if (racer->m_unk0x120->GetRacePosition() == index) {
				if (racer != m_unk0x190 && racer->m_unk0xdc == 1) {
					if (racer->IsStealthy() == 0) {
						m_unk0x4cc = racer;
						return;
					}
					state = gpRaceData;
				}
				remaining--;
				break;
			}
		}
	} while (remaining >= 0 && steps >= 0);
}

// FUNCTION: LEGORACERS2 0x4828f0
int cWeaponBloodhound::PreparePhysics()
{
	if (m_unk0x188 < 3) {
		m_f = FUN_inline_Vec3(0.0f, 0.0f, 0.0f);
		return 0;
	}
	float drag = cMobilePhysics::PhysicsDampingConst;
	m_t.m_x = drag * m_l.m_x;
	m_t.m_y = drag * m_l.m_y;
	m_t.m_z = drag * m_l.m_z;
	drag = cMobilePhysics::PhysicsDampingConst;
	m_f.m_x = drag * m_p.m_x;
	m_f.m_y = drag * m_p.m_y;
	m_f.m_z = drag * m_p.m_z;
	return 0;
}

// FUNCTION: LEGORACERS2 0x4829a0
int cWeaponBloodhound::UpdatePhysics()
{
	if (m_unk0x184 >= 4) {
		switch (m_unk0x188) {
		case 2:
			float step = m_unk0x1d8;
			cGeneralMobile* kart = (cGeneralMobile*) m_unk0x190->GetCurrentMobile();
			Vector* pos = &m_vel;
			*pos = kart->GetVel();
			pos->m_x += step * m_unk0x1dc.m_x;
			pos->m_y += step * m_unk0x1dc.m_y;
			pos->m_z += step * m_unk0x1dc.m_z;
			m_f = FUN_inline_Vec3(0.0f, 0.0f, 0.0f);
			m_t = FUN_inline_Vec3(0.0f, 0.0f, 0.0f);
			m_l = FUN_inline_Vec3(0.0f, 0.0f, 0.0f);
			m_w = FUN_inline_Vec3(0.0f, 0.0f, 0.0f);
			break;
		}
	}
	return cGeneralMobile::UpdatePhysics();
}

// FUNCTION: LEGORACERS2 0x482b00
void cWeaponBloodhound::Render()
{
	if (m_unk0x184 >= 4 && m_unk0x188 > 1) {
		cObject::Render();
		sUnk0x48Placement* placement = (sUnk0x48Placement*) m_pRenderObject;
		Vector pos = placement->m_pos;
		float fade = m_unk0x1f0;
		float scaled = fade * 255.0f;
		Quaternion rot = placement->m_rot;
		unsigned int colour = cWeaponBloodhound::m_EngineColour.m_c;
		unsigned int alpha = FloatToInt(scaled);
		if (alpha & 0x80000000) {
			alpha = 0;
		}
		else if (alpha > 0xff) {
			alpha = 0xff;
		}

		unsigned char* cb = (unsigned char*) &colour;
		cb[2] = (unsigned char) (cb[2] * alpha >> 8);
		cb[1] = (unsigned char) (cb[1] * alpha >> 8);
		cb[0] = (unsigned char) (cb[0] * alpha >> 8);
		cb[3] = (unsigned char) (cb[3] * alpha >> 8);
		if (m_unk0x1e8 != -1) {
			gTheGameManager.m_pEffectsManager->m_pFXFlares->SetBrightness(m_unk0x1e8, m_unk0x1f0);
		}

		if (m_unk0x1ec > 0.0f) {
			int i;
			sBhQuad* quad = m_unk0x1f8;
			sBhQuad* prev = &m_unk0x1f8[7];
			float* table = &m_unk0x194[2];
			for (i = 0; i < 8; i++, table++, quad++) {
				Vector top;
				top.m_y = table[0];
				top.m_x = table[-2];
				top.m_y = cWeaponBloodhound::m_FlareOffset.m_y + top.m_y;
				top.m_z = cWeaponBloodhound::m_FlareOffset.m_z;
				Vector base = top;
				base.m_x = 0.0f;
				base.m_y = cWeaponBloodhound::m_FlareOffset.m_y;
				base.m_z -= m_unk0x1f0 * 3.0f;
				{
					Matrix rotA;
					rotA = rot;
					top *= rotA;
				}
				{
					Matrix rotB;
					rotB = rot;
					base *= rotB;
				}
				top += pos;
				quad->m_v[0].m_col = colour;
				quad->m_v[1].m_col = colour;
				quad->m_v[2].m_col = colour;
				*(Vector*) &quad->m_v[0].m_x = top;
				base += pos;
				*(Vector*) &quad->m_v[2].m_x = base;
				*(Vector*) &prev->m_v[1].m_x = top;
				if (m_unk0x1f4 != 0) {
					cRandom* rnd = cRandom::GetRandomWrapper();
					float rand = rnd->m_float1.FUN_inline_Next();
					float scaledR = (rand - 1.0f) * 3.0f;
					int pick = FloatToInt(scaledR);
					if (pick > 2) {
						pick = 0;
					}

					quad->m_texture = m_unk0x4b8[pick];
				}

				prev = quad;
			}

			for (i = 0; i < 8; i++) {
				cRenderer* view = cRenderer::Instance();
				view->m_caches[0]->Add(tPolygon, 0, &m_unk0x1f8[i], 100);
			}
		}

		m_unk0x1f4 = 0;
	}
}

// p_v += p_d + p_d, with the original's grouping ((d + d) + v).
static inline void BhAddTwice(Vector& p_v, const Vector& p_d)
{
	p_v.m_x = (p_d.m_x + p_d.m_x) + p_v.m_x;
	p_v.m_y = (p_d.m_y + p_d.m_y) + p_v.m_y;
	p_v.m_z = (p_d.m_z + p_d.m_z) + p_v.m_z;
}

// FUNCTION: LEGORACERS2 0x482de0
int cWeaponBloodhound::TrackTarget()
{
	cAISupervisor* ai = gTheGameManager.m_pRaceManager->m_unk0x68;
	cGeneralMobile* target = 0;
	if (m_unk0x4cc != 0) {
		if (m_unk0x4cc->m_unk0xd8 & 0x80) {
			m_unk0x4cc = 0;
		}
		else {
			target = (cGeneralMobile*) m_unk0x4cc->GetCurrentMobile();
		}
	}

	Vector dir;
	dir.FUN_inline_Set(m_matrix.FUN_inline_Get(2), m_matrix.FUN_inline_Get(5), m_matrix.FUN_inline_Get(8));
	Vector pos = *GetPos();
	ai->FindNextPoint(&m_unk0x4c4, &m_unk0x4c8, pos, dir, 1, 0, target);
	sAIQuadRec* node = &m_unk0x4c4->m_quads[m_unk0x4c8];
	Vector aim = node->m_pos;
	dir = node->m_dir;
	Vector cross;
	cross.FUN_inline_Cross(m_unk0x1dc, dir);
	cross.Normalise();
	m_unk0x1dc.FUN_inline_Cross(dir, cross);
	m_unk0x1dc.Normalise();
	// rt6: the original's grouping (race culprit)
	BhAddTwice(aim, m_unk0x1dc);
	BhAddTwice(aim, dir);
	FlyTowardsPoint(aim, 0);
	if (target != 0) {
		Vector d = *((cGeneralMobile*) target)->GetPos();
		d -= *GetPos();
		float distSq = d.GetLengthSquared();
		if (distSq < cWeaponBloodhound::m_StrikeRangeSQ) {
			return 1;
		}
	}

	return 0;
}

// FUNCTION: LEGORACERS2 0x483030
int cWeaponBloodhound::AttackTarget()
{
	if (m_unk0x4cc == 0) {
		return 1;
	}
	Vector aim = *((cGeneralMobile*) m_unk0x4cc->GetCurrentMobile())->GetPos();
	aim.m_y = aim.m_y + 1.5f;
	FlyTowardsPoint(aim, 1);
	Vector toAim = aim;
	toAim -= m_pos;
	float distSq = toAim.GetLengthSquared();
	if (distSq < 3.0f) {
		m_unk0x188 = 5;
		m_unk0x4cc->ProcessMessage(LRMSG_HitByBloodhound, this);
	}
	return 0;
}

// FUNCTION: LEGORACERS2 0x483110
void cWeaponBloodhound::FlyTowardsPoint(Vector& p_target, int p_mode)
{
	float* matrix = (float*) GetMatrix();
	Vector fwd;
	fwd.FUN_inline_Set(matrix[2], matrix[5], matrix[8]);
	m_unk0x4d0 = p_target;
	Vector dir = p_target;
	Vector* mine = GetPos();
	dir -= *mine;
	dir.Normalise();
	float dot = dir.Dot(fwd);
	float cosLimit;
	float sinLimit;
	if (p_mode != 0) {
		cosLimit = cWeaponBloodhound::m_FastAngleDot;
		sinLimit = cWeaponBloodhound::m_FastAngleRemainder;
	} else {
		cosLimit = cWeaponBloodhound::m_BestAngleDot;
		sinLimit = cWeaponBloodhound::m_BestAngleRemainder;
	}
	if (dot < cosLimit) {
		// Turn limit: rotate the heading towards the target by the limit angle only.
		Vector side;
		side.FUN_inline_Cross(fwd, dir);
		side.Normalise();
		Vector bend;
		bend.FUN_inline_Cross(side, fwd);
		bend.Normalise();
		fwd *= cosLimit;
		bend *= sinLimit;
		fwd += bend;
		dir = fwd;
	}
	Quaternion ori;
	Vector up(0.0f, 1.0f, 0.0f);
	ori.CreateLineOfSightOri(dir, Vector(0.0f, 0.0f, 0.0f), up, 0);
	SetRot(ori);
	m_matrix = m_rot;
	float lowLimit = 0.7f;
	float highLimit = 0.85f;
	if (p_mode != 0) {
		lowLimit = 0.99f;
		highLimit = 0.99f;
	}
	float step = cWeaponBloodhound::m_AccelVal * cMobilePhysics::DeltaTime;
	if (dot < lowLimit) {
		m_unk0x4dc = m_unk0x4dc - (step + step);
		if (m_unk0x4dc < cWeaponBloodhound::m_MinSpeed) {
			m_unk0x4dc = cWeaponBloodhound::m_MinSpeed;
		}
	} else if (dot > highLimit) {
		m_unk0x4dc = step + m_unk0x4dc;
		if (m_unk0x4dc > cWeaponBloodhound::m_MaxSpeed) {
			m_unk0x4dc = cWeaponBloodhound::m_MaxSpeed;
		}
	}
	dir *= m_unk0x4dc;
	m_vel = dir;
}

// FUNCTION: LEGORACERS2 0x483460
void cBloodhoundBody::FUN_00483460(sContact* p_contact, int p_unused)
{
#define MISSILE ((cWeaponBloodhound*) ((char*) this - 0x58))
	cObject* other = p_contact->m_shapeA->m_owner;
	if (MISSILE == other) {
		other = p_contact->m_shapeB->m_owner;
	}
	if (other == gpRaceData->m_unk0x48 || other->m_pPhysicsObject->GetPhysicsGroup() == 0 || other->m_pPhysicsObject->GetPhysicsGroup() >= 0x400) {
		MISSILE->m_unk0x188 = 5;
		other->ProcessMessage(LRMSG_HitByBloodhound, MISSILE);
	}
#undef MISSILE
}

// FUNCTION: LEGORACERS2 0x4834c0
int cWeaponBloodhound::GetWeaponTarget(cLegoRacer*& p_target)
{
	if (m_unk0x190->m_unk0xdc != 1) {
		return 0;
	}
	if (!(m_unk0x184 > 2)) {
		return 0;
	}
	if (m_unk0x4cc == 0) {
		return 0;
	}
	p_target = m_unk0x4cc;
	return 1;
}

void cWeaponBloodhound::CollisionCallBack(cCollisionInfo* p_info, cPhysicsCollInfo& p_phys)
{
	((cBloodhoundBody*) FUN_inline_MobileBody())->FUN_00483460((sContact*) (int) p_info, (int) &p_phys);
}
