#include "secondaryfxmanager.h"

#include "maths.h"
#include "gamemanager.h"

// The original calls the folded copy at 0x40b340 (sTrackFlags::FUN_0040b340, gamemanager.cpp).
inline void cUnk0x478bc0::FUN_0040b340()
{
	((sTrackFlags*) this)->FUN_0040b340();
}

// Compiler-generated: the maths.h 2 pi initialiser (0x478f10/0x478f20) and the scalar deleting
// destructor (0x478f60).

// FUNCTION: LEGORACERS2 0x478f30
cSecondaryFXManager::cSecondaryFXManager(sObjectDesc* p_desc) : cObject(9, p_desc, 0)
{
}

// SYNTHETIC: LEGORACERS2 0x478f60
// cSecondaryFXManager::`scalar deleting destructor'

// FUNCTION: LEGORACERS2 0x478f80
cSecondaryFXManager::~cSecondaryFXManager()
{
}

// FUNCTION: LEGORACERS2 0x478f90
void cSecondaryFXManager::FUN_004a2f10()
{
	cObject::FUN_004a2f10();
	m_unk0x58 = new cUnk0x478bc0;
	m_unk0x58->FUN_0040b340();
}

// FUNCTION: LEGORACERS2 0x478fe0
void cSecondaryFXManager::FUN_004a2fe0()
{
	m_unk0x58->FUN_00478be0();
	delete m_unk0x58;
	cObject::FUN_004a2fe0();
}

// FUNCTION: LEGORACERS2 0x479010
int cSecondaryFXManager::VTable0x18(float p_time)
{
	m_unk0x58->FUN_00478d20(p_time);
	return 1;
}

// Empty; the original link folded many identical empty functions into this one (35 callers,
// e.g. cEffectsManager's calls to cUnk0x684's init and shut-down).
// FUNCTION: LEGORACERS2 0x479030
void cSecondaryFXManager::FUN_004aa790()
{
}

// SYNTHETIC: LEGORACERS2 0x478f60
// cSecondaryFXManager::`scalar deleting destructor'
