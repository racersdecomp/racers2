// Unit 0x4f6dd0 - 0x4f6f50, between animtrack.cpp and watersheet.cpp: the terrain editor helpers of cTerrain2 (the
// PS2 build has them in their own editor file, apart from the class's main file).
// Like every includer of maths.h it starts with the 2 pi initialiser 0x4f6dd0 / 0x4f6de0 (compiler-generated, not
// annotated), reading this unit's pi 0x5370dc and writing its 2 pi copy 0x6e4ea4.

// This unit's pi (maths.h's g_pi is made an alias of it: one copy in .rdata, rule D3).
// GLOBAL: LEGORACERS2 0x5370dc
static const float c_pi = 3.1415927f;
#define LR2_UNIT_PI c_pi

#include "speedconv.h"
#include "terrain2.h"

#include "app.h"
#include "file.h"
#include "maths.h"
#include "memmanager.h"
#include "name.h"

// Keep the terrain heights as they were before the mod data is applied: height minus the mod
// offset, clamped to 16 bits (editor only).
// FUNCTION: LEGORACERS2 0x4f6df0
void cTerrain2::eInitEditorData()
{
	if (GetApp()->VTable0x14() != 0) {
		int size = m_width * m_height * 2;
		m_unk0x4a8c = cMemorySystem::GetMemorySys()->GetMemory(size, "Pre Offset Terrain Height Data");
		for (int x = 0; x < m_width; x++) {
			for (int y = 0; y < m_height; y++) {
				int index = m_width * y + x;
				int value = (int) m_points[index].m_height - (int) (short) m_unk0x4a88[index];
				if (value < 0) {
					value = 0;
				}
				else if (value > 0xffff) {
					value = 0xffff;
				}
				((short*) m_unk0x4a8c)[m_width * y + x] = (short) value;
			}
		}
	}
}

// Write the terrain mod data (ModData.hmd) to disk (editor only).
// FUNCTION: LEGORACERS2 0x4f6eb0
void cTerrain2::eWriteDataToDisk(int p_a)
{
	if (p_a != 0) {
		m_unk0x4adc = 0;
	}

	sFileName path;
	m_dir.GetFileName(&path, "ModData.hmd");
	if (m_unk0x4adc != 0) {
		path.MakeNameTemporary();
	}

	int size = m_height * m_width * 2;
	cFile file(path.m_name, 1, 0);
	file.Write(m_unk0x4a88, size);
}
