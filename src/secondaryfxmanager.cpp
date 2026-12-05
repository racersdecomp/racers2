#include "speedconv.h"
#include "secondaryfxmanager.h"

#include "maths.h"
#include "gamemanager.h"

// The original calls the folded copy at 0x40b340 (cCarLockData::LockAll, gamemanager.cpp).
inline void cUnk0x478bc0::LockAll()
{
	((cCarLockData*) this)->LockAll();
}

// Compiler-generated: the maths.h 2 pi initialiser (0x478f10/0x478f20) and the scalar deleting
// destructor (0x478f60).

// FUNCTION: LEGORACERS2 0x478f30
cSecondaryEffectsManager::cSecondaryEffectsManager(sObjectDesc* p_desc) : cObject(9, p_desc, 0)
{
}

// SYNTHETIC: LEGORACERS2 0x478f60
// cSecondaryEffectsManager::`scalar deleting destructor'

// FUNCTION: LEGORACERS2 0x478f80
cSecondaryEffectsManager::~cSecondaryEffectsManager()
{
}

// FUNCTION: LEGORACERS2 0x478f90
void cSecondaryEffectsManager::InitialiseObject()
{
	cObject::InitialiseObject();
	m_unk0x58 = new cUnk0x478bc0;
	m_unk0x58->LockAll();
}

// FUNCTION: LEGORACERS2 0x478fe0
void cSecondaryEffectsManager::ShutDownObject()
{
	m_unk0x58->FUN_00478be0();
	delete m_unk0x58;
	cObject::ShutDownObject();
}

// FUNCTION: LEGORACERS2 0x479010
int cSecondaryEffectsManager::UpdateObject(float p_time)
{
	m_unk0x58->Update(p_time);
	return 1;
}

// Empty; the original link folded many identical empty functions into this one (35 callers,
// e.g. cEffectsManager's calls to cUnk0x684's init and shut-down).
// FUNCTION: LEGORACERS2 0x479030 FOLDED
void cSecondaryEffectsManager::Render()
{
}
