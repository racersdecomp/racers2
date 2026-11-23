// Unit 0x4ea420 - 0x4ea550, between d3dbuffer.cpp and terrainrender.cpp: two display texture-slot functions.
// Like every includer of maths.h it starts with the 2 pi initialiser 0x4ea420 / 0x4ea430 (compiler-generated, not
// annotated), reading this unit's pi 0x536e40 and writing its 2 pi copy 0x6e4508.

// This unit's pi (maths.h's g_pi is made an alias of it: one copy in .rdata, rule D3).
// GLOBAL: LEGORACERS2 0x536e40
static const float c_pi = 3.1415927f;
#define LR2_UNIT_PI c_pi

#include "speedconv.h"
#include "display.h"

#include "maths.h"
#include "model.h"
#include "texture.h"
#include <string.h>

// Release (slot 3) of the display's named textures: drops the renderer's reference to the texture id.
// FUNCTION: LEGORACERS2 0x4ea440
void cDisplayMovieTexture::VTable0x0c()
{
	g_renderer->UnloadTexture(m_id, 0);
}

// Find the texture of this name among the 4 slots at 0xc7a30 (0x124 bytes each), or set up a free
// slot for it (and load it when p_load is set); 0 when all four are in use.
// FUNCTION: LEGORACERS2 0x4ea460
cTextureObject* cDisplay::VTable0x118(char* p_name, int p_load)
{
	int i;
	for (i = 0; i < 4; i++) {
		if ((m_unk0xc7a30[i].m_flags & 1) != 0 && strcmp(p_name, m_unk0xc7a30[i].m_name) == 0) {
			return &m_unk0xc7a30[i];
		}
	}

	for (i = 0; i < 4; i++) {
		if ((m_unk0xc7a30[i].m_flags & 1) == 0) {
			cMultiFrameTexture* sequence = (cMultiFrameTexture*) &m_unk0xc7a30[i];
			sequence->m_unk0x06 |= 3;
			sequence->FUN_004c0070(p_name);
			if (p_load != 0) {
				sequence->VTable0x04();
			}
			return sequence;
		}
	}

	return 0;
}
