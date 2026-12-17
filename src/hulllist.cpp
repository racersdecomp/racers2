#include "speedconv.h"
#include "hullmodel.h"

#include "maths.h"
#include "memmanager.h"
#include "overlay.h"

// Compilation unit 0x508d70 - 0x5095e0: the hull collision queries (0x508ee0 and on; only the
// start is decompiled here). It opens with 0x508d70 (jmp thunk) / 0x508d80: the maths.h
// initialiser of this unit's DOUBLE_PI (0x6fdff0); 0x508d90 is the compiler-generated dynamic
// initialiser of TriList (calls the constructor, then registers the destructor with atexit
// via 0x508e00). Not annotated.

// The triangle cell list (a pool of u16 pairs); hullquery.cpp fills and walks it. A class static (PS2
// scAABBtree::TriList): VC6 guards a class static's atexit destructor with a once-flag ($S, 0x6fdff4).
// GLOBAL: LEGORACERS2 0x6fdfd8
scList16 scAABBtree::TriList;

// Inline: these are the bodies of the dynamic initialiser (0x508da0) and the atexit function
// (0x508e10), so neither is annotated.
inline scList16::scList16()
{
	m_capacity = 500;
	cMemorySystem* mm = cMemorySystem::GetMemorySys();
	m_pool = (unsigned int*) mm->GetMemory(m_capacity * 4, "New list of UINT16s.");
	m_end = (unsigned short*) (m_pool + 0xffff); // 0x3fffc bytes past m_pool
	m_unique = 1;
	m_count = 0;
	m_first = 0xffff;
}

inline scList16::~scList16()
{
	if (m_pool) {
		cMemorySystem* mm = cMemorySystem::GetMemorySys();
		mm->FreeMemory(m_pool);
	}
}

// FUNCTION: LEGORACERS2 0x508e50
void scAABBtree::Delete()
{
	if (m_nodes) {
		cMemorySystem* mm = cMemorySystem::GetMemorySys();
		mm->FreeMemory(m_nodes);
	}

	m_mesh.Delete();
	Reset();
}

// FUNCTION: LEGORACERS2 0x508ec0
scAABBtree::~scAABBtree()
{
	Delete();
}

// A flat or solid box from a centre (0x18) and half extents (0x24): bounds, long axes (ratio < 6), corners.
// FUNCTION: LEGORACERS2 0x508ee0
void scAABBtree::GetSubdivisionInfo()
{
	m_min.m_x = m_center.m_x - m_halfExtents.m_x;
	m_min.m_y = m_center.m_y - m_halfExtents.m_y;
	m_min.m_z = m_center.m_z - m_halfExtents.m_z;
	m_max.m_x = m_halfExtents.m_x + m_center.m_x;
	m_max.m_y = m_halfExtents.m_y + m_center.m_y;
	m_max.m_z = m_halfExtents.m_z + m_center.m_z;

	float largest;

	if (m_halfExtents.m_x > m_halfExtents.m_y) {
		largest = m_halfExtents.m_x;
	} else {
		largest = m_halfExtents.m_y;
	}

	if (largest < m_halfExtents.m_z) {
		largest = m_halfExtents.m_z;
	}

	int longX = largest / m_halfExtents.m_x < 6.0f;
	int longY = largest / m_halfExtents.m_y < 6.0f;
	int longZ = largest / m_halfExtents.m_z < 6.0f;

	m_longAxisMask = 0;
	m_unk0x98 = 0;

	if (longX) {
		m_longAxisMask = eLongAxisX;
		m_unk0x98 = 1;
	}

	if (longY) {
		m_longAxisMask |= eLongAxisY;
		m_unk0x98++;
	}

	if (longZ) {
		m_longAxisMask |= eLongAxisZ;
		m_unk0x98++;
	}

	// Each corner is assigned from a vector temporary (stack stores, then int moves). The half extents
	// are read through a reference: the original reloads them for every component (no CSE).
	const Vector& h = m_halfExtents; // UNSURE-REF: reference local reproduces original order; author intent unverified

	switch (m_longAxisMask) {
	case 0:
		return; // orig: case 0 is in the jump table (no `dec eax`)
	case eLongAxisX | eLongAxisY:
		m_numCorners = 4;
		m_corners[0] = Vector(-h.m_x, -h.m_y, 0.0f);
		m_corners[1] = Vector(h.m_x, -h.m_y, 0.0f);
		m_corners[2] = Vector(-h.m_x, h.m_y, 0.0f);
		m_corners[3] = Vector(h.m_x, h.m_y, 0.0f);
		m_flatCorners[0] = sPoint(-h.m_x, -h.m_y);
		m_flatCorners[1] = sPoint(h.m_x, -h.m_y);
		m_flatCorners[2] = sPoint(-h.m_x, h.m_y);
		m_flatCorners[3] = sPoint(h.m_x, h.m_y);
		break;
	case eLongAxisX | eLongAxisZ:
		m_numCorners = 4;
		m_corners[0] = Vector(-h.m_x, 0.0f, -h.m_z);
		m_corners[1] = Vector(h.m_x, 0.0f, -h.m_z);
		m_corners[2] = Vector(-h.m_x, 0.0f, h.m_z);
		m_corners[3] = Vector(h.m_x, 0.0f, h.m_z);
		m_flatCorners[0] = sPoint(-h.m_x, -h.m_z);
		m_flatCorners[1] = sPoint(h.m_x, -h.m_z);
		m_flatCorners[2] = sPoint(-h.m_x, h.m_z);
		m_flatCorners[3] = sPoint(h.m_x, h.m_z);
		break;
	case eLongAxisY | eLongAxisZ:
		m_numCorners = 4;
		m_corners[0] = Vector(0.0f, -h.m_y, -h.m_z);
		m_corners[1] = Vector(0.0f, h.m_y, -h.m_z);
		m_corners[2] = Vector(0.0f, -h.m_y, h.m_z);
		m_corners[3] = Vector(0.0f, h.m_y, h.m_z);
		m_flatCorners[0] = sPoint(-h.m_y, -h.m_z);
		m_flatCorners[1] = sPoint(h.m_y, -h.m_z);
		m_flatCorners[2] = sPoint(-h.m_y, h.m_z);
		m_flatCorners[3] = sPoint(h.m_y, h.m_z);
		break;
	case eLongAxisZ:
	case eLongAxisY:
	case eLongAxisX:
	case eLongAxisX | eLongAxisY | eLongAxisZ:
		m_longAxisMask = eLongAxisX | eLongAxisY | eLongAxisZ;
		m_numCorners = 8;
		m_corners[0] = Vector(-h.m_x, -h.m_y, -h.m_z);
		m_corners[1] = Vector(h.m_x, -h.m_y, -h.m_z);
		m_corners[2] = Vector(-h.m_x, h.m_y, -h.m_z);
		m_corners[3] = Vector(h.m_x, h.m_y, -h.m_z);
		m_corners[4] = Vector(-h.m_x, -h.m_y, h.m_z);
		m_corners[5] = Vector(h.m_x, -h.m_y, h.m_z);
		m_corners[6] = Vector(-h.m_x, h.m_y, h.m_z);
		m_corners[7] = Vector(h.m_x, h.m_y, h.m_z);
		break;
	}
}
