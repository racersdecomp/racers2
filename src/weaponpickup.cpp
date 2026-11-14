#include "weaponpickup.h"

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

// GLOBAL: LEGORACERS2 0x575900
cWeaponPickupFactory g_weaponPickupFactory("cWeaponPickup");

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

// FUNCTION: LEGORACERS2 0x489280
cWeaponPickup::~cWeaponPickup()
{
}

// STUB: LEGORACERS2 0x4892a0
void cWeaponPickup::FUN_004a2f10()
{
}

// FUNCTION: LEGORACERS2 0x4895b0
void cWeaponPickup::FUN_004a2fe0()
{
	FUN_004b9830(m_unk0x08);
	m_child->FUN_004a2fe0();
	cGeneralStatic::FUN_004a2fe0();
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
	if (p_state == 1) {
		m_state = 1;
		m_timer = g_weaponPickupTime1;
		return;
	}
	if (p_state == 2) {
		FUN_inline_SetHidden(&m_flags);
		FUN_inline_SetHidden(&m_child->m_flags);
		m_timer = 0.0f;
		m_state = 2;
		FUN_004b9850(handle);
		FUN_004898a0(0.0f);
		return;
	}
	if (p_state == 3) {
		FUN_inline_SetShown(&m_flags);
		FUN_inline_SetShown(&m_child->m_flags);
		m_timer = g_weaponPickupTime3;
		m_state = 3;
		FUN_004b9830(handle);
		return;
	}
	m_state = 0;
	m_timer = 0.0f;
	FUN_inline_SetShown(&m_flags);
	FUN_inline_SetShown(&m_child->m_flags);
	FUN_004b9830(handle);
}

// FUNCTION: LEGORACERS2 0x489850
void cWeaponPickup::FUN_00489850()
{
	m_sound->VTable0x34();
}

// STUB: LEGORACERS2 0x4898a0
void cWeaponPickup::FUN_004898a0(float p_dt)
{
}

// FUNCTION: LEGORACERS2 0x489980
void cWeaponPickup::VTable0x30()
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
