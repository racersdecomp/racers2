#include "Engine/Core/Speed Conversion.h"
#include "Game Code/Effects/Secondary Effects Manager.h"

#include "Engine/Core/maths.h"
#include "Game Code/Game Control/Game Data.h"


// Compiler-generated: the maths.h 2 pi initialiser (0x478f10/0x478f20) and the scalar deleting
// destructor (0x478f60).

// FUNCTION: LEGORACERS2 0x478f30
cSecondaryEffectsManager::cSecondaryEffectsManager(sInitSecondaryEffectsManager* p_desc) : cObject(tGeneral, p_desc, 0)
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
	m_pScreenFades = new cEffectScreenFades;
	m_pScreenFades->Initialise();
}

// FUNCTION: LEGORACERS2 0x478fe0
void cSecondaryEffectsManager::ShutDownObject()
{
	m_pScreenFades->Shutdown();
	delete m_pScreenFades;
	cObject::ShutDownObject();
}

// FUNCTION: LEGORACERS2 0x479010
int cSecondaryEffectsManager::UpdateObject(float p_time)
{
	m_pScreenFades->Update(p_time);
	return 1;
}

// Empty; the original link folded many identical empty functions into this one (35 callers,
// e.g. cEffectsManager's calls to cEffectCameraShaker's init and shut-down).
// FUNCTION: LEGORACERS2 0x479030 FOLDED
void cSecondaryEffectsManager::Render()
{
}
