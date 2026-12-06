// This unit's pi (maths.h's g_pi is made an alias of it: one copy in .rdata, rule D3).
// GLOBAL: LEGORACERS2 0x533820
static const float c_pi = 3.1415927f;
#define LR2_UNIT_PI c_pi

#include "speedconv.h"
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
// compiler's this-adjusting thunk for slot 12 of the cMobilePhysics vtable (to 0x487e20).

// Raw access to fields of other objects (offsets from the decompilation).
template <class T>
static inline T& TorField(void* p_obj, int p_off)
{
	return *(T*) ((char*) p_obj + p_off);
}

#include "gamestatics.h"
#include "objflags.h"

// match-only (D35/D36 counter pad, fls1): four class-static declarations advance the unit's $S/$E counter by 4, so the
// guards of InitialiseObject and Render hash into the original's .bss order (staticorder.py solve: one shift +4).
// Missing habit: class statics the original headers declare and ours do not.
struct sTornadoGuardCount {
	static int s_pad0;
	static int s_pad1;
	static int s_pad2;
	static int s_pad3;
};

// GLOBAL: LEGORACERS2 0x533830
const float g_unk0x533830 = 30.0f;
// GLOBAL: LEGORACERS2 0x533834
const float cWeaponNemesis::m_GrowTime = 2.0f;
// GLOBAL: LEGORACERS2 0x533838
const float cWeaponNemesis::m_ReleaseTime = 6.0f;
// GLOBAL: LEGORACERS2 0x53383c
const float cWeaponNemesis::m_FadeTime = 3.0f;
// GLOBAL: LEGORACERS2 0x533840
const float g_unk0x533840 = 1.3f;
// GLOBAL: LEGORACERS2 0x533844
const float g_unk0x533844 = 0.4f;

extern float g_unk0x5790cc;

// GLOBAL: LEGORACERS2 0x5753f8
float g_unk0x5753f8 = 1.0f / g_unk0x533830;

// GLOBAL: LEGORACERS2 0x575260
float g_unk0x575260 = (c_pi + c_pi) * 0.0625f;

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
// match-only (D10/D32 naming, fls1): the wrapper type names are chosen so Render's three statics hash into the
// original's .bss order among InitialiseObject's statics (CirclePoints first, WhorlPoints after SFXFile2,
// WhorlCentreLevels between SFXDrop and SFXLoop). The original's element type is PS2 `Vector`; no Vector key fits.
struct sWhorlCentreLevels {
	~sWhorlCentreLevels() {}
	Vector m_p[8];
};
struct sWhorlPoints {
	~sWhorlPoints() {}
	Vector m_p[8][16];
};
struct sWhorlCircles {
	~sWhorlCircles() {}
	Vector m_p[7][14];
};

// FUNCTION: LEGORACERS2 0x486b90
cWeaponNemesis::cWeaponNemesis(sGeneralMobileDesc* p_desc) : cWeapon(p_desc)
{
	m_unk0x180 = 1;
}

// Unit texture coordinates of a quad (the name is unknown).
static inline void FUN_inline_QuadUV(sTornadoQuad* p_q)
{
	p_q->m_v[0].m_u = 0.0f;
	p_q->m_v[1].m_u = 1.0f;
	p_q->m_v[2].m_u = 0.0f;
	p_q->m_v[3].m_u = 1.0f;
	p_q->m_v[0].m_v = 0.0f;
	p_q->m_v[1].m_v = 0.0f;
	p_q->m_v[2].m_v = 1.0f;
	p_q->m_v[3].m_v = 1.0f;
}

// FUNCTION: LEGORACERS2 0x486c60
void cWeaponNemesis::InitialiseObject()
{
	int i;
	if (!(m_flags & 0x800000)) {
		char funnel[] = "game data\\common\\effects\\common\\textures\\tornado\\test01.tga";
		for (i = 0; i < 16; i++) {
			funnel[53] = (char) ((i + 1) / 10) + '0';
			funnel[54] = (char) ((i + 1) % 10) + '0';
			m_unk0x32dc[i] = g_renderer->LoadTexture(funnel, 0, -1, 1, 1);
		}
		char whisp[] = "game data\\common\\effects\\common\\textures\\tornado\\whisp01.tga";
		for (i = 0; i < 6; i++) {
			whisp[54] = (char) ((i + 1) / 10) + '0';
			whisp[55] = (char) ((i + 1) % 10) + '0';
			m_unk0x457c[i] = g_renderer->LoadTexture(whisp, 0, -1, 1, 1);
		}
		cUnk0x4af2f0* sm = FUN_004af2f0(1);
		static String24 SFXName1("Grow");
		static String24 SFXName2("Loop");
		static String24 SFXName3("Fade");
		static String24 SFXName4("Drop");
		static sFileName SFXFile1("Game Data\\sounds\\weapons\\ncharge.vag");
		static sFileName SFXFile2("Game Data\\sounds\\common\\looped\\cavewind.vag");
		static sFileName SFXFile3("Game Data\\sounds\\weapons\\ndissap.vag");
		static sFileName SFXFile4("Game Data\\sounds\\weapons\\ndrop.vag");
		static sInitSoundEffect SFXGrow(m_name, SFXName1, SFXFile1);
		static sInitSoundEffect SFXLoop(m_name, SFXName2, SFXFile2);
		static sInitSoundEffect SFXFade(m_name, SFXName3, SFXFile3);
		static sInitSoundEffect SFXDrop(m_name, SFXName4, SFXFile4);
		sm->SfxAddSound((sSoundDesc*) &SFXGrow, this, 0);
		sm->SfxAddSound((sSoundDesc*) &SFXLoop, this, 0);
		sm->SfxAddSound((sSoundDesc*) &SFXFade, this, 0);
		sm->SfxAddSound((sSoundDesc*) &SFXDrop, this, 0);
		m_unk0x4598 = sm->VTable0x44(this, &SFXName1);
		m_unk0x459c = sm->VTable0x44(this, &SFXName2);
		m_unk0x45a0 = sm->VTable0x44(this, &SFXName3);
		m_unk0x45a4 = sm->VTable0x44(this, &SFXName4);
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
	cWeapon::InitialiseObject();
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
	// 4-byte colours built byte by byte (orig: byte stores into the local, read back as one dword).
	struct sTorColor {
		unsigned char m_b;
		unsigned char m_g;
		unsigned char m_r;
		unsigned char m_a;
	};
	sTorColor funnelCol;
	funnelCol.m_b = 0x30;
	funnelCol.m_g = 0x90;
	funnelCol.m_r = 0xff;
	funnelCol.m_a = 0xff;
	unsigned char zero = (unsigned char) FUN_inline_FloatToInt(0.0f);
	sTorColor clear;
	clear.m_a = zero;
	clear.m_b = zero;
	clear.m_g = zero;
	clear.m_r = zero;
	int j;
	for (i = 0; i < 7; i++) {
		for (j = 0; j < 16; j++) {
			sTornadoQuad* q = &m_unk0x1dc[i * 16 + j];
			q->m_texture = m_unk0x32dc[0];
			FUN_inline_QuadUV(q);
			q->m_unk0x04 = 2;
			q->m_v[0].m_col = *(unsigned int*) &funnelCol;
			q->m_v[1].m_col = *(unsigned int*) &funnelCol;
			q->m_v[2].m_col = *(unsigned int*) &funnelCol;
			q->m_v[3].m_col = *(unsigned int*) &funnelCol;
		}
	}
	for (i = 0; i < 16; i++) {
		sTornadoQuad* last = &m_unk0x1dc[96 + i];
		last->m_v[2].m_col = *(unsigned int*) &clear;
		last->m_v[3].m_col = *(unsigned int*) &clear;
	}
	sTorColor whispCol;
	whispCol.m_b = 0xff;
	whispCol.m_g = 0x70;
	whispCol.m_r = 0x70;
	whispCol.m_a = 0xff;
	sTornadoQuad* row = m_unk0x331c;
	for (i = 0; i < 7; i++) {
		sTornadoQuad* w = row;
		for (j = 0; j < 6; j++, w++) {
			w->m_texture = m_unk0x457c[j];
			FUN_inline_QuadUV(w);
			w->m_unk0x04 = 2;
			w->m_v[0].m_col = *(unsigned int*) &whispCol;
			w->m_v[1].m_col = *(unsigned int*) &whispCol;
			w->m_v[2].m_col = *(unsigned int*) &whispCol;
			w->m_v[3].m_col = *(unsigned int*) &whispCol;
			if (j == 0) {
				w->m_v[0].m_col = *(unsigned int*) &clear;
				w->m_v[2].m_col = *(unsigned int*) &clear;
			}
			else if (j == 5) {
				w->m_v[1].m_col = *(unsigned int*) &clear;
				w->m_v[3].m_col = *(unsigned int*) &clear;
			}
		}
		row += 6;
	}
	m_flags = (m_flags & 0xffe09fff) | 0x8000;
}

// FUNCTION: LEGORACERS2 0x487690
void cWeaponNemesis::ShutDownObject()
{
	cWeapon::ShutDownObject();
	cUnk0x4af2f0* sm = FUN_004af2f0(1);
	sm->VTable0x3c(m_unk0x4598);
	sm->VTable0x3c(m_unk0x459c);
	sm->VTable0x3c(m_unk0x45a0);
	sm->VTable0x3c(m_unk0x45a4);
	for (int i = 5; i >= 0; i--) {
		g_renderer->UnloadTexture(m_unk0x457c[i], 1);
	}
	for (int j = 15; j >= 0; j--) {
		g_renderer->UnloadTexture(m_unk0x32dc[j], 1);
	}
}

// FUNCTION: LEGORACERS2 0x487730
void cWeaponNemesis::UseWeapon()
{
	m_unk0x184 = 5;
	FUN_inline_ClearFlagNotify(&m_flags, 8);
	FUN_inline_ClearFlag(&m_flags, 2);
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
	m_unk0x1a8 = g_unk0x533844 / m_GrowTime;
	float* w = &m_unk0x1c0[6];
	int n = 7;
	do {
		cRandom* rnd = GetRandomWrapper();
		float scale = c_pi + c_pi;
		if (rnd->m_unk0x48 == 0) {
			scale = 0.0f;
		}
		else {
			cRandomFloat* gen = &rnd->m_float0;
			scale = (gen->FUN_inline_Next() - 1.0f) * scale;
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
void cWeaponNemesis::DeactivateWeapon()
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
	cWeapon::DeactivateWeapon();
	m_unk0x459c->VTable0x38();
}

// A random value in [p_min, p_max) from the generator's float state (p_min while it is off).
inline float FUN_inline_TorRange(cRandom* p_r, float p_min, float p_max)
{
	if (p_r->m_unk0x48 == 0) {
		return p_min;
	}

	return (p_r->m_float0.FUN_inline_Next() - 1.0f) * (p_max - p_min) + p_min;
}

// FUNCTION: LEGORACERS2 0x4878b0
int cWeaponNemesis::UpdateObject(float p_time)
{
	int result = cWeapon::UpdateObject(p_time);
	if (m_unk0x184 >= 5) {
		m_unk0x1b8 = p_time + p_time + m_unk0x1b8;
		m_unk0x1b4 = p_time + m_unk0x1b4;
		m_unk0x1bc = p_time * 2.6f + m_unk0x1bc;
		m_unk0x1ac = p_time * 15.0f + m_unk0x1ac;
		if (m_unk0x1ac > 1.0f) {
			m_unk0x1ac = m_unk0x1ac - 1.0f;
			m_unk0x1b0++;
			if (m_unk0x1b0 > 15) {
				m_unk0x1b0 = 0;
			}
		}
		if (m_unk0x4594 & 1) {
			cGeneralMobile* kart = TorField<cGeneralMobile*>(m_unk0x190, 0x1e8);
			Vector base = *kart->GetPos();
			Vector off;
			off.m_x = 0.0f;
			off.m_y = 0.0f;
			off.m_z = -3.0f;
			Matrix mat;
			mat.FUN_004a4d30(((cTorKart*) m_unk0x190)->VTable0x58());
			off.FUN_004a4e00(mat);
			float ox = off.m_x; // match-only: off.x is loaded first
			base.m_x = ox + base.m_x;
			base.m_y = base.m_y + off.m_y;
			base.m_z = base.m_z + off.m_z;
			m_unk0x198 = base;
		}
		int n = 6;
		float* w = &m_unk0x1c0[6];
		do {
			int v = n + 6;
			n--;
			*w = (float) v * p_time * 1.1f + *w;
			w--;
		} while (n >= 0);
		switch (m_unk0x188) {
		case 3:
			m_unk0x194 = p_time + m_unk0x194;
			if (m_unk0x194 > m_ReleaseTime) {
				sTorForce force;
				force.m_kind = 1;
				force.m_mag = 15.0f;
				*(Vector*) &force.m_x = sVec3C(0.0f, 0.0f, 0.0f);
				((cTorKart*) m_unk0x190)->VTable0x80(m_unk0x180, 0, (float*) &force);
				m_unk0x188 = 5;
				m_unk0x194 = 0.0f;
				m_unk0x1a8 = m_unk0x1a4 / m_FadeTime;
			}
			if (!(m_unk0x190->GetControlData(0)->m_unk0x01 & 8)) {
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
			if (m_unk0x194 > m_ReleaseTime) {
				m_unk0x188 = 5;
				m_unk0x194 = 0.0f;
				m_unk0x1a8 = m_unk0x1a4 / m_FadeTime;
			}
			break;
		case 5:
			if (m_unk0x194 == 0.0f) {
				m_unk0x45a0->VTable0x34();
			}
			m_unk0x194 = p_time + m_unk0x194;
			m_unk0x1a4 = m_unk0x1a4 - p_time * m_unk0x1a8;
			if (m_unk0x194 > m_FadeTime) {
				DeactivateWeapon();
			}
			break;
		default:
			m_unk0x188 = 2;
		case 2:
			m_unk0x194 = p_time + m_unk0x194;
			m_unk0x1a4 = p_time * m_unk0x1a8 + m_unk0x1a4;
			if (m_unk0x194 > m_GrowTime) {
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
		Vector pos = m_unk0x198;
		pos.m_x = FUN_inline_TorRange(GetRandomWrapper(), lo, s) + pos.m_x;
		cRandom* rnd = GetRandomWrapper(); // b330: the call object re-read through a named local
		pos.m_y = FUN_inline_TorRange(rnd, 0.0f, m_unk0x1a4 * 1.5f) + pos.m_y;
		// match-only: -s here, lo above: the original copies lo's slot into the z call's parameter (inventory)
		pos.m_z = FUN_inline_TorRange(GetRandomWrapper(), -s, s) + pos.m_z;
		TorField<cTorParticles*>(g_unk0x55449c, 0x58)->FUN_004706d0(&pos, m_unk0x1a4 * 1.5f, 0xffff9030);
		SetPos(&m_unk0x198);
		return 1;
	}
	return result;
	int cmp2_d0 = 0; // match-only: dead locals shift the RNG imul operand tie (unfixable_audit 2)
	int cmp2_d1 = 1; // match-only
	int cmp2_d2 = 2; // match-only
	int cmp2_d3 = 3; // match-only
}

// FUNCTION: LEGORACERS2 0x487e20
int cWeaponNemesis::VTable0x24()
{
	if (m_unk0x184 < 5) {
		return StandardPreparePhysics();
	}
	float range = g_unk0x533830;
	g_unk0x575698[0] = 0x80;
	float r = range; // match-only: copy of range for the square (ilsolve copy, il3)
	float range2 = r;
	range2 *= r; // match-only: opsplit (ilsolve E11 from the restored form, rsr1)
	int i;
	for (i = 0; i < gpRaceData->m_count; i++) {
		cTorKart* racer = (cTorKart*) gpRaceData->m_players[i];
		if (racer != (cTorKart*) m_unk0x190) {
			cGeneralMobile* kart = TorField<cGeneralMobile*>(racer, 0x1e8);
			Vector d = *kart->GetPos();
			d -= m_unk0x198;
			float dist2 = d.FUN_inline_LengthSq();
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
				d.Normalise();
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
	Vector* centre = &m_unk0x198;
	int count = pCollisionSystem->GetClosestMobiles(centre, g_unk0x533830, (int) g_unk0x575698);
	int* entry = g_unk0x575698;
	if (count > 0) {
		int left = count;
		do {
			cMobilePhysics* item = (cMobilePhysics*) *entry;
			Vector p = *item->GetPos();
			p -= *centre;
			float distSq = p.FUN_inline_LengthSqZyx();
			if (distSq <= range2) {
				cGeneralMobile* other = (cGeneralMobile*) item->m_owner;
				int type = other->VTable0x04();
				if ((type < 0x400 || (type & 0x7f) == 2) && type != -4) {
					other = (cGeneralMobile*) item->m_owner;
					Vector v = *other->GetPos();
					v -= *centre;
					float len = (float) sqrt(v.FUN_00431ef0(v));
					float f = (g_unk0x533830 - len) * g_unk0x5753f8;
					float t = f + f;
					f = f - 0.3f;
					if (f < 0.0f) {
						f = 0.0f;
					}
					if (t > 1.0f) {
						if (t > 1.5f) {
							t = 1.0f - (t - 1.0f);
						}
						else {
							t = 1.0f;
						}
					}
					if (t < 0.0f) {
						t = 0.0f;
					}
					v.m_y = 0.0f;
					v *= 1.0f / len;
					float invDt = 1.0f / g_unk0x5790d4;
					v *= invDt;
					Vector w = v;
					v *= t;
					v *= -10.0f;
					float wz = w.m_z;
					w.m_z = -w.m_x;
					w.m_x = wz;
					w *= f;
					w.m_x = w.m_x + w.m_x;
					w.m_y = w.m_y + w.m_y;
					w.m_z = w.m_z + w.m_z;
					v += w;
					cObject* body = other->m_owner;
					if (((body->m_flags >> 3) & 2) | (body->m_flags & 2)) {
						if (other->m_owner->m_flags & 2) {
							other->m_owner->m_flags &= ~2;
						}
					}
					v.m_x = v.m_x * 0.2f;
					v.m_z = v.m_z * 0.2f;
					float y = TorField<float>(this, 0x178);
					v.m_y = -(y * g_unk0x5790cc);
					TorField<float>(other, 0x154) = v.m_x + TorField<float>(other, 0x154);
					TorField<float>(other, 0x158) = v.m_y + TorField<float>(other, 0x158);
					TorField<float>(other, 0x15c) = v.m_z + TorField<float>(other, 0x15c);
				}
			}
			entry++;
			left--;
		} while (left != 0);
	}
	return 0;
}

// FUNCTION: LEGORACERS2 0x4882e0
void cWeaponNemesis::Render()
{
	if (m_unk0x184 == 5 && m_unk0x188 != 1) {
		Vector pos;
		if (m_unk0x4594 & 1) {
			cGeneralMobile* kart = TorField<cGeneralMobile*>(m_unk0x190, 0x1e8);
			Vector base = TorField<Vector>(kart->m_unk0x48, 0x9c);
			Vector off;
			off.m_x = 0.0f;
			off.m_y = 0.0f;
			off.m_z = -3.0f;
			Matrix mat;
			mat.FUN_004a4d30(((cTorKart*) m_unk0x190)->VTable0x58());
			off.FUN_004a4e00(mat);
			float ox = off.m_x; // match-only: off.x is loaded first (ilsolve name edit)
			base.m_x = ox + base.m_x;
			base.m_y = base.m_y + off.m_y;
			base.m_z = base.m_z + off.m_z;
			pos = base;
		}
		else {
			pos = *GetPos();
		}
		static sWhorlCentreLevels WhorlCentreLevels;
		static sWhorlPoints WhorlPoints;
		static sWhorlCircles CirclePoints;
		float ratio = m_unk0x1a4 / g_unk0x533844;
		if (ratio > 1.0f) {
			ratio = 1.0f;
		}
		int k;
		for (k = 0; k < 8; k++) {
			float kf = (float) k;
			float scale = (float) (k + 1) * ratio * 0.2f;
			float ang = kf * 0.6f + m_unk0x1b4;
			WhorlCentreLevels.m_p[k].m_x = (float) cos(ang) * scale;
			WhorlCentreLevels.m_p[k].m_z = (float) sin(ang) * scale;
			WhorlCentreLevels.m_p[k].m_y = kf * m_unk0x1a4 * 0.8f;
			WhorlCentreLevels.m_p[k] += pos;
		}
		float size = m_unk0x1a4;
		int j;
		for (k = 0; k < 8; k++) {
			Vector* c = &WhorlCentreLevels.m_p[k];
			float radius = size * 0.3f;
			size = size * 1.5f;
			float a1 = m_unk0x1b8;
			float a2 = m_unk0x1bc;
			Vector* w = WhorlPoints.m_p[k];
			for (j = 0; j < 16; j++, w++) {
				w->m_x = (float) cos(a1) * radius + c->m_x;
				w->m_y = (float) cos(a2) * radius * 0.1f + c->m_y;
				w->m_z = (float) sin(a1) * radius + c->m_z;
				a1 = g_unk0x575260 + a1;
				a2 = a2 + g_unk0x575260;
			}
			if (k != 7) {
				float rad = radius * 1.1f + 0.2f;
				float b1 = m_unk0x1c0[k];
				float b2 = m_unk0x1bc;
				float lift = rad * 0.2f;
				float step = c_pi * 0.0055555557f;
				step = step * 15.0f;
				int n = 0;
				for (j = 0; j < 7; j++) {
					Vector& v = CirclePoints.m_p[k][n];
					v.m_x = (float) cos(b1) * rad * 1.1f + c->m_x;
					v.m_y = (float) cos(b2) * rad * 0.1f + c->m_y;
					v.m_z = (float) sin(b1) * rad * 1.1f + c->m_z;
					n++;
					Vector& u = CirclePoints.m_p[k][n];
					u = CirclePoints.m_p[k][n - 1];
					u.m_y = lift + u.m_y;
					n++;
					b1 = step + b1;
					b2 = step + b2;
				}
			}
		}
		// match-only: the vertex positions are copied as Vector structs (3-dword block copies).
		for (k = 0; k < 7; k++) {
			sTornadoQuad* quad = &m_unk0x1dc[k * 16];
			for (j = 0; j < 16; j++, quad++) {
				sTornadoQuad* q = quad;
				int next = j + 1;
				if (next >= 16) {
					next = 0;
				}
				*(Vector*) &q->m_v[0] = WhorlPoints.m_p[k][j];
				*(Vector*) &q->m_v[2] = WhorlPoints.m_p[k + 1][j];
				*(Vector*) &q->m_v[1] = WhorlPoints.m_p[k][next];
				*(Vector*) &q->m_v[3] = WhorlPoints.m_p[k + 1][next];
				q->m_texture = m_unk0x32dc[(m_unk0x1b0 + j) % 16];
				cUnk0x549dfcEffectView* view = FUN_inline_EffectView();
				view->m_unk0x7c->VTable0x00(3, 0, quad, 100);
			}
		}
		for (k = 0; k < 7; k++) {
			sTornadoQuad* quad = &m_unk0x331c[k * 6];
			Vector* b = CirclePoints.m_p[k];
			for (j = 0; j < 6; j++) {
				sTornadoQuad* q = quad;
				*(Vector*) &q->m_v[0] = b[0];
				*(Vector*) &q->m_v[1] = b[2];
				*(Vector*) &q->m_v[2] = b[1];
				*(Vector*) &q->m_v[3] = b[3];
				cUnk0x549dfcEffectView* view = FUN_inline_EffectView();
				view->m_unk0x7c->VTable0x00(3, 0, quad, 100);
				quad++;
				b += 2;
			}
		}
	}
}
