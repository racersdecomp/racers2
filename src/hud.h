#ifndef HUD_H
#define HUD_H

#include "generalmobile.h"
#include "objectlist.h"
#include "modelinstance.h"
#include "model.h"
#include "overlay.h"

// In-race heads-up display (0x42dd50 - 0x4334a0): the HUD object (strings "HUD %d", "%d/%d"), the
// HUD manager that creates one HUD per player ("HUD 0", "HUD 1") and the 3D arrow object. All class
// names are guesses.

class cHudArrow;
class cHudManager;

// Texture rectangle (a texture id and its uv corners): a 20-byte record of the table 0x554488,
// copied over the fields of sOverlaySpriteDesc from m_texture to m_uv[1].
// SIZE 0x14
struct sHudTexRect {
	int m_texture;  // 0x00
	sVec2 m_uv[2];  // 0x04
};

// The sprite / texture table global at 0x554488. Not decompiled yet.
class cUnk0x554488 {
public:
	void FUN_00434b20(void* p_owner);
	void FUN_004342a0(void* p_owner);

	int m_unk0x00;                // 0x00
	sHudTexRect m_rects[1];       // 0x04 (the entries from 30 on, at 0x25c, are the place and digit glyphs)

	sHudTexRect* FUN_inline_Rect(int p_index) { return &m_rects[p_index]; }
};
extern cUnk0x554488* g_unk0x554488;

// Statistics of a racer (the record at +0x40 of sHudRacer). Not decompiled yet.
struct sHudStats {
	char m_unk0x00[0x5c]; // 0x00
	float m_unk0x5c;      // 0x5c
	float m_unk0x60;      // 0x60
	float m_unk0x64;      // 0x64
	float m_unk0x68;      // 0x68
	float m_unk0x6c;      // 0x6c
	char m_unk0x70[8];    // 0x70
	int m_unk0x78;        // 0x78 number of lap times
	float* m_unk0x7c;     // 0x7c lap times
	char m_unk0x80[4];    // 0x80
	int m_unk0x84;        // 0x84
	float* m_unk0x88;     // 0x88
};

// The car's body object (cHudCar::m_unk0x1e8): a game object (cObject with a cUnk0x54 pointer at +0x54, a
// cMobileBody at +0x58 whose velocity is at +0x118). Its real class is not known; cGeneralMobile has the
// same layout.
class sHudBody : public cGeneralMobile {
public:
	sVec3* FUN_inline_Velocity() { return &m_unk0xc0; }
};

// The cMobileBody part of an object. Taking a reference keeps the conversion free of a null check.
inline cMobileBody& FUN_inline_Body(cGeneralMobile& p_object)
{
	return p_object;
}

struct sHudRacer {
	sHudBody* m_key;      // 0x00 matches cHudCar::m_unk0x1e8
	char m_unk0x04[0x28]; // 0x04
	int m_unk0x2c;        // 0x2c
	char m_unk0x30[0x08]; // 0x30
	unsigned int m_flags; // 0x38
	int m_unk0x3c;        // 0x3c finishing place
	sHudStats* m_unk0x40; // 0x40
};

// The game settings global at 0x53e3c0. Not decompiled yet.
class cHudCar;
struct sHudSettings {
	int m_unk0x00;         // 0x00
	int m_unk0x04;         // 0x04 HUD enabled
	int m_mode;            // 0x08 game mode (3 = ?, 5 = ?)
	int m_unk0x0c;         // 0x0c
	int m_unk0x10;         // 0x10
	int m_unk0x14;         // 0x14
	int m_unk0x18;         // 0x18 number of cars
	int m_unk0x1c;         // 0x1c camera setting
	char m_unk0x20[8];     // 0x20
	cHudCar* m_cars[8];    // 0x28
};
extern sHudSettings* g_unk0x53e3c0;

// Pair of ints at +0x1df4 of the global 0x554484, with a method (0x410cb0, adds two counts).
struct sHudPair {
	int FUN_00410cb0();

	int m_a; // 0x00
	int m_b; // 0x04
};

// Int-sized object at +0x1dfc of the global 0x554484 (copied by value, then asked about each player).
struct sHudCount {
	int FUN_00410e70(int p_index);
	int FUN_00410f50(int p_index);

	int m_a; // 0x00
};

// The global at 0x554484. Not decompiled yet.
struct sUnk0x554484 {
	char m_unk0x00[0x1df4]; // 0x00
	sHudPair m_unk0x1df4;   // 0x1df4
	sHudCount m_unk0x1dfc;  // 0x1dfc
};
extern sUnk0x554484* g_unk0x554484;

// The global at 0x5544b4 (only +0x64 is used here).
struct sUnk0x5544b4 {
	void FUN_00498100();
	void FUN_00497a90(void* p_desc); // set up the bonus map (the arguments are listed in cHud::FUN_004a2f10)

	char m_unk0x00[0x64]; // 0x00
	float m_unk0x64;      // 0x64
};
extern sUnk0x5544b4* g_unk0x5544b4;

// Per-car record of the global 0x5544a4 (found by FUN_00490130): its class is a game object with a
// virtual at +0x64 that returns the car and its fields at +0x180 / +0x184 / +0x188. Not decompiled.
class sHudPlayer : public cObject {
public:
	virtual int VTable0x50() = 0;
	virtual int VTable0x54() = 0;
	virtual int VTable0x58() = 0;
	virtual int VTable0x5c() = 0;
	virtual int VTable0x60() = 0;
	virtual int VTable0x64(cHudCar** p_car) = 0; // returns whether there is a car

	char m_unk0x58[0x180 - 0x58]; // 0x58
	int m_unk0x180;               // 0x180 icon index
	int m_unk0x184;               // 0x184 state
	int m_unk0x188;               // 0x188
};

struct sHudPlayerTable {
	sHudPlayer* FUN_00490130(cObject* p_car); // the record whose car is p_car (0 if none)
};
extern sHudPlayerTable* g_unk0x5544a4;

// The global at 0x554470 (the view flags at +0x17c / +0x178).
struct sHudView {
	char m_unk0x00[0x178]; // 0x00
	unsigned int m_flags;  // 0x178
};
struct sUnk0x554470 {
	char m_unk0x00[0x17c]; // 0x00
	sHudView* m_unk0x17c;  // 0x17c
};
extern sUnk0x554470* g_unk0x554470;

// The effect description FUN_004c0770 of the renderer takes (the arrow's particle / light).
// SIZE 0x58
struct sHudArrowEffect {
	float m_vec[4][4];   // 0x00
	float m_unk0x40;     // 0x40
	int m_unk0x44;       // 0x44
	int m_unk0x48;       // 0x48
	unsigned char m_unk0x4c; // 0x4c
	int m_unk0x50;       // 0x50
	int m_unk0x54;       // 0x54
};

// A screen position as plain floats (sVec2's default constructor is a call).
struct sHudScreenPos {
	float m_x;
	float m_y;
};

// One player of the table at +0xe50 of the global 0x5544b0 (0x334 bytes each).
// SIZE 0x334
struct sHudPlayerInfo {
	int m_key;                 // 0x00 player index (cHudCar::m_unk0x5c)
	wchar_t m_name[0x10];      // 0x04
	char m_unk0x24[0x334 - 0x24]; // 0x24
};
struct sUnk0x5544b0 {
	char m_unk0x00[0xe50];       // 0x00
	sHudPlayerInfo m_players[8]; // 0xe50
};
extern sUnk0x5544b0* g_unk0x5544b0;

// Time text: a 12-byte string buffer formatted from a time in seconds (0x4c1650, 0x4c16a0).
// SIZE 0x0c
struct sHudTimeText {
	sHudTimeText(float p_time, int p_separator); // 0x4c1650
	void FUN_004c16a0(float p_time);

	char m_text[0x0c]; // 0x00
};

// 0x18-byte record returned by the table at +0x244 of the global 0x53e3bc (0x40afc0).
// SIZE 0x18
struct sHudRecord {
	wchar_t m_name[0x0a]; // 0x00 (a text)
	float m_unk0x14;      // 0x14
};

struct sHudRecordTable {
	sHudRecord* FUN_0040afc0(int p_a, int p_b);
};

// The global at 0x53e3bc (only the record table is used here).
struct sUnk0x53e3bc {
	char m_unk0x00[0x244];          // 0x00
	sHudRecordTable m_unk0x244;     // 0x244
};
extern sUnk0x53e3bc* g_unk0x53e3bc;

// The global at 0x554478.
struct sUnk0x554478 {
	char m_unk0x00[0x58]; // 0x00
	int m_unk0x58;        // 0x58
	int FUN_00406980(cObject* p_car);
	cHudCar* FUN_004067e0(cObject* p_car); // the car ahead of p_car (mode 3)
};
extern sUnk0x554478* g_unk0x554478;

// Table of the 2D positions of the HUD elements, at +0x64 of cHudManager (0x42d9c0 builds it).
struct sHudLayout {
	void FUN_0042d9c0();              // 0x42d9c0, not in this unit
	sVec2* FUN_0042dd40(int p_index); // 0x42dd40, not in this unit

	char m_unk0x00[0x36c]; // 0x00
};

// Converts with the FPU's current rounding mode (hand-written fistp, which is why the callers have
// an ebp frame).
inline int FUN_inline_FloatToInt(float p_f)
{
	int i;
	__asm fld p_f
	__asm fistp i
	return i;
}

// A float passed through a by-value float parameter of an inlined function.
inline float FUN_inline_Float(float p_f)
{
	return p_f;
}

// The font table global at 0x5544c4 (only the font at +0x0c is used here).
struct sHudFonts {
	char m_unk0x00[0x0c]; // 0x00
	sFont* m_unk0x0c;     // 0x0c
};
extern sHudFonts* g_unk0x5544c4;

// The car object as far as the HUD uses it: slot 0x54 returns a float.
class cHudCar : public cObject {
public:
	virtual int VTable0x50() = 0;
	virtual float VTable0x54() = 0;

	int m_unk0x58;               // 0x58
	int m_unk0x5c;               // 0x5c player index
	char m_unk0x60[0xa8 - 0x60]; // 0x60
	cCamera* m_unk0xa8;          // 0xa8
	char m_unk0xac[0xdc - 0xac]; // 0xac
	int m_unk0xdc;               // 0xdc
	char m_unk0xe0[0x120 - 0xe0]; // 0xe0
	sHudRacer* m_unk0x120;       // 0x120
	char m_unk0x124[0x190 - 0x124];
	float m_unk0x190;            // 0x190
	char m_unk0x194[0x1e8 - 0x194]; // 0x194
	sHudBody* m_unk0x1e8;        // 0x1e8
};

// The table of racers: the record at +0x64 of the global 0x554474.
struct sHudRacerTable {
	char m_unk0x00[0x138]; // 0x00
	int m_count;           // 0x138
	char m_unk0x13c[4];    // 0x13c
	sHudRacer m_racers[1]; // 0x140
};

// The global at 0x554474 (only +0x64 is used here).
struct sHudRaceMode {
	char m_unk0x00[0x58]; // 0x00
	int m_unk0x58;        // 0x58
};
struct sUnk0x554474 {
	char m_unk0x00[0x58];      // 0x00
	int m_unk0x58;             // 0x58 race state
	int m_unk0x5c;             // 0x5c
	int m_unk0x60;             // 0x60
	sHudRacerTable* m_unk0x64; // 0x64
	int m_unk0x68;             // 0x68
	sHudRaceMode* m_unk0x6c;   // 0x6c
};
extern sUnk0x554474* g_unk0x554474;
extern int g_unk0x554450;

// The foyer's hot spot owner (g_unk0x55447c, foyerhotspot.h) as far as the HUD uses it: it gives the
// position the arrow points at.
struct sHudFoyer {
	int FUN_0043abf0(sVec3* p_pos);
};

// Bit fields of cObject::m_flags used by the HUD.
struct sHudObjectFlags {
	unsigned int m_unk0 : 3;
	unsigned int m_hidden : 1;   // 0x08
	unsigned int m_unk4 : 21;
	unsigned int m_changed : 1;  // 0x2000000 set when the object is shown again
};

// Shows or hides an object by bit 3 of its flags.
inline void FUN_inline_SetHidden(cObject* p_object, int p_visible)
{
	sHudObjectFlags& flags = (sHudObjectFlags&) p_object->m_flags;
	unsigned int hidden = p_visible == 0;
	if (flags.m_hidden != hidden) {
		flags.m_hidden = hidden;
		if (flags.m_hidden == 0) {
			flags.m_changed = 1;
		}
	}
}

// Bit 3 of sModelMesh::m_unk0x06.
struct sHudMeshFlags {
	unsigned short m_unk0 : 3;
	unsigned short m_unk3 : 1;
};

// 3D arrow object ("%s CPArrow"), a cUnk0x5308d0 (generalmobile.h) with a particle / effect handle.
// SIZE 0x194
// VTABLE: LEGORACERS2 0x530830 cObject
// VTABLE: LEGORACERS2 0x5307e0 cMobileBody
class cHudArrow : public cUnk0x5308d0 {
public:
	cHudArrow(cTypeId p_type, sGeneralMobileDesc* p_desc); // 0x42f140

	void FUN_004a2f10();  // 0x433160
	void FUN_004a2fe0();  // 0x4332b0
	void FUN_004aa790();   // 0x4332d0
	void FUN_00433400(int p_a);

	int m_unk0x18c; // 0x18c
	int m_unk0x190; // 0x190
};

inline void FUN_inline_SetArrowCamera(cHudArrow* p_arrow, int p_visible, cCamera* p_camera)
{
	p_arrow->m_unk0x184 = p_visible;
	p_arrow->m_unk0x188 = p_camera;
}


// The HUD object, one per player. SIZE 0x208.
// VTABLE: LEGORACERS2 0x530788
class cHud : public cObject {
public:
	cHud(sObjectDesc* p_desc); // 0x42dfa0
	~cHud();                   // 0x42e060, deleting destructor 0x42e040

	void FUN_004a2f10();          // 0x42e070: build the HUD (4289 bytes)
	int VTable0x18(float p_time); // 0x430300: update (1145 bytes)
	void FUN_004a2fe0();          // 0x42f3f0: shut down
	virtual int VTable0x50() { return sizeof(*this); } // 0x4472f0 (shared with another class of size 0x208)

	void FUN_0042f490(cHudCar* p_car); // 0x42f490: attach to a car
	void FUN_0042f600();               // 0x42f600
	void FUN_004302c0(int p_value);    // 0x4302c0
	void FUN_00430090();               // 0x430090: show the lap / position text of all three players
	int FUN_004309c0();                // 0x4309c0
	void FUN_0042d6e0();               // 0x42d6e0, not in this unit
	void FUN_00430ad0();               // 0x430ad0
	void FUN_00430b80();               // 0x430b80
	void FUN_00430bf0(float p_time);   // 0x430bf0
	void FUN_00430d20();               // 0x430d20
	void FUN_004307a0();               // 0x4307a0: name and time of every finisher
	void FUN_00430ee0();               // 0x430ee0
	void FUN_00430f60();               // 0x430f60
	void FUN_004310a0(float p_time);   // 0x4310a0 (3660 bytes): move the arrow
	void FUN_00431f10(float p_time);   // 0x431f10 (723 bytes)
	void FUN_00432310(float p_time);   // 0x432310 (1435 bytes)
	void FUN_0042f620();               // 0x42f620 (2662 bytes)
	void FUN_004328d0();               // 0x4328d0 (517 bytes)
	void FUN_00432ae0();               // 0x432ae0 (327 bytes)
	int FUN_00432c30(cObject* p_object, sVec2* p_screen, float* p_distance); // 0x432c30 (345 bytes): project an object to the screen
	void FUN_004321f0();               // 0x4321f0
	void FUN_00432d90();               // 0x432d90
	float FUN_00432260(cHudCar* p_car);  // 0x432260
	float FUN_004322a0(cHudCar* p_car);  // 0x4322a0
	int FUN_00432e00(int p_a);         // 0x432e00

	int m_unk0x58;              // 0x58 HUD type: 7 = hidden?
	float m_unk0x5c;            // 0x5c time in the current state
	class cHudManager* m_manager; // 0x60
	cHudCar* m_unk0x64;         // 0x64 the car this HUD follows
	sHudRacer* m_unk0x68;       // 0x68
	cCamera* m_unk0x6c;         // 0x6c the camera of the car
	cOverlayText* m_texts[0x11];    // 0x70
	sOverlaySprite* m_sprites[0x3b]; // 0xb4
	cHudArrow* m_arrow;         // 0x1a0
	float m_unk0x1a4;           // 0x1a4 timer / bob phase of the arrow
	int m_unk0x1a8;             // 0x1a8
	float m_unk0x1ac[3];        // 0x1ac velocity of the arrow
	int m_unk0x1b8;             // 0x1b8
	float m_unk0x1bc;           // 0x1bc
	float m_unk0x1c0;           // 0x1c0
	float m_unk0x1c4;           // 0x1c4
	float m_unk0x1c8;           // 0x1c8 time in the place display state
	float m_unk0x1cc;           // 0x1cc
	int m_unk0x1d0;             // 0x1d0 state of the place display (-1: idle)
	int m_unk0x1d4;             // 0x1d4
	int m_unk0x1d8;             // 0x1d8
	float m_unk0x1dc;           // 0x1dc
	float m_unk0x1e0;           // 0x1e0
	int m_unk0x1e4;             // 0x1e4
	float m_unk0x1e8;           // 0x1e8
	float m_unk0x1ec;           // 0x1ec
	int m_unk0x1f0;             // 0x1f0
	float m_unk0x1f4;           // 0x1f4
	float m_unk0x1f8;           // 0x1f8
	cSoundVoice* m_unk0x1fc;    // 0x1fc sound playing for this HUD
	float m_unk0x200;           // 0x200
	float m_unk0x204;           // 0x204
};

// Head of the description handed to cHud's constructor (the part cObject reads). The names are
// plain arrays here: the original assigns them without calling sName24's default constructor.
// SIZE 0x34
struct sHudDescHead {
	sHudDescHead(unsigned int p_flags, const sName24& p_name, const sName24& p_parentName)
	{
		m_flags = p_flags;
		*(sName24*) m_name = p_name;
		*(sName24*) m_parentName = p_parentName;
	}

	unsigned int m_flags;    // 0x00
	char m_name[0x18];       // 0x04
	char m_parentName[0x18]; // 0x1c
};

// SIZE 0x38
struct sHudDesc {
	sHudDesc(const sHudDescHead& p_head, cHudManager* p_owner) : m_head(p_head), m_owner(p_owner) {}

	sHudDescHead m_head;  // 0x00
	cHudManager* m_owner; // 0x34
};

// The HUD manager, creates one cHud per player ("HUD %d"). SIZE 0x3f4.
// VTABLE: LEGORACERS2 0x530940
class cHudManager : public cObject {
public:
	cHudManager(sObjectDesc* p_desc); // 0x432e40
	~cHudManager();                   // 0x432eb0, deleting destructor 0x432e90

	void FUN_004a2f10(); // 0x432ec0: create the HUDs
	void FUN_004a2fe0(); // 0x433000
	// FUNCTION: LEGORACERS2 0x432e80
	virtual int VTable0x50() { return sizeof(*this); }

	void FUN_0042d270();               // 0x42d270, not in this unit
	void FUN_00433050(cHudCar* p_car); // 0x433050: attach the first HUD of type 7 to a car
	void FUN_00433090();               // 0x433090
	void FUN_004330c0(cObject* p_car, int p_flag); // 0x4330c0
	void FUN_00433130();               // 0x433130

	cHud* m_huds[2];         // 0x58
	int m_count;             // 0x60
	sHudLayout m_layout;     // 0x64
	void* m_unk0x3d0;        // 0x3d0
	char m_unk0x3d4[0x20];   // 0x3d4
};

#endif // HUD_H
