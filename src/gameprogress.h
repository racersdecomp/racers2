#ifndef GAMEPROGRESS_H
#define GAMEPROGRESS_H

#include "stubs.h"
#include "gmglobals.h"
#include "gamemanager.h" // sPlayerName, cTrackLockData, cCarLockData, sGameSettings (0x53e3bc)
#include "terrain.h"     // sGameState (0x53e3c0)

// Saved game progress (0x4108b0 - 0x4120c0): the object behind the pointer at 0x554484 holds the
// per-player records, the unlock bit sets and the career state, with a backup copy of the whole
// 0x1e34 byte block that is restored by StartLoadedAdventure. All names here are guesses from behaviour.

// Bit sets of the career (0x1df4). SIZE 0x08
struct cGoldenBrickAwards {
	int GetNumGoldenBricks() const; // PS2 name (no PC body; return type not attested)
	cGoldenBrickAwards() { Reset(); }
	void Reset();               // clear
	void GetNumGoldenBricksRace();               // set every bit of set A
	void AwardAll();               // set every bit of set B
	int GetNumGoldenBricksHidden();                // count of bits in set B plus set A
	int AwardAllRace();                // count of bits set in set A (5 x 4 bits)
	int AwardAllHidden();                // count of bits set in set B (5 x 3 bits)
	void AwardGoldenBrickRace(int p_a, int p_b); // set bit (p_a * 4 + p_b - 1) of set A
	int HasGoldenBrickRace(int p_a, int p_b);  // test it
	void AwardGoldenBrickHidden(int p_a, int p_b); // set bit (p_a * 3 + p_b) of set B
	int HasGoldenBrickHidden(int p_a, int p_b);  // test it

	int m_sets[2]; // 0x00 set A, 0x04 set B
};

// Three 5-bit fields (a count 0-10 in the low four bits, a flag in bit 4) at 0x1dfc. SIZE 0x04
struct cCarUpgradeAwards {
	int GetCarUpgradeFromWorld(int p_world) const; // PS2 name (no PC body; return type not attested)
	int HasCarUpgradeForWorld(int p_world) const; // PS2 name (no PC body; return type not attested)
	void Reset(); // PS2 name (no PC body; return type not attested)
	cCarUpgradeAwards() { LockAll(); }
	// 0x40b340: the folded clear of cCarLockData (gamemanager.cpp).
	void LockAll() { ((cCarLockData*) this)->LockAll(); }
	int FUN_00410de0(int p_id);   // maps 1, 2, 3 to field 0, 2, 1; anything else gives -1
	void AwardAll();          // set every flag and bump every count ten times
	void AwardCarUpgrade(int p_i);   // set flag i
	int HasCarUpgrade(int p_i);    // test flag i
	void AwardCarBonus(int p_id);  // set flag of FUN_00410de0(p_id)
	int AwardCarUpgradeForWorld(int p_id);   // test flag of FUN_00410de0(p_id), 0 for an unknown id
	int GetNumCarUpgrades();           // number of flags set
	void FUN_00410f10(int p_i);   // count i = min(count + 1, 10)
	int GetNumCarBonuses(int p_i);    // count i
	float GetUpgradeValue(int p_i);  // count * 0.08 plus 0.2 when the flag is set

	int m_bits; // 0x00
};

// Flag dword with two special values (gamemanager.h cCarLockData); also the dword at 0x240 of the
// settings. Per-race flags, 0x20 bytes (gamemanager.h cTrackLockData; the settings have one at 0x220).
typedef cCarLockData sRaceFlags;
typedef cTrackLockData sRaceBits;

// Player name, wide characters (filled with '-'): gamemanager.h sPlayerName.
typedef sPlayerName sSaveName;

// Colour or position of a player, four dwords. SIZE 0x10
struct sSaveVec4 {
	sSaveVec4() : m_x(0), m_y(0), m_z(0), m_w(0) {}
	int m_x; // 0x00
	int m_y; // 0x04
	int m_z; // 0x08
	int m_w; // 0x0c
};

// The shared empty constructor 0x409190 (a generated stub, folded). SIZE 0x14
struct sSaveCell {
	sSaveCell(); // the shared empty constructor 0x409190 (gameprogress.cpp)
	int m_unk0x00;     // 0x00
	int m_unk0x04;     // 0x04
	char m_pad[0x0c];
};

// One race record. SIZE 0x2f4. The first block's records start with a cell.
struct sSaveRecord : sSaveCell {
	char m_rest[0x2e0]; // 0x14
};

// The backup block's records: a 0x24 byte head and 0x24 cells (built by the vector constructor iterator). SIZE 0x2f4
struct sSaveBackupRecord {
	int m_unk0x00;
	int m_unk0x04;
	int m_unk0x08;
	int m_unk0x0c;
	int m_unk0x10;
	int m_unk0x14;
	int m_unk0x18;
	int m_unk0x1c;
	int m_unk0x20;
	sSaveCell m_cells[0x24];
};

// Player name that fills itself with '-' on construction.
struct sSaveNameInit : sSaveName {
	sSaveNameInit() { FUN_0040aef0(); }
};

// The block copied to and from the backup. SIZE 0x1e34
template <class R>
struct sSaveDataT {
	int m_valid;              // 0x0000
	int m_numPlayers;         // 0x0004
	sSaveNameInit m_names[2]; // 0x0008
	sSaveVec4 m_colours[2];   // 0x0030
	int m_values[2];          // 0x0050
	R m_records[10];          // 0x0058
	int m_unk0x1de0;          // 0x1de0
	int m_unk0x1de4;          // 0x1de4
	int m_unk0x1de8;          // 0x1de8 state of NotifySecondariesHaveFinished
	int m_unk0x1dec;          // 0x1dec
	int m_unk0x1df0;          // 0x1df0
	cGoldenBrickAwards m_unlocks;       // 0x1df4
	cCarUpgradeAwards m_medals;         // 0x1dfc
	int m_unk0x1e00;          // 0x1e00
	sRaceBits m_raceBits;     // 0x1e04
	sRaceFlags m_unk0x1e24;   // 0x1e24
	float m_unk0x1e28;        // 0x1e28
	int m_magic;              // 0x1e2c 0xb00bface
	int m_unk0x1e30;          // 0x1e30
};
typedef sSaveDataT<sSaveRecord> sSaveData;

// Objects (foyer hot spots) tracked in the three slots at 0x3c68 of the save game; their class is
// not decompiled.
class cSaveTracked {
public:
	void GoldenBrickCollected();

	char m_unk0x00[0x10];
	char m_name[0x5c]; // 0x10 name; its last character is a digit 1-3
	int m_unk0x6c;     // 0x6c
	char m_unk0x70[0x44];
	int m_unk0xb4;     // 0xb4
	int m_unk0xb8;     // 0xb8
};

// The other objects this unit uses are Game Manager members (gmglobals.h): 0x554470 cHudResources,
// 0x554474 cRaceManager (startlights.h; +0x70 -> sUnk0x554474Sub0x70), 0x55447c cFoyerManager
// (foyerhotspot.h), 0x554480 cHUDManager (hud.h), 0x554490 cNPCTextManager (voiceplayer.h). The game state
// (0x53e3c0) is terrain.h sGameState: its player slots at 0x4c hold the record at +0x20, the colour
// at +0x324 and the value at +0x334. The settings (0x53e3bc) are gamemanager.h sGameSettings.
struct sUnk0x554474Sub0x70;
typedef sUnk0x554474Sub0x70 sProgressUnk70;

// The Game Manager's m_unk0x8c (g_unk0x554484).
// The saved game. The block at 0x1e34 is the backup of the one at 0. SIZE 0x3c74
class cStoryManager : public sSaveData {
public:
	void Initialise(); // PS2 name (no PC body; return type not attested)
	void ShutDown(); // PS2 name (no PC body; return type not attested)
	cStoryManager();                                  // 0x410fc0
	~cStoryManager();                                 // empty (FOLDED 0x479030)
	void SetDefaultValues();                          // reset to a new game
	void SetPlayerName(const sSaveName* p_name, int p_i);
	void FUN_00410b80(const sSaveVec4* p_colour, int p_value, int p_i);
	void FUN_00410bc0(const sSaveRecord* p_record, int p_a, int p_b);
	sSaveRecord* GetCarCreationData(int p_a, int p_b);
	sSaveVec4* GetCharacter(int p_i, int* p_value);
	void FUN_004110e0();
	void SetStoryRaceDifficulty();
	int RegisterGoldenBrick(cSaveTracked* p_obj);
	void UnregisterGoldenBrick(cSaveTracked* p_obj);
	void GoldenBrickCollected(cSaveTracked* p_obj);
	int FUN_004112b0(cSaveTracked* p_obj);
	void BonusVortexActivated(cSaveTracked* p_obj);
	int NotifyBonusGameWon();
	void AwardCarBonus(int p_i);
	void SetNewUnlockedTracks();
	void ResetStoryData();
	void StartLoadedAdventure();                          // restore the backup
	int NewStoryWorldAvailable(const sSaveData* p_data);    // load a block
	void FUN_00411740();                          // back up
	int ShouldFireworksBeOn();
	int DoINeedToPlayTheCredits();
	void NotifySecondariesHaveFinished();
	int PlayStoryContinuationScript(int p_i);
	int FUN_00411a30(int p_i);
	void InformRaceResult(sProgressUnk70* p_obj);
	int HasBossBeenDefeated(int p_i);
	int FUN_00411cb0(int p_i);
	void GetFoyerTarget(int* p_a, int* p_b);
	void TeleportToWorld(int p_i);
	void AtJumpPointNotTeleporting();
	void SetTargetJumpPoint(int p_i);
	int ActivateCheat(int p_i);

	sSaveDataT<sSaveBackupRecord> m_backup; // 0x1e34
	cSaveTracked* m_tracked[3];       // 0x3c68
};

// 0x53eb08: the five movies of the career.
extern const char* g_progressMovies[5];
// 0x55e568: the object names of the foyer (gameprogress.cpp; used by foyer.cpp).
extern String24 g_progressScriptNames[7];

#endif // GAMEPROGRESS_H
