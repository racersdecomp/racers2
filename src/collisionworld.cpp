#include "maths.h"
#include "collisionworld.h"

#include "memmanager.h"

// Compilation unit 0x4f5120 - 0x4f5480. 0x4f5120 (jmp thunk) / 0x4f5130: compiler-generated
// dynamic initialiser of this unit's copy of g_twoPi (0x6e4e78), from maths.h. Not annotated.

// FUNCTION: LEGORACERS2 0x4f5140
cUnk0x537084::cUnk0x537084(cUnk0x5073a0* p_pool) : cUnk0x537528(p_pool, 0)
{
}

// FUNCTION: LEGORACERS2 0x4f5160
int cUnk0x537084::FUN_004f5160(void* p_item)
{
	return FUN_00507770(cUnk0x537528::FUN_005075e0(p_item));
}

// FUNCTION: LEGORACERS2 0x4f5180
int cUnk0x537084::FUN_004f5180(void* p_item)
{
	FUN_00507720(p_item);
	return -1;
}

// FUNCTION: LEGORACERS2 0x4f5190
int* cUnk0x537084::FUN_004f5190(void* p_item)
{
	return FUN_00507780(p_item);
}

// FUNCTION: LEGORACERS2 0x4f51a0
int cUnk0x537084::FUN_004f51a0(void* p_item)
{
	return *FUN_004f5190(p_item);
}

// FUNCTION: LEGORACERS2 0x4f51b0
cUnk0x679e38::cUnk0x679e38(int p_a, sVec3* p_b, float p_c, int p_poolSize, int p_d, int p_unused)
{
	m_unk0x0c = new cUnk0x5073a0(p_poolSize);
	m_unk0x08 = new cUnk0x537084(m_unk0x0c);
	m_unk0x00 = new cUnk0x508690(p_a, p_b, p_c, p_d, m_unk0x0c);
	m_unk0x04 = new cUnk0x507d10(0x200, m_unk0x0c, m_unk0x08);
}

// FUNCTION: LEGORACERS2 0x4f5260
int cUnk0x679e38::FUN_004f5260(cUnk0x4fb610* p_item)
{
	int handle = m_unk0x08->FUN_004f5160(p_item);
	if (handle != -1) {
		m_unk0x00->FUN_00508740(p_item);
	}

	return handle;
}

// FUNCTION: LEGORACERS2 0x4f5290
int cUnk0x679e38::FUN_004f5290(cUnk0x4fb610* p_item)
{
	int handle = m_unk0x08->FUN_004f5160(p_item);
	if (handle != -1) {
		cUnk0x507d10* other = m_unk0x04;
		other->FUN_00508330(p_item);
		other->m_unk0x14.FUN_005083e0(p_item);
	}

	return handle;
}

// FUNCTION: LEGORACERS2 0x4f52d0
void cUnk0x679e38::FUN_004f52d0(cUnk0x4fb610* p_item)
{
	m_unk0x00->FUN_00508840(p_item);
	m_unk0x08->FUN_004f5180(p_item);
}

// FUNCTION: LEGORACERS2 0x4f52f0
void cUnk0x679e38::FUN_004f52f0(cUnk0x4fb610* p_item)
{
	cUnk0x507d10* other = m_unk0x04;

	if (p_item->m_unk0x2c) {
		other->m_unk0x00.FUN_00507ca0(p_item->m_unk0x2c);
	}

	if (p_item->m_unk0x30) {
		other->m_unk0x14.FUN_00507ca0(p_item->m_unk0x30);
	}

	m_unk0x08->FUN_004f5180(p_item);
}

// FUNCTION: LEGORACERS2 0x4f5330
void cUnk0x679e38::FUN_004f5330(cUnk0x4fb610* p_item)
{
	m_unk0x00->FUN_00508890(p_item);
}

// FUNCTION: LEGORACERS2 0x4f5340
void cUnk0x679e38::FUN_004f5340(cUnk0x4fb610* p_item)
{
	cUnk0x507d10* other = m_unk0x04;
	other->m_unk0x00.VTable0x04(p_item->m_unk0x2c);
	other->m_unk0x14.VTable0x04(p_item->m_unk0x30);
}

// FUNCTION: LEGORACERS2 0x4f5370
void cUnk0x679e38::FUN_004f5370()
{
	g_unk0x679e30->m_unk0x4c00 = 0;
	m_unk0x00->FUN_005088b0(m_unk0x04);
	m_unk0x04->FUN_00507d60();
}

// FUNCTION: LEGORACERS2 0x4f53a0
int cUnk0x679e38::FUN_004f53a0(sVec3* p_centre, float p_radius, int p_a)
{
	cUnk0x4fb610 volume(p_centre, p_radius);
	int result = m_unk0x04->FUN_00507e10(&volume, p_a);
	return result;
}

// FUNCTION: LEGORACERS2 0x4f53e0
int cUnk0x679e38::FUN_004f53e0(sVec3* p_start, sVec3* p_end, sUnk0x4f53e0* p_result)
{
	cUnk0x4fb610 volume(p_start, p_end);
	sVec3 dir = *p_end;
	dir.m_x -= p_start->m_x;
	dir.m_y -= p_start->m_y;
	dir.m_z -= p_start->m_z;
	p_result->m_unk0x24 = 1.0f;
	int a = m_unk0x04->FUN_00507e60(&volume, p_start, &dir, p_result);
	int b = m_unk0x00->FUN_005088f0(&volume, p_start, &dir, p_result);
	return a | b;
}
