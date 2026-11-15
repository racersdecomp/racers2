#ifndef FACTORYREFS_H
#define FACTORYREFS_H

// Global object at 0x5543f8 (also used by cLR2App's settings code, 0x40a7d0). Not decompiled.
class cUnk0x48;
class cMobileBody;

class cUnk0x5543f8 {
public:
	void FUN_00479030(); // empty
	void FUN_0045e960(cUnk0x48* p_model);                     // used by the car (legocar.cpp)
	void FUN_0045edf0(int p_a, cMobileBody* p_b, int p_c);
	void FUN_0045ee30(int p_a);
	void FUN_0045e9b0(cUnk0x48* p_model, float p_a);
	void FUN_0045e930(cUnk0x48* p_model, int p_a);
};

extern cUnk0x5543f8 g_unk0x5543f8;

#endif // FACTORYREFS_H
