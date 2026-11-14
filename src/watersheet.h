#ifndef WATERSHEET_H
#define WATERSHEET_H

#include "model.h"
#include "objectlist.h"

// Unit 0x4f6f50 - 0x4f8450. A grid of water drawn as one mesh; the heights are simulated on the
// CPU (FUN_004f7c90 is the wave equation step). The names are guesses from the factory string
// "cWaterSheet" at 0x54b944 and the behaviour.

// Description of a water sheet, 0x1d4 bytes; the object keeps a copy of it at +0xd4. Only the
// fields the unit uses are named, the rest is padding.
struct sWaterSheetDesc {
	char m_unk0x00[0x134];
	sVec3 m_pos;      // 0x134
	sQuat m_rot;      // 0x140
	int m_unk0x150;   // 0x150 grid width (log2 + 3 after construction: then 1 << that)
	int m_unk0x154;   // 0x154 grid height
	float m_unk0x158; // 0x158
	float m_unk0x15c; // 0x15c
	float m_unk0x160; // 0x160
	float m_unk0x164; // 0x164
	int m_unk0x168;   // 0x168
	int m_unk0x16c;   // 0x16c
	float m_unk0x170; // 0x170 damping
	char m_unk0x174[0x1b8 - 0x174];
	float m_unk0x1b8; // 0x1b8
	int m_unk0x1bc;   // 0x1bc
	char m_unk0x1c0[0x1cc - 0x1c0];
	float m_unk0x1cc; // 0x1cc
	float m_unk0x1d0; // 0x1d0
};

// Release-on-destroy object kept in cWaterSheet::m_unk0xbc (called through slot 0).
class cWaterSheetBuffer {
public:
	virtual void VTable0x00() = 0;
};

// Height sample: current and previous height?
struct sWaterSheetSample {
	float m_unk0x00;
	float m_unk0x04;
};

// SIZE 0x3a8
// VTABLE: LEGORACERS2 0x5370f4
class cWaterSheet : public cObject {
public:
	cWaterSheet(sObjectDesc* p_desc); // 0x4f6f70, out of line
	~cWaterSheet();                   // 0x4f71e0 (0x4f71c0 is the scalar deleting destructor)

	virtual void FUN_004a2f10();                  // 0x4f71f0 (stub)
	virtual int VTable0x18(float p_time);         // 0x4f78b0 (stub)
	virtual void FUN_004a2fe0();                  // 0x4f75c0
	virtual void VTable0x30();                    // 0x4f8050
	virtual void VTable0x34(int p_a);             // 0x4f81d0

	void FUN_004f7690();                                                       // stub
	void FUN_004f7c90(int p_a, int p_b, int p_c, int p_d, int p_e, int p_f);   // one step
	void FUN_004f7d10();                                                       // stub
	int FUN_004f81b0();

	float m_unk0x58;  // 0x58
	float m_unk0x5c;  // 0x5c
	float m_unk0x60;  // 0x60
	float m_unk0x64;  // 0x64
	float m_unk0x68;  // 0x68
	float m_unk0x6c;  // 0x6c
	float m_unk0x70;  // 0x70
	int m_unk0x74;    // 0x74
	int m_unk0x78;    // 0x78
	int m_unk0x7c;    // 0x7c
	int m_unk0x80;    // 0x80
	int m_unk0x84[4]; // 0x84
	int m_unk0x94[4]; // 0x94
	int m_unk0xa4;    // 0xa4
	int m_unk0xa8;    // 0xa8
	int m_unk0xac;    // 0xac
	int m_unk0xb0;    // 0xb0
	int m_unk0xb4;    // 0xb4
	sWaterSheetSample* m_unk0xb8;      // 0xb8
	cWaterSheetBuffer* m_unk0xbc[4];   // 0xbc
	int m_unk0xcc;                     // 0xcc
	sModelMesh* m_unk0xd0;        // 0xd0
	sWaterSheetDesc m_desc;            // 0xd4
	unsigned char m_unk0x2a8[0x100];   // 0x2a8
};

// VTABLE: LEGORACERS2 0x537148
class cWaterSheetFactory : public cObjectFactory {
public:
	cWaterSheetFactory(const char* p_name) : cObjectFactory(p_name) {}

	virtual cObject* FUN_004a3e60(int p_unused, sObjectDesc* p_desc); // 0x4f8290
	virtual int VTable0x08() { return 2; }                            // 0x49a730
	virtual int VTable0x0c(int p_a, int p_b, int p_c, int p_d);       // 0x4f82c0 (slot 3)
};

#endif // WATERSHEET_H
