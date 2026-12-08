#include "speedconv.h"
#include "hullmodel.h"
#include "terrain2.h" // cTerrain2 (the hull's source terrain)
#include "sphere.h"

#include "maths.h"

// Compilation unit 0x4fae00 - 0x4fb020: a collision hull instance (an owner plus a mesh). Starts
// with the compiler-generated initialiser of this unit's DOUBLE_PI (0x6f9974) at 0x4fae00 / 0x4fae10.

// FUNCTION: LEGORACERS2 0x4fae20
void scTerrain::FUN_004fae20()
{
	m_mesh.FUN_004fb050();
	m_mesh.FUN_004fb050();
}

// FUNCTION: LEGORACERS2 0x4fae40
int scTerrain::FUN_004fae40(void* p_sphere)
{
	m_unk0x00->BuildCollisionTerrain(this, p_sphere, ((int*) p_sphere)[3]);
	return m_mesh.m_numTris > 0;
}

// FUNCTION: LEGORACERS2 0x4fae70
int scTerrain::FUN_004fae70(float* p_sphere, int p_b)
{
	if (!FUN_004fae40(p_sphere)) {
		return 0;
	}

	return m_mesh.FUN_004fb2c0(p_sphere, p_b);
}

// FUNCTION: LEGORACERS2 0x4faea0
int scTerrain::Intersect(scOBox& p_box, scColl& p_coll)
{
	scSphere sphere;
	p_box.GetBoundingSphere(sphere);
	if (!FUN_004fae40(&sphere)) {
		return 0;
	}

	return m_mesh.FUN_004fb380(p_box, p_coll);
}

// FUNCTION: LEGORACERS2 0x4faef0
void scTerrain::Build(cTerrain2* p_owner)
{
	m_mesh.Allocate(0x5a, 0x90);
	m_mesh.m_numVerts = 0x5a;
	m_unk0x00 = p_owner;
	m_mesh.m_numTris = 0x90;
}

// FUNCTION: LEGORACERS2 0x4faf20
int scTerrain::FUN_004faf20(int p_out)
{
	m_unk0x00->GetPmin((Vector*) p_out);
	return p_out;
}

// FUNCTION: LEGORACERS2 0x4faf40
int scTerrain::FUN_004faf40(int p_out)
{
	m_unk0x00->GetPmax((Vector*) p_out);
	return p_out;
}

// FUNCTION: LEGORACERS2 0x4faf60
int scTerrain::RayIntersect(float* p_start, float* p_dir, sRayHit* p_hit)
{
	Vector end = *(Vector*) p_start;
	float hitFraction = 1.0f;
	float length = p_hit->m_unk0x24;
	end.m_x = length * p_dir[0] + end.m_x;
	end.m_y = length * p_dir[1] + end.m_y;
	end.m_z = length * p_dir[2] + end.m_z;
	Vector out1;
	Vector out2;
	if (!m_unk0x00->RayOccluded(p_start, &end.m_x, &hitFraction, &out1.m_x, &out2.m_x)) {
		return 0;
	}

	p_hit->m_unk0x00 = out1;
	p_hit->m_unk0x0c = out2;
	p_hit->m_unk0x24 = hitFraction * p_hit->m_unk0x24;
	return 1;
}
