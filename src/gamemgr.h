#ifndef GAMEMGR_H
#define GAMEMGR_H

#include "gamemanager.h"
#include "hudwidget.h"
#include "startlights.h"
#include "terrain.h"

#include "objectlist.h"
#include "pausemode.h" // sObjectDescHeader
#include "random.h"
#include "camera.h"
#include "localisation.h"
#include "overlay.h"
#include "impactsounds.h"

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

	int m_count;                 // 0x00
	cOverlayText* m_items[180];  // 0x04
	int m_unk0x2d4;              // 0x2d4
	int m_unk0x2d8;              // 0x2d8
	float m_unk0x2dc;            // 0x2dc lowest visible bottom edge
	int m_unk0x2e0;              // 0x2e0
	float m_unk0x2e4;            // 0x2e4 highest visible top edge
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

// The "Foyer Manager" (0x15c bytes, ctor 0x43a2f0).
// SIZE 0x15c
class cGmObj0x84 : public cObject {
public:
	cGmObj0x84(sObjectDescHeader* p_desc); // 0x43a2f0
	void FUN_0043ae20(int p_a);
	void FUN_0043ad60(int p_a);
	void FUN_0043a3d0();

	char m_unk0x58[0x64 - 0x58];
	void* m_unk0x64;             // 0x64
	char m_unk0x68[0xe4 - 0x68];
	int m_unk0xe4;               // 0xe4
	int m_unk0xe8;               // 0xe8 (the explore flag, read by 0x4095e0)
	char m_unk0xec[0x15c - 0xec];
};

// The "Race Manager" (0x7c bytes, ctor 0x40b9c0).
// SIZE 0x7c
class cGmObj0x7c : public cObject {
public:
	cGmObj0x7c(sObjectDescHeader* p_desc); // 0x40b9c0
	void FUN_0040eb50();
	void FUN_0040eb40();

	int m_unk0x58;               // 0x58
	char m_unk0x5c[0x64 - 0x5c];
	cObject* m_unk0x64;          // 0x64 the "CP Supervisor"
	cObject* m_unk0x68;          // 0x68 the "AI Supervisor"
	char m_unk0x6c[0x7c - 0x6c];
};

// The "Battle Manager" (0xc4 bytes, ctor 0x406040).
// SIZE 0xc4
class cGmObj0x80 : public cObject {
public:
	cGmObj0x80(sObjectDescHeader* p_desc); // 0x406040

	int m_unk0x58;               // 0x58
	char m_unk0x5c[0xc4 - 0x5c];
};

// The "Text Box Manager" (0x5c bytes, ctor 0x438e50).
// SIZE 0x5c
class cGmObj0x94 : public cObject {
public:
	cGmObj0x94(sObjectDescHeader* p_desc); // 0x438e50
	void FUN_00439030();

	char m_unk0x58[0x5c - 0x58];
};

// The "NPC Text Manager" (0x70 bytes, ctor 0x45f9e0).
// SIZE 0x70
class cGmObj0x98 : public cObject {
public:
	cGmObj0x98(sObjectDescHeader* p_desc); // 0x45f9e0
	void FUN_004603e0(int p_a);
	void FUN_00460190(int p_a);

	char m_unk0x58[0x70 - 0x58];
};

// The "Bodypart Manager" (0x49c bytes, vtable 0x52f584; its constructor is inline in 0x407250 and
// copies eight file names). Slot 20 is FUN_00407f30.
// SIZE 0x49c
class cGmObj0x9c : public cObject {
public:
	cGmObj0x9c(sObjectDescHeader* p_desc, const sFileName* p_files) : cObject(9, (sObjectDesc*) p_desc, 0)
	{
		for (int i = 0; i < 8; i++) {
			m_files[i] = p_files[i];
		}
	}

	void FUN_0044e190(int p_a, int p_b, int p_c);

	sFileName m_files[8]; // 0x58 heads, torsos, legs, faces, alien heads, alien torsos, rama heads, rama torsos
	char m_unk0x458[0x49c - 0x458];
};

// The "Menu Manager" (0x2b4 bytes, ctor 0x41c310).
// SIZE 0x2b4
class cGmObj0xb0 : public cObject {
public:
	cGmObj0xb0(sObjectDescHeader* p_desc); // 0x41c310
	void FUN_0041c500(int p_a);
	void FUN_0041c680(int p_a);
	void FUN_0041c6d0();

	char m_unk0x58[0x2b4 - 0x58];
};

// A plain object with a vtable of two slots (0x52f57c) that is not a cObject (0xa4 bytes). Its
// constructor is inline in 0x407250.
// SIZE 0xa4
class cGmObj0xb4 {
public:
	cGmObj0xb4()
	{
		m_unk0x54 = 0;
		m_unk0x98 = 0;
		m_unk0x9c = 0;
		m_unk0xa0 = 0;
	}

	virtual void VTable0x00(); // 0x4334c0 init
	virtual void VTable0x04(); // 0x433640 shut down
	void FUN_00433680();
	void FUN_00433700();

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
	cGmObj0xcc(); // 0x42ce60
	void FUN_0042ce80();
	void FUN_0042cef0(int p_a);
	void FUN_0042d020(int p_a);

	char m_unk0x00[0x20];
};

// 0x3c74 bytes, ctor 0x410fc0 (no arguments).
// SIZE 0x3c74
class cGmObj0x8c {
public:
	cGmObj0x8c(); // 0x410fc0
	void* FUN_00411760();

	char m_unk0x00[0x3c74];
};

// 0x15ec bytes, ctor 0x434240 (no arguments).
// SIZE 0x15ec
class cGmObj0x90 {
public:
	cGmObj0x90(); // 0x434240

	char m_unk0x00[0x15ec];
};

// The "ScreenPrinter" (0x68 bytes, ctor 0x45f770).
// SIZE 0x68
class cGmObj0x9bdc : public cObject {
public:
	cGmObj0x9bdc(sObjectDescHeader* p_desc); // 0x45f770
	void FUN_0045f8d0();

	char m_unk0x58[0x68 - 0x58];
};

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

// The "Weapons Manager" (0x498 bytes, ctor 0x48fdd0).
class cGmObj0xac : public cObject {
public:
	cGmObj0xac(sObjectDescHeader* p_desc); // 0x48fdd0

	char m_unk0x58[0x498 - 0x58];
};

// The "HUD Manager" (0x3f4 bytes, ctor 0x432e40), built from a description with one more field.
struct sGmHudDesc {
	sGmHudDesc(const sObjectDescHeader& p_head, int p_mode) : m_head(p_head), m_mode(p_mode) {}

	sObjectDescHeader m_head; // 0x00
	int m_mode;               // 0x34
};

// SIZE 0x3f4
class cGmObj0x88 : public cObject {
public:
	cGmObj0x88(sGmHudDesc* p_desc); // 0x432e40

	char m_unk0x58[0x3f4 - 0x58];
};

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

cGmObj0x47e360* FUN_0047e360();
cGmPlayer* FUN_004487b0(int p_index);
cGmObj0xbc* FUN_00496760(int p_level);
int FUN_0042af30();

// The object at g_unk0x554488 (= the manager's m_unk0x90, cGmObj0x90; gmglobals.h).
class cGmObj0x554488 {
public:
	void FUN_00434bc0();
	void FUN_00434e30();
	void FUN_00435b40(void* p_flags);
	void FUN_00435bc0(void* p_flags);
};

// The object at g_unk0x5544cc: a loading progress display.
// SIZE 0x98
class cGmObj0x5544cc {
public:
	cGmObj0x5544cc(); // 0x4338c0
	void FUN_004339a0();
	void FUN_004338f0(int p_a);
	void FUN_004339e0(int p_a);
	// 0x502a10 (store a value; folded with cVizBatch::FUN_00502a10, vizshapes.h, which is annotated).
	void FUN_00502a10(float p_a);

	char m_unk0x00[0x98];
};


// The movie player returned by FUN_0049a390: slot 0 plays a file.
class cGmMoviePlayer {
public:
	virtual void VTable0x00(const char* p_name, int p_loop);
};

cGmMoviePlayer* FUN_0049a390();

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

// The world object that is created for a race (0x345c bytes, constructed by 0x49ae10).
class cGmWorld : public cObject {
public:
	cGmWorld(const char* p_name); // 0x49ae10
	void FUN_0049b190(const sName24& p_name, int p_a);
	void FUN_0049b340(float p_a, float p_b);
	void FUN_0049b2e0(const sName24& p_name);
	void FUN_0049b4d0();

	char m_unk0x58[0x345c - 0x58];
};

void FUN_0042a860();
void FUN_0045ba20();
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

int FUN_00407f30(); // returns 0x49c (slot 16 of the vtable at 0x52f594)
void FUN_0040a3b0();

int FUN_0040a6d0();
int FUN_004a4bc0(const char* p_path); // file.cpp

extern char g_unk0x5542f4[0x100];
extern sFileName g_uniqueBricksFile; // 0x5538c8 (uniquebricks.cpp)
extern char g_unk0x53e3c4[9][4];

#endif // GAMEMGR_H
