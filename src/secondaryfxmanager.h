#ifndef SECONDARYFXMANAGER_H
#define SECONDARYFXMANAGER_H

#include "objectlist.h"

// Unit 0x478bc0 (not decompiled): owned by cSecondaryFXManager. Constructed inline.
// SIZE 0x18
class cUnk0x478bc0 {
public:
	cUnk0x478bc0() : m_unk0x00(0), m_unk0x04(0), m_unk0x14(1.0f) {}
	~cUnk0x478bc0() {}
	void FUN_00478dd0(int p_mode, float p_time); // (w/g46; the float: w/g49)

	inline void FUN_0040b340();     // m_unk0x00 = 0: sTrackFlags::FUN_0040b340 (folded; secondaryfxmanager.cpp)
	void FUN_00478be0();            // shut down
	void FUN_00478d20(float p_time); // update

	int m_unk0x00;          // 0x00
	int m_unk0x04;          // 0x04
	char m_unk0x08[0x0c];   // 0x08
	float m_unk0x14;        // 0x14
};

// Unit 0x478f10 - 0x479040: the "SecondaryFX Manager" object (FUN_00407250 creates it under that
// name). The class name follows the object name.
// SIZE 0x5c
// VTABLE: LEGORACERS2 0x533024
class cSecondaryFXManager : public cObject {
public:
	cSecondaryFXManager(sObjectDesc* p_desc);
	~cSecondaryFXManager();

	void FUN_004a2f10();         // vtable+0x10
	int VTable0x18(float p_time);  // vtable+0x18
	void FUN_004a2fe0();         // vtable+0x1c
	void FUN_004aa790();         // vtable+0x30

	cUnk0x478bc0* m_unk0x58; // 0x58
};

#endif // SECONDARYFXMANAGER_H
