#ifndef HUDGRAPHICS_H
#define HUDGRAPHICS_H

#include "model.h"
#include "name.h"
#include "overlay.h"

// The HUD / frontend graphics table (unit 0x4341a0 - 0x4377b0), owned by the game manager
// (cGameManager::m_unk0x90, allocated with 0x15ec bytes in 0x407250). A flat table of 280 sprite
// entries (texture handle plus a UV rectangle) filled in groups by the loaders below; a bit of
// m_flags records which group is loaded. The class name is a guess (the manager slot is 0x90).

// One sprite: texture handle and UV rectangle (u0, v0, u1, v1).
// SIZE 0x14
struct sHudSprite {
	// Full texture: (0, 1) - (1, 0). Inline; the out-of-line copy is emitted after LoadHUDTextures, whose last
	// calls stay out of line (inliner budget).
	// FUNCTION: LEGORACERS2 0x434b00
	void FUN_00434b00()
	{
		m_uv[0].m_x = 0.0f;
		m_uv[0].m_y = 1.0f;
		m_uv[1].m_x = 1.0f;
		m_uv[1].m_y = 0.0f;
	}

	sHudSprite() : m_tex(0) {}

	int m_tex;      // 0x00
	sVec2 m_uv[2];  // 0x04 (u0, v0), (u1, v1)
};

// Group bits of m_flags: 0x01 HUD graphics, 0x02 text box, 0x04 text box faces, 0x08 map faces
// (players), 0x10 pause menu, 0x20 menu boxes, 0x40 backgrounds, 0x80 circular menu, 0x100 cursors,
// 0x200 loading screen.
// SIZE 0x15ec
class cOverlayTextureManager {
public:
	cOverlayTextureManager();                       // 0x434240
	void LoadHUDTextures(void* p_owner);              // load the HUD graphics (numbers, weapon icons, map)
	void RemoveHUDTextures(void* p_owner);              // release them
	void LoadTextBoxTextures();                // load the text box pieces
	void FUN_00434d90(int p_x0, int p_y0, int p_x1, int p_y1, int p_idx, float p_sx, float p_sy);
	void GetWorldCharacterFaceMask(int p_idx);       // whole texture for entry p_idx
	void RemoveTextBoxTextures();                // release the text box pieces
	unsigned int LoadPlayerFace(int p_set); // face groups (bit mask) of a character set
	void LoadCharacterFaceTextures(int p_mask);      // load the text box faces for a character set
	void RemoveCharacterFaceTextures(int p_mask);      // release them
	void FUN_00435970(char* p_out, int p_idx); // faces file name for entry p_idx
	int FUN_004359a0(int* p_pos);       // face entry for a position
	void FUN_00435a30(unsigned int p_idx); // load one player face quarter
	void FUN_00435b40(int* p_pos);      // load the faces (0: all, else the one for a position)
	void RemovePlayerFaceTextures(int* p_pos);      // release them
	void LoadMenuTextures(int p_a);         // load the pause menu graphics
	void RemoveMenuTextures(int p_a);         // release them
	void LoadMenuBoxTextures(int p_mode);      // load the menu boxes
	void RemoveMenuBoxTextures(int p_mode);      // release them
	void LoadSecondaryBackGroundTextures();                // load the 4 frontend background sets
	void RemoveSecondaryBackGroundTextures();                // release them
	void LoadSecondaryCircularThingTextures();                // load the circular menu
	void RemoveSecondaryCircularThingTextures();                // release it
	void LoadMouseCursorTextures();                // load the cursors
	void RemoveMouseCursorTextures();                // release them
	void LoadLoadingScreenTextures(int p_world);     // load the loading screen for a world
	void RemoveLoadingScreenTextures(int p_unused);              // release it

	// Texture coordinates of sprite p_idx, written through the array and the index (inlined with a constant index):
	// all these stores share one alias class, so the scheduler keeps them in source order and lets the pushes of the
	// next load interleave as in the original (rule Q10; 0x437430). Name ours.
	void SetTextureUVs(int p_idx, float p_u0, float p_v0, float p_u1, float p_v1)
	{
		TextureInfo[p_idx].m_uv[0].m_x = p_u0;
		TextureInfo[p_idx].m_uv[0].m_y = p_v0;
		TextureInfo[p_idx].m_uv[1].m_x = p_u1;
		TextureInfo[p_idx].m_uv[1].m_y = p_v1;
	}

	unsigned int m_flags; // 0x00
	sHudSprite TextureInfo[280];  // 0x04
	int m_slot[2];        // 0x15e4
};

#endif // HUDGRAPHICS_H
