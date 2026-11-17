#include "hullmodel.h"

#include "asmmem.h"
#include "maths.h"
#include "memmanager.h"

// Compilation unit 0x4fa5c0 - 0x4fa8d0: the node list of the collision geometry tree. Starts with
// the compiler-generated initialiser of this unit's g_twoPi (0x6f9968) at 0x4fa5c0 / 0x4fa5d0.

// FUNCTION: LEGORACERS2 0x4fa5e0
cUnk0x4fa5e0::cUnk0x4fa5e0()
{
	m_unk0x00 = 0;
	m_unk0x04 = 0;
	m_unk0x08 = 0;
	m_unk0x0c = 0;
	m_unk0x10 = 0;
}

// FUNCTION: LEGORACERS2 0x4fa600
cUnk0x4fa5e0::~cUnk0x4fa5e0()
{
	if (m_unk0x0c) {
		for (int i = 0; i < m_unk0x10; i++) {
			FUN_004b9890(&m_unk0x0c[i]);
		}
		delete m_unk0x0c;
	}

	if (m_unk0x00) {
		delete m_unk0x00;
	}

	if (m_unk0x04) {
		delete m_unk0x04;
	}

	m_unk0x08 = 0;
	m_unk0x10 = 0;
}

// FUNCTION: LEGORACERS2 0x4fa670
int cUnk0x4fa5e0::FUN_004fa670(int p_dst, int* p_size, int p_arg)
{
	int dst = p_dst;

	if (!m_unk0x10) {
		return dst;
	}

	int count;
	const void* src;
	count = m_unk0x08 * 0x30;
	src = m_unk0x00;
	COPY_VARS(dst, src, count, copy0);
	dst += count;
	*p_size += count;

	count = m_unk0x08 * 4;
	src = m_unk0x04;
	COPY_VARS(dst, src, count, copy1);
	dst += count;
	*p_size += count;

	count = m_unk0x10 * 4;
	src = m_unk0x0c;
	COPY_VARS(dst, src, count, copy2);
	dst += count;
	*p_size += count;

	for (int i = 0; i < m_unk0x10; i++) {
		dst = m_unk0x0c[i]->FUN_004fab00(dst, &count, p_arg);
		*p_size += count;
	}

	return dst;
}

// FUNCTION: LEGORACERS2 0x4fa790
int cUnk0x4fa5e0::FUN_004fa790(int p_base)
{
	if (!m_unk0x10) {
		return p_base;
	}

	int base = p_base;
	m_unk0x00 = (cUnk0x4f50e0*) base;
	base += m_unk0x08 * 0x30;
	m_unk0x04 = (int*) base;
	base += m_unk0x08 * 4;
	m_unk0x0c = (cUnk0x4d7bc0**) base;
	base += m_unk0x10 * 4;
	for (int i = 0; i < m_unk0x10; i++) {
		m_unk0x0c[i] = (cUnk0x4d7bc0*) base;
		base = m_unk0x0c[i]->FUN_004fa8f0(base);
	}

	return base;
}

// FUNCTION: LEGORACERS2 0x4fa7f0
cUnk0x4d7eb0** cUnk0x4fa5e0::FUN_004fa7f0(cUnk0x4d7eb0* p_owner, int* p_count)
{
	if (!m_unk0x08) {
		*p_count = 0;
		return 0;
	}

	int count = m_unk0x08;
	*p_count = count;
	cUnk0x4d7eb0** objects = (cUnk0x4d7eb0**) operator new(count * 4);
	for (int i = 0; i < m_unk0x08; i++) {
		cUnk0x54* owner = p_owner->m_owner;
		cUnk0x4d7eb0* object = (cUnk0x4d7eb0*) FUN_004b9810((int) m_unk0x0c[m_unk0x04[i]], owner);
		objects[i] = object;
		object->m_parent = p_owner;
		((sUnk0x88Bits*) &object->m_unk0x88)->m_index = i;
		int local = p_owner->m_unk0x3c.m_type;
		objects[i]->FUN_004d8090(&p_owner->m_placement, (cUnk0x4f50e0*) ((char*) m_unk0x00 + i * 0x30), &local);
	}

	return objects;
}

// FUNCTION: LEGORACERS2 0x4fa8b0
cUnk0x4f50e0* cUnk0x4fa5e0::FUN_004fa8b0(unsigned int p_index)
{
	return m_unk0x00 + p_index;
}
