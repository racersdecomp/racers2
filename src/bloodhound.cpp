// This unit's pi (maths.h's g_pi is made an alias of it: one copy in .rdata, rule D3).
// GLOBAL: LEGORACERS2 0x533554
static const float g_unk0x533554 = 3.1415927f;
#define LR2_UNIT_PI g_unk0x533554

#include "speedconv.h"
#include "bloodhound.h"

#include "collisiongrid.h"
#include "flare.h"
#include "gamestatics.h"
#include "racestart.h"
#include "terrain.h"
#include "startlights.h"
#include "weapondesc.h"
#include "objflags.h"

#include <math.h>

// Unit 0x4815b0 - 0x483540: the bloodhound weapon. The 2 pi initialiser is 0x4815a0/0x4815b0 (maths.h);
// 0x4815c0/0x4815d0 and 0x4815e0 - 0x481630 are the statics of gamestatics.h (a name and two
// divisions); every global initialiser below has its own jmp thunk. 0x4820a0 - 0x4820f0 are the
// atexit destructors of the static sound descriptions in InitialiseObject. 0x483510 and 0x483520 are
// the compiler's this-adjusting thunks for slots 11 and 12 of the cMobilePhysics vtable.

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

// A packed colour given by one constant.
struct sBhStaticColour {
	sBhStaticColour(unsigned int p_c) : m_c(p_c) {}
	unsigned int m_c;
};

// GLOBAL: LEGORACERS2 0x53356c
const float cWeaponBloodhound::m_LaunchTime = 1.2f; // PS2 name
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

// GLOBAL: LEGORACERS2 0x573228
float g_unk0x573228 = -(g_unk0x533570 / cWeaponBloodhound::m_LaunchTime);

// GLOBAL: LEGORACERS2 0x573790
float g_unk0x573790 = cWeaponBloodhound::m_LaunchTime - 1.0f;

// The exhaust's offset from the missile.
// GLOBAL: LEGORACERS2 0x5736f8
sBhStaticVec g_unk0x5736f8(0.0f, 0.3f, -2.2f);

// The exhaust's colour: a constructed object (the initialiser at 0x481740 stores it).
// GLOBAL: LEGORACERS2 0x5737b4
sBhStaticColour g_unk0x5737b4 = sBhStaticColour(0xfff88328);

// Description of the weapon object ("Weapon slizer": the name was copied from the slizer disk's).
// GLOBAL: LEGORACERS2 0x573580
sWeaponDescInit g_unk0x573580 = sWeaponDescInit(sMobileDescInit(sObjectDescHeader(10, String24("NoName"), String24(g_unk0x553888)),
	sMobilePlaceInit(sDescPlacement(sDescVec3(0.0f, 0.0f, 0.0f), sDescQuat(sDescVec3(0.0f, 0.0f, 0.0f), 1.0f),
		0.5f, 0.5f, 0.0f), 1.0f, sDescVec3(1.0f, 1.0f, 1.0f)),
	sFileName("game data\\common\\weapons\\bloodhound\\models\\bloodhound_weapon.md2"), 0), "Weapon slizer");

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

// Float cosine: the original multiplies the fresh fcos result in place (matching_rules X19).
static inline float TrigCos(float p_x)
{
	return (float) cos(p_x);
}

// FUNCTION: LEGORACERS2 0x481910
cWeaponBloodhound::cWeaponBloodhound(sGeneralMobileDesc* p_desc) : cWeapon(p_desc)
{
	m_unk0x180 = 3;
	float radian = g_unk0x533554 * 0.0055555557f;
	g_unk0x5737b8 = TrigCos(radian * 4.0f);
	g_unk0x5737bc = (float) sqrt(1.0f - g_unk0x5737b8 * g_unk0x5737b8);
	g_unk0x5737c0 = TrigCos(radian * 8.0f);
	g_unk0x5737c4 = (float) sqrt(1.0f - g_unk0x5737c0 * g_unk0x5737c0);
}

// FUNCTION: LEGORACERS2 0x4819f0
void cWeaponBloodhound::InitialiseObject()
{
	int i;
	int fresh = 0;
	if (!(m_flags & 0x800000)) {
		fresh = 1;
		char texture[] = "game data\\common\\textures\\bh_engburst_01.tga";
		for (i = 0; i < 3; i++) {
			texture[39] = (char) ('1' + i);
			m_unk0x4b8[i] = g_renderer->LoadTexture(texture, 0, -1, 1, 1);
		}
		cUnk0x4af2f0* sm = FUN_004af2f0(1);
		String24 launchName("Launch");
		String24 flyName("FlyLoop");
		String24 explodeName("Explode");
		static sFileName launchFile("Game Data\\sounds\\weapons\\csfire.vag");
		static sFileName flyFile("Game Data\\sounds\\weapons\\loops\\bhfirelp.vag");
		static sFileName explodeFile("Game Data\\sounds\\weapons\\bhhit.vag");
		static sInitSoundEffect launchDesc(m_name, launchName, launchFile);
		static sInitSoundEffect flyDesc(m_name, flyName, flyFile);
		static sInitSoundEffect explodeDesc(m_name, explodeName, explodeFile);
		sm->SfxAddSound((sSoundDesc*) &launchDesc, this, 0);
		sm->SfxAddSound((sSoundDesc*) &flyDesc, this, 0);
		sm->SfxAddSound((sSoundDesc*) &explodeDesc, this, 0);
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
	cWeapon::InitialiseObject();
	if (fresh == 1) {
		m_unk0x48->SetShadowable(1, 0, 0);
		char* model = (char*) m_unk0x48->m_unk0x08;
		((cBhShadow*) BhField<void*>(model, 0x28))->SetDimensions(BhField<void*>(model, 0x14), 1.3f, 1.3f);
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
		float cosA = (float) cos(angle) * g_unk0x533648;
		m_unk0x1b4[i] = cosA;
		m_unk0x194[i] = cosA;
		angle += step;
	}
	unsigned char byte = (unsigned char) FUN_inline_FloatToInt(255.0f);
	unsigned char bytes[4];
	bytes[3] = byte;
	bytes[0] = byte;
	bytes[1] = byte;
	bytes[2] = byte;
	unsigned int colour = *(unsigned int*) bytes;
	sVec2 uv0(0.0f, 1.0f);
	sVec2 uv1(1.0f, 1.0f);
	sVec2 uv2(1.0f, 0.0f);
	for (i = 0; i < 8; i++) {
		sBhQuad* quad = &m_unk0x1f8[i];
		quad->m_v[0].m_uv = uv0;
		quad->m_v[1].m_uv = uv1;
		quad->m_v[2].m_uv = uv2;
		quad->m_unk0x04 = 2;
		quad->m_v[0].m_col = colour;
		quad->m_v[1].m_col = colour;
		quad->m_v[2].m_col = colour;
	}
}

// FUNCTION: LEGORACERS2 0x482100
void cWeaponBloodhound::ShutDownObject()
{
	m_unk0x48->SetShadowable(0, 0, 1);
	cWeapon::ShutDownObject();
	cUnk0x4af2f0* sm = FUN_004af2f0(1);
	sm->VTable0x3c(m_unk0x4ec);
	sm->VTable0x3c(m_unk0x4e8);
	sm->VTable0x3c(m_unk0x4e4);
	for (int i = 2; i >= 0; i--) {
		g_renderer->UnloadTexture(m_unk0x4b8[i], 1);
	}
}

// FUNCTION: LEGORACERS2 0x482180
void cWeaponBloodhound::ActivateWeapon(int p_a)
{
	cWeapon::ActivateWeapon(p_a);
	BhField<int>(this, 0xf4) = BhField<int>(m_unk0x190, 0x60);
	m_unk0x4cc = 0;
	m_unk0x188 = 1;
	CheckForTargettingChange(1);
	m_unk0x1e8 = -1;
}

// match-only DOUBLE-PAREN: likely SQR / MAG2 / MAG macros (paren layers = window entries, sx1)
#define BH_SQR(a) ((a) * (a))
#define BH_LEN2(x, y, z) (BH_SQR(x) + BH_SQR(y) + BH_SQR(z))
#define BH_LEN(x, y, z) ((float) sqrt(BH_LEN2(x, y, z)))

static inline float FUN_inline_BhLen3(float p_x, float p_y, float p_z)
{
	return BH_LEN(p_x, p_y, p_z);
}

static inline float FUN_inline_BhLen(const Vector& p_v)
{
	return FUN_inline_BhLen3(p_v.m_x, p_v.m_y, p_v.m_z);
}

// FUNCTION: LEGORACERS2 0x4821d0
void cWeaponBloodhound::UseWeapon()
{
	((cGameManager*) this)->FUN_00479030(); // the shared empty function (D4)
	m_unk0x184 = 4;
	FUN_inline_ClearFlagNotify(&m_flags, 8);
	FUN_inline_ClearFlag(&m_flags, 2);
	m_unk0x1d4 = 0;
	m_unk0x1d8 = 0;
	m_unk0x1ec = 0;
	m_unk0x1f0 = 0;
	m_unk0x1f4 = 0;
	cGeneralMobile* kart = BhField<cGeneralMobile*>(m_unk0x190, 0x1e8);
	m_unk0xc0 = kart->m_unk0xc0;
	Matrix* matrix = kart->GetMatrix();
	m_unk0x1dc.m_x = matrix->FUN_inline_Get(1);
	m_unk0x1dc.m_y = matrix->FUN_inline_Get(4);
	m_unk0x1dc.m_z = matrix->FUN_inline_Get(7);
	float speed = FUN_inline_BhLen(m_unk0xc0);
	m_unk0x4dc = speed;
	SetRot(kart->GetRot());
	m_matrix.FUN_004a4d30(&m_rot);
	SetPos(((cWeaponOwner*) m_unk0x190)->VTable0x54());
	{
		cEffectFlares* list = g_unk0x55449c->m_unk0x84;
		sFlareDesc flare;
		flare.m_attach = this;
		flare.m_pos = *(Vector*) &g_unk0x5736f8;
		int handle = list->StartFlare(&flare);
		m_unk0x1e8 = handle;
		if (handle != -1) {
			list->SetBrightness(handle, 0.0f);
		}
	}
	m_unk0x4e4->VTable0x34();
	m_unk0x4e8->VTable0x34();
	m_unk0x4e8->VTable0x18(1.0f, 1.0f);
}

// FUNCTION: LEGORACERS2 0x482380
void cWeaponBloodhound::DeactivateWeapon()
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
		g_unk0x55449c->m_unk0x84->StopFlare(m_unk0x1e8);
		m_unk0x1e8 = -1;
	}
	m_unk0x4cc = 0;
	cWeapon::DeactivateWeapon();
}

// FUNCTION: LEGORACERS2 0x482400
int cWeaponBloodhound::UpdateObject(float p_time)
{
	int base = cWeapon::UpdateObject(p_time);
	if (m_unk0x184 < 4) {
		cObject* old = m_unk0x4cc;
		CheckForTargettingChange(0);
		if (base == 0 && m_unk0x4cc == old) {
			return 0;
		}
		return 1;
	}
	switch (m_unk0x188) {
	case 1: {
		Vector pos = *BhField<cGeneralMobile*>(m_unk0x190, 0x1e8)->GetPos();
		Quaternion rot = *BhField<cGeneralMobile*>(m_unk0x190, 0x1e8)->GetRot();
		pos.m_x = pos.m_x + m_unk0x1dc.m_x;
		pos.m_y = pos.m_y + m_unk0x1dc.m_y;
		pos.m_z = pos.m_z + m_unk0x1dc.m_z;
		SetPos(&pos);
		SetRot(&rot);
		m_matrix.FUN_004a4d30(&m_rot);
		m_unk0x1d8 = g_unk0x533570;
		sBhAIEntity* entity = BhField<cBhAIManager*>(g_unk0x554474, 0x68)->GetAIObject(BhField<cObject*>(m_unk0x190, 0x1e8));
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
		if (!(m_unk0x1d8 > 0.0f)) {
			m_unk0x1d8 = 0;
		} else {
			m_unk0x1d8 = g_unk0x573228 * p_time + m_unk0x1d8;
		}
		SetRot(BhField<cGeneralMobile*>(m_unk0x190, 0x1e8)->GetRot());
		m_matrix.FUN_004a4d30(&m_rot);
		m_unk0x1d4 = p_time + m_unk0x1d4;
		if (m_unk0x1d4 > m_LaunchTime) {
			cWeapon::WakeWeaponCollision();
			Vector zero;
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
		int closeEnough = TrackTarget();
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
		if (AttackTarget()) {
			m_unk0x188 = 5;
		}
		m_unk0x1d4 = p_time + m_unk0x1d4;
		if (m_unk0x1d4 > g_unk0x533578) {
			m_unk0x188 = 5;
		}
		break;
	case 5:
		((cBhEffects*) g_unk0x55449c->m_unk0x64)->Initiate(&m_pos, 1.5f, 3);
		m_unk0x4ec->VTable0x34();
		DeactivateWeapon();
	}
	cRandom* rnd = GetRandomWrapper();
	float rand = rnd->m_float1.FUN_inline_Next();
	m_unk0x1f4 = 1;
	m_unk0x1f0 = (((rand - 1.0f) * 0.3f) + 0.7f) * m_unk0x1ec;
	return 1;
}

// FUNCTION: LEGORACERS2 0x4827c0
void cWeaponBloodhound::CheckForTargettingChange(int p_direction)
{
	if (m_unk0x4cc == 0) {
		p_direction = 1;
	} else if (p_direction == 0 && gpRaceData->m_count <= 2) {
		return;
	}
	unsigned int flags = ((cBhRacer*) m_unk0x190)->GetEdgeControlData(0)->m_flags;
	if (p_direction == 0 && (flags & 0x80) == 0) {
		if ((flags & 0x100) == 0) {
			return;
		}
		p_direction = 1;
	} else {
		p_direction = -1;
	}
	int index;
	if (m_unk0x4cc != 0) {
		index = BhField<int>(BhField<void*>(m_unk0x4cc, 0x120), 0x3c);
	} else {
		index = BhField<int>(BhField<void*>(m_unk0x190, 0x120), 0x3c);
	}
	sGameState* state = gpRaceData;
	int remaining = state->m_count;
	int steps = remaining;
	do {
		index += p_direction;
		if (index < 1) {
			index = state->m_count;
		} else if (index > state->m_count) {
			index = 1;
		}
		steps--;
		for (int i = 0; i < state->m_count; i++) {
			cBhRacer* racer = (cBhRacer*) state->m_players[i];
			if (BhField<int>(BhField<void*>(racer, 0x120), 0x3c) == index) {
				if (racer != (cBhRacer*) m_unk0x190 && BhField<int>(racer, 0xdc) == 1) {
					if (FUN_inline_BhStealthed(racer) == 0) {
						m_unk0x4cc = racer;
						return;
					}
					state = gpRaceData;
				}
				remaining--;
				break;
			}
		}
	} while (remaining >= 0 && steps >= 0);
}

// FUNCTION: LEGORACERS2 0x4828f0
int cWeaponBloodhound::VTable0x24()
{
	if (m_unk0x188 < 3) {
		BhField<Vector>(this, 0x154) = FUN_inline_Vec3(0.0f, 0.0f, 0.0f);
		return 0;
	}
	float drag = g_unk0x579118;
	BhField<float>(this, 0x160) = drag * BhField<float>(this, 0x10c);
	BhField<float>(this, 0x164) = drag * BhField<float>(this, 0x110);
	BhField<float>(this, 0x168) = drag * BhField<float>(this, 0x114);
	drag = g_unk0x579118;
	BhField<float>(this, 0x154) = drag * BhField<float>(this, 0x100);
	BhField<float>(this, 0x158) = drag * BhField<float>(this, 0x104);
	BhField<float>(this, 0x15c) = drag * BhField<float>(this, 0x108);
	return 0;
}

// FUNCTION: LEGORACERS2 0x4829a0
int cWeaponBloodhound::VTable0x20()
{
	if (m_unk0x184 >= 4) {
		switch (m_unk0x188) {
		case 2:
			float step = m_unk0x1d8;
			cGeneralMobile* kart = BhField<cGeneralMobile*>(m_unk0x190, 0x1e8);
			Vector* pos = &m_unk0xc0;
			*pos = kart->m_unk0xc0;
			pos->m_x += step * m_unk0x1dc.m_x;
			pos->m_y += step * m_unk0x1dc.m_y;
			pos->m_z += step * m_unk0x1dc.m_z;
			BhField<Vector>(this, 0x154) = FUN_inline_Vec3(0.0f, 0.0f, 0.0f);
			BhField<Vector>(this, 0x160) = FUN_inline_Vec3(0.0f, 0.0f, 0.0f);
			BhField<Vector>(this, 0x10c) = FUN_inline_Vec3(0.0f, 0.0f, 0.0f);
			BhField<Vector>(this, 0x124) = FUN_inline_Vec3(0.0f, 0.0f, 0.0f);
			break;
		}
	}
	return cGeneralMobile::VTable0x20();
}

// FUNCTION: LEGORACERS2 0x482b00
void cWeaponBloodhound::Render()
{
	if (m_unk0x184 >= 4 && m_unk0x188 > 1) {
		cObject::Render();
		sUnk0x48Placement* placement = (sUnk0x48Placement*) m_unk0x48;
		Vector pos = placement->m_pos;
		float fade = m_unk0x1f0;
		float scaled = fade * 255.0f;
		Quaternion rot = placement->m_rot;
		unsigned int colour = g_unk0x5737b4.m_c;
		unsigned int alpha = FUN_inline_FloatToInt(scaled);
		if (alpha & 0x80000000) {
			alpha = 0;
		}
		else if (alpha > 0xff) {
			alpha = 0xff;
		}

		unsigned char* cb = (unsigned char*) &colour;
		cb[2] = (unsigned char) (cb[2] * alpha >> 8);
		cb[1] = (unsigned char) (cb[1] * alpha >> 8);
		cb[0] = (unsigned char) (cb[0] * alpha >> 8);
		cb[3] = (unsigned char) (cb[3] * alpha >> 8);
		if (m_unk0x1e8 != -1) {
			g_unk0x55449c->m_unk0x84->SetBrightness(m_unk0x1e8, m_unk0x1f0);
		}

		if (m_unk0x1ec > 0.0f) {
			int i;
			sBhQuad* quad = m_unk0x1f8;
			sBhQuad* prev = &m_unk0x1f8[7];
			float* table = &m_unk0x194[2];
			for (i = 0; i < 8; i++, table++, quad++) {
				Vector top;
				top.m_y = table[0];
				top.m_x = table[-2];
				top.m_y = g_unk0x5736f8.m_y + top.m_y;
				top.m_z = g_unk0x5736f8.m_z;
				Vector base = top;
				base.m_x = 0.0f;
				base.m_y = g_unk0x5736f8.m_y;
				base.m_z -= m_unk0x1f0 * 3.0f;
				{
					Matrix rotA;
					rotA.FUN_004a4d30(&rot);
					top.FUN_004a4e00(rotA);
				}
				{
					Matrix rotB;
					rotB.FUN_004a4d30(&rot);
					base.FUN_004a4e00(rotB);
				}
				top += pos;
				quad->m_v[0].m_col = colour;
				quad->m_v[1].m_col = colour;
				quad->m_v[2].m_col = colour;
				*(Vector*) &quad->m_v[0].m_x = top;
				base += pos;
				*(Vector*) &quad->m_v[2].m_x = base;
				*(Vector*) &prev->m_v[1].m_x = top;
				if (m_unk0x1f4 != 0) {
					cRandom* rnd = GetRandomWrapper();
					float rand = rnd->m_float1.FUN_inline_Next();
					float scaledR = (rand - 1.0f) * 3.0f;
					int pick = FUN_inline_FloatToInt(scaledR);
					if (pick > 2) {
						pick = 0;
					}

					quad->m_texture = m_unk0x4b8[pick];
				}

				prev = quad;
			}

			for (i = 0; i < 8; i++) {
				cUnk0x549dfcEffectView* view = FUN_inline_EffectView();
				view->m_unk0x7c->VTable0x00(3, 0, &m_unk0x1f8[i], 100);
			}
		}

		m_unk0x1f4 = 0;
	}
}

// p_v += p_d + p_d, with the original's grouping ((d + d) + v).
static inline void BhAddTwice(Vector& p_v, const Vector& p_d)
{
	p_v.m_x = (p_d.m_x + p_d.m_x) + p_v.m_x;
	p_v.m_y = (p_d.m_y + p_d.m_y) + p_v.m_y;
	p_v.m_z = (p_d.m_z + p_d.m_z) + p_v.m_z;
}

// FUNCTION: LEGORACERS2 0x482de0
int cWeaponBloodhound::TrackTarget()
{
	cBhAIManager* ai = BhField<cBhAIManager*>(g_unk0x554474, 0x68);
	cObject* target = 0;
	if (m_unk0x4cc != 0) {
		if (BhField<unsigned char>(m_unk0x4cc, 0xd8) & 0x80) {
			m_unk0x4cc = 0;
		}
		else {
			target = BhField<cObject*>(m_unk0x4cc, 0x1e8);
		}
	}

	Vector dir;
	dir.FUN_inline_Set(BhField<float>(this, 0x8c), BhField<float>(this, 0x98), BhField<float>(this, 0xa4));
	Vector pos = *GetPos();
	ai->FindNextPoint(&m_unk0x4c4, &m_unk0x4c8, &pos, &dir, 1, 0, target);
	sBhTrackNode* node = &m_unk0x4c4->m_nodes[m_unk0x4c8];
	Vector aim = node->m_pos;
	dir = node->m_dir;
	Vector cross;
	cross.FUN_inline_Cross(m_unk0x1dc, dir);
	cross.Normalise();
	m_unk0x1dc.FUN_inline_Cross(dir, cross);
	m_unk0x1dc.Normalise();
	// rt6: the original's grouping (race culprit)
	BhAddTwice(aim, m_unk0x1dc);
	BhAddTwice(aim, dir);
	FlyTowardsPoint(&aim, 0);
	if (target != 0) {
		Vector d = *((cGeneralMobile*) target)->GetPos();
		d -= *GetPos();
		float distSq = d.FUN_inline_LengthSqZyx();
		if (distSq < g_unk0x533588) {
			return 1;
		}
	}

	return 0;
}

// FUNCTION: LEGORACERS2 0x483030
int cWeaponBloodhound::AttackTarget()
{
	if (m_unk0x4cc == 0) {
		return 1;
	}
	Vector aim = *BhField<cGeneralMobile*>(m_unk0x4cc, 0x1e8)->GetPos();
	aim.m_y = aim.m_y + 1.5f;
	FlyTowardsPoint(&aim, 1);
	Vector toAim = aim;
	toAim -= m_pos;
	float distSq = toAim.FUN_inline_LengthSqZyx();
	if (distSq < 3.0f) {
		m_unk0x188 = 5;
		m_unk0x4cc->ProcessMessage(&LRMSG_HitByBloodhound, this);
	}
	return 0;
}

// FUNCTION: LEGORACERS2 0x483110
void cWeaponBloodhound::FlyTowardsPoint(Vector* p_target, int p_mode)
{
	float* matrix = (float*) GetMatrix();
	Vector fwd;
	fwd.FUN_inline_Set(matrix[2], matrix[5], matrix[8]);
	m_unk0x4d0 = *p_target;
	Vector dir = *p_target;
	Vector* mine = GetPos();
	dir -= *mine;
	dir.Normalise();
	float dot = dir.FUN_inline_Dot(fwd);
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
		// Turn limit: rotate the heading towards the target by the limit angle only.
		Vector side;
		side.FUN_inline_Cross(fwd, dir);
		side.Normalise();
		Vector bend;
		bend.FUN_inline_Cross(side, fwd);
		bend.Normalise();
		fwd *= cosLimit;
		bend *= sinLimit;
		fwd += bend;
		dir = fwd;
	}
	Quaternion ori;
	sVec3C up(0.0f, 1.0f, 0.0f);
	ori.CreateLineOfSightOri(dir, sVec3C(0.0f, 0.0f, 0.0f), up, 0);
	SetRot(&ori);
	m_matrix.FUN_004a4d30(&m_rot);
	float lowLimit = 0.7f;
	float highLimit = 0.85f;
	if (p_mode != 0) {
		lowLimit = 0.99f;
		highLimit = 0.99f;
	}
	float step = g_unk0x533584 * g_unk0x5790d4;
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
	dir *= m_unk0x4dc;
	m_unk0xc0 = dir;
}

// FUNCTION: LEGORACERS2 0x483460
void cBloodhoundBody::FUN_00483460(sContact* p_contact, int p_unused)
{
#define MISSILE ((cWeaponBloodhound*) ((char*) this - 0x58))
	cObject* other = p_contact->m_shapeA->m_owner;
	if (MISSILE == other) {
		other = p_contact->m_shapeB->m_owner;
	}
	if (other == gpRaceData->m_unk0x48 || other->m_unk0x54->VTable0x04() == 0 || other->m_unk0x54->VTable0x04() >= 0x400) {
		MISSILE->m_unk0x188 = 5;
		other->ProcessMessage(&LRMSG_HitByBloodhound, MISSILE);
	}
#undef MISSILE
}

// FUNCTION: LEGORACERS2 0x4834c0
int cWeaponBloodhound::VTable0x64(int* p_out)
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

void cWeaponBloodhound::Body0x3c(int p_a, int p_b)
{
	((cBloodhoundBody*) FUN_inline_MobileBody())->FUN_00483460((sContact*) p_a, p_b);
}
