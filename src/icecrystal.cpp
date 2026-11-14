#include "icecrystal.h"

#include "maths.h"

// Unit 0x485a10 - 0x486a90. 0x485a10 / 0x485a20 is the 2 pi initialiser pair (maths.h); the jmp
// thunk + initialiser pairs 0x485a30 / 0x485a40, 0x485a50 / 0x485a60, 0x485a80 / 0x485a90 belong to
// the globals below, 0x485ab0 -> 0x485ac0 is an empty constructor and 0x485ad0 -> 0x485ae0 fills
// the static description at 0x5740a8 (compiler-generated, not annotated).

// GLOBAL: LEGORACERS2 0x5741a8
sName24 g_unk0x5741a8("noname");

// GLOBAL: LEGORACERS2 0x5489bc
float g_unk0x5489bc = 0.5f;

// GLOBAL: LEGORACERS2 0x533738
float g_unk0x533738 = 0.25f;

// GLOBAL: LEGORACERS2 0x574198
float g_unk0x574198 = 1.0f / g_unk0x5489bc;

// GLOBAL: LEGORACERS2 0x5741a0
float g_unk0x5741a0 = 1.0f / g_unk0x533738;

// Set to 1 once the shard directions have been computed (0x485d40).
// GLOBAL: LEGORACERS2 0x5740a0
int g_unk0x5740a0;

// FUNCTION: LEGORACERS2 0x485c90
cIceCrystal::cIceCrystal(sGeneralMobileDesc* p_desc) : cWeapon(p_desc)
{
	m_unk0x180 = 9;
	g_unk0x5740a0 = 0;
}

// FUNCTION: LEGORACERS2 0x485d00
sIceShardHead::sIceShardHead(int p_a)
{
	m_unk0x00 = p_a;
	m_unk0x08 = 0;
}

// STUB: LEGORACERS2 0x485d40
void cIceCrystal::FUN_004a2f10()
{
}

// FUNCTION: LEGORACERS2 0x485d20
int cIceCrystal::VTable0x50()
{
	return sizeof(*this);
}

// FUNCTION: LEGORACERS2 0x485d30
float cIceCrystal::VTable0x54()
{
	return 1.0f;
}

// FUNCTION: LEGORACERS2 0x485f90
void cIceCrystal::FUN_004a2fe0()
{
	cWeapon::FUN_004a2fe0();
	g_renderer->FUN_004c0ee0(m_unk0x194, 1);
}

// FUNCTION: LEGORACERS2 0x485fb0
void cIceCrystal::VTable0x5c()
{
	m_unk0x184 = 4;

	if (!FUN_00486510()) {
		VTable0x60();
		return;
	}

	m_unk0x188 = 1;

	if (m_flags & 4) {
		m_flags &= ~4;
	}

	if (m_flags & 8) {
		m_flags &= ~8;

		if (!(m_flags & 8)) {
			m_flags |= 0x2000000;
		}
	}

	if (m_flags & 2) {
		m_flags &= ~2;
	}

	*(int*) ((char*) this + 0xf4) = *(int*) ((char*) m_unk0x190 + 0x60);
	FUN_00481460();
}

// FUNCTION: LEGORACERS2 0x486030
void cIceCrystal::VTable0x60()
{
	cWeapon::VTable0x60();

	if ((m_flags & 4) != 4) {
		m_flags |= 4;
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
}

// FUNCTION: LEGORACERS2 0x4864c0
void cIceCrystal::VTable0x30()
{
	if (m_unk0x184 == 4 && m_unk0x188 > 1) {
		if (m_unk0x188 >= 5) {
			sIceShard* shard = m_unk0x198;

			for (int i = 16; i != 0; i--) {
				g_renderer->m_unk0x7c->VTable0x00(3, 0, (sModelMesh*) shard, 100);
				shard++;
			}
		} else {
			cObject::VTable0x30();
		}
	}
}

// STUB: LEGORACERS2 0x486080
int cIceCrystal::VTable0x18(float p_time)
{
	return 0;
}

// FUNCTION: LEGORACERS2 0x486a70
int cIceCrystal::VTable0x20()
{
	return 1;
}

// FUNCTION: LEGORACERS2 0x486a20
int cIceCrystalBody::FUN_00486a20(sIceContact* p_contact)
{
	cObject* other = p_contact->m_unk0x28->m_unk0x04;

	if ((cObject*) FUN_inline_Crystal() == other) {
		other = p_contact->m_unk0x2c->m_unk0x04;
	}

	if (!other->m_unk0x54->VTable0x00(0)) {
		return 1;
	}

	other->VTable0x3c((int) g_unk0x576f98, (int) FUN_inline_Crystal());
	FUN_inline_Crystal()->FUN_00486700();
	return 0;
}
