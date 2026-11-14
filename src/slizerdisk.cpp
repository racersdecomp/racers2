#include "slizerdisk.h"

#include "engineconsts.h"
#include "maths.h"

// Unit 0x48b490 - 0x48da50: the slizer disk weapon and its sensor. The 2 pi initialiser is
// 0x48b490/0x48b4a0; every global initialiser below has its own jmp thunk (0x48b4b0, 0x48b4d0,
// ...). 0x48d9f0 - 0x48da40 are the compiler's this-adjusting thunks for the cMobileBody vtables.

// GLOBAL: LEGORACERS2 0x548c74
float g_unk0x548c74 = 0.5f;

// The two particle textures, loaded by FUN_004a2f10 and released by FUN_004a2fe0.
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
// GLOBAL: LEGORACERS2 0x533bd0
const float g_unk0x533bd0 = 10.0f;
// GLOBAL: LEGORACERS2 0x533c9c
const float g_unk0x533c9c = 1000000.0f;

// GLOBAL: LEGORACERS2 0x576340
sName24 g_unk0x576340 = sName24("noname");

// GLOBAL: LEGORACERS2 0x5760f0
float g_unk0x5760f0 = g_unk0x52f2d0 / g_unk0x548c74;

// GLOBAL: LEGORACERS2 0x576214
float g_unk0x576214 = g_unk0x52f2d0 / g_unk0x533bac;

// GLOBAL: LEGORACERS2 0x576218
float g_unk0x576218 = g_unk0x52f2d0 / g_unk0x533bb0;

// GLOBAL: LEGORACERS2 0x576220
unsigned int g_unk0x576220 = 0xfff0e020;

// GLOBAL: LEGORACERS2 0x576360
sVec3C g_unk0x576360(0.0f, 1.5f, 0.0f);

// GLOBAL: LEGORACERS2 0x576358
float g_unk0x576358 = g_unk0x533bd4 - g_unk0x533bd8;

// GLOBAL: LEGORACERS2 0x57621c
float g_unk0x57621c = g_unk0x533bdc * g_unk0x52f3f8;

// GLOBAL: LEGORACERS2 0x576488
float g_unk0x576488 = g_unk0x52f2d0 / g_unk0x57621c;

// GLOBAL: LEGORACERS2 0x576210
float g_unk0x576210 = g_unk0x533bd4 * g_unk0x53156c;

// FUNCTION: LEGORACERS2 0x48b850
cSlizerDisk::cSlizerDisk(sGeneralMobileDesc* p_desc) : cWeapon(p_desc)
{
	m_unk0x180 = 5;
}

// Description of the disk object ("Weapon slizer", model "slizer disk.md2"), 0xf0 bytes. Its initialiser
// is 0x48b540 (454 bytes) with the thunk 0x48b530; not reproduced yet.
// GLOBAL: LEGORACERS2 0x576490
sGeneralMobileDesc g_unk0x576490;

// GLOBAL: LEGORACERS2 0x576228
sWeaponSoundDesc g_unk0x576228 = sWeaponSoundDesc("noname", "SL_FLY", "game data\\sounds\\weapons\\loops\\slfly.vag");

// GLOBAL: LEGORACERS2 0x576370
sWeaponSoundDesc g_unk0x576370 = sWeaponSoundDesc("noname", "SL_BOUNCE", "game data\\sounds\\weapons\\slbounce.vag");

// GLOBAL: LEGORACERS2 0x5760f8
sWeaponSoundDesc g_unk0x5760f8 = sWeaponSoundDesc("noname", "SL_FIRE", "game data\\sounds\\weapons\\slfire.vag");

// GLOBAL: LEGORACERS2 0x576580
sWeaponSoundDesc g_unk0x576580 = sWeaponSoundDesc("noname", "SL_EXPLODE", "game data\\sounds\\weapons\\slhit.vag");

// FUNCTION: LEGORACERS2 0x48b8c0
int cSlizerDisk::VTable0x50()
{
	return sizeof(cSlizerDisk);
}

// FUNCTION: LEGORACERS2 0x48bae0
void cSlizerDisk::VTable0x5c()
{
	m_unk0x184 = 5;
	m_unk0x194 = 0;
	m_unk0x19c = 0;
	m_unk0x198 = 0;
}

// FUNCTION: LEGORACERS2 0x48b8d0
void cSlizerDisk::FUN_004a2f10()
{
	if (!(m_flags & 0x800000)) {
		if (g_unk0x548c80 == -1) {
			g_unk0x548c80 = g_unk0x549dfc->FUN_004c0b70(g_unk0x548c78, 0, -1, 1, 1);
		}
		if (g_unk0x548c84 == -1) {
			g_unk0x548c84 = g_unk0x549dfc->FUN_004c0b70(g_unk0x548c7c, 0, -1, 1, 1);
		}
		FUN_0048d310();
		cDiskSensor* sensor = new cDiskSensor;
		m_unk0x1dc = sensor;
		sensor->m_flags |= 0x400000;
	}
	cWeapon::FUN_004a2f10();
	m_unk0x1dc->FUN_004a2f10();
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
		v->m_unk0x10[0].m_unk0x0c.m_y = 0.0f;
		v->m_unk0x10[1].m_unk0x0c.m_y = 1.0f;
		v->m_unk0x10[2].m_unk0x0c.m_y = 0.0f;
		v->m_unk0x10[3].m_unk0x0c.m_y = 1.0f;
		v->m_unk0x10[0].m_unk0x0c.m_z = 1.0f;
		v->m_unk0x10[1].m_unk0x0c.m_z = 1.0f;
		v->m_unk0x10[2].m_unk0x0c.m_z = 0.0f;
		v->m_unk0x10[3].m_unk0x0c.m_z = 0.0f;
		v->m_unk0x04 = 2;
	}
	for (i = 0; i < 0x30; i++) {
		m_unk0x1e0[i] = 0;
	}
	m_unk0x1a0 = 0;
}

// FUNCTION: LEGORACERS2 0x48ba20
void cSlizerDisk::FUN_004a2fe0()
{
	m_unk0x1dc->FUN_004a2fe0();
	FUN_0048d3e0();
	FUN_0048ca20();
	if (g_unk0x548c80 != -1) {
		g_unk0x549dfc->FUN_004c0ee0(g_unk0x548c80, 1);
		g_unk0x548c80 = -1;
	}
	if (g_unk0x548c84 != -1) {
		g_unk0x549dfc->FUN_004c0ee0(g_unk0x548c84, 1);
		g_unk0x548c84 = -1;
	}
	cWeapon::FUN_004a2fe0();
	if (m_unk0x1dc) {
		delete m_unk0x1dc;
	}
}

// FUNCTION: LEGORACERS2 0x48baa0
void cSlizerDisk::VTable0x58(int p_a)
{
	cWeapon::VTable0x58(p_a);
	FUN_004b9830((cUnk0x4d7eb0*) m_unk0x08);
	FUN_004b9830((cUnk0x4d7eb0*) m_unk0x1dc->m_unk0x08);
	FUN_0048c910();
	FUN_0048c9f0();
}

// FUNCTION: LEGORACERS2 0x48bf10
void cSlizerDisk::VTable0x60()
{
	sVec3* ownerPos = m_unk0x190->VTable0x54();
	sVec3* pos = FUN_0042f2b0();
	sVec3 d = *pos;
	d -= *ownerPos;
	if (d.FUN_00431ef0(d) < g_unk0x533c9c) {
		sVec3* at = &m_pos;
		g_unk0x55449c->m_unk0x64->FUN_00473f80(at, 1.0f);
		sColour4 colour;
		colour.m_r = 0x40;
		colour.m_g = 0x40;
		colour.m_b = 0xff;
		colour.m_a = 0;
		g_unk0x55449c->m_unk0x64->FUN_00473fb0(at, 1.5f, 3.0f, 0x100, colour, 1.0f);
		m_unk0x2cb4->VTable0x34();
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
	FUN_004b9830((cUnk0x4d7eb0*) m_unk0x08);
	FUN_004b9830((cUnk0x4d7eb0*) m_unk0x1dc->m_unk0x08);
	cWeapon::VTable0x60();
	FUN_0048ca20();
	m_unk0x2cac->VTable0x38();
}

// STUB: LEGORACERS2 0x48c060
int cSlizerDisk::VTable0x18(float p_time)
{
	return 0;
}

// STUB: LEGORACERS2 0x48c340
void cSlizerDisk::VTable0x30()
{
}

// STUB: LEGORACERS2 0x48c540
int cSlizerDisk::VTable0x24()
{
	return 0;
}

// FUNCTION: LEGORACERS2 0x48c740
int cSlizerDisk::VTable0x20()
{
	if (m_unk0x184 == 4) {
		sVec3 diff = m_unk0x1c0;
		diff -= m_unk0xc0;
		float k = g_unk0x5790d4 * g_unk0x52f3e4;
		diff *= k;
		m_unk0xc0 += diff;
		m_pos.m_x = g_unk0x5790d4 * m_unk0xc0.m_x + m_pos.m_x;
		m_pos.m_y = g_unk0x5790d4 * m_unk0xc0.m_y + m_pos.m_y;
		m_pos.m_z = g_unk0x5790d4 * m_unk0xc0.m_z + m_pos.m_z;
		m_unk0xa8 = m_unk0xc0;
		sVec3 next;
		next.m_x = g_unk0x5790d4 * m_unk0xc0.m_x + m_pos.m_x;
		next.m_y = g_unk0x5790d4 * m_unk0xc0.m_y + m_pos.m_y;
		next.m_z = g_unk0x5790d4 * m_unk0xc0.m_z + m_pos.m_z;
		m_unk0x1dc->FUN_0048d8d0(&next, &m_unk0x1b0, &m_unk0xc0);
		return 1;
	}
	return 0;
}

// FUNCTION: LEGORACERS2 0x48bee0
float cSlizerDisk::FUN_0048bee0()
{
	if (m_unk0x190->FUN_0044a4f0(1)->m_unk0x01 & 0x40) {
		return -g_pi;
	}
	return g_unk0x52f2f0;
}

// FUNCTION: LEGORACERS2 0x48c880
void cSlizerDiskBody::FUN_0048c880(sContact* p_contact, int p_unused)
{
#define DISK ((cSlizerDisk*) ((char*) this - 0x58))
	if (m_unk0x12c == 4) {
		cObject* other = p_contact->m_unk0x28->m_unk0x04;
		if (other == DISK) {
			other = p_contact->m_unk0x2c->m_unk0x04;
		}
		other->VTable0x3c((int) &g_unk0x577048, (int) DISK);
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
void cSlizerDisk::FUN_0048c9f0()
{
	for (int i = 0; i < 0x40; i++) {
		m_unk0x2a4[i].m_unk0x34 = 0;
	}
	m_unk0x2ca4 = 0;
}

// FUNCTION: LEGORACERS2 0x48ca20
void cSlizerDisk::FUN_0048ca20()
{
	for (int i = 0; i < 0x30; i++) {
		g_unk0x67a318.FUN_004bd590(m_unk0x1e0[i]);
		m_unk0x1e0[i] = 0;
	}
}

// FUNCTION: LEGORACERS2 0x48d3e0
void cSlizerDisk::FUN_0048d3e0()
{
	FUN_004af2f0(1)->VTable0x40(this);
}

// FUNCTION: LEGORACERS2 0x48d310
void cSlizerDisk::FUN_0048d310()
{
	cUnk0x4af2f0* sm = FUN_004af2f0(1);
	sm->VTable0x34((sSoundDesc*) &g_unk0x576228, this, 0);
	sm->VTable0x34((sSoundDesc*) &g_unk0x576370, this, 0);
	sm->VTable0x34((sSoundDesc*) &g_unk0x5760f8, this, 0);
	sm->VTable0x34((sSoundDesc*) &g_unk0x576580, this, 0);
	m_unk0x2cac = sm->VTable0x44(this, &sName24("SL_FLY"));
	m_unk0x2cb0 = sm->VTable0x44(this, &sName24("SL_BOUNCE"));
	m_unk0x2ca8 = sm->VTable0x44(this, &sName24("SL_FIRE"));
	m_unk0x2cb4 = sm->VTable0x44(this, &sName24("SL_EXPLODE"));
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
void cSlizerDisk::FUN_0048c910()
{
	sSlizerTex tex(g_unk0x548c80, sVec2(0.0f, 1.0f), sVec2(1.0f, 0.0f));
	sUnk0x67a318Node** slot = m_unk0x1e0;
	for (int i = 0x30; i != 0; i--) {
		sUnk0x67a318Node* node = g_unk0x67a318.FUN_004bd4f0();
		if (node) {
			node->m_unk0x48 = 2;
			node->m_unk0x0c = g_unk0x576220;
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
void cDiskSensor::FUN_0048d830()
{
	m_unk0x184 = sVec3C(0.0f, 0.0f, 0.0f);
	m_unk0x190 = 3.4028235e38f;
	m_unk0x180 = 0;
}

// FUNCTION: LEGORACERS2 0x48d880
int cDiskSensor::FUN_0048d880(sContact* p_out)
{
	if (m_unk0x180) {
		p_out->m_unk0x0c = m_unk0x184;
		p_out->m_unk0x24 = m_unk0x190;
		return 1;
	}
	return 0;
}

// Description of the sensor object ("disk sensor.md2"); its initialiser is 0x48d410 (378 bytes), not
// reproduced yet.
// GLOBAL: LEGORACERS2 0x576000
sGeneralMobileDesc g_unk0x576000;

// FUNCTION: LEGORACERS2 0x48d590
cDiskSensor::cDiskSensor() : cGeneralMobile(11, &g_unk0x576000)
{
}

// FUNCTION: LEGORACERS2 0x48d5e0 (the scalar deleting destructor 0x48d5c0 is generated)
cDiskSensor::~cDiskSensor()
{
}

// FUNCTION: LEGORACERS2 0x48d600
void cDiskSensor::FUN_004a2f10()
{
	cGeneralMobile::FUN_004a2f10();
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
	FUN_004b9830((cUnk0x4d7eb0*) m_unk0x08);
	sVec3C up(0.0f, -1.0f, 0.0f);
	sVec3C zero(0.0f, 0.0f, 0.0f);
	((cUnk0x4d7eb0*) m_unk0x08)->FUN_004d8460(&zero, &up, g_unk0x533bd0);
	m_flags = (m_flags & 0xffe03fff) | 0x2000;
}

inline void FUN_inline_Perp(sVec3* p_out, const sVec3* p_v, float p_zero)
{
	p_out->m_z = p_v->m_x - p_zero;
	p_out->m_x = p_zero - p_v->m_z;
	p_out->m_y = 0.0f;
}

// FUNCTION: LEGORACERS2 0x48d8d0
void cDiskSensor::FUN_0048d8d0(const sVec3* p_pos, const sVec3* p_dir, const sVec3* p_vel)
{
	sVec3C up(0.0f, 1.0f, 0.0f);
	sVec3 w;
	FUN_inline_Perp(&w, p_vel, g_unk0x52f2f0);
	w.FUN_004a4c80();
	m_unk0x194 = *p_dir;
	float d = (w.m_z * p_dir->m_z) + (w.m_y * p_dir->m_y) + (w.m_x * p_dir->m_x);
	sVec3 s = w;
	s *= d;
	m_unk0x194 -= s;
	m_unk0x194.FUN_004a4c80();
	m_pos = *p_pos;
	sVec3 t = m_unk0x194;
	t *= 2.0f;
	m_pos += t;
	m_rot.FUN_004a5b90(up, m_unk0x194);
	FUN_0048d830();
}

inline void FUN_inline_Conjugate(sQuat* p_out, const sQuat* p_in, float p_x, float p_y, float p_z)
{
	*p_out = *p_in;
	p_out->m_x = p_x;
	p_out->m_y = p_y;
	p_out->m_z = p_z;
}

inline float FUN_inline_Fabs(float p_x)
{
	unsigned int bits = *(unsigned int*) &p_x & 0x7fffffff;
	return *(float*) &bits;
}

// FUNCTION: LEGORACERS2 0x48d6c0
int cDiskSensorBody::FUN_0048d6c0(sContact* p_contact)
{
	if (p_contact->m_unk0x28->m_unk0x04 == (cObject*) ((char*) this - 0x58)) {
		cObject* other = p_contact->m_unk0x2c->m_unk0x04;
		if (!other->m_unk0x54->VTable0x00(0)) {
			if (((cMobileBody*) ((char*) other + 0x58))->FUN_00403900((int) p_contact) != 1) {
				m_unk0x128++;
				sVec3 v = *(sVec3*) p_contact;
				sQuat q;
				FUN_inline_Conjugate(&q, &m_rot, -m_rot.m_x, -m_rot.m_y, -m_rot.m_z);
				sMatrix33 m;
				m.FUN_004a4d30(&q);
				v.FUN_004a4e00(m);
				float dist = FUN_inline_Fabs(v.m_y);
				if (m_unk0x138 > dist) {
					m_unk0x138 = dist;
					sVec3* n = &m_unk0x12c;
					*n = p_contact->m_unk0x0c;
					if ((m_unk0x13c.m_z * n->m_z) + (m_unk0x13c.m_y * n->m_y) + (m_unk0x13c.m_x * n->m_x) < g_unk0x52f2f0) {
						*n *= g_unk0x52f2d4;
					}
				}
			}
		}
	}
	return 1;
}
