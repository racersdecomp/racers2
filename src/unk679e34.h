#ifndef UNK679E34_H
#define UNK679E34_H

#include "stubs.h"

// Tail (0x4b97f0 - 0x4b9911) of the unit that starts at 0x4b95c0 (maths.h 2 pi initialiser at
// 0x4b95c0/0x4b95d0). FUN_004b95e0 (not in this file) creates the unit's three singletons
// g_unk0x679e34 (8 bytes, vtable 0x535fa0), g_unk0x679e38 and g_unk0x679e30 on first use; the
// functions here are free-function wrappers around g_unk0x679e34's methods (0x4f4cc0 - 0x4f5000,
// another unit). Merge this file with the unit's head when that is decompiled.

// g_unk0x679e34 as these wrappers use it (stubs.h declares it as cApp*; its vtable 0x535fa0 does
// match cApp's slot 0x18 use in cObjectList::FUN_004a35f0).
class cUnk0x679e34View {
public:
	int FUN_004f4cc0(int p_a);
	int FUN_004f4cf0(int p_a, cUnk0x54* p_b);
	int FUN_004f4d30(int p_a);
	int FUN_004f4dc0(int* p_a);
	int FUN_004f4df0(int p_a);
	void FUN_004f4e00(int p_a);
	int FUN_004f4e10(int p_a);
	int FUN_004f4ff0(int p_a, int p_b, int p_c, int p_d, int p_e);
};

void FUN_004b95e0(); // create the singletons

int FUN_004b97f0(int p_a);
// FUN_004b9810, FUN_004b9850, FUN_004b9870: declared in stubs.h
int FUN_004b9830(int p_a);
int FUN_004b9890(int p_a);
int FUN_004b98b0(int p_a);
int FUN_004b98d0(int p_a, int p_b, int p_c, int p_d, int p_e);
void __stdcall FUN_004b9900(int* p_out, int p_value);

#endif // UNK679E34_H
