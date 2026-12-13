#include "maths.h"
#include "collisionworld.h"

#include "memmanager.h"

// Compilation unit 0x4f5120 - 0x4f5480. 0x4f5120 (jmp thunk) / 0x4f5130: compiler-generated
// dynamic initialiser of this unit's copy of DOUBLE_PI (0x6e4e78), from maths.h. Not annotated.

// FUNCTION: LEGORACERS2 0x4f5140
scInfoList::scInfoList(scNodeBuffer* p_pool) : scListPtr(p_pool, 0)
{
}

// FUNCTION: LEGORACERS2 0x4f5160
int scInfoList::AddInfo(scPartitionerInfo* p_item)
{
	return IndexOf(scListPtr::Add(p_item));
}

// FUNCTION: LEGORACERS2 0x4f5180
int scInfoList::Remove(scPartitionerInfo* p_item)
{
	scListPtr::Remove((int) p_item);
	return -1;
}

// FUNCTION: LEGORACERS2 0x4f5190
scPartitionerInfo* scInfoList::GetInfo(int p_index)
{
	return (scPartitionerInfo*) GetData(p_index);
}

// FUNCTION: LEGORACERS2 0x4f51a0
cCollisionObject* scInfoList::FUN_004f51a0(int p_index)
{
	return GetInfo(p_index)->m_body;
}

// FUNCTION: LEGORACERS2 0x4f51b0
scPartitioner::scPartitioner(int p_a, const Vector& p_b, float p_c, int p_poolSize, int p_d, int p_unused)
{
	m_unk0x0c = new scNodeBuffer(p_poolSize);
	m_unk0x08 = new scInfoList(m_unk0x0c);
	m_unk0x00 = new scPartitionerStatic(p_a, p_b, p_c, p_d, m_unk0x0c);
	m_unk0x04 = new scPartitionerMobile(0x200, m_unk0x0c, m_unk0x08);
}

// FUNCTION: LEGORACERS2 0x4f5260
int scPartitioner::AddStatic(scPartitionerInfo* p_item)
{
	int handle = m_unk0x08->AddInfo(p_item);
	if (handle != -1) {
		m_unk0x00->Add(p_item);
	}

	return handle;
}

// FUNCTION: LEGORACERS2 0x4f5290
int scPartitioner::AddMobile(scPartitionerInfo* p_item)
{
	int handle = m_unk0x08->AddInfo(p_item);
	if (handle != -1) {
		scPartitionerMobile* other = m_unk0x04;
		other->m_x.Add(p_item);
		other->m_z.Add(p_item);
	}

	return handle;
}

// FUNCTION: LEGORACERS2 0x4f52d0
int scPartitioner::RemoveStatic(scPartitionerInfo* p_item)
{
	m_unk0x00->Remove(p_item);
	return m_unk0x08->Remove(p_item);
}

// FUNCTION: LEGORACERS2 0x4f52f0
int scPartitioner::RemoveMobile(scPartitionerInfo* p_item)
{
	scPartitionerMobile* other = m_unk0x04;

	if (p_item->m_nodeX) {
		other->m_x.RemoveEntry(p_item->m_nodeX);
	}

	if (p_item->m_nodeZ) {
		other->m_z.RemoveEntry(p_item->m_nodeZ);
	}

	return m_unk0x08->Remove(p_item);
}

// FUNCTION: LEGORACERS2 0x4f5330
void scPartitioner::UpdateStatic(scPartitionerInfo* p_item)
{
	m_unk0x00->Move(p_item);
}

// FUNCTION: LEGORACERS2 0x4f5340
void scPartitioner::UpdateMobile(scPartitionerInfo* p_item)
{
	scPartitionerMobile* other = m_unk0x04;
	other->m_x.Update(p_item->m_nodeX);
	other->m_z.Update(p_item->m_nodeZ);
}

// FUNCTION: LEGORACERS2 0x4f5370
void scPartitioner::Intersect()
{
	pCollisionManager->m_count = 0;
	m_unk0x00->Intersect(m_unk0x04);
	m_unk0x04->Update();
}

// FUNCTION: LEGORACERS2 0x4f53a0
int scPartitioner::GetClosestMobiles(const Vector& p_centre, float p_radius, void* p_a)
{
	scPartitionerInfo volume(p_centre, p_radius);
	int result = m_unk0x04->GetMobilesInArea(&volume, (sCollisionShape**) p_a);
	return result;
}

// FUNCTION: LEGORACERS2 0x4f53e0
int scPartitioner::RayIntersect(const Vector& p_start, const Vector& p_end, sUnk0x4f53e0& p_result)
{
	scPartitionerInfo volume(p_start, p_end);
	Vector dir = p_end;
	dir.m_x -= p_start.m_x;
	dir.m_y -= p_start.m_y;
	dir.m_z -= p_start.m_z;
	p_result.m_unk0x24 = 1.0f;
	int hitMobile = m_unk0x04->RayIntersect(&volume, p_start, dir, *(sUnk0x4d81b0*) &p_result);
	int hitStatic = m_unk0x00->RayIntersect(&volume, &p_start, &dir, &p_result);
	return hitMobile | hitStatic;
}
