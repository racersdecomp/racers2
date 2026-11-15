#ifndef BONUSGAME_H
#define BONUSGAME_H

#include "bonussupport.h"
#include "overlay.h"
#include "objectlist.h"

class cBonusPerson; // bonussupport.h
#include "weapon.h"

// Object behind g_unk0x554490 (HUD / game state?).
class cUnk0x554490 {
public:
	void FUN_0045ffb0(int p_a, int p_b, float p_c, int p_d);
	void FUN_0045feb0(int p_a, const sName24& p_name, float p_time, int p_b);
	void FUN_00460050(int p_a);
	void FUN_0045fad0(float p_a); // (cutscene.cpp)
	void FUN_00460070();          // (cutscene.cpp)

	char m_unk0x00[0x6c]; // 0x00
	int m_unk0x6c;        // 0x6c (event.cpp)
};

// Object referenced from cBonusGame at 0xe0 / 0xe4; only the slots used so far are named.
class cUnk0xe0 {
public:
	void FUN_004496a0(int p_a);
	void FUN_0044a550(int p_a);
	unsigned char* FUN_0044a4f0(int p_a) { return (unsigned char*) ((cWeaponOwner*) this)->FUN_0044a4f0(p_a); } // the kart (weapon.h)

	virtual void VTable0x00();
	virtual void VTable0x04();
	virtual void VTable0x08();
	virtual void VTable0x0c();
	virtual void VTable0x10();
	virtual void VTable0x14();
	virtual void VTable0x18();
	virtual void VTable0x1c(float p_a);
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
	virtual sVec3* VTable0x54();
	virtual sQuat* VTable0x58();
	virtual void VTable0x5c();
	virtual void VTable0x60();
	virtual void VTable0x64();
	virtual void VTable0x68();
	virtual void VTable0x6c();
	virtual void VTable0x70();
	virtual void VTable0x74(int p_a);

	char m_unk0x04[0x58 - 0x04];    // 0x04
	int m_unk0x58;                  // 0x58: player index (into g_unk0x53e3c0->m_unk0x360)
	char m_unk0x5c[0x1f8 - 0x5c];   // 0x5c
	cBonusPerson* m_unk0x1f8;       // 0x1f8
};

extern float g_unk0x5790cc;

class cBonusPickup; // bonuspickup.h

// Base of the bonus-game objects (vtable 0x534574, constructor 0x496700, unit 0x4964d0, not
// decompiled yet). The name is a guess. Size is at least 0x15c.
class cBonusGame : public cObject {
public:
	cBonusGame();          // 0x496700
	virtual ~cBonusGame(); // 0x496750
	// FUNCTION: LEGORACERS2 0x4954a0
	virtual int VTable0x50() { return 0x15c; }
	virtual void VTable0x54(int p_flag);       // 0x496f00
	virtual void VTable0x58();                 // 0x497090
	virtual void VTable0x5c();
	virtual void VTable0x60();                 // 0x497f50
	virtual void VTable0x64();
	virtual void VTable0x68(cBonusPickup* p_pickup) = 0;
	virtual void VTable0x6c();
	virtual void VTable0x70();
	// FUNCTION: LEGORACERS2 0x4954b0
	virtual float VTable0x74() { return g_unk0x5790cc; }
	virtual void VTable0x78();
	virtual int VTable0x7c(float p_time);
	virtual void VTable0x80();
	virtual void VTable0x84();
	virtual void VTable0x88();
	virtual void VTable0x8c();

	void FUN_00497820(int p_a); // 0x497820

	int m_unk0x58;              // 0x58
	int m_unk0x5c;              // 0x5c
	int m_unk0x60;              // 0x60
	float m_unk0x64;            // 0x64
	float m_unk0x68;            // 0x68
	float m_unk0x6c;            // 0x6c
	int m_unk0x70;              // 0x70
	int m_unk0x74;              // 0x74
	int m_unk0x78;              // 0x78
	int m_unk0x7c;              // 0x7c
	int m_unk0x80;              // 0x80
	int m_unk0x84;              // 0x84
	sVec3 m_unk0x88;            // 0x88
	int m_unk0x94;              // 0x94
	cBonusPerson* m_unk0x98[16]; // 0x98
	int m_unk0xd8;              // 0xd8: number of entries in m_unk0x98
	const char* m_unk0xdc;      // 0xdc
	cUnk0xe0* m_unk0xe0;        // 0xe0
	cUnk0xe0* m_unk0xe4;        // 0xe4
	cUnk0xe0* m_unk0xe8;        // 0xe8
	cUnk0xe0* m_unk0xec;        // 0xec
	int m_unk0xf0;              // 0xf0
	char m_unk0xf4[0x108 - 0xf4]; // 0xf4
	sOverlaySprite* m_unk0x108;   // 0x108
	sOverlaySprite** m_unk0x10c;  // 0x10c
	sOverlaySprite* m_unk0x110;   // 0x110
	sOverlaySprite* m_unk0x114;   // 0x114
	char m_unk0x118[0x15c - 0x118]; // 0x118
};

// Slot 0x68 (0x4984f0, in the unit of cBonusMars) is shared by several bonus games. The original
// source probably had a common class for it; the name is a guess.
class cBonusCollectGame : public cBonusGame {
public:
	virtual void VTable0x68(cBonusPickup* p_pickup);
};

extern cUnk0x554490* g_unk0x554490;
extern cBonusGame* g_unk0x5544b4;

#endif // BONUSGAME_H
