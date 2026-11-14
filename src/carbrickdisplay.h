#ifndef CARBRICKDISPLAY_H
#define CARBRICKDISPLAY_H

#include "generalstatic.h"
#include "memmanager.h"
#include "objflags.h"

// Unit 0x46a240 - 0x46a920: the "lego brick array in Car Display in car builder" (string at
// 0x546f88). It owns 36 brick objects (9 rows of 4, models listed in a table of nine 0x80-byte
// file names at 0x56d998) and a heap block of 36 more objects built by FUN_00403fd0. The class and
// member names are guesses.

// A brick object (0x104 bytes, constructor 0x403890, derived from cGeneralStatic; not decompiled).
class cCarBrick : public cGeneralStatic {
public:
	void FUN_00403d50();
};

void FUN_004042a0(cObject* p_object);

// SIZE 0xa0
class cCarBrickDisplay {
public:
	void FUN_0046a2e0();
	void FUN_0046a4a0();
	void FUN_0046a500(int* p_data, float* p_pos, int p_c, int p_d);
	void FUN_0046a880();
	void FUN_0046a8e0(int* p_data, float* p_pos, int p_c, int p_d);

	cObject** m_bricks; // 0x00 heap block of 36 pointers
	int* m_unk0x04;     // 0x04
	int m_count;        // 0x08
	int* m_unk0x0c;     // 0x0c
	cObject* m_objs[36]; // 0x10
};

#endif // CARBRICKDISPLAY_H
