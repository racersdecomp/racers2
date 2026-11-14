#ifndef TEXTURE_H
#define TEXTURE_H

// Textures and the renderer's texture list (0x4bf900 - 0x4c1630): "_NM.TGA", "DEFAULT SKY BOX.TGA",
// "Temporary IFL file", "HighRes\". The renderer g_unk0x549dfc is seen through cUnk0x549dfcView
// (model.h); the functions at 0x4c06d0 - 0x4c1540 that use its fields are its methods. Class names
// below are guesses.

#include "model.h"

extern float g_unk0x579114; // frame time step

// Renderer virtual slots used by this unit (the earlier slots are placeholders).
class cRendererSlots {
public:
	virtual void VTable0x00() = 0;
	virtual void VTable0x04() = 0;
	virtual void VTable0x08() = 0;
	virtual void VTable0x0c() = 0;
	virtual void VTable0x10() = 0;
	virtual void VTable0x14() = 0;
	virtual void VTable0x18() = 0;
	virtual void VTable0x1c() = 0;
	virtual void VTable0x20() = 0;
	virtual void VTable0x24() = 0;
	virtual void VTable0x28() = 0;
	virtual void VTable0x2c() = 0;
	virtual void VTable0x30() = 0;
	virtual void VTable0x34() = 0;
	virtual void VTable0x38() = 0;
	virtual void VTable0x3c() = 0;
	virtual void VTable0x40() = 0;
	virtual void VTable0x44() = 0;
	virtual void VTable0x48() = 0;
	virtual void VTable0x4c() = 0;
	virtual void VTable0x50() = 0;
	virtual void VTable0x54() = 0;
	virtual void VTable0x58() = 0;
	virtual void VTable0x5c() = 0;
	virtual void VTable0x60() = 0;
	virtual void VTable0x64() = 0;
	virtual void VTable0x68() = 0;
	virtual void VTable0x6c() = 0;
	virtual void VTable0x70() = 0;
	virtual void VTable0x74() = 0;
	virtual void VTable0x78() = 0;
	virtual void VTable0x7c() = 0;
	virtual void VTable0x80() = 0;
	virtual void VTable0x84() = 0;
	virtual void VTable0x88() = 0;
	virtual void VTable0x8c() = 0;
	virtual void VTable0x90() = 0;
	virtual void VTable0x94() = 0;
	virtual void VTable0x98() = 0;
	virtual void VTable0x9c() = 0;
	virtual void VTable0xa0() = 0;
	virtual void VTable0xa4() = 0;
	virtual void VTable0xa8() = 0;
	virtual void VTable0xac() = 0;
	virtual void VTable0xb0() = 0;
	virtual void VTable0xb4() = 0;
	virtual void VTable0xb8() = 0;
	virtual void VTable0xbc() = 0;
	virtual void VTable0xc0() = 0;
	virtual void VTable0xc4() = 0;
	virtual void VTable0xc8() = 0;
	virtual void VTable0xcc() = 0;
	virtual void VTable0xd0() = 0;
	virtual void VTable0xd4() = 0;
	virtual void VTable0xd8() = 0;
	virtual void VTable0xdc() = 0;
	virtual void VTable0xe0() = 0;
	virtual void VTable0x0e4(int p_id) = 0;
	virtual void VTable0xe8() = 0;
	virtual void VTable0xec() = 0;
	virtual void VTable0xf0() = 0;
	virtual void VTable0xf4() = 0;
	virtual void VTable0xf8() = 0;
	virtual void VTable0xfc() = 0;
	virtual void VTable0x100() = 0;
	virtual void VTable0x104() = 0;
	virtual void VTable0x108() = 0;
	virtual void VTable0x10c() = 0;
	virtual void VTable0x110() = 0;
	virtual void VTable0x114() = 0;
	virtual void VTable0x118() = 0;
	virtual void VTable0x11c(int p_id, int p_frame) = 0;
};

// Texture handle: id at +4, flags at +6 (bit 0 valid, bits 6-13 name hash), name at +8 (0x4bfce0 -
// 0x4c0070). Probably the concrete class behind cTextureObject (model.h).
class cTextureItem {
public:
	void FUN_004bfce0(char* p_name, short p_a, unsigned char p_flag);
	int FUN_004bffd0(char* p_name, unsigned int p_hash, int p_b);
	void FUN_004c0050();
	int FUN_004c0070(char* p_name);

	int m_unk0x00;             // 0x00
	short m_id;                // 0x04
	unsigned short m_unk0x06;  // 0x06
	char m_name[0x84];         // 0x08
	short m_unk0x8c;           // 0x8c
	short m_unk0x8e;           // 0x8e
	unsigned short m_unk0x90;  // 0x90 bit 0: ..., bit 1: cleared on init
};

// Object with a name at +0x4c and an owner pointer at +0x54 (0x4c04e0, 0x4c0670, 0x4c06a0).
class cTextureOwned {
public:
	void FUN_004c04e0(char* p_name);
	int FUN_004c0670(int p_owner);
	int FUN_004c06a0(int p_owner);

	char m_unk0x00[0x4c]; // 0x00
	char m_name[8];       // 0x4c
	int m_unk0x54;        // 0x54
};

// Animated texture / IFL sequence: id at +4, frame ids at +0x88, frame count at +0x188.
class cTextureSequence {
public:
	void FUN_004c03c0();
	void FUN_004c0450();
	void FUN_004c04a0(unsigned int p_pos);

	int m_unk0x00;           // 0x00
	short m_id;              // 0x04
	char m_unk0x06[0x82];    // 0x06
	short m_frames[0x40];    // 0x88
	short m_times[0x40];     // 0x108 frame end times
	int m_frameCount;        // 0x188
	unsigned int m_pos;      // 0x18c
	unsigned int m_length;   // 0x190
};

#endif
