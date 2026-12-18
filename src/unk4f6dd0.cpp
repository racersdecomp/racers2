// Unit 0x4f6dd0 - 0x4f6f50, between animtrack.cpp and watersheet.cpp: the terrain editor helpers of cTerrain2 (the
// PS2 build has them in their own editor file, apart from the class's main file).
// Like every includer of maths.h it starts with the 2 pi initialiser 0x4f6dd0 / 0x4f6de0 (compiler-generated, not
// annotated), reading this unit's pi 0x5370dc and writing its 2 pi copy 0x6e4ea4.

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
	if (cApplication::GetApp()->IsEditor() != 0) {
		int size = m_Width * m_Height * 2;
		m_pPreOffsetHeights = (short*) cMemorySystem::GetMemorySys()->GetMemory(size, "Pre Offset Terrain Height Data");
		for (int x = 0; x < m_Width; x++) {
			for (int y = 0; y < m_Height; y++) {
				int index = m_Width * y + x;
				int value = (int) m_pPoints[index].m_Height - (int) (short) m_pHeightMods[index];
				if (value < 0) {
					value = 0;
				}
				else if (value > 0xffff) {
					value = 0xffff;
				}
				m_pPreOffsetHeights[m_Width * y + x] = (short) value;
			}
		}
	}
}

// Write the terrain mod data (ModData.hmd) to disk (editor only).
// FUNCTION: LEGORACERS2 0x4f6eb0
void cTerrain2::eWriteDataToDisk(int p_a)
{
	if (p_a != 0) {
		m_UseTempModData = 0;
	}

	sFileName path;
	m_Dir.GetFileName(path, "ModData.hmd");
	if (m_UseTempModData != 0) {
		path.MakeNameTemporary();
	}

	int size = m_Height * m_Width * 2;
	cFile file(path.Name, tFileWrite, 0);
	file.Write(m_pHeightMods, size);
}
