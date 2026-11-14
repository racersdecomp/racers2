#include "generalstatic.h"

#include "modelinstance.h"

// The factory objects "cGeneralStatic" (0x578c18) and "cMergedGeneralStatic" (0x578c38) are built
// by compiler-generated static initialisers at 0x4a3e10 / 0x4a3e40 (not reproduced here).

// FUNCTION: LEGORACERS2 0x4a3cd0
cGeneralStatic::cGeneralStatic(cTypeId p_type, sObjectDesc* p_desc)
	: cObject(p_type, p_desc, this), cUnk0x54(this, &p_desc->m_placement)
{
	FUN_004aa410(p_desc->m_unk0x5c, &m_pos.m_x, &m_rot.m_x, 0);
}

// FUNCTION: LEGORACERS2 0x4a3db0
cGeneralStatic::~cGeneralStatic()
{
	FUN_004aa530();
}

// FUNCTION: LEGORACERS2 0x4a3de0
void cGeneralStatic::FUN_004a2f10()
{
	m_unk0x48->FUN_004a9880();
	cObject::FUN_004a2f10();
}

// FUNCTION: LEGORACERS2 0x4a3e60
cObject* cObjectFactory::FUN_004a3e60(int p_unused, sObjectDesc* p_desc)
{
	if ((p_desc->m_flags & 4) != 4) {
		p_desc->m_flags |= 4;
	}

	return new cGeneralStatic(9, p_desc);
}
