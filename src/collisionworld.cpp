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
cCollisionObject* scInfoList::GetCollisionObject(int p_index)
{
	return GetInfo(p_index)->m_pBody;
}

// FUNCTION: LEGORACERS2 0x4f51b0
scPartitioner::scPartitioner(int p_a, const Vector& p_b, float p_c, int p_poolSize, int p_d, int p_unused)
{
	m_pNodeBuffer = new scNodeBuffer(p_poolSize);
	m_pInfoList = new scInfoList(m_pNodeBuffer);
	m_pStatic = new scPartitionerStatic(p_a, p_b, p_c, p_d, m_pNodeBuffer);
	m_pMobile = new scPartitionerMobile(0x200, m_pNodeBuffer, m_pInfoList);
}

// FUNCTION: LEGORACERS2 0x4f5260
int scPartitioner::AddStatic(scPartitionerInfo* p_item)
{
	int handle = m_pInfoList->AddInfo(p_item);
	if (handle != -1) {
		m_pStatic->Add(p_item);
	}

	return handle;
}

// FUNCTION: LEGORACERS2 0x4f5290
int scPartitioner::AddMobile(scPartitionerInfo* p_item)
{
	int handle = m_pInfoList->AddInfo(p_item);
	if (handle != -1) {
		scPartitionerMobile* other = m_pMobile;
		other->m_X.Add(p_item);
		other->m_Z.Add(p_item);
	}

	return handle;
}

// FUNCTION: LEGORACERS2 0x4f52d0
int scPartitioner::RemoveStatic(scPartitionerInfo* p_item)
{
	m_pStatic->Remove(p_item);
	return m_pInfoList->Remove(p_item);
}

// FUNCTION: LEGORACERS2 0x4f52f0
int scPartitioner::RemoveMobile(scPartitionerInfo* p_item)
{
	scPartitionerMobile* other = m_pMobile;

	if (p_item->m_pNodeX) {
		other->m_X.Remove(p_item->m_pNodeX);
	}

	if (p_item->m_pNodeZ) {
		other->m_Z.Remove(p_item->m_pNodeZ);
	}

	return m_pInfoList->Remove(p_item);
}

// FUNCTION: LEGORACERS2 0x4f5330
void scPartitioner::UpdateStatic(scPartitionerInfo* p_item)
{
	m_pStatic->Move(p_item);
}

// FUNCTION: LEGORACERS2 0x4f5340
void scPartitioner::UpdateMobile(scPartitionerInfo* p_item)
{
	scPartitionerMobile* other = m_pMobile;
	other->m_X.Update(p_item->m_pNodeX);
	other->m_Z.Update(p_item->m_pNodeZ);
}

// FUNCTION: LEGORACERS2 0x4f5370
void scPartitioner::Intersect()
{
	pCollisionManager->m_Count = 0;
	m_pStatic->Intersect(m_pMobile);
	m_pMobile->Update();
}

// FUNCTION: LEGORACERS2 0x4f53a0
int scPartitioner::GetClosestMobiles(const Vector& p_centre, float p_radius, void* p_a)
{
	scPartitionerInfo volume(p_centre, p_radius);
	int result = m_pMobile->GetMobilesInArea(&volume, (cAtomPhysics**) p_a);
	return result;
}

// FUNCTION: LEGORACERS2 0x4f53e0
int scPartitioner::RayIntersect(const Vector& p_start, const Vector& p_end, cCollisionInfo& p_result)
{
	scPartitionerInfo volume(p_start, p_end);
	Vector dir = p_end;
	dir.m_x -= p_start.m_x;
	dir.m_y -= p_start.m_y;
	dir.m_z -= p_start.m_z;
	p_result.m_Depth = 1.0f;
	int hitMobile = m_pMobile->RayIntersect(&volume, p_start, dir, p_result);
	int hitStatic = m_pStatic->RayIntersect(&volume, &p_start, &dir, p_result);
	return hitMobile | hitStatic;
}
