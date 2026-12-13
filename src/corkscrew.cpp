#include "speedconv.h"
#include "gamestatics.h"
#include "corkscrew.h"
#include "unk447190.h"

#include "maths.h"
#include "objflags.h"
#include "random.h"
#include "stubs.h"
#include "unk679e34.h"
#include "descinit.h"
#include "controller.h"
#include "dustpuffs.h"
#include "eventnames.h"
#include "soundmanager.h"
#include "spinner.h"

#include <stdlib.h>
#include <string.h>

// Unit 0x483530 - 0x485a10. 0x483530 / 0x483540 is the 2 pi initialiser pair (maths.h). The jmp
// thunk + initialiser pairs 0x483550 / 0x483560 (NoName), 0x483570 / 0x483580,
// 0x4835a0 / 0x4835b0, 0x4835d0 / 0x4835e0 (g_unk0x573a80), 0x4836d0 / 0x4836e0 (g_unk0x573eb8) and
// 0x483870 / 0x483880 (g_unk0x573fb0) belong to the globals below (compiler-generated, not
// annotated). The empty functions 0x484530 - 0x4845a0 are the atexit destructors of the function
// statics of 0x483b20 (shared empty ret; not annotated).

#define CS_F32(off) (*(float*) ((char*) this + (off)))
#define CS_I32(off) (*(int*) ((char*) this + (off)))
#define CS_V3(off) (*(Vector*) ((char*) this + (off)))
#define CS_BODY (*(cMobilePhysics*) ((char*) this + 0x58)) // the cMobilePhysics base without the null check

// GLOBAL: LEGORACERS2 0x53365c
const float cWeaponCorkScrew::m_CorkBuildTime = 4.5f;

// GLOBAL: LEGORACERS2 0x533660
const float cWeaponCorkScrew::m_CorkFireTime = 0.0f;

// External linkage: pickupmanager.cpp reads the same pooled -2.0 (0x533728).
extern const float g_unk0x533728;
// GLOBAL: LEGORACERS2 0x533728
const float g_unk0x533728 = -2.0f;

// Static description of the spinner that rides along (0x573a80).
// GLOBAL: LEGORACERS2 0x573a80
sSpinnerDescInit g_unk0x573a80 = sSpinnerDescInit(sInitCObject(cObjectControl(0, 0, 0, 0, 0, 0, 0, 0, 0, 0), &String24("NoName"), &String24(g_unk0x553888)),
	Vector(0.0f, 0.0f, 1.0f), 600.0f, Vector(0.0f, 0.0f, 0.0f), 0.0f, 0.0f, 0.0f);

// Static description of the drill model (0x573eb8).
// GLOBAL: LEGORACERS2 0x573eb8
sInitGeneralMobile g_unk0x573eb8 = sInitGeneralMobile(sInitCObject(cObjectControl(0, 0, 0, 0, 0, 0, 0, 0, 0, 0), &String24("NoName"), &String24(g_unk0x553888)),
	sInitMobilePhysics(sPlacementDesc(Vector(0.0f, 0.0f, 2.67f), sDescQuat(Vector(0.0f, 0.0f, 0.0f), 1.0f),
		0.0f, 0.5f, 0), 1.0f, MatDiag(1.0f, 1.0f, 1.0f)),
	sDescFileName("game data\\common\\weapons\\corkscrew\\models\\corkscrew_drill.md2"), 0, 0, 0);

// The description the weapon pool creates the corkscrews from (0x573fb0).
// GLOBAL: LEGORACERS2 0x573fb0
sInitGeneralMobile g_unk0x573fb0 = sWeaponDescInit(sInitGeneralMobile(sInitCObject(cObjectControl(0, 0, 0, 0, 0, 0, 0, 0, 0, 0), &String24("NoName"), &String24(g_unk0x553888)),
	sInitMobilePhysics(sPlacementDesc(Vector(0.0f, 0.0f, 0.0f), sDescQuat(Vector(0.0f, 0.0f, 0.0f), 1.0f),
		0.0f, 1.0f, 0), 1.0f, MatDiag(1.0f, 1.0f, 1.0f)),
	sFileName("game data\\common\\weapons\\corkscrew\\models\\corkscrew_rocket.md2"), 0), "Weapon slizer");

// FUNCTION: LEGORACERS2 0x483a50
cWeaponCorkScrew::cWeaponCorkScrew(sGeneralMobileDesc* p_desc) : cWeapon(p_desc)
{
	m_unk0x180 = 4;
	m_unk0x218[0] = -1;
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
	strcpy(g_unk0x573eb8.m_head.m_parentName.m_name, m_name.m_name);
	strcpy(g_unk0x573eb8.m_head.m_name.m_name, m_name.m_name);
	strcat(g_unk0x573eb8.m_head.m_name.m_name, "Drill");
	strcpy(g_unk0x573a80.m_head.m_parentName.m_name, g_unk0x573eb8.m_head.m_name.m_name);
	strcpy(g_unk0x573a80.m_head.m_name.m_name, g_unk0x573eb8.m_head.m_name.m_name);
	strcat(g_unk0x573a80.m_head.m_name.m_name, "SPN");

	if (!(m_flags.FUN_inline_Bits() & 0x800000)) {
		cSoundInterface* sound = cSoundInterface::GetSoundSystem(1);
		String24 launch("Launch");
		String24 flyLoop("FlyLoop");
		String24 explode("Explode");
		String24 drill("Drill");

		static sFileName s_launchFile("Game Data\\sounds\\weapons\\csfire.vag");
		static sFileName s_flyFile("Game Data\\sounds\\weapons\\loops\\CSfly.vag");
		static sFileName s_hitFile("Game Data\\sounds\\weapons\\bhhit.vag");
		static sFileName s_drillFile("Game Data\\sounds\\weapons\\loops\\CSDrill.vag");
		static sInitSoundEffect s_launchDesc(launch, s_launchFile, m_name);
		static sInitSoundEffect s_flyDesc(flyLoop, s_flyFile, m_name);
		static sInitSoundEffect s_hitDesc(explode, s_hitFile, m_name);
		static sInitSoundEffect s_drillDesc(drill, s_drillFile, m_name);

		sound->SfxAddSound(&s_launchDesc, this, 0);
		sound->SfxAddSound(&s_flyDesc, this, 0);
		sound->SfxAddSound(&s_hitDesc, this, 0);
		sound->SfxAddSound(&s_drillDesc, this, 0);

		m_unk0x5ac[0] = sound->SfxGetSound(this, &launch);
		m_unk0x5ac[0]->SetVol(1.0f, 1.0f);
		m_unk0x5ac[0]->SetPitch(1.0f);
		m_unk0x5ac[0]->SetFlags(0x1c0);
		m_unk0x5ac[0]->StopSound();

		m_unk0x5ac[1] = sound->SfxGetSound(this, &flyLoop);
		m_unk0x5ac[1]->SetVol(1.0f, 1.0f);
		m_unk0x5ac[1]->SetPitch(1.0f);
		m_unk0x5ac[1]->SetFlags(0x5c0);
		m_unk0x5ac[1]->StopSound();

		m_unk0x5ac[2] = sound->SfxGetSound(this, &explode);
		m_unk0x5ac[2]->SetVol(1.0f, 1.0f);
		m_unk0x5ac[2]->SetPitch(1.0f);
		m_unk0x5ac[2]->SetFlags(0x1c0);
		m_unk0x5ac[2]->StopSound();

		m_unk0x5ac[3] = sound->SfxGetSound(this, &drill);
		m_unk0x5ac[3]->SetVol(1.0f, 1.0f);
		m_unk0x5ac[3]->SetPitch(1.0f);
		m_unk0x5ac[3]->SetFlags(0x5c0);
		m_unk0x5ac[3]->StopSound();

		m_unk0x1f4 = new cGeneralMobile(12, (sGeneralMobileDesc*) &g_unk0x573eb8);
		m_unk0x1f4->m_flags.NoAutoDelete = 1;

		m_unk0x1f8 = new cSpinner((sObjectDesc*) &g_unk0x573a80);
		m_unk0x1f8->m_flags.NoAutoDelete = 1;

		if (m_unk0x218[0] == -1) {
			m_unk0x218[0] = gpRenderer->LoadTexture("Game data\\common\\textures\\corkscrew_trail_01.tga", 0, -1, 1, 1);
			m_unk0x218[1] = gpRenderer->LoadTexture("Game data\\common\\textures\\corkscrew_trail_02.tga", 0, -1, 1, 1);
			m_unk0x218[2] = gpRenderer->LoadTexture("Game data\\common\\textures\\corkscrew_trail_03.tga", 0, -1, 1, 1);
			m_unk0x218[3] = gpRenderer->LoadTexture("Game data\\common\\textures\\corkscrew_trail_04.tga", 0, -1, 1, 1);
		}

		m_unk0x208 = new cCorkscrewSensor;
		m_unk0x208->m_flags.NoAutoDelete = 1;
	}

	cWeapon::InitialiseObject();
	m_unk0x208->InitialiseObject();

	m_flags.FUN_inline_SetFlagNotify(8);

	m_flags.FUN_inline_SetFlag(4);

	m_flags.FUN_inline_SetFlag(2);

	FUN_004b9830((cCollisionObject*) GetCollisionObject());
	FUN_004b9830((cCollisionObject*) m_unk0x208->GetCollisionObject());
	cObjectControl& flags = m_flags; // UNSURE-REF: reference local reproduces original order; author intent unverified
	flags.FUN_inline_SetMask(0xffe09fff, 0x8000);
	m_unk0x1f4->InitialiseObject();
	m_unk0x1f8->InitialiseObject();

	{
		cObjectControl& flags = m_unk0x1f4->m_flags; // UNSURE-REF: reference local reproduces original order; author intent unverified
		if ((flags.FUN_inline_Bits() & 8) != 8) {
			flags.FUN_inline_Or(8);

			if (!(flags.FUN_inline_Bits() & 8)) {
				flags.FUN_inline_Or(0x2000000);
			}
		}
	}
	{
		cObjectControl& flags = m_unk0x1f4->m_flags; // UNSURE-REF: reference local reproduces original order; author intent unverified
		if ((flags.FUN_inline_Bits() & 4) != 4) {
			flags.FUN_inline_Or(4);
		}
	}
	{
		cObjectControl& flags = m_unk0x1f4->m_flags; // UNSURE-REF: reference local reproduces original order; author intent unverified
		if ((flags.FUN_inline_Bits() & 2) != 2) {
			flags.FUN_inline_Or(2);
		}
	}
	{
		cObjectControl& flags = m_unk0x208->m_flags; // UNSURE-REF: reference local reproduces original order; author intent unverified
		if ((flags.FUN_inline_Bits() & 2) != 2) {
			flags.FUN_inline_Or(2);
		}
	}
	{
		cObjectControl& flags = m_unk0x208->m_flags; // UNSURE-REF: reference local reproduces original order; author intent unverified
		if ((flags.FUN_inline_Bits() & 4) != 4) {
			flags.FUN_inline_Or(4);
		}
	}

	Vector up;
	up.m_x = 0.0f;
	up.m_y = 1.0f;
	up.m_z = 0.0f;
	m_unk0x1dc = up;
	m_unk0x204 = -1;
	InitEngineEffect();
}

// FUNCTION: LEGORACERS2 0x4845b0
void cWeaponCorkScrew::ShutDownObject()
{
	FUN_004b9830((cCollisionObject*) GetCollisionObject());
	FUN_004b9830((cCollisionObject*) m_unk0x208->GetCollisionObject());
	m_unk0x1f8->ShutDownObject();
	m_unk0x1f4->ShutDownObject();
	m_unk0x208->ShutDownObject();
	cWeapon::ShutDownObject();
	gpRenderer->UnloadTexture(m_unk0x218[3], 1);
	gpRenderer->UnloadTexture(m_unk0x218[2], 1);
	gpRenderer->UnloadTexture(m_unk0x218[1], 1);
	gpRenderer->UnloadTexture(m_unk0x218[0], 1);

	if (m_unk0x208) {
		delete m_unk0x208;
	}

	if (m_unk0x1f8) {
		delete m_unk0x1f8;
	}

	if (m_unk0x1f4) {
		delete m_unk0x1f4;
	}

	cSoundInterface* sound = cSoundInterface::GetSoundSystem(1);
	sound->SfxRemoveSound(m_unk0x5ac[3]);
	sound->SfxRemoveSound(m_unk0x5ac[2]);
	sound->SfxRemoveSound(m_unk0x5ac[1]);
	sound->SfxRemoveSound(m_unk0x5ac[0]);
}

// FUNCTION: LEGORACERS2 0x4846c0
void cWeaponCorkScrew::ActivateWeapon(cLegoRacer* p_owner)
{
	cWeapon::ActivateWeapon(p_owner);
	cMobilePhysics::m_physicsGroup = m_unk0x190->m_unk0x60;
	FUN_004b9830((cCollisionObject*) GetCollisionObject());
	FUN_004b9830((cCollisionObject*) m_unk0x1f4->GetCollisionObject());
	FUN_004b9830((cCollisionObject*) m_unk0x208->GetCollisionObject());
	cBGRA colour;
	colour.m_blue = 0xff;
	colour.m_green = 0xff;
	colour.m_red = 0x80;
	colour.m_alpha = 0x80;
	m_unk0x1fc = colour;
	colour.m_blue = 0xff;
	colour.m_green = 0xff;
	colour.m_red = 0x10;
	colour.m_alpha = 0x80;
	m_unk0x200 = colour;
	m_unk0x1a0 = 0;
}

// FUNCTION: LEGORACERS2 0x484750
void cWeaponCorkScrew::UseWeapon()
{
	m_unk0x184 = 4;
	m_unk0x19c = 0.0f;
	m_unk0x1e8 = 50.0f;
	m_unk0x1a0 = 1;

	m_flags.FUN_inline_ClearFlagNotify(8);
	m_flags.FUN_inline_ClearFlag(2);
	m_unk0x1f4->m_flags.FUN_inline_ClearFlagNotify(8);
	m_unk0x1f4->m_flags.FUN_inline_ClearFlag(2);
	m_unk0x208->m_flags.FUN_inline_ClearFlag(2);
	m_unk0x208->m_flags.FUN_inline_ClearFlag(4);

	m_unk0x1d0.m_z = 0.0f;
	m_unk0x1d0.m_x = 0.0f;
	m_unk0x1d0.m_y = 2.0f;

	Matrix mat;
	mat = *m_unk0x190->GetOrientation();
	// rt7, REAL BUG: the original reads columns 1 and 2 (mat + 4 / + 0x10 / + 0x1c and + 8 / + 0x14 / + 0x20);
	// we read columns 0 and 1 (the demo's first divergence on Mars, frame 6544)
	m_unk0x1ac.FUN_inline_Set(mat.m_m[0][1], mat.m_m[1][1], mat.m_m[2][1]);
	m_unk0x1c4.FUN_inline_Set(mat.m_m[0][2], mat.m_m[1][2], mat.m_m[2][2]);
	m_unk0x1c4 *= 1500.0f;

	// The kart's velocity, scaled, becomes ours.
	Vector* kartVel = &((cGeneralMobile*) m_unk0x190->GetCurrentMobile())->GetVel();
	*kartVel *= m_mass;
	FUN_inline_MobileBody()->m_p = *kartVel;

	FUN_004b9850(GetCollisionObject());
	FUN_004b9850(m_unk0x208->GetCollisionObject());
	m_unk0x1f0 = 0;
	m_unk0x1b8 = m_unk0x1ac;
	m_unk0x5ac[0]->StartSound();
	m_unk0x5ac[1]->StartSound();
	m_unk0x5ac[1]->SetVol(0.0f, 0.0f);
	m_unk0x228 = 0;
	m_unk0x1a8 = 0;
}

// FUNCTION: LEGORACERS2 0x484960
void cWeaponCorkScrew::DeactivateWeapon()
{
	FUN_004b9830((cCollisionObject*) GetCollisionObject());
	FUN_004b9830((cCollisionObject*) m_unk0x208->GetCollisionObject());

	m_flags.FUN_inline_SetFlagNotify(8);

	m_flags.FUN_inline_SetFlag(2);

	cObjectControl* drillFlags = &m_unk0x1f4->m_flags;
	if ((drillFlags->FUN_inline_Bits() & 8) != 8) {
		drillFlags->FUN_inline_Or(8);

		if (!(drillFlags->FUN_inline_Bits() & 8)) {
			drillFlags->FUN_inline_Or(0x2000000);
		}
	}

	drillFlags = &m_unk0x1f4->m_flags;
	if ((drillFlags->FUN_inline_Bits() & 2) != 2) {
		drillFlags->FUN_inline_Or(2);
	}

	cObjectControl* sensorFlags = &m_unk0x208->m_flags;
	if ((sensorFlags->FUN_inline_Bits() & 8) != 8) {
		sensorFlags->FUN_inline_Or(8);

		if (!(sensorFlags->FUN_inline_Bits() & 8)) {
			sensorFlags->FUN_inline_Or(0x2000000);
		}
	}

	sensorFlags = &m_unk0x208->m_flags;
	if ((sensorFlags->FUN_inline_Bits() & 2) != 2) {
		sensorFlags->FUN_inline_Or(2);
	}

	cWeapon::DeactivateWeapon();
	m_unk0x5ac[1]->StopSound();
	m_unk0x5ac[3]->StopSound();
	m_unk0x1a0 = 0;
}

// FUNCTION: LEGORACERS2 0x484a60
int cWeaponCorkScrew::UpdateObject(float p_time)
{
	int result = cWeapon::UpdateObject(p_time);
	cInputDevice* device;
	Matrix ownerMat;

	m_unk0x190->GetControlData(0);

	if (m_unk0x190->m_unk0x68 != 1) {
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

	m_unk0x19c = p_time + m_unk0x19c;
	if (m_unk0x19c <= 0.5f) {
		float t = m_unk0x19c + 0.5f;
		m_unk0x5ac[1]->SetVol(t, t);
		m_unk0x5ac[1]->SetPitch(1.5f - m_unk0x19c);
	} else {
		m_unk0x5ac[1]->SetVol(1.0f, 1.0f);
		m_unk0x5ac[1]->SetPitch(1.0f);
	}

	switch (m_unk0x1a0) {
	case 1:
		CS_BODY.SetRot(*m_unk0x190->GetOrientation());
		m_unk0x1a0 = 2;
		if (device) {
			device->ApplyJolt(1.0f);
		}
		*(int*) ((char*) m_unk0x208 + 0xf4) = m_unk0x190->m_unk0x60;
		// fall through
	case 2: {
		Vector* pos = &m_pos;
		*pos = m_unk0x1d0;

		ownerMat = *m_unk0x190->GetOrientation();
		*pos *= ownerMat;

		Vector* ownerPos = m_unk0x190->GetPosition();
		pos->m_x = pos->m_x + ownerPos->m_x;
		pos->m_y = ownerPos->m_y + pos->m_y;
		pos->m_z = ownerPos->m_z + pos->m_z;
		m_unk0x1d0.m_y = m_unk0x1d0.m_y + 0.1f;

		if (m_unk0x19c < 0.5f) {
			return 1;
		}

		if (device) {
			device->ApplyJolt(0.5f);
		}

		CS_F32(0x100) = p_time * m_unk0x1c4.m_x + CS_F32(0x100);
		CS_F32(0x104) = p_time * m_unk0x1c4.m_y + CS_F32(0x104);
		CS_F32(0x108) = p_time * m_unk0x1c4.m_z + CS_F32(0x108);
		Vector* vel = &m_vel;
		FUN_inline_CorkScale(vel, &CS_V3(0x100), CS_F32(0x17c));
		m_unk0x1a0 = 3;
		m_unk0x20c = m_vel;
		m_unk0x1a4 = 0;

		Vector probe = m_pos;
		probe.m_x = p_time * vel->m_x + probe.m_x;
		probe.m_y = p_time * vel->m_y + probe.m_y;
		probe.m_z = p_time * vel->m_z + probe.m_z;
		m_unk0x208->SetSensorPosition(probe, m_unk0x1ac, *vel);
	}
		// fall through
	case 3: {
		unsigned char* flags = (unsigned char*) m_unk0x190->GetControlData(0);
		unsigned int keys = flags[1] | (flags[0] << 8);

		m_unk0x1ac.m_x = (m_unk0x1b8.m_x - m_unk0x1ac.m_x) * p_time * 10.0f + m_unk0x1ac.m_x;
		m_unk0x1ac.m_y = (m_unk0x1b8.m_y - m_unk0x1ac.m_y) * p_time * 10.0f + m_unk0x1ac.m_y;
		m_unk0x1ac.m_z = (m_unk0x1b8.m_z - m_unk0x1ac.m_z) * p_time * 10.0f + m_unk0x1ac.m_z;
		Vector* dir = &m_unk0x1ac;
		dir->Normalise();

		// Steer: take the heading in the body's frame without its sideways part, and rebuild the
		// orientation from it.
		Matrix mat = *CS_BODY.GetMatrix();
		dir->TransposedMatMul(mat);
		dir->m_x = 0.0f;
		*dir *= mat;
		dir->Normalise();

		Vector col(mat.m_m[0][2], mat.m_m[1][2], mat.m_m[2][2]);
		Vector side;
		side.FUN_inline_Cross(*dir, col);
		side.Normalise();

		Vector up;
		up.FUN_inline_Cross(side, *dir);
		FUN_inline_CorkColumn(mat, 0, side.m_x, side.m_y, side.m_z);
		FUN_inline_CorkColumn(mat, 1, dir->m_x, dir->m_y, dir->m_z);
		FUN_inline_CorkColumn(mat, 2, up.m_x, up.m_y, up.m_z);

		Quaternion rot;
		rot = mat;
		CS_BODY.SetRot(rot);

		if (keys & 8) {
			if (m_unk0x19c > 0.6 && m_unk0x1a8 == 0) {
				Quaternion saved = *CS_BODY.GetRot();

				Vector back;
				back.m_x = 0.0f;
				back.m_y = 0.0f;
				back.m_z = -2.0f;
				back *= mat;

				Vector* pos = CS_BODY.GetPos();
				back.m_x = back.m_x + pos->m_x;
				back.m_y = back.m_y + pos->m_y;
				back.m_z = back.m_z + pos->m_z;
				m_unk0x190->SetPosition(back, 0);
				m_unk0x190->SetOrientation(saved, 0);
			}
		} else {
			m_unk0x1a8 = 1;
			if (m_unk0x190->m_unk0xdc == 1) {
				((sWeaponKartExtra*) ((cLegoNormalRacer*) m_unk0x190)->m_unk0x1f8)->m_unk0x22c = 0.5f;
			}
		}

		if (m_unk0x19c > 5.0f || m_unk0x1a4) {
			StopFurrow();
			DeactivateWeapon();
			((cExplosionManager*) gTheGameManager.m_pEffectsManager->m_pExplosionManager)->InitiateBlastRing(m_pos, 1.0f, 15.0f, 2.65f, 0.0f, m_unk0x1fc, m_unk0x200, 0);
			((cCorkSpawnerView*) gTheGameManager.m_pEffectsManager->m_pExplosionManager)->InitiateFireball(&m_pos, 1.0f);

			if (m_unk0x1a4 && gpRenderer->m_detailLevel >= 4) {
				((cCorkSpawnerView*) gTheGameManager.m_pEffectsManager->m_pExplosionManager)->Initiate(&Vector(m_pos.m_x, m_pos.m_y + 1.0f, m_pos.m_z), 1.0f, 0x10);
			}

			m_unk0x5ac[2]->StartSound();
		}

		float capped = m_unk0x19c < 4.0f ? m_unk0x19c : 4.0f;
		m_unk0x1e8 = 50.0f - capped * 2.5f;
		UpdateEngineEffect();
		return 1;
	}
	}

	return result;
}

// FUNCTION: LEGORACERS2 0x485110
void cWeaponCorkScrew::Render()
{
	sCorkQuad* quad = m_unk0x22c;
	cObject::Render();

	if (m_unk0x1a0 == 3) {

		for (int i = 8; i != 0; i--) {
			int key = gpRenderer->GetZOrder(&quad->m_verts[0].m_unk0x00);
			gpRenderer->m_caches[0]->Add(tPolygon, 0, quad, key);
			quad++;
		}
	}
}

// FUNCTION: LEGORACERS2 0x485160
void cWeaponCorkScrew::AddFurrow(Vector* p_pos, int p_flag)
{
	Vector pos = *p_pos;
	cCorkTrailView* trails = (cCorkTrailView*) gTheGameManager.m_pEffectsManager->m_pCorkFurrow;

	if (m_unk0x204 == -1) {
		m_unk0x204 = trails->StartSkidmark(1.5f, &pos, &m_unk0x1dc, (unsigned int*) &cBGRA(0x10, 0x10, 0x10, 0x20));
	}
	else {
		// one ternary of two colour temporaries: orig dark in the dead p_pos slot, grey in the p_flag slot (F8)
		trails->AddSkidmark(m_unk0x204, &pos, &m_unk0x1dc, p_flag ? (unsigned int*) &cBGRA(0x10, 0x10, 0x10, 0x20) : (unsigned int*) &cBGRA(0x80, 0x80, 0x80, 0xff));
	}
	m_unk0x5ac[3]->StartSound();
}

// FUNCTION: LEGORACERS2 0x485240
void cWeaponCorkScrew::StopFurrow()
{
	if (m_unk0x204 != -1) {
		((cCorkTrailView*) gTheGameManager.m_pEffectsManager->m_pCorkFurrow)->CloseSkidmark(&m_unk0x204);
		m_unk0x5ac[3]->StopSound();
	}
}

// FUNCTION: LEGORACERS2 0x485270
void cWeaponCorkScrew::InitEngineEffect()
{
	int texture = m_unk0x218[0];
	cBGRA col;
	col.m_blue = 0xff;
	col.m_green = 0xff;
	col.m_red = 0xff;
	col.m_alpha = 0xff;
	unsigned int white = *(unsigned int*) &col;
	sCorkQuad* quad = m_unk0x22c;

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
		quad->m_verts[0].m_colour = white;
		quad->m_verts[1].m_colour = white;
		quad->m_verts[2].m_colour = white;
		quad->m_verts[3].m_colour = white;
		quad++;
	}
}

// FUNCTION: LEGORACERS2 0x4852e0
void cWeaponCorkScrew::UpdateEngineEffect()
{
	Matrix mat = *CS_BODY.GetMatrix();
	int random = rand();
	float half = 0.75f;
	float depth = g_unk0x533728;
	float step = (float) ((random & 0x1f) + 0x10) * 0.00390625f;
	sCorkQuad* quad = m_unk0x22c;

	for (int i = 8; i != 0; i--) {
		Vector corner;

		quad->m_texture = m_unk0x218[m_unk0x228 >> 1];

		corner.m_x = -half;
		corner.m_y = half;
		corner.m_z = depth;
		corner *= mat;
		corner.m_x = corner.m_x + m_pos.m_x;
		corner.m_y = corner.m_y + m_pos.m_y;
		corner.m_z = corner.m_z + m_pos.m_z;
		quad->m_verts[0].m_unk0x00 = corner;

		corner.m_x = half;
		corner.m_y = half;
		corner.m_z = depth;
		corner *= mat;
		corner.m_x = corner.m_x + m_pos.m_x;
		corner.m_y = corner.m_y + m_pos.m_y;
		corner.m_z = corner.m_z + m_pos.m_z;
		quad->m_verts[1].m_unk0x00 = corner;

		corner.m_x = -half;
		corner.m_y = -half;
		corner.m_z = depth;
		corner *= mat;
		corner.m_x = corner.m_x + m_pos.m_x;
		corner.m_y = corner.m_y + m_pos.m_y;
		corner.m_z = corner.m_z + m_pos.m_z;
		quad->m_verts[2].m_unk0x00 = corner;

		corner.m_x = half;
		corner.m_y = -half;
		corner.m_z = depth;
		corner *= mat;
		corner.m_x = corner.m_x + m_pos.m_x;
		corner.m_y = corner.m_y + m_pos.m_y;
		corner.m_z = corner.m_z + m_pos.m_z;
		quad->m_verts[3].m_unk0x00 = corner;

		depth = depth - step;
		half = half - 0.09f;
		quad++;
	}

	m_unk0x228++;
	if (m_unk0x228 == 8) {
		m_unk0x228 = 0;
	}
}



static inline void FUN_inline_CorkScale(float p_s, Vector& p_out, const Vector& p_v)
{
	p_out.m_x = p_s * p_v.m_x;
	p_out.m_y = p_s * p_v.m_y;
	p_out.m_z = p_s * p_v.m_z;
}

// FUNCTION: LEGORACERS2 0x485520
int cWeaponCorkScrew::PreparePhysics()
{
	if (m_unk0x1a0 == 3) {
		CS_V3(0x160) = Vector(0.0f, 0.0f, 0.0f);
		CS_V3(0x124) = Vector(0.0f, 0.0f, 0.0f);
		CS_V3(0x10c) = Vector(0.0f, 0.0f, 0.0f);
		CS_V3(0x154) = Vector(0.0f, 0.0f, 0.0f);

		sContact hit;
		if (m_unk0x208->GetSensorInfo(&hit)) {
			m_unk0x1b8 = hit.m_unk0x0c;
			float back = hit.m_unk0x24 - 1.2f;

			Vector target = *((cMobilePhysics*) ((char*) m_unk0x208 + 0x58))->GetPos();
			target.AddScaled(*(Vector*) ((char*) m_unk0x208 + 0x194), -back);
			target -= m_pos;
			target.Normalise();

			FUN_inline_CorkScale(m_unk0x1e8, m_unk0x20c, target);

			Vector trail = *((cMobilePhysics*) ((char*) m_unk0x208 + 0x58))->GetPos();
			trail.AddScaled(*(Vector*) ((char*) m_unk0x208 + 0x194), -hit.m_unk0x24);
			m_unk0x1dc = m_unk0x1b8;
			AddFurrow(&trail, 0);
			return 0;
		}

		StopFurrow();
		m_unk0x1a4 = 1;
		m_unk0x20c = m_vel;
	}

	return 0;
}

// FUNCTION: LEGORACERS2 0x4857b0
int cWeaponCorkScrew::UpdatePhysics()
{
	if (m_unk0x1a0 == 3) {
		float jitter;
		cRandom* random = cRandom::GetRandomWrapper();
		if (random->m_unk0x48 == 0) {
			jitter = 0.0f;
		} else {
			jitter = (random->m_float0.FUN_inline_Next() - 1.0f) * 0.5f;
		}

		Vector diff = m_unk0x20c;
		diff -= m_vel;
		float step = cMobilePhysics::DeltaTime;
		m_vel.AddScaled(diff, step * 10.0f);
		m_pos.AddScaled(m_vel, cMobilePhysics::DeltaTime);
		CS_V3(0x100) = m_vel;

		Vector smoke = m_pos;
		smoke.m_y = smoke.m_y - 0.5f;
		gTheGameManager.m_pEffectsManager->m_pDustPuffs->MakeDustParticle(smoke, cBGRA(0x80, 0x80, 0x80, 0x80), 0.5f, jitter + 0.5f);

		Vector ahead = m_pos;
		ahead.AddScaled(m_vel, cMobilePhysics::DeltaTime);
		m_unk0x208->SetSensorPosition(ahead, m_unk0x1ac, m_vel);
		return 1;
	}

	return 0;
}

// FUNCTION: LEGORACERS2 0x485980
void cWeaponCorkScrew::CollisionCallBack(cCollisionInfo* p_info, cPhysicsCollInfo& p_phys)
{
	m_unk0x1a4 = 1;
}

// FUNCTION: LEGORACERS2 0x485990
int cWeaponCorkScrew::PreventCollisionImpulse(sContact* p_contact)
{
	cObject* other = p_contact->m_shapeA->m_owner;
	if (this == other) {
		other = p_contact->m_shapeB->m_owner;
	}

	other->ProcessMessage(g_hitByCorkScrew, this);

	if (other->m_pPhysicsObject->IsMobile(0)) {
		// char local + if/return (as 0x410d70): the if folds to `and 1` after the char's movsx is fixed
		int flags = *(int*) &other->m_pPhysicsObject->m_unk0x0c;
		char notFlags = ~flags;
		if (notFlags & 1) {
			return 1;
		}
		return 0;
	}

	return 0;
}
