#ifndef SPHERE_H
#define SPHERE_H

#include "Engine/Core/maths.h"
#include "Engine/Collision/scPartitionerStatic.h"

// A bounding sphere as the tests at 0x509600 - 0x509a40 see it (the name is a guess). SIZE 0x14
struct scSphere {
	// PS2 scSphere::scSphere() (scShape.cpp, empty): scShape::Allocate's `new scSphere[n]` keeps the dead count of
	// its emptied constructor loop.
	scSphere() {}
	int Intersect(scSphere& p_other);                                         // sphere vs sphere, adds a contact
	int RayIntersect(const Vector& p_origin, const Vector& p_dir, cCollisionInfo& p_contact); // ray hit, adds the contact
	float FindCollisionDepth(const Vector& p_origin, const Vector& p_dir) const;                    // nearest ray hit distance
	void Transform(scPhysics* p_placement);                               // centre to world space

	Vector m_Centre;      // 0x00
	float m_Radius;      // 0x0c
	float m_RadiusSq;    // 0x10
};

#endif // SPHERE_H
