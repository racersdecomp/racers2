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
	m_Capacity = 500;
	cMemorySystem* mm = cMemorySystem::GetMemorySys();
	m_pPool = (unsigned int*) mm->GetMemory(m_Capacity * 4, "New list of UINT16s.");
	m_pEnd = (unsigned short*) (m_pPool + 0xffff); // 0x3fffc bytes past m_pool
	m_Unique = 1;
	m_Count = 0;
	m_First = 0xffff;
}

inline scList16::~scList16()
{
	if (m_pPool) {
		cMemorySystem* mm = cMemorySystem::GetMemorySys();
		mm->FreeMemory(m_pPool);
	}
}

// FUNCTION: LEGORACERS2 0x508e50
void scAABBtree::Delete()
{
	if (m_pNodes) {
		cMemorySystem* mm = cMemorySystem::GetMemorySys();
		mm->FreeMemory(m_pNodes);
	}

	m_Mesh.Delete();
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
	m_Min.m_x = m_Box.m_Center.m_x - m_Box.m_HalfExtents.m_x;
	m_Min.m_y = m_Box.m_Center.m_y - m_Box.m_HalfExtents.m_y;
	m_Min.m_z = m_Box.m_Center.m_z - m_Box.m_HalfExtents.m_z;
	m_Max.m_x = m_Box.m_HalfExtents.m_x + m_Box.m_Center.m_x;
	m_Max.m_y = m_Box.m_HalfExtents.m_y + m_Box.m_Center.m_y;
	m_Max.m_z = m_Box.m_HalfExtents.m_z + m_Box.m_Center.m_z;

	float largest;

	if (m_Box.m_HalfExtents.m_x > m_Box.m_HalfExtents.m_y) {
		largest = m_Box.m_HalfExtents.m_x;
	} else {
		largest = m_Box.m_HalfExtents.m_y;
	}

	if (largest < m_Box.m_HalfExtents.m_z) {
		largest = m_Box.m_HalfExtents.m_z;
	}

	int longX = largest / m_Box.m_HalfExtents.m_x < 6.0f;
	int longY = largest / m_Box.m_HalfExtents.m_y < 6.0f;
	int longZ = largest / m_Box.m_HalfExtents.m_z < 6.0f;

	m_LongAxisMask = 0;
	m_unk0x98 = 0;

	if (longX) {
		m_LongAxisMask = eLongAxisX;
		m_unk0x98 = 1;
	}

	if (longY) {
		m_LongAxisMask |= eLongAxisY;
		m_unk0x98++;
	}

	if (longZ) {
		m_LongAxisMask |= eLongAxisZ;
		m_unk0x98++;
	}

	// Each corner is assigned from a vector temporary (stack stores, then int moves). The half extents
	// are read through a reference: the original reloads them for every component (no CSE).
	const Vector& h = m_Box.m_HalfExtents; // UNSURE-REF: reference local reproduces original order; author intent unverified

	switch (m_LongAxisMask) {
	case 0:
		return; // orig: case 0 is in the jump table (no `dec eax`)
	case eLongAxisX | eLongAxisY:
		m_numCorners = 4;
		m_Corners[0] = Vector(-h.m_x, -h.m_y, 0.0f);
		m_Corners[1] = Vector(h.m_x, -h.m_y, 0.0f);
		m_Corners[2] = Vector(-h.m_x, h.m_y, 0.0f);
		m_Corners[3] = Vector(h.m_x, h.m_y, 0.0f);
		m_FlatCorners[0] = scFlatCorner(-h.m_x, -h.m_y);
		m_FlatCorners[1] = scFlatCorner(h.m_x, -h.m_y);
		m_FlatCorners[2] = scFlatCorner(-h.m_x, h.m_y);
		m_FlatCorners[3] = scFlatCorner(h.m_x, h.m_y);
		break;
	case eLongAxisX | eLongAxisZ:
		m_numCorners = 4;
		m_Corners[0] = Vector(-h.m_x, 0.0f, -h.m_z);
		m_Corners[1] = Vector(h.m_x, 0.0f, -h.m_z);
		m_Corners[2] = Vector(-h.m_x, 0.0f, h.m_z);
		m_Corners[3] = Vector(h.m_x, 0.0f, h.m_z);
		m_FlatCorners[0] = scFlatCorner(-h.m_x, -h.m_z);
		m_FlatCorners[1] = scFlatCorner(h.m_x, -h.m_z);
		m_FlatCorners[2] = scFlatCorner(-h.m_x, h.m_z);
		m_FlatCorners[3] = scFlatCorner(h.m_x, h.m_z);
		break;
	case eLongAxisY | eLongAxisZ:
		m_numCorners = 4;
		m_Corners[0] = Vector(0.0f, -h.m_y, -h.m_z);
		m_Corners[1] = Vector(0.0f, h.m_y, -h.m_z);
		m_Corners[2] = Vector(0.0f, -h.m_y, h.m_z);
		m_Corners[3] = Vector(0.0f, h.m_y, h.m_z);
		m_FlatCorners[0] = scFlatCorner(-h.m_y, -h.m_z);
		m_FlatCorners[1] = scFlatCorner(h.m_y, -h.m_z);
		m_FlatCorners[2] = scFlatCorner(-h.m_y, h.m_z);
		m_FlatCorners[3] = scFlatCorner(h.m_y, h.m_z);
		break;
	case eLongAxisZ:
	case eLongAxisY:
	case eLongAxisX:
	case eLongAxisX | eLongAxisY | eLongAxisZ:
		m_LongAxisMask = eLongAxisX | eLongAxisY | eLongAxisZ;
		m_numCorners = 8;
		m_Corners[0] = Vector(-h.m_x, -h.m_y, -h.m_z);
		m_Corners[1] = Vector(h.m_x, -h.m_y, -h.m_z);
		m_Corners[2] = Vector(-h.m_x, h.m_y, -h.m_z);
		m_Corners[3] = Vector(h.m_x, h.m_y, -h.m_z);
		m_Corners[4] = Vector(-h.m_x, -h.m_y, h.m_z);
		m_Corners[5] = Vector(h.m_x, -h.m_y, h.m_z);
		m_Corners[6] = Vector(-h.m_x, h.m_y, h.m_z);
		m_Corners[7] = Vector(h.m_x, h.m_y, h.m_z);
		break;
	}
}
