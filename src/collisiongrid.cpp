// One compilation unit (0x508490 - 0x508d70): the collision grid and the contact buffer. It opens
// with the compiler-generated dynamic initialiser of maths.h's DOUBLE_PI (0x508490 jmp -> 0x5084a0,
// this unit's copy at 0x6fdfc8, pi at 0x5375dc), so the unit includes maths.h first.
#include "maths.h"
#include "collisiongrid.h"
#include "collisionworld.h"

#include "memmanager.h"

// NECESSARY names (original names unknown; suffixes chosen for the hash walk): the .bss variables below sit in the original's address order only when their
// identifier hash buckets ascend (rule D10); the GLOBAL annotations carry the real addresses.
// Bodies already handed to the callback by FUN_005088f0's grid walk.
// GLOBAL: LEGORACERS2 0x6fd5bc
cCollisionObject* g_unk0x6fd5bc46[0x80];

// GLOBAL: LEGORACERS2 0x6fd7bc
Vector* g_unk0x6fd7bcnz;

// GLOBAL: LEGORACERS2 0x6fd7c0
int g_unk0x6fd7c00a;

// Entry indices already seen by FUN_00508520.
// GLOBAL: LEGORACERS2 0x6fd7c4
int g_unk0x6fd7c40w[0x200];

// GLOBAL: LEGORACERS2 0x6fdfc4
Vector* g_unk0x6fdfc49y;

// GLOBAL: LEGORACERS2 0x6fdfcc
void* g_unk0x6fdfcc0;

// GLOBAL: LEGORACERS2 0x6fdfd0
scPartitionerStatic* g_unk0x6fdfd00v;

// GLOBAL: LEGORACERS2 0x54c100
cCollisionObject** g_unk0x54c100 = g_unk0x6fd5bc46;

// GLOBAL: LEGORACERS2 0x54c104
cCollisionObject** g_unk0x54c104 = g_unk0x6fd5bc46 + 0x80;

// Set around the FUN_004f96a0 call in scCollisionManager::Intersect; defined elsewhere.
extern Vector* g_unk0x6ff034;
extern Vector* g_unk0x6ff038;
extern cCollisionObject* g_unk0x6ff03c;
extern cCollisionObject* g_unk0x6ff040;

// Converts with the FPU's current rounding mode (the same helper as in flare.h; hand-written
// fistp, which is why the callers have an ebp frame).
inline int FUN_inline_GridFloatToInt(float p_f)
{
	int i;
	__asm fld p_f
	__asm fistp i
	return i;
}

// FUNCTION: LEGORACERS2 0x5084b0
sGridCell::sGridCell()
{
	m_head = 0;
}

// FUNCTION: LEGORACERS2 0x5084c0
void sGridCell::Add(scPartitionerInfo* p_entry, scNodeBuffer* p_pool)
{
	m_head = p_pool->New((int) p_entry, m_head);
}

// FUNCTION: LEGORACERS2 0x5084e0
void sGridCell::Remove(scPartitionerInfo* p_entry, scNodeBuffer* p_pool)
{
	p_pool->Remove((int) p_entry, &m_head);
}

// FUNCTION: LEGORACERS2 0x508500
sGridCell* scPartitionerStatic::GetVoxel(int p_x, int p_z)
{
	return &m_cellArr[(p_z << m_shift) + p_x];
}

// FUNCTION: LEGORACERS2 0x508520
void scPartitionerStatic::FUN_00508520(scPartitionerInfo* p_entry)
{
	cCollisionObject* body = p_entry->m_body;
	float inv = m_invCellSize;
	int cells = m_cells;
	int seen = 0;

	p_entry->m_cellX0 = FUN_inline_GridFloatToInt((p_entry->m_minX - m_origin.m_x) * inv - 0.5f);
	p_entry->m_cellZ0 = FUN_inline_GridFloatToInt((p_entry->m_minZ - m_origin.m_z) * inv - 0.5f);
	p_entry->m_cellX1 = FUN_inline_GridFloatToInt((p_entry->m_maxX - m_origin.m_x) * inv + 0.5f);
	p_entry->m_cellZ1 = FUN_inline_GridFloatToInt((p_entry->m_maxZ - m_origin.m_z) * inv + 0.5f);

	if (p_entry->m_cellX0 < 0) {
		p_entry->m_cellX0 = 0;
	}

	if (p_entry->m_cellZ0 < 0) {
		p_entry->m_cellZ0 = 0;
	}

	if (p_entry->m_cellX1 >= cells) {
		p_entry->m_cellX1 = cells - 1;
	}

	if (p_entry->m_cellZ1 >= cells) {
		p_entry->m_cellZ1 = cells - 1;
	}

	int xEnd = p_entry->m_cellX1;
	int zStart = p_entry->m_cellZ0;
	int zEnd = p_entry->m_cellZ1;

	for (int x = p_entry->m_cellX0; x < xEnd; x++) {
		for (int z = zStart; z < zEnd; z++) {
			for (scNodePtr* node = GetVoxel(x, z)->m_head; node; node = node->m_next) {
				scPartitionerInfo* other = (scPartitionerInfo*) node->m_data;
				int index = other->m_index;
				int* slot = g_unk0x6fd7c40w;
				int i = seen;

				while (i > 0 && *slot != index) {
					i--;
					slot++;
				}

				if (i == 0) {
					seen++;
					*slot = index;
					if (seen >= 0x200) {
						return;
					}

					pCollisionManager->Intersect(body, other->m_body);
				}
			}
		}
	}
}

// FUNCTION: LEGORACERS2 0x508690
scPartitionerStatic::scPartitionerStatic(int p_cells, const Vector* p_center, float p_halfSize, int p_unused, scNodeBuffer* p_pool)
{
	m_cells = p_cells;
	m_size = p_halfSize + p_halfSize;
	m_invCellSize = p_cells / m_size;
	m_origin = *p_center;
	m_origin.m_x -= p_halfSize;
	m_origin.m_z -= p_halfSize;
	m_shift = FindPowerOfTwo(p_cells);
	m_pool = p_pool;
	m_cellArr = new sGridCell[m_cells * m_cells];
}

// FUNCTION: LEGORACERS2 0x508740
void scPartitionerStatic::Add(scPartitionerInfo* p_entry)
{
	int cells = m_cells;
	float inv = m_invCellSize;

	p_entry->m_cellX0 = FUN_inline_GridFloatToInt((p_entry->m_minX - m_origin.m_x) * inv - 0.5f);
	p_entry->m_cellZ0 = FUN_inline_GridFloatToInt((p_entry->m_minZ - m_origin.m_z) * inv - 0.5f);
	p_entry->m_cellX1 = FUN_inline_GridFloatToInt((p_entry->m_maxX - m_origin.m_x) * inv + 0.5f);
	p_entry->m_cellZ1 = FUN_inline_GridFloatToInt((p_entry->m_maxZ - m_origin.m_z) * inv + 0.5f);

	if (p_entry->m_cellX0 < 0) {
		p_entry->m_cellX0 = 0;
	}

	if (p_entry->m_cellZ0 < 0) {
		p_entry->m_cellZ0 = 0;
	}

	if (p_entry->m_cellX1 >= cells) {
		p_entry->m_cellX1 = cells - 1;
	}

	if (p_entry->m_cellZ1 >= cells) {
		p_entry->m_cellZ1 = cells - 1;
	}

	for (int x = p_entry->m_cellX0; x < p_entry->m_cellX1; x++) {
		for (int z = p_entry->m_cellZ0; z < p_entry->m_cellZ1; z++) {
			sGridCell* cell = GetVoxel(x, z);
			cell->Add(p_entry, m_pool);
		}
	}
}

// FUNCTION: LEGORACERS2 0x508840
void scPartitionerStatic::Remove(scPartitionerInfo* p_entry)
{
	for (int x = p_entry->m_cellX0; x < p_entry->m_cellX1; x++) {
		for (int z = p_entry->m_cellZ0; z < p_entry->m_cellZ1; z++) {
			sGridCell* cell = GetVoxel(x, z);
			cell->Remove(p_entry, m_pool);
		}
	}
}

// FUNCTION: LEGORACERS2 0x508890
void scPartitionerStatic::Move(scPartitionerInfo* p_entry)
{
	Remove(p_entry);
	Add(p_entry);
}

// FUNCTION: LEGORACERS2 0x5088b0
void scPartitionerStatic::FUN_005088b0(scPartitionerMobile* p_broadPhase)
{
	for (scNodePtr* node = p_broadPhase->m_x.m_head; node; node = node->m_next) {
		scPartitionerInfo* entry = (scPartitionerInfo*) node->m_data;
		int type = entry->m_type;

		if (type != -1 && type != -2 && type != -3) {
			FUN_00508520(entry);
		}
	}
}

// FUNCTION: LEGORACERS2 0x5088f0
int scPartitionerStatic::FUN_005088f0(scPartitionerInfo* p_unused, Vector* p_from, Vector* p_to, void* p_c)
{
	g_unk0x6fdfd00v = this;
	g_unk0x6fdfc49y = p_from;
	g_unk0x6fd7bcnz = p_to;
	g_unk0x6fdfcc0 = p_c;
	g_unk0x6fd7c00a = 0;
	g_unk0x54c100 = g_unk0x6fd5bc46;
	g_unk0x54c104 = g_unk0x6fd5bc46 + 0x80;

	FUN_004f8da0(
		p_from->m_x,
		p_from->m_z,
		p_to->m_x,
		p_to->m_z,
		m_origin.m_x,
		m_origin.m_z,
		m_size,
		m_size,
		m_cells,
		m_cells,
		ProcessRayVoxel
	);

	return g_unk0x6fd7c00a;
}

inline cCollisionObject** FUN_inline_FindBody(cCollisionObject** p_begin, cCollisionObject** p_end, cCollisionObject* p_body)
{
	for (; p_begin != p_end; p_begin++) {
		if (*p_begin == p_body) {
			return p_begin;
		}
	}

	return 0;
}

// FUNCTION: LEGORACERS2 0x508970
int ProcessRayVoxel(int p_x, int p_z)
{
	for (scNodePtr* node = g_unk0x6fdfd00v->GetVoxel(p_x, p_z)->m_head; node; node = node->m_next) {
		cCollisionObject* body = ((scPartitionerInfo*) node->m_data)->m_body;

		if (FUN_inline_FindBody(g_unk0x6fd5bc46, g_unk0x54c100, body)) {
			continue;
		}

		if (g_unk0x54c100 == g_unk0x54c104) {
			return 0;
		}

		*g_unk0x54c100 = body;
		g_unk0x54c100++;

		if (body->RayIntersect((const Vector*) g_unk0x6fdfc49y, (const Vector*) g_unk0x6fd7bcnz, (sUnk0x4d81b0*) g_unk0x6fdfcc0)) {
			g_unk0x6fd7c00a = 1;
		}
	}

	return 1;
}

// FUNCTION: LEGORACERS2 0x508a10
int scCollisionManager::Intersect(cCollisionObject* p_objA, cCollisionObject* p_objB)
{
	m_a = p_objA;
	m_b = p_objB;
	m_unk0x4c6c = 0;

	if (p_objA->m_unk0x3c.m_type == -3 || p_objB->m_unk0x3c.m_type == -3) {
		sContact* contact = &m_contacts[m_count];
		Vector up;

		up.m_x = 0.0f;
		up.m_y = 1.0f;
		up.m_z = 0.0f;
		contact->m_unk0x0c = up;
		up.m_x = 0.0f;
		up.m_y = 1.0f;
		up.m_z = 0.0f;
		contact->m_unk0x18 = up;
		up.m_x = 0.0f;
		up.m_y = 0.0f;
		up.m_z = 0.0f;
		contact->m_unk0x00 = up;
		contact->m_unk0x24 = 0.0f;
		contact->m_shapeA = p_objA->FUN_inline_GetShape();
		contact->m_shapeB = p_objB->FUN_inline_GetShape();

		if (m_count < 0xff) {
			m_count++;
		}

		return 1;
	}

	if (p_objA->m_priority < p_objB->m_priority) {
		m_a = p_objB;
		m_b = p_objA;
	}

	cUnk0x4f50e0* placementA = &m_a->m_placement;
	cUnk0x4f50e0* placementB = &m_b->m_placement;
	cUnk0x4f50e0* rel = &m_rel;
	rel->m_pos.m_x = placementB->m_pos.m_x - placementA->m_pos.m_x;
	rel->m_pos.m_y = placementB->m_pos.m_y - placementA->m_pos.m_y;
	rel->m_pos.m_z = placementB->m_pos.m_z - placementA->m_pos.m_z;
	rel->m_pos.TransposedMatMul(placementA->m_rot);
	rel->m_rot.GetMatMulTransposedFirst(placementA->m_rot, placementB->m_rot);

	int first = m_count;
	scShape* shapeA = &m_a->m_model->m_unk0x04;
	scShape* shapeB = &m_b->m_model->m_unk0x04;

	if (m_b->m_unk0x88 & 0x80000000) {
		if (!ShapeBoxRayIntersect(shapeA, shapeB->m_unk0x0c)) {
			return 0;
		}
	}
	else {
		g_unk0x6ff03c = m_a;
		g_unk0x6ff040 = m_b;
		g_unk0x6ff034 = &m_a->m_placement.m_pos;
		g_unk0x6ff038 = &m_b->m_placement.m_pos;
		int result = shapeA->FUN_004f96a0(shapeB);
		g_unk0x6ff03c = 0;
		g_unk0x6ff040 = 0;

		if (!result) {
			return 0;
		}
	}

	cUnk0x4f50e0 unused;

	for (int i = first; i < m_count; i++) {
		sContact* contact = &m_contacts[i];
		contact->m_shapeA = m_a->FUN_inline_GetShape();
		contact->m_shapeB = m_b->FUN_inline_GetShape();
		contact->m_unk0x0c.FUN_004a4e00(m_a->m_placement.m_rot);
		contact->m_unk0x18.FUN_004a4e00(m_a->m_placement.m_rot);
		contact->m_unk0x00.FUN_004a4e00(m_a->m_placement.m_rot);
	}

	return 1;
}

// FUNCTION: LEGORACERS2 0x508ca0
int scCollisionManager::ShapeBoxRayIntersect(scShape* p_shape, scOBox* p_template)
{
	if (m_count >= 0xff) {
		return 0;
	}

	sContact* out = &m_contacts[m_count];
	scCollisionManager* buffer = pCollisionManager;
	scOBox box = *p_template;
	cUnk0x4f50e0* xf = &buffer->m_rel;

	box.m_centre.FUN_004a4e00(xf->m_rot);
	box.m_centre.m_x += xf->m_pos.m_x;
	box.m_centre.m_y += xf->m_pos.m_y;
	box.m_centre.m_z += xf->m_pos.m_z;
	box.m_axis[0].FUN_004a4e00(xf->m_rot);
	box.m_axis[1].FUN_004a4e00(xf->m_rot);
	box.m_axis[2].FUN_004a4e00(xf->m_rot);

	if (!p_shape->ShapeBoxRayIntersect(&box, out)) {
		return 0;
	}

	m_count++;
	return 1;
}

// GLOBAL: LEGORACERS2 0x6ff034
Vector* g_unk0x6ff034;

// GLOBAL: LEGORACERS2 0x6ff038
Vector* g_unk0x6ff038;

// GLOBAL: LEGORACERS2 0x6ff03c
cCollisionObject* g_unk0x6ff03c;

// GLOBAL: LEGORACERS2 0x6ff040
cCollisionObject* g_unk0x6ff040;
