#ifndef GAMEFLOW_H
#define GAMEFLOW_H

#include "camera.h"
#include "file.h"
#include "gfmenuc.h"
#include "memmanager.h"
#include "minifigfactory.h"
#include "localisation.h"
#include "overlay.h"
#include "controller.h"
#include "factoryrefs.h"
#include "objectlist.h"
#include "gmglobals.h"
#include "tipbox.h"
#include "gamemanager.h"
#include "terrain.h"
#include "light.h"
#include "uniquebricks.h"
#include "chardb.h"
#include "inputstate.h"

#include "random.h"
#include "soundmanager.h"
#include "pausemode.h"
#include "worldproperties.h"
#include "foyerhotspot.h"
#include "objectlist.h"

// Unit 0x426d40 - 0x42af50: the object that runs the game's top level flow (front end screens,
// loading and saving the game, track / race hand-over). Created on the stack of the main function
// (0x4262.. region, via 0x426f20). Its state field at 0x58 selects what FUN_00427a00 (the per frame
// update) does: 0 start up, 1 wait for the disc, 2 front end menus, 3 / 4 / 5 save game load /
// save / settings, 6 and 7 car builder / race set-up screens, 8 restart, 9 idle. Neither the
// class name nor the screens' real names are known; "cGameFlow" is a guess.

// The sound description as this unit's inline constructor builds it: the same layout as sSoundDesc
// (soundmanager.h), but field 0xd8 starts as 0.
struct sGfSoundDesc {
	sGfSoundDesc(const String24& p_ownerName, const String24& p_name, const sFileName& p_file)
		: m_ownerName(p_ownerName), m_name(p_name), m_file(p_file), m_volume(1.0f), m_pan(1.0f), m_pitch(1.0f),
		  m_unk0xd4(0), m_unk0xd8(0), m_unk0xdc(1), m_priority(5), m_unk0xe4(30.0f), m_unk0xe8(150.0f), m_unk0xec(0),
		  m_unk0xf0(0), m_unk0xf4(0), m_unk0xf8(0)
	{
		m_unk0xfc[0] = 0;
		m_unk0xfc[1] = 0;
		m_unk0xfc[2] = 0;
		m_unk0xfc[3] = 0;
		m_unk0xfc[4] = 0;
		m_unk0xfc[5] = 0;
		m_unk0x114 = 0;
		m_unk0xb0 = String24("Empty");
	}

	String24 m_ownerName;     // 0x00
	String24 m_name;          // 0x18
	sFileName m_file;        // 0x30
	String24 m_unk0xb0;       // 0xb0
	float m_volume;          // 0xc8
	float m_pan;             // 0xcc
	float m_pitch;           // 0xd0
	int m_unk0xd4;           // 0xd4
	int m_unk0xd8;           // 0xd8
	int m_unk0xdc;           // 0xdc
	unsigned int m_priority; // 0xe0
	float m_unk0xe4;         // 0xe4
	float m_unk0xe8;         // 0xe8
	int m_unk0xec;           // 0xec
	int m_unk0xf0;           // 0xf0
	int m_unk0xf4;           // 0xf4
	int m_unk0xf8;           // 0xf8
	float m_unk0xfc[6];      // 0xfc
	int m_unk0x114;          // 0x114
};

// Placeholder declarations for the classes the flow object points at. Only the members the
// decompiled functions use are listed; the bodies are in gameflow_stubs.cpp.

// Object at 0x53e3bc: the player settings (sound volumes, track / lap options, ...).
struct sGfSettings {
	char m_unk0x00[0x04];
	char m_unk0x04[0x90]; // 0x04 two records of 0x14 bytes (controller set-up)
	int m_unk0x94;        // 0x94
	void SetPlayerName(const void* p_record, int p_index); // 0x40ad30: copy a record in
	float m_unk0x98;      // 0x98 volume
	float m_unk0x9c;      // 0x9c volume
	int m_unk0xa0;        // 0xa0
	int m_unk0xa4;        // 0xa4
	int m_unk0xa8;        // 0xa8
	int m_unk0xac;        // 0xac
	int m_unk0xb0;        // 0xb0
	char m_unk0xb4[0x158];
	int m_unk0x20c;       // 0x20c
	int m_unk0x210;       // 0x210
	int m_unk0x214;       // 0x214
	unsigned int m_unk0x218; // 0x218
	int m_unk0x21c;          // 0x21c
};

struct sGfRaceCarInfo {
	char m_unk0x00[0x3c];
	int m_unk0x3c; // 0x3c
};

struct sGfRaceCar {
	char m_unk0x00[0x120];
	sGfRaceCarInfo* m_unk0x120; // 0x120
};

// Object at 0x53e3c0: the race set-up.
struct sGfRace {
	int m_unk0x00;
	int m_unk0x04;
	int m_unk0x08;
	int m_unk0x0c;
	int m_unk0x10;
	int m_unk0x14;
	int m_unk0x18; // number of players
	int m_unk0x1c[3];
	sGfRaceCar* m_unk0x28[4]; // 0x28
	char m_unk0x38[0x1a70 - 0x38];
	int m_unk0x1a70;          // 0x1a70
	int m_unk0x1a74;          // 0x1a74
	int m_unk0x1a78[10];      // 0x1a78
	int m_unk0x1aa0[10];      // 0x1aa0
	int m_unk0x1ac8[10];      // 0x1ac8
};

// gpGameData: a Game Manager member / pointer (gmglobals.h, terrain.h, gamemanager.h); sGfSettings is a view.
// gpRaceData: a Game Manager member / pointer (gmglobals.h, terrain.h, gamemanager.h); sGfRace is a view.

// One player record of the race set-up: 0x344 bytes, from 0x4c in sGfRace (= sGamePlayerSlot, terrain.h).
struct sGfCarData {
	unsigned int m_d[0xbd];
};
struct sGfTable570e08 {
	int m_d[10];
};
struct sGfPlayer {
	int m_unk0x00[2];
	int m_unk0x08;          // 0x08: kind of opponent (1..6)
	int m_type;             // 0x0c: 1 = human, 2 = computer, 4 = copy of another player
	int m_unk0x10;
	int m_unk0x14;          // 0x14: finishing order slot
	int m_unk0x18;          // 0x18: for type 4, the player to copy
	int m_unk0x1c;
	sGfCarData m_car;       // 0x20
	int m_unk0x314[3];
	sGfTable570e08* m_unk0x320; // 0x320
	sCharacterInfo m_color;       // 0x324
	float m_unk0x334[4];    // 0x334
};
inline sGfPlayer* GfPlayer(int p_index)
{
	return (sGfPlayer*) ((char*) ((sGfRace*) gpRaceData) + 0x4c + p_index * sizeof(sGfPlayer));
}

// The character table at 0x543734 (name, model, ...) and the model choice tables.
struct sGfCharacter {
	char* m_name;
	int m_model;
	int m_unk0x08[3];
};
struct sTextBoxSpeaker;
extern sTextBoxSpeaker g_textBoxSpeakers[];
// 0x543734 is +0x0c of the speaker table at 0x543728 (textbox.h g_textBoxSpeakers, 0x14-byte entries): each
// character entry is a speaker's name and voice set followed by the next speaker's ids.
#define g_unk0x543734 ((sGfCharacter*) ((char*) g_textBoxSpeakers + 0xc))
extern int g_unk0x53ee34[5];
extern int g_unk0x53ee48[5];
extern int NumUnlockableCars; // gameflow.cpp, 0x53ee64
extern int DefaultNumberOfLapsPerTrack[25]; // gameflow.cpp, 0x53ee68
#define g_unk0x5538c8 UniqueBrickNamesFile // uniquebricks.cpp
// 0x5537e8 / 0x553140 are carbuilder.cpp g_uniqueBricksGeneric / UniqueBrickNamesWorldSpecific (read as file names).
extern sFileName g_uniqueBricksGeneric;
struct sBrickFileList;
extern sBrickFileList UniqueBrickNamesWorldSpecific;
// g_unk0x5544e8: gmglobals.h.
// 0x570e08 is declared as char[] in gamemanager.h.
#define g_gfTable570e08 ((sGfTable570e08*) ChassisTable)
int FUN_00498270(int p_a);

// The player block of the settings object (0xac bytes each, from 0xb4).
class cGfSettingsPlayer {
public:
	void MapController(int p_a);
};
class cGfProfileSub { // at 0x1dfc in the profile object
public:
	float GetUpgradeValue(int p_a);
};
// g_unk0x554460: gmglobals.h.
extern int pNVRResource;

struct sGfBlockA {
	unsigned int m_d[0x1fef];
};
struct sGfSaveBuf {
	unsigned int m_d[0x277c];
};
struct sGfBlockB {
	unsigned int m_d[0x78d];
};
extern sGfSaveBuf g_unk0x561b60; // the 0x9df0-byte GameSave file image
// 0x569b14 / 0x569b18 / 0x569b1c / 0x56b94c are fields of that image (the file is read into it whole), not
// separate globals: +0x7fb4 the 0xf00cf00c magic (the settings block's last dwords), +0x7fb8 the settings
// checksum, +0x7fbc the progress block, +0x9dec its checksum. As separate globals the checks of 0x4285a0 always
// failed, so a saved game's settings (texture detail etc.) were never loaded.
#define g_unk0x569b14 (*(unsigned int*) ((char*) &g_unk0x561b60 + 0x7fb4))
#define g_unk0x569b18 (*(int*) ((char*) &g_unk0x561b60 + 0x7fb8))
#define g_unk0x569b1c (*(sGfBlockB*) ((char*) &g_unk0x561b60 + 0x7fbc))
#define g_unk0x56b94c (*(int*) ((char*) &g_unk0x561b60 + 0x9dec))
class cGfG554488 { // the object at 0x554488
public:
	void LoadMouseCursorTextures();
	void FUN_00435b40(int p_a);
	void RemovePlayerFaceTextures(int p_a);
	void RemoveMouseCursorTextures();
	char m_unk0x00[0xdec];
	int m_unk0xdec; // 0xdec
};
// g_unk0x554488: a Game Manager member / pointer (gmglobals.h, terrain.h, gamemanager.h); cGfG554488 is a view.
extern const char* g_unk0x53eecc;
extern const char* g_unk0x53eed0;

class cGfProfile { // the object at 0x554484
public:
	void FUN_00411740();
	void InformRaceResult(int p_a);
	int NewStoryWorldAvailable(void* p_data);
	void NotifySecondariesHaveFinished();
	int* GetCarCreationData(int p_a, int p_b);
	void StartLoadedAdventure();
	int* GetCharacter(int p_a, void* p_out);
};
// g_unk0x554484: a Game Manager member / pointer (gmglobals.h, terrain.h, gamemanager.h); cGfProfile is a view.

int FUN_004b4a60(const char* p_switch);

// The application object through the two slots 0x428270 uses with one argument (cApplication's own
// declarations of 0x80 / 0x84 take other arguments).
class cGfAppView {
public:
	virtual void VTable0x00() = 0;
	virtual void VTable0x04() = 0;
	virtual void VTable0x08() = 0;
	virtual void VTable0x0c() = 0;
	virtual void VTable0x10() = 0;
	virtual void VTable0x14() = 0;
	virtual void VTable0x18() = 0;
	virtual void VTable0x1c() = 0;
	virtual void VTable0x20() = 0;
	virtual void VTable0x24() = 0;
	virtual void VTable0x28() = 0;
	virtual void VTable0x2c() = 0;
	virtual void VTable0x30() = 0;
	virtual void VTable0x34() = 0;
	virtual void VTable0x38() = 0;
	virtual void VTable0x3c() = 0;
	virtual void VTable0x40() = 0;
	virtual void VTable0x44() = 0;
	virtual void VTable0x48() = 0;
	virtual void VTable0x4c() = 0;
	virtual void VTable0x50() = 0;
	virtual void VTable0x54() = 0;
	virtual void VTable0x58() = 0;
	virtual void VTable0x5c() = 0;
	virtual void VTable0x60() = 0;
	virtual void VTable0x64() = 0;
	virtual void VTable0x68() = 0;
	virtual void VTable0x6c() = 0;
	virtual void VTable0x70() = 0;
	virtual void VTable0x74() = 0;
	virtual void VTable0x78() = 0;
	virtual void VTable0x7c() = 0;
	virtual int VTable0x80(int p_a) = 0;
	virtual void VTable0x84(int p_a) = 0;
};

// Objects of other units that the flow's menu handler calls into (placeholders).
struct cRaceManager;
typedef cRaceManager cGfG554474; // the Race Manager (racemanager.h)
// The battle manager (0x554478) is battlemanager.h cBattleManager.
// The foyer controller (0x55447c) is foyer.h cFoyerManager.
class cGfG5544b0 {
public:
	char m_unk0x00[0x5c];
	int m_unk0x5c; // 0x5c: 3 = race / foyer game mode
};
class cGfG5544b4 {
public:
	virtual void VTable0x00() = 0;
	virtual void VTable0x04() = 0;
	virtual void VTable0x08() = 0;
	virtual void VTable0x0c() = 0;
	virtual void VTable0x10() = 0;
	virtual void VTable0x14() = 0;
	virtual void VTable0x18() = 0;
	virtual void VTable0x1c() = 0;
	virtual void VTable0x20() = 0;
	virtual void VTable0x24() = 0;
	virtual void VTable0x28() = 0;
	virtual void VTable0x2c() = 0;
	virtual void VTable0x30() = 0;
	virtual void VTable0x34() = 0;
	virtual void VTable0x38() = 0;
	virtual void VTable0x3c() = 0;
	virtual void VTable0x40() = 0;
	virtual void VTable0x44() = 0;
	virtual void VTable0x48() = 0;
	virtual void VTable0x4c() = 0;
	virtual void VTable0x50() = 0;
	virtual void VTable0x54() = 0;
	virtual void VTable0x58() = 0;
	virtual void VTable0x5c(int p_a) = 0;
	void CheckForNewRecordTime();
};
// g_unk0x554474: a Game Manager member / pointer (gmglobals.h, terrain.h, gamemanager.h); cGfG554474 is a view.
// g_unk0x554478: a Game Manager member / pointer (gmglobals.h, terrain.h, gamemanager.h); cGfG554478 is a view.
inline cFoyerManager* GfFoyer()
{
	return g_unk0x55447c;
}
// g_unk0x5544b0: a Game Manager member / pointer (gmglobals.h, terrain.h, gamemanager.h); cGfG5544b0 is a view.
// g_unk0x5544b4: a Game Manager member / pointer (gmglobals.h, terrain.h, gamemanager.h); cGfG5544b4 is a view.
void IQuiteEnjoyedThatSoLetsDoItAgain();
void LetsGoNextRaceDriverTypePeople();
void ThatsItManGameOverManGameOver();

// The movie player returned by FUN_0049a390: slot 0 plays a file.
// The movie player returned by FUN_0049a390: slot 0 plays a file (w/g46 called it cGmMoviePlayer).
// VTABLE: LEGORACERS2 0x53496c
class cGmMoviePlayer {
public:
	~cGmMoviePlayer() {} // (the static's atexit function, 0x49a3d0)

	virtual void VTable0x00(const char* p_name, int p_loop); // 0x49a3e0
	// FUNCTION: LEGORACERS2 0x4038d0 FOLDED
	virtual void VTable0x04() {}                             // 0x479030
	// FUNCTION: LEGORACERS2 0x403910 FOLDED
	virtual int VTable0x08() { return 0; }                   // 0x473140
};
typedef cGmMoviePlayer cGfMoviePlayer;
cGmMoviePlayer* FUN_0049a390();

// FUN_00403380 (load a file into a buffer): gamemanager.h.
int FUN_004b4b30(const char* p_switch);
// 0x427e90 / 0x427ea0: cSecondaryManager methods (they ignore this; callers pass the flow object).
void RequestExitGame();
int FUN_0042af30();

// Objects the flow object owns.
// The controller state (0x44 of the input set) is inputstate.h sRawInput.
typedef sRawInput sGfInput44;


// The input set (0x78; 0x48 bytes) is inputstate.h cSecondaryControls.
typedef cSecondaryControls cGfInput;

class cGfSub64 {
public:
	void HeadOverride(int p_a);
};

class cGfObj12c : public cObject {
public:
	void ChangeMiniFigMode(int p_a);
	char m_unk0x58[0x0c];
	cGfSub64* m_unk0x64;
};

// Four floats (a colour).
struct sGfVec4 {
	float m_x;
	float m_y;
	float m_z;
	float m_w;
};

// The directional light's init block: light.h sLightInit.
typedef sLightInit sGfLightInit;


// The objects at 0x13c are light.h cDirectionalLight.
typedef cDirectionalLight cGfObj13c;

// The ambient light and its description: light.h.
typedef sAmbientLightDesc sGfAmbientDesc;

typedef cAmbientLight cGfAmbientLight;


// The brick list and its init block: uniquebricks.h.
typedef sUniqueBricksInit sGfBricksInit;

typedef cLegoUniqueBlocks cGfUniqueBricks;

// The pointer at 0x7c is mousecursor.h cMouseControl.
class cMouseControl;
typedef cMouseControl cGfObj7c;
class cGfG554490 { // the object at 0x554490
public:
	void LoadNPCs(int p_a);
	void DestroyNPCs(int p_a);
};
typedef cBodypartManager cGfG554494; // the object at 0x554494 (chardb.h)
class cGfG5544c0 { // the object at 0x5544c0
public:
	void Sleep();
	void ResetTimer();
};
// g_unk0x554490: a Game Manager member / pointer (gmglobals.h, terrain.h, gamemanager.h); cGfG554490 is a view.
// g_unk0x5544c0: a Game Manager member / pointer (gmglobals.h, terrain.h, gamemanager.h); cGfG5544c0 is a view.

// 0x80 is backdrop.h cSecondaryBackGroundManager.
class cSecondaryBackGroundManager;
typedef cSecondaryBackGroundManager cGfMenuA;
// 0x84 is tipbox.h cMenuBoxManager.
// 0x88 is gfmenuc.h cCircularThing (0xac bytes).
// 0x8c is textpair.h cMessageBox.
class cMessageBox;
typedef cMessageBox cGfMenuD;
// 0x6c is carbuilderscreen.h cCarBuilderManager (0x27e4 bytes).
class cCarBuilderManager;
typedef cCarBuilderManager cGfScreen6c;
class cGfScreen70 { // 0x70
public:
	char m_size[0x27b4]; // allocation size of the real class
	void Initialise(cFont* p_font);
	int Update(float p_time, cGfInput* p_input);
	void End();
	cGfScreen70(); // 0x463ec0
	void FUN_00463f20();
	void Destroy();
	void Begin(int p_a);
};
// The object returned by FUN_004c1d30: creates and releases a handle for the disc check.
class cGfDisc {
public:
	virtual void VTable0x00();
	virtual void VTable0x04();
	virtual int VTable0x08(const char* p_a, const char* p_b, const char* p_c, int p_d, int p_e, const char* p_f);
	virtual void VTable0x0c(int p_handle);
};
// FUN_004c1d30 returns the disc object (unk53648c.h cUnk0x5364c0); cGfDisc is a view of it.
// 0x17c is cheatinput.h cLegoCheatDetector.
class cLegoCheatDetector;
typedef cLegoCheatDetector cGfMenuE;
// 0x5544a8 is frontend.h cMenuManager (the Menu Manager, 0x2b4 bytes).
class cMenuManager;
typedef cMenuManager cGfMenuF;
// The object at 0x5543f8 is the Game Manager (gamemanager.h).
typedef cGameManager cGfSaveSystem;
// g_unk0x5544a8: a Game Manager member / pointer (gmglobals.h, terrain.h, gamemanager.h); cGfMenuF is a view.

// The renderer gpRenderer (cDisplay in display.h, which has other signatures for some of the
// slots used here).
class cGfDisplayView {
public:
	// 0x4bec30 (set the detail level): call it as cDisplay::SetOptions (display.h).
	virtual void VTable0x00() = 0;
	virtual void VTable0x04() = 0;
	virtual int VTable0x08(int p_a) = 0; // 0x8
	virtual void VTable0x0c() = 0;
	virtual void VTable0x10() = 0;
	virtual void VTable0x14() = 0;
	virtual void VTable0x18() = 0;
	virtual void VTable0x1c() = 0;
	virtual void VTable0x20() = 0;
	virtual void VTable0x24() = 0;
	virtual void VTable0x28() = 0;
	virtual void VTable0x2c() = 0;
	virtual void VTable0x30() = 0;
	virtual void VTable0x34() = 0;
	virtual void VTable0x38() = 0;
	virtual void VTable0x3c() = 0;
	virtual void VTable0x40() = 0;
	virtual void VTable0x44() = 0;
	virtual void VTable0x48() = 0;
	virtual void VTable0x4c() = 0;
	virtual void VTable0x50() = 0;
	virtual void VTable0x54() = 0;
	virtual void VTable0x58() = 0;
	virtual void VTable0x5c() = 0;
	virtual void VTable0x60() = 0;
	virtual void VTable0x64() = 0;
	virtual void VTable0x68() = 0;
	virtual void VTable0x6c() = 0;
	virtual void VTable0x70() = 0;
	virtual void VTable0x74() = 0;
	virtual void VTable0x78() = 0;
	virtual void VTable0x7c() = 0;
	virtual void VTable0x80() = 0;
	virtual void VTable0x84() = 0;
	virtual void VTable0x88() = 0;
	virtual void VTable0x8c() = 0;
	virtual void VTable0x90() = 0;
	virtual void VTable0x94() = 0;
	virtual void VTable0x98() = 0;
	virtual void VTable0x9c() = 0;
	virtual void VTable0xa0() = 0;
	virtual void VTable0xa4() = 0;
	virtual void VTable0xa8() = 0;
	virtual void VTable0xac() = 0;
	virtual void VTable0xb0() = 0;
	virtual void VTable0xb4() = 0;
	virtual void VTable0xb8() = 0;
	virtual void VTable0xbc() = 0;
	virtual void VTable0xc0() = 0;
	virtual void VTable0xc4() = 0;
	virtual void VTable0xc8() = 0;
	virtual void VTable0xcc() = 0;
	virtual void VTable0xd0() = 0;
	virtual void VTable0xd4() = 0;
	virtual void VTable0xd8() = 0;
	virtual void VTable0xdc() = 0;
	virtual void VTable0xe0() = 0;
	virtual void VTable0xe4() = 0;
	virtual void VTable0xe8() = 0;
	virtual void VTable0xec() = 0;
	virtual void VTable0xf0() = 0;
	virtual void VTable0xf4() = 0;
	virtual void VTable0xf8() = 0;
	virtual void VTable0xfc() = 0;
	virtual void VTable0x100() = 0;
	virtual void VTable0x104() = 0;
	virtual void VTable0x108() = 0;
	virtual void VTable0x10c() = 0;
	virtual void VTable0x110() = 0;
	virtual void VTable0x114() = 0;
	virtual void VTable0x118() = 0;
	virtual void VTable0x11c() = 0;
	virtual void VTable0x120() = 0;
	virtual void VTable0x124() = 0;
	virtual void VTable0x128() = 0;
	virtual void VTable0x12c() = 0;
	virtual void VTable0x130() = 0;
	virtual void VTable0x134() = 0;
	virtual void VTable0x138() = 0;
	virtual void VTable0x13c() = 0;
	virtual void VTable0x140() = 0;
	virtual void VTable0x144() = 0;
	virtual void VTable0x148() = 0;
	virtual void VTable0x14c() = 0;
	virtual void VTable0x150() = 0;
	virtual void VTable0x154() = 0;
	virtual void VTable0x158() = 0;
	virtual void VTable0x15c() = 0;
	virtual void VTable0x160() = 0;
	virtual void VTable0x164() = 0;
	virtual void VTable0x168() = 0;
	virtual int GetModeCount() = 0; // 0x16c
	virtual void GetMode(int p_index, int* p_width, int* p_height, int* p_bpp, int* p_refresh) = 0; // 0x170
	virtual int SetMode(int p_width, int p_height, int p_bpp, int p_refresh) = 0; // 0x174
	virtual void VTable0x178() = 0;
	virtual void VTable0x17c() = 0;
	virtual void VTable0x180(int p_a) = 0; // 0x180
	virtual int VTable0x184() = 0; // 0x184
	virtual void VTable0x188(int p_a) = 0; // 0x188
	virtual void VTable0x18c() = 0;
	virtual void VTable0x190() = 0;
	virtual int VTable0x194() = 0; // 0x194
	virtual void VTable0x198() = 0;
};

class cGfG5544cc { // the object at 0x5544cc: the loading progress bar
public:
	void Begin(int p_a);
	void End();
	void Update(int p_a);
	void FUN_00502a10(float p_fraction);
};
class cGfG5544bc { // the object at 0x5544bc
public:
	void Reset();
};
// g_unk0x5544cc: a Game Manager member / pointer (gmglobals.h, terrain.h, gamemanager.h); cGfG5544cc is a view.
// g_unk0x5544bc: a Game Manager member / pointer (gmglobals.h, terrain.h, gamemanager.h); cGfG5544bc is a view.
// g_unk0x67a418: patch.h (an sObjectDescHeader).

class cGfG5544ac { // the object at 0x5544ac
public:
	void LoadTextures();
	void UnloadTextures();
};
class cGfG5544c4 { // the object at 0x5544c4
public:
	int m_unk0x00;
	cFont* m_unk0x04; // 0x04 the font of the front end texts
	void LoadFonts(int p_a);
	void DestroyFonts(int p_a);
};
// g_unk0x5544ac: a Game Manager member / pointer (gmglobals.h, terrain.h, gamemanager.h); cGfG5544ac is a view.
// g_unk0x5544c4: a Game Manager member / pointer (gmglobals.h, terrain.h, gamemanager.h); cGfG5544c4 is a view.
// 0x67a500 is window.h g_unk0x67a4a0.m_destroyRequested.
// g_unk0x554450: gmglobals.h.
// g_unk0x554454: gmglobals.h.
extern sFileName g_unk0x55dfe0; // the text file name (gamemgr.cpp)
// 10 front end sound files (0x53ed54), then 0x2e car builder model files (0x53ed7c; 0x4270a0).
extern const char* g_unk0x53ed54[10]; // followed in memory by g_unk0x53ed7c (gamemanager.h): the original indexes past 10
extern char g_unk0x53e3c4[9][4];
inline cGfSaveSystem* GfSave()
{
	return &g_unk0x5543f8;
}

// The shared empty function 0x479030 (annotated on cGameManager in the stubs).
inline void FUN_inline_Empty(void* p_this)
{
	((cGameManager*) p_this)->FUN_00479030();
}

// The next value of the second random number generator (inlined by the callers).
inline unsigned int FUN_inline_NextRandom()
{
	cRandomInt* r = &GetRandomWrapper()->m_int1;
	r->m_seed = r->m_mul * r->m_seed + r->m_add;
	return r->m_seed;
}

// The Game Manager's m_unk0x78 (g_unk0x554470, ctor 0x426f20); hudwidget.h and the other users
// call it cHudResources (typedef in gmglobals.h).
// SIZE 0x4f8
// VTABLE: LEGORACERS2 0x5304e0
class cSecondaryManager : public cObject {
public:
	// FUNCTION: LEGORACERS2 0x403910 FOLDED
	int VTable0x14() { return 0; }
	cSecondaryManager(sObjectDesc* p_desc);
	int IsYesNoSubMenuActive();
	int GetLastYesNoSubMenuResult();
	int FUN_00428bf0();                // ignores this
	struct sGfRaceCar* InformRaceHasFinished(); // ignores this
	~cSecondaryManager();

	void InitialiseObject();
	int UpdateObject(float p_time); // VTable0x18: slot 6: the per frame update
	void ShutDownObject();
	// FUNCTION: LEGORACERS2 0x427060
	virtual int GetObjectSize() { return sizeof(*this); }

	void LoadSounds(int p_a);
	void RemoveSounds();
	void SetSoundSettings();
	void SetSoundQuality();
	void Begin();
	void StartMenu(eMenuType p_a);
	void RestartMenu();
	void StartYesNoSubMenu(int p_a, int p_b, int p_c, int p_d, int p_e, int p_f);
	void FUN_00428540();
	int FUN_00428620(unsigned char* p_data, int p_size);

	int FUN_004285a0();
	int FUN_00429400();
	void SetUpStuffAfterLoadingGameData();
	int FUN_00429620(const sDisplayMode* p_mode);
	int GetButtonPressed(unsigned int p_mask);
	int GetCamera3D(cObject** p_out);
	void ReturnCamera3D(cObject** p_out, int p_id);
	int GetMiniFig(cObject** p_out);
	void ReturnMiniFig(cObject** p_out, int p_unused);
	int GetAmbientLight(cObject** p_out);
	void ReturnAmbientLight(cObject** p_out, int p_unused);
	int GetDirectionalLight(cObject** p_out);
	void ReturnDirectionalLight(cObject** p_out, int p_id);
	void LoadGame();
	void FUN_004293b0();
	void FUN_004293d0();
	void SetScreenResolution(int p_value);
	void StartCharacterBuilder(int p_a);
	void StartCarBuilder(int p_a, int p_b);
	void SetVideoToPlay(const char* p_name);

	void UpdateMenu(int p_a, float p_time);
	void UpdateLoadSave(float p_time);
	void SetRaceData();
	void ChooseCars();
	int ChooseAIPlayers(sCharacterInfo* p_characters, int* p_models);
	void StartFrontEnd(int p_a);
	void FinishFrontEnd(int p_a);
	void LoadLanguageStrings();
	void DestroyLanguageStrings();
	void SetNewLanguage(int p_index);
	void DestroyStuffNeededForCDCheck();
	void StartTheRace(int p_a);
	void FindAndStoreAvailableScreenReses();
	void ResetCameraViewport();
	void FUN_0042ab00();

	int DoCDCheck(int p_a);
	void LoadStuffNeededForCDCheck();

	union {
		int m_unk0x58;                // 0x58 state
		int m_state;
	};
	int m_unk0x5c;                    // 0x5c
	int m_unk0x60;                    // 0x60
	int m_unk0x64;                    // 0x64
	int m_unk0x68;                    // 0x68
	cGfScreen6c* m_unk0x6c;          // 0x6c
	cGfScreen70* m_unk0x70;          // 0x70
	cObject* m_unk0x74;               // 0x74
	union {
		cGfInput* m_unk0x78;          // 0x78
		cSecondaryControls* m_input;
	};
	union {
		cGfObj7c* m_unk0x7c;          // 0x7c
		cMouseControl* m_cursor;
	};
	cGfMenuA* m_unk0x80;              // 0x80
	cMenuBoxManager* m_unk0x84;              // 0x84
	cCircularThing* m_unk0x88;              // 0x88
	cGfMenuD* m_unk0x8c;              // 0x8c
	sFileName m_unk0x90;              // 0x90
	cCamera* m_unk0x110;              // 0x110
	cCamera* m_unk0x114[3];         // 0x114
	int m_unk0x120[3];                // 0x120
	cGfObj12c* m_unk0x12c;            // 0x12c
	int m_unk0x130;                   // 0x130
	cObject* m_unk0x134;              // 0x134
	int m_unk0x138;                   // 0x138
	cGfObj13c* m_unk0x13c[3];         // 0x13c
	int m_unk0x148[3];                // 0x148
	cSoundVoice* m_unk0x154[10];      // 0x154
	cGfMenuE* m_unk0x17c;             // 0x17c
	void* m_unk0x180[0x2e];           // 0x180
	int m_unk0x238;                   // 0x238
	int m_unk0x23c;                   // 0x23c
	int m_unk0x240;                   // 0x240
	int m_unk0x244;                   // 0x244
	int m_unk0x248;                   // 0x248
	int m_unk0x24c;                   // 0x24c
	int m_unk0x250;                   // 0x250
	int m_unk0x254;                   // 0x254
	int m_unk0x258[3];                // 0x258
	sDisplayMode m_unk0x264[0x32];    // 0x264
	int m_unk0x4bc;                   // 0x4bc
	int m_unk0x4c0;                   // 0x4c0
	int m_unk0x4c4[2];                // 0x4c4
	int m_unk0x4cc;                   // 0x4cc
	void* m_unk0x4d0;                 // 0x4d0
	void* m_unk0x4d4[9];              // 0x4d4
};

// hudwidget.h's view constructor reads the mode at 0x74 of this object.
inline cHudView::cHudView() : m_unk0x04((int) g_unk0x554470->m_unk0x74), m_unk0x08(0), m_unk0x0c(0) {}

#endif // GAMEFLOW_H
