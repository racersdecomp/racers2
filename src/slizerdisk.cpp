// This unit's pi (maths.h's g_pi is made an alias of it: one copy in .rdata, rule D3).
// GLOBAL: LEGORACERS2 0x533ba0
static const float c_pi = 3.1415927f;
#define LR2_UNIT_PI c_pi

#include "slizerdisk.h"

#include "engineconsts.h"
#include "maths.h"
#include "weapondesc.h"

#include <math.h>


// Unit 0x48b490 - 0x48da50: the slizer disk weapon and its sensor. The 2 pi initialiser is
// 0x48b490/0x48b4a0; every global initialiser below has its own jmp thunk (0x48b4b0, 0x48b4d0,
// ...). 0x48d9f0 - 0x48da40 are the compiler's this-adjusting thunks for the cMobileBody vtables.

// GLOBAL: LEGORACERS2 0x548c74
float g_unk0x548c74 = 0.5f;

// The two particle textures, loaded by InitialiseObject and released by ShutDownObject.
// The texture paths (0x548c78, 0x548c7c) are pointers to strings at 0x547a74 and 0x548c88.
// GLOBAL: LEGORACERS2 0x548c78
const char* g_unk0x548c78 = "game data\\common\\effects\\common\\textures\\star.tga";
// GLOBAL: LEGORACERS2 0x548c7c
const char* g_unk0x548c7c = "game data\\common\\effects\\common\\textures\\disc trail\\trail01.tga";
// GLOBAL: LEGORACERS2 0x548c80
int g_unk0x548c80 = -1;
// GLOBAL: LEGORACERS2 0x548c84
int g_unk0x548c84 = -1;

// GLOBAL: LEGORACERS2 0x533bac
const float g_unk0x533bac = 0.25f;
// GLOBAL: LEGORACERS2 0x533bb0
const float g_unk0x533bb0 = 0.6f;
// GLOBAL: LEGORACERS2 0x533bd4
const float g_unk0x533bd4 = 80.0f;
// GLOBAL: LEGORACERS2 0x533bd8
const float g_unk0x533bd8 = 70.0f;
// GLOBAL: LEGORACERS2 0x533bdc
const float g_unk0x533bdc = 5.0f;
// GLOBAL: LEGORACERS2 0x533bb4
const float g_unk0x533bb4 = 0.0125f;
// GLOBAL: LEGORACERS2 0x533bb8
const float g_unk0x533bb8 = 0.8f;
// GLOBAL: LEGORACERS2 0x533bbc
const float g_unk0x533bbc = 1.5f;
// GLOBAL: LEGORACERS2 0x533bc0
const float g_unk0x533bc0 = 1.0f;
// GLOBAL: LEGORACERS2 0x533bc4
const float g_unk0x533bc4 = -0.35f;
// 0x533bc8 (1.8f, the trail's half width) is a literal in UpdateTrail.
// GLOBAL: LEGORACERS2 0x533bcc
const float g_unk0x533bcc = 1.2f;
// GLOBAL: LEGORACERS2 0x533be0
const float g_unk0x533be0 = 1.0f;
// 0x533ca0 (0.81525f, upward drift of the spark) is a literal in UpdateTrail.
// GLOBAL: LEGORACERS2 0x533bd0
const float g_unk0x533bd0 = 10.0f;

extern char g_unk0x553888[]; // 0x80 bytes, empty name

// GLOBAL: LEGORACERS2 0x576340
String24 g_unk0x576340 = String24("noname");

// GLOBAL: LEGORACERS2 0x5760f0
float g_unk0x5760f0 = 1.0f / g_unk0x548c74;

// GLOBAL: LEGORACERS2 0x576214
float g_unk0x576214 = 1.0f / g_unk0x533bac;

// Description of the disk object ("Weapon slizer", model "slizer disk.md2"), 0xf0 bytes; built by
// 0x48b540 (descinit.h). The same shape as sPickupDesc except for the two placement floats.
// GLOBAL: LEGORACERS2 0x576490
sMobileDescInit g_unk0x576490 = sWeaponDescInit(sMobileDescInit(sObjectDescHeader(2, String24("NoName"), String24(g_unk0x553888)),
	sMobilePlaceInit(sDescPlacement(sDescVec3(0.0f, 0.0f, 0.0f), sDescQuat(sDescVec3(0.0f, 0.0f, 0.0f), 1.0f),
		0.0f, 1.0f, 0.0f), 1.0f, sDescVec3(1.0f, 1.0f, 1.0f)),
	sFileName("game data\\common\\weapons\\slizer disk\\slizer disk.md2"), 0), "Weapon slizer");

// GLOBAL: LEGORACERS2 0x576218
float g_unk0x576218 = 1.0f / g_unk0x533bb0;

// GLOBAL: LEGORACERS2 0x576360
sVec3C SLIZER_CARRIED_OFFSET(0.0f, 1.5f, 0.0f);

// An ARGB colour packed from its channels (the original stores it at start-up, 0x48b780, so it lives in
// .bss: built by a function call rather than a constant, D15).
inline unsigned int FUN_inline_PackArgb(unsigned int p_a, unsigned int p_r, unsigned int p_g, unsigned int p_b)
{
	return (p_a << 24) | (p_r << 16) | (p_g << 8) | p_b;
}

// GLOBAL: LEGORACERS2 0x576220
unsigned int g_unk0x576220 = FUN_inline_PackArgb(0xff, 0xf0, 0xe0, 0x20);

// GLOBAL: LEGORACERS2 0x576358
float g_unk0x576358 = g_unk0x533bd4 - g_unk0x533bd8;

// GLOBAL: LEGORACERS2 0x57621c
float g_unk0x57621c = 0.8f * g_unk0x533bdc;

// GLOBAL: LEGORACERS2 0x576488
float g_unk0x576488 = 1.0f / g_unk0x57621c;

// GLOBAL: LEGORACERS2 0x576210
float g_unk0x576210 = g_unk0x533bd4 * 30.0f;

// FUNCTION: LEGORACERS2 0x48b850
cWeaponSlizer::cWeaponSlizer(sGeneralMobileDesc* p_desc) : cWeapon(p_desc)
{
	m_unk0x180 = 5;
}

// FUNCTION: LEGORACERS2 0x48b8c0
int cWeaponSlizer::VTable0x50()
{
	return sizeof(cWeaponSlizer);
}

// FUNCTION: LEGORACERS2 0x48bae0
void cWeaponSlizer::VTable0x5c()
{
	m_unk0x184 = 5;
	m_unk0x194 = 0;
	m_unk0x19c = 0;
	m_unk0x198 = 0;
}

// FUNCTION: LEGORACERS2 0x48b8d0
void cWeaponSlizer::InitialiseObject()
{
	if (!(m_flags & 0x800000)) {
		if (g_unk0x548c80 == -1) {
			g_unk0x548c80 = g_renderer->LoadTexture(g_unk0x548c78, 0, -1, 1, 1);
		}
		if (g_unk0x548c84 == -1) {
			g_unk0x548c84 = g_renderer->LoadTexture(g_unk0x548c7c, 0, -1, 1, 1);
		}
		LoadSounds();
		cWeaponSensor* sensor = new cWeaponSensor;
		m_unk0x1dc = sensor;
		sensor->m_flags |= 0x400000;
	}
	cWeapon::InitialiseObject();
	m_unk0x1dc->InitialiseObject();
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
	m_flags = (m_flags & 0xffe09fff) | 0x8000;
	sSlizerVertex* v = m_unk0x10a4;
	int handle = g_unk0x548c84;
	int i;
	for (i = 0x40; i != 0; i--, v++) {
		v->m_unk0x0c = handle;
		v->m_unk0x10[0].m_unk0x10 = 0.0f;
		v->m_unk0x10[1].m_unk0x10 = 1.0f;
		v->m_unk0x10[2].m_unk0x10 = 0.0f;
		v->m_unk0x10[3].m_unk0x10 = 1.0f;
		v->m_unk0x10[0].m_unk0x14 = 1.0f;
		v->m_unk0x10[1].m_unk0x14 = 1.0f;
		v->m_unk0x10[2].m_unk0x14 = 0.0f;
		v->m_unk0x10[3].m_unk0x14 = 0.0f;
		v->m_unk0x04 = 2;
	}
	for (i = 0; i < 0x30; i++) {
		m_unk0x1e0[i] = 0;
	}
	m_unk0x1a0 = 0;
}

// FUNCTION: LEGORACERS2 0x48ba20
void cWeaponSlizer::ShutDownObject()
{
	m_unk0x1dc->ShutDownObject();
	FreeSounds();
	FreeTrailParticles();
	if (g_unk0x548c80 != -1) {
		g_renderer->UnloadTexture(g_unk0x548c80, 1);
		g_unk0x548c80 = -1;
	}
	if (g_unk0x548c84 != -1) {
		g_renderer->UnloadTexture(g_unk0x548c84, 1);
		g_unk0x548c84 = -1;
	}
	cWeapon::ShutDownObject();
	if (m_unk0x1dc) {
		delete m_unk0x1dc;
	}
}

// FUNCTION: LEGORACERS2 0x48baa0
void cWeaponSlizer::VTable0x58(int p_a)
{
	cWeapon::VTable0x58(p_a);
	FUN_004b9830((cCollisionObject*) m_unk0x08);
	FUN_004b9830((cCollisionObject*) m_unk0x1dc->m_unk0x08);
	InitTrailParticles();
	FUN_0048c9f0();
}

// p_v += p_d * p_s (file-local inline; 0x48c740, 0x48bb00's first trail point). The scale is the FIRST
// parameter and callers pass it as an expression (no named local): measured, that gives it a symbol id between
// diff.x and diff.y in 0x48c740, which is the original's x87 operand order (notes/vc6_x87.md 7).
inline void FUN_inline_SdAddScaled(float p_s, Vector& p_v, const Vector& p_d)
{
	p_v.m_x = p_s * p_d.m_x + p_v.m_x;
	p_v.m_y = p_s * p_d.m_y + p_v.m_y;
	p_v.m_z = p_s * p_d.m_z + p_v.m_z;
}

// Column p_c of a matrix (file-local inline; 0x48bb00).
inline void FUN_inline_SdColumn(Vector& p_out, const sMatrix33* p_m, int p_c)
{
	p_out.m_x = p_m->FUN_inline_Get(p_c);
	p_out.m_y = p_m->FUN_inline_Get(p_c + 3);
	p_out.m_z = p_m->FUN_inline_Get(p_c + 6);
}

// p_v = p_d + p_v (file-local inline; 0x48bb00).
inline void FUN_inline_SdAdd(Vector& p_v, const Vector& p_d)
{
	p_v.m_x = p_d.m_x + p_v.m_x;
	p_v.m_y = p_d.m_y + p_v.m_y;
	p_v.m_z = p_d.m_z + p_v.m_z;
}

// The kart as 0x48bb00 sees it: its body part at 0x58 (file-local view).
struct sSlizerKart {
	char m_unk0x00[0x58];
	cMobileBody m_body; // 0x58
};

// FUNCTION: LEGORACERS2 0x48bb00
void cWeaponSlizer::Launch()
{
	sMatrix33* kartMat = ((sSlizerKart*) m_unk0x190->m_unk0x1e8)->m_body.GetMatrix();
	FUN_inline_SdColumn(m_unk0x1a4, kartMat, 2);
	FUN_inline_SdColumn(m_unk0x1b0, kartMat, 1);
	m_unk0xc0 = m_unk0x1a4;
	float angle = GetLaunchRotation();
	if (angle != 0.0f) {
		RotVectorAroundAnAxis(&m_unk0x1a4, &m_unk0x1b0, angle, 0);
	}
	m_unk0x1a4 *= g_unk0x576210 * g_unk0x5790d4;
	Vector* kartVel = &m_unk0x190->m_unk0x1e8->m_unk0x118;
	*kartVel *= m_unk0x120;
	m_unk0xa8 = *kartVel;
	FUN_inline_SdAdd(m_unk0xa8, m_unk0x1a4);
	m_unk0xc0 = m_unk0xa8;
	m_unk0x1c0 = m_unk0xa8;
	m_pos = *m_unk0x190->VTable0x54();
	Vector offset = SLIZER_CARRIED_OFFSET;
	sMatrix33 ownerMat;
	ownerMat.FUN_004a4d30(m_unk0x190->VTable0x58());
	offset.FUN_004a4e00(ownerMat);
	m_pos += offset;
	cMobileBody* body = (cMobileBody*) ((char*) this + 0x58);
	body->SetRot(m_unk0x190->VTable0x58());
	m_unk0x1cc = m_unk0x1b0;
	if (m_flags & 8) {
		m_flags &= ~8;
		if (!(m_flags & 8)) {
			m_flags |= 0x2000000;
		}
	}
	if (m_flags & 2) {
		m_flags &= ~2;
	}
	unsigned int& sensorFlags = m_unk0x1dc->m_flags;
	if (sensorFlags & 2) {
		sensorFlags &= ~2;
	}
	m_unk0x1a0 = 1;
	m_unk0x184 = 4;
	FUN_004b9850(cMobileBody::m_unk0x08);
	FUN_004b9850(m_unk0x1dc->cMobileBody::m_unk0x08);
	m_unk0x9c = m_unk0x190->m_unk0x60;
	m_unk0x1dc->m_unk0x9c = m_unk0x190->m_unk0x60;
	Vector next = m_pos;
	FUN_inline_SdAddScaled(g_unk0x5790d4, next, m_unk0xc0);
	m_unk0x1dc->SetSensorPosition(&next, &m_unk0x1b0, &m_unk0xc0);
	m_unk0x1d8 = 0;
	m_unk0x194 = 0;
	m_unk0x1bc = g_unk0x533bd4;
	m_unk0x2ca8->VTable0x34();
	m_unk0x2cac->VTable0x34();
}

// Fifteen angle constants built by 0x48be10; nothing reads them. The factors are float literals
// (pooled constants, X2) except -0.25, which the original loads from racemanager.cpp's named
// constant at 0x52f7a4.
extern const float g_k0x52f7a4; // -0.25 (racemanager.cpp)
struct sSlizerAngles {
	sSlizerAngles()
	{
		m_f[2] = 0.0f;
		m_f[3] = 0.0f;
		m_f[6] = 0.0f;
		m_f[10] = 0.0f;
		m_f[11] = 0.0f;
		m_f[12] = 0.0f;
		m_f[0] = c_pi * -0.5f;
		m_f[13] = 0.0f;
		m_f[14] = 0.0f;
		m_f[1] = c_pi * 0.5f;
		float pi = c_pi; // match-only: X3 local makes pi the first-loaded operand (fld pi; fmul k)
		m_f[4] = g_k0x52f7a4 * pi;
		m_f[5] = g_unk0x52f49c * c_pi;
		m_f[7] = -c_pi;
		m_f[8] = (c_pi * 3.0f) * g_k0x52f7a4;
		m_f[9] = m_f[8];
	}
	float m_f[15];
};

// GLOBAL: LEGORACERS2 0x57669c
sSlizerAngles g_unk0x57669c;

// FUNCTION: LEGORACERS2 0x48bee0
float cWeaponSlizer::GetLaunchRotation()
{
	if (m_unk0x190->GetControlData(1)->m_unk0x01 & 0x40) {
		return -c_pi;
	}
	return 0.0f;
}

// FUNCTION: LEGORACERS2 0x48bf10
void cWeaponSlizer::VTable0x60()
{
	Vector* ownerPos = m_unk0x190->VTable0x54();
	Vector* pos = GetPos();
	{ // match-only scope (lastmile: F1 frame layout)
	Vector d = *pos;
	d -= *ownerPos;
	if (d.FUN_00431ef0(d) < 1000000.0f) {
		Vector* at = &m_pos;
		g_unk0x55449c->m_unk0x64->InitiateFireball(at, 1.0f);
		sColour colour;
		colour.m_r = 0x40;
		colour.m_g = 0x40;
		colour.m_b = 0xff;
		colour.m_a = 0;
		g_unk0x55449c->m_unk0x64->InitiateHotFragments(at, 1.5f, 3.0f, 0x100, colour, 1.0f);
		m_unk0x2cb4->VTable0x34();
	}
	}
	if ((m_flags & 8) != 8) {
		m_flags |= 8;
		if (!(m_flags & 8)) {
			m_flags |= 0x2000000;
		}
	}
	if ((m_flags & 2) != 2) {
		m_flags |= 2;
	}
	unsigned int& sensorFlags = m_unk0x1dc->m_flags;
	if ((sensorFlags & 2) != 2) {
		sensorFlags |= 2;
	}
	FUN_004b9830((cCollisionObject*) m_unk0x08);
	FUN_004b9830((cCollisionObject*) m_unk0x1dc->m_unk0x08);
	cWeapon::VTable0x60();
	FreeTrailParticles();
	m_unk0x2cac->VTable0x38();
}

// a x b by value; z is computed first.
inline Vector FUN_inline_SdCross(const Vector& p_a, const Vector& p_b)
{
	Vector r;
	r.m_z = p_a.m_x * p_b.m_y - p_a.m_y * p_b.m_x;
	r.m_x = p_a.m_y * p_b.m_z - p_a.m_z * p_b.m_y;
	r.m_y = p_a.m_z * p_b.m_x - p_a.m_x * p_b.m_z;
	return r;
}

// FUNCTION: LEGORACERS2 0x48c060
int cWeaponSlizer::VTable0x18(float p_time)
{
	int result = cWeapon::VTable0x18(p_time);
	switch (m_unk0x184) {
	case 5:
		m_unk0x194f = p_time + m_unk0x194f;
		if (!(m_unk0x190->GetControlData(0)->m_unk0x01 & 8) || m_unk0x194f > g_unk0x533be0) {
			Launch();
		}
		return 1;
	case 4:
		m_unk0x19cf = p_time + m_unk0x19cf;
		if (m_unk0x19cf > g_unk0x533bb0) {
			m_unk0x19cf = m_unk0x19cf - g_unk0x533bb0;
		}
		m_unk0x198f = (g_unk0x576218 * c_pi * m_unk0x19cf) * 2.0f;
		Vector* dir = &m_unk0x1b0;
		m_unk0x1b0.m_x = (m_unk0x1cc.m_x - m_unk0x1b0.m_x) * p_time * 1e+01f + m_unk0x1b0.m_x;
		m_unk0x1b0.m_y = (m_unk0x1cc.m_y - m_unk0x1b0.m_y) * p_time * 1e+01f + m_unk0x1b0.m_y;
		m_unk0x1b0.m_z = (m_unk0x1cc.m_z - m_unk0x1b0.m_z) * p_time * 1e+01f + m_unk0x1b0.m_z;
		dir->FUN_004a4c80();
		float s = (float) sin(m_unk0x198f);
		float c = (float) cos(m_unk0x198f);
		Vector w;
		w.m_z = -(s * dir->m_y);
		w.m_x = c * dir->m_y;
		w.m_y = s * dir->m_z - c * dir->m_x;
		w.FUN_004a4c80();
		sMatrix33 mat;
		Vector up = FUN_inline_SdCross(w, *dir);
		mat.FUN_inline_SetColumn(0, w.m_x, w.m_y, w.m_z);
		mat.FUN_inline_SetColumn(1, dir->m_x, dir->m_y, dir->m_z);
		mat.FUN_inline_SetColumn(2, up.m_x, up.m_y, up.m_z);
		sQuat rot;
		rot.FUN_004a55f0(mat);
		cMobileBody* body = (cMobileBody*) ((char*) this + 0x58);
		body->SetRot(&rot);
		UpdateTrail(p_time);
		m_unk0x194f = p_time + m_unk0x194f;
		if (m_unk0x194f > g_unk0x533bdc) {
			VTable0x60();
		}
		cObject* kart = (cObject*) m_unk0x190->m_unk0x1e8;
		Vector* kartPos = ((cMobileBody*) ((char*) kart + 0x58))->GetPos();
		Vector* pos = body->GetPos();
		Vector d = *pos;
		d -= *kartPos;
		if (d.m_x * d.m_x + d.m_y * d.m_y + d.m_z * d.m_z > 1000000.0f) {
			VTable0x60();
		}
		float t = m_unk0x194f < g_unk0x57621c ? m_unk0x194f : g_unk0x57621c;
		m_unk0x1bc = g_unk0x533bd4 - (g_unk0x576488 * g_unk0x576358) * t;
		return 1;
	}
	return result;
}

// FUNCTION: LEGORACERS2 0x48c340
void cWeaponSlizer::Render()
{
	cObject::Render();
	cParticle** slot = m_unk0x1e0;
	int i;
	for (i = 0x30; i != 0; i--, slot++) {
		cParticle* node = *slot;
		if (node && *(int*) ((char*) node + 0x58)) {
			int key = g_renderer->FUN_004bdf00(&node->m_unk0x10);
			g_renderer->m_unk0x7c->VTable0x00(2, 0, (cRenderGroup*) node, key);
		}
	}
	sSlizerVertex* v = m_unk0x10a4;
	sSlizerTrail* trail = m_unk0x2a4;
	for (i = 0; i < 0x40; i++, v++, trail++) {
		if (trail->m_unk0x34 > 0.0f) {
			unsigned char c = (unsigned char) (int) (trail->m_unk0x34 * 255.0f);
			unsigned char bytes[4];
			bytes[0] = c;
			bytes[1] = c;
			bytes[2] = c;
			bytes[3] = c;
			unsigned int colour = *(unsigned int*) bytes;
			v->m_unk0x10[0].m_unk0x00 = trail->m_unk0x0c;
			v->m_unk0x10[1].m_unk0x00 = trail->m_unk0x18;
			v->m_unk0x10[0].m_unk0x0c = colour;
			v->m_unk0x10[1].m_unk0x0c = colour;
			int prevIndex = i == 0 ? 0x3f : i - 1;
			sSlizerTrail* prev = &m_unk0x2a4[prevIndex];
			if (prev->m_unk0x34 == 0.0f || prevIndex == m_unk0x2ca4) {
				v->m_unk0x10[2].m_unk0x00 = trail->m_unk0x0c;
				v->m_unk0x10[3].m_unk0x00 = trail->m_unk0x18;
				v->m_unk0x10[2].m_unk0x0c = colour;
				v->m_unk0x10[3].m_unk0x0c = colour;
			} else {
				unsigned char c2 = (unsigned char) (int) (trail->m_unk0x34 * 255.0f);
				unsigned char bytes2[4];
				bytes2[0] = c2;
				bytes2[1] = c2;
				bytes2[2] = c2;
				bytes2[3] = c2;
				unsigned int colour2 = *(unsigned int*) bytes2;
				v->m_unk0x10[2].m_unk0x00 = prev->m_unk0x0c;
				v->m_unk0x10[3].m_unk0x00 = prev->m_unk0x18;
				v->m_unk0x10[2].m_unk0x0c = colour2;
				v->m_unk0x10[3].m_unk0x0c = colour2;
			}
			int key = g_renderer->FUN_004bdf00(&v->m_unk0x10[0].m_unk0x00);
			g_renderer->m_unk0x7c->VTable0x00(3, 0, (cRenderGroup*) v, key);
		}
	}
}

// FUNCTION: LEGORACERS2 0x48c540
int cWeaponSlizer::VTable0x24()
{
	if (m_unk0x184 == 4) {
		m_unk0x108 = sVec3C(0.0f, 0.0f, 0.0f);
		m_unk0xcc = sVec3C(0.0f, 0.0f, 0.0f);
		m_unk0xb4 = sVec3C(0.0f, 0.0f, 0.0f);
		m_unk0xfc = sVec3C(0.0f, 0.0f, 0.0f);
		sContact contact;
		if (m_unk0x1dc->GetSensorInfo(&contact)) {
			m_unk0x1cc = contact.m_unk0x0c;
			float d = contact.m_unk0x24 - g_unk0x533bcc;
			Vector t = *((cMobileBody*) ((char*) m_unk0x1dc + 0x58))->GetPos();
			float k = -d;
			Vector* axis = &m_unk0x1dc->m_unk0x194;
			t.m_x = k * axis->m_x + t.m_x;
			t.m_y = k * axis->m_y + t.m_y;
			t.m_z = k * axis->m_z + t.m_z;
			t.m_x = t.m_x - m_pos.m_x;
			t.m_y = t.m_y - m_pos.m_y;
			t.m_z = t.m_z - m_pos.m_z;
			t.FUN_004a4c80();
			float s = m_unk0x1bc;
			m_unk0x1c0.m_x = t.m_x * s;
			m_unk0x1c0.m_y = t.m_y * s;
			m_unk0x1c0.m_z = t.m_z * s;
			return 1;
		}
		m_unk0x1c0 = m_unk0xc0;
	}
	return 1;
}

// FUNCTION: LEGORACERS2 0x48c740
int cWeaponSlizer::VTable0x20()
{
	if (m_unk0x184 == 4) {
		Vector diff = m_unk0x1c0;
		diff -= m_unk0xc0;
		FUN_inline_SdAddScaled(g_unk0x5790d4 * 10.0f, m_unk0xc0, diff);
		FUN_inline_SdAddScaled(g_unk0x5790d4, m_pos, m_unk0xc0);
		m_unk0xa8 = m_unk0xc0;
		Vector next = m_pos;
		FUN_inline_SdAddScaled(g_unk0x5790d4, next, m_unk0xc0);
		m_unk0x1dc->SetSensorPosition(&next, &m_unk0x1b0, &m_unk0xc0);
		return 1;
	}
	return 0;
}

// FUNCTION: LEGORACERS2 0x48c880
void cSlizerDiskBody::FUN_0048c880(sContact* p_contact, int p_unused)
{
#define DISK ((cWeaponSlizer*) ((char*) this - 0x58))
	if (m_unk0x12c == 4) {
		cObject* other = p_contact->m_shapeA->m_owner;
		if (other == DISK) {
			other = p_contact->m_shapeB->m_owner;
		}
		other->VTable0x3c(&g_hitBySlizer, DISK);
		if (m_unk0x12c == 4) {
			if (++m_unk0x180 == 0x32) {
				DISK->VTable0x60();
			} else {
				m_unk0x2c58->VTable0x34();
			}
		}
	}
#undef DISK
}

// FUNCTION: LEGORACERS2 0x48c8f0
int cSlizerDiskBody::FUN_0048c8f0(int p_unused)
{
	return m_unk0x12c != 4;
}

// FUNCTION: LEGORACERS2 0x48c9f0
void cWeaponSlizer::FUN_0048c9f0()
{
	for (int i = 0; i < 0x40; i++) {
		m_unk0x2a4[i].m_unk0x34 = 0;
	}
	m_unk0x2ca4 = 0;
}

// FUNCTION: LEGORACERS2 0x48ca20
void cWeaponSlizer::FreeTrailParticles()
{
	for (int i = 0; i < 0x30; i++) {
		g_unk0x67a318.FreeParticle(m_unk0x1e0[i]);
		m_unk0x1e0[i] = 0;
	}
}

// FUNCTION: LEGORACERS2 0x48d3e0
void cWeaponSlizer::FreeSounds()
{
	FUN_004af2f0(1)->VTable0x40(this);
}

// FUNCTION: LEGORACERS2 0x48ca50
void cWeaponSlizer::UpdateTrail(float p_time)
{
	m_unk0x2ca4 = (m_unk0x2ca4 + 1) % 0x40;
	sSlizerTrail* trail = &m_unk0x2a4[m_unk0x2ca4];
	m_unk0x2a0++;
	cParticle* node = m_unk0x1e0[m_unk0x2a0 % 0x30];
	sMatrix33 mat;
	mat.FUN_004a4d30(&m_rot);
	Vector up;
	up.FUN_inline_Set(mat.m_m[0][1], mat.m_m[1][1], mat.m_m[2][1]);
	if (node) {
		Vector fwd;
		fwd.FUN_inline_Set(mat.m_m[0][2], mat.m_m[1][2], mat.m_m[2][2]);
		Vector pos = m_pos;
		*(int*) ((char*) node + 0x58) = 1;
		pos.m_y -= 0.5f;
		pos += fwd;
		node->m_unk0x10 = pos;
		fwd.m_y += 0.81525f;
		node->m_unk0x00 = fwd;
		node->m_unk0x4cf = g_unk0x533bb4;
		node->m_unk0x50 = 1.0f;
	}
	Vector side;
	side.m_z = up.m_x * m_unk0xc0.m_y - up.m_y * m_unk0xc0.m_x;
	side.m_x = up.m_y * m_unk0xc0.m_z - up.m_z * m_unk0xc0.m_y;
	side.m_y = up.m_z * m_unk0xc0.m_x - up.m_x * m_unk0xc0.m_z;
	side.FUN_004a4c80();
	side *= 1.8f;
	trail->m_unk0x00 = m_pos;
	trail->m_unk0x24 = side;
	trail->m_unk0x30 = 1.0f;
	trail->m_unk0x34 = 1.0f;
	int i;
	for (i = 0; i < 0x30; i++) {
		node = m_unk0x1e0[i];
		if (node) {
			node->m_unk0x50 = node->m_unk0x50 - g_unk0x533bbc * p_time;
			if (node->m_unk0x50 < 0.0f) {
				node->m_unk0x50 = 0.0f;
			}
			float fade = node->m_unk0x50;
			unsigned int colour = g_unk0x576220;
			unsigned int alpha = FUN_inline_FloatToInt(fade * 255.0f);
			if (alpha & 0x80000000) {
				alpha = 0;
			} else if (alpha > 0xff) {
				alpha = 0xff;
			}
			unsigned char* cb = (unsigned char*) &colour;
			cb[2] = (unsigned char) ((cb[2] * alpha) >> 8);
			cb[1] = (unsigned char) ((cb[1] * alpha) >> 8);
			cb[0] = (unsigned char) ((cb[0] * alpha) >> 8);
			cb[3] = (unsigned char) ((cb[3] * alpha) >> 8);
			node->m_unk0x1c = colour;
			float size = g_unk0x533bb8 * p_time + node->m_unk0x4cf;
			node->m_unk0x4cf = size;
			node->m_unk0x38 = size;
			*(int*) &node->m_unk0x3c = *(int*) &size;
			float step = p_time * 4.0f;
			Vector move = node->m_unk0x00;
			move *= step;
			node->m_unk0x10.m_x = move.m_x + node->m_unk0x10.m_x;
			node->m_unk0x10.m_y = move.m_y + node->m_unk0x10.m_y;
			node->m_unk0x10.m_z = move.m_z + node->m_unk0x10.m_z;
			node->m_unk0x40 = FUN_inline_FloatToInt((256.0f / (c_pi + c_pi)) * (m_unk0x198f * 0.2f)) & 0xff;
		}
	}
	sSlizerTrail* t = m_unk0x2a4;
	for (i = 0; i < 0x40; i++, t++) {
		t->m_unk0x34 = t->m_unk0x34 - g_unk0x533bc0 * p_time;
		if (t->m_unk0x34 < 0.0f) {
			t->m_unk0x34 = 0.0f;
		} else {
			t->m_unk0x30 = t->m_unk0x30 - g_unk0x533bc4 * p_time;
			if (t->m_unk0x30 < 0.0f) {
				t->m_unk0x30 = 0.0f;
			}
			Vector offset = t->m_unk0x24;
			float width = t->m_unk0x30;
			offset *= width;
			t->m_unk0x0c = t->m_unk0x00;
			t->m_unk0x0c -= offset;
			t->m_unk0x18 = t->m_unk0x00;
			t->m_unk0x18.m_x = offset.m_x + t->m_unk0x18.m_x;
			t->m_unk0x18.m_y = offset.m_y + t->m_unk0x18.m_y;
			t->m_unk0x18.m_z = offset.m_z + t->m_unk0x18.m_z;
		}
	}
}

// The weapon sound descriptions are built from (name, file, owner): the original constructs the owner name first,
// then the file, then the name (right-to-left argument order), and copies them in member order.
struct sSlizerSoundDesc : public sInitSoundEffect {
	sSlizerSoundDesc(const String24& p_name, const sFileName& p_file, const String24& p_owner) : sInitSoundEffect(p_owner, p_name, p_file) {}
};

// GLOBAL: LEGORACERS2 0x576228
sSlizerSoundDesc g_unk0x576228 = sSlizerSoundDesc("SL_FLY", "game data\\sounds\\weapons\\loops\\slfly.vag", "noname");

// GLOBAL: LEGORACERS2 0x576370
sSlizerSoundDesc g_unk0x576370 = sSlizerSoundDesc("SL_BOUNCE", "game data\\sounds\\weapons\\slbounce.vag", "noname");

// GLOBAL: LEGORACERS2 0x5760f8
sSlizerSoundDesc g_unk0x5760f8 = sSlizerSoundDesc("SL_FIRE", "game data\\sounds\\weapons\\slfire.vag", "noname");

// GLOBAL: LEGORACERS2 0x576580
sSlizerSoundDesc g_unk0x576580 = sSlizerSoundDesc("SL_EXPLODE", "game data\\sounds\\weapons\\slhit.vag", "noname");

// FUNCTION: LEGORACERS2 0x48d310
void cWeaponSlizer::LoadSounds()
{
	cUnk0x4af2f0* sm = FUN_004af2f0(1);
	sm->VTable0x34((sSoundDesc*) &g_unk0x576228, this, 0);
	sm->VTable0x34((sSoundDesc*) &g_unk0x576370, this, 0);
	sm->VTable0x34((sSoundDesc*) &g_unk0x5760f8, this, 0);
	sm->VTable0x34((sSoundDesc*) &g_unk0x576580, this, 0);
	m_unk0x2cac = sm->VTable0x44(this, &String24("SL_FLY"));
	m_unk0x2cb0 = sm->VTable0x44(this, &String24("SL_BOUNCE"));
	m_unk0x2ca8 = sm->VTable0x44(this, &String24("SL_FIRE"));
	m_unk0x2cb4 = sm->VTable0x44(this, &String24("SL_EXPLODE"));
}

inline void FUN_inline_Set(sVec2* p_v, float p_x, float p_y)
{
	p_v->m_x = p_x;
	p_v->m_y = p_y;
}

// A particle's texture handle and coordinates (the local in 0x48c910).
struct sSlizerTex {
	sSlizerTex(int p_handle, const sVec2& p_a, const sVec2& p_b)
	{
		m_handle = p_handle;
		*(sVec2*) &m_uv[0] = p_a;
		*(sVec2*) &m_uv[2] = p_b;
	}
	int m_handle;
	float m_uv[4];
};

// FUNCTION: LEGORACERS2 0x48c910
void cWeaponSlizer::InitTrailParticles()
{
	sSlizerTex tex(g_unk0x548c80, sVec2(0.0f, 1.0f), sVec2(1.0f, 0.0f));
	cParticle** slot = m_unk0x1e0;
	for (int i = 0x30; i != 0; i--) {
		cParticle* node = g_unk0x67a318.GetParticle();
		if (node) {
			node->m_unk0x0c = g_unk0x576220;
			node->m_unk0x48 = 2;
			FUN_inline_Set((sVec2*) &node->m_unk0x38, g_unk0x533bb4, g_unk0x533bb4);
			*(sSlizerTex*) &node->m_unk0x20 = tex;
			*(int*) ((char*) node + 0x58) = 0;
			*(float*) ((char*) node + 0x50) = 1.0f;
		}
		*slot = node;
		slot++;
	}
	m_unk0x2a0 = 0;
}

// FUNCTION: LEGORACERS2 0x48d830
void cWeaponSensor::FUN_0048d830()
{
	m_unk0x184 = sVec3C(0.0f, 0.0f, 0.0f);
	m_unk0x190 = 3.4028235e38f;
	m_unk0x180 = 0;
}

// FUNCTION: LEGORACERS2 0x48d880
int cWeaponSensor::GetSensorInfo(sContact* p_out)
{
	if (m_unk0x180) {
		p_out->m_unk0x0c = m_unk0x184;
		p_out->m_unk0x24 = m_unk0x190;
		return 1;
	}
	return 0;
}

// Description of the sensor object ("disk sensor.md2"), built by 0x48d410: a mobile description stored
// straight into the global (descinit.h), plain sFileName model (built after the names), no name override.
// GLOBAL: LEGORACERS2 0x576000
sMobileDescBitsInit DefaultSensorInit = sMobileDescBitsInit(sObjectDescHeader(2, String24("NoName"), String24(g_unk0x553888)),
	sMobilePlaceInit(sDescPlacement(sDescVec3(0.0f, 0.0f, 0.0f), sDescQuat(sDescVec3(0.0f, 0.0f, 0.0f), 1.0f),
		0.5f, 0.5f, 0.0f), 1.0f, sDescVec3(1.0f, 1.0f, 1.0f)),
	sFileName("game data\\common\\weapons\\slizer disk\\disk sensor.md2"), 0);

// FUNCTION: LEGORACERS2 0x48d590
cWeaponSensor::cWeaponSensor() : cGeneralMobile(11, (sGeneralMobileDesc*) &DefaultSensorInit)
{
}

// SYNTHETIC: LEGORACERS2 0x48d5c0
// cWeaponSensor::`scalar deleting destructor'

// FUNCTION: LEGORACERS2 0x48d5e0 (the scalar deleting destructor 0x48d5c0 is generated)
cWeaponSensor::~cWeaponSensor()
{
}

// FUNCTION: LEGORACERS2 0x48d600
void cWeaponSensor::InitialiseObject()
{
	cGeneralMobile::InitialiseObject();
	if ((m_flags & 2) != 2) {
		m_flags |= 2;
	}
	if ((m_flags & 8) != 8) {
		m_flags |= 8;
		if (!(m_flags & 8)) {
			m_flags |= 0x2000000;
		}
	}
	if ((m_flags & 4) != 4) {
		m_flags |= 4;
	}
	FUN_004b9830((cCollisionObject*) m_unk0x08);
	sVec3C up(0.0f, -1.0f, 0.0f);
	sVec3C zero(0.0f, 0.0f, 0.0f);
	((cCollisionObject*) m_unk0x08)->SetupAsRay(&zero, &up, g_unk0x533bd0);
	m_flags = (m_flags & 0xffe03fff) | 0x2000;
}

// v * s by value (orig 0x48d8d0: x and y to stack temporaries, z kept on the FPU for the -=).
static inline Vector FUN_inline_DiskScaled(const Vector& p_v, float p_s)
{
	Vector r;
	r.m_x = p_v.m_x * p_s;
	r.m_y = p_v.m_y * p_s;
	r.m_z = p_v.m_z * p_s;
	return r;
}

// d += v * s (b49 b; s = 2 gives `fld; fadd st,st; fadd [d]`).
// match-only: the float locals emit no code; each one before the scheduler's 81-entry window cut takes a slot, and
// with one or two more slots than the plain form the cut falls where the original's does (measured, cx13). Which
// form the original had (local, accessor, pass-through helper) is not known.
static inline void FUN_inline_DiskAddScaled(Vector& p_d, const Vector& p_v, float p_s)
{
	float x = p_v.m_x;
	p_d.m_x += x * p_s;
	float y = p_v.m_y;
	p_d.m_y += y * p_s;
	float z = p_v.m_z;
	p_d.m_z += z * p_s;
}

// FUNCTION: LEGORACERS2 0x48d8d0
void cWeaponSensor::SetSensorPosition(const Vector* p_pos, const Vector* p_dir, const Vector* p_vel)
{
	sVec3C up(0.0f, 1.0f, 0.0f);
	Vector w;
	w.FUN_inline_Cross(*p_vel, up); // vel x up: the pooled 0.0 the original subtracts (X14 / L3n)
	w.FUN_004a4c80();
	float d = w.FUN_inline_Dot(*p_dir);
	m_unk0x194 = *p_dir;
	m_unk0x194 -= FUN_inline_DiskScaled(w, d);
	m_unk0x194.FUN_004a4c80();
	m_pos = *p_pos;
	FUN_inline_DiskAddScaled(m_pos, m_unk0x194, 2.0f);
	m_rot.CreateReorientationQuat(up, m_unk0x194);
	FUN_0048d830();
}

inline void FUN_inline_Conjugate(sQuat* p_out, const sQuat& p_in)
{
	*p_out = p_in;
	p_out->m_x = -p_in.m_x;
	p_out->m_y = -p_in.m_y;
	p_out->m_z = -p_in.m_z;
	p_out->m_w = p_in.m_w;
}

inline float FUN_inline_Fabs(float p_x)
{
	unsigned int bits = *(unsigned int*) &p_x & 0x7fffffff;
	return *(float*) &bits;
}

// FUNCTION: LEGORACERS2 0x48d6c0
int cDiskSensorBody::PreventCollisionImpulse(sContact* p_contact)
{
	if (p_contact->m_shapeA->m_owner == (cObject*) ((char*) this - 0x58)) {
		cObject* other = p_contact->m_shapeB->m_owner;
		if (!other->m_unk0x54->VTable0x00(0)) {
			if (((cMobileBody*) ((char*) other + 0x58))->VTable0x34(p_contact) != 1) {
				m_unk0x128++;
				Vector v = *(Vector*) p_contact;
				sQuat q;
				FUN_inline_Conjugate(&q, m_rot);
				sMatrix33 m;
				m.FUN_004a4d30(&q);
				v.FUN_004a4e00(m);
				float dist = FUN_inline_Fabs(v.m_y);
				if (m_unk0x138 > dist) {
					m_unk0x138 = dist;
					Vector* n = &m_unk0x12c;
					*n = p_contact->m_unk0x0c;
					if ((m_unk0x13c.m_z * n->m_z) + (m_unk0x13c.m_y * n->m_y) + (m_unk0x13c.m_x * n->m_x) < 0.0f) {
						*n *= (-1.0f);
					}
				}
			}
		}
	}
	return 1;
}

int cWeaponSensor::VTable0x34(sContact* p_contact)
{
	return ((cDiskSensorBody*) FUN_inline_MobileBody())->PreventCollisionImpulse(p_contact);
}

int cWeaponSlizer::VTable0x34(sContact* p_contact)
{
	return ((cSlizerDiskBody*) FUN_inline_MobileBody())->FUN_0048c8f0((int) p_contact);
}

void cWeaponSlizer::Body0x3c(int p_a, int p_b)
{
	((cSlizerDiskBody*) FUN_inline_MobileBody())->FUN_0048c880((sContact*) p_a, p_b);
}
