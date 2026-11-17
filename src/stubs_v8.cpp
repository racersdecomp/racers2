// Stubs for code outside the v8 units (0x43e9f0 and 0x44cc60). Remove an entry when the real
// function is merged.


// Two tiny virtual forwards of the cLegoCar unit (0x440610 - 0x445bd0), used by legobrick.cpp.
#include "legocar.h"

class sV8Slot34 {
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
};

// FUNCTION: LEGORACERS2 0x4447d0
void cLegoCar::FUN_004447d0()
{
	((sV8Slot34*) *(void**) ((char*) this + 0x284))->VTable0x34();
}

// FUNCTION: LEGORACERS2 0x4447e0
void cLegoCar::FUN_004447e0()
{
	((sV8Slot34*) *(void**) ((char*) this + 0x288))->VTable0x34();
}

// The 0.05 of the 0x531174 pool (another unit's constant).
extern const float g_unk0x531174;
const float g_unk0x531174 = 0.05f;
