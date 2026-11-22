#include "worldproperties.h"

// FUNCTION: LEGORACERS2 0x4a7190
cWorldProperties::cWorldProperties(sObjectDesc* p_desc) : cObject(9, p_desc, 0)
{
	FUN_004a6020(((sWorldPropertiesDesc*) p_desc)->m_gravity);
}

// Factory registered under the class name; its vtable is at 0x53543c.
// VTABLE: LEGORACERS2 0x53543c
class cRegisterWorldProperties : public cObjectFactory {
public:
	cRegisterWorldProperties() : cObjectFactory("cWorldProperties") {}

	cObject* MakeGameObj(int p_unused, sObjectDesc* p_desc);
};

// Built by compiler-generated static initialisers at 0x4a71d0 / 0x4a71e0.
// GLOBAL: LEGORACERS2 0x579148
cRegisterWorldProperties g_worldPropertiesFactory;

// GLOBAL: LEGORACERS2 0x549bc0
cObjectFactory* g_unk0x549bc0 = &g_worldPropertiesFactory;

// FUNCTION: LEGORACERS2 0x4a7200
cObject* cRegisterWorldProperties::MakeGameObj(int p_unused, sObjectDesc* p_desc)
{
	return new cWorldProperties(p_desc);
}
