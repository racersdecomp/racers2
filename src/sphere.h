#ifndef SPHERE_H
#define SPHERE_H

#include "maths.h"
#include "collisiongrid.h"

// A bounding sphere as the tests at 0x509600 - 0x509a40 see it (the name is a guess). SIZE 0x14
struct scSphere {
	int FUN_00509600(const scSphere* p_other);                                         // sphere vs sphere, adds a contact
	int FUN_00509760(const sVec3* p_origin, const sVec3* p_dir, sContact* p_contact); // ray hit, adds the contact
	float FUN_00509920(const sVec3* p_origin, const sVec3* p_dir);                    // nearest ray hit distance
	void FUN_00509a40(const cUnk0x4f50e0* p_placement);                               // centre to world space

	sVec3 m_centre;      // 0x00
	float m_radius;      // 0x0c
	float m_radiusSq;    // 0x10
};

#endif // SPHERE_H
