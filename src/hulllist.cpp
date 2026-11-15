#include "hullmodel.h"

#include "maths.h"
#include "memmanager.h"

// Compilation unit 0x508d70 - 0x5095e0: the hull collision queries (0x508ee0 and on; only the
// start is decompiled here). It opens with 0x508d70 (jmp thunk) / 0x508d80: the maths.h
// initialiser of this unit's g_twoPi (0x6fdff0); 0x508d90 is the compiler-generated dynamic
// initialiser of g_unk0x6fdfd8 (calls the constructor, then registers the destructor with atexit
// via 0x508e00). Not annotated.

// Set by the destructor so that it frees the list only once.
// GLOBAL: LEGORACERS2 0x6fdff4
unsigned char g_unk0x6fdff4;

// The triangle cell list (a pool of u16 pairs); hullquery.cpp fills and walks it.
// GLOBAL: LEGORACERS2 0x6fdfd8
sTriCell g_unk0x6fdfd8;

// Inline: these are the bodies of the dynamic initialiser (0x508da0) and the atexit function
// (0x508e10), so neither is annotated.
inline sTriCell::sTriCell()
{
	m_unk0x10 = 500;
	m_pool = (unsigned int*) cMemManager::GetInstance()->Alloc(m_unk0x10 * 4, "New list of UINT16s.");
	m_end = (unsigned short*) ((char*) m_pool + 0x3fffc);
	m_unk0x14 = 1;
	m_unk0x0c = 0;
	m_first = 0xffff;
}

inline sTriCell::~sTriCell()
{
	if (!(g_unk0x6fdff4 & 1)) {
		g_unk0x6fdff4 |= 1;

		if (m_pool) {
			cMemManager::GetInstance()->Free(m_pool);
		}
	}
}

// FUNCTION: LEGORACERS2 0x508e50
void cUnk0x4fa9a0::FUN_00508e50()
{
	if (m_unk0x00) {
		cMemManager* mm = cMemManager::GetInstance();
		mm->Free(m_unk0x00);
	}

	m_mesh.FUN_004fb050();
	m_unk0x00 = 0;
	m_unk0x04 = 0;
	m_mesh.FUN_004fb040();
	m_unk0x94[0] = 0;
	m_unk0x94[1] = 0;
	m_unk0x94[2] = 0;
	m_unk0x94[3] = 0;
	m_unk0x94[4] = 0;
	m_unk0x94[5] = 0;
	m_unk0x94[6] = 0;
	m_unk0x94[7] = 0;
}

// FUNCTION: LEGORACERS2 0x508ec0
void cUnk0x4fa9a0::FUN_00508ec0()
{
	FUN_00508e50();
	m_mesh.FUN_004fb050();
}

// A flat or solid box from a centre (0x18) and half extents (0x24): its bounds, which axes are long
// (the ratio of the longest half extent to the axis's is under 6), and its corners.
// FUNCTION: LEGORACERS2 0x508ee0
void cUnk0x4fa9a0::FUN_00508ee0()
{
	m_unk0x9c.m_x = m_unk0x18.m_x - m_unk0x24.m_x;
	m_unk0x9c.m_y = m_unk0x18.m_y - m_unk0x24.m_y;
	m_unk0x9c.m_z = m_unk0x18.m_z - m_unk0x24.m_z;
	m_unk0xa8.m_x = m_unk0x24.m_x + m_unk0x18.m_x;
	m_unk0xa8.m_y = m_unk0x24.m_y + m_unk0x18.m_y;
	m_unk0xa8.m_z = m_unk0x24.m_z + m_unk0x18.m_z;

	float largest;

	if (m_unk0x24.m_x <= m_unk0x24.m_y) {
		largest = m_unk0x24.m_y;
	} else {
		largest = m_unk0x24.m_x;
	}

	if (largest < m_unk0x24.m_z) {
		largest = m_unk0x24.m_z;
	}

	int longX = largest / m_unk0x24.m_x < 6.0f;
	int longY = largest / m_unk0x24.m_y < 6.0f;
	int longZ = largest / m_unk0x24.m_z < 6.0f;

	m_unk0x94_mask = 0;
	m_unk0x98 = 0;

	if (longX) {
		m_unk0x94_mask = 4;
		m_unk0x98 = 1;
	}

	if (longY) {
		m_unk0x94_mask |= 2;
		m_unk0x98++;
	}

	if (longZ) {
		m_unk0x94_mask |= 1;
		m_unk0x98++;
	}

	float hx = m_unk0x24.m_x;
	float hy = m_unk0x24.m_y;
	float hz = m_unk0x24.m_z;

	switch (m_unk0x94_mask) {
	case 1:
	case 2:
	case 4:
	case 7:
		m_unk0x94_mask = 7;
		m_unk0x90 = 8;
		m_unk0x30[0].m_x = -hx;
		m_unk0x30[0].m_y = -hy;
		m_unk0x30[0].m_z = -hz;
		m_unk0x30[1].m_x = hx;
		m_unk0x30[1].m_y = -hy;
		m_unk0x30[1].m_z = -hz;
		m_unk0x30[2].m_x = -hx;
		m_unk0x30[2].m_y = hy;
		m_unk0x30[2].m_z = -hz;
		m_unk0x30[3].m_x = hx;
		m_unk0x30[3].m_y = hy;
		m_unk0x30[3].m_z = -hz;
		m_unk0x30[4].m_x = -hx;
		m_unk0x30[4].m_y = -hy;
		m_unk0x30[4].m_z = hz;
		m_unk0x30[5].m_x = hx;
		m_unk0x30[5].m_y = -hy;
		m_unk0x30[5].m_z = hz;
		m_unk0x30[6].m_x = -hx;
		m_unk0x30[6].m_y = hy;
		m_unk0x30[6].m_z = hz;
		m_unk0x30[7].m_x = hx;
		m_unk0x30[7].m_y = hy;
		m_unk0x30[7].m_z = hz;
		break;
	case 3:
		m_unk0x90 = 4;
		m_unk0x30[0].m_x = 0.0f;
		m_unk0x30[0].m_y = -hy;
		m_unk0x30[0].m_z = -hz;
		m_unk0x30[1].m_x = 0.0f;
		m_unk0x30[1].m_y = hy;
		m_unk0x30[1].m_z = -hz;
		m_unk0x30[2].m_x = 0.0f;
		m_unk0x30[2].m_y = -hy;
		m_unk0x30[2].m_z = hz;
		m_unk0x30[3].m_x = 0.0f;
		m_unk0x30[3].m_y = hy;
		m_unk0x30[3].m_z = hz;
		m_unk0xb4[0][0] = -hy;
		m_unk0xb4[0][1] = -hz;
		m_unk0xb4[1][0] = hy;
		m_unk0xb4[1][1] = -hz;
		m_unk0xb4[2][0] = -hy;
		m_unk0xb4[2][1] = hz;
		m_unk0xb4[3][0] = hy;
		m_unk0xb4[3][1] = hz;
		break;
	case 5:
		m_unk0x90 = 4;
		m_unk0x30[0].m_x = -hx;
		m_unk0x30[0].m_y = 0.0f;
		m_unk0x30[0].m_z = -hz;
		m_unk0x30[1].m_x = hx;
		m_unk0x30[1].m_y = 0.0f;
		m_unk0x30[1].m_z = -hz;
		m_unk0x30[2].m_x = -hx;
		m_unk0x30[2].m_y = 0.0f;
		m_unk0x30[2].m_z = hz;
		m_unk0x30[3].m_x = hx;
		m_unk0x30[3].m_y = 0.0f;
		m_unk0x30[3].m_z = hz;
		m_unk0xb4[0][0] = -hx;
		m_unk0xb4[0][1] = -hz;
		m_unk0xb4[1][0] = hx;
		m_unk0xb4[1][1] = -hz;
		m_unk0xb4[2][0] = -hx;
		m_unk0xb4[2][1] = hz;
		m_unk0xb4[3][0] = hx;
		m_unk0xb4[3][1] = hz;
		break;
	case 6:
		m_unk0x90 = 4;
		m_unk0x30[0].m_x = -hx;
		m_unk0x30[0].m_y = -hy;
		m_unk0x30[0].m_z = 0.0f;
		m_unk0x30[1].m_x = hx;
		m_unk0x30[1].m_y = -hy;
		m_unk0x30[1].m_z = 0.0f;
		m_unk0x30[2].m_x = -hx;
		m_unk0x30[2].m_y = hy;
		m_unk0x30[2].m_z = 0.0f;
		m_unk0x30[3].m_x = hx;
		m_unk0x30[3].m_y = hy;
		m_unk0x30[3].m_z = 0.0f;
		m_unk0xb4[0][0] = -hx;
		m_unk0xb4[0][1] = -hy;
		m_unk0xb4[1][0] = hx;
		m_unk0xb4[1][1] = -hy;
		m_unk0xb4[2][0] = -hx;
		m_unk0xb4[2][1] = hy;
		m_unk0xb4[3][0] = hx;
		m_unk0xb4[3][1] = hy;
		break;
	}
}
