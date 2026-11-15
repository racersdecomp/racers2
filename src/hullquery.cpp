// One compilation unit (0x50ad00 - 0x50b480): hull queries against a triangle cell. It opens with
// the maths.h initialiser (0x50ad00 jmp -> 0x50ad10, copy at 0x6fdfd8+, pi at its own constant).
// 0x50ad60 (805 bytes, a slab test of a ray against a box) and 0x50b090 (742 bytes, the search that
// fills g_unk0x6fdfd8) are not decompiled.
#include "maths.h"
#include "hullquery.h"

// The triangle cell the search leaves its result in.
// GLOBAL: LEGORACERS2 0x6fdfd8
sTriCell g_unk0x6fdfd8;

// FUNCTION: LEGORACERS2 0x50ad20
void cUnk0x4fa9a0::FUN_0050ad20(void* p_a, void* p_b, sUnk0x50b380* p_c)
{
	FUN_0050b090(p_a, p_b, p_c);
	m_mesh.FUN_004fb3e0(p_a, p_b, p_c, &g_unk0x6fdfd8);
}

// STUB: LEGORACERS2 0x50b090
void cUnk0x4fa9a0::FUN_0050b090(void* p_a, void* p_b, sUnk0x50b380* p_c) {}

// FUNCTION: LEGORACERS2 0x50b380
void sUnk0x50b380::FUN_0050b380(float p_scale, sVec3* p_out)
{
	sVec3* v = &m_unk0x24;
	switch (m_unk0x94) {
	case 0:
		*p_out = *v;
		return;
	case 4:
		p_out->m_x = p_scale * v->m_x;
		return;
	case 2:
		p_out->m_y = p_scale * v->m_y;
		return;
	case 1:
		p_out->m_z = p_scale * v->m_z;
		return;
	case 6:
		p_out->m_x = p_scale * v->m_x;
		p_out->m_y = p_scale * v->m_y;
		return;
	case 5:
		p_out->m_x = p_scale * v->m_x;
		p_out->m_z = p_scale * v->m_z;
		return;
	case 3:
		p_out->m_y = p_scale * v->m_y;
		p_out->m_z = p_scale * v->m_z;
		return;
	case 7:
		p_out->m_x = p_scale * v->m_x;
		p_out->m_y = p_scale * v->m_y;
		p_out->m_z = p_scale * v->m_z;
	}
}
