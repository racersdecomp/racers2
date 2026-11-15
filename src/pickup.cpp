#include "pickupmanager.h"
#include "gmglobals.h"
#include "pickup.h"

#include "gamestatics.h"

// Static initialisers: 0x481030 (2 pi, maths.h), 0x481050 and 0x481210 (the descriptions below).

// GLOBAL: LEGORACERS2 0x533498
const float g_unk0x533498 = 5.0f;


sPickupDesc::sPickupDesc(unsigned int p_flags, const char* p_model, unsigned int p_mobileFlags)
{
	m_flags = p_flags;
	m_name = sName24("NoName");
	m_parentName = sName24(g_unk0x553888);
	m_placement.m_pos.m_x = 0;
	m_placement.m_pos.m_y = 0;
	m_placement.m_pos.m_z = 0;
	m_placement.m_rot.m_x = 0;
	m_placement.m_rot.m_y = 0;
	m_placement.m_rot.m_z = 0;
	m_placement.m_rot.m_w = 1.0f;
	m_placement.m_unk0x1c = 0.5f;
	m_placement.m_unk0x20 = 0.5f;
	m_placement.m_unk0x24 = 0;
	*(float*) &m_unk0x5c[0] = 1.0f;
	*(float*) &m_unk0x60[0] = 1.0f;
	*(float*) &m_unk0x60[4] = 1.0f;
	*(float*) &m_unk0x60[8] = 1.0f;
	m_model = sFileName(p_model);
	m_mobileFlags = p_mobileFlags;
	m_name = sName24("Weapon slizer");
}

// GLOBAL: LEGORACERS2 0x572fc0
sPickupDesc g_unk0x572fc0 = sPickupDesc(10, "game data\\common\\models\\pickups\\pickup.md2", 0);

// GLOBAL: LEGORACERS2 0x5730b0
sPickupDesc g_unk0x5730b0 = sPickupDesc(2, "game data\\common\\pickups\\pickup.md2", 1);

// FUNCTION: LEGORACERS2 0x4813c0
cPickup::cPickup(sGeneralMobileDesc* p_desc) : cGeneralMobile(11, p_desc), m_state(0)
{
}

// FUNCTION: LEGORACERS2 0x481400
int cPickup::VTable0x50()
{
	return sizeof(*this);
}

// FUNCTION: LEGORACERS2 0x481410
void cPickup::FUN_004a2f10()
{
	cGeneralMobile::FUN_004a2f10();
	m_state = 0;
	m_unk0x190 = 0;
	if ((m_flags & 4) != 4) {
		m_flags |= 4;
	}

	FUN_00481450();
}

// FUNCTION: LEGORACERS2 0x481450
void cPickup::FUN_00481450()
{
	if (m_unk0x08) {
		FUN_004b9830((cUnk0x4d7eb0*) m_unk0x08);
	}
}

// FUNCTION: LEGORACERS2 0x481460
void cPickup::FUN_00481460()
{
	if (m_unk0x08) {
		FUN_004b9850(m_unk0x08);
	}
}

// FUNCTION: LEGORACERS2 0x481470
int cPickup::VTable0x18(float p_dt)
{
	switch (m_state) {
	case 2:
		float time = m_timer - p_dt;
		m_timer = time;
		if (time <= 0.0f) {
			m_state = 3;
		}

		return 1;
	}

	return 0;
}

// FUNCTION: LEGORACERS2 0x4814b0
void cPickup::VTable0x58(int p_a)
{
	m_state = 2;
	m_timer = g_unk0x533498;
	m_unk0x190 = (cWeaponOwner*) p_a;
	g_unk0x5544a4->FUN_00490170((cPickupItem*) this, (cObject*) p_a);
	if (m_flags & 4) {
		m_flags &= ~4;
	}
}

// FUNCTION: LEGORACERS2 0x4814f0
void cPickup::FUN_004814f0()
{
	m_state = 3;
}

// FUNCTION: LEGORACERS2 0x481500
void cPickup::VTable0x60()
{
	m_state = 0;
	g_unk0x5544a4->FUN_004901b0((cPickupItem*) this, (int) m_unk0x190);
	if ((m_flags & 4) != 4) {
		m_flags |= 4;
	}

	FUN_00481450();
}

// FUNCTION: LEGORACERS2 0x481540
int cPickup::FUN_00481540()
{
	if (m_state != 3) {
		return 0;
	}

	m_state = 1;
	g_unk0x5544a4->FUN_00490210((cPickupItem*) this, (int) m_unk0x190);
	return 1;
}

// FUNCTION: LEGORACERS2 0x481570
void cPickup::FUN_00481570(int p_a)
{
	if (m_state == 1) {
		m_state = 3;
		m_unk0x190 = (cWeaponOwner*) p_a;
		g_unk0x5544a4->FUN_00490250((cPickupItem*) this, (cObject*) p_a);
	}
}
