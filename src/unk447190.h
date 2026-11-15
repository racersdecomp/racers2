#ifndef UNK447190_H
#define UNK447190_H

#include "objectlist.h"
#include "bonuspickup.h"
#include "camerarig.h"
#include "light.h"

// Unit 0x447190 - 0x4483b0: an AI-controlled object (the string "cBonusAIObject" / "cCarAIObject"
// are the names it gives its car). All class names here are guesses.

inline sQuat FUN_inline_Quat(float p_x, float p_y, float p_z, float p_w)
{
	sQuat q;
	q.m_x = p_x;
	q.m_y = p_y;
	q.m_z = p_z;
	q.m_w = p_w;
	return q;
}

// The body sub-object at +0x58 of a mobile object (see cMobileBody in generalmobile.h).
class cUnk0x58Body {
public:
	virtual void VTable0x00();
	virtual void VTable0x04();
	virtual void VTable0x08();
	virtual void VTable0x0c();
	virtual void VTable0x10();
	virtual sVec3* VTable0x14();      // position
	virtual sMatrix33* VTable0x18();  // rotation matrix
	virtual sQuat* VTable0x1c();      // rotation
	virtual void VTable0x20(int p_a);
	virtual void VTable0x24(int p_a);
};

// The car (+0x1f8): a mobile object with its body at +0x58, derived classes not decompiled.
class cUnk0x1f8Obj : public cObject {
public:
	virtual int VTable0x50();
	virtual void VTable0x54(float p_a);

	cUnk0x58Body* FUN_inline_Body() { return (cUnk0x58Body*) ((char*) this + 0x58); }

	void FUN_00443790(float p_a);
	void FUN_00443930(sVec3* p_a, sQuat* p_b);
	void FUN_00444370();
	void FUN_00444440();
	void FUN_00444580(float p_a);
	void FUN_004445a0();
	void FUN_004445e0(int p_a);

	char m_unk0x58[0x1ac - 0x58]; // 0x58
	unsigned int m_unk0x1ac;      // 0x1ac
	char m_unk0x1b0[0x1f4 - 0x1b0]; // 0x1b0
	float m_unk0x1f4;             // 0x1f4
	char m_unk0x1f8[0x208 - 0x1f8]; // 0x1f8
	sVec3 m_unk0x208;             // 0x208
};

// The object at +0x1f4.
class cUnk0x1f4Obj : public cObject {
public:
	void FUN_0044f570(int p_a);
	void FUN_0044f5d0(int p_a, int p_b);
	void FUN_0044f610(int p_a);
	void FUN_0044f650(int p_a) { ((sCamSub*) this)->FUN_0044f650(p_a); } // (camerarig.h stub)
	void FUN_0044f690(int p_a);
	void FUN_00450300(const char* p_name, float p_a, int p_b);
	void FUN_0044f6e0(int p_a);
	void FUN_0044f7c0(int p_a);

	char m_unk0x58[0x64 - 0x58]; // 0x58
	void* m_unk0x64;             // 0x64
};

// Object whose +0x180 holds a pointer to the car.
struct sUnk0xa8 {
	char m_unk0x00[0x180];
	cObject* m_unk0x180; // 0x180
};

// Base class, constructor at 0x4484b0 (next unit). Derives from cObject; 0x1fc bytes.
class cUnk0x4484b0 : public cObject {
public:
	cUnk0x4484b0(sObjectDesc* p_desc);

	virtual int VTable0x50() { return 0; }
	virtual void VTable0x54() {}
	virtual void VTable0x58() {}
	virtual void FUN_00447a40(int p_a, int p_b) {}
	virtual void FUN_00447ac0(int p_a, int p_b) {}
	virtual void FUN_00447b90() {}
	virtual void FUN_00447c10(int p_a) {}
	virtual void FUN_00447bb0(float p_a) {}
	virtual void FUN_00447920() {}
	virtual void FUN_00447b20(int p_a) {}
	virtual void FUN_00447b70() {}
	virtual void VTable0x7c() {}
	virtual void FUN_00447e50(int p_a, float p_b, int* p_c) {}

	void FUN_00448980();
	void FUN_00448f40();
	void FUN_00448fc0(float p_a);
	void FUN_004496d0(void* p_a, void* p_b);

	char m_unk0x58[0x90 - 0x58];    // 0x58
	sName24 m_unk0x90;              // 0x90
	sUnk0xa8* m_unk0xa8;            // 0xa8
	char m_unk0xac[0xd8 - 0xac];    // 0xac
	unsigned int m_unk0xd8;         // 0xd8
	int m_unk0xdc;                  // 0xdc
	char m_unk0xe0[0x130 - 0xe0];   // 0xe0
	sVec3 m_unk0x130;               // 0x130
	sQuat m_unk0x13c;               // 0x13c
	sVec3 m_unk0x14c;               // 0x14c
	sQuat m_unk0x158;               // 0x158
	char m_unk0x168[0x19c - 0x168]; // 0x168
	float m_unk0x19c;               // 0x19c
	float m_unk0x1a0;               // 0x1a0
	float m_unk0x1a4;               // 0x1a4
	char m_unk0x1a8[0x1e8 - 0x1a8]; // 0x1a8
	void* m_unk0x1e8;               // 0x1e8
	int m_unk0x1ec;                 // 0x1ec
	void* m_unk0x1f0;               // 0x1f0
	cUnk0x1f4Obj* m_unk0x1f4;       // 0x1f4
	cUnk0x1f8Obj* m_unk0x1f8;       // 0x1f8
};

struct sUnk0x490130 {
	char m_unk0x00[0x180];
	int m_unk0x180; // 0x180
};

// Game object holder behind 0x5544a4: cUnk0x5544a4 (bonuspickup.h).

// The light data at +0x58 of the +0x204 object: cLightData (light.h).
typedef cLightData cUnk0x4bed30;

// The object at +0x204 (a cObject with a helper at +0x58).
class cUnk0x204Obj : public cObject {
public:
	cUnk0x4bed30* FUN_inline_Sub() { return (cUnk0x4bed30*) ((char*) this + 0x58); }
};

// SIZE 0x208
// VTABLE: LEGORACERS2 0x53180c
class cUnk0x53180c : public cUnk0x4484b0 {
public:
	cUnk0x53180c(sObjectDesc* p_desc);

	virtual void FUN_004a2f10();
	virtual int VTable0x50();
	virtual void FUN_004a2fe0();
	virtual int VTable0x18(float p_time);
	virtual void FUN_00447a40(int p_a, int p_b);
	virtual void FUN_00447ac0(int p_a, int p_b);
	virtual void FUN_00447b90();
	virtual void FUN_00447c10(int p_a);
	virtual void FUN_00447bb0(float p_a);
	virtual void FUN_00447920();
	virtual void FUN_00447b20(int p_a);
	virtual void FUN_00447b70();
	virtual void FUN_00447e50(int p_a, float p_b, int* p_c);

	void FUN_00447930();
	void FUN_00447990();
	void FUN_00447a00();
	void FUN_00447c50(float p_a);
	void FUN_00447c60(float p_a);
	void FUN_00447c80(float p_a);
	void FUN_00448330();

	float m_unk0x1fc; // 0x1fc
	float m_unk0x200; // 0x200
	cUnk0x204Obj* m_unk0x204; // 0x204
};

#endif // UNK447190_H
