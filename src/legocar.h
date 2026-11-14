#ifndef LEGOCAR_H
#define LEGOCAR_H

#include "car.h"

// Unit 0x440610 - 0x445bd0: cLegoCar (factory name "cLegoCar"), a cCar (car.h) with four wheel
// objects and a sub-object; the static wheel model names; and the car shell manager.

// Description of a cLegoCar: sCarDesc plus a parameter block pointer and an int.
struct sLegoCarDesc : public sCarDesc {
	void* m_unk0x104; // 0x104
	int m_unk0x108;   // 0x108
};

// VTABLE: LEGORACERS2 0x5315a4
class cLegoCarFactory : public cObjectFactory {
public:
	cLegoCarFactory(const char* p_name) : cObjectFactory(p_name) {}

	cObject* FUN_004a3e60(int p_unused, sObjectDesc* p_desc);
};

// SIZE 0x2d0
// VTABLE: LEGORACERS2 0x531604 cObject
// VTABLE: LEGORACERS2 0x5315b4 cMobileBody
class cLegoCar : public cCar {
public:
	cLegoCar(sLegoCarDesc* p_desc); // 0x4408a0, out of line

	int VTable0x50(); // 0x440950

	char m_unk0x1b8[4];       // 0x1b8
	void* m_unk0x1bc;         // 0x1bc parameter block from the description
	void* m_wheels[4];        // 0x1c0
	char m_unk0x1d0[4];       // 0x1d0
	void* m_unk0x1d4;         // 0x1d4
	char m_unk0x1d8[0x1f4 - 0x1d8];
	int m_unk0x1f4;           // 0x1f4
	char m_unk0x1f8[0x204 - 0x1f8];
	int m_unk0x204;           // 0x204
	char m_unk0x208[0x214 - 0x208];
	int m_unk0x214;           // 0x214
	int m_unk0x218;           // 0x218
	int m_unk0x21c;           // 0x21c
	char m_unk0x220[0x25c - 0x220];
	int m_unk0x25c;           // 0x25c
	int m_unk0x260;           // 0x260
	int m_unk0x264;           // 0x264
	int m_unk0x268;           // 0x268
	char m_unk0x26c[0x290 - 0x26c];
	int m_unk0x290;           // 0x290
	int m_unk0x294;           // 0x294
	void* m_unk0x298;         // 0x298
	int m_unk0x29c;           // 0x29c
	char m_unk0x2a0[0x2c4 - 0x2a0];
	int m_unk0x2c4;           // 0x2c4
	int m_unk0x2c8;           // 0x2c8
	int m_unk0x2cc;           // 0x2cc
};

#endif // LEGOCAR_H
