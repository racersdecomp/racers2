#ifndef TEXTURE_H
#define TEXTURE_H

// Textures and the renderer's texture and material lists (0x4bf900 - 0x4c1630): "_NM.TGA",
// "DEFAULT SKY BOX.TGA", "Temporary IFL file", "HighRes\". The renderer g_unk0x549dfc is seen
// through cUnk0x549dfcView (model.h); the functions at 0x4bfb50 and 0x4c06d0 - 0x4c1540 that use its
// fields are its methods. Class names below are guesses.

#include "image.h"
#include "model.h"

extern float g_unk0x579114; // frame time step

int FUN_004bffb0(char* p_str); // name hash (byte sum)

// Texture slot (the renderer's 800 slots; cTexture in display.h is the same class): vtable
// 0x5358e4, flags at +6 (bit 0 in use, bit 1 load pending, bits 6-13 name hash), name at +8
// (0x4bf920 - 0x4c0050).
// SIZE 0xa0
class cTextureItem : public cTextureObject {
public:
	int FUN_004bf920(char* p_name, sTgaImage* p_image); // load "<name>_NM.MIP", making it if needed
	int FUN_004bfa60(char* p_name, sTgaImage* p_image); // load "<name>.MIP", making it if needed
	void FUN_004bfce0(char* p_name, short p_a, unsigned char p_flag);
	int FUN_004bfd70();                                 // load (vtable slot 1)
	int FUN_004bffd0(char* p_name, unsigned int p_hash, int p_b);
	void FUN_004c0050();

	short m_width;             // 0x88
	short m_height;            // 0x8a
	short m_unk0x8c;           // 0x8c type (3: normal map, 9: sky box)
	short m_unk0x8e;           // 0x8e
	unsigned short m_unk0x90;  // 0x90 bit 0: shared, bit 1: the default sky box
	char m_unk0x92[0xa0 - 0x92];
};

// Animated texture / IFL sequence (vtable 0x536394): frame ids at +0x88, frame count at +0x188.
// VTABLE: LEGORACERS2 0x536394
// SIZE 0x194
class cTextureSequence : public cTextureObject {
public:
	// The constructor is inlined where the renderer creates its 0x20 sequences (0x4be0a0): the base
	// constructor (0x4be2f0), then this class's vtable, then the fields.
	cTextureSequence(); // inline, below

	// Slots 4 and 6 return 1 and 0 (shared stubs 0x403920 / 0x403910 in the original).
	virtual int VTable0x00(char* p_name) { return FUN_004c0070(p_name); }
	virtual int VTable0x04() { return FUN_004c00c0(); }
	virtual void VTable0x08() { FUN_004c03c0(); }
	virtual void VTable0x0c() { FUN_004c0450(); }
	// FUNCTION: LEGORACERS2 0x403920 FOLDED
	virtual int VTable0x10() { return 1; }
	virtual void VTable0x14(unsigned int p_pos) { FUN_004c04a0(p_pos); }
	// FUNCTION: LEGORACERS2 0x403910 FOLDED
	virtual int VTable0x18() { return 0; }

	int FUN_004c0070(char* p_name); // init (vtable slot 0)
	int FUN_004c00c0(); // load the .IFL file (vtable slot 1)
	void FUN_004c03c0();
	void FUN_004c0450();
	void FUN_004c04a0(unsigned int p_pos);

	short m_frames[0x40];    // 0x88
	short m_times[0x40];     // 0x108 frame end times
	int m_frameCount;        // 0x188
	unsigned int m_pos;      // 0x18c
	unsigned int m_length;   // 0x190
};

// match-only: defined under inline_depth(0) (I4) so its base constructor call stays a call (0x4be2f0) while this
// body is expanded in 0x4be0a0; the base constructor is inline because the display constructor expands it (no
// natural nested-share cut found).
#pragma inline_depth(0)
inline cTextureSequence::cTextureSequence() : cTextureObject(1), m_frameCount(0), m_pos(0), m_length(0)
{
}
#pragma inline_depth()

#endif
