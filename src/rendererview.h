#ifndef RENDERERVIEW_H
#define RENDERERVIEW_H

#include "objectlist.h"
#include "model.h"
#include "particlepool.h"

// Drawing back end used by the effect units (laser, skidmark, ...): slot 0 of the object at +0x7c
// draws a list of primitives.
class cRendererDrawer {
public:
	virtual void VTable0x00(int p_type, int p_a, void* p_data, int p_b) = 0;

	char m_unk0x04[0x10]; // 0x04
	int m_unk0x14;        // 0x14
	char m_unk0x18[4];    // 0x18
	int m_unk0x1c;        // 0x1c
};

// The renderer g_unk0x549dfc as far as the effect units use it (vptr, then members). Cast the
// global to this at the call site.
class cRendererView {
public:
	virtual void VTable0x00();
	virtual void VTable0x04();
	virtual void VTable0x08();
	virtual void VTable0x0c();
	virtual void VTable0x10();
	virtual void VTable0x14();
	virtual void VTable0x18();
	virtual void VTable0x1c();
	virtual void VTable0x20();
	virtual void VTable0x24();
	virtual void VTable0x28();
	virtual void VTable0x2c();
	virtual void VTable0x30();
	virtual void VTable0x34(); // 0x34
	virtual void VTable0x38();
	virtual void VTable0x3c();
	virtual void VTable0x40();
	virtual int VTable0x44(int p_a, int p_b, int p_c, int p_d, int p_e); // 0x44
	virtual void VTable0x48(void* p_a); // 0x48
	virtual void VTable0x4c(void* p_a); // 0x4c
	virtual void VTable0x50();
	virtual void VTable0x54();
	virtual void VTable0x58();
	virtual void VTable0x5c();
	virtual void VTable0x60();
	virtual void VTable0x64();
	virtual void VTable0x68();
	virtual void VTable0x6c();
	virtual void VTable0x70();
	virtual void VTable0x74();
	virtual void VTable0x78();
	virtual void VTable0x7c();
	virtual void VTable0x80();
	virtual void VTable0x84();
	virtual void VTable0x88();
	virtual void VTable0x8c();
	virtual void VTable0x90();
	virtual void VTable0x94();
	virtual void VTable0x98();
	virtual void VTable0x9c();
	virtual void VTable0xa0();
	virtual void VTable0xa4();
	virtual void VTable0xa8();
	virtual void VTable0xac();
	virtual void VTable0xb0();
	virtual void VTable0xb4();
	virtual void VTable0xb8();
	virtual void VTable0xbc();
	virtual void VTable0xc0();
	virtual void VTable0xc4();
	virtual void VTable0xc8();
	virtual void VTable0xcc();
	virtual void VTable0xd0();
	virtual void VTable0xd4();
	virtual void VTable0xd8();
	virtual void VTable0xdc();
	virtual void VTable0xe0();
	virtual void VTable0xe4();
	virtual void VTable0xe8();
	virtual void VTable0xec();
	virtual void VTable0xf0();
	virtual void VTable0xf4();
	virtual void VTable0xf8();
	virtual void VTable0xfc();
	virtual void* VTable0x100(int p_a); // 0x100
	virtual void VTable0x104();
	virtual void VTable0x108();
	virtual void VTable0x10c();
	virtual void VTable0x110();
	virtual void VTable0x114();
	virtual void VTable0x118();
	virtual void VTable0x11c();
	virtual void VTable0x120();
	virtual void VTable0x124(int p_state); // 0x124
	virtual void VTable0x128();
	virtual void VTable0x12c();
	virtual void VTable0x130();
	virtual void VTable0x134();
	virtual void VTable0x138();
	virtual void VTable0x13c();
	virtual void VTable0x140();
	virtual void VTable0x144(int p_a, int p_b, float p_c, float p_d); // 0x144
	virtual void VTable0x148(sUnk0x67a318Node* p_a); // 0x148

	// Non-virtual renderer methods (declared on model.h's cUnk0x549dfcView).
	int FUN_004bdf00(void* p_vert) { return ((cUnk0x549dfcView*) this)->FUN_004bdf00((sVec3*) p_vert); }
	void* FUN_004c06d0(int p_handle) { return ((cUnk0x549dfcView*) this)->FUN_004c06d0(p_handle); }
	void FUN_004c0ee0(int p_handle, int p_a) { ((cUnk0x549dfcView*) this)->FUN_004c0ee0(p_handle, p_a); }
	void FUN_004c1050(int p_handle) { ((cUnk0x549dfcView*) this)->FUN_004c1050(p_handle); }
	int FUN_004c0b70(const char* p_name, int p_a, int p_b, int p_c, int p_d)
	{
		return ((cUnk0x549dfcView*) this)->FUN_004c0b70(p_name, p_a, p_b, p_c, p_d);
	}

	char m_unk0x04[0x78];       // 0x04
	cRendererDrawer* m_drawer;  // 0x7c
	char m_unk0x80[0x4d0 - 0x80]; // 0x80
	int m_unk0x4d0;             // 0x4d0
};

#endif // RENDERERVIEW_H
