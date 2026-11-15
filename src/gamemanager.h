#ifndef GAMEMANAGER_H
#define GAMEMANAGER_H

#include "gameview.h"
#include "objectlist.h"
#include "specialglyphs.h"

// Parts of the "Game Manager" object (g_unk0x5543f8, a cObject built at 0x406fa0 in the unit
// before this one) and of the structures it contains that the unit at 0x40a870 - 0x40b3e0
// implements. None of the names are known; this header only holds what these functions touch.

// A name of up to eight wide characters ("--------" when empty; the default player names are
// "1UP" and "2UP").
// SIZE 0x14
struct sWideName {
	sWideName* FUN_0040aef0();                    // fill with eight '-'
	sWideName* FUN_0040af10(const char* p_name);  // widen p_name into this
	sWideName* FUN_0040af30(const wchar_t* p_name);

	wchar_t m_chars[10]; // 0x00
};

// A wide name followed by a value; the Game Manager has 25 of them at 0x374.
// SIZE 0x18
struct sWideSlot {
	sWideName m_name; // 0x00
	float m_unk0x14;  // 0x14 (g46: -1.0f in the constructor)
};

// The player setup at 0x130: a float and the two player names.
// SIZE 0x2c
struct sControlSetup {
	void FUN_0040ad30(const sWideName* p_name, int p_index); // store a player name

	float m_unk0x00;        // 0x00
	sWideName m_names[2];   // 0x04
};

// The thing a controller configuration is applied to (the vtable-less object at 0x4b7da0).
struct sInputEvent {
	void FUN_inline_Init(int p_mode, int p_value)
	{
		m_unk0x0c = 0;
		m_unk0x08 = p_mode;
		if (p_mode == 1) {
			m_unk0x0c = 0;
		}
		else if (p_mode == 3) {
			m_unk0x0c = p_value;
		}
	}

	int m_unk0x00; // 0x00
	int m_unk0x04; // 0x04
	int m_unk0x08; // 0x08
	int m_unk0x0c; // 0x0c
	int m_unk0x10; // 0x10
	int m_unk0x14; // 0x14
};

class cControlSink {
public:
	// A view of cControllerRecord (controller.h); sInputEvent is its sControllerBinding.
	void FUN_004b7da0(sInputEvent* p_event)
	{
		((cControllerRecord*) this)->FUN_004b7da0((const sControllerBinding*) p_event);
	}

	char m_unk0x00[0x14];
	int m_unk0x14; // 0x14
};

// One player's controller configuration, 0xac bytes; the Game Manager has two at 0x1e4.
// SIZE 0xac
struct sControllerConfig {
	void FUN_0040ad60(cControlSink* p_sink); // send the configuration to the sink

	int m_unk0x00;           // 0x00
	int m_mode;              // 0x04 1 or 3
	int m_unk0x08;           // 0x08
	int m_unk0x0c[2][2];     // 0x0c two pairs { kind, value }
	int m_unk0x1c[9][2];     // 0x1c nine pairs, used when m_mode is 1
	int m_unk0x64[9][2];     // 0x64 nine pairs, used otherwise
};

// One 0x18 byte entry of the table that g_unk0x53e3c0->m_unk0x0c points to.
// SIZE 0x18
struct sTableEntry {
	int m_unk0x00[6];
};

// A table of sTableEntry: a first block indexed [a * 5 + b - 1] (b from 1 to 5) and, from
// entry 50 on, a second block indexed [50 + a * 2 + b]. The table object itself starts with
// the entries (the -1 puts entry 0 at the object's address).
class sEntryTable {
public:
	void FUN_0040af60(int p_a, int p_b, const sTableEntry* p_entry);
	void FUN_0040af90(int p_a, int p_b, const sTableEntry* p_entry);
	sTableEntry* FUN_0040afc0(int p_a, int p_b);
	sTableEntry* FUN_0040afe0(int p_a, int p_b);
};

// Set of unlocked things, 0x20 bytes, at 0x350 of the Game Manager: two bit masks and a list of
// up to five ids.
// SIZE 0x20
struct sUnlockSet {
	void FUN_0040b000();
	void FUN_0040b040();
	int FUN_0040b070(int p_id);          // index of p_id in the list, or -1
	void FUN_0040b0a0(unsigned int p_id);
	void FUN_0040b0d0(int p_a, int p_b);
	int FUN_0040b0f0(int p_a, int p_b);
	void FUN_0040b120(unsigned int p_bit);
	int FUN_0040b140(unsigned int p_bit);
	void FUN_0040b160(int p_a, int p_b, int p_c);
	int FUN_0040b1b0(int p_a, int p_b);
	int FUN_0040b1e0(int p_a);
	void FUN_0040b200(int p_a, int p_b);
	int FUN_0040b220(int p_a, int p_b);
	void FUN_0040b250(const sUnlockSet* p_other); // merge
	void FUN_0040b2c0(int p_a, int p_b);
	int FUN_0042b200(int p_a);                    // not in this unit

	unsigned int m_unk0x00; // 0x00
	unsigned int m_unk0x04; // 0x04
	int m_ids[5];           // 0x08 -1 terminated
	unsigned int m_unk0x1c; // 0x1c
};

// Five slot numbers (reset to 0 - 4), 0x1c bytes.
// SIZE 0x1c
struct sSlotOrder {
	void FUN_0040b020();

	int m_unk0x00;     // 0x00
	int m_unk0x04;     // 0x04
	int m_order[5];    // 0x08
};

// A set of flags of two things (ids 0x0f and 0x25).
// SIZE 0x04
struct sTrackFlags {
	void FUN_0040b340();
	void FUN_0040b350();
	void FUN_0040b360(int p_id);
	int FUN_0040b390(int p_id);
	void FUN_0040b3d0(const unsigned int* p_other);

	unsigned int m_flags; // 0x00
};

// A slot of the Game Manager's table at 0xa7c (stride 0x2f4).
// SIZE 0x2f4
struct sGmSlot {
	int m_unk0x00;
	char m_unk0x04[0x2f0];
};

// Pointer members typed with the names of branch w/g46's gamemgr.h (the superset of this header,
// to be merged into it): forward declarations only.
class cGmPauseDetector;
class cGmObj0x70;
class cLocalisation;
class cGmObj0x7c;
class cGmObj0x80;
class cGmObj0x84;
class cGmObj0x8c;
class cGmObj0x90;
class cGmObj0x94;
class cGmObj0x98;
class cGmObj0x9c;
class cGmObj0xa4;
class cGmObj0xa8;
class cGmObj0xb0;
class cGmObj0xb4;
class cGmObj0xb8;
class cGmObj0xbc;
class cGmObj0xc8;
class cGmObj0xcc;
class cGmObj0x5544cc;
struct sGmTextList;
class cGmWorld;
class cGmCar;
struct sGmPlayerRec;
class cGmObj0x9bdc;

// Two groups of four ints (g46's sGmInt4x2; its constructor clears them).
struct sGmInt4x2 {
	int m_v[2][4];
};

// A table of 25 wide slots (g46: built with the vector constructor iterator).
// SIZE 0x258
struct sWideSlotTable {
	sWideSlot m_slots[25];
};

// The Game Manager object: a cObject (name "Game Manager", built from its own description).
// It is the object g_unk0x5543f8 itself (w/g46: vtable 0x52f528; factoryrefs.h still has the
// cUnk0x5543f8 placeholder for it). Layout agrees with w/g46 gamemgr.h.
// SIZE 0x9be0
class cGameManager : public cObject {
public:
	void FUN_0040a970();  // reset the whole manager
	void FUN_0040abc0();  // reset the race state

	int FUN_0040a540(int p_a, int* p_out); // not in this unit
	void FUN_0040a000(sControllerConfig* p_config, int p_a, int p_b); // not in this unit
	void FUN_0040a290(int p_a, int p_b);   // not in this unit

	int m_unk0x58;               // 0x58
	int m_unk0x5c;               // 0x5c
	int m_unk0x60;               // 0x60
	int m_unk0x64;               // 0x64
	int m_unk0x68;               // 0x68
	cGmPauseDetector* m_unk0x6c; // 0x6c
	cGmObj0x70* m_unk0x70;       // 0x70
	cLocalisation* m_unk0x74;    // 0x74
	cHudResources* m_unk0x78;    // 0x78 the object at 0x554470 (g46: cGmObj0x78, the "Secondary Manager")
	cGmObj0x7c* m_unk0x7c;       // 0x7c
	cGmObj0x80* m_unk0x80;       // 0x80
	cGmObj0x84* m_unk0x84;       // 0x84
	cObject* m_unk0x88;          // 0x88
	cGmObj0x8c* m_unk0x8c;       // 0x8c
	cGmObj0x90* m_unk0x90;       // 0x90
	cGmObj0x94* m_unk0x94;       // 0x94
	cGmObj0x98* m_unk0x98;       // 0x98
	cGmObj0x9c* m_unk0x9c;       // 0x9c
	cObject* m_unk0xa0;          // 0xa0
	cGmObj0xa4* m_unk0xa4;       // 0xa4
	cGmObj0xa8* m_unk0xa8;       // 0xa8
	cObject* m_unk0xac;          // 0xac
	cGmObj0xb0* m_unk0xb0;       // 0xb0
	cGmObj0xb4* m_unk0xb4;       // 0xb4
	cGmObj0xb8* m_unk0xb8;       // 0xb8
	cGmObj0xbc* m_unk0xbc;       // 0xbc
	cObject* m_unk0xc0;          // 0xc0
	cObject* m_unk0xc4;          // 0xc4
	cGmObj0xc8* m_unk0xc8;       // 0xc8
	cGmObj0xcc* m_unk0xcc;       // 0xcc
	cObject* m_unk0xd0;          // 0xd0
	cGmObj0x5544cc* m_unk0xd4;   // 0xd4
	sGmTextList* m_unk0xd8;      // 0xd8
	cGmWorld* m_unk0xdc;         // 0xdc
	int m_unk0xe0;               // 0xe0
	cCamera* m_unk0xe4[3];       // 0xe4
	cGmCar* m_unk0xf0[8];        // 0xf0
	sGmPlayerRec* m_unk0x110[8]; // 0x110
	sControlSetup m_unk0x130;               // 0x130
	int m_unk0x15c[25];                     // 0x15c
	int m_unk0x1c0;                         // 0x1c0
	int m_unk0x1c4;                         // 0x1c4
	float m_unk0x1c8;                       // 0x1c8
	float m_unk0x1cc;                       // 0x1cc
	int m_unk0x1d0;                         // 0x1d0
	int m_unk0x1d4;                         // 0x1d4
	int m_unk0x1d8;                         // 0x1d8
	int m_unk0x1dc;                         // 0x1dc
	int m_unk0x1e0;                         // 0x1e0
	sControllerConfig m_unk0x1e4[2];        // 0x1e4
	int m_unk0x33c;                         // 0x33c
	int m_unk0x340;                         // 0x340
	int m_unk0x344;                         // 0x344
	int m_unk0x348;                         // 0x348
	int m_unk0x34c;                         // 0x34c
	sUnlockSet m_unk0x350;                  // 0x350
	sTrackFlags m_unk0x370;                 // 0x370
	sWideSlot m_unk0x374[25];               // 0x374
	sWideSlotTable m_unk0x5cc[1];           // 0x5cc
	sWideSlotTable m_unk0x824[1];           // 0x824
	sGmSlot m_unk0xa7c[0x28];               // 0xa7c
	sGmInt4x2 m_unk0x809c;                  // 0x809c
	int m_unk0x80bc[2];                     // 0x80bc
	int m_unk0x80c4[2];                     // 0x80c4
	int m_unk0x80cc;                        // 0x80cc
	int m_unk0x80d0;                        // 0x80d0
	int m_unk0x80d4;                        // 0x80d4
	int m_unk0x80d8;                        // 0x80d8
	int m_unk0x80dc;                        // 0x80dc
	int m_unk0x80e0;                        // 0x80e0
	unsigned int m_unk0x80e4;               // 0x80e4
	char m_unk0x80e8[0x4];
	int m_unk0x80ec;                        // 0x80ec
	char m_unk0x80f0[0x4];
	int m_unk0x80f4;                        // 0x80f4
	int m_unk0x80f8;                        // 0x80f8
	int m_unk0x80fc;                        // 0x80fc
	int m_unk0x8100;                        // 0x8100
	int m_unk0x8104;                        // 0x8104
	int m_unk0x8108;                        // 0x8108
	float m_unk0x810c;                      // 0x810c
	int m_unk0x8110;                        // 0x8110
	int m_unk0x8114[8];                     // 0x8114
	int m_unk0x8134;                        // 0x8134
	char m_unk0x8138[0x1a20];
	int m_unk0x9b58;                        // 0x9b58
	int m_unk0x9b5c;                        // 0x9b5c
	char m_unk0x9b60[0x9bdc - 0x9b60];
	cGmObj0x9bdc* m_unk0x9bdc;              // 0x9bdc
};

// A view of the glyph / name table g_unk0x679b74 (cUnk0x679b74, specialglyphs.h) as far as the player
// names use it.
class cUnk0x679b74Names {
public:
	void FUN_00433750(const sWideName* p_name, int p_index)
	{
		((cUnk0x679b74*) this)->FUN_00433750((const wchar_t*) p_name, p_index);
	}
};

extern const int g_unk0x53ee68[25];      // default values of the table at 0x15c
extern const char* g_unk0x53ed7c[8];     // car file names of the eight default players
extern char g_unk0x570e08[];             // address stored in a player slot
void FUN_00403380(const char* p_name, void* p_buf); // carbuilder.cpp (reads 0x2f4 bytes)
inline void FUN_00403380(const sFileName& p_src, sFileName* p_dst) { FUN_00403380((const char*) &p_src, (void*) p_dst); }

// Sets up the eight default players in the "Game Manager" data (0x53e3c0).
void FUN_0040ac30();

#endif // GAMEMANAGER_H
