#include "modelinstance.h"
#include "objectlist.h"

// Object drawing: cObject's model instance and the per-frame draw of the object list.
// The unit's maths.h 2 pi initialiser is at 0x4aa3f0 / 0x4aa400 (compiler-generated); it ends
// before the debug output unit at 0x4ab280.

// Defined in objectlist.cpp.
extern cObject** g_objectList;
extern int g_objectCount;
extern int g_physicalCount;
extern cObject** g_physicalList;

// Physical part of an object (cUnk0x54 in stubs.h), with the slot types used here.
class cUnk0x54View {
public:
	virtual void VTable0x00() = 0;
	virtual void VTable0x04() = 0;
	virtual void VTable0x08() = 0;
	virtual void VTable0x0c() = 0;
	virtual void VTable0x10() = 0;
	virtual sVec3* VTable0x14() = 0; // position
	virtual void VTable0x18() = 0;
	virtual sQuat* VTable0x1c() = 0; // rotation
	virtual void VTable0x20() = 0;
	virtual void VTable0x24() = 0;
	virtual void VTable0x28() = 0;
	virtual void VTable0x2c() = 0;
	virtual void VTable0x30() = 0;
	virtual void VTable0x34() = 0;
	virtual void VTable0x38() = 0;
	virtual void VTable0x3c() = 0;
	virtual void VTable0x40() = 0;
	virtual void VTable0x44(sVec3* p_pos, sQuat* p_rot) = 0; // previous position and rotation
};

// Map of g_unk0x67bafc: 2-bit cells per object (value 2 = hidden).
struct sUnk0x67bafcRow {
	unsigned char* m_cells; // 0x00
	int m_unk0x04;          // 0x04
};

class cUnk0x67bafc {
public:
	char m_unk0x00[0xb0];        // 0x00
	sUnk0x67bafcRow* m_unk0xb0;  // 0xb0
};

extern cUnk0x67bafc* g_unk0x67bafc;

// Category 3 objects (racers?) have this field.
struct sUnk0x1cc {
	char m_unk0x00[0x1cc]; // 0x00
	int m_unk0x1cc;        // 0x1cc
};

// FUNCTION: LEGORACERS2 0x4aa410
void cObject::FUN_004aa410(char* p_a, float* p_b, float* p_c, int p_d)
{
	m_unk0x48 = new cUnk0x48(this, *(sFileName*) p_a, *(sVec3*) p_b, *(sQuat*) p_c, p_d);
}

// FUNCTION: LEGORACERS2 0x4aa530
void cObject::FUN_004aa530()
{
	if (m_unk0x48) {
		delete m_unk0x48;
	}
}

// FUNCTION: LEGORACERS2 0x4aa540
int cObject::FUN_004aa540()
{
	float dist = g_unk0x679ef0->FUN_004ba370(&m_unk0x48->m_pos);
	m_unk0x48->m_dist = dist;

	if (m_unk0x50 + dist <= 0.1f) {
		return 0;
	}

	float d = dist - m_unk0x50;
	if (!(d < cUnk0x48::g_unk0x549c7c * m_unk0x48->m_far)) {
		return 0;
	}

	if (!g_unk0x679ef0->m_frustum.FUN_004aa730(&m_unk0x48->m_pos, m_unk0x50)) {
		return 0;
	}

	cUnk0x67bafc* map = g_unk0x67bafc;
	if (map) {
		VTable0x4c((int) map);
		int row = (char) m_unk0x4c;
		if (row >= 0 && ((map->m_unk0xb0[row].m_cells[(short) m_unk0x4e] >> m_unk0x4d) & 3) == 2) {
			return 0;
		}
	}

	sModelBounds* bounds = m_unk0x48->m_bounds;
	if (bounds) {
		float radius = bounds->m_radius;
		if (!g_unk0x679ef0->m_frustum.FUN_004aa730(&bounds->m_centre, radius)) {
			return 0;
		}

		if (!bounds->m_unk0x60) {
			int outside = -1;
			for (sVec3* corner = bounds->m_corners; corner != (sVec3*) &bounds->m_unk0x60; corner++) {
				outside &= g_unk0x679ef0->m_frustum.FUN_inline_Outcode(corner);
			}

			if (outside) {
				return 0;
			}
		}
	}

	if (cUnk0x48::g_unk0x549c7c * m_unk0x48->m_near >= d) {
		m_unk0x48->m_fade = 0;
	}
	else {
		m_unk0x48->m_fade = (d - m_unk0x48->m_near) * m_unk0x48->m_unk0xc4;
	}

	return 1;
}

// FUNCTION: LEGORACERS2 0x4aa730
int cFrustum::FUN_004aa730(const sVec3* p_pos, float p_radius)
{
	p_radius = -p_radius;
	for (sVec3* normal = m_normals; normal < m_normalsEnd; normal++) {
		sVec3* point = normal + 6;
		if ((p_pos->m_z - point->m_z) * normal->m_z +
				((p_pos->m_y - point->m_y) * normal->m_y + (p_pos->m_x - point->m_x) * normal->m_x) <=
			p_radius) {
			return 0;
		}
	}

	return 1;
}

// FUNCTION: LEGORACERS2 0x4aa790
void cObject::VTable0x30()
{
	if (m_unk0x48 && FUN_004aa540()) {
		m_unk0x48->FUN_004a9bd0();
	}
}

// FUNCTION: LEGORACERS2 0x4aa7b0
void cObjectList::FUN_004aa7b0(float p_dt)
{
	sVec3 pos;
	sVec3 lerpPos;
	sQuat rot;
	sQuat lerpRot;
	int still = 0;

	if (p_dt == 0.0f) {
		still = 1;
	}

	cObject** list = g_physicalList;
	unsigned int count = g_physicalCount;

	for (unsigned int i = 0; i < count; i++) {
		cObject* object = list[i];
		cUnk0x54View* phys = (cUnk0x54View*) object->m_unk0x54;

		if (phys && !(((object->m_flags >> 1) & 8) | (object->m_flags & 8))) {
			phys->VTable0x44(&pos, &rot);

			if (object->m_flags & 0x2000000) {
				if (object->m_flags & 0x2000000) {
					object->m_flags &= ~0x2000000;
				}

				object->FUN_004a3010((int) phys->VTable0x14(), (int) phys->VTable0x1c());
				phys->VTable0x40();
			}
			else if (still) {
				object->FUN_004a3010((int) phys->VTable0x14(), (int) phys->VTable0x1c());
			}
			else {
				lerpPos.FUN_004a4ce0(pos, *phys->VTable0x14(), p_dt);
				lerpRot.FUN_004a5780(rot, *phys->VTable0x1c(), p_dt);
				object->FUN_004a3010((int) &lerpPos, (int) &lerpRot);
			}
		}
	}
}

// Draws all objects ("Begin Rendering", "Rendering Time"); 2264 bytes, not decompiled yet.
// STUB: LEGORACERS2 0x4aa8e0
void cObjectList::FUN_004aa8e0(float p_dt)
{
}

// FUNCTION: LEGORACERS2 0x4ab1c0
int cObjectList::FUN_004ab1c0()
{
	int n = 0;

	for (unsigned int i = 0; i < g_objectCount; i++) {
		cObject* object = g_objectList[i];

		if ((int) (object->m_type.m_id & 0xffffff00) < 0x300) {
			continue;
		}

		if ((int) (object->m_type.m_id & 0xffffff00) != 0x300) {
			break;
		}

		if (!(object->m_flags & 1) && ((sUnk0x1cc*) object)->m_unk0x1cc) {
			n++;
		}
	}

	return n;
}

// FUNCTION: LEGORACERS2 0x4ab220
cObject* cObjectList::FUN_004ab220(int p_index)
{
	int n = 0;

	for (unsigned int i = 0; i < g_objectCount; i++) {
		cObject* object = g_objectList[i];

		if ((int) (object->m_type.m_id & 0xffffff00) >= 0x300) {
			if ((object->m_type.m_id & 0xffffff00) != 0x300) {
				break;
			}

			if (!(object->m_flags & 1) && ((sUnk0x1cc*) object)->m_unk0x1cc) {
				if (n == p_index) {
					return object;
				}

				n++;
			}
		}
	}

	return 0;
}
