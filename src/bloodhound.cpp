#include "bloodhound.h"

#include "collisiongrid.h"
#include "flare.h"
#include "gamestatics.h"
#include "terrain.h"
#include "startlights.h"

#include <math.h>

// This unit's pi in .rdata (maths.h g_pi as emitted here); match-only name so reccmp pairs it (rule D3).
// GLOBAL: LEGORACERS2 0x533554
static const float c_pi = 3.1415927f;

// Unit 0x4815b0 - 0x483540: the bloodhound weapon. The 2 pi initialiser is 0x4815a0/0x4815b0 (maths.h);
// 0x4815c0/0x4815d0 and 0x4815e0 - 0x481630 are the statics of gamestatics.h (a name and two
// divisions); every global initialiser below has its own jmp thunk. 0x4820a0 - 0x4820f0 are the
// atexit destructors of the static sound descriptions in FUN_004a2f10. 0x483510 and 0x483520 are
// the compiler's this-adjusting thunks for slots 11 and 12 of the cMobileBody vtable.

// Raw access to fields of other objects (offsets from the decompilation).
template <class T>
static inline T& BhField(void* p_obj, int p_off)
{
	return *(T*) ((char*) p_obj + p_off);
}

// A position given by three constants (the initialiser at 0x481710 stores them inline).
struct sBhStaticVec {
	sBhStaticVec(float p_x, float p_y, float p_z) : m_x(p_x), m_y(p_y), m_z(p_z) {}
	float m_x;
	float m_y;
	float m_z;
};

// GLOBAL: LEGORACERS2 0x533554
const float g_unk0x533554 = 3.1415927f;
// GLOBAL: LEGORACERS2 0x533564
const float g_unk0x533564 = 0.8f;
// GLOBAL: LEGORACERS2 0x533568
const float g_unk0x533568 = 0.25f;
// GLOBAL: LEGORACERS2 0x53356c
const float g_unk0x53356c = 1.2f;
// GLOBAL: LEGORACERS2 0x533570
const float g_unk0x533570 = 4.5f;
// GLOBAL: LEGORACERS2 0x533574
const float g_unk0x533574 = 1.0f;
// GLOBAL: LEGORACERS2 0x533578
const float g_unk0x533578 = 45.0f;
// GLOBAL: LEGORACERS2 0x53357c
const float g_unk0x53357c = 90.0f;
// GLOBAL: LEGORACERS2 0x533580
const float g_unk0x533580 = 10.0f;
// GLOBAL: LEGORACERS2 0x533584
const float g_unk0x533584 = 15.0f;
// GLOBAL: LEGORACERS2 0x533588
const float g_unk0x533588 = 2500.0f;
// GLOBAL: LEGORACERS2 0x53358c
const float g_unk0x53358c = 2.0f;
// GLOBAL: LEGORACERS2 0x533648
const float g_unk0x533648 = 0.28f;

// GLOBAL: LEGORACERS2 0x5736f0
float g_unk0x5736f0 = g_unk0x533564 * 3.0f - g_unk0x533564;

// GLOBAL: LEGORACERS2 0x573460
float g_unk0x573460 = 1.0f / g_unk0x533568;

// GLOBAL: LEGORACERS2 0x573228
float g_unk0x573228 = -(g_unk0x533570 / g_unk0x53356c);

// GLOBAL: LEGORACERS2 0x573790
float g_unk0x573790 = g_unk0x53356c - 1.0f;

// The exhaust's offset from the missile.
// GLOBAL: LEGORACERS2 0x5736f8
sBhStaticVec g_unk0x5736f8(0.0f, 0.3f, -2.2f);

// GLOBAL: LEGORACERS2 0x5737b4
unsigned int g_unk0x5737b4 = 0xfff88328;

// Description of the weapon object ("Weapon slizer": the name was copied from the slizer disk's).
// GLOBAL: LEGORACERS2 0x573580
sPickupDesc g_unk0x573580 = sPickupDesc(10, "game data\\common\\weapons\\bloodhound\\models\\bloodhound_weapon.md2", 0);

// Cosine and sine of the two turn limits (4 and 8 degrees), set by the constructor.
// GLOBAL: LEGORACERS2 0x5737b8
float g_unk0x5737b8;
// GLOBAL: LEGORACERS2 0x5737bc
float g_unk0x5737bc;
// GLOBAL: LEGORACERS2 0x5737c0
float g_unk0x5737c0;
// GLOBAL: LEGORACERS2 0x5737c4
float g_unk0x5737c4;

// The frame time scale (engine global).
extern float g_unk0x579118;

// FUNCTION: LEGORACERS2 0x481910
cBloodhound::cBloodhound(sGeneralMobileDesc* p_desc) : cWeapon(p_desc)
{
	m_unk0x180 = 3;
	float radian = c_pi * 0.0055555557f;
	double c = cos(radian * 4.0f);
	g_unk0x5737b8 = (float) c;
	g_unk0x5737bc = (float) sqrt(1.0f - c * g_unk0x5737b8);
	c = cos(radian * 8.0f);
	g_unk0x5737c0 = (float) c;
	g_unk0x5737c4 = (float) sqrt(1.0f - c * g_unk0x5737c0);
}

// FUNCTION: LEGORACERS2 0x4819d0
int cBloodhound::VTable0x50()
{
	return sizeof(cBloodhound);
}

// FUNCTION: LEGORACERS2 0x4819e0
float cBloodhound::VTable0x54()
{
	return g_unk0x53356c;
}

// FUNCTION: LEGORACERS2 0x4819f0
void cBloodhound::FUN_004a2f10()
{
	int i;
	int fresh = 0;
	if (!(m_flags & 0x800000)) {
		fresh = 1;
		char texture[] = "game data\\common\\textures\\bh_engburst_01.tga";
		for (i = 0; i < 3; i++) {
			texture[39] = (char) ('1' + i);
			m_unk0x4b8[i] = g_renderer->FUN_004c0b70(texture, 0, -1, 1, 1);
		}
		cUnk0x4af2f0* sm = FUN_004af2f0(1);
		sName24 launchName("Launch");
		sName24 flyName("FlyLoop");
		sName24 explodeName("Explode");
		static sFileName launchFile("Game Data\\sounds\\weapons\\csfire.vag");
		static sFileName flyFile("Game Data\\sounds\\weapons\\loops\\bhfirelp.vag");
		static sFileName explodeFile("Game Data\\sounds\\weapons\\bhhit.vag");
		static sWeaponSoundDesc launchDesc(m_name, launchName, launchFile);
		static sWeaponSoundDesc flyDesc(m_name, flyName, flyFile);
		static sWeaponSoundDesc explodeDesc(m_name, explodeName, explodeFile);
		sm->VTable0x34((sSoundDesc*) &launchDesc, this, 0);
		sm->VTable0x34((sSoundDesc*) &flyDesc, this, 0);
		sm->VTable0x34((sSoundDesc*) &explodeDesc, this, 0);
		m_unk0x4e4 = sm->VTable0x44(this, &launchName);
		m_unk0x4e4->VTable0x18(1.0f, 1.0f);
		m_unk0x4e4->VTable0x1c(1.0f);
		m_unk0x4e4->VTable0x08(0x1c0);
		m_unk0x4e4->VTable0x38();
		m_unk0x4e8 = sm->VTable0x44(this, &flyName);
		m_unk0x4e8->VTable0x18(1.0f, 1.0f);
		m_unk0x4e8->VTable0x1c(1.0f);
		m_unk0x4e8->VTable0x08(0x5c0);
		m_unk0x4e8->VTable0x38();
		m_unk0x4ec = sm->VTable0x44(this, &explodeName);
		m_unk0x4ec->VTable0x18(1.0f, 1.0f);
		m_unk0x4ec->VTable0x1c(1.0f);
		m_unk0x4ec->VTable0x08(0x1c0);
		m_unk0x4ec->VTable0x38();
	}
	cWeapon::FUN_004a2f10();
	if (fresh == 1) {
		m_unk0x48->FUN_004aa260(1, 0, 0);
		char* model = (char*) m_unk0x48->m_unk0x08;
		((cBhShadow*) BhField<void*>(model, 0x28))->FUN_004c75d0(BhField<void*>(model, 0x14), 1.3f, 1.3f);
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
	if ((m_flags & 2) != 2) {
		m_flags |= 2;
	}
	float angle = 0.0f;
	float step = (g_unk0x533554 + g_unk0x533554) * 0.125f;
	for (i = 0; i < 8; i++) {
		float c = (float) cos(angle) * g_unk0x533648;
		m_unk0x1b4[i] = c;
		m_unk0x194[i] = c;
		angle += step;
	}
	unsigned char byte = (unsigned char) FUN_inline_FloatToInt(255.0f);
	unsigned char bytes[4];
	bytes[3] = byte;
	bytes[0] = byte;
	bytes[1] = byte;
	bytes[2] = byte;
	unsigned int colour = *(unsigned int*) bytes;
	for (i = 0; i < 8; i++) {
		sBhQuad* q = &m_unk0x1f8[i];
		q->m_v[0].m_uv = sVec2(0.0f, 1.0f);
		q->m_v[1].m_uv = sVec2(1.0f, 1.0f);
		q->m_v[2].m_uv = sVec2(1.0f, 0.0f);
		q->m_unk0x04 = 2;
		q->m_v[0].m_col = colour;
		q->m_v[1].m_col = colour;
		q->m_v[2].m_col = colour;
	}
}

// FUNCTION: LEGORACERS2 0x482100
void cBloodhound::FUN_004a2fe0()
{
	m_unk0x48->FUN_004aa260(0, 0, 1);
	cWeapon::FUN_004a2fe0();
	cUnk0x4af2f0* sm = FUN_004af2f0(1);
	sm->VTable0x3c(m_unk0x4ec);
	sm->VTable0x3c(m_unk0x4e8);
	sm->VTable0x3c(m_unk0x4e4);
	for (int i = 2; i >= 0; i--) {
		g_renderer->FUN_004c0ee0(m_unk0x4b8[i], 1);
	}
}

// FUNCTION: LEGORACERS2 0x482180
void cBloodhound::VTable0x58(int p_a)
{
	cWeapon::VTable0x58(p_a);
	BhField<int>(this, 0xf4) = BhField<int>(m_unk0x190, 0x60);
	m_unk0x4cc = 0;
	m_unk0x188 = 1;
	FUN_004827c0(1);
	m_unk0x1e8 = -1;
}

// FUNCTION: LEGORACERS2 0x4821d0
void cBloodhound::VTable0x5c()
{
	m_unk0x184 = 4;
	if ((m_flags & 8) != 0) {
		m_flags &= ~8;
		if (!(m_flags & 8)) {
			m_flags |= 0x2000000;
		}
	}
	if ((m_flags & 2) != 0) {
		m_flags &= ~2;
	}
	m_unk0x1d4 = 0;
	m_unk0x1d8 = 0;
	m_unk0x1ec = 0;
	m_unk0x1f0 = 0;
	m_unk0x1f4 = 0;
	cGeneralMobile* kart = BhField<cGeneralMobile*>(m_unk0x190, 0x1e8);
	m_unk0xc0 = kart->m_unk0xc0;
	float* matrix = (float*) kart->GetMatrix();
	m_unk0x1dc.m_x = matrix[1];
	m_unk0x1dc.m_y = matrix[4];
	m_unk0x1dc.m_z = matrix[7];
	m_unk0x4dc = (float) sqrt(m_unk0xc0.m_z * m_unk0xc0.m_z + m_unk0xc0.m_y * m_unk0xc0.m_y + m_unk0xc0.m_x * m_unk0xc0.m_x);
	SetRot(kart->GetRot());
	m_matrix.FUN_004a4d30(&m_rot);
	SetPos(((cWeaponOwner*) m_unk0x190)->VTable0x54());
	{
		sFlareDesc flare;
		flare.m_pos.m_x = g_unk0x5736f8.m_x;
		flare.m_pos.m_y = g_unk0x5736f8.m_y;
		flare.m_pos.m_z = g_unk0x5736f8.m_z;
		flare.m_attach = this;
		cUnk0x477170* list = g_unk0x55449c->m_unk0x84;
		int handle = list->FUN_00477170(&flare);
		m_unk0x1e8 = handle;
		if (handle != -1) {
			list->FUN_004773a0(handle, 0.0f);
		}
	}
	m_unk0x4e4->VTable0x34();
	m_unk0x4e8->VTable0x34();
	m_unk0x4e8->VTable0x18(1.0f, 1.0f);
}

// FUNCTION: LEGORACERS2 0x482380
void cBloodhound::VTable0x60()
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
	m_unk0x4e8->VTable0x38();
	if (m_unk0x1e8 != -1) {
		g_unk0x55449c->m_unk0x84->FUN_00477350(m_unk0x1e8);
		m_unk0x1e8 = -1;
	}
	m_unk0x4cc = 0;
	cWeapon::VTable0x60();
}

// FUNCTION: LEGORACERS2 0x482400
int cBloodhound::VTable0x18(float p_time)
{
	int base = cWeapon::VTable0x18(p_time);
	if (m_unk0x184 < 4) {
		cObject* old = m_unk0x4cc;
		FUN_004827c0(0);
		if (base == 0 && m_unk0x4cc == old) {
			return 0;
		}
		return 1;
	}
	cGeneralMobile* kart;
	switch (m_unk0x188) {
	case 1: {
		kart = BhField<cGeneralMobile*>(m_unk0x190, 0x1e8);
		sVec3 pos = *kart->GetPos();
		sQuat rot = *kart->GetRot();
		pos.m_x = pos.m_x + m_unk0x1dc.m_x;
		pos.m_y = pos.m_y + m_unk0x1dc.m_y;
		pos.m_z = pos.m_z + m_unk0x1dc.m_z;
		SetPos(&pos);
		SetRot(&rot);
		m_matrix.FUN_004a4d30(&m_rot);
		m_unk0x1d8 = g_unk0x533570;
		cBhAIManager* ai = BhField<cBhAIManager*>(g_unk0x554474, 0x68);
		sBhAIEntity* entity = ai->FUN_004b61f0(BhField<cObject*>(m_unk0x190, 0x1e8));
		m_unk0x4c4 = entity->m_unk0x68;
		m_unk0x4c8 = entity->m_unk0x6c;
		m_unk0x188 = 2;
	}
	case 2:
		if (m_unk0x1d4 > g_unk0x573790) {
			m_unk0x1ec = p_time + m_unk0x1ec;
			if (m_unk0x1ec > g_unk0x533574) {
				m_unk0x1ec = g_unk0x533574;
			}
		}
		{
			float level = m_unk0x1ec;
			m_unk0x4e8->VTable0x18(level, level);
		}
		if (m_unk0x1d8 > 0.0f) {
			m_unk0x1d8 = g_unk0x573228 * p_time + m_unk0x1d8;
		} else {
			m_unk0x1d8 = 0;
		}
		kart = BhField<cGeneralMobile*>(m_unk0x190, 0x1e8);
		SetRot(kart->GetRot());
		m_matrix.FUN_004a4d30(&m_rot);
		m_unk0x1d4 = p_time + m_unk0x1d4;
		if (m_unk0x1d4 > g_unk0x53356c) {
			cWeapon::FUN_00481460();
			sVec3 zero;
			zero.m_x = 0;
			zero.m_y = 0;
			zero.m_z = 0;
			m_unk0xc0 = zero;
			m_unk0x1d8 = 0;
			m_unk0x1d4 = 0;
			m_unk0x188 = 3;
		}
		break;
	case 3: {
		int closeEnough = FUN_00482de0();
		if (m_unk0x1d4 > g_unk0x53358c && closeEnough) {
			m_unk0x188 = 4;
		}
		m_unk0x1d4 = p_time + m_unk0x1d4;
		if (m_unk0x1d4 > g_unk0x533578) {
			m_unk0x188 = 5;
		}
		break;
	}
	case 4:
		if (FUN_00483030()) {
			m_unk0x188 = 5;
		}
		m_unk0x1d4 = p_time + m_unk0x1d4;
		if (m_unk0x1d4 > g_unk0x533578) {
			m_unk0x188 = 5;
		}
		break;
	case 5:
		((cBhEffects*) g_unk0x55449c->m_unk0x64)->FUN_004741d0(&m_pos, 1.5f, 3);
		m_unk0x4ec->VTable0x34();
		VTable0x60();
	}
	cRandom* rnd = FUN_004b99b0();
	float r = rnd->m_float1.FUN_inline_Next();
	m_unk0x1f4 = 1;
	m_unk0x1f0 = (((r - 1.0f) * 0.3f) + 0.7f) * m_unk0x1ec;
	return 1;
}

// FUNCTION: LEGORACERS2 0x4827c0
void cBloodhound::FUN_004827c0(int p_direction)
{
	cBhRacer* owner = (cBhRacer*) m_unk0x190;
	if (m_unk0x4cc == 0) {
		p_direction = 1;
	} else if (p_direction == 0 && g_unk0x53e3c0->m_count < 3) {
		return;
	}
	sBhPlayerInfo* info = owner->FUN_0044a520(0);
	if (p_direction == 0 && (info->m_flags & 0x80) == 0) {
		if ((info->m_flags & 0x100) == 0) {
			return;
		}
		p_direction = 1;
	} else {
		p_direction = -1;
	}
	cObject* current;
	if (m_unk0x4cc == 0) {
		current = owner;
	} else {
		current = m_unk0x4cc;
	}
	int index = BhField<int>(BhField<void*>(current, 0x120), 0x3c);
	sGameState* state = g_unk0x53e3c0;
	int remaining = state->m_count;
	int steps = remaining - 1;
	do {
		int count = state->m_count;
		index += p_direction;
		if (index < 1) {
			index = count;
		} else if (count < index) {
			index = 1;
		}
		steps--;
		for (int i = 0; i < count; i++) {
			cBhRacer* racer = (cBhRacer*) state->m_players[i];
			if (BhField<int>(BhField<void*>(racer, 0x120), 0x3c) == index) {
				if (racer != (cBhRacer*) m_unk0x190 && BhField<int>(racer, 0xdc) == 1) {
					if (FUN_inline_BhStealthed(racer) == 0) {
						m_unk0x4cc = racer;
						return;
					}
					state = g_unk0x53e3c0;
				}
				remaining--;
				break;
			}
		}
	} while (remaining >= 0 && steps >= 0);
}

// FUNCTION: LEGORACERS2 0x4828f0
int cBloodhound::VTable0x24()
{
	if (m_unk0x188 < 3) {
		BhField<sVec3>(this, 0x154) = FUN_inline_Vec3(0.0f, 0.0f, 0.0f);
		return 0;
	}
	float k = g_unk0x579118;
	BhField<float>(this, 0x160) = k * BhField<float>(this, 0x10c);
	BhField<float>(this, 0x164) = k * BhField<float>(this, 0x110);
	BhField<float>(this, 0x168) = k * BhField<float>(this, 0x114);
	k = g_unk0x579118;
	BhField<float>(this, 0x154) = k * BhField<float>(this, 0x100);
	BhField<float>(this, 0x158) = k * BhField<float>(this, 0x104);
	BhField<float>(this, 0x15c) = k * BhField<float>(this, 0x108);
	return 0;
}

// FUNCTION: LEGORACERS2 0x4829a0
int cBloodhound::VTable0x20()
{
	if (m_unk0x184 >= 4 && m_unk0x188 == 2) {
		float t = m_unk0x1d8;
		cGeneralMobile* kart = BhField<cGeneralMobile*>(m_unk0x190, 0x1e8);
		m_unk0xc0 = kart->m_unk0xc0;
		m_unk0xc0.m_x = t * m_unk0x1dc.m_x + m_unk0xc0.m_x;
		m_unk0xc0.m_y = t * m_unk0x1dc.m_y + m_unk0xc0.m_y;
		m_unk0xc0.m_z = t * m_unk0x1dc.m_z + m_unk0xc0.m_z;
		BhField<sVec3>(this, 0x154) = FUN_inline_Vec3(0.0f, 0.0f, 0.0f);
		BhField<sVec3>(this, 0x160) = FUN_inline_Vec3(0.0f, 0.0f, 0.0f);
		BhField<sVec3>(this, 0x10c) = FUN_inline_Vec3(0.0f, 0.0f, 0.0f);
		BhField<sVec3>(this, 0x124) = FUN_inline_Vec3(0.0f, 0.0f, 0.0f);
	}
	return cGeneralMobile::VTable0x20();
}

// FUNCTION: LEGORACERS2 0x482b00
void cBloodhound::FUN_004aa790()
{
	if (m_unk0x184 >= 4 && m_unk0x188 > 1) {
		cObject::FUN_004aa790();
		sUnk0x48Placement* placement = (sUnk0x48Placement*) m_unk0x48;
		sVec3 pos = placement->m_pos;
		float scaled = m_unk0x1f0 * 255.0f;
		sQuat rot = placement->m_rot;
		unsigned int colour = g_unk0x5737b4;
		unsigned int alpha = FUN_inline_FloatToInt(scaled);
		if (alpha & 0x80000000) {
			alpha = 0;
		} else if (alpha > 0xff) {
			alpha = 0xff;
		}
		unsigned char* cb = (unsigned char*) &colour;
		cb[1] = (unsigned char) ((cb[1] * alpha) >> 8);
		cb[2] = (unsigned char) ((cb[2] * alpha) >> 8);
		cb[0] = (unsigned char) ((cb[0] * alpha) >> 8);
		cb[3] = (unsigned char) ((cb[3] * alpha) >> 8);
		if (m_unk0x1e8 != -1) {
			g_unk0x55449c->m_unk0x84->FUN_004773a0(m_unk0x1e8, m_unk0x1f0);
		}
		if (m_unk0x1ec > 0.0f) {
			int i;
			sBhQuad* prev = &m_unk0x1f8[7];
			sBhQuad* quad = m_unk0x1f8;
			float* table = &m_unk0x194[2];
			for (i = 0; i < 8; i++, table++, quad++) {
				sVec3 a;
				sVec3 b;
				a.m_x = table[-2];
				a.m_y = g_unk0x5736f8.m_y + table[0];
				a.m_z = g_unk0x5736f8.m_z;
				b.m_x = 0.0f;
				b.m_y = g_unk0x5736f8.m_y;
				b.m_z = g_unk0x5736f8.m_z - m_unk0x1f0 * 3.0f;
				sMatrix33 m1;
				m1.FUN_004a4d30(&rot);
				a.FUN_004a4e00(m1);
				sMatrix33 m2;
				m2.FUN_004a4d30(&rot);
				b.FUN_004a4e00(m2);
				a.m_x = pos.m_x + a.m_x;
				quad->m_v[0].m_col = colour;
				quad->m_v[1].m_col = colour;
				quad->m_v[2].m_col = colour;
				quad->m_v[0].m_x = a.m_x;
				a.m_y = pos.m_y + a.m_y;
				quad->m_v[0].m_y = a.m_y;
				a.m_z = pos.m_z + a.m_z;
				quad->m_v[0].m_z = a.m_z;
				b.m_x = pos.m_x + b.m_x;
				b.m_y = pos.m_y + b.m_y;
				quad->m_v[2].m_x = b.m_x;
				quad->m_v[2].m_y = b.m_y;
				b.m_z = pos.m_z + b.m_z;
				quad->m_v[2].m_z = b.m_z;
				prev->m_v[1].m_x = a.m_x;
				prev->m_v[1].m_y = a.m_y;
				prev->m_v[1].m_z = a.m_z;
				if (m_unk0x1f4 != 0) {
					cRandom* rnd = FUN_004b99b0();
					float r = rnd->m_float1.FUN_inline_Next();
					float scaledR = (r - 1.0f) * 3.0f;
					int pick = FUN_inline_FloatToInt(scaledR);
					if (pick > 2) {
						pick = 0;
					}
					quad->m_texture = m_unk0x4b8[pick];
				}
				prev = quad;
			}
			for (i = 0; i < 8; i++) {
				FUN_inline_EffectView()->m_unk0x7c->VTable0x00(3, 0, &m_unk0x1f8[i], 100);
			}
		}
		m_unk0x1f4 = 0;
	}
}

// FUNCTION: LEGORACERS2 0x482de0
int cBloodhound::FUN_00482de0()
{
	cBhAIManager* ai = BhField<cBhAIManager*>(g_unk0x554474, 0x68);
	cObject* target = 0;
	if (m_unk0x4cc != 0) {
		if ((BhField<unsigned char>(m_unk0x4cc, 0xd8) & 0x80) == 0) {
			target = BhField<cObject*>(m_unk0x4cc, 0x1e8);
		} else {
			m_unk0x4cc = 0;
		}
	}
	sVec3 pos = *GetPos();
	sVec3 dir;
	dir.m_x = BhField<float>(this, 0x8c);
	dir.m_y = BhField<float>(this, 0x98);
	dir.m_z = BhField<float>(this, 0xa4);
	ai->FUN_004b6230(&m_unk0x4c4, &m_unk0x4c8, &pos, &dir, 1, 0, target);
	sBhTrackNode* node = &m_unk0x4c4->m_nodes[m_unk0x4c8];
	sVec3 np = node->m_pos;
	sVec3 a = node->m_dir;
	sVec3 cross;
	cross.m_x = (a.m_z * m_unk0x1dc.m_y) - (a.m_y * m_unk0x1dc.m_z);
	cross.m_y = (a.m_x * m_unk0x1dc.m_z) - (a.m_z * m_unk0x1dc.m_x);
	cross.m_z = (a.m_y * m_unk0x1dc.m_x) - (a.m_x * m_unk0x1dc.m_y);
	cross.FUN_004a4c80();
	m_unk0x1dc.m_z = (cross.m_y * a.m_x) - (a.m_y * cross.m_x);
	m_unk0x1dc.m_x = (cross.m_z * a.m_y) - (cross.m_y * a.m_z);
	m_unk0x1dc.m_y = (a.m_z * cross.m_x) - (cross.m_z * a.m_x);
	m_unk0x1dc.FUN_004a4c80();
	sVec3 aim; // rt6: the original's grouping (race culprit)
	aim.m_x = (a.m_x + a.m_x) + ((m_unk0x1dc.m_x + m_unk0x1dc.m_x) + np.m_x);
	aim.m_y = (a.m_y + a.m_y) + ((m_unk0x1dc.m_y + m_unk0x1dc.m_y) + np.m_y);
	aim.m_z = (a.m_z + a.m_z) + ((m_unk0x1dc.m_z + m_unk0x1dc.m_z) + np.m_z);
	FUN_00483110(&aim, 0);
	if (target != 0) {
		sVec3 tp = *((cGeneralMobile*) target)->GetPos();
		sVec3* mine = GetPos();
		float dx = tp.m_x - mine->m_x;
		float dy = tp.m_y - mine->m_y;
		float dz = tp.m_z - mine->m_z;
		if (((dz * dz) + (dy * dy)) + (dx * dx) < g_unk0x533588) {
			return 1;
		}
	}
	return 0;
}

// FUNCTION: LEGORACERS2 0x483030
int cBloodhound::FUN_00483030()
{
	if (m_unk0x4cc == 0) {
		return 1;
	}
	sVec3* tp = BhField<cGeneralMobile*>(m_unk0x4cc, 0x1e8)->GetPos();
	sVec3 aim = *tp;
	aim.m_y = aim.m_y + 1.5f;
	FUN_00483110(&aim, 1);
	sVec3 d = aim;
	d.m_x = d.m_x - m_pos.m_x;
	d.m_y = d.m_y - m_pos.m_y;
	d.m_z = d.m_z - m_pos.m_z;
	if (d.FUN_inline_LengthSqZyx() < 3.0f) {
		m_unk0x188 = 5;
		m_unk0x4cc->VTable0x3c(&g_hitByBloodhound, this);
	}
	return 0;
}

// FUNCTION: LEGORACERS2 0x483110
void cBloodhound::FUN_00483110(sVec3* p_target, int p_mode)
{
	float* matrix = (float*) GetMatrix();
	sVec3 fwd;
	fwd.m_x = matrix[2];
	fwd.m_y = matrix[5];
	fwd.m_z = matrix[8];
	m_unk0x4d0 = *p_target;
	sVec3 d;
	d.m_x = p_target->m_x;
	d.m_y = p_target->m_y;
	d.m_z = p_target->m_z;
	sVec3* mine = GetPos();
	d.m_x = d.m_x - mine->m_x;
	d.m_y = d.m_y - mine->m_y;
	d.m_z = d.m_z - mine->m_z;
	d.FUN_004a4c80();
	float dot = ((d.m_z * fwd.m_z) + (d.m_y * fwd.m_y)) + (d.m_x * fwd.m_x);
	float cosLimit;
	float sinLimit;
	if (p_mode != 0) {
		cosLimit = g_unk0x5737c0;
		sinLimit = g_unk0x5737c4;
	} else {
		cosLimit = g_unk0x5737b8;
		sinLimit = g_unk0x5737bc;
	}
	if (dot < cosLimit) {
		sVec3 c1;
		c1.m_z = d.m_y * fwd.m_x - d.m_x * fwd.m_y;
		c1.m_x = d.m_z * fwd.m_y - d.m_y * fwd.m_z;
		c1.m_y = fwd.m_z * d.m_x - d.m_z * fwd.m_x;
		c1.FUN_004a4c80();
		sVec3 c2;
		c2.m_x = c1.m_y * fwd.m_z - c1.m_z * fwd.m_y;
		c2.m_y = c1.m_z * fwd.m_x - fwd.m_z * c1.m_x;
		c2.m_z = c1.m_x * fwd.m_y - c1.m_y * fwd.m_x;
		c2.FUN_004a4c80();
		float fy = fwd.m_y * cosLimit;
		float fz = fwd.m_z * cosLimit;
		c2.m_y = c2.m_y * sinLimit;
		c2.m_z = c2.m_z * sinLimit;
		fwd.m_x = c2.m_x * sinLimit + fwd.m_x * cosLimit;
		fwd.m_y = fy + c2.m_y;
		fwd.m_z = fz + c2.m_z;
		d = fwd;
	}
	sVec3 up;
	up.m_x = 0;
	up.m_y = 1.0f;
	up.m_z = 0;
	sVec3 zero;
	zero.m_x = 0;
	zero.m_y = 0;
	zero.m_z = 0;
	sQuat q;
	q.FUN_004a5850(d, zero, up, 0);
	SetRot(&q);
	m_matrix.FUN_004a4d30(&m_rot);
	float lowLimit = 0.7f;
	float highLimit = 0.85f;
	if (p_mode != 0) {
		lowLimit = 0.99f;
		highLimit = 0.99f;
	}
	float step = g_unk0x5790d4 * g_unk0x533584;
	if (dot < lowLimit) {
		m_unk0x4dc = m_unk0x4dc - (step + step);
		if (m_unk0x4dc < g_unk0x533580) {
			m_unk0x4dc = g_unk0x533580;
		}
	} else if (dot > highLimit) {
		m_unk0x4dc = step + m_unk0x4dc;
		if (m_unk0x4dc > g_unk0x53357c) {
			m_unk0x4dc = g_unk0x53357c;
		}
	}
	float speed = m_unk0x4dc;
	m_unk0xc0.m_x = d.m_x * speed;
	m_unk0xc0.m_y = d.m_y * speed;
	m_unk0xc0.m_z = d.m_z * speed;
}

// FUNCTION: LEGORACERS2 0x483460
void cBloodhoundBody::FUN_00483460(sContact* p_contact, int p_unused)
{
#define MISSILE ((cBloodhound*) ((char*) this - 0x58))
	cObject* other = p_contact->m_shapeA->m_owner;
	if (MISSILE == other) {
		other = p_contact->m_shapeB->m_owner;
	}
	if (other == g_unk0x53e3c0->m_unk0x48 || other->m_unk0x54->VTable0x04() == 0 || other->m_unk0x54->VTable0x04() >= 0x400) {
		MISSILE->m_unk0x188 = 5;
		other->VTable0x3c(&g_hitByBloodhound, MISSILE);
	}
#undef MISSILE
}

// FUNCTION: LEGORACERS2 0x4834c0
int cBloodhound::VTable0x64(int* p_out)
{
	if (BhField<int>(m_unk0x190, 0xdc) != 1) {
		return 0;
	}
	if (!(m_unk0x184 > 2)) {
		return 0;
	}
	if (m_unk0x4cc == 0) {
		return 0;
	}
	*p_out = (int) m_unk0x4cc;
	return 1;
}

void cBloodhound::Body0x3c(int p_a, int p_b)
{
	((cBloodhoundBody*) FUN_inline_MobileBody())->FUN_00483460((sContact*) p_a, p_b);
}
