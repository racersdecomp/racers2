#ifndef TERRAINRENDER_H
#define TERRAINRENDER_H

class cTerrain2;

// Visibility grid owned by the terrain (the object at cTerrain2+0x4a84; the class is not identified,
// its destructor is 0x4d34d0). Only the members the terrain renderer reads are known.
struct sTerrainVisibility {
	unsigned int FUN_004d42e0(int p_x, unsigned int p_y); // 0x4d42e0, outside this unit

	char m_unk0x00[0xec];
	unsigned int m_mask;  // 0xec
	unsigned int m_shift; // 0xf0
};

// Unit 0x4ea540 - 0x4ec3e0: terrain rendering for cDisplay (display.h).
void FUN_004ea550(cTerrain2* p_terrain); // marks, for every visible tile, which neighbours use a coarser level

#endif // TERRAINRENDER_H
