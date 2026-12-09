#include "speedconv.h"
#include "objectaccess.h"

#include "app.h"
#include "maths.h"
#include "mobilebody.h"

// 0x4f1180 jmp thunk and 0x4f1190 initialiser for DOUBLE_PI (0x6e4804): see maths.h

// FUNCTION: LEGORACERS2 0x4f11a0
cObject* FUN_004f11a0(String24 p_name)
{
	return cObject::GetcObject(&p_name, 1, 0);
}

// FUNCTION: LEGORACERS2 0x4f11c0
int FUN_004f11c0(cObject* p_object)
{
	if (!p_object) {
		return 0;
	}

	return p_object->m_pPhysicsObject != 0;
}

// FUNCTION: LEGORACERS2 0x4f11e0
void FUN_004f11e0(cObject* p_object, Vector* p_out)
{
	if (FUN_004f11c0(p_object)) {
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
void FUN_004f1240(cObject* p_object, Vector* p_out)
{
	if (p_object) {
		*p_out = ((cMobilePhysics*) p_object->m_pPhysicsObject)->GetVel();
	}
}

// FUNCTION: LEGORACERS2 0x4f1270
void FUN_004f1270(cObject* p_object, Vector* p_x, Vector* p_y, Vector* p_z)
{
	if (p_object) {
		Matrix m = *p_object->m_pPhysicsObject->GetMatrix();
		p_x->m_x = m.FUN_inline_Get(0);
		p_x->m_y = m.FUN_inline_Get(3);
		p_x->m_z = m.FUN_inline_Get(6);
		p_y->m_x = m.FUN_inline_Get(1);
		p_y->m_y = m.FUN_inline_Get(4);
		p_y->m_z = m.FUN_inline_Get(7);
		p_z->m_x = m.FUN_inline_Get(2);
		p_z->m_y = m.FUN_inline_Get(5);
		p_z->m_z = m.FUN_inline_Get(8);
	}
}

// FUNCTION: LEGORACERS2 0x4f12e0
float FUN_004f12e0()
{
	return 1.0f / cApplication::GetApp()->GetPhysicsFPS();
}
