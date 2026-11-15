#include "tornado.h"

#include "flare.h"
#include "terrain.h"
#include "collision.h"
#include "stubs.h"

#include <math.h>

// Unit 0x486aa0 - 0x4888a0: the tornado weapon. 0x486aa0 is the maths.h 2 pi initialiser (its jmp
// thunk is the last function of the previous unit). 0x486ab0 - 0x486b00 are the gamestatics.h
// initialisers (a name and two divisions), 0x486b30/0x486b40 and 0x486b60/0x486b70 are this unit's
// own initialisers below. 0x4875d0 - 0x487680 and 0x488860 - 0x488880 are the atexit destructors
// of the static sound descriptions / point tables of the functions below; 0x488890 is the
// compiler's this-adjusting thunk for slot 12 of the cMobileBody vtable (to 0x487e20).

// Raw access to fields of other objects (offsets from the decompilation).
template <class T>
static inline T& TorField(void* p_obj, int p_off)
{
	return *(T*) ((char*) p_obj + p_off);
}

// GLOBAL: LEGORACERS2 0x533824
const float g_unk0x533824 = 2.237f;
// GLOBAL: LEGORACERS2 0x533828
const float g_unk0x533828 = 3.6f;

#include "gamestatics.h"

// GLOBAL: LEGORACERS2 0x533830
const float g_unk0x533830 = 30.0f;
// GLOBAL: LEGORACERS2 0x533834
const float g_unk0x533834 = 2.0f;
// GLOBAL: LEGORACERS2 0x533838
extern const float g_unk0x533838 = 6.0f; // (also read by carai.cpp)
// GLOBAL: LEGORACERS2 0x53383c
const float g_unk0x53383c = 3.0f;
// GLOBAL: LEGORACERS2 0x533840
const float g_unk0x533840 = 1.3f;
// GLOBAL: LEGORACERS2 0x533844
const float g_unk0x533844 = 0.4f;

extern float g_unk0x5790cc;

// GLOBAL: LEGORACERS2 0x5753f8
float g_unk0x5753f8 = 1.0f / g_unk0x533830;

// GLOBAL: LEGORACERS2 0x575260
float g_unk0x575260 = (g_pi + g_pi) * 0.0625f;

// The collision query's result buffer: the first entry is the capacity, the results replace it.
// GLOBAL: LEGORACERS2 0x575698
int g_unk0x575698[0x80];

// The force structure of kart slot 0x80: a kind, a magnitude and a direction.
struct sTorForce {
	int m_kind;    // 0x00
	float m_mag;   // 0x04
	float m_x;     // 0x08
	float m_y;     // 0x0c
	float m_z;     // 0x10
};

// Point tables of the funnel (their destructors are the empty functions 0x488860 - 0x488880).
struct sTorCentres {
	~sTorCentres() {}
	sVec3 m_p[8];
};
struct sTorRings {
	~sTorRings() {}
	sVec3 m_p[8][16];
};
struct sTorWhisps {
	~sTorWhisps() {}
	sVec3 m_p[7][14];
};

// FUNCTION: LEGORACERS2 0x486b90
cTornado::cTornado(sGeneralMobileDesc* p_desc) : cWeapon(p_desc)
{
	m_unk0x180 = 1;
}

// FUNCTION: LEGORACERS2 0x486c30
int cTornado::VTable0x50()
{
	return sizeof(cTornado);
}

// FUNCTION: LEGORACERS2 0x486c40
float cTornado::VTable0x54()
{
	float total = g_unk0x53383c;
	total += g_unk0x533838;
	total += g_unk0x533834;
	return total;
}

// FUNCTION: LEGORACERS2 0x486c60
void cTornado::FUN_004a2f10()
{
	int i;
	if (!(m_flags & 0x800000)) {
		char funnel[] = "game data\\common\\effects\\common\\textures\\tornado\\test01.tga";
		for (i = 1; i <= 16; i++) {
			funnel[53] = (char) (i / 10) + '0';
			funnel[54] = (char) (i % 10) + '0';
			m_unk0x32dc[i - 1] = g_renderer->FUN_004c0b70(funnel, 0, -1, 1, 1);
		}
		char whisp[] = "game data\\common\\effects\\common\\textures\\tornado\\whisp01.tga";
		for (i = 1; i <= 6; i++) {
			whisp[54] = (char) (i / 10) + '0';
			whisp[55] = (char) (i % 10) + '0';
			m_unk0x457c[i - 1] = g_renderer->FUN_004c0b70(whisp, 0, -1, 1, 1);
		}
		cUnk0x4af2f0* sm = FUN_004af2f0(1);
		static sName24 growName("Grow");
		static sName24 loopName("Loop");
		static sName24 fadeName("Fade");
		static sName24 dropName("Drop");
		static sFileName growFile("Game Data\\sounds\\weapons\\ncharge.vag");
		static sFileName loopFile("Game Data\\sounds\\common\\looped\\cavewind.vag");
		static sFileName fadeFile("Game Data\\sounds\\weapons\\ndissap.vag");
		static sFileName dropFile("Game Data\\sounds\\weapons\\ndrop.vag");
		static sWeaponSoundDesc growDesc(m_name, growName, growFile);
		static sWeaponSoundDesc loopDesc(m_name, loopName, loopFile);
		static sWeaponSoundDesc fadeDesc(m_name, fadeName, fadeFile);
		static sWeaponSoundDesc dropDesc(m_name, dropName, dropFile);
		sm->VTable0x34((sSoundDesc*) &growDesc, this, 0);
		sm->VTable0x34((sSoundDesc*) &loopDesc, this, 0);
		sm->VTable0x34((sSoundDesc*) &fadeDesc, this, 0);
		sm->VTable0x34((sSoundDesc*) &dropDesc, this, 0);
		m_unk0x4598 = sm->VTable0x44(this, &growName);
		m_unk0x459c = sm->VTable0x44(this, &loopName);
		m_unk0x45a0 = sm->VTable0x44(this, &fadeName);
		m_unk0x45a4 = sm->VTable0x44(this, &dropName);
		m_unk0x4598->VTable0x18(1.0f, 1.0f);
		m_unk0x4598->VTable0x1c(1.0f);
		m_unk0x4598->VTable0x08(0x1c0);
		m_unk0x4598->VTable0x38();
		m_unk0x459c->VTable0x18(1.0f, 1.0f);
		m_unk0x459c->VTable0x1c(1.0f);
		m_unk0x459c->VTable0x08(0x5c0);
		m_unk0x459c->VTable0x38();
		m_unk0x45a0->VTable0x18(1.0f, 1.0f);
		m_unk0x45a0->VTable0x1c(1.0f);
		m_unk0x45a0->VTable0x08(0x1c0);
		m_unk0x45a0->VTable0x38();
		m_unk0x45a4->VTable0x18(1.0f, 1.0f);
		m_unk0x45a4->VTable0x1c(1.0f);
		m_unk0x45a4->VTable0x08(0x1c0);
		m_unk0x45a4->VTable0x38();
	}
	cWeapon::FUN_004a2f10();
	if ((m_flags & 8) != 8) {
		m_flags |= 8;
	}
	if ((m_flags & 4) != 4) {
		m_flags |= 4;
	}
	if ((m_flags & 2) != 2) {
		m_flags |= 2;
	}
	int j;
	unsigned char zero = (unsigned char) FUN_inline_FloatToInt(0.0f);
	unsigned char zeroBytes[4];
	zeroBytes[3] = zero;
	zeroBytes[0] = zero;
	zeroBytes[1] = zero;
	zeroBytes[2] = zero;
	unsigned int clear = *(unsigned int*) zeroBytes;
	for (i = 0; i < 7; i++) {
		for (j = 0; j < 16; j++) {
			sTornadoQuad* q = &m_unk0x1dc[i * 16 + j];
			q->m_texture = m_unk0x32dc[0];
			q->m_v[0].m_u = 0.0f;
			q->m_v[0].m_v = 0.0f;
			q->m_v[1].m_u = 1.0f;
			q->m_v[1].m_v = 0.0f;
			q->m_v[2].m_u = 0.0f;
			q->m_v[2].m_v = 1.0f;
			q->m_v[3].m_u = 1.0f;
			q->m_v[3].m_v = 1.0f;
			q->m_unk0x04 = 2;
			q->m_v[0].m_col = 0xffff9030;
			q->m_v[1].m_col = 0xffff9030;
			q->m_v[2].m_col = 0xffff9030;
			q->m_v[3].m_col = 0xffff9030;
		}
	}
	for (i = 0; i < 16; i++) {
		sTornadoQuad* q = &m_unk0x1dc[96 + i];
		q->m_v[2].m_col = clear;
		q->m_v[3].m_col = clear;
	}
	for (i = 0; i < 7; i++) {
		for (j = 0; j < 6; j++) {
			sTornadoQuad* q = &m_unk0x331c[i * 6 + j];
			q->m_texture = m_unk0x457c[j];
			q->m_v[0].m_u = 0.0f;
			q->m_v[0].m_v = 0.0f;
			q->m_v[1].m_u = 1.0f;
			q->m_v[1].m_v = 0.0f;
			q->m_v[2].m_u = 0.0f;
			q->m_v[2].m_v = 1.0f;
			q->m_v[3].m_u = 1.0f;
			q->m_v[3].m_v = 1.0f;
			q->m_unk0x04 = 2;
			q->m_v[0].m_col = 0xff7070ff;
			q->m_v[1].m_col = 0xff7070ff;
			q->m_v[2].m_col = 0xff7070ff;
			q->m_v[3].m_col = 0xff7070ff;
			if (j == 0) {
				q->m_v[0].m_col = clear;
				q->m_v[2].m_col = clear;
			}
			else if (j == 5) {
				q->m_v[1].m_col = clear;
				q->m_v[3].m_col = clear;
			}
		}
	}
	m_flags = (m_flags & 0xffe09fff) | 0x8000;
}

// FUNCTION: LEGORACERS2 0x487690
void cTornado::FUN_004a2fe0()
{
	cWeapon::FUN_004a2fe0();
	cUnk0x4af2f0* sm = FUN_004af2f0(1);
	sm->VTable0x3c(m_unk0x4598);
	sm->VTable0x3c(m_unk0x459c);
	sm->VTable0x3c(m_unk0x45a0);
	sm->VTable0x3c(m_unk0x45a4);
	for (int i = 5; i >= 0; i--) {
		g_renderer->FUN_004c0ee0(m_unk0x457c[i], 1);
	}
	for (int j = 15; j >= 0; j--) {
		g_renderer->FUN_004c0ee0(m_unk0x32dc[j], 1);
	}
}

// FUNCTION: LEGORACERS2 0x487730
void cTornado::VTable0x5c()
{
	m_unk0x184 = 5;
	if (m_flags & 8) {
		m_flags &= ~8;
		if (!(m_flags & 8)) {
			m_flags |= 0x2000000;
		}
	}
	if (m_flags & 2) {
		m_flags &= ~2;
	}
	m_unk0x188 = 1;
	m_unk0x194 = 0.0f;
	m_unk0x198 = *((cTorKart*) m_unk0x190)->VTable0x54();
	m_unk0x1a4 = 0.0f;
	m_unk0x1b4 = 0.0f;
	m_unk0x1b8 = 0.0f;
	m_unk0x198.m_y = m_unk0x198.m_y + 2.0f;
	m_unk0x1bc = 0.0f;
	m_unk0x1ac = 0.0f;
	m_unk0x1b0 = 0;
	m_unk0x1a8 = g_unk0x533844 / g_unk0x533834;
	float* w = &m_unk0x1c0[6];
	int n = 7;
	do {
		cRandom* rnd = FUN_004b99b0();
		float scale = g_pi + g_pi;
		if (rnd->m_unk0x48 == 0) {
			scale = 0.0f;
		}
		else {
			float r = rnd->m_float0.FUN_inline_Next();
			scale = (r - 1.0f) * scale;
		}
		*w = scale;
		w--;
		n--;
	} while (n != 0);
	m_unk0x4594 = 1;
	m_unk0x4598->VTable0x34();
	m_unk0x459c->VTable0x34();
}

// FUNCTION: LEGORACERS2 0x487860
void cTornado::VTable0x60()
{
	if ((m_flags & 8) != 8) {
		m_flags |= 8;
		if (!(m_flags & 8)) {
			m_flags |= 0x2000000;
		}
	}
	if ((m_flags & 2) != 2) {
		m_flags |= 2;
	}
	cWeapon::VTable0x60();
	m_unk0x459c->VTable0x38();
}

// FUNCTION: LEGORACERS2 0x4878b0
int cTornado::VTable0x18(float p_time)
{
	int result = cWeapon::VTable0x18(p_time);
	if (m_unk0x184 >= 5) {
		m_unk0x1b8 = p_time + p_time + m_unk0x1b8;
		m_unk0x1b4 = p_time + m_unk0x1b4;
		m_unk0x1bc = p_time * 2.6f + m_unk0x1bc;
		m_unk0x1ac = p_time * 15.0f + m_unk0x1ac;
		if (m_unk0x1ac > 1.0f) {
			m_unk0x1b0++;
			m_unk0x1ac = m_unk0x1ac - 1.0f;
			if (m_unk0x1b0 > 15) {
				m_unk0x1b0 = 0;
			}
		}
		if (m_unk0x4594 & 1) {
			cGeneralMobile* kart = TorField<cGeneralMobile*>(m_unk0x190, 0x1e8);
			sVec3 base = *kart->GetPos();
			sVec3 off;
			off.m_x = 0.0f;
			off.m_y = 0.0f;
			off.m_z = -3.0f;
			sMatrix33 mat;
			mat.FUN_004a4d30(((cTorKart*) m_unk0x190)->VTable0x58());
			off.FUN_004a4e00(mat);
			base.m_x = off.m_x + base.m_x;
			base.m_y = base.m_y + off.m_y;
			base.m_z = base.m_z + off.m_z;
			m_unk0x198 = base;
		}
		float* w = &m_unk0x1c0[6];
		int n = 6;
		do {
			int v = n + 6;
			n--;
			*w = (float) v * p_time * 1.1f + *w;
			w--;
		} while (n >= 0);
		switch (m_unk0x188) {
		case 3:
			m_unk0x194 = p_time + m_unk0x194;
			if (m_unk0x194 > g_unk0x533838) {
				sTorForce force;
				force.m_kind = 1;
				force.m_mag = 15.0f;
				force.m_x = 0.0f;
				force.m_y = 0.0f;
				force.m_z = 0.0f;
				((cTorKart*) m_unk0x190)->VTable0x80(m_unk0x180, 0, (float*) &force);
				m_unk0x188 = 5;
				m_unk0x194 = 0.0f;
				m_unk0x1a8 = m_unk0x1a4 / g_unk0x53383c;
			}
			if (!(m_unk0x190->FUN_0044a4f0(0)->m_unk0x01 & 8)) {
				m_unk0x188 = 4;
				m_unk0x4594 &= ~1;
				m_unk0x45a4->VTable0x34();
			}
			break;
		case 4:
			m_unk0x194 = p_time + m_unk0x194;
			if (m_unk0x1a4 < g_unk0x533840) {
				m_unk0x1a4 = p_time * m_unk0x1a8 + m_unk0x1a4;
				if (m_unk0x1a4 > g_unk0x533840) {
					m_unk0x1a4 = g_unk0x533840;
				}
			}
			if (m_unk0x194 > g_unk0x533838) {
				m_unk0x188 = 5;
				m_unk0x194 = 0.0f;
				m_unk0x1a8 = m_unk0x1a4 / g_unk0x53383c;
			}
			break;
		case 5:
			if (m_unk0x194 == 0.0f) {
				m_unk0x45a0->VTable0x34();
			}
			m_unk0x194 = p_time + m_unk0x194;
			m_unk0x1a4 = m_unk0x1a4 - p_time * m_unk0x1a8;
			if (m_unk0x194 > g_unk0x53383c) {
				VTable0x60();
			}
			break;
		default:
			m_unk0x188 = 2;
		case 2:
			m_unk0x194 = p_time + m_unk0x194;
			m_unk0x1a4 = p_time * m_unk0x1a8 + m_unk0x1a4;
			if (m_unk0x194 > g_unk0x533834) {
				m_unk0x188 = 3;
				m_unk0x194 = 0.0f;
			}
		}
		float ratio = m_unk0x1a4 / g_unk0x533840;
		p_time = (ratio + 1.0f) * 0.5f;
		m_unk0x459c->VTable0x1c(ratio * 1.5f + 0.5f);
		m_unk0x459c->VTable0x18(p_time, p_time);
		float s = m_unk0x1a4 * 0.5f;
		float lo = -s;
		sVec3 pos = m_unk0x198;
		cRandom* rnd = FUN_004b99b0();
		float r;
		if (rnd->m_unk0x48 == 0) {
			r = lo;
		}
		else {
			r = (rnd->m_float0.FUN_inline_Next() - 1.0f) * (s - lo) + lo;
		}
		pos.m_x = r + pos.m_x;
		rnd = FUN_004b99b0();
		float height = m_unk0x1a4 * 1.5f;
		if (rnd->m_unk0x48 == 0) {
			r = 0.0f;
		}
		else {
			r = (rnd->m_float0.FUN_inline_Next() - 1.0f) * height;
		}
		pos.m_y = r + pos.m_y;
		rnd = FUN_004b99b0();
		if (rnd->m_unk0x48 == 0) {
			r = lo;
		}
		else {
			r = (rnd->m_float0.FUN_inline_Next() - 1.0f) * (s - lo) + lo;
		}
		pos.m_z = r + pos.m_z;
		TorField<cTorParticles*>(g_unk0x55449c, 0x58)->FUN_004706d0(&pos, m_unk0x1a4 * 1.5f, 0xffff9030);
		SetPos(&m_unk0x198);
		return 1;
	}
	return result;
}

// FUNCTION: LEGORACERS2 0x487e20
int cTornado::VTable0x24()
{
	if (m_unk0x184 < 5) {
		return FUN_004a6620();
	}
	g_unk0x575698[0] = 0x80;
	float range2 = g_unk0x533830 * g_unk0x533830;
	int i;
	for (i = 0; i < g_unk0x53e3c0->m_count; i++) {
		cTorKart* racer = (cTorKart*) g_unk0x53e3c0->m_players[i];
		if (racer != (cTorKart*) m_unk0x190) {
			cGeneralMobile* kart = TorField<cGeneralMobile*>(racer, 0x1e8);
			sVec3* kp = kart->GetPos();
			sVec3 d;
			d.m_x = kp->m_x - m_unk0x198.m_x;
			d.m_y = kp->m_y - m_unk0x198.m_y;
			d.m_z = kp->m_z - m_unk0x198.m_z;
			float dist2 = ((d.m_x * d.m_x) + (d.m_y * d.m_y)) + (d.m_z * d.m_z);
			if (dist2 <= range2) {
				float& stun = TorField<float>(racer, 0x110);
				stun = stun + 0.05f;
				if (stun > 1.0f) {
					stun = 1.0f;
				}
				float mag = (g_unk0x533830 - (float) sqrt(dist2)) * g_unk0x5753f8;
				float tx = d.m_z;
				d.m_y = 0.0f;
				d.m_z = -d.m_x;
				d.m_x = tx;
				d.FUN_004a4c80();
				sTorForce force;
				force.m_kind = 0;
				force.m_mag = mag * 0.8f;
				force.m_x = d.m_x;
				force.m_y = d.m_y;
				force.m_z = d.m_z;
				racer->VTable0x80(m_unk0x180, 0, (float*) &force);
			}
		}
	}
	int count = g_unk0x679e34->VTable0x08(&m_unk0x198, g_unk0x533830, (int) g_unk0x575698);
	int* entry = g_unk0x575698;
	if (count > 0) {
		do {
			cMobileBody* item = (cMobileBody*) *entry;
			sVec3* ip = item->GetPos();
			sVec3 d;
			d.m_x = ip->m_x;
			d.m_y = ip->m_y;
			d.m_z = ip->m_z;
			d.m_x = d.m_x - m_unk0x198.m_x;
			d.m_y = d.m_y - m_unk0x198.m_y;
			d.m_z = d.m_z - m_unk0x198.m_z;
			if (d.m_x * d.m_x + d.m_y * d.m_y + d.m_z * d.m_z <= range2) {
				cGeneralMobile* other = (cGeneralMobile*) item->m_owner;
				int type = other->VTable0x04();
				if ((type < 0x400 || (type & 0x7f) == 2) && type != -4) {
					other = (cGeneralMobile*) item->m_owner;
					sVec3* op = other->GetPos();
					sVec3 v;
					v.m_x = op->m_x - m_unk0x198.m_x;
					v.m_y = op->m_y - m_unk0x198.m_y;
					v.m_z = op->m_z - m_unk0x198.m_z;
					float len = (float) sqrt(v.FUN_00431ef0(v));
					float f = (g_unk0x533830 - len) * g_unk0x5753f8;
					float t = f + f;
					f = f - 0.3f;
					if (f < 0.0f) {
						f = 0.0f;
					}
					if (t <= 1.0f) {
						if (t < 0.0f) {
							t = 0.0f;
						}
					}
					else if (t > 1.5f) {
						t = 1.0f - (t - 1.0f);
						if (t < 0.0f) {
							t = 0.0f;
						}
					}
					else {
						t = 1.0f;
					}
					float inv = 1.0f / len;
					v.m_y = 0.0f;
					float k = 1.0f / g_unk0x5790d4;
					float ax = (v.m_x * inv) * k;
					float az = (inv * v.m_z) * k;
					float fx = ax * t * -10.0f;
					float fz = t * az * -10.0f;
					float bz = az * f;
					float bx = -ax * f + -ax * f;
					cObject* body = other->m_owner;
					unsigned int& flags = body->m_flags;
					if (((flags >> 3) & 2) | (flags & 2)) {
						if (flags & 2) {
							flags &= ~2;
						}
					}
					float push_x = (fx + bz + bz) * 0.2f;
					float push_z = (fz + bx) * 0.2f;
					float push_y = -(TorField<float>(this, 0x178) * g_unk0x5790cc);
					TorField<float>(other, 0x154) = push_x + TorField<float>(other, 0x154);
					TorField<float>(other, 0x158) = push_y + TorField<float>(other, 0x158);
					TorField<float>(other, 0x15c) = push_z + TorField<float>(other, 0x15c);
				}
			}
			entry++;
			count--;
		} while (count != 0);
	}
	return 0;
}

// FUNCTION: LEGORACERS2 0x4882e0
void cTornado::FUN_004aa790()
{
	if (m_unk0x184 == 5 && m_unk0x188 != 1) {
		sVec3 pos;
		if ((m_unk0x4594 & 1) == 0) {
			pos = *GetPos();
		}
		else {
			cGeneralMobile* kart = TorField<cGeneralMobile*>(m_unk0x190, 0x1e8);
			sVec3 base = TorField<sVec3>(kart->m_unk0x48, 0x9c);
			sVec3 off;
			off.m_x = 0.0f;
			off.m_y = 0.0f;
			off.m_z = -3.0f;
			sMatrix33 mat;
			mat.FUN_004a4d30(((cTorKart*) m_unk0x190)->VTable0x58());
			off.FUN_004a4e00(mat);
			base.m_x = off.m_x + base.m_x;
			base.m_y = base.m_y + off.m_y;
			base.m_z = base.m_z + off.m_z;
			pos = base;
		}
		static sTorCentres centres;
		static sTorRings rings;
		static sTorWhisps whisps;
		float ratio = m_unk0x1a4 / g_unk0x533844;
		if (ratio > 1.0f) {
			ratio = 1.0f;
		}
		int k;
		for (k = 0; k < 8; k++) {
			float kf = (float) k;
			float scale = (float) (k + 1) * ratio * 0.2f;
			float ang = kf * 0.6f + m_unk0x1b4;
			centres.m_p[k].m_x = (float) cos(ang) * scale;
			centres.m_p[k].m_z = (float) sin(ang) * scale;
			centres.m_p[k].m_y = kf * m_unk0x1a4 * 0.8f;
			centres.m_p[k].m_x = pos.m_x + centres.m_p[k].m_x;
			centres.m_p[k].m_y = pos.m_y + centres.m_p[k].m_y;
			centres.m_p[k].m_z = pos.m_z + centres.m_p[k].m_z;
		}
		float size = m_unk0x1a4;
		int j;
		for (k = 0; k < 8; k++) {
			float radius = size * 0.3f;
			size = size * 1.5f;
			float a1 = m_unk0x1b8;
			float a2 = m_unk0x1bc;
			for (j = 0; j < 16; j++) {
				rings.m_p[k][j].m_x = (float) cos(a1) * radius + centres.m_p[k].m_x;
				rings.m_p[k][j].m_y = (float) cos(a2) * radius * 0.1f + centres.m_p[k].m_y;
				rings.m_p[k][j].m_z = (float) sin(a1) * radius + centres.m_p[k].m_z;
				a1 = g_unk0x575260 + a1;
				a2 = a2 + g_unk0x575260;
			}
			if (k != 7) {
				float rad = radius * 1.1f + 0.2f;
				float b1 = m_unk0x1c0[k];
				float b2 = m_unk0x1bc;
				float step = g_pi * 0.0055555557f;
				step = step * 15.0f;
				for (j = 0; j < 7; j++) {
					sVec3* b = &whisps.m_p[k][j * 2];
					b[0].m_x = (float) cos(b1) * rad * 1.1f + centres.m_p[k].m_x;
					b[0].m_y = (float) cos(b2) * rad * 0.1f + centres.m_p[k].m_y;
					b[0].m_z = (float) sin(b1) * rad * 1.1f + centres.m_p[k].m_z;
					b[1] = b[0];
					b[1].m_y = rad * 0.2f + b[1].m_y;
					b1 = step + b1;
					b2 = step + b2;
				}
			}
		}
		for (k = 0; k < 7; k++) {
			for (j = 0; j < 16; j++) {
				sTornadoQuad* q = &m_unk0x1dc[k * 16 + j];
				int next = j + 1;
				if (next >= 16) {
					next = 0;
				}
				q->m_v[0].m_x = rings.m_p[k][j].m_x;
				q->m_v[0].m_y = rings.m_p[k][j].m_y;
				q->m_v[0].m_z = rings.m_p[k][j].m_z;
				q->m_v[2].m_x = rings.m_p[k + 1][j].m_x;
				q->m_v[2].m_y = rings.m_p[k + 1][j].m_y;
				q->m_v[2].m_z = rings.m_p[k + 1][j].m_z;
				q->m_v[1].m_x = rings.m_p[k][next].m_x;
				q->m_v[1].m_y = rings.m_p[k][next].m_y;
				q->m_v[1].m_z = rings.m_p[k][next].m_z;
				q->m_v[3].m_x = rings.m_p[k + 1][next].m_x;
				q->m_v[3].m_y = rings.m_p[k + 1][next].m_y;
				q->m_v[3].m_z = rings.m_p[k + 1][next].m_z;
				unsigned int tex = (m_unk0x1b0 + j) & 0x8000000f;
				if ((int) tex < 0) {
					tex = ((tex - 1) | 0xfffffff0) + 1;
				}
				q->m_texture = m_unk0x32dc[tex];
				FUN_inline_EffectView()->m_unk0x7c->VTable0x00(3, 0, q, 100);
			}
		}
		for (k = 0; k < 7; k++) {
			for (j = 0; j < 6; j++) {
				sTornadoQuad* q = &m_unk0x331c[k * 6 + j];
				sVec3* b = &whisps.m_p[k][j * 2];
				q->m_v[0].m_x = b[0].m_x;
				q->m_v[0].m_y = b[0].m_y;
				q->m_v[0].m_z = b[0].m_z;
				q->m_v[1].m_x = b[2].m_x;
				q->m_v[1].m_y = b[2].m_y;
				q->m_v[1].m_z = b[2].m_z;
				q->m_v[2].m_x = b[1].m_x;
				q->m_v[2].m_y = b[1].m_y;
				q->m_v[2].m_z = b[1].m_z;
				q->m_v[3].m_x = b[3].m_x;
				q->m_v[3].m_y = b[3].m_y;
				q->m_v[3].m_z = b[3].m_z;
				FUN_inline_EffectView()->m_unk0x7c->VTable0x00(3, 0, q, 100);
			}
		}
	}
}
