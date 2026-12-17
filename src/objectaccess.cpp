#include "speedconv.h"
#include "objectaccess.h"

#include "app.h"
#include "maths.h"
#include "mobilebody.h"

// 0x4f1180 jmp thunk and 0x4f1190 initialiser for DOUBLE_PI (0x6e4804): see maths.h

// FUNCTION: LEGORACERS2 0x4f11a0
cObject* ObjectGetFromName(String24 p_name)
{
	return cObject::GetcObject(p_name, 1, 0);
}

// FUNCTION: LEGORACERS2 0x4f11c0
int ObjectHasPhysics(cObject* p_object)
{
	if (!p_object) {
		return 0;
	}

	return p_object->m_pPhysicsObject != 0;
}

// FUNCTION: LEGORACERS2 0x4f11e0
void ObjectGetPositionVector(cObject* p_object, Vector* p_out)
{
	if (ObjectHasPhysics(p_object)) {
		Vector pos = *p_object->m_pPhysicsObject->GetPos();
		p_out->m_x = pos.m_x;
		p_out->m_y = pos.m_y;
		p_out->m_z = pos.m_z;
	}
	else {
		p_out->m_x = 0;
		p_out->m_y = 0;
		p_out->m_z = 0;
	}
}

// FUNCTION: LEGORACERS2 0x4f1240
void ObjectGetVelocityVector(cObject* p_object, Vector* p_out)
{
	if (p_object) {
		*p_out = ((cMobilePhysics*) p_object->m_pPhysicsObject)->GetVel();
	}
}

// FUNCTION: LEGORACERS2 0x4f1270
void ObjectGetOrientMat(cObject* p_object, Vector* p_x, Vector* p_y, Vector* p_z)
{
	if (p_object) {
		Matrix m = *p_object->m_pPhysicsObject->GetMatrix();
		p_x->m_x = m.Get(0);
		p_x->m_y = m.Get(3);
		p_x->m_z = m.Get(6);
		p_y->m_x = m.Get(1);
		p_y->m_y = m.Get(4);
		p_y->m_z = m.Get(7);
		p_z->m_x = m.Get(2);
		p_z->m_y = m.Get(5);
		p_z->m_z = m.Get(8);
	}
}

// FUNCTION: LEGORACERS2 0x4f12e0
float GetSecondsPerFrame()
{
	return 1.0f / cApplication::GetApp()->GetPhysicsFPS();
}
