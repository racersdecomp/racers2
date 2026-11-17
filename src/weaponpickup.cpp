#include "pickupmanager.h"
#include "generalmobile.h"
#include "weaponpickup.h"
#include "engineconsts.h"
#include <math.h>

// Static initialisers: 0x489070 (2 pi, from maths.h), 0x489090 (builds the pickup's object and
// sound descriptions into globals at 0x575920..; not reproduced), 0x4899b0 (the factory),
// 0x489a20 (a second copy of the 2 pi initialiser).
// 0x489590 / 0x4895a0 are the atexit destructors of the two function-local statics in 0x4892a0.

// Seconds spent in states 1 and 3.
// GLOBAL: LEGORACERS2 0x5339e0
const float g_weaponPickupTime1 = 2.0f;
// GLOBAL: LEGORACERS2 0x5339e4
const float g_weaponPickupTime3 = 10.0f;

// Show/hide flag handling used on the pickup and on its child object.
inline void FUN_inline_SetShown(unsigned int* p_flags)
{
	if ((*p_flags & 8) != 8) {
		*p_flags |= 8;
		if ((*p_flags & 8) == 0) {
			*p_flags |= 0x2000000;
		}
	}
}

inline void FUN_inline_SetHidden(unsigned int* p_flags)
{
	if ((*p_flags & 8) != 0) {
		*p_flags &= ~8;
		if ((*p_flags & 8) == 0) {
			*p_flags |= 0x2000000;
		}
	}
}

// 0x577078: g_hitAPickup (eventnames.cpp).

// GLOBAL: LEGORACERS2 0x575900
cWeaponPickupFactory g_weaponPickupFactory = cWeaponPickupFactory("cWeaponPickup");

// FUNCTION: LEGORACERS2 0x489220
cWeaponPickup::cWeaponPickup(sObjectDesc* p_desc)
	: cGeneralStatic(9, p_desc)
{
}

// FUNCTION: LEGORACERS2 0x489250
int cWeaponPickup::VTable0x50()
{
	return 0xd0;
}

// SYNTHETIC: LEGORACERS2 0x489260
// cWeaponPickup::`scalar deleting destructor'

// FUNCTION: LEGORACERS2 0x489280
cWeaponPickup::~cWeaponPickup()
{
}

// The description of the brick model child (the original is 0xf0 bytes: an sGeneralMobileDesc up to its
// m_mobileFlags). Built at start-up by 0x489090 (no callers: a compiler-generated dynamic
// initialiser): flags 2, name "PowerupBrick", no parent, placement at the origin facing straight,
// scale 1.
struct sWeaponPickupDesc {
	sWeaponPickupDesc()
	{
		m_flags = 2;
		m_name = sName24("PowerupBrick");
		m_parentName = sName24(g_unk0x553888);
		m_placement.m_pos.FUN_inline_Set(0.0f, 0.0f, 0.0f);
		m_placement.m_rot.FUN_inline_Set(0.0f, 0.0f, 0.0f);
		m_placement.m_rot.m_w = 1.0f;
		m_placement.m_unk0x1c = 0.5f;
		m_placement.m_unk0x20 = 0.5f;
		m_placement.m_unk0x24 = 0.0f;
		m_scale[0] = 1.0f;
		m_scale[1] = 1.0f;
		m_scale[2] = 1.0f;
		m_scale[3] = 1.0f;
		m_model = sFileName("game data\\common\\models\\pickups\\yellow_brick.md2");
		m_mobileFlags = 0;
	}

	unsigned int m_flags;       // 0x00
	sName24 m_name;             // 0x04
	sName24 m_parentName;       // 0x1c
	sPlacementDesc m_placement; // 0x34
	float m_scale[4];           // 0x5c
	sFileName m_model;          // 0x6c
	unsigned int m_mobileFlags; // 0xec
};

// GLOBAL: LEGORACERS2 0x575920
sWeaponPickupDesc g_unk0x575920;

// Creates the brick model (a cGeneralMobile made from the description above) and the pickup sound
// the first time, registers the pickup with the pickup manager, and starts in state 2 (hidden,
// waiting) - or state 0 in the "race" game state.
// FUNCTION: LEGORACERS2 0x4892a0
void cWeaponPickup::FUN_004a2f10()
{
	int zero = 0;
	if (!(m_flags & 0x800000)) {
		m_child = new cGeneralMobile(8, (sGeneralMobileDesc*) &g_unk0x575920);
		m_child->m_flags |= 0x400000;
		cSoundManager* sound = FUN_004af2f0(1);
		static sName24 s_name = sName24("Rev");
		static sFileName s_file = sFileName("Game Data\\sounds\\common\\weppick.vag");
		sSoundDesc desc(m_name, s_name, s_file);
		sound->VTable0x34(&desc, this, zero);
		m_sound = sound->VTable0x44(this, &s_name);
		m_sound->VTable0x18(1.0f, 1.0f);
		m_sound->VTable0x1c(1.0f);
		m_sound->VTable0x08(0x80);
		m_sound->VTable0x38();
		sVec3* p = ((cUnk0x54*) ((char*) this + 0x58))->VTable0x14();
		sVec3 pos;
		pos.m_x = p->m_x;
		pos.m_y = p->m_y;
		pos.m_z = p->m_z;
		pos.m_y = pos.m_y + 0.5f;
		((cUnk0x54*) ((char*) this + 0x58))->VTable0x20(&pos);
	}

	cGeneralStatic::FUN_004a2f10();
	cObject::m_unk0x50 = 1.0f;
	g_unk0x5544a4->FUN_004900a0((int) this);
	m_flags = (m_flags & 0xffe05fff) | 0x4000;
	m_child->FUN_004a2f10();
	FUN_004b9830((cUnk0x4d7eb0*) *(int*) ((char*) m_child + 0x60));
	m_unk0xbc = zero;
	m_unk0xc4 = (float) zero;
	m_unk0xc8 = (float) zero;
	if (g_unk0x53e3c0->m_unk0x08 == 5) {
		FUN_004896e0(zero);
	}
	else {
		FUN_004896e0(2);
	}
}

// FUNCTION: LEGORACERS2 0x4895b0
void cWeaponPickup::FUN_004a2fe0()
{
	FUN_004b9830((cUnk0x4d7eb0*) m_unk0x08);
	m_child->FUN_004a2fe0();
	((cGeneralMobile*) this)->cGeneralMobile::FUN_004a2fe0(); // the original shares 0x4bcef0 with cGeneralMobile
	FUN_004af2f0(1)->VTable0x3c(m_sound);
	if (m_child) {
		delete m_child;
	}
}

// FUNCTION: LEGORACERS2 0x489600
int cWeaponPickup::VTable0x18(float p_time)
{
	switch (m_state) {
	case 0:
		return 0;
	case 1:
		p_time = m_timer - p_time;
		m_timer = p_time;
		if (p_time < 0.0f) {
			m_timer = 0.0f;
			FUN_004896e0(2);
			return 0;
		}
		break;
	case 2:
		FUN_004898a0(p_time);
		p_time = p_time + m_timer;
		m_timer = p_time;
		if (p_time > 0.05f) {
			m_timer = p_time - 0.05f;
			return 0;
		}
		break;
	case 3:
		p_time = m_timer - p_time;
		m_timer = p_time;
		if (p_time < 0.0f) {
			FUN_004896e0(1);
			return 0;
		}
		break;
	}
	return 0;
}

// FUNCTION: LEGORACERS2 0x4896e0
void cWeaponPickup::FUN_004896e0(int p_state)
{
	int handle = m_unk0x08;
	switch (p_state) {
	default:
		m_state = 0;
		m_timer = 0.0f;
		FUN_inline_SetShown(&m_flags);
		FUN_inline_SetShown(&m_child->m_flags);
		FUN_004b9830((cUnk0x4d7eb0*) handle);
		return;
	case 3:
		FUN_inline_SetShown(&m_flags);
		FUN_inline_SetShown(&m_child->m_flags);
		m_timer = g_weaponPickupTime3;
		m_state = 3;
		FUN_004b9830((cUnk0x4d7eb0*) handle);
		return;
	case 2:
		FUN_inline_SetHidden(&m_flags);
		FUN_inline_SetHidden(&m_child->m_flags);
		m_timer = 0.0f;
		m_state = 2;
		FUN_004b9850(handle);
		FUN_004898a0(0.0f);
		return;
	case 1:
		m_state = 1;
		m_timer = g_weaponPickupTime1;
		return;
	}
}

// FUNCTION: LEGORACERS2 0x489850
void cWeaponPickup::FUN_00489850()
{
	m_sound->VTable0x34();
}

#ifndef FUN_INLINE_QUAT4
#define FUN_INLINE_QUAT4 // also in sharedchars.h / unk447190.h
inline sQuat FUN_inline_Quat(float p_x, float p_y, float p_z, float p_w)
{
	sQuat q;
	q.m_x = p_x;
	q.m_y = p_y;
	q.m_z = p_z;
	q.m_w = p_w;
	return q;
}
#endif

struct sPickupRot {
	float m_a;
	float m_b;
	float m_c;
	float m_d;
};

// Slot 13 (0x34) of the cUnk0x54 vtable at 0x5339e8, called with this = the object + 0x58 and the
// two parties of a collision: tells the other party about the pickup.
// FUNCTION: LEGORACERS2 0x489860
int sWeaponPickupHook::FUN_00489860(sHitInfo* p_hit)
{
	cObject* other = p_hit->m_a->m_owner;
	if ((cObject*) ((char*) this - 0x58) == other) {
		other = p_hit->m_b->m_owner;
	}
	other->VTable0x3c(&g_hitAPickup, (char*) this - 0x58);
	return 1;
}

// The child's body (cUnk0x54 at +0x58) with slot 0x24 typed: it sets the rotation (stubs.h
// declares cUnk0x54::VTable0x24 without a parameter).
class cPickupBodyView {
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
	virtual void VTable0x24(const void* p_rot);
};

// FUNCTION: LEGORACERS2 0x4898a0
void cWeaponPickup::FUN_004898a0(float p_dt)
{
	sVec3* p = ((cUnk0x54*) ((char*) this + 0x58))->VTable0x14();
	sVec3 pos;
	pos.m_x = p->m_x;
	m_unk0xc8 = p_dt + m_unk0xc8;
	pos.m_y = p->m_y;
	pos.m_z = p->m_z;
	p_dt = p_dt + m_unk0xc4;
	m_unk0xc4 = p_dt;
	pos.m_y = (float) sin(m_unk0xc8 * 3.0f) * 0.2f + pos.m_y;
	sQuat rot = FUN_inline_Quat(0.0f, (float) cos(p_dt), 0.0f, (float) sin(p_dt));
	((cUnk0x54*) ((char*) m_child + 0x58))->VTable0x20(&pos);
	((cPickupBodyView*) ((char*) m_child + 0x58))->VTable0x24(&rot);
}

// FUNCTION: LEGORACERS2 0x489980
void cWeaponPickup::FUN_004aa790()
{
	if (FUN_004aa540() != 0) {
		g_unk0x5544a4->FUN_004911e0(this);
	}
}

// FUNCTION: LEGORACERS2 0x4899d0
cObject* cWeaponPickupFactory::FUN_004a3e60(int p_unused, sObjectDesc* p_desc)
{
	return new cWeaponPickup(p_desc);
}

int cWeaponPickup::VTable0x34(sContact* p_contact)
{
	return ((sWeaponPickupHook*) ((char*) this + 0x58))->FUN_00489860((sHitInfo*) p_contact);
}

// SYNTHETIC: LEGORACERS2 0x489260
// cWeaponPickup::`scalar deleting destructor'
