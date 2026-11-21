// cLayerManager, and the object-file loader of the world base class.
//
// Compilation unit 0x4e6390 - 0x4e6680: it starts with the compiler-generated dynamic initialiser
// of maths.h's g_twoPi (0x4e6390 jmp -> 0x4e63a0, this unit's copy at 0x67dd14, pi at 0x536bd0);
// the next unit's initialiser pair is at 0x4e6690. The other compiler-generated functions are
// 0x4e64c0 / 0x4e64d0 (a second g_twoPi initialiser, copy at 0x67dd3c, pi at 0x536bdc: a second
// header with the same constant?) and 0x4e64e0 / 0x4e64f0 (construction of g_layerManagerFactory).
#include "layermanager.h"

#include "file.h"
#include "memmanager.h"
#include "objectfactory.h"

#include <string.h>

// Defined further down, where the original has its initialiser 0x4e64f0: its name string follows the
// strings of the functions before it (D14).
extern cLayerManagerFactory g_layerManagerFactory;

// GLOBAL: LEGORACERS2 0x54af24
cObjectFactory* g_unk0x54af24 = &g_layerManagerFactory;

// FUNCTION: LEGORACERS2 0x4e63b0
void cUnk0x534b18::FUN_004a2f10()
{
	int size;
	int unk1;
	int unk2;

	cObject::FUN_004a2f10();

	cFile file(m_fileName.m_name, 0, 0);

	file.FUN_004a2290(&unk1, 4, 1);
	file.FUN_004a2290(&unk2, 4, 1);

	sObjectRecordHeader header;
	while (file.FUN_004a2290(&header, 0x20, 0)) {
		file.FUN_004a2290(&size, 4, 1);

		static sObjectDesc* s_buffer = (sObjectDesc*) cMemManager::GetInstance()->Alloc(
			0x20000,
			"Load Temp Buffer this memory can be reclaimed with double ended memory system"
		);

		file.FUN_004a2290(s_buffer, size, 1);

		if ((unsigned char) (s_buffer->m_flags >> 5) != 0xff) {
			g_objectFactoryList.FUN_004bd1b0(header.m_name.m_name, size, s_buffer, 1);
		}
	}
}

// GLOBAL: LEGORACERS2 0x67dd20
cLayerManagerFactory g_layerManagerFactory;

// FUNCTION: LEGORACERS2 0x4e6510
cObject* cLayerManagerFactory::FUN_004a3e60(int p_unused, sObjectDesc* p_desc)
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
int cLayerManager::FUN_004e6600()
{
	return sizeof(cLayerManager);
}

// FUNCTION: LEGORACERS2 0x4e6610
int cLayerManager::FUN_004e6610(const char* p_name, cBitSet* p_mask)
{
	for (int i = 0; i < 10; i++) {
		if (!strcmp(m_layerNames[i].m_name, p_name)) {
			*p_mask = m_layers.m_masks[i];
			return 1;
		}
	}

	return 0;
}
