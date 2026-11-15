#include "unk0x684.h"

#include "maths.h"

// Compiler-generated: the maths.h 2 pi initialiser (0x46fab0/0x46fac0, g_twoPi at 0x571c68).

// 0x46fad0 / 0x46fae0 is the initialiser of the sName24 "noname" at 0x571c70; 0x46faf0 / 0x46fb00
// and 0x46fb20 / 0x46fb30 initialise the floats at 0x571c60 and 0x571c64.
// GLOBAL: LEGORACERS2 0x571c70
sName24 g_unk0x571c70("noname");

// GLOBAL: LEGORACERS2 0x571c60
float g_unk0x571c60 = 1.0f / 0.5f;

// GLOBAL: LEGORACERS2 0x571c64
float g_unk0x571c64 = 1.0f / 0.25f;

// STUB: LEGORACERS2 0x46fb50
void cUnk0x684::FUN_0046fb50(float p_time)
{
}

// FUNCTION: LEGORACERS2 0x46ff90
void cUnk0x684::FUN_0046ff90(float p_a, float p_b, float p_c)
{
	sUnk0x684Item* item = FUN_00470090();
	if (item) {
		item->m_unk0x14 = item->m_unk0x10 = p_a;
		item->m_unk0x20 = item->m_unk0x1c = p_b;
		item->m_kind = 1;
		sVec3 zero;
		zero.m_x = 0;
		zero.m_y = 0;
		zero.m_z = 0;
		item->m_vel = zero;
		item->m_unk0x30 = p_c;
	}
}

// FUNCTION: LEGORACERS2 0x470000
void cUnk0x684::FUN_00470000(int p_kind, const sVec3* p_pos, float p_a, float p_b, float p_c, float p_d)
{
	sUnk0x684Item* item = FUN_00470090();
	if (item) {
		sVec3 zero;
		zero.m_x = 0;
		zero.m_y = 0;
		zero.m_z = 0;
		item->m_kind = p_kind;
		item->m_pos = *p_pos;
		item->m_unk0x10 = p_a;
		item->m_unk0x14 = p_a;
		item->m_unk0x18 = p_b;
		item->m_unk0x1c = p_c;
		item->m_unk0x20 = p_c;
		item->m_vel = zero;
		item->m_unk0x30 = p_d;
	}
}

// FUNCTION: LEGORACERS2 0x470090
sUnk0x684Item* cUnk0x684::FUN_00470090()
{
	if (m_count == 32) {
		return 0;
	}

	return &m_items[m_count++];
}

// FUNCTION: LEGORACERS2 0x4700b0
void cUnk0x684::FUN_004700b0(int p_index)
{
	m_count--;
	m_items[p_index] = m_items[m_count];
}
