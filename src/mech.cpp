#include "mech.h"

#include "eventnames.h"
#include "gamestatics.h"
#include "maths.h"

// Unit 0x445bd0 - 0x447190. 0x445bd0 / 0x445be0 are the maths.h initialiser; the following 5-byte-thunk + initialiser
// pairs (0x445bf0 ... 0x445cd0) initialise the globals below, 0x445cd0 / 0x445ce0 the description of the body.

// GLOBAL: LEGORACERS2 0x56e900
static sName24 g_unk0x56e900 = sName24("noname");

// GLOBAL: LEGORACERS2 0x542aec
static const float k_unk0x542aec = 0.5f;

// GLOBAL: LEGORACERS2 0x53169c
static const float k_unk0x53169c = 0.25f;

// GLOBAL: LEGORACERS2 0x5316a0
static const float k_unk0x5316a0 = 0.8f;

// GLOBAL: LEGORACERS2 0x5316a4
static const float k_unk0x5316a4 = 0.25f;

// GLOBAL: LEGORACERS2 0x5316a8
static const float k_unk0x5316a8 = 0.6f;

// GLOBAL: LEGORACERS2 0x5316ac
static const float k_unk0x5316ac = 1.3f;

// GLOBAL: LEGORACERS2 0x5316b0
static const float k_unk0x5316b0 = 0.05f;

// GLOBAL: LEGORACERS2 0x5316b4
static const float k_unk0x5316b4 = 1.2f;

// GLOBAL: LEGORACERS2 0x56e29c
static float g_unk0x56e29c = 1.0f / k_unk0x542aec;

// GLOBAL: LEGORACERS2 0x56e494
static float g_unk0x56e494 = 1.0f / k_unk0x53169c;

// GLOBAL: LEGORACERS2 0x56e490
static float g_unk0x56e490 = k_unk0x5316a0 * 3.0f - k_unk0x5316a0;

// GLOBAL: LEGORACERS2 0x56e298
static float g_unk0x56e298 = 1.0f / k_unk0x5316a4;

// The description of the body: sMiniFigBodyDesc (skn, bsb, md2) with the object's name.
struct sMechBodyDesc : public sMiniFigBodyDesc {
	sMechBodyDesc(const char* p_skn, const char* p_bsb, const char* p_md2) : sMiniFigBodyDesc(p_skn, p_bsb, p_md2)
	{
		m_name = sName24("BIG STOMPY MECH RACER");
		((float*) m_unk0x5c)[0] = 2000.0f;
		((float*) m_unk0x60)[0] = 0.005f;
		((float*) m_unk0x60)[1] = 0.005f;
		((float*) m_unk0x60)[2] = 0.005f;
	}
};

// GLOBAL: LEGORACERS2 0x56e2a0
sMechBodyDesc g_unk0x56e2a0 = sMechBodyDesc("game data\\animation\\bluemech\\bluemech.skn", "game data\\animation\\bluemech\\bluemech.bsb", "game data\\animation\\bluemech\\bluemech.md2");

// FUNCTION: LEGORACERS2 0x445ec0
cMechBody::cMechBody(sSkeletonDesc* p_desc) : cSkelMobile(p_desc)
{
}

// FUNCTION: LEGORACERS2 0x445ef0
cAIObject0x445ef0::cAIObject0x445ef0(sObjectDesc* p_desc) : cAIObject(p_desc)
{
}

// FUNCTION: LEGORACERS2 0x445f30
int cAIObject0x445ef0::VTable0x50()
{
	return sizeof(*this);
}

// FUNCTION: LEGORACERS2 0x445f40
void cAIObject0x445ef0::FUN_004a2f10()
{
	int created = 0;
	if (!(m_flags & 0x800000)) {
		created = 1;
		m_unk0x1f4 = new cMechBody(&g_unk0x56e2a0);
		m_unk0x1f4->m_flags |= 0x400000;
		m_unk0x1f4->m_unk0x39c = this;
		FUN_00446790();
	}

	m_unk0x1f4->FUN_004a2f10();
	m_unk0x1e8 = m_unk0x1f4;
	if (created == 1) {
		cModel* model = m_unk0x1f4->m_unk0x48->m_unk0x08;
		m_unk0x1f4->m_unk0x48->FUN_004aa260(1, (int) "game data\\common\\effects\\shadow\\mini_shadow.tga", 0);
		model->m_shadow->FUN_004c75d0(model->m_bounds, 1.5f, 1.25f);
		model->m_shadow->FUN_004c7700();
	}

	unsigned int& flags = m_unk0x1f4->m_flags;
	flags = flags & 0xffe0dfff | 0xc000;
	FUN_004b9850(m_unk0x1f4->cMobileBody::m_unk0x08);
	m_unk0x90 = sName24("cMechAIObject");
	m_unk0x1f8 = m_unk0x1f4->m_unk0x1e4;
	m_unk0x1f8->m_mode = 1;
	m_unk0x1fc = m_unk0x1f8->FUN_004c5560("IDLE_LOOP", 1);
	m_unk0x204 = m_unk0x1f8->FUN_004c5560("SUPERRUN_LOOP", 1);
	m_unk0x1f8->FUN_004c5640(m_unk0x1fc, 0);
	m_unk0x1f8->FUN_004c5640(m_unk0x204, 1);
	m_unk0x1f8->FUN_004c56a0(0, 1.0f, 1.0f, 0);
	m_unk0x1f8->FUN_004c56a0(1, 1.0f, 0.0f, 0);
	m_unk0x220 = k_unk0x5316a8;
	m_unk0x214 = FUN_inline_Vec3(0.0f, 0.0f, 0.0f);
	m_unk0x224 = 0.0f;
	m_unk0x1f4->FUN_004524c0(this, 1);
	cAIObject::FUN_004a2f10();
	if (FUN_0044b060() == 1) {
		g_unk0x5543f8.FUN_0045e930(m_unk0x1f4->m_unk0x48, 0);
	}

	m_unk0x1f4->m_unk0x48->FUN_004aa360(0);
	VTable0x70();
}

// FUNCTION: LEGORACERS2 0x446180
void cAIObject0x445ef0::FUN_004a2fe0()
{
	if (FUN_0044b060() == 1) {
		g_unk0x5543f8.FUN_0045e960(m_unk0x1f4->m_unk0x48);
	}

	cAIObject::FUN_004a2fe0();
	m_unk0x1e8->m_unk0x48->FUN_004aa260(0, 0, 1);
	m_unk0x1f4->FUN_004a2fe0();
	FUN_00447120();
	if (m_unk0x1f4) {
		delete m_unk0x1f4;
	}
}

// FUNCTION: LEGORACERS2 0x4461e0
int cAIObject0x445ef0::VTable0x18(float p_time)
{
	int result = cAIObject::VTable0x18(p_time);
	if (FUN_0044b060() == 1) {
		cUnk0x48* model = m_unk0x1f4->m_unk0x48;
		int id = (short) m_unk0x1cc;
		model->m_unk0xa8 = id;
		if (id == -1 && model->m_unk0xac.m_unk0x00 == -1) {
			model->m_flags &= ~0x10;
		}
		else {
			model->m_flags |= 0x10;
		}

		m_unk0x1f4->m_unk0x48->FUN_004aa2a0((const sUnk0x08*) &m_unk0x1c4);
		m_unk0x1f4->m_unk0x48->m_flags |= 0x20;
		if (m_unk0x1ac > 0.0f) {
			g_unk0x5543f8.FUN_0045e9b0(m_unk0x1f4->m_unk0x48, m_unk0x1b0);
		}
	}

	switch (m_unk0xdc) {
	case 6:
		FUN_00446420(p_time);
		break;
	case 7:
		FUN_004464d0(p_time);
		break;
	case 8:
		((cSoundManager*) this)->FUN_004ef550(*(int*) &p_time); // empty, shared with other classes
		break;
	}

	unsigned int bits = *(unsigned int*) FUN_0044a4f0(0);
	int analog = ((signed char*) &bits)[2];
	float value = analog * 0.007874016f;
	float steer = 0.0f;
	if (value > 0.1f) {
		steer = 100.0f;
	}
	else if (value < -0.1f) {
		steer = -100.0f;
	}

	m_unk0x1f4->FUN_00452a80(steer);
	m_unk0x1f4->FUN_004525b0(1.0f, 0);
	return result;
}

// FUNCTION: LEGORACERS2 0x446380
void cAIObject0x445ef0::FUN_00446380(int p_mode)
{
	switch (p_mode) {
	case 6:
		FUN_00446410();
		break;
	case 7:
		FUN_004464c0();
		break;
	case 8:
		FUN_00446620();
		break;
	}
}

// FUNCTION: LEGORACERS2 0x4463b0
void cAIObject0x445ef0::VTable0x70()
{
	sQuat rot = *VTable0x58();
	m_unk0x1f4->FUN_00452a40(&rot);
	FUN_004496d0((cGeneralMobile*) m_unk0x1e8, (cGeneralMobile*) m_unk0x1f4);
	FUN_00446410();
}

// FUNCTION: LEGORACERS2 0x446410
void cAIObject0x445ef0::FUN_00446410()
{
	m_unk0xdc = 6;
}

// FUNCTION: LEGORACERS2 0x446420
void cAIObject0x445ef0::FUN_00446420(float p_time)
{
	sAIInput in = *FUN_0044a4f0(0);
	if (in.m_bit0) {
		FUN_00446380(7);
	}

	if (m_unk0x224 > 0.0f) {
		m_unk0x224 = m_unk0x224 - k_unk0x5316b4 * p_time;
		if (m_unk0x224 < 0.0f) {
			m_unk0x224 = 0.0f;
		}
	}

	m_unk0x1f8->FUN_004c56a0(0, 1.0f, 1.0f - m_unk0x224, 0);
	m_unk0x1f8->FUN_004c56a0(1, m_unk0x220, m_unk0x224, 0);
}

// FUNCTION: LEGORACERS2 0x4464c0
void cAIObject0x445ef0::FUN_004464c0()
{
	m_unk0xdc = 7;
}

// FUNCTION: LEGORACERS2 0x4464d0
void cAIObject0x445ef0::FUN_004464d0(float p_time)
{
	if (m_unk0x224 < 1.0f) {
		m_unk0x224 = k_unk0x5316b4 * p_time + m_unk0x224;
		if (m_unk0x224 > 1.0f) {
			m_unk0x224 = 1.0f;
		}

		m_unk0x1f8->FUN_004c56a0(0, 1.0f, 1.0f - m_unk0x224, 0);
	}

	unsigned int buttons = *(unsigned int*) FUN_0044a4f0(0);
	if (buttons & 0x200) {
		m_unk0x220 = m_unk0x220 - k_unk0x5316b0 * 3.0f;
	}
	else if (buttons & 0x100) {
		if (m_unk0x220 < k_unk0x5316ac) {
			m_unk0x220 = k_unk0x5316b0 + m_unk0x220;
			if (m_unk0x220 > k_unk0x5316ac) {
				m_unk0x220 = k_unk0x5316ac;
			}
		}
	}
	else {
		m_unk0x220 = m_unk0x220 - k_unk0x5316b0 * 0.2f;
	}

	if (m_unk0x220 < k_unk0x5316a8) {
		m_unk0x220 = k_unk0x5316a8;
		FUN_00446380(6);
	}

	m_unk0x1f8->FUN_004c56a0(1, m_unk0x220, m_unk0x224, 0);
	if (m_unk0x220 > 0.0f) {
		m_unk0x1f4->FUN_00453210(1);
	}
}

// FUNCTION: LEGORACERS2 0x446620
void cAIObject0x445ef0::FUN_00446620()
{
	m_unk0xdc = 8;
}

// FUNCTION: LEGORACERS2 0x446630
void cAIObject0x445ef0::VTable0x7c(int p_flag)
{
	FUN_0044a550(p_flag);
}

// FUNCTION: LEGORACERS2 0x446640
void cAIObject0x445ef0::VTable0x5c(sVec3* p_pos, int p_flag)
{
	m_unk0x1f4->FUN_inline_Body()->VTable0x20(p_pos);
	if (p_flag) {
		sVec3* dst = &m_unk0x14c;
		sVec3* pos = m_unk0x1f4->FUN_inline_Body()->VTable0x14();
		*dst = *pos;
		dst->m_x = m_unk0x130.m_x + dst->m_x;
		dst->m_y = m_unk0x130.m_y + dst->m_y;
		dst->m_z = m_unk0x130.m_z + dst->m_z;
	}
}

// 0x43e710 (the code is identical to the 0x43e0e0 class's, which the linker folded: not annotated here)
void cAIObject0x445ef0::VTable0x60(sQuat* p_rot, int p_flag)
{
	m_unk0x1f4->FUN_inline_Body()->VTable0x24(p_rot);
	if (p_flag) {
		sQuat* dst = &m_unk0x158;
		sQuat* rot = m_unk0x1f4->FUN_inline_Body()->VTable0x1c();
		*dst = *rot;
		dst->FUN_004a5500(m_unk0x13c);
	}
}

// FUNCTION: LEGORACERS2 0x4466b0
void cAIObject0x445ef0::VTable0x80(int p_a, float p_b, int* p_c)
{
	FUN_0044afb0(5.0f);
}

// FUNCTION: LEGORACERS2 0x446350
int cMechBody::VTable0x44(int p_a, int p_b)
{
	m_unk0x39c->FUN_00449750((cCamera*) p_a, (int*) p_b, 20.0f, 1.0f);
	return 1;
}

// FUNCTION: LEGORACERS2 0x4466c0
void cMechBody::VTable0x3c(const sName24* p_name, void* p_data)
{
	cAIObject* driver = m_unk0x2a4;
	if (driver && driver->m_unk0x64 == 2) {
		if (p_name->FUN_inline_Equals(&g_hitByCorkScrew)) {
			driver->VTable0x80(4, 255.0f, 0);
		}

		if (p_name->FUN_inline_Equals(&g_hitBySlizer)) {
			m_unk0x2a4->VTable0x80(5, 0.0f, 0);
			((cPickup*) p_data)->VTable0x60();
		}

		if (p_name->FUN_inline_Equals(&g_hitByBloodhound)) {
			m_unk0x2a4->VTable0x80(3, 170.0f, 0);
		}
	}
}

// FUNCTION: LEGORACERS2 0x446790
void cAIObject0x445ef0::FUN_00446790()
{
	cMechBody* body = m_unk0x1f4;
	body->m_footsteps.m_on = 1;
	cSoundManager* sound = FUN_004af2f0(1);
	static sSoundDesc thud(body->m_name, sName24("Thud"), sFileName("game data\\sounds\\mars\\bluemech\\foot.vag"));
	static sSoundDesc piston(body->m_name, sName24("Piston"), sFileName("game data\\sounds\\mars\\bluemech\\pressure.vag"));
	static sSoundDesc swivel(body->m_name, sName24("Swivel"), sFileName("game data\\sounds\\mars\\bluemech\\turner.vag"));
	static sSoundDesc thud2(body->m_name, sName24("Thud2"), sFileName("game data\\sounds\\mars\\bluemech\\foot.vag"));
	static sSoundDesc piston2(body->m_name, sName24("Piston2"), sFileName("game data\\sounds\\mars\\bluemech\\pressure.vag"));
	static sSoundDesc swivel2(body->m_name, sName24("Swivel2"), sFileName("game data\\sounds\\mars\\bluemech\\turner.vag"));
	sound->VTable0x34(&thud, m_unk0x1f4, 0);
	sound->VTable0x34(&piston, m_unk0x1f4, 0);
	sound->VTable0x34(&swivel, m_unk0x1f4, 0);
	sound->VTable0x34(&thud2, m_unk0x1f4, 0);
	sound->VTable0x34(&piston2, m_unk0x1f4, 0);
	sound->VTable0x34(&swivel2, m_unk0x1f4, 0);
	sName24 nameA("Thud");
	body->m_footsteps.m_voices[0] = sound->VTable0x44(m_unk0x1f4, &nameA);
	sName24 nameB("Piston");
	body->m_footsteps.m_voices[1] = sound->VTable0x44(m_unk0x1f4, &nameB);
	sName24 nameC("Swivel");
	body->m_footsteps.m_voices[2] = sound->VTable0x44(m_unk0x1f4, &nameC);
	sName24 nameD("Thud2");
	body->m_footsteps.m_voices[3] = sound->VTable0x44(m_unk0x1f4, &nameD);
	sName24 nameE("Piston2");
	body->m_footsteps.m_voices[4] = sound->VTable0x44(m_unk0x1f4, &nameE);
	sName24 nameF("Swivel2");
	body->m_footsteps.m_voices[5] = sound->VTable0x44(m_unk0x1f4, &nameF);
	body->m_footsteps.m_numVoices = 6;
	cSoundVoice** voice = &body->m_footsteps.m_voices[0];
	int i = 6;
	do {
		(*voice)->VTable0x18(0.5f, 0.5f);
		(*voice)->VTable0x1c(1.0f);
		(*voice)->VTable0x08(0x80);
		(*voice)->VTable0x38();
		voice++;
		i--;
	} while (i != 0);

	body->m_footsteps.m_numSteps = 6;
	body->m_footsteps.m_steps[0].m_unk0x00 = 0.0f;
	body->m_footsteps.m_steps[0].m_unk0x04 = 8.0f;
	body->m_footsteps.m_steps[0].m_unk0x08 = 0;
	body->m_footsteps.m_steps[1].m_unk0x00 = 2.0f;
	body->m_footsteps.m_steps[1].m_unk0x04 = 0.0f;
	body->m_footsteps.m_steps[1].m_unk0x08 = 1;
	body->m_footsteps.m_steps[2].m_unk0x00 = 5.0f;
	body->m_footsteps.m_steps[2].m_unk0x04 = 0.0f;
	body->m_footsteps.m_steps[2].m_unk0x08 = 2;
	body->m_footsteps.m_steps[3].m_unk0x00 = 15.0f;
	body->m_footsteps.m_steps[3].m_unk0x04 = 8.0f;
	body->m_footsteps.m_steps[3].m_unk0x08 = 3;
	body->m_footsteps.m_steps[4].m_unk0x00 = 17.0f;
	body->m_footsteps.m_steps[4].m_unk0x04 = 0.0f;
	body->m_footsteps.m_steps[4].m_unk0x08 = 4;
	body->m_footsteps.m_steps[5].m_unk0x00 = 20.0f;
	body->m_footsteps.m_steps[5].m_unk0x04 = 0.0f;
	body->m_footsteps.m_steps[5].m_unk0x08 = 5;
}

// FUNCTION: LEGORACERS2 0x447120
void cAIObject0x445ef0::FUN_00447120()
{
	cSoundManager* sound = FUN_004af2f0(1);
	cMechBody* body = m_unk0x1f4;
	sSkelFootsteps* steps = &body->m_footsteps;
	sound->VTable0x3c(steps->m_voices[5]);
	sound->VTable0x3c(steps->m_voices[4]);
	sound->VTable0x3c(steps->m_voices[3]);
	sound->VTable0x3c(steps->m_voices[2]);
	sound->VTable0x3c(steps->m_voices[1]);
	sound->VTable0x3c(steps->m_voices[0]);
}
