#ifndef TEXTUREBLEND_H
#define TEXTUREBLEND_H

#include <string.h>

// One texture layer of a render group, an overlay or a forced object texture (PS2 cTextureBlend, DWARF
// size 8: Effect, TextureIndex, CoordIndex, TilingInfo). The effect is the map type (bit number in the
// owner's effect mask); the coordinate index's low nibble is the texture coordinate set (0xf = none) and
// its high nibble the renderer's coordinate modifier (slot 0x120); the tiling bits pick the address modes.
// SIZE 0x08
struct cTextureBlend {
	// Inline; out-of-line copy where the nested inline share runs out.
	// FUNCTION: LEGORACERS2 0x43b860
	cTextureBlend() : m_effect(-1), m_textureIndex(-1), m_coordIndex(0xf), m_tilingInfo(3) {}

	// Sets all four fields. An inline member in the original: called where the nested inline share runs out
	// (0x4b5fd0 is its out-of-line copy, emitted in the cAITrack unit: cAIQuad::MakeModel calls it), expanded
	// elsewhere.
	// FUNCTION: LEGORACERS2 0x4b5fd0
	void FUN_004b5fd0(int p_effect, short p_texture, unsigned char p_coord, unsigned char p_tiling)
	{
		m_effect = p_effect;
		m_textureIndex = p_texture;
		m_coordIndex = p_coord;
		m_tilingInfo = p_tiling;
	}

	// User-defined: the original has an out-of-line copy (0x4e2730, called once from 0x4e24f0's third
	// KeepKinds expansion), which the implicit assignment never gets (rpt5: no ??4 function is emitted). The body
	// copies the object as two ints (every copy in the original is two dword moves; a memberwise copy gives word +
	// byte moves). inl3: it must be MORE than 40 IL - c2 never refuses a callee of <= 40 IL, so the intrinsic
	// memcpy body (<= 40) can never give the 0x4e24f0 call; this body is ~57 IL, same code. The exact spelling
	// among same-code > 40 IL forms (`((int*) this)[i]` ~49, two memcpy halves ~57) is not determined.
	// FUNCTION: LEGORACERS2 0x4e2730
	inline cTextureBlend& operator=(const cTextureBlend& p_other)
	{
		int* dst = (int*) this;
		const int* src = (const int*) &p_other;
		dst[0] = src[0];
		dst[1] = src[1];
		return *this;
	}

	int m_effect;              // 0x00 PS2 Effect (eMapType)
	short m_textureIndex;      // 0x04 texture index or -1
	signed char m_coordIndex;  // 0x06 low nibble: coordinate set; high nibble: coordinate modifier
	signed char m_tilingInfo;  // 0x07 address mode bits (stage states 0xd / 0xe)
};

// The texture layers of a render group (cRenderGroup +0x14), of the display's own primitive state
// (cDisplay +0xc7f04) and of an overlay draw (PS2 cTextureBlends, DWARF size 0x28: Effects, NumEffects, Spare,
// NumCoords, Blends[4]). Effects is the set of map types in use (bit n = type n) and also indexes
// cMaterialList::m_index; the renderer's overlay slot 0xf4 and cTextString::Render take it by reference.
// SIZE 0x28
struct cTextureBlends {
	// An inline constructor; 0x479490 is its out-of-line copy (called where the nested inline share runs out).
	// FUNCTION: LEGORACERS2 0x479490
	cTextureBlends() : m_effects(0), m_numEffects(0), m_spare(0), m_numCoords(1) {}

	void FUN_inline_Add(const cTextureBlend& p_layer)
	{
		if (m_numEffects < 4) {
			m_blends[m_numEffects++] = p_layer;
			m_effects |= 1 << p_layer.m_effect;
		}
	}

	// Starts a new layer list (the original writes these three fields through a pointer to the layer block).
	void FUN_inline_Reset(unsigned char p_unk)
	{
		m_effects = 0;
		m_numEffects = 0;
		m_numCoords = p_unk;
	}

	// Appends a layer (the texture is narrowed by the layer setter).
	void FUN_inline_AddLayer(int p_id, int p_texture, unsigned char p_a, unsigned char p_b)
	{
		if (m_numEffects < 4) {
			m_blends[m_numEffects++].FUN_004b5fd0(p_id, p_texture, p_a, p_b);
			m_effects |= 1 << p_id;
		}
	}

	inline void FUN_004e2750(unsigned int p_id);           // remove the entry with this effect and clear its bit (renderstate.cpp)
	inline void KeepKinds(unsigned int p_mask); // remove every entry whose effect is not in the mask (renderstate.cpp)
	// The lowest channel (0..3) no layer uses; raises the channel count to cover it (op63: was model.cpp's file-local
	// copy). UNSURE-NAME
	int GetFreeCoordIndex()
	{
		int n = m_numEffects;
		int value = 0;
		do {
			int k;
			for (k = 0; k < n; k++) {
				if ((m_blends[k].m_coordIndex & 0xf) == value) {
					break;
				}
			}
			if (k == n) {
				break;
			}
			value++;
		} while (value < 4);

		if (value >= (signed char) m_numCoords) {
			m_numCoords = (unsigned char) (value + 1);
		}
		return value;
	}
	// The entry with that effect, or 0. Expanded at every site but two in 0x4de990, which call 0x4dede0 (the plain
	// function in displayrender.cpp with the same body): the original has both forms (call / expansion / call, one
	// budget cannot give that). UNSURE-NAME (both).
	cTextureBlend* FUN_004dede0(int p_id); // displayrender.cpp
	cTextureBlend* FUN_inline_FindBlend(int p_id) // HELPER-FIT
	{
		for (short i = 0; i < m_numEffects; i++) {
			if (m_blends[i].m_effect == p_id) {
				return &m_blends[i];
			}
		}
		return 0;
	}

	unsigned int m_effects;    // 0x00 PS2 Effects (int)
	short m_numEffects;        // 0x04 number of used m_blends entries
	signed char m_spare;       // 0x06
	signed char m_numCoords;   // 0x07
	cTextureBlend m_blends[4]; // 0x08
};

#endif // TEXTUREBLEND_H
