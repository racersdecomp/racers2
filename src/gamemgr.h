#ifndef GAMEMGR_H
#define GAMEMGR_H

#include "gamemanager.h"
#include "battlemanager.h"
#include "hudwidget.h"
#include "startlights.h"
#include "terrain.h"
#include "mousecursor.h"

#include "objectlist.h"
#include "chardb.h" // cUnk0x554494, the base of cGmObj0x9c (Bodypart Manager)
#include "layermanager.h" // cUnk0x534b18, the base of cGmWorld
#include "pausemode.h" // sObjectDescHeader
#include "random.h"
#include "camera.h"
#include "localisation.h"
#include "overlay.h"
#include "impactsounds.h"
#include "voiceplayer.h"   // cVoicePlayer (0x98), cUnk0x55448c (0x94)
#include "screenprinter.h" // cScreenPrinter (0x9bdc)
#include "unk4337b0.h"     // cUnk0x4338c0 (0xd4)
#include "gameprogress.h"   // cSaveGame (0x8c)
#include "foyer.h"          // cUnk0x55447c (0x84, Foyer Manager)
#include "pickupmanager.h"  // cPickupManager (0xac, Weapons Manager)
#include "specialglyphs.h"  // cUnk0x679b74 (0xb4)
#include "fontset.h"        // cFontSet (0xcc)

// Unit 0x406dd0 - 0x40a870: the "Game Manager" object (g_unk0x5543f8, a cObject built at 0x406fa0)
// and the helpers that set up and tear down a race. This header holds only the parts of the
// manager and of the structures it contains that this unit touches; the unit at 0x40a870 -
// 0x40b3e0 (branch w/g2, src/gamemanager.h) defines the same class from the other side, so the
// two class definitions have to be merged (this one is a superset of the layout; names agree).

// A cObject subclass without members or virtual overrides (vtable 0x52f63c).
// VTABLE: LEGORACERS2 0x52f63c
class cUnk0x52f63c : public cObject {
public:
	cUnk0x52f63c(sObjectDesc* p_desc); // 0x407f00
};

// The address of one entry of sGmTextList::m_items: the helpers of the race manager unit take it as
// their this (the previous entry is at this[-1]).
struct sGmTextSlot {
	inline void FUN_0040e360(int p_id, const sOverlayTextDesc* p_desc, float p_delta, int p_flag); // create a text under the previous one
	inline float FUN_0040e430();                                                                    // bottom edge of the text
	inline void FUN_0040e450();                                                                     // shrink it to fit the screen

	cOverlayText* m_text; // 0x00
};

// A set of overlay texts that a screen owns (count, pointers, a scroll window, and a flag at 0x2ec).
// SIZE 0x2f0
struct sGmTextList {
	sGmTextList()
	{
		for (int i = 0; i < 180; i++) {
			m_items[i] = 0;
		}

		m_count = 0;
		m_active = 0;
	}

	void FUN_004086a0(); // free the texts
	void FUN_0040c460(); // credits: create the texts (racemanager.cpp)

	int m_count;                 // 0x00
	cOverlayText* m_items[180];  // 0x04
	float m_unk0x2d4;            // 0x2d4 top of the first text
	sVec2 m_unk0x2d8;            // 0x2d8 visible window, top left (texts whose bottom edge is above m_y are hidden)
	sVec2 m_unk0x2e0;            // 0x2e0 visible window, bottom right (texts whose top edge is below m_y are hidden)
	float m_unk0x2e8;            // 0x2e8 scroll step per frame
	int m_active;                // 0x2ec
};

// One of the eight records at 0x110 (0x5c bytes): a description header and copies of per-player
// values from the game data.
// SIZE 0x5c
struct sGmPlayerRec {
	sGmPlayerRec(const sObjectDescHeader& p_head, const int* p_src) : m_head(p_head)
	{
		m_unk0x34 = p_src[0];
		m_unk0x3c = p_src[2];
		m_unk0x40 = p_src[3];
		m_unk0x44 = p_src[6];
		m_unk0x48 = 0;
		m_unk0x4c = p_src[7];
		m_unk0x50 = p_src[0xce];
		m_unk0x54 = p_src[0xcf];
		m_unk0x58 = p_src[0xd0];
	}

	sObjectDescHeader m_head;    // 0x00
	int m_unk0x34;               // 0x34
	int m_unk0x38;               // 0x38 (not set)
	int m_unk0x3c;               // 0x3c
	int m_unk0x40;               // 0x40
	int m_unk0x44;               // 0x44
	int m_unk0x48;               // 0x48
	int m_unk0x4c;               // 0x4c
	int m_unk0x50;               // 0x50
	int m_unk0x54;               // 0x54
	int m_unk0x58;               // 0x58
};

// Typed windows on objects that are decompiled elsewhere (or not at all yet). Their methods and
// constructors are placeholders in stubs.cpp (// STUB:) and go when the owning units are merged;
// the sizes are those allocated by the Game Manager's init function (0x407250) and the pads keep
// them. Classes derived from cObject get a placeholder constructor that only runs cObject's.

class cGmPlayer;


// The "Race Manager" (0x7c bytes, ctor 0x40b9c0) is racemanager.h sUnk0x554474 (cGmObj0x7c is a typedef).

// The "Battle Manager" (0xc4 bytes, ctor 0x406040) is battlemanager.h cBattleManager.



// The "Bodypart Manager" (0x49c bytes, vtable 0x52f584; its constructor is inline in 0x407250 and
// copies eight file names). It is the character database chardb.h cUnk0x554494 (loader in slot 4,
// size getter 0x407f30 in slot 20); this subclass only adds the inline constructor.
// SIZE 0x49c
// VTABLE: LEGORACERS2 0x52f584
class cGmObj0x9c : public cUnk0x554494 {
public:
	cGmObj0x9c(sObjectDescHeader* p_desc, const sFileName* p_files) : cUnk0x554494((sObjectDesc*) p_desc)
	{
		*(sFileName*) &m_names[0] = p_files[0];
		*(sFileName*) &m_names[1] = p_files[1];
		*(sFileName*) &m_names[2] = p_files[2];
		*(sFileName*) &m_names[3] = p_files[3];
		*(sFileName*) &m_names[4] = p_files[4];
		*(sFileName*) &m_names[5] = p_files[5];
		*(sFileName*) &m_names[6] = p_files[6];
		*(sFileName*) &m_names[7] = p_files[7];
	}
};

// The "Menu Manager" (0x2b4 bytes, ctor 0x41c310) is frontend.h cFrontEnd.

// A plain object with a vtable of two slots (0x52f57c) that is not a cObject (0xa4 bytes). Its
// constructor is inline in 0x407250.
// SIZE 0xa4
class cGmObj0xb4 {
public:
	// Init list: the original stores the four fields BEFORE the vptr (hierscan VPTR-LAST).
	cGmObj0xb4() : m_unk0x54(0), m_unk0x98(0), m_unk0x9c(0), m_unk0xa0(0) {}

	// The real class is specialglyphs.h cUnk0x679b74 (its m_unk0x00 is this vtable pointer).
	virtual void VTable0x00() { ((cUnk0x679b74*) this)->FUN_004334c0(); } // 0x4334c0 init
	virtual void VTable0x04() { ((cUnk0x679b74*) this)->FUN_00433640(); } // 0x433640 shut down
	void FUN_00433680() { ((cUnk0x679b74*) this)->FUN_00433680(); }
	void FUN_00433700() { ((cUnk0x679b74*) this)->FUN_00433700(); }

	char m_unk0x04[0x54 - 0x04];
	int m_unk0x54;               // 0x54
	char m_unk0x58[0x98 - 0x58];
	int m_unk0x98;               // 0x98
	int m_unk0x9c;               // 0x9c
	int m_unk0xa0;               // 0xa0
};

// The "Network App Layer" (0x2b0c bytes, ctor 0x4935b0).
// SIZE 0x2b0c
class cGmObj0xb8 : public cObject {
public:
	cGmObj0xb8(sObjectDescHeader* p_desc); // 0x4935b0
	void FUN_00494a50();

	char m_unk0x58[0x5c - 0x58];
	int m_unk0x5c;               // 0x5c (3 = the network layer is active)
	char m_unk0x60[0x2b0c - 0x60];
};

// 0x20 bytes, ctor 0x42ce60 (no arguments), destructor body 0x42ce80.
// SIZE 0x20
class cGmObj0xcc {
public:
	// The real class is fontset.h cFontSet (gamemgr.cpp allocates that one).
	void FUN_0042ce80() { ((cFontSet*) this)->FUN_0042ce80(); }
	void FUN_0042cef0(int p_a) { ((cFontSet*) this)->FUN_0042cef0(p_a); }
	void FUN_0042d020(int p_a) { ((cFontSet*) this)->FUN_0042d020(p_a); }

	char m_unk0x00[0x20];
};

// The saved game (0x3c74 bytes, ctor 0x410fc0): gameprogress.h cSaveGame.


// The "Pause Detector": cUnk0x52f63c's constructor, then its own vtable (0x52f5ec).
// SIZE 0x58
class cGmPauseDetector : public cUnk0x52f63c {
public:
	cGmPauseDetector(sObjectDesc* p_desc) : cUnk0x52f63c(p_desc) {}
};

// The "KillSphereSupervisor" (600 bytes, ctor 0x4b5460).
class cGmObj0xc0 : public cObject {
public:
	cGmObj0xc0(sObjectDescHeader* p_desc); // 0x4b5460

	char m_unk0x58[600 - 0x58];
};


// The "HUD Manager" (0x3f4 bytes, ctor 0x432e40), built from a description with one more field.
struct sGmHudDesc {
	sGmHudDesc(const sObjectDescHeader& p_head, int p_mode) : m_head(p_head), m_mode(p_mode) {}

	sObjectDescHeader m_head; // 0x00
	int m_mode;               // 0x34
};

// The HUD Manager (0x88) is hud.h cHudManager (SIZE 0x3f4, ctor 0x432e40 takes sGmHudDesc as sObjectDesc).

// The "CP Supervisor" (an object found by name).
class cGmCpSupervisor : public cObject {
public:
	char m_unk0x58[0x60 - 0x58];
	int m_unk0x60;               // 0x60
	int m_unk0x64;               // 0x64
};

// The object that FUN_00496760 returns: slot 21 (0x54) takes a track index.
class cGmObj0xbc : public cObject {
public:
	virtual int VTable0x50() { return 0; }
	virtual void VTable0x54(int p_track) {}
};

// The object FUN_0047e360 returns: a mode and a player.
class cGmObj0x47e360 {
public:
	char m_unk0x00[0x58];
	int m_unk0x58;               // 0x58
	void* m_unk0x5c;             // 0x5c
};

// FUN_0047e360 is unk5331f0.h's (returns cUnk0x5331f0*, viewed as cGmObj0x47e360).
int FUN_0042af30();



// The movie player cGmMoviePlayer / FUN_0049a390: gameflow.h.

// The renderer g_unk0x549dfc through the slots this unit calls (0x08 and 0x188).
class cGmRenderer {
public:
	virtual void VTable0x00();
	virtual void VTable0x04();
	virtual int VTable0x08(int p_a);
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
	virtual void VTable0x100();
	virtual void VTable0x104();
	virtual void VTable0x108();
	virtual void VTable0x10c();
	virtual void VTable0x110();
	virtual void VTable0x114();
	virtual void VTable0x118();
	virtual void VTable0x11c();
	virtual void VTable0x120();
	virtual void VTable0x124();
	virtual void VTable0x128();
	virtual void VTable0x12c();
	virtual void VTable0x130();
	virtual void VTable0x134();
	virtual void VTable0x138();
	virtual void VTable0x13c();
	virtual void VTable0x140();
	virtual void VTable0x144();
	virtual void VTable0x148();
	virtual void VTable0x14c();
	virtual void VTable0x150();
	virtual void VTable0x154();
	virtual void VTable0x158();
	virtual void VTable0x15c();
	virtual void VTable0x160();
	virtual void VTable0x164();
	virtual void VTable0x168();
	virtual void VTable0x16c();
	virtual void VTable0x170();
	virtual void VTable0x174();
	virtual void VTable0x178();
	virtual void VTable0x17c(int p_a);
	virtual void VTable0x180();
	virtual int VTable0x184();
	virtual void VTable0x188(int p_a);
};

// One object record of a world file (.WRL): the record header (tag 'OBMG', class name, description
// version), the description size, then the description itself (m_descSize bytes, of which only the
// common head is typed here). See notes/workers/z1.md for the file format.
struct sGmWorldRecord {
	sObjectRecordHeader m_header; // 0x00
	int m_descSize;               // 0x20
	sObjectDesc m_desc;           // 0x24 (variable size)
};

// The world object that is created for a race (0x345c bytes, constructed by 0x49ae10): it loads a
// world file (slot 4, 0x49ae80) and creates and initialises its objects by layer (0x49b190, 0x49b340).
// SIZE 0x345c
// VTABLE: LEGORACERS2 0x534ac8
class cGmWorld : public cUnk0x534b18 {
public:
	// FUNCTION: LEGORACERS2 0x403910 FOLDED
	int VTable0x14() { return 0; }
	cGmWorld(const char* p_name); // 0x49ae10: p_name points to a 0x80-byte file name

	void FUN_004a2f10(); // vtable+0x10, 0x49ae80: load the world file
	void FUN_004a2fe0(); // vtable+0x1c, 0x49b120: shut down

	void FUN_0049b190(const sName24& p_name, int p_a); // push a frame: create the objects of a layer
	void FUN_0049b2e0(const sName24& p_name);         // pop a frame: delete its objects
	void FUN_0049b340(float p_from, float p_to);      // initialise the objects of every frame
	void FUN_0049b4d0();                              // shut down the objects of every frame

	// One frame of the nested load stack (0x24 bytes): the layer name, then the objects it owns.
	struct sFrame {
		sName24 m_name; // 0x00 layer name ("Static", "Track 1", "Foyer", ...)
		int m_first;    // 0x18 index of its first object in the object list
		int m_count;    // 0x1c number of objects it owns
		int m_unk0x20;  // 0x20 wanted state of layer bit 0xfd (1 for "Static")
	};

	// m_fileName (0x58, from the base): the world file name
	sGmWorldRecord* m_recordBuffer;  // 0xd8 the kept records, copied together
	int m_numRecords;                // 0xdc
	sGmWorldRecord* m_records[0xc80]; // 0xe0 pointers into m_recordBuffer
	cLayerManager* m_layerManager;   // 0x32e0 created from the record named "ceLayerManager"
	int m_numObjects;                // 0x32e4
	cObject** m_objects;             // 0x32e8 objects in creation order
	cObject** m_sortedObjects;       // 0x32ec the same, stably sorted by type category
	int m_numFrames;                 // 0x32f0
	sFrame m_frames[10];             // 0x32f4
};

void FUN_0042a860();
// FUN_0045ba20: stubs_g6.h (inline, cCinematicManager::FUN_0045ba20).
void FUN_0047e3b0();
void FUN_0045ba70();

// A car (the pointers at 0xf0).
class cGmCar {
public:
	char m_unk0x00[0x170];
	int m_unk0x170;              // 0x170
};

// An object with a player index at 0x58 (a cObject subclass).
class cGmPlayerObj {
public:
	char m_unk0x00[0x58];
	int m_unk0x58;               // 0x58
};

// A player object (a cObject subclass; the pointer at 0x11c is an allocation of its own).
class cGmPlayer : public cObject {
public:
	char m_unk0x58[0x11c - 0x58];
	void* m_unk0x11c;            // 0x11c
};

// A view of sGameState (terrain.h) as far as this unit uses it.
struct sGmGameData {
	int m_unk0x00;               // 0x00
	int m_unk0x04;               // 0x04
	int m_unk0x08;               // 0x08
	int m_unk0x0c;               // 0x0c
	int m_unk0x10;               // 0x10
	int m_unk0x14;               // 0x14
	int m_unk0x18;               // 0x18 number of players
	int m_unk0x1c;               // 0x1c
	float m_unk0x20;             // 0x20
	char m_unk0x24[0x04];
	cGmPlayer* m_unk0x28[8]; // 0x28
	char m_unk0x48[0x328];
	unsigned int m_unk0x370; // 0x370
	int m_unk0x374;              // 0x374
};

// The game state at g_unk0x53e3c0 (sGameState, terrain.h) through the fields this unit uses.
#define g_gmData ((sGmGameData*) g_unk0x53e3c0)

// Bits of sCameraDesc::m_unk0x60 as this unit sets them.
struct sGmCameraBits {
	unsigned int m_camera : 3;
	unsigned int m_b3 : 1;
	unsigned int m_b4 : 1;
	unsigned int m_b56 : 2;
	unsigned int m_b7 : 1;
};

// sCameraDesc (camera.h) without constructors: the original builds it as plain stack data.
// SIZE 0x68
struct sGmCameraDesc {
	char m_head[0x34];     // 0x00 an sObjectDescHeader
	int m_viewport[4];     // 0x34 x, y, width, height
	sQuat m_rot;           // 0x44
	sVec3 m_pos;           // 0x54
	sGmCameraBits m_bits;  // 0x60
	float m_unk0x64;             // 0x64
};


int FUN_004a4bc0(const char* p_path); // file.cpp

extern char g_unk0x5542f4[0x100];
extern sFileName g_uniqueBricksFile; // 0x5538c8 (uniquebricks.cpp)
extern char g_unk0x53e3c4[9][4];

#endif // GAMEMGR_H
