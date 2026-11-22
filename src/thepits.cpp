#include "thepits.h"
#include "generalmobile.h"

#include "maths.h"

// Unit 0x451a90 - 0x451cb0. Static initialisers in order: 2 pi (0x451a90/0x451aa0), g_unk0x56f6c0
// (0x451ab0/0x451ac0), g_unk0x56f6b4 (0x451ad0/0x451ae0), g_unk0x56f6b8 (0x451b00/0x451b10) and
// the factory (0x451c30/0x451c40). 0x451ca0 is the compiler's this-adjusting thunk for the
// destructor in the cUnk0x54 vtable.

// GLOBAL: LEGORACERS2 0x543504
const float g_unk0x543504 = 0.5f;
// GLOBAL: LEGORACERS2 0x531c9c
const float g_unk0x531c9c = 0.25f;

// GLOBAL: LEGORACERS2 0x56f6c0
String24 g_unk0x56f6c0 = String24("noname");

// GLOBAL: LEGORACERS2 0x56f6b4
float g_unk0x56f6b4 = 1.0f / g_unk0x543504;

// GLOBAL: LEGORACERS2 0x56f6b8
float g_unk0x56f6b8 = 1.0f / g_unk0x531c9c;

// FUNCTION: LEGORACERS2 0x451b30
cThePits::cThePits(sObjectDesc* p_desc)
	: cGeneralStatic(9, p_desc)
{
}

// FUNCTION: LEGORACERS2 0x451b60
int cThePits::VTable0x50()
{
	return sizeof(cThePits);
}

// SYNTHETIC: LEGORACERS2 0x451b70
// cThePits::`scalar deleting destructor'

// FUNCTION: LEGORACERS2 0x451b90
cThePits::~cThePits()
{
}

// FUNCTION: LEGORACERS2 0x451bb0
void cThePits::InitialiseObject()
{
	cGeneralStatic::InitialiseObject();
	if ((m_flags & 8) != 8) {
		m_flags |= 8;
		if (!(m_flags & 8)) {
			m_flags |= 0x2000000;
		}
	}
}

// FUNCTION: LEGORACERS2 0x451be0
void cThePits::ShutDownObject()
{
	((cGeneralMobile*) this)->cGeneralMobile::ShutDownObject(); // the original shares 0x4bcef0 with cGeneralMobile
}

// FUNCTION: LEGORACERS2 0x451bf0
int cThePits::VTable0x34(sContact* p_contact)
{
	cObject* other = p_contact->m_shapeA->m_owner;
	if (this == other) {
		other = p_contact->m_shapeB->m_owner;
	}

	float value = 0.3f;
	other->VTable0x3c(&g_pitSurfaceContact, &value);
	return 1;
}

// VTABLE: LEGORACERS2 0x531d44
class cRegisterThePits : public cObjectFactory {
public:
	cRegisterThePits() : cObjectFactory("cThePits") {}
	virtual cObject* MakeGameObj(int p_unused, sObjectDesc* p_desc);
};

// GLOBAL: LEGORACERS2 0x56f698
cRegisterThePits g_thePitsFactory;

// GLOBAL: LEGORACERS2 0x543508
cObjectFactory* g_unk0x543508 = &g_thePitsFactory;

// FUNCTION: LEGORACERS2 0x451c60
cObject* cRegisterThePits::MakeGameObj(int p_unused, sObjectDesc* p_desc)
{
	if ((p_desc->m_flags & 4) != 4) {
		p_desc->m_flags |= 4;
	}

	return new cThePits(p_desc);
}
