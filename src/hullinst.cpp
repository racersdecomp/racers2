#include "hullmodel.h"

#include "maths.h"

// Compilation unit 0x4fae00 - 0x4fb020: a collision hull instance (an owner plus a mesh). Starts
// with the compiler-generated initialiser of this unit's g_twoPi (0x6f9974) at 0x4fae00 / 0x4fae10.

// FUNCTION: LEGORACERS2 0x4fae20
void cUnk0x4faef0::FUN_004fae20()
{
	m_mesh.FUN_004fb050();
	m_mesh.FUN_004fb050();
}

// FUNCTION: LEGORACERS2 0x4fae40
int cUnk0x4faef0::FUN_004fae40(void* p_a)
{
	m_unk0x00->FUN_004c4cb0(this, p_a, ((int*) p_a)[3]);
	return m_mesh.m_numTris > 0;
}

// FUNCTION: LEGORACERS2 0x4fae70
int cUnk0x4faef0::FUN_004fae70(float* p_sphere, int p_b)
{
	if (!FUN_004fae40(p_sphere)) {
		return 0;
	}

	return m_mesh.FUN_004fb2c0(p_sphere, p_b);
}

// FUNCTION: LEGORACERS2 0x4faea0
int cUnk0x4faef0::FUN_004faea0(sUnk0x5069e0Obj* p_a, int p_b)
{
	sUnk0x4faea0Arg local;
	p_a->FUN_005069e0(&local);
	if (!FUN_004fae40(&local)) {
		return 0;
	}

	return m_mesh.FUN_004fb380(p_a, p_b);
}

// FUNCTION: LEGORACERS2 0x4faef0
void cUnk0x4faef0::FUN_004faef0(sUnk0x4faef0Owner* p_owner)
{
	m_mesh.FUN_004fb080(0x5a, 0x90);
	m_mesh.m_numVerts = 0x5a;
	m_unk0x00 = p_owner;
	m_mesh.m_numTris = 0x90;
}

// FUNCTION: LEGORACERS2 0x4faf20
int cUnk0x4faef0::FUN_004faf20(int p_a)
{
	m_unk0x00->FUN_004c4140((sVec3*) p_a);
	return p_a;
}

// FUNCTION: LEGORACERS2 0x4faf40
int cUnk0x4faef0::FUN_004faf40(int p_a)
{
	m_unk0x00->FUN_004c41a0((sVec3*) p_a);
	return p_a;
}

// FUNCTION: LEGORACERS2 0x4faf60
int cUnk0x4faef0::FUN_004faf60(float* p_a, float* p_b, sRayHit* p_c)
{
	sVec3 end = *(sVec3*) p_a;
	float t = 1.0f;
	float length = p_c->m_unk0x24;
	end.m_x = length * p_b[0] + end.m_x;
	end.m_y = length * p_b[1] + end.m_y;
	end.m_z = length * p_b[2] + end.m_z;
	sVec3 out1;
	sVec3 out2;
	if (!m_unk0x00->FUN_004d6160(p_a, &end.m_x, &t, &out1.m_x, &out2.m_x)) {
		return 0;
	}

	p_c->m_unk0x00 = out1;
	p_c->m_unk0x0c = out2;
	p_c->m_unk0x24 = t * p_c->m_unk0x24;
	return 1;
}
