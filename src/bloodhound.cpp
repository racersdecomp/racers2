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
sInitLegoWeapon DefaultLWBloodhoundInit = sInitLegoWeapon(sInitGeneralMobile(sInitCObject(cObjectControl(1, 1, 0, 0, 0, 0, 0, 0, 0, 0), &String24("NoName"), &String24(g_emptyName)),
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

// FUNCTION: LEGORACERS2 0x481910
cWeaponBloodhound::cWeaponBloodhound(sInitLegoWeapon* p_desc) : cWeapon(p_desc)
{
	m_kind = tWeaponBloodhound;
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
	if (!(GetControl().GetMemAlloced())) {
		fresh = 1;
		char texture[] = "game data\\common\\textures\\bh_engburst_01.tga";
		for (i = 0; i < 3; i++) {
			texture[39] = (char) ('1' + i);
			m_exhaustTextures[i] = gpRenderer->LoadTexture(texture, tMapTypeBase, -1, 1, 1);
		}
		cPS2SoundInterface* sm = cSoundInterface::GetSoundSystem(1);
		String24 launchName("Launch");
		String24 flyName("FlyLoop");
		String24 explodeName("Explode");
		static sFileName SFXFile1("Game Data\\sounds\\weapons\\csfire.vag");
		static sFileName SFXFile2("Game Data\\sounds\\weapons\\loops\\bhfirelp.vag");
		static sFileName SFXFile3("Game Data\\sounds\\weapons\\bhhit.vag");
		static sInitSoundEffect SFXLaunch(launchName, SFXFile1, m_name);
		static sInitSoundEffect SFXFire(flyName, SFXFile2, m_name);
		static sInitSoundEffect SFXExplode(explodeName, SFXFile3, m_name);
		sm->SfxAddSound(&SFXLaunch, this, 0);
		sm->SfxAddSound(&SFXFire, this, 0);
		sm->SfxAddSound(&SFXExplode, this, 0);
		m_launchSound = sm->SfxGetSound(this, &launchName);
		m_launchSound->SetVol(1.0f, 1.0f);
		m_launchSound->SetPitch(1.0f);
		m_launchSound->SetFlags(0x1c0);
		m_launchSound->StopSound();
		m_flySound = sm->SfxGetSound(this, &flyName);
		m_flySound->SetVol(1.0f, 1.0f);
		m_flySound->SetPitch(1.0f);
		m_flySound->SetFlags(0x5c0);
		m_flySound->StopSound();
		m_explodeSound = sm->SfxGetSound(this, &explodeName);
		m_explodeSound->SetVol(1.0f, 1.0f);
		m_explodeSound->SetPitch(1.0f);
		m_explodeSound->SetFlags(0x1c0);
		m_explodeSound->StopSound();
	}
	cWeapon::InitialiseObject();
	if (fresh == 1) {
		m_pRenderObject->SetShadowable(1, 0, 0);
		cModel* model = m_pRenderObject->m_pModel;
		model->m_shadow->SetDimensions(*model->m_bounds, 1.3f, 1.3f);
	}
	GetControl().SetRenderSleep(1);
	GetControl().SetUpdateSleep(1);
	GetControl().SetPhysicsSleep(1);
	float angle = 0.0f;
	float step = (g_pi + g_pi) * 0.125f;
	for (i = 0; i < 8; i++) {
		float cosA = cosf(angle) * g_unk0x533648;
		m_unk0x1b4[i] = cosA;
		m_ringOffsets[i] = cosA;
		angle += step;
	}
	unsigned char byte = (unsigned char) FloatToInt(255.0f);
	cBGRA colour;
	colour.m_alpha = byte;
	colour.m_blue = byte;
	colour.m_green = byte;
	colour.m_red = byte;
	sPoint uv0(0.0f, 1.0f);
	sPoint uv1(1.0f, 1.0f);
	sPoint uv2(1.0f, 0.0f);
	for (i = 0; i < 8; i++) {
		sBhQuad* quad = &m_exhaustQuads[i];
		quad->m_v[0].m_uv = uv0;
		quad->m_v[1].m_uv = uv1;
		quad->m_v[2].m_uv = uv2;
		quad->m_blend = 2;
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
	sm->SfxRemoveSound(m_explodeSound);
	sm->SfxRemoveSound(m_flySound);
	sm->SfxRemoveSound(m_launchSound);
	for (int i = 2; i >= 0; i--) {
		gpRenderer->UnloadTexture(m_exhaustTextures[i], 1);
	}
}

// FUNCTION: LEGORACERS2 0x482180
void cWeaponBloodhound::ActivateWeapon(cLegoRacer* p_a)
{
	cWeapon::ActivateWeapon(p_a);
	m_physicsGroup = m_ownerRacer->m_physicsGroup;
	m_target = 0;
	m_subState = tBloodhoundLaunch;
	CheckForTargettingChange(1);
	m_flare = -1;
}

// FUNCTION: LEGORACERS2 0x4821d0
void cWeaponBloodhound::UseWeapon()
{
	cLegoWeapon::UseWeapon();
	m_state = tWeaponStateReleased;
	GetControl().SetRenderSleep(0);
	GetControl().SetPhysicsSleep(0);
	m_stateTime = 0;
	m_launchVel = 0;
	m_engineLevel = 0;
	m_engineFlicker = 0;
	m_newTextures = 0;
	cGeneralMobile* kart = (cGeneralMobile*) m_ownerRacer->GetCurrentMobile();
	m_vel = kart->GetVel();
	Matrix* matrix = kart->GetMatrix();
	m_up.m_x = matrix->Get(1);
	m_up.m_y = matrix->Get(4);
	m_up.m_z = matrix->Get(7);
	float speed = sqrtf(m_vel.GetLengthSquared());
	m_flySpeed = speed;
	SetRot(*kart->GetRot());
	m_matrix = m_rot;
	SetPos(*m_ownerRacer->GetPosition());
	{
		cEffectFlares* list = gTheGameManager.m_pEffectsManager->m_pFXFlares;
		sInitFlare flare;
		flare.m_attach = this;
		flare.m_pos = cWeaponBloodhound::m_FlareOffset;
		int handle = list->StartFlare(flare);
		m_flare = handle;
		if (handle != -1) {
			list->SetBrightness(handle, 0.0f);
		}
	}
	m_launchSound->StartSound();
	m_flySound->StartSound();
	m_flySound->SetVol(1.0f, 1.0f);
}

// FUNCTION: LEGORACERS2 0x482380
void cWeaponBloodhound::DeactivateWeapon()
{
	GetControl().SetRenderSleep(1);
	GetControl().SetPhysicsSleep(1);
	m_flySound->StopSound();
	if (m_flare != -1) {
		gTheGameManager.m_pEffectsManager->m_pFXFlares->StopFlare(m_flare);
		m_flare = -1;
	}
	m_target = 0;
	cWeapon::DeactivateWeapon();
}

// FUNCTION: LEGORACERS2 0x482400
int cWeaponBloodhound::UpdateObject(float p_time)
{
	int base = cWeapon::UpdateObject(p_time);
	if (m_state < tWeaponStateReleased) {
		cObject* old = m_target;
		CheckForTargettingChange(0);
		if (base == 0 && m_target == old) {
			return 0;
		}
		return 1;
	}
	switch (m_subState) {
	case tBloodhoundLaunch: {
		Vector pos = *m_ownerRacer->GetCurrentMobile()->GetPos();
		Quaternion rot = *m_ownerRacer->GetCurrentMobile()->GetRot();
		pos.m_x = pos.m_x + m_up.m_x;
		pos.m_y = pos.m_y + m_up.m_y;
		pos.m_z = pos.m_z + m_up.m_z;
		SetPos(pos);
		SetRot(rot);
		m_matrix = m_rot;
		m_launchVel = cWeaponBloodhound::m_LaunchStartVel;
		cAIObject* entity = gTheGameManager.m_pRaceManager->m_aiSupervisor->GetAIObject(m_ownerRacer->GetCurrentMobile());
		m_trackSection = entity->m_section;
		m_trackQuad = entity->m_quad;
		m_subState = tBloodhoundClimb;
	}
	case tBloodhoundClimb:
		if (m_stateTime > cWeaponBloodhound::m_FlareStartTime) {
			m_engineLevel = p_time + m_engineLevel;
			if (m_engineLevel > cWeaponBloodhound::m_MaxEngineFlare) {
				m_engineLevel = cWeaponBloodhound::m_MaxEngineFlare;
			}
		}
		{
			float level = m_engineLevel;
			m_flySound->SetVol(level, level);
		}
		if (!(m_launchVel > 0.0f)) {
			m_launchVel = 0;
		} else {
			m_launchVel = cWeaponBloodhound::m_LaunchVelStep * p_time + m_launchVel;
		}
		SetRot(*m_ownerRacer->GetCurrentMobile()->GetRot());
		m_matrix = m_rot;
		m_stateTime = p_time + m_stateTime;
		if (m_stateTime > m_LaunchTime) {
			cWeapon::WakeWeaponCollision();
			Vector zero;
			zero.m_x = 0;
			zero.m_y = 0;
			zero.m_z = 0;
			m_vel = zero;
			m_launchVel = 0;
			m_stateTime = 0;
			m_subState = tBloodhoundSeek;
		}
		break;
	case tBloodhoundSeek: {
		int closeEnough = TrackTarget();
		if (m_stateTime > cWeaponBloodhound::m_MinFlyTime && closeEnough) {
			m_subState = tBloodhoundApproach;
		}
		m_stateTime = p_time + m_stateTime;
		if (m_stateTime > cWeaponBloodhound::m_MaxFlyTime) {
			m_subState = tBloodhoundExplode;
		}
		break;
	}
	case tBloodhoundApproach:
		if (AttackTarget()) {
			m_subState = tBloodhoundExplode;
		}
		m_stateTime = p_time + m_stateTime;
		if (m_stateTime > cWeaponBloodhound::m_MaxFlyTime) {
			m_subState = tBloodhoundExplode;
		}
		break;
	case tBloodhoundExplode:
		((cBhEffects*) gTheGameManager.m_pEffectsManager->m_pExplosionManager)->Initiate(&m_pos, 1.5f, 3);
		m_explodeSound->StartSound();
		DeactivateWeapon();
	}
	cRandom* rnd = cRandom::GetRandomWrapper();
	float rand = rnd->m_float1.FUN_inline_Next();
	m_newTextures = 1;
	m_engineFlicker = (((rand - 1.0f) * 0.3f) + 0.7f) * m_engineLevel;
	return 1;
}

// FUNCTION: LEGORACERS2 0x4827c0
void cWeaponBloodhound::CheckForTargettingChange(int p_direction)
{
	if (m_target == 0) {
		p_direction = 1;
	} else if (p_direction == 0 && gpRaceData->m_numberOfRacers <= 2) {
		return;
	}
	unsigned int flags = m_ownerRacer->GetEdgeControlData(0)->m_pressed;
	if (p_direction == 0 && (flags & 0x80) == 0) {
		if ((flags & 0x100) == 0) {
			return;
		}
		p_direction = 1;
	} else {
		p_direction = -1;
	}
	int index;
	if (m_target != 0) {
		index = m_target->m_raceProgress->GetRacePosition();
	} else {
		index = m_ownerRacer->m_raceProgress->GetRacePosition();
	}
	sRaceData* state = gpRaceData;
	int remaining = state->m_numberOfRacers;
	int steps = remaining;
	do {
		index += p_direction;
		if (index < 1) {
			index = state->m_numberOfRacers;
		} else if (index > state->m_numberOfRacers) {
			index = 1;
		}
		steps--;
		for (int i = 0; i < state->m_numberOfRacers; i++) {
			cLegoRacer* racer = state->m_pRacer[i];
			if (racer->m_raceProgress->GetRacePosition() == index) {
				if (racer != m_ownerRacer && racer->m_mode == 1) {
					if (racer->IsStealthy() == 0) {
						m_target = racer;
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
	if (m_subState < tBloodhoundSeek) {
		m_f = Vector(0.0f, 0.0f, 0.0f);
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
	if (m_state >= tWeaponStateReleased) {
		switch (m_subState) {
		case tBloodhoundClimb:
			float step = m_launchVel;
			cGeneralMobile* kart = (cGeneralMobile*) m_ownerRacer->GetCurrentMobile();
			Vector* pos = &m_vel;
			*pos = kart->GetVel();
			pos->m_x += step * m_up.m_x;
			pos->m_y += step * m_up.m_y;
			pos->m_z += step * m_up.m_z;
			m_f = Vector(0.0f, 0.0f, 0.0f);
			m_t = Vector(0.0f, 0.0f, 0.0f);
			m_l = Vector(0.0f, 0.0f, 0.0f);
			m_w = Vector(0.0f, 0.0f, 0.0f);
			break;
		}
	}
	return cGeneralMobile::UpdatePhysics();
}

// FUNCTION: LEGORACERS2 0x482b00
void cWeaponBloodhound::Render()
{
	if (m_state >= tWeaponStateReleased && m_subState > tBloodhoundLaunch) {
		cObject::Render();
		cRenderObject* placement = m_pRenderObject;
		Vector pos = placement->m_pos;
		Quaternion rot = placement->m_rot;
		cBGRA colour = cWeaponBloodhound::m_EngineColour.m_c;
		colour *= m_engineFlicker;
		if (m_flare != -1) {
			gTheGameManager.m_pEffectsManager->m_pFXFlares->SetBrightness(m_flare, m_engineFlicker);
		}

		if (m_engineLevel > 0.0f) {
			int i;
			sBhQuad* quad = m_exhaustQuads;
			sBhQuad* prev = &m_exhaustQuads[7];
			float* table = &m_ringOffsets[2];
			for (i = 0; i < 8; i++, table++, quad++) {
				Vector top;
				top.m_y = table[0];
				top.m_x = table[-2];
				top.m_y = cWeaponBloodhound::m_FlareOffset.m_y + top.m_y;
				top.m_z = cWeaponBloodhound::m_FlareOffset.m_z;
				Vector base = top;
				base.m_x = 0.0f;
				base.m_y = cWeaponBloodhound::m_FlareOffset.m_y;
				base.m_z -= m_engineFlicker * 3.0f;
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
				quad->m_v[0].m_pos = top;
				base += pos;
				quad->m_v[2].m_pos = base;
				prev->m_v[1].m_pos = top;
				if (m_newTextures != 0) {
					cRandom* rnd = cRandom::GetRandomWrapper();
					float rand = rnd->m_float1.FUN_inline_Next();
					float scaledR = (rand - 1.0f) * 3.0f;
					int pick = FloatToInt(scaledR);
					if (pick > 2) {
						pick = 0;
					}

					quad->m_texture = m_exhaustTextures[pick];
				}

				prev = quad;
			}

			for (i = 0; i < 8; i++) {
				cRenderer* view = cRenderer::Instance();
				view->m_caches[0]->Add(tPolygon, 0, &m_exhaustQuads[i], 100);
			}
		}

		m_newTextures = 0;
	}
}

// FUNCTION: LEGORACERS2 0x482de0
int cWeaponBloodhound::TrackTarget()
{
	cAISupervisor* ai = gTheGameManager.m_pRaceManager->m_aiSupervisor;
	cGeneralMobile* target = 0;
	if (m_target != 0) {
		if (m_target->m_racerFlags & 0x80) {
			m_target = 0;
		}
		else {
			target = (cGeneralMobile*) m_target->GetCurrentMobile();
		}
	}

	Vector dir;
	dir.Set(m_matrix.Get(2), m_matrix.Get(5), m_matrix.Get(8));
	Vector pos = *GetPos();
	ai->FindNextPoint(&m_trackSection, &m_trackQuad, pos, dir, 1, 0, target);
	sAIQuadRec* node = &m_trackSection->m_quads[m_trackQuad];
	Vector aim = node->m_pos;
	dir = node->m_dir;
	Vector cross;
	cross.Cross(m_up, dir);
	cross.Normalise();
	m_up.Cross(dir, cross);
	m_up.Normalise();
	aim.AddScaled(m_up, 2.0f);
	aim.AddScaled(dir, 2.0f);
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
	if (m_target == 0) {
		return 1;
	}
	Vector aim = *((cGeneralMobile*) m_target->GetCurrentMobile())->GetPos();
	aim.m_y = aim.m_y + 1.5f;
	FlyTowardsPoint(aim, 1);
	Vector toAim = aim;
	toAim -= m_pos;
	float distSq = toAim.GetLengthSquared();
	if (distSq < 3.0f) {
		m_subState = tBloodhoundExplode;
		m_target->ProcessMessage(LRMSG_HitByBloodhound, this);
	}
	return 0;
}

// FUNCTION: LEGORACERS2 0x483110
void cWeaponBloodhound::FlyTowardsPoint(Vector& p_target, int p_mode)
{
	float* matrix = (float*) GetMatrix();
	Vector fwd;
	fwd.Set(matrix[2], matrix[5], matrix[8]);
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
		side.Cross(fwd, dir);
		side.Normalise();
		Vector bend;
		bend.Cross(side, fwd);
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
		m_flySpeed = m_flySpeed - (step + step);
		if (m_flySpeed < cWeaponBloodhound::m_MinSpeed) {
			m_flySpeed = cWeaponBloodhound::m_MinSpeed;
		}
	} else if (dot > highLimit) {
		m_flySpeed = step + m_flySpeed;
		if (m_flySpeed > cWeaponBloodhound::m_MaxSpeed) {
			m_flySpeed = cWeaponBloodhound::m_MaxSpeed;
		}
	}
	dir *= m_flySpeed;
	m_vel = dir;
}

// FUNCTION: LEGORACERS2 0x483460
void cWeaponBloodhound::CollisionCallBack(cCollisionInfo* p_contact, cPhysicsCollInfo& p_phys)
{
	cObject* other = p_contact->m_objects[0]->m_owner;
	if (this == other) {
		other = p_contact->m_objects[1]->m_owner;
	}
	if (other == gpRaceData->m_pBaseTerrain || other->m_pPhysicsObject->GetPhysicsGroup() == 0 || other->m_pPhysicsObject->GetPhysicsGroup() >= 0x400) {
		m_subState = tBloodhoundExplode;
		other->ProcessMessage(LRMSG_HitByBloodhound, this);
	}
}

// FUNCTION: LEGORACERS2 0x4834c0
int cWeaponBloodhound::GetWeaponTarget(cLegoRacer*& p_target)
{
	if (m_ownerRacer->m_mode != 1) {
		return 0;
	}
	if (!(m_state > tWeaponStateSelecting)) {
		return 0;
	}
	if (m_target == 0) {
		return 0;
	}
	p_target = m_target;
	return 1;
}

