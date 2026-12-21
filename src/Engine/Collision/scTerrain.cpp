#include "Engine/Core/Speed Conversion.h"
#include "Engine/Collision/Hull Model.h"
#include "Engine/Collision/scPartitionerStatic.h" // cCollisionInfo
#include "Engine/Terrain/Terrain Generic.h" // cTerrain2 (the hull's source terrain)
#include "Engine/Collision/scSphere.h"

#include "Engine/Core/maths.h"

// Compilation unit 0x4fae00 - 0x4fb020: a collision hull instance (an owner plus a mesh). Starts
// with the compiler-generated initialiser of this unit's TWOPI (0x6f9974) at 0x4fae00 / 0x4fae10.

// FUNCTION: LEGORACERS2 0x4fae20
scTerrain::~scTerrain()
{
	m_Mesh.Delete();
}

// FUNCTION: LEGORACERS2 0x4fae40
int scTerrain::Intersect(const scSphere& p_sphere)
{
	m_pTerrain->BuildCollisionTerrain(*this, p_sphere.m_Centre, p_sphere.m_Radius);
	return m_Mesh.m_numTris > 0;
}

// FUNCTION: LEGORACERS2 0x4fae70
int scTerrain::Intersect(scSphere& p_sphere, scColl& p_coll)
{
	if (!Intersect(p_sphere)) {
		return 0;
	}

	return m_Mesh.Intersect(p_sphere, p_coll);
}

// FUNCTION: LEGORACERS2 0x4faea0
int scTerrain::Intersect(scOBox& p_box, scColl& p_coll)
{
	scSphere sphere;
	p_box.GetBoundingSphere(sphere);
	if (!Intersect(sphere)) {
		return 0;
	}

	return m_Mesh.Intersect(p_box, p_coll);
}

// FUNCTION: LEGORACERS2 0x4faef0
void scTerrain::Build(cTerrain2* p_owner)
{
	m_Mesh.Allocate(0x5a, 0x90);
	m_Mesh.m_numVerts = 0x5a;
	m_pTerrain = p_owner;
	m_Mesh.m_numTris = 0x90;
}

// FUNCTION: LEGORACERS2 0x4faf20
Vector scTerrain::GetPmin() const
{
	return m_pTerrain->GetPmin();
}

// FUNCTION: LEGORACERS2 0x4faf40
Vector scTerrain::GetPmax() const
{
	return m_pTerrain->GetPmax();
}

// FUNCTION: LEGORACERS2 0x4faf60
int scTerrain::RayIntersect(const Vector& p_start, const Vector& p_dir, cCollisionInfo& p_info)
{
	Vector end = p_start;
	float hitFraction = 1.0f;
	float length = p_info.m_Depth;
	end.x = length * p_dir.x + end.x;
	end.y = length * p_dir.y + end.y;
	end.z = length * p_dir.z + end.z;
	Vector out1;
	Vector out2;
	if (!m_pTerrain->RayOccluded(p_start, end, hitFraction, out1, out2)) {
		return 0;
	}

	p_info.m_PointA = out1;
	p_info.m_Normal = out2;
	p_info.m_Depth = hitFraction * p_info.m_Depth;
	return 1;
}
