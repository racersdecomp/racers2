#include "speedconv.h"
#include "gamestatics.h"
#include "corkscrew.h"
#include "unk447190.h"
#include "legocar.h"
#include "skidmark.h"

#include "maths.h"
#include "objflags.h"
#include "random.h"
#include "unk679e34.h"
#include "descinit.h"
#include "controller.h"
#include "dustpuffs.h"
#include "eventnames.h"
#include "soundmanager.h"
#include "spinner.h"
#include "aicontroller.h"

#include <stdlib.h>
#include <string.h>

// Unit 0x483530 - 0x485a10. 0x483530 / 0x483540 is the 2 pi initialiser pair (maths.h). The jmp
// thunk + initialiser pairs 0x483550 / 0x483560 (NoName), 0x483570 / 0x483580,
// 0x4835a0 / 0x4835b0, 0x4835d0 / 0x4835e0 (MyInitSpinnerCO), 0x4836d0 / 0x4836e0 (MyInitDrillTipGM) and
// 0x483870 / 0x483880 (DefaultLWCorkScrewInit) belong to the globals below (compiler-generated, not
// annotated). The empty functions 0x484530 - 0x4845a0 are the atexit destructors of the function
// statics of 0x483b20 (shared empty ret; not annotated).


// GLOBAL: LEGORACERS2 0x53365c
const float cWeaponCorkScrew::m_CorkBuildTime = 4.5f;

// GLOBAL: LEGORACERS2 0x533660
const float cWeaponCorkScrew::m_CorkFireTime = 0.0f;

// External linkage: pickupmanager.cpp reads the same pooled -2.0 (0x533728).

// Static description of the spinner that rides along (0x573a80).
// GLOBAL: LEGORACERS2 0x573a80
sInitSpinner MyInitSpinnerCO = sInitSpinner(sInitCObject(cObjectControl(0, 0, 0, 0, 0, 0, 0, 0, 0, 0), &String24("NoName"), &String24(g_emptyName)),
	Vector(0.0f, 0.0f, 1.0f), 600.0f, Vector(0.0f, 0.0f, 0.0f), 0.0f, 0.0f, 0.0f);

// Static description of the drill model (0x573eb8).
// GLOBAL: LEGORACERS2 0x573eb8
sInitGeneralMobile MyInitDrillTipGM = sInitGeneralMobile(sInitCObject(cObjectControl(0, 0, 0, 0, 0, 0, 0, 0, 0, 0), &String24("NoName"), &String24(g_emptyName)),
	sInitMobilePhysics(sPlacementDesc(Vector(0.0f, 0.0f, 2.67f), sDescQuat(Vector(0.0f, 0.0f, 0.0f), 1.0f),
		0.0f, 0.5f, 0), 1.0f, MatDiag(1.0f, 1.0f, 1.0f)),
	sDescFileName("game data\\common\\weapons\\corkscrew\\models\\corkscrew_drill.md2"), 0, 0, 0);

// The description the weapon pool creates the corkscrews from (0x573fb0).
// GLOBAL: LEGORACERS2 0x573fb0
sInitWeaponSlizer DefaultLWCorkScrewInit = sInitLegoWeapon(sInitGeneralMobile(sInitCObject(cObjectControl(0, 0, 0, 0, 0, 0, 0, 0, 0, 0), &String24("NoName"), &String24(g_emptyName)),
	sInitMobilePhysics(sPlacementDesc(Vector(0.0f, 0.0f, 0.0f), sDescQuat(Vector(0.0f, 0.0f, 0.0f), 1.0f),
		0.0f, 1.0f, 0), 1.0f, MatDiag(1.0f, 1.0f, 1.0f)),
	sFileName("game data\\common\\weapons\\corkscrew\\models\\corkscrew_rocket.md2"), 0), "Weapon slizer");

// FUNCTION: LEGORACERS2 0x483a50
cWeaponCorkScrew::cWeaponCorkScrew(sInitLegoWeapon* p_desc) : cWeapon(p_desc)
{
	m_unk0x180 = tWeaponCorkscrew;
	m_trailTextures[0] = -1;
}

// SYNTHETIC: LEGORACERS2 0x483ae0
// cWeaponCorkScrew::`scalar deleting destructor'

// FUNCTION: LEGORACERS2 0x483b00
cWeaponCorkScrew::~cWeaponCorkScrew()
{
}

// FUNCTION: LEGORACERS2 0x483b20
void cWeaponCorkScrew::InitialiseObject()
{
	// The drill and the spinner are named after the weapon.
	strcpy(MyInitDrillTipGM.m_parentName.m_name, m_name.m_name);
	strcpy(MyInitDrillTipGM.m_name.m_name, m_name.m_name);
	strcat(MyInitDrillTipGM.m_name.m_name, "Drill");
	strcpy(MyInitSpinnerCO.m_parentName.m_name, MyInitDrillTipGM.m_name.m_name);
	strcpy(MyInitSpinnerCO.m_name.m_name, MyInitDrillTipGM.m_name.m_name);
	strcat(MyInitSpinnerCO.m_name.m_name, "SPN");

	if (!(GetControl().GetMemAlloced())) {
		cSoundInterface* sound = cSoundInterface::GetSoundSystem(1);
		String24 launch("Launch");
		String24 flyLoop("FlyLoop");
		String24 explode("Explode");
		String24 drill("Drill");

		static sFileName SFXFile1("Game Data\\sounds\\weapons\\csfire.vag");
		static sFileName SFXFile2("Game Data\\sounds\\weapons\\loops\\CSfly.vag");
		static sFileName SFXFile3("Game Data\\sounds\\weapons\\bhhit.vag");
		static sFileName SFXFile4("Game Data\\sounds\\weapons\\loops\\CSDrill.vag");
		static sInitSoundEffect SFXLaunch(launch, SFXFile1, m_name);
		static sInitSoundEffect SFXFire(flyLoop, SFXFile2, m_name);
		static sInitSoundEffect SFXExplode(explode, SFXFile3, m_name);
		static sInitSoundEffect SFXDrill(drill, SFXFile4, m_name);

		sound->SfxAddSound(&SFXLaunch, this, 0);
		sound->SfxAddSound(&SFXFire, this, 0);
		sound->SfxAddSound(&SFXExplode, this, 0);
		sound->SfxAddSound(&SFXDrill, this, 0);

		m_sounds[0] = sound->SfxGetSound(this, &launch);
		m_sounds[0]->SetVol(1.0f, 1.0f);
		m_sounds[0]->SetPitch(1.0f);
		m_sounds[0]->SetFlags(0x1c0);
		m_sounds[0]->StopSound();

		m_sounds[1] = sound->SfxGetSound(this, &flyLoop);
		m_sounds[1]->SetVol(1.0f, 1.0f);
		m_sounds[1]->SetPitch(1.0f);
		m_sounds[1]->SetFlags(0x5c0);
		m_sounds[1]->StopSound();

		m_sounds[2] = sound->SfxGetSound(this, &explode);
		m_sounds[2]->SetVol(1.0f, 1.0f);
		m_sounds[2]->SetPitch(1.0f);
		m_sounds[2]->SetFlags(0x1c0);
		m_sounds[2]->StopSound();

		m_sounds[3] = sound->SfxGetSound(this, &drill);
		m_sounds[3]->SetVol(1.0f, 1.0f);
		m_sounds[3]->SetPitch(1.0f);
		m_sounds[3]->SetFlags(0x5c0);
		m_sounds[3]->StopSound();

		m_drill = new cGeneralMobile(12, &MyInitDrillTipGM);
		m_drill->GetControl().SetNoAutoDelete(1);

		m_spinner = new cSpinner(&MyInitSpinnerCO);
		m_spinner->GetControl().SetNoAutoDelete(1);

		if (m_trailTextures[0] == -1) {
			m_trailTextures[0] = gpRenderer->LoadTexture("Game data\\common\\textures\\corkscrew_trail_01.tga", 0, -1, 1, 1);
			m_trailTextures[1] = gpRenderer->LoadTexture("Game data\\common\\textures\\corkscrew_trail_02.tga", 0, -1, 1, 1);
			m_trailTextures[2] = gpRenderer->LoadTexture("Game data\\common\\textures\\corkscrew_trail_03.tga", 0, -1, 1, 1);
			m_trailTextures[3] = gpRenderer->LoadTexture("Game data\\common\\textures\\corkscrew_trail_04.tga", 0, -1, 1, 1);
		}

		m_sensor = new cCorkscrewSensor;
		m_sensor->GetControl().SetNoAutoDelete(1);
	}

	cWeapon::InitialiseObject();
	m_sensor->InitialiseObject();

	GetControl().SetRenderSleep(1);

	GetControl().SetUpdateSleep(1);

	GetControl().SetPhysicsSleep(1);

	cCollisionSystem::DisableCollisions(GetCollisionObject());
	cCollisionSystem::DisableCollisions(m_sensor->GetCollisionObject());
	cObjectControl& flags = GetControl(); // UNSURE-REF: reference local reproduces original order; author intent unverified
	flags.SetAIData(tAIDataWeapon);
	m_drill->InitialiseObject();
	m_spinner->InitialiseObject();

	{
		cObjectControl& flags = m_drill->GetControl(); // UNSURE-REF: reference local reproduces original order; author intent unverified
		if (flags.GetRenderSleep() != 1) {
			flags.RenderSleep = 1;

			if (!(flags.GetRenderSleep())) {
				flags.NoRenderInterp = 1;
			}
		}
	}
	{
		cObjectControl& flags = m_drill->GetControl(); // UNSURE-REF: reference local reproduces original order; author intent unverified
		flags.SetUpdateSleep(1);
	}
	{
		cObjectControl& flags = m_drill->GetControl(); // UNSURE-REF: reference local reproduces original order; author intent unverified
		flags.SetPhysicsSleep(1);
	}
	{
		cObjectControl& flags = m_sensor->GetControl(); // UNSURE-REF: reference local reproduces original order; author intent unverified
		flags.SetPhysicsSleep(1);
	}
	{
		cObjectControl& flags = m_sensor->GetControl(); // UNSURE-REF: reference local reproduces original order; author intent unverified
		flags.SetUpdateSleep(1);
	}

	Vector up;
	up.m_x = 0.0f;
	up.m_y = 1.0f;
	up.m_z = 0.0f;
	m_trailDir = up;
	m_skidmark = -1;
	InitEngineEffect();
}

// FUNCTION: LEGORACERS2 0x4845b0
void cWeaponCorkScrew::ShutDownObject()
{
	cCollisionSystem::DisableCollisions(GetCollisionObject());
	cCollisionSystem::DisableCollisions(m_sensor->GetCollisionObject());
	m_spinner->ShutDownObject();
	m_drill->ShutDownObject();
	m_sensor->ShutDownObject();
	cWeapon::ShutDownObject();
	gpRenderer->UnloadTexture(m_trailTextures[3], 1);
	gpRenderer->UnloadTexture(m_trailTextures[2], 1);
	gpRenderer->UnloadTexture(m_trailTextures[1], 1);
	gpRenderer->UnloadTexture(m_trailTextures[0], 1);

	if (m_sensor) {
		delete m_sensor;
	}

	if (m_spinner) {
		delete m_spinner;
	}

	if (m_drill) {
		delete m_drill;
	}

	cSoundInterface* sound = cSoundInterface::GetSoundSystem(1);
	sound->SfxRemoveSound(m_sounds[3]);
	sound->SfxRemoveSound(m_sounds[2]);
	sound->SfxRemoveSound(m_sounds[1]);
	sound->SfxRemoveSound(m_sounds[0]);
}

// FUNCTION: LEGORACERS2 0x4846c0
void cWeaponCorkScrew::ActivateWeapon(cLegoRacer* p_owner)
{
	cWeapon::ActivateWeapon(p_owner);
	cMobilePhysics::m_physicsGroup = m_unk0x190->m_physicsGroup;
	cCollisionSystem::DisableCollisions(GetCollisionObject());
	cCollisionSystem::DisableCollisions(m_drill->GetCollisionObject());
	cCollisionSystem::DisableCollisions(m_sensor->GetCollisionObject());
	cBGRA colour;
	colour.m_blue = 0xff;
	colour.m_green = 0xff;
	colour.m_red = 0x80;
	colour.m_alpha = 0x80;
	m_ringColour1 = colour;
	colour.m_blue = 0xff;
	colour.m_green = 0xff;
	colour.m_red = 0x10;
	colour.m_alpha = 0x80;
	m_ringColour2 = colour;
	m_corkState = tCorkScrewStateIdle;
}

// FUNCTION: LEGORACERS2 0x484750
void cWeaponCorkScrew::UseWeapon()
{
	m_state = tWeaponStateReleased;
	m_flightTime = 0.0f;
	m_speed = 50.0f;
	m_corkState = tCorkScrewStateLaunch;

	GetControl().SetRenderSleep(0);
	GetControl().SetPhysicsSleep(0);
	m_drill->GetControl().SetRenderSleep(0);
	m_drill->GetControl().SetPhysicsSleep(0);
	m_sensor->GetControl().SetPhysicsSleep(0);
	m_sensor->GetControl().SetUpdateSleep(0);

	m_kartOffset.m_z = 0.0f;
	m_kartOffset.m_x = 0.0f;
	m_kartOffset.m_y = 2.0f;

	Matrix mat;
	mat = *m_unk0x190->GetOrientation();
	// rt7, REAL BUG: the original reads columns 1 and 2 (mat + 4 / + 0x10 / + 0x1c and + 8 / + 0x14 / + 0x20);
	// we read columns 0 and 1 (the demo's first divergence on Mars, frame 6544)
	m_heading.Set(mat.m_m[0][1], mat.m_m[1][1], mat.m_m[2][1]);
	m_thrust.Set(mat.m_m[0][2], mat.m_m[1][2], mat.m_m[2][2]);
	m_thrust *= 1500.0f;

	// The kart's velocity, scaled, becomes ours.
	Vector* kartVel = &m_unk0x190->GetCurrentMobile()->GetVel();
	*kartVel *= m_mass;
	FUN_inline_MobileBody()->m_p = *kartVel;

	cCollisionSystem::EnableCollisions(GetCollisionObject());
	cCollisionSystem::EnableCollisions(m_sensor->GetCollisionObject());
	m_unk0x1f0 = 0;
	m_wantedHeading = m_heading;
	m_sounds[0]->StartSound();
	m_sounds[1]->StartSound();
	m_sounds[1]->SetVol(0.0f, 0.0f);
	m_trailFrame = 0;
	m_fireReleased = 0;
}

// FUNCTION: LEGORACERS2 0x484960
void cWeaponCorkScrew::DeactivateWeapon()
{
	cCollisionSystem::DisableCollisions(GetCollisionObject());
	cCollisionSystem::DisableCollisions(m_sensor->GetCollisionObject());

	GetControl().SetRenderSleep(1);

	GetControl().SetPhysicsSleep(1);

	cObjectControl* drillFlags = &m_drill->GetControl();
	if (drillFlags->GetRenderSleep() != 1) {
		drillFlags->RenderSleep = 1;

		if (!(drillFlags->GetRenderSleep())) {
			drillFlags->NoRenderInterp = 1;
		}
	}

	drillFlags = &m_drill->GetControl();
	drillFlags->SetPhysicsSleep(1);

	cObjectControl* sensorFlags = &m_sensor->GetControl();
	if (sensorFlags->GetRenderSleep() != 1) {
		sensorFlags->RenderSleep = 1;

		if (!(sensorFlags->GetRenderSleep())) {
			sensorFlags->NoRenderInterp = 1;
		}
	}

	sensorFlags = &m_sensor->GetControl();
	sensorFlags->SetPhysicsSleep(1);

	cWeapon::DeactivateWeapon();
	m_sounds[1]->StopSound();
	m_sounds[3]->StopSound();
	m_corkState = tCorkScrewStateIdle;
}

// FUNCTION: LEGORACERS2 0x484a60
int cWeaponCorkScrew::UpdateObject(float p_time)
{
	int result = cWeapon::UpdateObject(p_time);
	cInputDevice* device;
	Matrix ownerMat;

	m_unk0x190->GetControlData(0);

	if (m_unk0x190->m_racerControl != tRacerControlHuman) {
		device = 0;
	} else {
		cController* record = gpControlInterface->GetController(m_unk0x190, 0, 0, 1);
		if (!record) {
			device = 0;
		} else {
			device = record->GetRealDevice();
			if (!device) {
				device = 0;
			} else {
				device = device->IsAForceFeedbackDevice() ? device : 0;
			}
		}
	}

	m_flightTime = p_time + m_flightTime;
	if (m_flightTime <= 0.5f) {
		float t = m_flightTime + 0.5f;
		m_sounds[1]->SetVol(t, t);
		m_sounds[1]->SetPitch(1.5f - m_flightTime);
	} else {
		m_sounds[1]->SetVol(1.0f, 1.0f);
		m_sounds[1]->SetPitch(1.0f);
	}

	switch (m_corkState) {
	case tCorkScrewStateLaunch:
		this->SetRot(*m_unk0x190->GetOrientation());
		m_corkState = tCorkScrewStateRise;
		if (device) {
			device->ApplyJolt(1.0f);
		}
		m_sensor->m_physicsGroup = m_unk0x190->m_physicsGroup;
		// fall through
	case tCorkScrewStateRise: {
		Vector* pos = &m_pos;
		*pos = m_kartOffset;

		ownerMat = *m_unk0x190->GetOrientation();
		*pos *= ownerMat;

		Vector* ownerPos = m_unk0x190->GetPosition();
		pos->m_x = pos->m_x + ownerPos->m_x;
		pos->m_y = ownerPos->m_y + pos->m_y;
		pos->m_z = ownerPos->m_z + pos->m_z;
		m_kartOffset.m_y = m_kartOffset.m_y + 0.1f;

		result = 1;
		if (m_flightTime < 0.5f) {
			break;
		}

		if (device) {
			device->ApplyJolt(0.5f);
		}

		m_p.m_x = p_time * m_thrust.m_x + m_p.m_x;
		m_p.m_y = p_time * m_thrust.m_y + m_p.m_y;
		m_p.m_z = p_time * m_thrust.m_z + m_p.m_z;
		Vector* vel = &m_vel;
		FUN_inline_CorkScale(vel, &m_p, m_invMass);
		m_corkState = tCorkScrewStateFly;
		m_wantedVel = m_vel;
		m_hit = 0;

		Vector probe = m_pos;
		probe.m_x = p_time * vel->m_x + probe.m_x;
		probe.m_y = p_time * vel->m_y + probe.m_y;
		probe.m_z = p_time * vel->m_z + probe.m_z;
		m_sensor->SetSensorPosition(probe, m_heading, *vel);
	}
		// fall through
	case tCorkScrewStateFly: {
		sRawInput* input = m_unk0x190->GetControlData(0);
		unsigned int keys = input->m_buttons[1] | (input->m_buttons[0] << 8);

		m_heading.m_x = (m_wantedHeading.m_x - m_heading.m_x) * p_time * 10.0f + m_heading.m_x;
		m_heading.m_y = (m_wantedHeading.m_y - m_heading.m_y) * p_time * 10.0f + m_heading.m_y;
		m_heading.m_z = (m_wantedHeading.m_z - m_heading.m_z) * p_time * 10.0f + m_heading.m_z;
		Vector* dir = &m_heading;
		dir->Normalise();

		// Steer: take the heading in the body's frame without its sideways part, and rebuild the
		// orientation from it.
		Matrix mat = *this->GetMatrix();
		dir->TransposedMatMul(mat);
		dir->m_x = 0.0f;
		*dir *= mat;
		dir->Normalise();

		Vector col(mat.m_m[0][2], mat.m_m[1][2], mat.m_m[2][2]);
		Vector side;
		side.Cross(*dir, col);
		side.Normalise();

		Vector up;
		up.Cross(side, *dir);
		FUN_inline_CorkColumn(mat, 0, side.m_x, side.m_y, side.m_z);
		FUN_inline_CorkColumn(mat, 1, dir->m_x, dir->m_y, dir->m_z);
		FUN_inline_CorkColumn(mat, 2, up.m_x, up.m_y, up.m_z);

		Quaternion rot;
		rot = mat;
		this->SetRot(rot);

		if (keys & 8) {
			if (m_flightTime > 0.6 && m_fireReleased == 0) {
				Quaternion saved = *this->GetRot();

				Vector back;
				back.m_x = 0.0f;
				back.m_y = 0.0f;
				back.m_z = -2.0f;
				back *= mat;

				Vector* pos = this->GetPos();
				back.m_x = back.m_x + pos->m_x;
				back.m_y = back.m_y + pos->m_y;
				back.m_z = back.m_z + pos->m_z;
				m_unk0x190->SetPosition(back, 0);
				m_unk0x190->SetOrientation(saved, 0);
			}
		} else {
			m_fireReleased = 1;
			if (m_unk0x190->m_mode == tRacerModeDriving) {
				((cLegoNormalRacer*) m_unk0x190)->m_unk0x1f8->m_hitCooldown = 0.5f;
			}
		}

		if (m_flightTime > 5.0f || m_hit) {
			StopFurrow();
			DeactivateWeapon();
			gTheGameManager.m_pEffectsManager->m_pExplosionManager->InitiateBlastRing(m_pos, 1.0f, 15.0f, 2.65f, 0.0f, m_ringColour1, m_ringColour2, 0);
			gTheGameManager.m_pEffectsManager->m_pExplosionManager->InitiateFireball(m_pos, 1.0f);

			if (m_hit && gpRenderer->m_detailLevel >= 4) {
				gTheGameManager.m_pEffectsManager->m_pExplosionManager->Initiate(Vector(m_pos.m_x, m_pos.m_y + 1.0f, m_pos.m_z), 1.0f, 0x10);
			}

			m_sounds[2]->StartSound();
		}

		float capped = m_flightTime < 4.0f ? m_flightTime : 4.0f;
		m_speed = 50.0f - capped * 2.5f;
		UpdateEngineEffect();
		result = 1;
	}
	}

	return result;
}

// FUNCTION: LEGORACERS2 0x485110
void cWeaponCorkScrew::Render()
{
	sCorkQuad* quad = m_trailQuads;
	cObject::Render();

	if (m_corkState == tCorkScrewStateFly) {

		for (int i = 8; i != 0; i--) {
			int key = gpRenderer->GetZOrder(&quad->m_verts[0].m_pos);
			gpRenderer->m_caches[0]->Add(tPolygon, 0, quad, key);
			quad++;
		}
	}
}

// FUNCTION: LEGORACERS2 0x485160
void cWeaponCorkScrew::AddFurrow(Vector* p_pos, int p_flag)
{
	Vector pos = *p_pos;
	cEffectSkidmarks* trails = gTheGameManager.m_pEffectsManager->m_pCorkFurrow;

	if (m_skidmark == -1) {
		m_skidmark = trails->StartSkidmark(1.5f, pos, m_trailDir, cBGRA(0x10, 0x10, 0x10, 0x20));
	}
	else {
		// one ternary of two colour temporaries: orig dark in the dead p_pos slot, grey in the p_flag slot (F8)
		trails->AddSkidmark(m_skidmark, pos, m_trailDir, p_flag ? cBGRA(0x10, 0x10, 0x10, 0x20) : cBGRA(0x80, 0x80, 0x80, 0xff));
	}
	m_sounds[3]->StartSound();
}

// FUNCTION: LEGORACERS2 0x485240
void cWeaponCorkScrew::StopFurrow()
{
	if (m_skidmark != -1) {
		gTheGameManager.m_pEffectsManager->m_pCorkFurrow->CloseSkidmark(m_skidmark);
		m_sounds[3]->StopSound();
	}
}

// FUNCTION: LEGORACERS2 0x485270
void cWeaponCorkScrew::InitEngineEffect()
{
	int texture = m_trailTextures[0];
	cBGRA col;
	col.m_blue = 0xff;
	col.m_green = 0xff;
	col.m_red = 0xff;
	col.m_alpha = 0xff;
	sCorkQuad* quad = m_trailQuads;

	for (int i = 8; i != 0; i--) {
		quad->m_unk0x04 = 2;
		quad->m_texture = texture;
		quad->m_verts[0].m_u = 0.0f;
		quad->m_verts[1].m_u = 1.0f;
		quad->m_verts[2].m_u = 0.0f;
		quad->m_verts[3].m_u = 1.0f;
		quad->m_verts[0].m_v = 1.0f;
		quad->m_verts[1].m_v = 1.0f;
		quad->m_verts[2].m_v = 0.0f;
		quad->m_verts[3].m_v = 0.0f;
		quad->m_verts[0].m_colour = col;
		quad->m_verts[1].m_colour = col;
		quad->m_verts[2].m_colour = col;
		quad->m_verts[3].m_colour = col;
		quad++;
	}
}

// File-local constant: VC6 emits fld/fst. Named after the original's static address (0x533728) so
// reccmp pairs it with the static it is paired to by alignment; match-only name (D9).
static const float s_533728 = -2.0f;

// FUNCTION: LEGORACERS2 0x4852e0
void cWeaponCorkScrew::UpdateEngineEffect()
{
	Matrix mat = *this->GetMatrix();
	int random = rand();
	float half = 0.75f;
	float depth = s_533728;
	float step = (float) ((random & 0x1f) + 0x10) * 0.00390625f;
	sCorkQuad* quad = m_trailQuads;

	for (int i = 8; i != 0; i--) {
		Vector corner;

		quad->m_texture = m_trailTextures[m_trailFrame >> 1];

		corner.m_x = -half;
		corner.m_y = half;
		corner.m_z = depth;
		corner *= mat;
		corner.m_x = corner.m_x + m_pos.m_x;
		corner.m_y = corner.m_y + m_pos.m_y;
		corner.m_z = corner.m_z + m_pos.m_z;
		quad->m_verts[0].m_pos = corner;

		corner.m_x = half;
		corner.m_y = half;
		corner.m_z = depth;
		corner *= mat;
		corner.m_x = corner.m_x + m_pos.m_x;
		corner.m_y = corner.m_y + m_pos.m_y;
		corner.m_z = corner.m_z + m_pos.m_z;
		quad->m_verts[1].m_pos = corner;

		corner.m_x = -half;
		corner.m_y = -half;
		corner.m_z = depth;
		corner *= mat;
		corner.m_x = corner.m_x + m_pos.m_x;
		corner.m_y = corner.m_y + m_pos.m_y;
		corner.m_z = corner.m_z + m_pos.m_z;
		quad->m_verts[2].m_pos = corner;

		corner.m_x = half;
		corner.m_y = -half;
		corner.m_z = depth;
		corner *= mat;
		corner.m_x = corner.m_x + m_pos.m_x;
		corner.m_y = corner.m_y + m_pos.m_y;
		corner.m_z = corner.m_z + m_pos.m_z;
		quad->m_verts[3].m_pos = corner;

		depth = depth - step;
		half = half - 0.09f;
		quad++;
	}

	m_trailFrame++;
	if (m_trailFrame == 8) {
		m_trailFrame = 0;
	}
}



// FUNCTION: LEGORACERS2 0x485520
int cWeaponCorkScrew::PreparePhysics()
{
	if (m_corkState == tCorkScrewStateFly) {
		m_t = Vector(0.0f, 0.0f, 0.0f);
		m_w = Vector(0.0f, 0.0f, 0.0f);
		m_l = Vector(0.0f, 0.0f, 0.0f);
		m_f = Vector(0.0f, 0.0f, 0.0f);

		cCollisionInfo hit;
		if (m_sensor->GetSensorInfo(&hit)) {
			m_wantedHeading = hit.m_normal;
			float back = hit.m_depth - 1.2f;

			Vector target = *m_sensor->GetPos();
			target.AddScaled(m_sensor->m_sweepDir, -back);
			target -= m_pos;
			target.Normalise();

			m_wantedVel.SetScaled(target, m_speed);

			Vector trail = *m_sensor->GetPos();
			trail.AddScaled(m_sensor->m_sweepDir, -hit.m_depth);
			m_trailDir = m_wantedHeading;
			AddFurrow(&trail, 0);
			return 0;
		}

		StopFurrow();
		m_hit = 1;
		m_wantedVel = m_vel;
	}

	return 0;
}

// FUNCTION: LEGORACERS2 0x4857b0
int cWeaponCorkScrew::UpdatePhysics()
{
	if (m_corkState == tCorkScrewStateFly) {
		float jitter;
		cRandom* random = cRandom::GetRandomWrapper();
		if (random->m_criticalEnabled == 0) {
			jitter = 0.0f;
		} else {
			jitter = (random->m_float0.FUN_inline_Next() - 1.0f) * 0.5f;
		}

		Vector diff = m_wantedVel;
		diff -= m_vel;
		float step = cMobilePhysics::DeltaTime;
		m_vel.AddScaled(diff, step * 10.0f);
		m_pos.AddScaled(m_vel, cMobilePhysics::DeltaTime);
		m_p = m_vel;

		Vector smoke = m_pos;
		smoke.m_y = smoke.m_y - 0.5f;
		gTheGameManager.m_pEffectsManager->m_pDustPuffs->MakeDustParticle(smoke, cBGRA(0x80, 0x80, 0x80, 0x80), 0.5f, jitter + 0.5f);

		Vector ahead = m_pos;
		ahead.AddScaled(m_vel, cMobilePhysics::DeltaTime);
		m_sensor->SetSensorPosition(ahead, m_heading, m_vel);
		return 1;
	}

	return 0;
}

// FUNCTION: LEGORACERS2 0x485980
void cWeaponCorkScrew::CollisionCallBack(cCollisionInfo* p_info, cPhysicsCollInfo& p_phys)
{
	m_hit = 1;
}

// FUNCTION: LEGORACERS2 0x485990
int cWeaponCorkScrew::PreventCollisionImpulse(cCollisionInfo* p_contact)
{
	cObject* other = p_contact->m_objects[0]->m_owner;
	if (this == other) {
		other = p_contact->m_objects[1]->m_owner;
	}

	other->ProcessMessage(g_hitByCorkScrew, this);

	if (other->m_pPhysicsObject->IsMobile(0)) {
		// char local + if/return (as 0x410d70): the if folds to `and 1` after the char's movsx is fixed
		int pathed = other->m_pPhysicsObject->m_pathedMobile;
		char notPathed = ~pathed;
		if (notPathed & 1) {
			return 1;
		}
		return 0;
	}

	return 0;
}
