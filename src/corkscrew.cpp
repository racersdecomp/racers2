#include "speedconv.h"
#include "gamestatics.h"
#include "corkscrew.h"

#include "maths.h"
#include "objflags.h"
#include "random.h"
#include "stubs.h"
#include "unk679e34.h"
#include "weapondesc.h"

#include <stdlib.h>
#include <string.h>

// Unit 0x483530 - 0x485a10. 0x483530 / 0x483540 is the 2 pi initialiser pair (maths.h). The jmp
// thunk + initialiser pairs 0x483550 / 0x483560 (NoName), 0x483570 / 0x483580,
// 0x4835a0 / 0x4835b0, 0x4835d0 / 0x4835e0 (g_unk0x573a80), 0x4836d0 / 0x4836e0 (g_unk0x573eb8) and
// 0x483870 / 0x483880 (g_unk0x573fb0) belong to the globals below (compiler-generated, not
// annotated). The empty functions 0x484530 - 0x4845a0 are the atexit destructors of the function
// statics of 0x483b20 (shared empty ret; not annotated).

// The corkscrew offers its input device force feedback (slot 0x24 asks, slot 0x34 rumbles).
class cCorkInputDevice {
public:
	virtual void VTable0x00();
	virtual void VTable0x04();
	virtual void VTable0x08();
	virtual void VTable0x0c();
	virtual void VTable0x10();
	virtual void VTable0x14();
	virtual void VTable0x18();
	virtual void VTable0x1c();
	virtual void VTable0x20();
	virtual int VTable0x24();
	virtual void VTable0x28();
	virtual void VTable0x2c();
	virtual void VTable0x30();
	virtual void VTable0x34(float p_strength);
};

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
sSpinnerDescInit g_unk0x573a80 = sSpinnerDescInit(sObjectDescHeader(0, String24("NoName"), String24(g_unk0x553888)),
	sDescVec3(0.0f, 0.0f, 1.0f), 600.0f, sDescVec3(0.0f, 0.0f, 0.0f), 0.0f, 0.0f, 0.0f);

// Static description of the drill model (0x573eb8).
// GLOBAL: LEGORACERS2 0x573eb8
sMobileDescBitsInit g_unk0x573eb8 = sMobileDescBitsInit(sObjectDescHeader(0, String24("NoName"), String24(g_unk0x553888)),
	sMobilePlaceInit(sDescPlacement(sDescVec3(0.0f, 0.0f, 2.67f), sDescQuat(sDescVec3(0.0f, 0.0f, 0.0f), 1.0f),
		0.0f, 0.5f, 0.0f), 1.0f, sDescVec3(1.0f, 1.0f, 1.0f)),
	sDescFileName("game data\\common\\weapons\\corkscrew\\models\\corkscrew_drill.md2"), 0);

// The description the weapon pool creates the corkscrews from (0x573fb0).
// GLOBAL: LEGORACERS2 0x573fb0
sMobileDescInit g_unk0x573fb0 = sWeaponDescInit(sMobileDescInit(sObjectDescHeader(0, String24("NoName"), String24(g_unk0x553888)),
	sMobilePlaceInit(sDescPlacement(sDescVec3(0.0f, 0.0f, 0.0f), sDescQuat(sDescVec3(0.0f, 0.0f, 0.0f), 1.0f),
		0.0f, 1.0f, 0.0f), 1.0f, sDescVec3(1.0f, 1.0f, 1.0f)),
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

	if (!(m_flags & 0x800000)) {
		cSoundInterface* sound = FUN_004af2f0(1);
		String24 launch("Launch");
		String24 flyLoop("FlyLoop");
		String24 explode("Explode");
		String24 drill("Drill");

		static sFileName s_launchFile("Game Data\\sounds\\weapons\\csfire.vag");
		static sFileName s_flyFile("Game Data\\sounds\\weapons\\loops\\CSfly.vag");
		static sFileName s_hitFile("Game Data\\sounds\\weapons\\bhhit.vag");
		static sFileName s_drillFile("Game Data\\sounds\\weapons\\loops\\CSDrill.vag");
		static sSoundDesc s_launchDesc(launch, s_launchFile, m_name);
		static sSoundDesc s_flyDesc(flyLoop, s_flyFile, m_name);
		static sSoundDesc s_hitDesc(explode, s_hitFile, m_name);
		static sSoundDesc s_drillDesc(drill, s_drillFile, m_name);

		sound->VTable0x34(&s_launchDesc, this, 0);
		sound->VTable0x34(&s_flyDesc, this, 0);
		sound->VTable0x34(&s_hitDesc, this, 0);
		sound->VTable0x34(&s_drillDesc, this, 0);

		m_unk0x5ac[0] = sound->VTable0x44(this, &launch);
		m_unk0x5ac[0]->VTable0x18(1.0f, 1.0f);
		m_unk0x5ac[0]->VTable0x1c(1.0f);
		m_unk0x5ac[0]->VTable0x08(0x1c0);
		m_unk0x5ac[0]->VTable0x38();

		m_unk0x5ac[1] = sound->VTable0x44(this, &flyLoop);
		m_unk0x5ac[1]->VTable0x18(1.0f, 1.0f);
		m_unk0x5ac[1]->VTable0x1c(1.0f);
		m_unk0x5ac[1]->VTable0x08(0x5c0);
		m_unk0x5ac[1]->VTable0x38();

		m_unk0x5ac[2] = sound->VTable0x44(this, &explode);
		m_unk0x5ac[2]->VTable0x18(1.0f, 1.0f);
		m_unk0x5ac[2]->VTable0x1c(1.0f);
		m_unk0x5ac[2]->VTable0x08(0x1c0);
		m_unk0x5ac[2]->VTable0x38();

		m_unk0x5ac[3] = sound->VTable0x44(this, &drill);
		m_unk0x5ac[3]->VTable0x18(1.0f, 1.0f);
		m_unk0x5ac[3]->VTable0x1c(1.0f);
		m_unk0x5ac[3]->VTable0x08(0x5c0);
		m_unk0x5ac[3]->VTable0x38();

		m_unk0x1f4 = new cGeneralMobile(12, (sGeneralMobileDesc*) &g_unk0x573eb8);
		m_unk0x1f4->m_flags |= 0x400000;

		m_unk0x1f8 = new cSpinner((sObjectDesc*) &g_unk0x573a80);
		m_unk0x1f8->m_flags |= 0x400000;

		if (m_unk0x218[0] == -1) {
			m_unk0x218[0] = g_renderer->LoadTexture("Game data\\common\\textures\\corkscrew_trail_01.tga", 0, -1, 1, 1);
			m_unk0x218[1] = g_renderer->LoadTexture("Game data\\common\\textures\\corkscrew_trail_02.tga", 0, -1, 1, 1);
			m_unk0x218[2] = g_renderer->LoadTexture("Game data\\common\\textures\\corkscrew_trail_03.tga", 0, -1, 1, 1);
			m_unk0x218[3] = g_renderer->LoadTexture("Game data\\common\\textures\\corkscrew_trail_04.tga", 0, -1, 1, 1);
		}

		m_unk0x208 = new cCorkscrewSensor;
		m_unk0x208->m_flags |= 0x400000;
	}

	cWeapon::InitialiseObject();
	m_unk0x208->InitialiseObject();

	if ((m_flags & 8) != 8) {
		m_flags |= 8;

		if (!(m_flags & 8)) {
			m_flags |= 0x2000000;
		}
	}

	if ((m_flags & 4) != 4) {
		m_flags |= 4;
	}

	if ((m_flags & 2) != 2) {
		m_flags |= 2;
	}

	FUN_004b9830((cCollisionObject*) cMobilePhysics::m_unk0x08);
	FUN_004b9830((cCollisionObject*) m_unk0x208->cMobilePhysics::m_unk0x08);
	unsigned int& flags = m_flags;
	flags = (flags & 0xffe09fff) | 0x8000;
	m_unk0x1f4->InitialiseObject();
	m_unk0x1f8->InitialiseObject();

	{
		unsigned int& flags = m_unk0x1f4->m_flags;
		if ((flags & 8) != 8) {
			flags |= 8;

			if (!(flags & 8)) {
				flags |= 0x2000000;
			}
		}
	}
	{
		unsigned int& flags = m_unk0x1f4->m_flags;
		if ((flags & 4) != 4) {
			flags |= 4;
		}
	}
	{
		unsigned int& flags = m_unk0x1f4->m_flags;
		if ((flags & 2) != 2) {
			flags |= 2;
		}
	}
	{
		unsigned int& flags = m_unk0x208->m_flags;
		if ((flags & 2) != 2) {
			flags |= 2;
		}
	}
	{
		unsigned int& flags = m_unk0x208->m_flags;
		if ((flags & 4) != 4) {
			flags |= 4;
		}
	}

	Vector up;
	up.m_x = 0.0f;
	up.m_y = 1.0f;
	up.m_z = 0.0f;
	m_unk0x1dc = up;
	m_unk0x204 = -1;
	FUN_00485270();
}

// FUNCTION: LEGORACERS2 0x4845b0
void cWeaponCorkScrew::ShutDownObject()
{
	FUN_004b9830((cCollisionObject*) cMobilePhysics::m_unk0x08);
	FUN_004b9830((cCollisionObject*) m_unk0x208->cMobilePhysics::m_unk0x08);
	m_unk0x1f8->ShutDownObject();
	m_unk0x1f4->ShutDownObject();
	m_unk0x208->ShutDownObject();
	cWeapon::ShutDownObject();
	g_renderer->UnloadTexture(m_unk0x218[3], 1);
	g_renderer->UnloadTexture(m_unk0x218[2], 1);
	g_renderer->UnloadTexture(m_unk0x218[1], 1);
	g_renderer->UnloadTexture(m_unk0x218[0], 1);

	if (m_unk0x208) {
		delete m_unk0x208;
	}

	if (m_unk0x1f8) {
		delete m_unk0x1f8;
	}

	if (m_unk0x1f4) {
		delete m_unk0x1f4;
	}

	cSoundInterface* sound = FUN_004af2f0(1);
	sound->VTable0x3c(m_unk0x5ac[3]);
	sound->VTable0x3c(m_unk0x5ac[2]);
	sound->VTable0x3c(m_unk0x5ac[1]);
	sound->VTable0x3c(m_unk0x5ac[0]);
}

// FUNCTION: LEGORACERS2 0x4846c0
void cWeaponCorkScrew::ActivateWeapon(int p_owner)
{
	cWeapon::ActivateWeapon(p_owner);
	int owner = m_unk0x190->m_unk0x60;
	// match-only: the store goes through a pointer so the body load after it stays below it (Q6).
	int* slot = &CS_I32(0xf4);
	*slot = owner;
	FUN_004b9830((cCollisionObject*) cMobilePhysics::m_unk0x08);
	FUN_004b9830((cCollisionObject*) m_unk0x1f4->cMobilePhysics::m_unk0x08);
	FUN_004b9830((cCollisionObject*) m_unk0x208->cMobilePhysics::m_unk0x08);
	sCorkColour colour;
	colour.m_r = 0xff;
	colour.m_g = 0xff;
	colour.m_b = 0x80;
	colour.m_a = 0x80;
	m_unk0x1fc = colour;
	colour.m_r = 0xff;
	colour.m_g = 0xff;
	colour.m_b = 0x10;
	colour.m_a = 0x80;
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

	FUN_inline_ClearFlagNotify(&m_flags, 8);
	FUN_inline_ClearFlag(&m_flags, 2);
	FUN_inline_ClearFlagNotify(&m_unk0x1f4->m_flags, 8);
	FUN_inline_ClearFlag(&m_unk0x1f4->m_flags, 2);
	FUN_inline_ClearFlag(&m_unk0x208->m_flags, 2);
	FUN_inline_ClearFlag(&m_unk0x208->m_flags, 4);

	m_unk0x1d0.m_z = 0.0f;
	m_unk0x1d0.m_x = 0.0f;
	m_unk0x1d0.m_y = 2.0f;

	Matrix mat;
	mat.FUN_004a4d30(m_unk0x190->VTable0x58());
	// rt7, REAL BUG: the original reads columns 1 and 2 (mat + 4 / + 0x10 / + 0x1c and + 8 / + 0x14 / + 0x20);
	// we read columns 0 and 1 (the demo's first divergence on Mars, frame 6544)
	m_unk0x1ac.FUN_inline_Set(mat.m_m[0][1], mat.m_m[1][1], mat.m_m[2][1]);
	m_unk0x1c4.FUN_inline_Set(mat.m_m[0][2], mat.m_m[1][2], mat.m_m[2][2]);
	m_unk0x1c4 *= 1500.0f;

	// The kart's velocity, scaled, becomes ours.
	// match-only: the scale read through a float pointer (ilsolve: the m_178 value named in its own local); likely a typed
	// cWeapon member in the original (header lane).
	float* scaleSrc = &CS_F32(0x178);
	float scale = *scaleSrc;
	Vector* kartVel = &m_unk0x190->m_unk0x1e8->m_unk0x118;
	kartVel->m_x = scale * kartVel->m_x;
	kartVel->m_y = scale * kartVel->m_y;
	kartVel->m_z = scale * kartVel->m_z;
	FUN_inline_MobileBody()->m_unk0xa8 = *kartVel;

	FUN_004b9850(cMobilePhysics::m_unk0x08);
	FUN_004b9850(m_unk0x208->cMobilePhysics::m_unk0x08);
	m_unk0x1f0 = 0;
	m_unk0x1b8 = m_unk0x1ac;
	m_unk0x5ac[0]->VTable0x34();
	m_unk0x5ac[1]->VTable0x34();
	m_unk0x5ac[1]->VTable0x18(0.0f, 0.0f);
	m_unk0x228 = 0;
	m_unk0x1a8 = 0;
}

// FUNCTION: LEGORACERS2 0x484960
void cWeaponCorkScrew::DeactivateWeapon()
{
	FUN_004b9830((cCollisionObject*) cMobilePhysics::m_unk0x08);
	FUN_004b9830((cCollisionObject*) m_unk0x208->cMobilePhysics::m_unk0x08);

	if ((m_flags & 8) != 8) {
		m_flags |= 8;

		if (!(m_flags & 8)) {
			m_flags |= 0x2000000;
		}
	}

	if ((m_flags & 2) != 2) {
		m_flags |= 2;
	}

	unsigned int* drillFlags = &m_unk0x1f4->m_flags;
	if ((*drillFlags & 8) != 8) {
		*drillFlags |= 8;

		if (!(*drillFlags & 8)) {
			*drillFlags |= 0x2000000;
		}
	}

	drillFlags = &m_unk0x1f4->m_flags;
	if ((*drillFlags & 2) != 2) {
		*drillFlags |= 2;
	}

	unsigned int* sensorFlags = &m_unk0x208->m_flags;
	if ((*sensorFlags & 8) != 8) {
		*sensorFlags |= 8;

		if (!(*sensorFlags & 8)) {
			*sensorFlags |= 0x2000000;
		}
	}

	sensorFlags = &m_unk0x208->m_flags;
	if ((*sensorFlags & 2) != 2) {
		*sensorFlags |= 2;
	}

	cWeapon::DeactivateWeapon();
	m_unk0x5ac[1]->VTable0x38();
	m_unk0x5ac[3]->VTable0x38();
	m_unk0x1a0 = 0;
}

// FUNCTION: LEGORACERS2 0x484a60
int cWeaponCorkScrew::VTable0x18(float p_time)
{
	int result = cWeapon::VTable0x18(p_time);
	cCorkInputDevice* device;
	Matrix ownerMat;

	m_unk0x190->GetControlData(0);

	if (m_unk0x190->m_unk0x68 != 1) {
		device = 0;
	} else {
		cController* record = gpControlInterface->GetController(m_unk0x190, 0, 0, 1);
		if (!record) {
			device = 0;
		} else {
			device = (cCorkInputDevice*) record->GetRealDevice();
			if (!device) {
				device = 0;
			} else {
				device = device->VTable0x24() ? device : 0;
			}
		}
	}

	m_unk0x19c = p_time + m_unk0x19c;
	if (m_unk0x19c <= 0.5f) {
		float t = m_unk0x19c + 0.5f;
		m_unk0x5ac[1]->VTable0x18(t, t);
		m_unk0x5ac[1]->VTable0x1c(1.5f - m_unk0x19c);
	} else {
		m_unk0x5ac[1]->VTable0x18(1.0f, 1.0f);
		m_unk0x5ac[1]->VTable0x1c(1.0f);
	}

	switch (m_unk0x1a0) {
	case 1:
		CS_BODY.SetRot(m_unk0x190->VTable0x58());
		m_unk0x1a0 = 2;
		if (device) {
			device->VTable0x34(1.0f);
		}
		*(int*) ((char*) m_unk0x208 + 0xf4) = m_unk0x190->m_unk0x60;
		// fall through
	case 2: {
		Vector* pos = &m_pos;
		*pos = m_unk0x1d0;

		ownerMat.FUN_004a4d30(m_unk0x190->VTable0x58());
		pos->FUN_004a4e00(ownerMat);

		Vector* ownerPos = m_unk0x190->VTable0x54();
		pos->m_x = pos->m_x + ownerPos->m_x;
		pos->m_y = ownerPos->m_y + pos->m_y;
		pos->m_z = ownerPos->m_z + pos->m_z;
		m_unk0x1d0.m_y = m_unk0x1d0.m_y + 0.1f;

		if (m_unk0x19c < 0.5f) {
			return 1;
		}

		if (device) {
			device->VTable0x34(0.5f);
		}

		CS_F32(0x100) = p_time * m_unk0x1c4.m_x + CS_F32(0x100);
		CS_F32(0x104) = p_time * m_unk0x1c4.m_y + CS_F32(0x104);
		CS_F32(0x108) = p_time * m_unk0x1c4.m_z + CS_F32(0x108);
		Vector* vel = &m_unk0xc0;
		FUN_inline_CorkScale(vel, &CS_V3(0x100), CS_F32(0x17c));
		m_unk0x1a0 = 3;
		m_unk0x20c = m_unk0xc0;
		m_unk0x1a4 = 0;

		Vector probe = m_pos;
		probe.m_x = p_time * vel->m_x + probe.m_x;
		probe.m_y = p_time * vel->m_y + probe.m_y;
		probe.m_z = p_time * vel->m_z + probe.m_z;
		m_unk0x208->SetSensorPosition(&probe, &m_unk0x1ac, vel);
	}
		// fall through
	case 3: {
		cWeaponOwner::sUnk0x44a4f0* flags = m_unk0x190->GetControlData(0);
		unsigned int keys = flags->m_unk0x01 | ((unsigned char) flags->m_unk0x00 << 8);

		m_unk0x1ac.m_x = (m_unk0x1b8.m_x - m_unk0x1ac.m_x) * p_time * 10.0f + m_unk0x1ac.m_x;
		m_unk0x1ac.m_y = (m_unk0x1b8.m_y - m_unk0x1ac.m_y) * p_time * 10.0f + m_unk0x1ac.m_y;
		m_unk0x1ac.m_z = (m_unk0x1b8.m_z - m_unk0x1ac.m_z) * p_time * 10.0f + m_unk0x1ac.m_z;
		Vector* dir = &m_unk0x1ac;
		dir->FUN_004a4c80();

		// Steer: take the heading in the body's frame without its sideways part, and rebuild the
		// orientation from it.
		Matrix mat = *CS_BODY.GetMatrix();
		dir->TransposedMatMul(mat);
		dir->m_x = 0.0f;
		dir->FUN_004a4e00(mat);
		dir->FUN_004a4c80();

		sVec3C col(mat.m_m[0][2], mat.m_m[1][2], mat.m_m[2][2]);
		Vector side;
		side.FUN_inline_Cross(*dir, col);
		side.FUN_004a4c80();

		Vector up;
		up.FUN_inline_Cross(side, *dir);
		FUN_inline_CorkColumn(mat, 0, side.m_x, side.m_y, side.m_z);
		FUN_inline_CorkColumn(mat, 1, dir->m_x, dir->m_y, dir->m_z);
		FUN_inline_CorkColumn(mat, 2, up.m_x, up.m_y, up.m_z);

		Quaternion rot;
		rot = mat;
		CS_BODY.SetRot(&rot);

		if (keys & 8) {
			if (m_unk0x19c > 0.6 && m_unk0x1a8 == 0) {
				Quaternion saved = *CS_BODY.GetRot();

				Vector back;
				back.m_x = 0.0f;
				back.m_y = 0.0f;
				back.m_z = -2.0f;
				back.FUN_004a4e00(mat);

				Vector* pos = CS_BODY.GetPos();
				back.m_x = back.m_x + pos->m_x;
				back.m_y = back.m_y + pos->m_y;
				back.m_z = back.m_z + pos->m_z;
				m_unk0x190->VTable0x5c(&back, 0);
				m_unk0x190->VTable0x60(&saved, 0);
			}
		} else {
			m_unk0x1a8 = 1;
			if (m_unk0x190->m_unk0xdc == 1) {
				m_unk0x190->m_unk0x1f8->m_unk0x22c = 0.5f;
			}
		}

		if (m_unk0x19c > 5.0f || m_unk0x1a4) {
			StopFurrow();
			DeactivateWeapon();
			((cExplosionManager*) g_unk0x55449c->m_unk0x64)->InitiateBlastRing(&m_pos, 1.0f, 15.0f, 2.65f, 0.0f, m_unk0x1fc, m_unk0x200, 0);
			((cCorkSpawnerView*) g_unk0x55449c->m_unk0x64)->InitiateFireball(&m_pos, 1.0f);

			if (m_unk0x1a4 && gpRenderer->m_unk0x4d0 >= 4) {
				((cCorkSpawnerView*) g_unk0x55449c->m_unk0x64)->Initiate(&sVec3C(m_pos.m_x, m_pos.m_y + 1.0f, m_pos.m_z), 1.0f, 0x10);
			}

			m_unk0x5ac[2]->VTable0x34();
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
			int key = g_renderer->FUN_004bdf00(&quad->m_verts[0].m_unk0x00);
			g_renderer->m_unk0x7c->VTable0x00(3, 0, (cRenderGroup*) quad, key);
			quad++;
		}
	}
}

// 4-byte colour built on the stack (R, G, B, A).
struct sCorkColourT {
	sCorkColourT(unsigned char p_r, unsigned char p_g, unsigned char p_b, unsigned char p_a)
	{
		m_r = p_r;
		m_g = p_g;
		m_b = p_b;
		m_a = p_a;
	}
	unsigned char m_r, m_g, m_b, m_a;
};

// FUNCTION: LEGORACERS2 0x485160
void cWeaponCorkScrew::AddFurrow(Vector* p_pos, int p_flag)
{
	Vector pos = *p_pos;
	cCorkTrailView* trails = (cCorkTrailView*) g_unk0x55449c->m_unk0x70;

	if (m_unk0x204 == -1) {
		// match-only: life 1.5f passed as its bits (0x3fc00000) straight to the int-typed callee; the wrapper's
		// `*(int*) &p_life` went through the p_flag slot (orig `push 0x3fc00000`)
		m_unk0x204 = trails->FUN_inline_Real()->FUN_0047a780(0x3fc00000, (int) &pos, (int) &m_unk0x1dc, (int) &sCorkColourT(0x10, 0x10, 0x10, 0x20));
	}
	else {
		// one ternary of two colour temporaries: orig dark in the dead p_pos slot, grey in the p_flag slot (F8)
		trails->AddSkidmark(m_unk0x204, &pos, &m_unk0x1dc, p_flag ? (unsigned int*) &sCorkColourT(0x10, 0x10, 0x10, 0x20) : (unsigned int*) &sCorkColourT(0x80, 0x80, 0x80, 0xff));
	}
	m_unk0x5ac[3]->VTable0x34();
}

// FUNCTION: LEGORACERS2 0x485240
void cWeaponCorkScrew::StopFurrow()
{
	if (m_unk0x204 != -1) {
		((cCorkTrailView*) g_unk0x55449c->m_unk0x70)->CloseSkidmark(&m_unk0x204);
		m_unk0x5ac[3]->VTable0x38();
	}
}

// FUNCTION: LEGORACERS2 0x485270
void cWeaponCorkScrew::FUN_00485270()
{
	int texture = m_unk0x218[0];
	sCorkColour col;
	col.m_r = 0xff;
	col.m_g = 0xff;
	col.m_b = 0xff;
	col.m_a = 0xff;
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
		corner.FUN_004a4e00(mat);
		corner.m_x = corner.m_x + m_pos.m_x;
		corner.m_y = corner.m_y + m_pos.m_y;
		corner.m_z = corner.m_z + m_pos.m_z;
		quad->m_verts[0].m_unk0x00 = corner;

		corner.m_x = half;
		corner.m_y = half;
		corner.m_z = depth;
		corner.FUN_004a4e00(mat);
		corner.m_x = corner.m_x + m_pos.m_x;
		corner.m_y = corner.m_y + m_pos.m_y;
		corner.m_z = corner.m_z + m_pos.m_z;
		quad->m_verts[1].m_unk0x00 = corner;

		corner.m_x = -half;
		corner.m_y = -half;
		corner.m_z = depth;
		corner.FUN_004a4e00(mat);
		corner.m_x = corner.m_x + m_pos.m_x;
		corner.m_y = corner.m_y + m_pos.m_y;
		corner.m_z = corner.m_z + m_pos.m_z;
		quad->m_verts[2].m_unk0x00 = corner;

		corner.m_x = half;
		corner.m_y = -half;
		corner.m_z = depth;
		corner.FUN_004a4e00(mat);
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

// p_out += p_v * p_s (the scale stays on the FPU).
static inline void FUN_inline_CorkAddScaled(Vector& p_out, const Vector& p_v, float p_s)
{
	p_out.m_x = p_s * p_v.m_x + p_out.m_x;
	p_out.m_y = p_s * p_v.m_y + p_out.m_y;
	p_out.m_z = p_s * p_v.m_z + p_out.m_z;
}

// Same add-scaled with the scale first (the spelling of slizerdisk.cpp's exact 0x48c740: the scale is evaluated last).
static inline void FUN_inline_CorkAddScaledS(float p_s, Vector& p_v, const Vector& p_d)
{
	p_v.m_x = p_s * p_d.m_x + p_v.m_x;
	p_v.m_y = p_s * p_d.m_y + p_v.m_y;
	p_v.m_z = p_s * p_d.m_z + p_v.m_z;
}

static inline void FUN_inline_CorkScale(float p_s, Vector& p_out, const Vector& p_v)
{
	p_out.m_x = p_s * p_v.m_x;
	p_out.m_y = p_s * p_v.m_y;
	p_out.m_z = p_s * p_v.m_z;
}

// FUNCTION: LEGORACERS2 0x485520
int cWeaponCorkScrew::VTable0x24()
{
	if (m_unk0x1a0 == 3) {
		CS_V3(0x160) = sVec3C(0.0f, 0.0f, 0.0f);
		CS_V3(0x124) = sVec3C(0.0f, 0.0f, 0.0f);
		CS_V3(0x10c) = sVec3C(0.0f, 0.0f, 0.0f);
		CS_V3(0x154) = sVec3C(0.0f, 0.0f, 0.0f);

		sContact hit;
		if (m_unk0x208->GetSensorInfo(&hit)) {
			m_unk0x1b8 = hit.m_unk0x0c;
			float back = hit.m_unk0x24 - 1.2f;

			Vector target = *((cMobilePhysics*) ((char*) m_unk0x208 + 0x58))->GetPos();
			FUN_inline_CorkAddScaled(target, *(Vector*) ((char*) m_unk0x208 + 0x194), -back);
			target -= m_pos;
			target.FUN_004a4c80();

			FUN_inline_CorkScale(m_unk0x1e8, m_unk0x20c, target);

			Vector trail = *((cMobilePhysics*) ((char*) m_unk0x208 + 0x58))->GetPos();
			FUN_inline_CorkAddScaled(trail, *(Vector*) ((char*) m_unk0x208 + 0x194), -hit.m_unk0x24);
			m_unk0x1dc = m_unk0x1b8;
			AddFurrow(&trail, 0);
			return 0;
		}

		StopFurrow();
		m_unk0x1a4 = 1;
		m_unk0x20c = m_unk0xc0;
	}

	return 0;
}

// FUNCTION: LEGORACERS2 0x4857b0
int cWeaponCorkScrew::VTable0x20()
{
	if (m_unk0x1a0 == 3) {
		float jitter;
		cRandom* random = GetRandomWrapper();
		if (random->m_unk0x48 == 0) {
			jitter = 0.0f;
		} else {
			jitter = (random->m_float0.FUN_inline_Next() - 1.0f) * 0.5f;
		}

		Vector diff = m_unk0x20c;
		diff -= m_unk0xc0;
		float step = g_unk0x5790d4;
		FUN_inline_CorkAddScaledS(step * 10.0f, m_unk0xc0, diff);
		FUN_inline_CorkAddScaled(m_pos, m_unk0xc0, g_unk0x5790d4);
		CS_V3(0x100) = m_unk0xc0;

		Vector smoke = m_pos;
		smoke.m_y = smoke.m_y - 0.5f;
		g_unk0x55449c->m_unk0x78->MakeDustParticle(&smoke, (unsigned int*) &sCorkColourT(0x80, 0x80, 0x80, 0x80), 0.5f, jitter + 0.5f);

		Vector ahead = m_pos;
		FUN_inline_CorkAddScaled(ahead, m_unk0xc0, g_unk0x5790d4);
		m_unk0x208->SetSensorPosition(&ahead, &m_unk0x1ac, &m_unk0xc0);
		return 1;
	}

	return 0;
}

// FUNCTION: LEGORACERS2 0x485980
void cWeaponCorkScrew::Body0x3c(int p_a, int p_b)
{
	m_unk0x1a4 = 1;
}

// FUNCTION: LEGORACERS2 0x485990
int cWeaponCorkScrew::VTable0x34(sContact* p_contact)
{
	cObject* other = p_contact->m_shapeA->m_owner;
	if (this == other) {
		other = p_contact->m_shapeB->m_owner;
	}

	other->ProcessMessage(&g_hitByCorkScrew, this);

	if (other->m_unk0x54->VTable0x00(0)) {
		// char local + if/return (as 0x410d70): the if folds to `and 1` after the char's movsx is fixed
		int flags = *(int*) &other->m_unk0x54->m_unk0x0c;
		char notFlags = ~flags;
		if (notFlags & 1) {
			return 1;
		}
		return 0;
	}

	return 0;
}
