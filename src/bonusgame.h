#ifndef BONUSGAME_H
#define BONUSGAME_H

#include "bonussupport.h"
#include "camera.h"
#include "controller.h"
#include "factoryrefs.h"
#include "generalmobile.h"
#include "hullmodel.h"
#include "overlay.h"
#include "objectlist.h"
#include "soundmanager.h"
#include "window.h" // FUN_004b4a60 / FUN_004b4a80 (command-line switches)

class cBonusPerson; // bonussupport.h
#include "weapon.h"

// Unit 0x4964d0 - 0x4982a0: the base class of the bonus games ("cBonusGame" is a guess; the name
// of its vtable 0x534574 is unknown) and its shared HUD, state machine and pickup handling. The
// derived games (0x495480 ..., 0x4985e0 ...) live in other units. The unit starts with the
// maths.h 2 pi initialiser (0x4964d0 / 0x4964e0).

// Object behind g_unk0x554490 (HUD / game state?).
class cUnk0x554490 {
public:
	void FUN_0045ffb0(int p_a, int p_b, float p_c, int p_d);
	void FUN_0045feb0(int p_a, const sName24& p_name, float p_time, int p_b);
	void FUN_00460050(int p_a);
	void FUN_0045fad0(float p_a); // (cutscene.cpp)
	void FUN_00460070();          // (cutscene.cpp)
	void FUN_0045faf0(int p_a, int p_b, float p_c, int p_d);

	char m_unk0x00[0x6c]; // 0x00
	int m_unk0x6c;        // 0x6c (event.cpp)
};

// The kart / player object the bonus games drive: cBonusKart (bonussupport.h).
typedef cBonusKart cUnk0xe0;
inline unsigned char* cBonusKart::FUN_0044a4f0(int p_a) { return (unsigned char*) ((cWeaponOwner*) this)->FUN_0044a4f0(p_a); } // the kart (weapon.h)

extern float g_unk0x5790cc;

// Config table of the game manager (g_unk0x554480 + 0x64): one entry per id, each a few floats.
class cBonusConfig {
public:
	int* FUN_0042dd40(int p_id);
};

class cCutsceneTarget; // cutscene.h

// g_unk0x554480: the game manager object (not decompiled).
class cUnk0x554480 {
public:
	void FUN_00433050(cBonusKart* p_kart);
	void FUN_00433090();
	void FUN_00433130();
	void FUN_004330c0(cCutsceneTarget* p_target, int p_a); // (cutscene.cpp)

	char m_unk0x00[0x64];   // 0x00
	cBonusConfig m_unk0x64; // 0x64
};

// g_unk0x554470: cUnk0x554470 (cutscene.h). g_unk0x554484: cUnk0x554484 (startlights.h).
// g_unk0x5544a0: cSecondaryFXManager (its m_unk0x58 is the cScreenFade). FUN_0047f990 returns the
// cCutscene (cBonusSound, bonussupport.h).

struct sUnk0x5544c4 {
	char m_unk0x00[0x0c]; // 0x00
	sFont* m_unk0x0c;     // 0x0c
};

// One record of the table behind g_unk0x53e3bc + 0x244: five ints and a time.
struct sBonusRecord {
	int m_unk0x00[5]; // 0x00
	float m_unk0x14;  // 0x14
};

// Five ints copied out of g_unk0x53e3bc + 4 (the default record head).
struct sBonusRecordHead {
	int m_unk0x00[5];
};

class cBonusRecords {
public:
	sBonusRecord* FUN_0040afe0(int p_a, int p_b);
	void FUN_0040af90(int p_a, int p_b, sBonusRecord* p_record);
};

struct sUnk0x53e3bc {
	char m_unk0x00[0x04];               // 0x00
	sBonusRecordHead m_unk0x04;         // 0x04
	char m_unk0x18[0x244 - 0x18];       // 0x18
	cBonusRecords m_unk0x244;           // 0x244
};

class cBonusPickup; // bonuspickup.h

// Hud sprite / text setup struct passed to cBonusGame::FUN_00497a90 by the derived games.
struct sBonusHudSetup {
	sOverlaySprite** m_unk0x00; // 0x00 -> 0x104
	sOverlaySprite* m_unk0x04;  // 0x04 -> 0x108
	sOverlaySprite** m_unk0x08; // 0x08 -> 0x10c
	sOverlaySprite* m_unk0x0c;  // 0x0c -> 0x110
	sOverlaySprite* m_unk0x10;  // 0x10 -> 0x114
	sOverlaySprite* m_unk0x14;  // 0x14 -> 0x118
	cOverlayText* m_unk0x18;    // 0x18 -> 0x11c
	int m_unk0x1c;              // 0x1c -> 0x124
};

// Base of the bonus-game objects (vtable 0x534574, constructor 0x496700). The name is a guess.
// Derived classes: 0x495480 (cBonusDino), 0x495680 (cBonusArctic), 0x4985e0 (cBonusPeople),
// 0x498420 and 0x4982c0. SIZE 0x15c.
// VTABLE: LEGORACERS2 0x534574
class cBonusGame : public cObject {
public:
	cBonusGame();          // 0x496700
	virtual ~cBonusGame(); // 0x496750 (body), 0x496730 (deleting)
	virtual void FUN_004a2f10();             // 0x496860
	virtual int VTable0x18(float p_time);    // 0x496e70: state machine step
	virtual void FUN_004a2fe0();             // 0x496e10
	// FUNCTION: LEGORACERS2 0x4954a0
	virtual int VTable0x50() { return 0x15c; } // (in the first derived unit)
	virtual void VTable0x54(int p_flag);     // 0x496f00
	virtual void VTable0x58();               // 0x497090
	virtual void VTable0x5c(int p_a);        // 0x4971d0
	virtual void VTable0x60();               // 0x497f50
	virtual void VTable0x64();               // 0x498070
	virtual void VTable0x68(cBonusPickup* p_pickup) = 0;
	virtual void VTable0x6c();               // 0x4975b0
	virtual void VTable0x70(int) {}          // 0x403930
	// FUNCTION: LEGORACERS2 0x4954b0
	virtual float VTable0x74() { return g_unk0x5790cc; }
	virtual void VTable0x78();               // 0x4974f0
	virtual int VTable0x7c(float p_time);    // 0x4973c0
	virtual void VTable0x80();               // 0x497c80
	virtual void VTable0x84();               // 0x497d80
	virtual void VTable0x88();               // 0x497ee0
	virtual void VTable0x8c();               // 0x498120

	void FUN_00497280();
	int FUN_004972a0(float p_time);
	int FUN_00497300(float p_time);
	int FUN_00497780();
	void FUN_00497820(int p_a);
	int FUN_004978b0(float p_time);
	int FUN_004979d0(float p_time);
	int FUN_00497a50(float p_time);
	void FUN_00497a90(sBonusHudSetup* p_setup);
	void FUN_00497b10();
	void FUN_00497be0();
	void FUN_00497d20();
	void FUN_00498100();
	void FUN_004981d0(sVec2* p_out, sVec3* p_pos);

	int m_unk0x58;                  // 0x58: pickups needed
	int m_unk0x5c;                  // 0x5c: won
	int m_unk0x60;                  // 0x60
	float m_unk0x64;                // 0x64: time left
	float m_unk0x68;                // 0x68: time limit
	float m_unk0x6c;                // 0x6c
	int m_unk0x70;                  // 0x70
	int m_unk0x74;                  // 0x74: collected
	int m_unk0x78;                  // 0x78: remaining
	int m_unk0x7c;                  // 0x7c
	int m_unk0x80;                  // 0x80: texture
	int m_unk0x84;                  // 0x84: texture
	sVec3 m_unk0x88;                // 0x88: target position
	int m_unk0x94;                  // 0x94
	union {
		cBonusPickup* m_unk0x98[16]; // 0x98
		cBonusPerson* m_people[16];  // 0x98 (cBonusPeople: the people to collect)
	};
	int m_unk0xd8;                  // 0xd8: number of pickups
	const char* m_unk0xdc;          // 0xdc: pickup model file name
	cBonusKart* m_unk0xe0;          // 0xe0
	cSoundVoice* m_unk0xe4;         // 0xe4
	cSoundVoice* m_unk0xe8;         // 0xe8
	cSoundVoice* m_unk0xec;         // 0xec
	int m_unk0xf0;                  // 0xf0
	cBonusSound* m_unk0xf4;         // 0xf4
	int m_unk0xf8;                  // 0xf8: state
	float m_unk0xfc;                // 0xfc
	cOverlayText* m_unk0x100;       // 0x100
	sOverlaySprite** m_unk0x104;    // 0x104
	sOverlaySprite* m_unk0x108;     // 0x108
	sOverlaySprite** m_unk0x10c;    // 0x10c
	sOverlaySprite* m_unk0x110;     // 0x110
	sOverlaySprite* m_unk0x114;     // 0x114
	sOverlaySprite* m_unk0x118;     // 0x118
	cOverlayText* m_unk0x11c;       // 0x11c
	float m_unk0x120;               // 0x120
	int m_unk0x124;                 // 0x124
	int m_unk0x128;                 // 0x128
	float m_unk0x12c;               // 0x12c
	float m_unk0x130;               // 0x130
	float m_unk0x134;               // 0x134
	float m_unk0x138;               // 0x138
	float m_unk0x13c;               // 0x13c
	float m_unk0x140;               // 0x140
	float m_unk0x144;               // 0x144
	float m_unk0x148;               // 0x148
	int m_unk0x14c;                 // 0x14c
	int m_unk0x150;                 // 0x150
	int m_unk0x154;                 // 0x154
	int m_unk0x158;                 // 0x158
};

// Slot 0x68 (0x4984f0, in the unit of cBonusMars) is shared by several bonus games. The original
// source probably had a common class for it; the name is a guess.
class cBonusCollectGame : public cBonusGame {
public:
	virtual void VTable0x68(cBonusPickup* p_pickup);
};

cBonusGame* FUN_00496760(int p_type);
int FUN_00498270(int p_index);

extern cUnk0x554480* g_unk0x554480;
extern cUnk0x554490* g_unk0x554490;
extern sUnk0x5544c4* g_unk0x5544c4;
extern sUnk0x53e3bc* g_unk0x53e3bc;
extern int g_unk0x554450;
extern int g_unk0x554454;
extern int g_unk0x554458;
extern cBonusGame* g_unk0x5544b4;
extern float g_unk0x54934c[]; // warning times (bonusgame.cpp)

#endif // BONUSGAME_H
