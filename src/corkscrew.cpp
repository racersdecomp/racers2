#include "corkscrew.h"

#include "maths.h"
#include "random.h"
#include "stubs.h"
#include "unk679e34.h"

#include <stdlib.h>
#include <string.h>

// Unit 0x483530 - 0x485a10. 0x483530 / 0x483540 is the 2 pi initialiser pair (maths.h). The jmp
// thunk + initialiser pairs 0x483550 / 0x483560 (g_unk0x573ea0), 0x483570 / 0x483580,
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
#define CS_V3(off) (*(sVec3*) ((char*) this + (off)))
#define CS_BODY (*(cMobileBody*) ((char*) this + 0x58)) // the cMobileBody base without the null check

// GLOBAL: LEGORACERS2 0x573ea0
sName24 g_unk0x573ea0 = sName24("noname");

// GLOBAL: LEGORACERS2 0x548804
float g_unk0x548804 = 0.5f;

// GLOBAL: LEGORACERS2 0x533658
float g_unk0x533658 = 0.25f;

// GLOBAL: LEGORACERS2 0x53365c
float g_unk0x53365c = 4.5f;

// GLOBAL: LEGORACERS2 0x533660
float g_unk0x533660 = 0.0f;

// GLOBAL: LEGORACERS2 0x53371c
const float g_unk0x53371c = 1500.0f;

// GLOBAL: LEGORACERS2 0x533728
const float g_unk0x533728 = -2.0f;

// GLOBAL: LEGORACERS2 0x5738e0
float g_unk0x5738e0 = 1.0f / g_unk0x548804;

// GLOBAL: LEGORACERS2 0x573d90
float g_unk0x573d90 = 1.0f / g_unk0x533658;

// Static description of the spinner that rides along (0x573a80).
// GLOBAL: LEGORACERS2 0x573a80
sCorkSpinnerDesc g_unk0x573a80;

// Static description of the drill model (0x573eb8).
// GLOBAL: LEGORACERS2 0x573eb8
sCorkMobileDesc g_unk0x573eb8 = sCorkMobileDesc(2.67f, 0.5f, "game data\\common\\weapons\\corkscrew\\models\\corkscrew_drill.md2", "NoName");

// The description the weapon pool creates the corkscrews from (0x573fb0).
// GLOBAL: LEGORACERS2 0x573fb0
sCorkMobileDesc g_unk0x573fb0 = sCorkMobileDesc(0.0f, 1.0f, "game data\\common\\weapons\\corkscrew\\models\\corkscrew_rocket.md2", "Weapon slizer");

sCorkSpinnerDesc::sCorkSpinnerDesc()
{
	m_flags = 0;
	m_name = sName24("NoName");
	m_parentName = sName24("");
	m_axis.m_x = 0.0f;
	m_axis.m_y = 0.0f;
	m_axis.m_z = 1.0f;
	m_speed = 600.0f;
	m_direction.m_x = 0.0f;
	m_direction.m_y = 0.0f;
	m_direction.m_z = 0.0f;
	m_range = 0.0f;
	m_moveSpeed = 0.0f;
	m_start = 0.0f;
	m_unk0x5c = 0;
}

sCorkMobileDesc::sCorkMobileDesc(float p_a, float p_b, const char* p_model, const char* p_name)
{
	float* head = (float*) m_unk0x5c;

	m_flags = 0;
	m_name = sName24(p_name);
	m_parentName = sName24("");
	m_placement.m_pos.m_x = 0.0f;
	m_placement.m_pos.m_y = 0.0f;
	m_placement.m_pos.m_z = p_a;
	m_placement.m_rot.m_x = 0.0f;
	m_placement.m_rot.m_y = 0.0f;
	m_placement.m_rot.m_z = 0.0f;
	m_placement.m_rot.m_w = 1.0f;
	m_placement.m_unk0x1c = 0.0f;
	m_placement.m_unk0x20 = p_b;
	m_placement.m_unk0x24 = 0.0f;
	head[0] = 1.0f;
	((float*) m_unk0x60)[0] = 1.0f;
	((float*) m_unk0x60)[1] = 1.0f;
	((float*) m_unk0x60)[2] = 1.0f;
	m_model = sFileName(p_model);
	m_mobileFlags = 0;
}

// FUNCTION: LEGORACERS2 0x483a50
cCorkscrew::cCorkscrew(sGeneralMobileDesc* p_desc) : cWeapon(p_desc)
{
	m_unk0x180 = 4;
	m_unk0x218[0] = -1;
}

// FUNCTION: LEGORACERS2 0x483ac0
int cCorkscrew::VTable0x50()
{
	return sizeof(*this);
}

// FUNCTION: LEGORACERS2 0x483ad0
float cCorkscrew::VTable0x54()
{
	return g_unk0x533660 + g_unk0x53365c;
}

// FUNCTION: LEGORACERS2 0x483b00
cCorkscrew::~cCorkscrew()
{
}

// FUNCTION: LEGORACERS2 0x483b20
void cCorkscrew::FUN_004a2f10()
{
	// The drill and the spinner are named after the weapon.
	strcpy(g_unk0x573eb8.m_parentName.m_name, m_name.m_name);
	strcpy(g_unk0x573eb8.m_name.m_name, m_name.m_name);
	strcpy(g_unk0x573eb8.m_name.m_name + strlen(g_unk0x573eb8.m_name.m_name), "Drill");
	strcpy(g_unk0x573a80.m_parentName.m_name, g_unk0x573eb8.m_name.m_name);
	strcpy(g_unk0x573a80.m_name.m_name, g_unk0x573eb8.m_name.m_name);
	strcpy(g_unk0x573a80.m_name.m_name + strlen(g_unk0x573a80.m_name.m_name), "SPN");

	if (!(m_flags & 0x800000)) {
		cSoundManagerBase* sound = FUN_004af2f0(1);
		sName24 launch("Launch");
		sName24 flyLoop("FlyLoop");
		sName24 explode("Explode");
		sName24 drill("Drill");

		static sFileName s_launchFile("Game Data\\sounds\\weapons\\csfire.vag");
		static sFileName s_flyFile("Game Data\\sounds\\weapons\\loops\\CSfly.vag");
		static sFileName s_hitFile("Game Data\\sounds\\weapons\\bhhit.vag");
		static sFileName s_drillFile("Game Data\\sounds\\weapons\\loops\\CSDrill.vag");
		static sSoundDesc s_launchDesc(m_name, launch, s_launchFile);
		static sSoundDesc s_flyDesc(m_name, flyLoop, s_flyFile);
		static sSoundDesc s_hitDesc(m_name, explode, s_hitFile);
		static sSoundDesc s_drillDesc(m_name, drill, s_drillFile);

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

		m_unk0x1f4 = new cGeneralMobile(12, &g_unk0x573eb8);
		m_unk0x1f4->m_flags |= 0x400000;

		m_unk0x1f8 = new cSpinner((sObjectDesc*) &g_unk0x573a80);
		m_unk0x1f8->m_flags |= 0x400000;

		if (m_unk0x218[0] == -1) {
			m_unk0x218[0] = g_renderer->FUN_004c0b70("Game data\\common\\textures\\corkscrew_trail_01.tga", 0, -1, 1, 1);
			m_unk0x218[1] = g_renderer->FUN_004c0b70("Game data\\common\\textures\\corkscrew_trail_02.tga", 0, -1, 1, 1);
			m_unk0x218[2] = g_renderer->FUN_004c0b70("Game data\\common\\textures\\corkscrew_trail_03.tga", 0, -1, 1, 1);
			m_unk0x218[3] = g_renderer->FUN_004c0b70("Game data\\common\\textures\\corkscrew_trail_04.tga", 0, -1, 1, 1);
		}

		m_unk0x208 = new cCorkscrewSensor;
		m_unk0x208->m_flags |= 0x400000;
	}

	cWeapon::FUN_004a2f10();
	m_unk0x208->FUN_004a2f10();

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

	FUN_004b9830((cUnk0x4d7eb0*) cMobileBody::m_unk0x08);
	FUN_004b9830((cUnk0x4d7eb0*) m_unk0x208->cMobileBody::m_unk0x08);
	m_flags = (m_flags & 0xffe09fff) | 0x8000;
	m_unk0x1f4->FUN_004a2f10();
	m_unk0x1f8->FUN_004a2f10();

	unsigned int& drillFlags = m_unk0x1f4->m_flags;
	if ((drillFlags & 8) != 8) {
		drillFlags |= 8;

		if (!(drillFlags & 8)) {
			drillFlags |= 0x2000000;
		}
	}

	if ((drillFlags & 4) != 4) {
		drillFlags |= 4;
	}

	if ((drillFlags & 2) != 2) {
		drillFlags |= 2;
	}

	unsigned int& sensorFlags = m_unk0x208->m_flags;
	if ((sensorFlags & 2) != 2) {
		sensorFlags |= 2;
	}

	if ((sensorFlags & 4) != 4) {
		sensorFlags |= 4;
	}

	sVec3 up;
	up.m_x = 0.0f;
	up.m_y = 1.0f;
	up.m_z = 0.0f;
	m_unk0x1dc = up;
	m_unk0x204 = -1;
	FUN_00485270();
}

// FUNCTION: LEGORACERS2 0x4845b0
void cCorkscrew::FUN_004a2fe0()
{
	FUN_004b9830((cUnk0x4d7eb0*) cMobileBody::m_unk0x08);
	FUN_004b9830((cUnk0x4d7eb0*) m_unk0x208->cMobileBody::m_unk0x08);
	m_unk0x1f8->FUN_004a2fe0();
	m_unk0x1f4->FUN_004a2fe0();
	m_unk0x208->FUN_004a2fe0();
	cGeneralMobile::FUN_004a2fe0();
	g_renderer->FUN_004c0ee0(m_unk0x218[3], 1);
	g_renderer->FUN_004c0ee0(m_unk0x218[2], 1);
	g_renderer->FUN_004c0ee0(m_unk0x218[1], 1);
	g_renderer->FUN_004c0ee0(m_unk0x218[0], 1);

	if (m_unk0x208) {
		delete m_unk0x208;
	}

	if (m_unk0x1f8) {
		delete m_unk0x1f8;
	}

	if (m_unk0x1f4) {
		delete m_unk0x1f4;
	}

	cSoundManagerBase* sound = FUN_004af2f0(1);
	sound->VTable0x3c(m_unk0x5ac[3]);
	sound->VTable0x3c(m_unk0x5ac[2]);
	sound->VTable0x3c(m_unk0x5ac[1]);
	sound->VTable0x3c(m_unk0x5ac[0]);
}

// FUNCTION: LEGORACERS2 0x4846c0
void cCorkscrew::VTable0x58(int p_owner)
{
	cWeapon::VTable0x58(p_owner);
	int owner = m_unk0x190->m_unk0x60;
	CS_I32(0xf4) = owner;
	FUN_004b9830((cUnk0x4d7eb0*) cMobileBody::m_unk0x08);
	FUN_004b9830((cUnk0x4d7eb0*) m_unk0x1f4->cMobileBody::m_unk0x08);
	FUN_004b9830((cUnk0x4d7eb0*) m_unk0x208->cMobileBody::m_unk0x08);
	sCorkColour c;
	c.m_r = 0xff;
	c.m_g = 0xff;
	c.m_b = 0x80;
	c.m_a = 0x80;
	m_unk0x1fc = c;
	c.m_r = 0xff;
	c.m_g = 0xff;
	c.m_b = 0x10;
	c.m_a = 0x80;
	m_unk0x200 = c;
	m_unk0x1a0 = 0;
}

// FUNCTION: LEGORACERS2 0x484750
void cCorkscrew::VTable0x5c()
{
	m_unk0x184 = 4;
	m_unk0x19c = 0.0f;
	m_unk0x1e8 = 50.0f;
	m_unk0x1a0 = 1;

	if (m_flags & 8) {
		m_flags &= ~8;

		if (!(m_flags & 8)) {
			m_flags |= 0x2000000;
		}
	}

	if (m_flags & 2) {
		m_flags &= ~2;
	}

	unsigned int* drillFlags = &m_unk0x1f4->m_flags;
	if (*drillFlags & 8) {
		*drillFlags &= ~8;

		if (!(*drillFlags & 8)) {
			*drillFlags |= 0x2000000;
		}
	}

	drillFlags = &m_unk0x1f4->m_flags;
	if (*drillFlags & 2) {
		*drillFlags &= ~2;
	}

	unsigned int* sensorFlags = &m_unk0x208->m_flags;
	if (*sensorFlags & 2) {
		*sensorFlags &= ~2;
	}

	sensorFlags = &m_unk0x208->m_flags;
	if (*sensorFlags & 4) {
		*sensorFlags &= ~4;
	}

	m_unk0x1d0.m_z = 0.0f;
	m_unk0x1d0.m_x = 0.0f;
	m_unk0x1d0.m_y = 2.0f;

	sMatrix33 mat;
	mat.FUN_004a4d30(m_unk0x190->VTable0x58());
	m_unk0x1ac.m_x = mat.m_m[0][0];
	m_unk0x1ac.m_y = mat.m_m[1][0];
	m_unk0x1ac.m_z = mat.m_m[2][0];
	m_unk0x1c4.m_x = mat.m_m[0][1];
	m_unk0x1c4.m_y = mat.m_m[1][1];
	m_unk0x1c4.m_z = mat.m_m[2][1];
	m_unk0x1c4.m_x = m_unk0x1c4.m_x * g_unk0x53371c;
	m_unk0x1c4.m_y = m_unk0x1c4.m_y * g_unk0x53371c;
	m_unk0x1c4.m_z = m_unk0x1c4.m_z * g_unk0x53371c;

	// The kart's velocity, scaled, becomes ours.
	float scale = CS_F32(0x178);
	sVec3* kartVel = &m_unk0x190->m_unk0x1e8->m_unk0x118;
	kartVel->m_x = scale * kartVel->m_x;
	kartVel->m_y = scale * kartVel->m_y;
	kartVel->m_z = scale * kartVel->m_z;
	CS_V3(0x100) = *kartVel;

	FUN_004b9850(cMobileBody::m_unk0x08);
	FUN_004b9850(m_unk0x208->cMobileBody::m_unk0x08);
	m_unk0x1f0 = 0;
	m_unk0x1b8 = m_unk0x1ac;
	m_unk0x5ac[0]->VTable0x34();
	m_unk0x5ac[1]->VTable0x34();
	m_unk0x5ac[1]->VTable0x18(0.0f, 0.0f);
	m_unk0x228 = 0;
	m_unk0x1a8 = 0;
}

// FUNCTION: LEGORACERS2 0x484960
void cCorkscrew::VTable0x60()
{
	FUN_004b9830((cUnk0x4d7eb0*) cMobileBody::m_unk0x08);
	FUN_004b9830((cUnk0x4d7eb0*) m_unk0x208->cMobileBody::m_unk0x08);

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

	cWeapon::VTable0x60();
	m_unk0x5ac[1]->VTable0x38();
	m_unk0x5ac[3]->VTable0x38();
	m_unk0x1a0 = 0;
}

// FUNCTION: LEGORACERS2 0x484a60
int cCorkscrew::VTable0x18(float p_time)
{
	int result = cWeapon::VTable0x18(p_time);
	cCorkInputDevice* device;

	m_unk0x190->FUN_0044a4f0(0);

	if (m_unk0x190->m_unk0x68 != 1) {
		device = 0;
	} else {
		cControllerRecord* record = g_unk0x54a330->FUN_004b7f60(m_unk0x190, 0, 0, 1);
		if (!record) {
			device = 0;
		} else {
			device = (cCorkInputDevice*) record->FUN_004b7dd0();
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
		sVec3* pos = &m_pos;
		*pos = m_unk0x1d0;

		sMatrix33 ownerMat;
		ownerMat.FUN_004a4d30(m_unk0x190->VTable0x58());
		pos->FUN_004a4e00(ownerMat);

		sVec3* ownerPos = m_unk0x190->VTable0x54();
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
		float k = CS_F32(0x17c);
		m_unk0xc0.m_x = k * CS_F32(0x100);
		m_unk0xc0.m_y = k * CS_F32(0x104);
		m_unk0xc0.m_z = k * CS_F32(0x108);
		m_unk0x1a0 = 3;
		m_unk0x20c = m_unk0xc0;
		m_unk0x1a4 = 0;

		sVec3 probe = m_pos;
		probe.m_x = p_time * m_unk0xc0.m_x + probe.m_x;
		probe.m_y = p_time * m_unk0xc0.m_y + probe.m_y;
		probe.m_z = p_time * m_unk0xc0.m_z + probe.m_z;
		m_unk0x208->FUN_0048d8d0(&probe, &m_unk0x1ac, &m_unk0xc0);
	}
		// fall through
	case 3: {
		cWeaponOwner::sUnk0x44a4f0* flags = m_unk0x190->FUN_0044a4f0(0);
		unsigned int keys = flags->m_unk0x01 | ((unsigned char) flags->m_unk0x00 << 8);

		m_unk0x1ac.m_x = (m_unk0x1b8.m_x - m_unk0x1ac.m_x) * p_time * 10.0f + m_unk0x1ac.m_x;
		m_unk0x1ac.m_y = (m_unk0x1b8.m_y - m_unk0x1ac.m_y) * p_time * 10.0f + m_unk0x1ac.m_y;
		m_unk0x1ac.m_z = (m_unk0x1b8.m_z - m_unk0x1ac.m_z) * p_time * 10.0f + m_unk0x1ac.m_z;
		sVec3* dir = &m_unk0x1ac;
		dir->FUN_004a4c80();

		// Steer: take the heading in the body's frame without its sideways part, and rebuild the
		// orientation from it.
		sMatrix33 mat = *CS_BODY.GetMatrix();
		dir->FUN_004a4e50(mat);
		dir->m_x = 0.0f;
		dir->FUN_004a4e00(mat);
		dir->FUN_004a4c80();

		float m2 = mat.m_m[0][2];
		float m5 = mat.m_m[1][2];
		float m8 = mat.m_m[2][2];
		sVec3 side;
		side.m_x = m8 * dir->m_y - m5 * dir->m_z;
		side.m_y = m2 * dir->m_z - m8 * dir->m_x;
		side.m_z = m5 * dir->m_x - m2 * dir->m_y;
		side.FUN_004a4c80();

		float cz = side.m_x * dir->m_y - side.m_y * dir->m_x;
		float cx = side.m_y * dir->m_z - side.m_z * dir->m_y;
		float cy = side.m_z * dir->m_x - side.m_x * dir->m_z;
		mat.m_m[0][0] = side.m_x;
		mat.m_m[1][0] = side.m_y;
		mat.m_m[2][0] = side.m_z;
		mat.m_m[0][1] = dir->m_x;
		mat.m_m[1][1] = dir->m_y;
		mat.m_m[2][1] = dir->m_z;
		mat.m_m[0][2] = cx;
		mat.m_m[1][2] = cy;
		mat.m_m[2][2] = cz;

		sQuat rot;
		rot.FUN_004a55f0(mat);
		CS_BODY.SetRot(&rot);

		if (keys & 8) {
			if (m_unk0x19c > 0.6 && m_unk0x1a8 == 0) {
				sQuat* current = CS_BODY.GetRot();
				sQuat saved = *current;

				sVec3 back;
				back.m_x = 0.0f;
				back.m_y = 0.0f;
				back.m_z = -2.0f;
				back.FUN_004a4e00(mat);

				sVec3* pos = CS_BODY.GetPos();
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
			FUN_00485240();
			VTable0x60();
			((cCorkSpawnerView*) g_unk0x55449c->m_unk0x64)->FUN_00474010(&m_pos, 1.0f, 15.0f, 2.65f, 0.0f, *(unsigned int*) &m_unk0x1fc, *(unsigned int*) &m_unk0x200, 0);
			((cCorkSpawnerView*) g_unk0x55449c->m_unk0x64)->FUN_00473f80(&m_pos, 1.0f);

			if (m_unk0x1a4 && g_unk0x549dfc->m_unk0x4d0 >= 4) {
				sVec3 spark;
				spark.m_x = m_pos.m_x;
				spark.m_y = m_pos.m_y + 1.0f;
				spark.m_z = m_pos.m_z;
				((cCorkSpawnerView*) g_unk0x55449c->m_unk0x64)->FUN_004741d0(&spark, 1.0f, 0x10);
			}

			m_unk0x5ac[2]->VTable0x34();
		}

		float capped = m_unk0x19c < 4.0f ? m_unk0x19c : 4.0f;
		m_unk0x1e8 = 50.0f - capped * 2.5f;
		FUN_004852e0();
		return 1;
	}
	}

	return result;
}

// FUNCTION: LEGORACERS2 0x485110
void cCorkscrew::FUN_004aa790()
{
	cObject::FUN_004aa790();

	if (m_unk0x1a0 == 3) {
		sCorkQuad* quad = m_unk0x22c;

		for (int i = 8; i != 0; i--) {
			int key = g_renderer->FUN_004bdf00(&quad->m_verts[0].m_unk0x00);
			g_renderer->m_unk0x7c->VTable0x00(3, 0, (sModelMesh*) quad, key);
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
void cCorkscrew::FUN_00485160(sVec3* p_pos, int p_flag)
{
	sVec3 pos = *p_pos;
	cCorkTrailView* trails = (cCorkTrailView*) g_unk0x55449c->m_unk0x70;

	if (m_unk0x204 == -1) {
		m_unk0x204 = trails->FUN_0047a780(1.5f, &pos, &m_unk0x1dc, (unsigned int*) &sCorkColourT(0x10, 0x10, 0x10, 0x20));
		m_unk0x5ac[3]->VTable0x34();
		return;
	}

	unsigned int* colour;
	if (!p_flag) {
		sCorkColourT grey(0x80, 0x80, 0x80, 0xff);
		colour = (unsigned int*) &grey;
	} else {
		sCorkColourT dark(0x10, 0x10, 0x10, 0x20);
		colour = (unsigned int*) &dark;
	}

	trails->FUN_0047a820(m_unk0x204, &pos, &m_unk0x1dc, colour);
	m_unk0x5ac[3]->VTable0x34();
}

// FUNCTION: LEGORACERS2 0x485240
void cCorkscrew::FUN_00485240()
{
	if (m_unk0x204 != -1) {
		((cCorkTrailView*) g_unk0x55449c->m_unk0x70)->FUN_0047a8a0(&m_unk0x204);
		m_unk0x5ac[3]->VTable0x38();
	}
}

// FUNCTION: LEGORACERS2 0x485270
void cCorkscrew::FUN_00485270()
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
void cCorkscrew::FUN_004852e0()
{
	sMatrix33 mat = *CS_BODY.GetMatrix();
	unsigned int r = rand();
	float half = 0.75f;
	float depth = g_unk0x533728;
	float step = (float) ((r & 0x1f) + 0x10) * 0.00390625f;
	sCorkQuad* quad = m_unk0x22c;

	for (int i = 8; i != 0; i--) {
		sVec3 v;

		quad->m_texture = m_unk0x218[m_unk0x228 >> 1];

		v.m_x = -half;
		v.m_y = half;
		v.m_z = depth;
		v.FUN_004a4e00(mat);
		quad->m_verts[0].m_unk0x00.m_x = v.m_x + m_pos.m_x;
		quad->m_verts[0].m_unk0x00.m_y = v.m_y + m_pos.m_y;
		quad->m_verts[0].m_unk0x00.m_z = v.m_z + m_pos.m_z;

		v.m_x = half;
		v.m_y = half;
		v.m_z = depth;
		v.FUN_004a4e00(mat);
		quad->m_verts[1].m_unk0x00.m_x = v.m_x + m_pos.m_x;
		quad->m_verts[1].m_unk0x00.m_y = v.m_y + m_pos.m_y;
		quad->m_verts[1].m_unk0x00.m_z = v.m_z + m_pos.m_z;

		v.m_x = -half;
		v.m_y = -half;
		v.m_z = depth;
		v.FUN_004a4e00(mat);
		quad->m_verts[2].m_unk0x00.m_x = v.m_x + m_pos.m_x;
		quad->m_verts[2].m_unk0x00.m_y = v.m_y + m_pos.m_y;
		quad->m_verts[2].m_unk0x00.m_z = v.m_z + m_pos.m_z;

		v.m_x = half;
		v.m_y = -half;
		v.m_z = depth;
		v.FUN_004a4e00(mat);
		quad->m_verts[3].m_unk0x00.m_x = v.m_x + m_pos.m_x;
		quad->m_verts[3].m_unk0x00.m_y = v.m_y + m_pos.m_y;
		quad->m_verts[3].m_unk0x00.m_z = v.m_z + m_pos.m_z;

		depth = depth - step;
		half = half - 0.09f;
		quad++;
	}

	m_unk0x228++;
	if (m_unk0x228 == 8) {
		m_unk0x228 = 0;
	}
}

// FUNCTION: LEGORACERS2 0x485520
int cCorkscrew::VTable0x24()
{
	if (m_unk0x1a0 == 3) {
		CS_V3(0x160).FUN_inline_Set(0.0f, 0.0f, 0.0f);
		CS_V3(0x124).FUN_inline_Set(0.0f, 0.0f, 0.0f);
		CS_V3(0x10c).FUN_inline_Set(0.0f, 0.0f, 0.0f);
		CS_V3(0x154).FUN_inline_Set(0.0f, 0.0f, 0.0f);

		sCorkHit hit;
		if (m_unk0x208->FUN_0048d880((sContact*) &hit)) {
			m_unk0x1b8 = hit.m_unk0x0c;
			float back = hit.m_unk0x24 - 1.2f;

			sVec3 target = *((cMobileBody&) *m_unk0x208).GetPos();
			float neg = -back;
			sVec3 axis = *(sVec3*) ((char*) m_unk0x208 + 0x194);
			target.m_x = neg * axis.m_x + target.m_x;
			target.m_y = neg * axis.m_y + target.m_y;
			target.m_z = neg * axis.m_z + target.m_z;
			target.m_x = target.m_x - m_pos.m_x;
			target.m_y = target.m_y - m_pos.m_y;
			target.m_z = target.m_z - m_pos.m_z;
			target.FUN_004a4c80();

			float speed = m_unk0x1e8;
			m_unk0x20c.m_x = speed * target.m_x;
			m_unk0x20c.m_y = target.m_y * speed;
			m_unk0x20c.m_z = target.m_z * speed;

			sVec3 trail = *((cMobileBody&) *m_unk0x208).GetPos();
			float negBack = -hit.m_unk0x24;
			trail.m_x = negBack * axis.m_x + trail.m_x;
			trail.m_y = negBack * axis.m_y + trail.m_y;
			trail.m_z = negBack * axis.m_z + trail.m_z;
			m_unk0x1dc = m_unk0x1b8;
			FUN_00485160(&trail, 0);
			return 0;
		}

		FUN_00485240();
		m_unk0x1a4 = 1;
		m_unk0x20c = m_unk0xc0;
	}

	return 0;
}

// FUNCTION: LEGORACERS2 0x4857b0
int cCorkscrew::VTable0x20()
{
	if (m_unk0x1a0 != 3) {
		return 0;
	}

	float jitter;
	cRandom* random = FUN_004b99b0();
	if (random->m_unk0x48 == 0) {
		jitter = 0.0f;
	} else {
		jitter = (random->m_float0.FUN_inline_Next() - 1.0f) * 0.5f;
	}

	sVec3 diff;
	diff.m_x = m_unk0x20c.m_x - m_unk0xc0.m_x;
	diff.m_y = m_unk0x20c.m_y - m_unk0xc0.m_y;
	diff.m_z = m_unk0x20c.m_z - m_unk0xc0.m_z;

	float blend = g_unk0x5790d4 * 10.0f;
	m_unk0xc0.m_x = blend * diff.m_x + m_unk0xc0.m_x;
	m_unk0xc0.m_y = diff.m_y * blend + m_unk0xc0.m_y;
	m_unk0xc0.m_z = diff.m_z * blend + m_unk0xc0.m_z;

	float step = g_unk0x5790d4;
	m_pos.m_x = step * m_unk0xc0.m_x + m_pos.m_x;
	m_pos.m_y = step * m_unk0xc0.m_y + m_pos.m_y;
	m_pos.m_z = step * m_unk0xc0.m_z + m_pos.m_z;
	CS_V3(0x100) = m_unk0xc0;

	sVec3 smoke;
	smoke.m_x = m_pos.m_x;
	smoke.m_y = m_pos.m_y - 0.5f;
	smoke.m_z = m_pos.m_z;
	unsigned int colour = 0x80808080;
	float extra = jitter + 0.5f;
	g_unk0x55449c->m_unk0x78->FUN_00470ad0(&smoke, &colour, 0.5f, *(int*) &extra);

	sVec3 ahead;
	ahead.m_x = g_unk0x5790d4 * m_unk0xc0.m_x + m_pos.m_x;
	ahead.m_y = g_unk0x5790d4 * m_unk0xc0.m_y + m_pos.m_y;
	ahead.m_z = g_unk0x5790d4 * m_unk0xc0.m_z + m_pos.m_z;
	m_unk0x208->FUN_0048d8d0(&ahead, &m_unk0x1ac, &m_unk0xc0);
	return 1;
}

// FUNCTION: LEGORACERS2 0x485980
void cCorkscrew::Body0x3c(int p_a, int p_b)
{
	m_unk0x1a4 = 1;
}

// FUNCTION: LEGORACERS2 0x485990
int cCorkscrew::VTable0x34(sContact* p_contact)
{
	cObject* other = p_contact->m_shapeA->m_owner;
	if (this == other) {
		other = p_contact->m_shapeB->m_owner;
	}

	other->VTable0x3c(&g_hitByCorkScrew, this);

	if (other->m_unk0x54->VTable0x00(0)) {
		return (char) ~*(int*) &other->m_unk0x54->m_unk0x0c & 1;
	}

	return 0;
}
