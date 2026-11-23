// Unit 0x4e6390 - 0x4e64c0, between renderstate.cpp and layermanager.cpp: the object-file loader of the world
// base class. Like every includer of maths.h it starts with the 2 pi initialiser 0x4e6390 / 0x4e63a0
// (compiler-generated, not annotated), reading this unit's pi 0x536bd0 and writing its 2 pi copy 0x67dd14. Its one
// string ("Load Temp Buffer ...", 0x54aed4) is followed in .data by layermanager.cpp's g_unk0x54af24.

// This unit's pi (maths.h's g_pi is made an alias of it: one copy in .rdata, rule D3).
// GLOBAL: LEGORACERS2 0x536bd0
static const float c_pi = 3.1415927f;
#define LR2_UNIT_PI c_pi

#include "speedconv.h"
#include "layermanager.h"

#include "file.h"
#include "memmanager.h"
#include "objectfactory.h"

#include <string.h>

// FUNCTION: LEGORACERS2 0x4e63b0
void cWorld::InitialiseObject()
{
	int size;
	int unk1;
	int unk2;

	cObject::InitialiseObject();

	cFile file(m_fileName.m_name, 0, 0);

	file.FUN_004a2290(&unk1, 4, 1);
	file.FUN_004a2290(&unk2, 4, 1);

	sObjectRecordHeader header;
	while (file.FUN_004a2290(&header, 0x20, 0)) {
		file.FUN_004a2290(&size, 4, 1);

		static sObjectDesc* s_buffer = (sObjectDesc*) cMemorySystem::GetMemorySys()->GetMemory(
			0x20000,
			"Load Temp Buffer this memory can be reclaimed with double ended memory system"
		);

		file.FUN_004a2290(s_buffer, size, 1);

		if ((unsigned char) (s_buffer->m_flags >> 5) != 0xff) {
			g_objectFactoryList.ObjectFactory(header.m_name.m_name, size, s_buffer, 1);
		}
	}
}
