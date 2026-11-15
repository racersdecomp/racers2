#ifndef AICOMMON_H
#define AICOMMON_H

#include "objectlist.h"

// Declarations shared by the AI units (0x4483b0 aisupervisor.cpp and 0x455ae0 carai.cpp).

// An object the AI talks to (the driver's controller?): it has a state at +0x180 (7 and 4 are the
// values the AI code tests for). Virtual 0x3c takes a message name and its data. Names are guesses.
class cAIEntity {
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
	virtual void VTable0x3c(const sName24* p_name, void* p_data);

	char m_unk0x04[0x180 - 4];
	int m_unk0x180; // 0x180
	int m_unk0x184; // 0x184
	char m_unk0x188[8];
	float m_unk0x190; // 0x190
};

// The object the global at 0x5544a4 points at (message hub, the events of the game). Slot 0x3c
// sends a message to every listener; 0x490130 finds the entity registered for a key.
class cAIEvents {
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
	virtual void VTable0x3c(const sName24* p_name, void* p_data);

	cAIEntity* FUN_00490130(void* p_key); // 0x490130: find the entity (by key) in the table at +0x19c
};

// The game state object that 0x53e3c0 points at. Only the used fields are named.
class cAIObject;

struct sAIGame {
	int m_unk0x00;  // 0x00
	int m_unk0x04;  // 0x04
	int m_unk0x08;  // 0x08
	int m_unk0x0c;  // 0x0c
	int m_unk0x10;  // 0x10
	char m_unk0x14[0x28 - 0x14];
	cAIObject* m_unk0x28[4]; // 0x28 the players
};

extern sAIGame* g_unk0x53e3c0;

// The mode-4 object at 0x554474 (only some fields are used here).
struct sAIMode {
	char m_unk0x00[0x58];
	int m_unk0x58;            // 0x58
	char m_unk0x5c[8];
	class cCheckPointSupervisor* m_unk0x64; // 0x64
};

extern int g_unk0x554450; // current game mode
extern sAIMode* g_unk0x554474;

extern cAIEvents* g_unk0x5544a4;
extern sName24 g_unk0x576ff8;
extern sName24 g_unk0x577010;
extern sName24 g_unk0x576f50;
extern sName24 g_unk0x576f68;
extern sName24 g_unk0x576f80;
extern sName24 g_unk0x576f98;
extern sName24 g_unk0x576fc8;
extern sName24 g_unk0x576fe0;
extern sName24 g_unk0x577030;
extern sName24 g_unk0x577048;
extern sName24 g_unk0x577060;
extern sName24 g_unk0x577078;

#endif // AICOMMON_H
