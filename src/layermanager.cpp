// cLayerManager.
//
// Compilation unit 0x4e64c0 - 0x4e6680 (the object-file loader before it is unk4e6390.cpp). It starts
// with the compiler-generated dynamic initialiser of maths.h's DOUBLE_PI (0x4e64c0 jmp -> 0x4e64d0, this
// unit's copy at 0x67dd3c), then 0x4e64e0 / 0x4e64f0 (construction of g_layerManagerFactory); the next
// unit's initialiser pair is at 0x4e6690.

// This unit's pi (maths.h's g_pi is made an alias of it: one copy in .rdata, rule D3).
// GLOBAL: LEGORACERS2 0x536bdc
static const float c_pi = 3.1415927f;
#define LR2_UNIT_PI c_pi

#include "layermanager.h"

#include "file.h"
#include "memmanager.h"
#include "objectfactory.h"

#include <string.h>

// Defined further down, where the original has its initialiser 0x4e64f0: its name string follows the
// strings of the functions before it (D14).
extern cRegisterLayerManager g_layerManagerFactory;

// GLOBAL: LEGORACERS2 0x54af24
cObjectFactory* g_unk0x54af24 = &g_layerManagerFactory;

// GLOBAL: LEGORACERS2 0x67dd20
cRegisterLayerManager g_layerManagerFactory;

// FUNCTION: LEGORACERS2 0x4e6510
cObject* cRegisterLayerManager::MakeGameObj(int p_unused, sObjectDesc* p_desc)
{
	return new cLayerManager(p_desc);
}

// FUNCTION: LEGORACERS2 0x4e6540
cLayerManager::cLayerManager(sObjectDesc* p_desc) : cObject(9, p_desc, 0)
{
	sLayerManagerDesc* desc = (sLayerManagerDesc*) p_desc;
	for (int i = 0; i < 10; i++) {
		m_layers.m_masks[i] = desc->m_masks[i];
		m_layerNames[i] = desc->m_layerNames[i];
	}
}

// FUNCTION: LEGORACERS2 0x4e6600
int cLayerManager::GetObjectSize()
{
	return sizeof(cLayerManager);
}

// FUNCTION: LEGORACERS2 0x4e6610
int cLayerManager::GetLayerMask(const char* p_name, cLayerMask* p_mask)
{
	for (int i = 0; i < 10; i++) {
		if (!strcmp(m_layerNames[i].m_name, p_name)) {
			*p_mask = m_layers.m_masks[i];
			return 1;
		}
	}

	return 0;
}
