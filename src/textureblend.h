#ifndef TEXTUREBLEND_H
#define TEXTUREBLEND_H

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

	// User-defined: the original has an out-of-line copy (0x4e2730), which a trivial assignment never gets.
	// match-only: the last four bytes are copied as one dword (the original's second load/store pair).
	// FUNCTION: LEGORACERS2 0x4e2730
	inline cTextureBlend& operator=(const cTextureBlend& p_other)
	{
		m_effect = p_other.m_effect;
		*(int*) &m_textureIndex = *(const int*) &p_other.m_textureIndex;
		return *this;
	}

	int m_effect;              // 0x00 PS2 Effect (eMapType)
	short m_textureIndex;      // 0x04 texture index or -1
	signed char m_coordIndex;  // 0x06 low nibble: coordinate set; high nibble: coordinate modifier
	signed char m_tilingInfo;  // 0x07 address mode bits (stage states 0xd / 0xe)
};

#endif // TEXTUREBLEND_H
