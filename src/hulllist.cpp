#include "speedconv.h"
#include "hullmodel.h"

#include "maths.h"
#include "memmanager.h"

// Compilation unit 0x508d70 - 0x5095e0: the hull collision queries (0x508ee0 and on; only the
// start is decompiled here). It opens with 0x508d70 (jmp thunk) / 0x508d80: the maths.h
// initialiser of this unit's DOUBLE_PI (0x6fdff0); 0x508d90 is the compiler-generated dynamic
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
	cMemorySystem* mm = cMemorySystem::GetMemorySys();
	m_pool = (unsigned int*) mm->GetMemory(m_unk0x10 * 4, "New list of UINT16s.");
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
			cMemorySystem* mm = cMemorySystem::GetMemorySys();
			mm->Free(m_pool);
		}
	}
}

// FUNCTION: LEGORACERS2 0x508e50
void scAABBtree::FUN_00508e50()
{
	if (m_unk0x00) {
		cMemorySystem* mm = cMemorySystem::GetMemorySys();
		mm->Free(m_unk0x00);
	}

	m_mesh.FUN_004fb050();
	m_unk0x00 = 0;
	m_unk0x04 = 0;
	m_mesh.Reset();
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
void scAABBtree::FUN_00508ec0()
{
	FUN_00508e50();
	m_mesh.FUN_004fb050();
}

// A flat or solid box from a centre (0x18) and half extents (0x24): bounds, long axes (ratio < 6), corners.
struct sHullVec2 { sHullVec2(float p_x, float p_y) : m_x(p_x), m_y(p_y) {} float m_x, m_y; }; // corner temporary
// FUNCTION: LEGORACERS2 0x508ee0
void scAABBtree::FUN_00508ee0()
{
	m_unk0x9c.m_x = m_unk0x18.m_x - m_unk0x24.m_x;
	m_unk0x9c.m_y = m_unk0x18.m_y - m_unk0x24.m_y;
	m_unk0x9c.m_z = m_unk0x18.m_z - m_unk0x24.m_z;
	m_unk0xa8.m_x = m_unk0x24.m_x + m_unk0x18.m_x;
	m_unk0xa8.m_y = m_unk0x24.m_y + m_unk0x18.m_y;
	m_unk0xa8.m_z = m_unk0x24.m_z + m_unk0x18.m_z;

	float largest;

	if (m_unk0x24.m_x > m_unk0x24.m_y) {
		largest = m_unk0x24.m_x;
	} else {
		largest = m_unk0x24.m_y;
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

	// Each corner is assigned from a vector temporary (stack stores, then int moves). The half extents
	// are read through a reference: the original reloads them for every component (no CSE).
	const Vector& h = m_unk0x24;

	switch (m_unk0x94_mask) {
	case 0:
		return; // orig: case 0 is in the jump table (no `dec eax`)
	case 6:
		m_unk0x90 = 4;
		m_unk0x30[0] = FUN_inline_Vec3(-h.m_x, -h.m_y, 0.0f);
		m_unk0x30[1] = FUN_inline_Vec3(h.m_x, -h.m_y, 0.0f);
		m_unk0x30[2] = FUN_inline_Vec3(-h.m_x, h.m_y, 0.0f);
		m_unk0x30[3] = FUN_inline_Vec3(h.m_x, h.m_y, 0.0f);
		*(sHullVec2*) m_unk0xb4[0] = sHullVec2(-h.m_x, -h.m_y);
		*(sHullVec2*) m_unk0xb4[1] = sHullVec2(h.m_x, -h.m_y);
		*(sHullVec2*) m_unk0xb4[2] = sHullVec2(-h.m_x, h.m_y);
		*(sHullVec2*) m_unk0xb4[3] = sHullVec2(h.m_x, h.m_y);
		break;
	case 5:
		m_unk0x90 = 4;
		m_unk0x30[0] = FUN_inline_Vec3(-h.m_x, 0.0f, -h.m_z);
		m_unk0x30[1] = FUN_inline_Vec3(h.m_x, 0.0f, -h.m_z);
		m_unk0x30[2] = FUN_inline_Vec3(-h.m_x, 0.0f, h.m_z);
		m_unk0x30[3] = FUN_inline_Vec3(h.m_x, 0.0f, h.m_z);
		*(sHullVec2*) m_unk0xb4[0] = sHullVec2(-h.m_x, -h.m_z);
		*(sHullVec2*) m_unk0xb4[1] = sHullVec2(h.m_x, -h.m_z);
		*(sHullVec2*) m_unk0xb4[2] = sHullVec2(-h.m_x, h.m_z);
		*(sHullVec2*) m_unk0xb4[3] = sHullVec2(h.m_x, h.m_z);
		break;
	case 3:
		m_unk0x90 = 4;
		m_unk0x30[0] = FUN_inline_Vec3(0.0f, -h.m_y, -h.m_z);
		m_unk0x30[1] = FUN_inline_Vec3(0.0f, h.m_y, -h.m_z);
		m_unk0x30[2] = FUN_inline_Vec3(0.0f, -h.m_y, h.m_z);
		m_unk0x30[3] = FUN_inline_Vec3(0.0f, h.m_y, h.m_z);
		*(sHullVec2*) m_unk0xb4[0] = sHullVec2(-h.m_y, -h.m_z);
		*(sHullVec2*) m_unk0xb4[1] = sHullVec2(h.m_y, -h.m_z);
		*(sHullVec2*) m_unk0xb4[2] = sHullVec2(-h.m_y, h.m_z);
		*(sHullVec2*) m_unk0xb4[3] = sHullVec2(h.m_y, h.m_z);
		break;
	case 1:
	case 2:
	case 4:
	case 7:
		m_unk0x94_mask = 7;
		m_unk0x90 = 8;
		m_unk0x30[0] = FUN_inline_Vec3(-h.m_x, -h.m_y, -h.m_z);
		m_unk0x30[1] = FUN_inline_Vec3(h.m_x, -h.m_y, -h.m_z);
		m_unk0x30[2] = FUN_inline_Vec3(-h.m_x, h.m_y, -h.m_z);
		m_unk0x30[3] = FUN_inline_Vec3(h.m_x, h.m_y, -h.m_z);
		m_unk0x30[4] = FUN_inline_Vec3(-h.m_x, -h.m_y, h.m_z);
		m_unk0x30[5] = FUN_inline_Vec3(h.m_x, -h.m_y, h.m_z);
		m_unk0x30[6] = FUN_inline_Vec3(-h.m_x, h.m_y, h.m_z);
		m_unk0x30[7] = FUN_inline_Vec3(h.m_x, h.m_y, h.m_z);
		break;
	}
}
