#ifndef HUD_H
#define HUD_H

#include "posobject.h"
#include "bonuspickup.h"
#include "terrain.h"
#include "gamesettings.h"
#include "generalmobile.h"
#include "objectlist.h"
#include "modelinstance.h"
#include "model.h"
#include "overlay.h"
#include "gmglobals.h"

// cUnk0x4c4140 (the terrain bounds object, typedef of sUnk0x4faef0Owner): bonuspickup.h.

// The global game state at 0x53e3c0 (sGameState): terrain.h.

#include "gamemanager.h" // sGameSettings (0x53e3bc)


// Text scanning helpers (unit 0x45dc90).
#include "textparse.h"

// In-race heads-up display (0x42dd50 - 0x4334a0): the HUD object (strings "HUD %d", "%d/%d"), the
// HUD manager that creates one HUD per player ("HUD 0", "HUD 1") and the 3D arrow object. All class
// names are guesses. The Game Manager members the HUD reads (gpRaceData sGameState, gpGameData
// sGameSettings, 0x554474 Race Manager, 0x554484 cStoryManager, 0x554488 sprite table, 0x5544a4
// cWeaponsManager, 0x5544b0 chat box, 0x5544b4 cBonusGameManager, 0x5544c4 font holder): gmglobals.h.

class cGreenHudArrowThing;
class cHUDManager;

struct sHudPos {
	float m_x; // 0x00
	float m_y; // 0x04
};

// HUD element layout read from "HUD Positions<split><language>.txt". Embedded in cHUDManager at 0x64.
// The name is a guess.
// SIZE 0x36c
class cHUDPositions {
public:
	void InitialiseHUDPositions();
	void GetHUDPosFileName(sFileName* p_name);
	void ReadHUDPositionsFromFile(sFileName* p_name);
	float FUN_0042dcb0(const char* p_str); // parse a decimal number (does not use this)
	sVec2* GetHUDPosition(int p_index);

	sHudPos m_pos[0x49]; // 0x000
	int m_flag[0x49];    // 0x248 set when the line has a "POS" token
};

// Statistics of a racer as the HUD reads them: a view of the racer's cLapTimer (laptimes.h;
// cCheckPointObjectInfo::m_timer).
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
	Vector* FUN_inline_Velocity() { return &m_unk0xc0; }
};

// The cMobileBody part of an object. NOTE: the reference conversion still gets a null test at each
// call site (rule S23); the original has none there, so hud.cpp uses the byte-offset form
// FUN_inline_Mobile instead. No callers now.
inline cMobileBody& FUN_inline_Body(cGeneralMobile& p_object)
{
	return p_object;
}

// The progress record of a racer is checkpoint.h's cCheckPointObjectInfo (the table is the
// cCheckPointSupervisor at +0x64 of the Race Manager).
struct cCheckPointObjectInfo;
typedef cCheckPointObjectInfo sHudRacer;

class cHudCar;

// Per-car record of the pickup manager (cWeaponsManager::DoesRacerHaveAWeapon returns a cPickupItem): a view
// with the virtual at +0x64 that returns the car and the field at +0x188.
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

// A record of the table at +0x244 of the settings (sGameSettings::m_records, a cBestTimes of
// 0x18-byte sTableEntry) as the HUD reads it.
// SIZE 0x18
struct sHudRecord {
	wchar_t m_name[0x0a]; // 0x00 (a text)
	float m_unk0x14;      // 0x14
};

// FUN_inline_FloatToInt (fistp with the current rounding mode): maths.h.

// A float passed through a by-value float parameter of an inlined function.
inline float FUN_inline_Float(float p_f)
{
	return p_f;
}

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

// The mode record at +0x6c of the Race Manager (cRaceManager, startlights.h).
struct sHudRaceMode {
	char m_unk0x00[0x58]; // 0x00
	int m_unk0x58;        // 0x58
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

// Bit 3 of cRenderGroup::m_unk0x06.
struct sHudMeshFlags {
	unsigned short m_unk0 : 3;
	unsigned short m_unk3 : 1;
};

// 3D arrow object ("%s CPArrow"), a cUnk0x5308d0 (generalmobile.h) with a particle / effect handle.
// SIZE 0x194
// VTABLE: LEGORACERS2 0x530830 cObject
// VTABLE: LEGORACERS2 0x5307e0 cMobileBody
class cGreenHudArrowThing : public cUnk0x5308d0 {
public:
	cGreenHudArrowThing(cTypeId p_type, sGeneralMobileDesc* p_desc); // 0x42f140

	void InitialiseObject();  // 0x433160
	void ShutDownObject();  // 0x4332b0
	void Render();   // 0x4332d0
	void FUN_00433400(int p_a);

	int m_unk0x18c; // 0x18c
	int m_unk0x190; // 0x190
};

inline void FUN_inline_SetArrowCamera(cGreenHudArrowThing* p_arrow, int p_visible, cCamera* p_camera)
{
	p_arrow->m_unk0x184 = p_visible;
	p_arrow->m_unk0x188 = p_camera;
}


// The HUD object, one per player. SIZE 0x208.
// VTABLE: LEGORACERS2 0x530788
class cHUD : public cObject {
public:
	cHUD(sObjectDesc* p_desc); // 0x42dfa0
	~cHUD();                   // 0x42e060, deleting destructor 0x42e040

	void InitialiseObject();          // 0x42e070: build the HUD (4289 bytes)
	int VTable0x18(float p_time); // 0x430300: update (1145 bytes)
	void ShutDownObject();          // 0x42f3f0: shut down
	virtual int VTable0x50() { return sizeof(*this); } // 0x4472f0 (shared with another class of size 0x208)

	void StartHUD(cHudCar* p_car); // 0x42f490: attach to a car
	void FUN_0042f600();               // 0x42f600
	void FUN_004302c0(int p_value);    // 0x4302c0
	void SetUpCarUpgrades();               // 0x430090: show the lap / position text of all three players
	int UpdateLap();                // 0x4309c0
	void UpdateMap();               // 0x42d6e0, not in this unit
	void UpdateRaceTimes();               // 0x430ad0
	void UpdateBonusTimer();               // 0x430b80
	void UpdateRecordLapDisplay(float p_time);   // 0x430bf0
	void SetRecordText();               // 0x430d20
	void UpdateNetworkRaceResultsText();               // 0x4307a0: name and time of every finisher
	void UpdateRacePosition();               // 0x430ee0
	void UpdateSpeedo();               // 0x430f60
	void UpdateCPArrow(float p_time);   // 0x4310a0 (3660 bytes): move the arrow
	void UpdateRageGauge(float p_time);   // 0x431f10 (723 bytes)
	void UpdateWeaponIcon(float p_time);   // 0x432310 (1435 bytes)
	void SetUpHUD();               // 0x42f620 (2662 bytes)
	void UpdateStealWeaponIcons();               // 0x4328d0 (517 bytes)
	void UpdateTarget();               // 0x432ae0 (327 bytes)
	int CalcScreenPosOfObject(cObject* p_object, sVec2* p_screen, float* p_distance); // 0x432c30 (345 bytes): project an object to the screen
	void UpdateGoldenBrick();               // 0x4321f0
	void ClearHUD();               // 0x432d90
	float FUN_00432260(cHudCar* p_car);  // 0x432260
	float FUN_004322a0(cHudCar* p_car);  // 0x4322a0
	int GetSTNDTHTextID(int p_a);         // 0x432e00

	int m_unk0x58;              // 0x58 HUD type: 7 = hidden?
	float m_unk0x5c;            // 0x5c time in the current state
	class cHUDManager* m_manager; // 0x60
	cHudCar* m_unk0x64;         // 0x64 the car this HUD follows
	sHudRacer* m_unk0x68;       // 0x68
	cCamera* m_unk0x6c;         // 0x6c the camera of the car
	cTextString* m_texts[0x11];    // 0x70
	cOverlay* m_sprites[0x3b]; // 0xb4
	cGreenHudArrowThing* pCPArrow;         // 0x1a0
	float m_unk0x1a4;           // 0x1a4 timer / bob phase of the arrow
	int m_unk0x1a8;             // 0x1a8
	Vector m_unk0x1ac;           // 0x1ac velocity of the arrow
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

// Head of the description handed to cHUD's constructor (the part cObject reads). The names are
// plain arrays here: the original assigns them without calling String24's default constructor.
// SIZE 0x34
struct sHudDescHead {
	sHudDescHead(unsigned int p_flags, const String24& p_name, const String24& p_parentName)
	{
		m_flags = p_flags;
		*(String24*) m_name = p_name;
		*(String24*) m_parentName = p_parentName;
	}

	unsigned int m_flags;    // 0x00
	char m_name[0x18];       // 0x04
	char m_parentName[0x18]; // 0x1c
};

// SIZE 0x38
struct sHudDesc {
	sHudDesc(const sHudDescHead& p_head, cHUDManager* p_owner) : m_head(p_head), m_owner(p_owner) {}

	sHudDescHead m_head;  // 0x00
	cHUDManager* m_owner; // 0x34
};

// The HUD manager (the Game Manager's m_unk0x88 "HUD Manager" = g_unk0x554480, gmglobals.h), creates
// one cHUD per player ("HUD %d"); also holds the layout table and the map projection (mapmarker.cpp).
// SIZE 0x3f4
// VTABLE: LEGORACERS2 0x530940
class cHUDManager : public cObject {
public:
	cHUDManager(sObjectDesc* p_desc); // 0x432e40 (the int at +0x34 of the description goes to 0x3d0)
	~cHUDManager();                   // 0x432eb0, deleting destructor 0x432e90

	void InitialiseObject(); // 0x432ec0: create the HUDs
	void ShutDownObject(); // 0x433000
	// FUNCTION: LEGORACERS2 0x432e80
	virtual int VTable0x50() { return sizeof(*this); }

	void CalcMapParameters();               // 0x42d270, not in this unit
	void FUN_0042d5f0(const Vector* p_pos, sVec2* p_out); // 0x42d5f0 (mapmarker.cpp)
	void GetHUDForRacer(cHudCar* p_car); // 0x433050: attach the first HUD of type 7 to a car
	void ClearAllHUDs();               // 0x433090
	void SetHUDArrowEnabled(cObject* p_car, int p_flag); // 0x4330c0
	void NotifyBonusHasBeenAwarded();               // 0x433130

	void FUN_inline_Rotate(float p_x, float p_y, float p_z, sVec2* p_out)
	{
		sVec2 p;
		p.m_x = p_x;
		p.m_y = p_z;
		p -= m_origin;
		p_out->m_x = p.m_x * m_unk0x3d4 + p.m_y * m_unk0x3d8;
		p_out->m_y = p.m_x * m_unk0x3d8 - p.m_y * m_unk0x3d4;
	}

	cHUD* pHUDs[2];            // 0x58
	int m_count;                // 0x60
	cHUDPositions m_positions;  // 0x64
	void* HUDMode;           // 0x3d0 (nonzero: front-end use, no race HUD)
	float m_unk0x3d4;           // 0x3d4
	float m_unk0x3d8;           // 0x3d8
	sVec2 m_origin;             // 0x3dc PS2 DWARF: sPoint MapOrigin
	float m_width;              // 0x3e4 PS2 DWARF: sPoint MapSize at 0x3e4; kept as two floats: merging them moves
	float m_height;             // 0x3e8 the G10 symbol count of hudgraphics.cpp (0x4360d0 91.25 -> 89.21)
	float m_scaleX;             // 0x3ec
	float m_scaleY;             // 0x3f0
};

#endif // HUD_H
