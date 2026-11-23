#include "speedconv.h"
#include "surfacemanager.h"

#include "maths.h"

// The 5-byte jmp thunk at 0x4e7dc0 and the 15-byte initialiser at 0x4e7dd0 (DOUBLE_PI) are
// compiler-generated; so are the thunk at 0x4e7df0 and the factory's initialiser at 0x4e7e00.

// GLOBAL: LEGORACERS2 0x6843dc
cSurfaceManagerBase* g_surfaceManager;

// FUNCTION: LEGORACERS2 0x4e7de0
sSurface* cSurfaceManager::GetpSurface(int p_index)
{
	return &m_table.m_surfaces[p_index];
}

// VTABLE: LEGORACERS2 0x536cf8
class cRegisterSurfaceManager : public cObjectFactory {
public:
	cRegisterSurfaceManager() : cObjectFactory("cSurfaceManager") {}
	virtual cObject* MakeGameObj(int p_unused, sObjectDesc* p_desc);
};

// GLOBAL: LEGORACERS2 0x6843c0
cRegisterSurfaceManager g_surfaceManagerFactory;

// GLOBAL: LEGORACERS2 0x54af40
cObjectFactory* g_unk0x54af40 = &g_surfaceManagerFactory;

// FUNCTION: LEGORACERS2 0x4e7e20
cObject* cRegisterSurfaceManager::MakeGameObj(int p_unused, sObjectDesc* p_desc)
{
	return new cSurfaceManager(9, (sSurfaceManagerDesc*) p_desc);
}

// FUNCTION: LEGORACERS2 0x4e7e80
int cSurfaceManager::GetSize()
{
	return 0xb58;
}

// FUNCTION: LEGORACERS2 0x4e7ec0
void cSurfaceManager::CheatMode_RallySurfaces()
{
	for (int i = 0; i < 0x40; i++) {
		float x = m_table.m_surfaces[i].m_unk0x00;
		m_table.m_surfaces[i].m_unk0x00 = x * (x * 3.1250002f - 2.1250002f);
	}
}
