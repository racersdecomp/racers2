#include "Engine/Core/Speed Conversion.h"
#include "Engine/Physics/Physical Surface Properties.h"

#include "Engine/Core/maths.h"
#include "Engine/Core/ClassRegister.h"

// The maths.h pi thunks at the unit start and the factory's initialiser are compiler-generated.

// GLOBAL: LEGORACERS2 0x6843dc
cSurfaceManagerBase* cSurfaceManagerBase::pSurfaceManager = 0;

// FUNCTION: LEGORACERS2 0x4e7de0
sPhysicalSurfaceProps* cSurfaceManager::GetpSurface(int p_index)
{
	return &m_Table.m_Surfaces[p_index];
}

// VTABLE: LEGORACERS2 0x536cf8
class cRegisterSurfaceManager : public cObjectFactory {
public:
	cRegisterSurfaceManager() : cObjectFactory("cSurfaceManager") {}
	// FUNCTION: LEGORACERS2 0x4e7e20
	virtual cObject* MakeGameObj(int p_unused, void* p_desc) { return new cSurfaceManager(9, (sSurfaceManagerDesc*) p_desc); }
};

// GLOBAL: LEGORACERS2 0x6843c0
cRegisterSurfaceManager RegisterSurfaceManager;

// GLOBAL: LEGORACERS2 0x54af40
cObjectFactory* pRegisterSurfaceManager = &RegisterSurfaceManager;

// The rally cheat: remaps every surface's grip so low-grip surfaces feel much slipperier.
// FUNCTION: LEGORACERS2 0x4e7ec0
void cSurfaceManager::CheatMode_RallySurfaces()
{
	for (int i = 0; i < 0x40; i++) {
		float x = m_Table.m_Surfaces[i].m_Grip;
		m_Table.m_Surfaces[i].m_Grip = x * (x * 3.1250002f - 2.1250002f);
	}
}
