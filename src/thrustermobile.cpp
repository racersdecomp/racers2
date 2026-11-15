#include "thrustermobile.h"

#include "maths.h"

// Unit 0x451cb0 - 0x452360. The 2 pi initialiser is 0x451cb0/0x451cc0 and the factory's is
// 0x452320/0x452330. 0x452350 is the compiler's this-adjusting thunk for the destructor in the
// cMobileBody vtable.

// FUNCTION: LEGORACERS2 0x451cd0
cThrusterMobile::cThrusterMobile(sGeneralMobileDesc* p_desc)
	: cGeneralMobile(9, p_desc), m_unk0x180(0), m_unk0x18c(p_desc->m_unk0xf0), m_unk0x190(p_desc->m_unk0xf4),
	  m_unk0x194(p_desc->m_unk0xf8), m_unk0x198(p_desc->m_unk0xfc)
{
}

// FUNCTION: LEGORACERS2 0x451d60
cThrusterMobile::~cThrusterMobile()
{
}

// STUB: LEGORACERS2 0x451d80
void cThrusterMobile::FUN_004a2f10()
{
}

// FUNCTION: LEGORACERS2 0x4520d0
void cThrusterMobile::FUN_004a2fe0()
{
	cGeneralMobile::FUN_004a2fe0();
	m_unk0x188->FUN_004a2fe0();
	delete m_unk0x188;
	m_unk0x184->FUN_004a2fe0();
	delete m_unk0x184;
}

// STUB: LEGORACERS2 0x452110
int cThrusterMobile::FUN_00452110(sVec3* p_out, const char* p_name)
{
	return 0;
}

class cThrusterMobileFactory : public cObjectFactory {
public:
	cThrusterMobileFactory() : cObjectFactory("cThrusterMobile") {}
	virtual cObject* FUN_004a3e60(int p_unused, sObjectDesc* p_desc);
};

// GLOBAL: LEGORACERS2 0x56f6e0
cThrusterMobileFactory g_thrusterMobileFactory;

// FUNCTION: LEGORACERS2 0x4522f0
cObject* cThrusterMobileFactory::FUN_004a3e60(int p_unused, sObjectDesc* p_desc)
{
	return new cThrusterMobile((sGeneralMobileDesc*) p_desc);
}
