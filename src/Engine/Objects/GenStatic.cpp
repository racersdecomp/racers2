#include "Engine/Core/Speed Conversion.h"
#include "Engine/Objects/GenStatic.h"

#include "Engine/Render/Render Object.h"
#include "Engine/Core/ClassRegister.h"

// The factory objects "cGeneralStatic" (0x578c18) and "cMergedGeneralStatic" (0x578c38) are built
// by compiler-generated static initialisers at 0x4a3e10 / 0x4a3e40 (constructor calls here).

// FUNCTION: LEGORACERS2 0x4a3cd0
cGeneralStatic::cGeneralStatic(eObjType p_type, sInitGeneralStatic* p_desc)
	: cObject(p_type, p_desc, this), cAtomPhysics(this, &p_desc->m_Placement)
{
	CreateRenderObject(AsFileName(p_desc->m_Model), &Pos, &Rot, 0);
}

// FUNCTION: LEGORACERS2 0x4a3db0
cGeneralStatic::~cGeneralStatic()
{
	DeleteRenderObject();
}

// FUNCTION: LEGORACERS2 0x4a3de0
void cGeneralStatic::InitialiseObject()
{
	pRenderObject->Initialise();
	cObject::InitialiseObject();
}

// Slot 7 of cGeneralStatic's cObject vtable. The original linker folded it with the identical
// cGeneralMobile::ShutDownObject (0x4bcef0, GenMobile.cpp), so it is not annotated here.
// FUNCTION: LEGORACERS2 0x4bcef0 FOLDED
void cGeneralStatic::ShutDownObject()
{
	cObject::ShutDownObject();
	pRenderObject->ShutDown();
}

// Slot 1 of both factories (the original shares this one body between the two vtables).
// VTABLE: LEGORACERS2 0x53533c
class cRegisterGenStatic : public cObjectFactory {
public:
	cRegisterGenStatic(const char* p_name) : cObjectFactory(p_name) {}
	// FUNCTION: LEGORACERS2 0x4a3e60 FOLDED
	cObject* MakeGameObj(int p_unused, void* p_desc)
	{
		((sInitGeneralStatic*) p_desc)->State.SetUpdateSleep(1);

		return new cGeneralStatic(9, (sInitGeneralStatic*) p_desc);
	}
};

// GLOBAL: LEGORACERS2 0x578c18
cRegisterGenStatic gRegisterGenStatic = cRegisterGenStatic("cGeneralStatic");

// The second factory is a class of its own (its own vtable, 0x53534c, stored by the initialiser
// 0x4a3e40) that inherits every slot, the create function 0x4a3e60 included.
// VTABLE: LEGORACERS2 0x53534c
class cRegisterMergedGenStatic : public cRegisterGenStatic {
public:
	cRegisterMergedGenStatic(const char* p_name) : cRegisterGenStatic(p_name) {}
	// FUNCTION: LEGORACERS2 0x4a3e60 FOLDED
	cObject* MakeGameObj(int p_unused, void* p_desc)
	{
		((sInitGeneralStatic*) p_desc)->State.SetUpdateSleep(1);

		return new cGeneralStatic(9, (sInitGeneralStatic*) p_desc);
	}
};

// GLOBAL: LEGORACERS2 0x578c38
cRegisterMergedGenStatic gRegisterMergedGenStatic = cRegisterMergedGenStatic("cMergedGeneralStatic");

// The factory initialisers (0x4a3e10, 0x4a3e40) precede the create function: the globals are defined first.
// GLOBAL: LEGORACERS2 0x549a74
cObjectFactory* pRegisterGenStatic = &gRegisterGenStatic;

// GLOBAL: LEGORACERS2 0x549a78
cObjectFactory* pRegisterMergedGenStatic = &gRegisterMergedGenStatic;
