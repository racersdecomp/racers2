#ifndef VEC3INIT_H
#define VEC3INIT_H

#include "maths.h"

// Vector with an inline (x, y, z) constructor (globalvecs.cpp and physglobals.cpp have
// local copies; carbuilderwheel.h has an out-of-line one; checkpoint.h and light.h use this one).
struct sVec3Init : public sVec3 {
	sVec3Init() {}
	sVec3Init(float p_x, float p_y, float p_z)
	{
		m_x = p_x;
		m_y = p_y;
		m_z = p_z;
	}
	sVec3Init& operator=(const sVec3& p_other)
	{
		*(sVec3*) this = p_other;
		return *this;
	}
};

#endif // VEC3INIT_H
