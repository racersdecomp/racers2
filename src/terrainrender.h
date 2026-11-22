#ifndef TERRAINRENDER_H
#define TERRAINRENDER_H

class cTerrain2;

// The visibility grid at cTerrain2+0x4a84 is the terrain occlusion map (occlusion.h).
#include "occlusion.h"
typedef cOcclusionDeterminer sTerrainVisibility;

// Unit 0x4ea540 - 0x4ec3e0: terrain rendering for cDisplay (display.h).
void FUN_004ea550(cTerrain2* p_terrain); // marks, for every visible tile, which neighbours use a coarser level

#endif // TERRAINRENDER_H
