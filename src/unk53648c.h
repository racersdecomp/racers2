#ifndef UNK53648C_H
#define UNK53648C_H

// Unit 0x4c1cb0 - 0x4c1d80: an abstract interface (vtable 0x5364c0, twelve pure virtual slots
// after the destructor) and a do-nothing implementation of it (vtable 0x53648c) whose only
// instance is the function-local static in FUN_004c1d30. What the interface is for is unknown;
// the slot signatures below are only what the implementations' ret sizes show.

// VTABLE: LEGORACERS2 0x5364c0
// SIZE 0x04
class cUnk0x5364c0 {
public:
	virtual ~cUnk0x5364c0() {}                                       // 0x00
	virtual void VTable0x04(int) = 0;                                 // 0x04
	virtual int VTable0x08(int, int, int, int, int, int) = 0;         // 0x08
	virtual void VTable0x0c(int) = 0;                                 // 0x0c
	virtual int VTable0x10(int, int, int, int) = 0;                   // 0x10
	virtual void VTable0x14(int, int) = 0;                            // 0x14
	virtual void VTable0x18(int) = 0;                                 // 0x18
	virtual void VTable0x1c(int, int, int) = 0;                       // 0x1c
	virtual void VTable0x20(int, int, int) = 0;                       // 0x20
	virtual void VTable0x24(int, int, int) = 0;                       // 0x24
	virtual void VTable0x28(int) = 0;                                 // 0x28
	virtual void VTable0x2c(int) = 0;                                 // 0x2c
	virtual void VTable0x30() = 0;                                    // 0x30
};

// The do-nothing implementation. Slots 0x04, 0x0c, 0x14, 0x18, 0x28, 0x2c and 0x30 point at
// trivial functions shared with other classes (0x4ef550 / 0x403930 ret 4, 0x489970 ret 8,
// 0x479030 ret), so they are inline here and not annotated; 0x1c, 0x20 and 0x24 all point at
// 0x4c1d20.
// VTABLE: LEGORACERS2 0x53648c
// SIZE 0x04
class cUnk0x53648c : public cUnk0x5364c0 {
public:
	cUnk0x53648c();

	// FUNCTION: LEGORACERS2 0x403930 FOLDED
	void VTable0x04(int) {}
	// FUNCTION: LEGORACERS2 0x4c1d00
	int VTable0x08(int, int, int, int, int, int) { return 0; }
	// FUNCTION: LEGORACERS2 0x403930 FOLDED
	void VTable0x0c(int) {}
	int VTable0x10(int, int, int, int);
	// FUNCTION: LEGORACERS2 0x4038e0 FOLDED
	void VTable0x14(int, int) {}
	// FUNCTION: LEGORACERS2 0x403930 FOLDED
	void VTable0x18(int) {}
	void VTable0x1c(int, int, int);
	void VTable0x20(int, int, int);
	void VTable0x24(int, int, int);
	// FUNCTION: LEGORACERS2 0x403930 FOLDED
	void VTable0x28(int) {}
	// FUNCTION: LEGORACERS2 0x403930 FOLDED
	void VTable0x2c(int) {}
	// FUNCTION: LEGORACERS2 0x4038d0 FOLDED
	void VTable0x30() {}
};

cUnk0x5364c0* FUN_004c1d30();

#endif // UNK53648C_H
