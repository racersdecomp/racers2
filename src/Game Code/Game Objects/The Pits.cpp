#include "Engine/Core/Speed Conversion.h"
#include "Game Code/Game Objects/Game Statics.h"
#include "Game Code/Game Objects/The Pits.h"
#include "Engine/Objects/GenMobile.h"

#include "Engine/Core/maths.h"
#include "Game Code/Game Objects/Lego Object Messages.h"
#include "Engine/Collision/scPartitionerStatic.h"

// Unit 0x451a90 - 0x451cb0. Static initialisers in order: 2 pi (0x451a90/0x451aa0), NoName
// (0x451ab0/0x451ac0), MF_IntoRunBlend (0x451ad0/0x451ae0), MF_FromBuilderAnimBlend (0x451b00/0x451b10) and
// the factory (0x451c30/0x451c40). 0x451ca0 is the compiler's this-adjusting thunk for the
// destructor in the cAtomPhysics vtable.

// FUNCTION: LEGORACERS2 0x451b30
cThePits::cThePits(sInitGeneralStatic* p_desc)
	: cGeneralStatic(9, p_desc)
{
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
	GetControl().SetRenderSleep(1);
}

// FUNCTION: LEGORACERS2 0x451be0 FOLDED
void cThePits::ShutDownObject()
{
	cGeneralStatic::ShutDownObject(); // folded with cGeneralMobile::ShutDownObject at 0x4bcef0
}

// FUNCTION: LEGORACERS2 0x451bf0
int cThePits::PreventCollisionImpulse(cCollisionInfo* p_contact)
{
	cObject* other = p_contact->m_Objects[0]->pOwner;
	if (this == other) {
		other = p_contact->m_Objects[1]->pOwner;
	}

	float value = 0.3f;
	other->ProcessMessage(LRMSG_HitPits, &value);
	return 1;
}

// VTABLE: LEGORACERS2 0x531d44
class cRegisterThePits : public cObjectFactory {
public:
	cRegisterThePits() : cObjectFactory("cThePits") {}
	// FUNCTION: LEGORACERS2 0x451c60
	virtual cObject* MakeGameObj(int p_unused, void* p_desc)
	{
		((sInitGeneralStatic*) p_desc)->State.SetUpdateSleep(1);

		return new cThePits((sInitGeneralStatic*) p_desc);
	}
};

// GLOBAL: LEGORACERS2 0x56f698
cRegisterThePits gRegisterThePits;

// GLOBAL: LEGORACERS2 0x543508
cObjectFactory* pRegisterThePits = &gRegisterThePits;

