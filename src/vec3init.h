#ifndef VEC3INIT_H
#define VEC3INIT_H

#include "maths.h"

// Vector with an inline (x, y, z) constructor (globalvecs.cpp and physglobals.cpp have
// local copies; carbuilderwheel.h has an out-of-line one; checkpoint.h and light.h use this one).
struct sVec3Init : public Vector {
	sVec3Init() {}
	sVec3Init(float p_x, float p_y, float p_z)
	{
		m_x = p_x;
		m_y = p_y;
		m_z = p_z;
	}
	sVec3Init& operator=(const Vector& p_other)
	{
		*(Vector*) this = p_other;
		return *this;
	}
};

#endif // VEC3INIT_H
