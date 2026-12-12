#include "speedconv.h"
#include "unk679e34.h"

#include "collisiongrid.h"
#include "mobilebody.h"
#include "collisionworld.h"
#include "camera.h"

// Reverses a contact: the contact point moves along the normal by the penetration depth, both
// normals are negated, the two bodies are swapped, and the offset between the bodies' positions
// (p_offset, or computed from the bodies' GetPos, slot 0x14) is added to the point. Checked
// against the disassembly (review Rv3).
static inline void FUN_inline_SwapShapes(sCollisionShape*& p_a, sCollisionShape*& p_b)
{
	sCollisionShape* t = p_a;
	p_a = p_b;
	p_b = t;
}


// GLOBAL: LEGORACERS2 0x679e30
scCollisionManager* pCollisionManager;

// GLOBAL: LEGORACERS2 0x679e34
ciCollisionSystem* pCollisionSystem;

// GLOBAL: LEGORACERS2 0x679e38
scPartitioner* pPartitioner;

// Creates the three singletons the first time one of them is needed.
// FUNCTION: LEGORACERS2 0x4b95e0
void InitCollisionSystem()
{
	if (!pCollisionSystem) {
		pCollisionSystem = new ciCollisionSystem;
	}

	if (!pPartitioner) {
		pPartitioner = new scPartitioner(0x20, Vector(0.0f, 0.0f, 0.0f), 725.0f, 15000, 0x100, 0x80);
	}

	if (!pCollisionManager) {
		pCollisionManager = new scCollisionManager;
	}
}
// FUNCTION: LEGORACERS2 0x4b96f0
void sContact::SwapObjects(const Vector* p_offset, cMobilePhysics* p_a, cMobilePhysics* p_b)
{
	Vector offset;
	if (!p_offset) {
		offset = *p_a->GetPos();
		const Vector* pb = p_b->GetPos();
		offset.m_x = offset.m_x - pb->m_x;
		offset.m_y = offset.m_y - pb->m_y;
		offset.m_z = offset.m_z - pb->m_z;
	}
	else {
		offset = *p_offset;
	}

	float depth = m_unk0x24;
	m_unk0x00.m_x = depth * m_unk0x18.m_x + m_unk0x00.m_x;
	m_unk0x00.m_y = depth * m_unk0x18.m_y + m_unk0x00.m_y;
	m_unk0x00.m_z = depth * m_unk0x18.m_z + m_unk0x00.m_z;
	m_unk0x18.m_x = m_unk0x18.m_x * -1.0f;
	m_unk0x18.m_y = m_unk0x18.m_y * -1.0f;
	m_unk0x18.m_z = m_unk0x18.m_z * -1.0f;
	m_unk0x0c.m_x = m_unk0x0c.m_x * -1.0f;
	m_unk0x0c.m_y = m_unk0x0c.m_y * -1.0f;
	m_unk0x0c.m_z = m_unk0x0c.m_z * -1.0f;
	FUN_inline_SwapShapes(m_shapeA, m_shapeB);
	m_unk0x00.m_x = offset.m_x + m_unk0x00.m_x;
	m_unk0x00.m_y = offset.m_y + m_unk0x00.m_y;
	m_unk0x00.m_z = offset.m_z + m_unk0x00.m_z;
}

// FUNCTION: LEGORACERS2 0x4b97f0
cUnk0x4fa8f0* FUN_004b97f0(cUnk0x4fa8f0* p_buffer)
{
	InitCollisionSystem();
	return pCollisionSystem->FixUpPointersInternal(p_buffer);
}

// FUNCTION: LEGORACERS2 0x4b9810
int FUN_004b9810(int p_a, cAtomPhysics* p_b)
{
	InitCollisionSystem();
	return (int) pCollisionSystem->AddInternal((cCollisionShell*) p_a, p_b);
}

// FUNCTION: LEGORACERS2 0x4b9830
void FUN_004b9830(cCollisionObject* p_body)
{
	InitCollisionSystem();
	pCollisionSystem->DisableObjectInternal(p_body);
}

// FUNCTION: LEGORACERS2 0x4b9850
void FUN_004b9850(int p_a)
{
	pCollisionSystem->EnableObjectInternal((cCollisionObject*) p_a);
}

// FUNCTION: LEGORACERS2 0x4b9870
void FUN_004b9870(int* p_a)
{
	InitCollisionSystem();
	pCollisionSystem->DeleteInternal((cCollisionObject**) p_a);
}

// FUNCTION: LEGORACERS2 0x4b9890
int FUN_004b9890(cUnk0x4fa8f0** p_buffer)
{
	InitCollisionSystem();
	return pCollisionSystem->FreeMemoryInternal(p_buffer);
}

// FUNCTION: LEGORACERS2 0x4b98b0
cUnk0x4fa8f0* FUN_004b98b0(int p_source)
{
	InitCollisionSystem();
	return pCollisionSystem->AddTerrainInternal((cTerrain2*) p_source);
}

// FUNCTION: LEGORACERS2 0x4b98d0
void FUN_004b98d0(cUnk0x4fa8f0** p_shell, int p_a, int p_b, int p_c, int p_d)
{
	InitCollisionSystem();
	pCollisionSystem->GenerateBoundingBoxInternal(p_shell, p_a, p_b, p_c, p_d);
}

// A thiscall method of ciCollisionSystem that ignores this (callers load pCollisionSystem into ecx).
// FUNCTION: LEGORACERS2 0x4b9900
int* ciCollisionSystem::ChangeShell(int* p_out, int p_value)
{
	// The original's early exit keeps its own `ret 8` (the `return 0` block existed when the jump optimiser ran,
	// see notes/vc6_layout.md C): the function returns the pointer. Callers ignore the value.
	if (!p_out) {
		return 0;
	}
	*p_out = p_value;
	return p_out;
}
