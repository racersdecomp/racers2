#ifndef LEGOCAR_H
#define LEGOCAR_H

#include "car.h"
#include "factoryrefs.h"
#include "impactsounds.h"
#include "random.h"
#include "model.h"
#include "soundmanager.h"
#include "unk679e34.h"
#include "aisupervisor.h"
#include "eventnames.h"
#include "terrain.h"

// Unit 0x440610 - 0x445bd0: cLegoCar (factory name "cLegoCar"), a cCar (car.h) with four wheel
// objects and a sub-object; the static wheel model names; and the car shell manager.

// Description of a cLegoCar: sCarDesc plus a parameter block pointer and an int.
class sLegoCarParams;
struct sLegoCarDesc : public sCarDesc {
	sLegoCarParams* m_unk0x104; // 0x104
	int m_unk0x108;   // 0x108
};

// VTABLE: LEGORACERS2 0x5315a4
class cLegoCarFactory : public cObjectFactory {
public:
	cLegoCarFactory(const char* p_name) : cObjectFactory(p_name) {}

	cObject* FUN_004a3e60(int p_unused, sObjectDesc* p_desc);
};

// Parameter block of a car type, pointed to by the description (0x104): a polymorphic object
// (vtable at 0). Only slots 0x54 and 0x58 (position and rotation of the car) are used here.
class sLegoCarParams {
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
	virtual void VTable0x34();
	virtual void VTable0x38();
	virtual void VTable0x3c(sName24* p_name, int p_value);
	virtual void VTable0x40();
	virtual void VTable0x44();
	virtual void VTable0x48();
	virtual void VTable0x4c();
	virtual void VTable0x50();
	virtual sVec3* VTable0x54();
	virtual sQuat* VTable0x58();

	// The block is the driver, a cAIObject (aisupervisor.h); 0x447c60 is cUnk0x53180c's (unk447190.h, inline in legocar.cpp).
	void FUN_00449750(int p_a, int p_b, float p_c, float p_d)
	{
		((cAIObject*) this)->FUN_00449750((cCamera*) p_a, (int*) p_b, p_c, p_d);
	}
	int FUN_0044b060() { return ((cAIObject*) this)->FUN_0044b060(); }
	void FUN_0044afb0(float p_a) { ((cAIObject*) this)->FUN_0044afb0(p_a); }
	unsigned int* FUN_0044a4f0(int p_a) { return (unsigned int*) ((cAIObject*) this)->FUN_0044a4f0(p_a); } // controller input
	void FUN_00447c60(float p_time);

	char m_unk0x04[0x58 - 0x04];
	int m_unk0x58;         // 0x58 car index
	char m_unk0x5c[0x110 - 0x5c];
	float m_unk0x110;      // 0x110
	char m_unk0x114[0x130 - 0x114];
	sVec3 m_unk0x130;      // 0x130
	sQuat m_unk0x13c;      // 0x13c
};

// A wheel: a cUnk0x5308d0 (0x2c8 bytes, constructor 0x44b2f0 in another unit).
class cLegoWheel : public cUnk0x5308d0 {
public:
	cLegoWheel(sObjectDesc* p_desc); // 0x44b2f0 (another unit)

	float FUN_inline_Slip() { return m_unk0x260; }
	sVec3& FUN_inline_Vec0xd4() { return *(sVec3*) ((char*) this + 0xd4); }

	char m_unk0x18c[0x260 - 0x18c];
	float m_unk0x260; // 0x260
	char m_unk0x264[0x284 - 0x264];
	float m_unk0x284; // 0x284
	char m_unk0x288[0x2c8 - 0x288];
};

// Object at cLegoCar::m_unk0x298 (constructor 0x43eb40 in another unit, 0x78 bytes).
class cUnk0x43eb40 : public cObject {
public:
	cUnk0x43eb40(sObjectDesc* p_desc); // 0x43eb40 (another unit)

	void FUN_0043f4a0(float p_a);
	void FUN_0043f4e0(float p_a);
	int FUN_0043f520(float p_a);

	char m_unk0x58[0x70 - 0x58];
	int m_unk0x70; // 0x70
	char m_unk0x74[4];
};

// Contact record passed to the body's slot 13 (0x34): the two bodies involved.
struct sLegoCarContact {
	char m_unk0x00[0x0c];  // 0x00
	sVec3 m_normal;        // 0x0c
	char m_unk0x18[0x28 - 0x18]; // 0x18
	cMobileBody* m_a;      // 0x28
	cMobileBody* m_b;      // 0x2c
	sVec3 m_unk0x30;       // 0x30 relative velocity
};

// Field at a byte offset (the layouts of the parameter blocks are not worked out).
template <class T> inline T& FUN_inline_At(void* p_base, int p_offset)
{
	return *(T*) ((char*) p_base + p_offset);
}

// A virtual object at 0x5544b4 (bonusgame.h cBonusGame; slot 0x74 returns a float), viewed here.
class cUnk0x5544b4 {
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
	virtual void VTable0x34();
	virtual void VTable0x38();
	virtual void VTable0x3c();
	virtual void VTable0x40();
	virtual void VTable0x44();
	virtual void VTable0x48();
	virtual void VTable0x4c();
	virtual void VTable0x50();
	virtual void VTable0x54();
	virtual void VTable0x58();
	virtual void VTable0x5c();
	virtual void VTable0x60();
	virtual void VTable0x64();
	virtual void VTable0x68();
	virtual void VTable0x6c();
	virtual void VTable0x70(float p_speed);
	virtual float VTable0x74();
};
class cBonusGame;
extern cBonusGame* g_unk0x5544b4;
inline cUnk0x5544b4* FUN_inline_CarGame() { return (cUnk0x5544b4*) g_unk0x5544b4; }
extern int g_unk0x554450;
struct sUnk0x554474;
extern sUnk0x554474* g_unk0x554474; // (startlights.h)
extern char g_unk0x553888[];
// g_unk0x53e3c0 (terrain.h sGameState) is read as the car type table (0x344-byte entries).
extern float g_unk0x579118;
extern float g_unk0x5790cc;

// Object at *(g_unk0x53e3c0 + 0x48): ground probe cUnk0x4c4200 (terrain.h).

// Sub-object at sLegoCarParams + 0xf8 (unk44ca50.h).
typedef sUnk0x44cb90 cUnk0x44cb90;

// The engine sound object of a car type (sLegoCarParams + 0x1f0); provisional.
class cLegoEngineSound {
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
	virtual void VTable0x2c(float p_a);
	virtual void VTable0x30(float p_a);
	virtual void VTable0x34(float p_a);
	virtual void VTable0x38(float p_a, float p_b);
	virtual void VTable0x3c();
	virtual void VTable0x40();
	virtual void VTable0x44();
	virtual void VTable0x48();
	virtual void VTable0x4c();
	virtual void VTable0x50();
	virtual void VTable0x54();
};
extern unsigned int g_unk0x549bb8; // frame counter
extern cImpactSounds* g_unk0x5544c8; // (a cGameManager member: defined unannotated in stubs_game.cpp)

// Name strings in the table at 0x576f50: eventnames.h.

// The cMobileBody part of a cLegoCar (at +0x58). The original vtable (0x5315b4) has overrides of
// slots 4, 13, 15 and 19 that use this - 0x58 as the car (no adjustor thunks).
class cLegoCarBody : public cMobileBody {
public:
	void FUN_004c80d0();        // cCar's slot 19 body (0x4c80d0, in car.cpp's unit; not decompiled)
	void FUN_00445990(int p_a); // slot 4 (0x10): contact response, not matched (STUB)
	void VTable0x4c();          // 0x4449a0
	void FUN_00444a00(sLegoCarContact* p_contact, void* p_impact); // slot 15 (0x3c)
	int VTable0x34(int p_a);    // 0x444d30
};

class cLegoCar;

// A brick object handed to the shell manager (a cCarBuilderBrick-like object; 0x440060 and
// 0x440070 are in the unit before this one).
class cLegoShellBrick : public cObject {
public:
	int FUN_00440060();   // returns the int at 0x190
	sQuat* FUN_00440070(); // returns a rotation
};

// Collision shell of a car, built from the parts of a car (m_unk0x29c of cLegoCar, allocated
// with 0x34 bytes by the car's slot 4). The name is the one in the assertion strings.
// SIZE 0x34
class cCarShellManager {
public:
	cCarShellManager(); // 0x4451b0, out of line
	~cCarShellManager() { FUN_004451e0(); } // the jmp thunk at 0x4451d0

	void FUN_004451e0();
	void FUN_00445210();
	void FUN_00445240(cLegoShellBrick** p_bricks, int p_count);
	void FUN_004452e0();
	void FUN_004452f0(cLegoCar* p_car);
	void FUN_004453f0();
	void FUN_00445450(int p_index);
	void FUN_004454b0(int p_index, cLegoShellBrick* p_brick);
	void FUN_00445560();

	int m_count;           // 0x00 number of entries in m_items
	int* m_items;          // 0x04
	int m_unk0x08;         // 0x08
	int m_unk0x0c;         // 0x0c
	int m_unk0x10;         // 0x10
	cUnk0x4fa8f0* m_unk0x14; // 0x14
	sVec3 m_unk0x18;       // 0x18
	sVec3 m_unk0x24;       // 0x24
	float m_unk0x30;       // 0x30
};

// 0x443360 (816 bytes, static-initialiser heavy like 0x4409a0; its calling convention is not known).
void FUN_00443360(sLegoCarParams* p_params, const char* p_name, sVec3* p_pos);

// SIZE 0x2d0
// VTABLE: LEGORACERS2 0x531604 cObject
// VTABLE: LEGORACERS2 0x5315b4 cMobileBody
class cLegoCar : public cCar {
public:
	cLegoCar(sLegoCarDesc* p_desc); // 0x4408a0, out of line

	void FUN_004a2f10(); // slot 4: 0x4409a0
	int VTable0x18(float p_time); // slot 6: 0x442730
	int VTable0x24(); // slot 9: 0x442f20 (STUB, 628 bytes)
	void FUN_00443cd0();  // STUB, 1456 bytes
	void FUN_00444db0();  // STUB, 943 bytes
	void FUN_00445640(float p_a); // 0x445640
	void VTable0x54(float p_value);   // 0x4449e0
	int VTable0x50(); // 0x440950

	void FUN_004a3010(int p_pos, int p_rot); // slot 1: 0x4436e0
	void FUN_004a2fe0(); // slot 7: 0x4425a0
	int VTable0x20(); // slot 8: 0x4431a0
	void VTable0x3c(const sName24* p_name, void* p_data); // slot 15: 0x4439f0 (cObject's event slot)
	void FUN_00445a80(int p_a, cUnk0x48* p_model);
	void FUN_00443790(float p_a);
	void FUN_00443830(sVec3* p_out);
	void FUN_004438b0(sVec3* p_out);
	void FUN_00443930(sVec3* p_out, sQuat* p_rot);
	int VTable0x44(int p_a, int p_b); // slot 17: 0x443c00
	void FUN_00444370();
	void FUN_00444440();
	void FUN_00444280();
	void FUN_00444310();
	void FUN_00445160();
	float FUN_00444d70();
	void FUN_00444530(float p_a);
	void FUN_004445a0();
	void FUN_004445e0(float p_a);
	void FUN_00444580(float p_a);
	void FUN_00444650(float p_a);
	void FUN_004447f0(float p_a);
	void FUN_00444960();

	cLegoCarBody& Body() { return (cLegoCarBody&) *(cMobileBody*) this; }

	char m_unk0x1b8[4];       // 0x1b8
	sLegoCarParams* m_unk0x1bc; // 0x1bc parameter block from the description
	cLegoWheel* m_wheels[4];  // 0x1c0
	int* m_unk0x1d0;          // 0x1d0
	float* m_unk0x1d4;        // 0x1d4
	char m_unk0x1d8[0x1f4 - 0x1d8];
	float m_unk0x1f4;         // 0x1f4 (0x447bb0 adds to it and clamps at 1)
	char m_unk0x1f8[0x204 - 0x1f8];
	int m_unk0x204;           // 0x204
	sVec3 m_unk0x208;         // 0x208
	unsigned int m_unk0x214;  // 0x214
	int m_unk0x218;           // 0x218
	float m_unk0x21c;         // 0x21c
	char m_unk0x220[0x228 - 0x220];
	int m_unk0x228;           // 0x228
	char m_unk0x22c[0x240 - 0x22c];
	float m_unk0x240;         // 0x240
	float m_unk0x244;         // 0x244
	int m_unk0x248;           // 0x248
	void* m_unk0x24c[4];      // 0x24c
	float m_unk0x25c;         // 0x25c
	float m_unk0x260;         // 0x260
	int m_unk0x264;           // 0x264
	int m_unk0x268;           // 0x268
	cSoundVoice* m_voices[9]; // 0x26c
	int m_unk0x290;           // 0x290
	int m_unk0x294;           // 0x294
	cUnk0x43eb40* m_unk0x298; // 0x298
	cCarShellManager* m_unk0x29c; // 0x29c
	float m_unk0x2a0;         // 0x2a0
	float m_unk0x2a4;         // 0x2a4
	float m_unk0x2a8;         // 0x2a8
	float m_unk0x2ac;         // 0x2ac
	float m_unk0x2b0;         // 0x2b0
	float m_unk0x2b4;         // 0x2b4
	float m_unk0x2b8;         // 0x2b8
	float m_unk0x2bc;         // 0x2bc
	float m_unk0x2c0;         // 0x2c0
	int m_unk0x2c4;           // 0x2c4
	int m_unk0x2c8;           // 0x2c8
	int m_unk0x2cc;           // 0x2cc
};

#endif // LEGOCAR_H
