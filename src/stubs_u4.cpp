#include "worldrain.h"

// Placeholders for code outside the rain unit (0x46b300 - 0x46d7d0).

// Frame time scale. Other units also use it (g42 declares it in minifig.h).
// GLOBAL: LEGORACERS2 0x579128
float g_unk0x579128;

// Renderer method that creates a material from a description (not decompiled yet).
// STUB: LEGORACERS2 0x4be050
int cRainRenderer::FUN_004be050(const sRainMaterialDesc* p_desc, int p_unused)
{
	return 0;
}
