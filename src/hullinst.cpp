#include "speedconv.h"
#include "hullmodel.h"
#include "terrain2.h" // cTerrain2 (the hull's source terrain)
#include "sphere.h"

#include "maths.h"

// Compilation unit 0x4fae00 - 0x4fb020: a collision hull instance (an owner plus a mesh). Starts
// with the compiler-generated initialiser of this unit's DOUBLE_PI (0x6f9974) at 0x4fae00 / 0x4fae10.

// FUNCTION: LEGORACERS2 0x4fae20
scTerrain::~scTerrain()
{
	m_mesh.Delete();
}

// FUNCTION: LEGORACERS2 0x4fae40
int scTerrain::Intersect(const scSphere& p_sphere)
{
	m_unk0x00->BuildCollisionTerrain(*this, p_sphere.m_centre, p_sphere.m_radius);
	return m_mesh.m_numTris > 0;
}

// FUNCTION: LEGORACERS2 0x4fae70
int scTerrain::Intersect(scSphere& p_sphere, scColl& p_coll)
{
	if (!Intersect(p_sphere)) {
		return 0;
	}

	return m_mesh.Intersect(p_sphere, p_coll);
}

// FUNCTION: LEGORACERS2 0x4faea0
int scTerrain::Intersect(scOBox& p_box, scColl& p_coll)
{
	scSphere sphere;
	p_box.GetBoundingSphere(sphere);
	if (!Intersect(sphere)) {
		return 0;
	}

	return m_mesh.Intersect(p_box, p_coll);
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
int scTerrain::RayIntersect(const Vector& p_start, const Vector& p_dir, sUnk0x4d81b0& p_info)
{
	sRayHit& p_hit = *(sRayHit*) &p_info;
	Vector end = p_start;
	float hitFraction = 1.0f;
	float length = p_hit.m_unk0x24;
	end.m_x = length * p_dir.m_x + end.m_x;
	end.m_y = length * p_dir.m_y + end.m_y;
	end.m_z = length * p_dir.m_z + end.m_z;
	Vector out1;
	Vector out2;
	if (!m_unk0x00->RayOccluded(p_start, end, hitFraction, out1, out2)) {
		return 0;
	}

	p_hit.m_unk0x00 = out1;
	p_hit.m_unk0x0c = out2;
	p_hit.m_unk0x24 = hitFraction * p_hit.m_unk0x24;
	return 1;
}
