#ifndef HUD_H
#define HUD_H

class cSoundVoice;

#include "generalmobile.h"
#include "objectlist.h"
#include "overlay.h"
#include "vec2.h"


// The global game state at 0x53e3c0 (sRaceData): terrain.h.



// Text scanning helpers (unit 0x45dc90).

// In-race heads-up display (0x42dd50 - 0x4334a0): the HUD object (strings "HUD %d", "%d/%d"), the
// HUD manager that creates one HUD per player ("HUD 0", "HUD 1") and the 3D arrow object. All class
// names are guesses. The Game Manager members the HUD reads (gpRaceData sRaceData, gpGameData
// sGameData, 0x554474 Race Manager, 0x554484 cStoryManager, 0x554488 sprite table, 0x5544a4
// cWeaponsManager, 0x5544b0 chat box, 0x5544b4 cBonusGameManager, 0x5544c4 font holder): gamemanager.h.

enum eHUDMode { HUDModeRace = 0, HUDModeBonusGame = 1, HUDModeNeitherRaceNorBonusGame = 2 };

class cGreenHudArrowThing;
// The "HUD Manager" (0x3f4 bytes, ctor 0x432e40), built from a description with one more field. PS2 name; the head
// is the base, as in PS2 sInitAmbientLight (op128: moved here from gamemgr.h so cHUDManager's ctor sees the base).
struct sInitHUDManager : public sInitCObject {
	sInitHUDManager(const sInitCObject& p_head, int p_mode) : sInitCObject(p_head), m_mode(p_mode) {}

	int m_mode;               // 0x34
};
class cHUDManager;

// HUD element layout read from "HUD Positions<split><language>.txt". Embedded in cHUDManager at 0x64.
// The name is a guess.
// SIZE 0x36c
class cHUDPositions {
public:
	void InitialiseHUDPositions();
	void GetHUDPosFileName(sFileName& p_name);
	void ReadHUDPositionsFromFile(const sFileName& p_name);
	float ConvertStringToFloat(const char* p_str); // parse a decimal number (does not use this)
	sVec2* GetHUDPosition(int p_index);

	sVec2 m_pos[0x49]; // 0x000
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

// The progress record of a racer is checkpoint.h's cCheckPointObjectInfo (the table is the
// cCheckPointSupervisor at +0x64 of the Race Manager).
struct cCheckPointObjectInfo;
typedef cCheckPointObjectInfo sHudRacer;

class cLegoRacer;
class cLegoWeapon;

// A screen position as plain floats (sVec2's default constructor is a call).
// FloatToInt (fistp with the current rounding mode): maths.h.

// A float passed through a by-value float parameter of an inlined function.
inline float FUN_inline_Float(float p_f)
{
	return p_f;
}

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
	sHudObjectFlags& flags = (sHudObjectFlags&) p_object->GetControl(); // UNSURE-REF: reference local reproduces original order; author intent unverified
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
// VTABLE: LEGORACERS2 0x5307e0 cMobilePhysics
class cGreenHudArrowThing : public cUnk0x5308d0 {
public:
	// FUNCTION: LEGORACERS2 0x42f140
	cGreenHudArrowThing(cTypeId p_type, sGeneralMobileDesc* p_desc)
		: cUnk0x5308d0(p_type, p_desc), m_onTop(0), m_materialIndex(-1)
	{
	}

	void InitialiseObject();  // 0x433160
	void ShutDownObject();  // 0x4332b0
	void Render();   // 0x4332d0
	void SetZTesting(int p_a);

	int m_materialIndex; // 0x18c
	int m_onTop; // 0x190
};

inline void FUN_inline_SetArrowCamera(cGreenHudArrowThing* p_arrow, int p_visible, cCamera* p_camera)
{
	p_arrow->m_pRenderCam = p_camera;
	p_arrow->m_renderInAllCameras = p_visible;
}


// The HUD object, one per player. SIZE 0x208.
// PS2 eHUDState (cHUD::HudState).
enum eHUDState {
	HUDStateOff = 0,
	HUDStateFadeUp = 1,
	HUDStateStartRace = 2,
	HUDStateNormal = 3,
	HUDStateFinished = 4,
	HUDStateWaitForPress = 5,
	HUDStateReplay = 6,
	HUDStateInactive = 7
};

// VTABLE: LEGORACERS2 0x530788
class cHUD : public cObject {
public:
	cHUD(sObjectDesc* p_desc); // 0x42dfa0
	~cHUD();                   // 0x42e060, deleting destructor 0x42e040

	void InitialiseObject();          // 0x42e070: build the HUD (4289 bytes)
	int UpdateObject(float p_time); // VTable0x18: 0x430300: update (1145 bytes)
	void ShutDownObject();          // 0x42f3f0: shut down
	virtual int GetObjectSize() { return sizeof(*this); } // VTable0x50: 0x4472f0 (shared with another class of size 0x208)

	void StartHUD(cLegoRacer* p_car); // 0x42f490: attach to a car
	void EndHUD();               // 0x42f600
	void SetOverlayCameraType(int p_value);    // 0x4302c0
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
	int CalcScreenPosOfObject(cObject* p_object, sVec2& p_screen, float& p_distance); // 0x432c30 (345 bytes): project an object to the screen
	void UpdateGoldenBrick();               // 0x4321f0
	void ClearHUD();               // 0x432d90
	float CalcPulseTimeForWeapon(cLegoWeapon* p_weapon);  // 0x432260
	float FUN_004322a0(cLegoWeapon* p_weapon);  // 0x4322a0
	int GetSTNDTHTextID(int p_a);         // 0x432e00

	eHUDState m_hudState;        // 0x58 PS2 HudState
	float m_timer;            // 0x5c time in the current state
	class cHUDManager* m_manager; // 0x60
	cLegoRacer* m_pRacer;         // 0x64 the car this HUD follows
	sHudRacer* m_pCPObjectInfo;       // 0x68
	cCamera* m_pCamera;         // 0x6c the camera of the car
	cTextString* m_texts[0x11];    // 0x70
	cOverlay* m_sprites[0x3b]; // 0xb4
	cGreenHudArrowThing* pCPArrow;         // 0x1a0
	float m_arrowTimer;           // 0x1a4 timer / bob phase of the arrow
	int m_arrowMode;             // 0x1a8
	Vector m_arrowVel;           // 0x1ac velocity of the arrow
	int m_arrowCPIndex;             // 0x1b8
	float m_rageValue;           // 0x1bc
	float m_recordTime;           // 0x1c0
	float m_newRecordTimer;           // 0x1c4
	float m_weaponTimer;           // 0x1c8 time in the place display state
	float m_weaponCountDownTimer;           // 0x1cc
	int m_weaponMode;             // 0x1d0 state of the place display (-1: idle)
	int m_lastWeaponID;             // 0x1d4
	int m_numWeaponsCycled;             // 0x1d8
	float m_weaponsCycleChangeTime;           // 0x1dc
	float m_countDownTime;           // 0x1e0
	int m_weaponTimerCount;             // 0x1e4
	float m_pulseTime;           // 0x1e8
	float m_invPulseTime;           // 0x1ec
	int m_pulseCount;             // 0x1f0
	float m_currentSpeed;           // 0x1f4
	float m_schmittTimer;           // 0x1f8
	cSoundVoice* m_pSFXPowerSpin;    // 0x1fc sound playing for this HUD
	float m_screenProjectionScaleX;           // 0x200
	float m_screenProjectionScaleY;           // 0x204
public: // PS2-DECL block: PS2 method names; return types unknown (void placeholder), all UNSURE-SIG
	void CalcCountDownTimeForWeapon(cLegoWeapon*); // PS2-DECL: cHUD::CalcCountDownTimeForWeapon(cLegoWeapon*)
};


// SIZE 0x38
struct sHudDesc {
	sHudDesc(const sInitCObject& p_head, cHUDManager* p_owner) : m_head(p_head), m_owner(p_owner) {}

	sInitCObject m_head;  // 0x00
	cHUDManager* m_owner; // 0x34
};

// The HUD manager (the Game Manager's m_unk0x88 "HUD Manager" = gTheGameManager.m_pHUDManager, gamemanager.h), creates
// one cHUD per player ("HUD %d"); also holds the layout table and the map projection (mapmarker.cpp).
// SIZE 0x3f4
// VTABLE: LEGORACERS2 0x530940
class cHUDManager : public cObject {
public:
	cHUDManager(sInitHUDManager* p_desc); // 0x432e40 (the int at +0x34 of the description goes to 0x3d0)
	~cHUDManager();                   // 0x432eb0, deleting destructor 0x432e90

	void InitialiseObject(); // 0x432ec0: create the HUDs
	void ShutDownObject(); // 0x433000
	// FUNCTION: LEGORACERS2 0x432e80
	virtual int GetObjectSize() { return sizeof(*this); }

	void CalcMapParameters();               // 0x42d270, not in this unit
	void CalcMapPosition(Vector& p_pos, sVec2& p_out); // 0x42d5f0 (mapmarker.cpp)
	void GetHUDForRacer(cLegoRacer* p_car); // 0x433050: attach the first HUD of type 7 to a car
	void ClearAllHUDs();               // 0x433090
	void SetHUDArrowEnabled(cObject* p_car, int p_flag); // 0x4330c0
	void NotifyBonusHasBeenAwarded();               // 0x433130

	void FUN_inline_Rotate(float p_x, float p_y, float p_z, sVec2* p_out)
	{
		sVec2 p;
		p.m_x = p_x;
		p.m_y = p_z;
		p -= m_origin;
		// Every product bracketed once (natural style, op53/op59: not a device; was mis-tagged DOUBLE-PAREN).
		p_out->m_x = (p.m_x * m_cosTheta) + (p.m_y * m_sinTheta);
		p_out->m_y = (p.m_x * m_sinTheta) - (p.m_y * m_cosTheta);
	}

	cHUD* pHUDs[2];            // 0x58
	int m_count;                // 0x60
	cHUDPositions m_positions;  // 0x64
	sVec2* GetHUDPosition(int p_index) { return m_positions.GetHUDPosition(p_index); } // op63: hud.cpp + mapmarker.cpp copies. UNSURE-NAME
	eHUDMode HUDMode;        // 0x3d0 (nonzero: front-end use, no race HUD)
	float m_cosTheta;           // 0x3d4
	float m_sinTheta;           // 0x3d8
	sVec2 m_origin;             // 0x3dc PS2 DWARF: sPoint MapOrigin
	sVec2 m_size;               // 0x3e4 PS2 DWARF: sPoint MapSize
	float m_scaleX;             // 0x3ec
	float m_scaleY;             // 0x3f0
};

#endif // HUD_H
