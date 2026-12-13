#include "speedconv.h"
#include "generalstatic.h"

#include "modelinstance.h"
#include "objectfactory.h"

// The factory objects "cGeneralStatic" (0x578c18) and "cMergedGeneralStatic" (0x578c38) are built
// by compiler-generated static initialisers at 0x4a3e10 / 0x4a3e40 (constructor calls here).

// FUNCTION: LEGORACERS2 0x4a3cd0
cGeneralStatic::cGeneralStatic(cTypeId p_type, sObjectDesc* p_desc)
	: cObject(p_type, p_desc, this), cAtomPhysics(this, &p_desc->m_placement)
{
	CreateRenderObject(*(sFileName*) p_desc->m_unk0x5c, &m_pos, &m_rot, 0);
}

// FUNCTION: LEGORACERS2 0x4a3db0
cGeneralStatic::~cGeneralStatic()
{
	DeleteRenderObject();
}

// FUNCTION: LEGORACERS2 0x4a3de0
void cGeneralStatic::InitialiseObject()
{
	m_pRenderObject->Initialise();
	cObject::InitialiseObject();
}

// Slot 1 of both factories (the original shares this one body between the two vtables).
// VTABLE: LEGORACERS2 0x53533c
class cGeneralStaticFactory : public cObjectFactory {
public:
	cGeneralStaticFactory(const char* p_name) : cObjectFactory(p_name) {}
	cObject* MakeGameObj(int p_unused, void* p_desc);
};

// GLOBAL: LEGORACERS2 0x578c18
cGeneralStaticFactory g_generalStaticFactory = cGeneralStaticFactory("cGeneralStatic");

// The second factory is a class of its own (its own vtable, 0x53534c, stored by the initialiser
// 0x4a3e40) that inherits every slot, the create function 0x4a3e60 included.
// VTABLE: LEGORACERS2 0x53534c
class cMergedGeneralStaticFactory : public cGeneralStaticFactory {
public:
	cMergedGeneralStaticFactory(const char* p_name) : cGeneralStaticFactory(p_name) {}
};

// GLOBAL: LEGORACERS2 0x578c38
cMergedGeneralStaticFactory g_mergedGeneralStaticFactory = cMergedGeneralStaticFactory("cMergedGeneralStatic");

// The factory initialisers (0x4a3e10, 0x4a3e40) precede the create function: the globals are defined first.
// GLOBAL: LEGORACERS2 0x549a74
cObjectFactory* g_unk0x549a74 = &g_generalStaticFactory;

// GLOBAL: LEGORACERS2 0x549a78
cObjectFactory* g_unk0x549a78 = &g_mergedGeneralStaticFactory;

// FUNCTION: LEGORACERS2 0x4a3e60
cObject* cGeneralStaticFactory::MakeGameObj(int p_unused, void* p_desc)
{
	if ((((sObjectDesc*) p_desc)->m_flags & 4) != 4) {
		((sObjectDesc*) p_desc)->m_flags |= 4;
	}

	return new cGeneralStatic(9, (sObjectDesc*) p_desc);
}

// Slot 7 of cGeneralStatic's cObject vtable. The original linker folded it with the identical
// cGeneralMobile::ShutDownObject (0x4bcef0, generalmobile.cpp), so it is not annotated here.
// FUNCTION: LEGORACERS2 0x4bcef0 FOLDED
void cGeneralStatic::ShutDownObject()
{
	cObject::ShutDownObject();
	m_pRenderObject->ShutDown();
}
