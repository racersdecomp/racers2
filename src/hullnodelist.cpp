#include "hullmodel.h"

#include "asmmem.h"
#include "maths.h"
#include "memmanager.h"

// Compilation unit 0x4fa5c0 - 0x4fa8d0: the node list of the collision geometry tree. Starts with
// the compiler-generated initialiser of this unit's DOUBLE_PI (0x6f9968) at 0x4fa5c0 / 0x4fa5d0.

// FUNCTION: LEGORACERS2 0x4fa5e0
scChilds::scChilds()
{
	m_physics = 0;
	m_shellIndices = 0;
	m_numChildren = 0;
	m_shells = 0;
	m_numShells = 0;
}

// FUNCTION: LEGORACERS2 0x4fa600
scChilds::~scChilds()
{
	if (m_shells) {
		for (int i = 0; i < m_numShells; i++) {
			cCollisionSystem::FreeMemory(m_shells[i]);
		}
		delete m_shells;
	}

	if (m_physics) {
		delete m_physics;
	}

	if (m_shellIndices) {
		delete m_shellIndices;
	}

	m_numChildren = 0;
	m_numShells = 0;
}

// FUNCTION: LEGORACERS2 0x4fa670
char* scChilds::Write(char* p_dst, int& p_size, int p_arg)
{
	char* dst = p_dst;

	if (!m_numShells) {
		return dst;
	}

	int count;
	const void* src;
	count = m_numChildren * 0x30;
	src = m_physics;
	COPY_VARS(dst, src, count, copy0);
	dst += count;
	p_size += count;

	count = m_numChildren * 4;
	src = m_shellIndices;
	COPY_VARS(dst, src, count, copy1);
	dst += count;
	p_size += count;

	count = m_numShells * 4;
	src = m_shells;
	COPY_VARS(dst, src, count, copy2);
	dst += count;
	p_size += count;

	for (int i = 0; i < m_numShells; i++) {
		dst = m_shells[i]->Write(dst, count, p_arg);
		p_size += count;
	}

	return dst;
}

// FUNCTION: LEGORACERS2 0x4fa790
char* scChilds::Read(char* p_base)
{
	if (!m_numShells) {
		return p_base;
	}

	char* base = p_base;
	m_physics = (scPhysics*) base;
	base += m_numChildren * 0x30;
	m_shellIndices = (int*) base;
	base += m_numChildren * 4;
	m_shells = (cCollisionShell**) base;
	base += m_numShells * 4;
	for (int i = 0; i < m_numShells; i++) {
		m_shells[i] = (cCollisionShell*) base;
		base = m_shells[i]->Read(base);
	}

	return base;
}

// FUNCTION: LEGORACERS2 0x4fa7f0
cCollisionObject** scChilds::AddCollisionObjects(cCollisionObject* p_owner, int& p_count)
{
	if (!m_numChildren) {
		p_count = 0;
		return 0;
	}

	int count = m_numChildren;
	p_count = count;
	cCollisionObject** objects = (cCollisionObject**) operator new(count * 4);
	for (int i = 0; i < m_numChildren; i++) {
		cAtomPhysics* owner = p_owner->m_owner;
		cCollisionObject* object = cCollisionSystem::Add(m_shells[m_shellIndices[i]], owner);
		objects[i] = object;
		object->m_parent = p_owner;
		object->m_index = i;
		int local = p_owner->m_partitionerInfo.m_type;
		objects[i]->Update(p_owner->m_placement, m_physics[i], local);
	}

	return objects;
}

// FUNCTION: LEGORACERS2 0x4fa8b0
scPhysics* scChilds::GetPhysics(int p_index) const
{
	return m_physics + p_index;
}
