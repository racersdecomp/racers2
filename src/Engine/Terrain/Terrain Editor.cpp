// Unit 0x4f6dd0 - 0x4f6f50, between Anim Player.cpp and Water.cpp: the terrain editor helpers of cTerrain2 (the
// PS2 build has them in their own editor file, apart from the class's main file).
// Like every includer of maths.h it starts with the 2 pi initialiser 0x4f6dd0 / 0x4f6de0 (compiler-generated, not
// annotated), reading this unit's pi 0x5370dc and writing its 2 pi copy 0x6e4ea4.

#include "Engine/Core/Speed Conversion.h"
#include "Engine/Terrain/Terrain Generic.h"

#include "Game Code/Load World.h"
#include "Engine/Core/File Support.h"
#include "Engine/Core/maths.h"
#include "Engine/Core/Memory.h"
#include "Engine/Core/Misc.h"

// STAND-IN (op320), size fitted (owner 12-21): PS2 cTerrain2::eGetClosestPoint is dead-stripped there and uncalled here, so /OPT:REF discards it.
// Its section (144 bytes, 5 relocations) and its place decide which copy of a folded function survives; both are fitted,
// not evidence (notes/layout_rules.md section 12). The name and parameters are PS2's, the body is a reconstruction behind filler.
void cTerrain2::eGetClosestPoint(const Vector& p_pos, int& p_x, int& p_z)
{
	volatile int fill;

	rand();
	fill++; fill++; fill++; fill++; fill++; fill++;

	p_x = (int) ((p_pos.x - m_Origin.x) * m_invScale.x + 0.5f);
	p_z = (int) ((p_pos.z - m_Origin.z) * m_invScale.z + 0.5f);
}

// STAND-IN (op320), size fitted (owner 12-21): PS2 cTerrain2::eGetHeight is dead-stripped there and uncalled here, so /OPT:REF discards it.
// Its section (112 bytes, 3 relocations) and its place decide which copy of a folded function survives; both are fitted,
// not evidence (notes/layout_rules.md section 12). The name and parameters are PS2's, the body is a reconstruction behind filler.
void cTerrain2::eGetHeight(int p_x, int p_z, unsigned short& p_height)
{
	volatile int fill;

	rand(); rand(); rand();
	fill++; fill++; fill++; fill++; fill++;

	p_height = m_pPoints[p_z * m_Width + p_x].m_Height;
}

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

// STAND-IN (op320), size fitted (owner 12-21): PS2 cTerrain2::eSetHeight is dead-stripped there and uncalled here, so /OPT:REF discards it.
// Its section (128 bytes, 12 relocations) and its place decide which copy of a folded function survives; both are fitted,
// not evidence (notes/layout_rules.md section 12). The name and parameters are PS2's, the body is a reconstruction behind filler.
void cTerrain2::eSetHeight(int p_x, int p_z, const unsigned short& p_height)
{
	volatile int fill;

	rand(); rand(); rand(); rand(); rand(); rand();
	rand(); rand(); rand(); rand(); rand(); rand();
	fill++; fill++;

	m_pPoints[p_z * m_Width + p_x].m_Height = p_height;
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

// STAND-IN (op320), size fitted (owner 12-21): PS2 cTerrain2::eGetVertPosition is dead-stripped there and uncalled here, so /OPT:REF discards it.
// Its section (80 bytes, 10 relocations) and its place decide which copy of a folded function survives; both are fitted,
// not evidence (notes/layout_rules.md section 12). Only the name and parameters are PS2's.
void cTerrain2::eGetVertPosition(int p_x, int p_z, Vector& p_pos)
{
	volatile int fill;

	rand(); rand(); rand(); rand(); rand(); rand();
	rand(); rand(); rand(); rand();
	fill++; fill++;
}

// STAND-IN (op320), size fitted (owner 12-21): PS2 cTerrain2::eSetOffset is dead-stripped there and uncalled here, so /OPT:REF discards it.
// Its section (32 bytes, 4 relocations) and its place decide which copy of a folded function survives; both are fitted,
// not evidence (notes/layout_rules.md section 12). Only the name and parameters are PS2's.
void cTerrain2::eSetOffset(int p_x, int p_z, short p_offset)
{
	rand(); rand(); rand(); rand();
}

// STAND-IN (op320), size fitted (owner 12-21): PS2 cTerrain2::eResetOffsetFlags is dead-stripped there and uncalled here, so /OPT:REF discards it.
// Its section (64 bytes, 3 relocations) and its place decide which copy of a folded function survives; both are fitted,
// not evidence (notes/layout_rules.md section 12). Only the name and parameters are PS2's.
void cTerrain2::eResetOffsetFlags()
{
	volatile int fill;

	rand(); rand(); rand();
	fill++; fill++; fill++; fill++;
}

// STAND-IN (op320), size fitted (owner 12-21): PS2 cTerrain2::eSetVertPosition is dead-stripped there and uncalled here, so /OPT:REF discards it.
// Its section (128 bytes, 9 relocations) and its place decide which copy of a folded function survives; both are fitted,
// not evidence (notes/layout_rules.md section 12). The name and parameters are PS2's, the body is a reconstruction behind filler.
void cTerrain2::eSetVertPosition(int p_x, int p_z, const Vector& p_pos)
{
	volatile int fill;

	rand(); rand(); rand(); rand(); rand(); rand();
	rand();
	fill++; fill++; fill++;

	unsigned short height = (unsigned short) ((p_pos.y - m_Origin.y) * m_invScale.y);
	eSetHeight(p_x, p_z, height);
}

// STAND-IN (op320), size fitted (owner 12-21): PS2 cTerrain2::eCreateOcclusion is dead-stripped there and uncalled here, so /OPT:REF discards it.
// Its section (32 bytes, 4 relocations) and its place decide which copy of a folded function survives; both are fitted,
// not evidence (notes/layout_rules.md section 12). The name and parameters are PS2's, the body is a reconstruction behind filler.
void cTerrain2::eCreateOcclusion()
{
	rand(); rand(); rand();

	eResetOffsetFlags();
}
