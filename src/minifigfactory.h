#ifndef MINIFIGFACTORY_H
#define MINIFIGFACTORY_H

#include "objectlist.h"

// Character database (pointer at 0x554494; unit around 0x44db00). Provisional declaration.
class cUnk0x554494 {
public:
	int FUN_0044db00(const char* p_name, int* p_result);
	int FUN_0044dcf0(const char* p_name, int* p_result);
	int FUN_0044dec0(const char* p_name);
	void FUN_0044e190(int p_a, int p_b, int p_c);

	char m_unk0x00[0x458]; // 0x00
	int m_unk0x458;        // 0x458 (unk463b60.cpp: the character builder reads 0x458 - 0x470)
	int m_unk0x45c;        // 0x45c
	int m_unk0x460;        // 0x460
	int m_unk0x464;        // 0x464
	int m_unk0x468;        // 0x468
	int m_unk0x46c;        // 0x46c
	int m_unk0x470;        // 0x470
};

extern cUnk0x554494* g_unk0x554494;

// Description of a cMiniFig (constructor 0x44f450); laid out like sObjectDesc up to 0x34.
// The constructor is at 0x44e420 (not in this unit). Provisional declaration.
// SIZE 0x64
struct sMiniFigDesc {
	sMiniFigDesc(int p_a, int p_b, int p_c, int p_d, int p_e, const sName24& p_name);

	unsigned int m_unk0x00 : 5; // 0x00
	unsigned int m_layer : 8;   // 0x00 bits 5-12, as in sObjectDesc::m_flags
	unsigned int m_unk0x01 : 19;
	sName24 m_name;             // 0x04
	sName24 m_parentName;       // 0x1c
	int m_unk0x34;              // 0x34
	int m_unk0x38;              // 0x38
	int m_unk0x3c;              // 0x3c
	int m_unk0x40;              // 0x40
	int m_unk0x44;              // 0x44
	int m_unk0x48;              // 0x48
	sName24 m_unk0x4c;          // 0x4c
};

// LEGO character (unit around 0x44f450, vtable 0x531be4). Provisional declaration.
// SIZE 0x198
class cMiniFig : public cObject {
public:
	cMiniFig(sMiniFigDesc* p_desc); // 0x44f450

	char m_unk0x58[0xbc - 0x58]; // 0x58
	sVec3 m_unk0xbc;             // 0xbc
	sQuat m_unk0xc8;             // 0xc8
	char m_unk0xd8[0x198 - 0xd8]; // 0xd8
};

// VTABLE: LEGORACERS2 0x531028
class cMiniFigFactory : public cObjectFactory {
public:
	cMiniFigFactory(const char* p_name) : cObjectFactory(p_name) {}

	cObject* FUN_004a3e60(int p_unused, sObjectDesc* p_desc);
};

#endif // MINIFIGFACTORY_H
