#ifndef GAMEPROGRESS_H
#define GAMEPROGRESS_H

#include "stubs.h"
#include "brickcreation.h" // sBrickCreationWrapper, Vector
#include "gmglobals.h"
#include "gamemanager.h" // sPlayerName, cTrackLockData, cCarLockData, sGameSettings (0x53e3bc)
#include "terrain.h"     // sGameState (0x53e3c0)

// Saved game progress (0x4108b0 - 0x4120c0): the object behind the pointer at 0x554484 holds the
// per-player records, the unlock bit sets and the career state, with a backup copy of the whole
// 0x1e34 byte block that is restored by StartLoadedAdventure. All names here are guesses from behaviour.

// Bit sets of the career (0x1df4). SIZE 0x08
struct cGoldenBrickAwards {
	cGoldenBrickAwards() { Reset(); }
	void Reset();               // clear
	void AwardAllRace();           // set every bit of set A
	void AwardAllHidden();         // set every bit of set B
	int GetNumGoldenBricks() const;       // count of bits in set B plus set A
	int GetNumGoldenBricksRace() const;   // count of bits set in set A (5 x 4 bits)
	int GetNumGoldenBricksHidden() const; // count of bits set in set B (5 x 3 bits)
	void AwardGoldenBrickRace(int p_a, int p_b); // set bit (p_a * 4 + p_b - 1) of set A
	int HasGoldenBrickRace(int p_a, int p_b) const;  // test it
	void AwardGoldenBrickHidden(int p_a, int p_b); // set bit (p_a * 3 + p_b) of set B
	int HasGoldenBrickHidden(int p_a, int p_b) const;  // test it

	int m_sets[2]; // 0x00 set A, 0x04 set B
};

// Three 5-bit fields (a count 0-10 in the low four bits, a flag in bit 4) at 0x1dfc. SIZE 0x04
struct cCarUpgradeAwards {
	int GetCarUpgradeFromWorld(int p_world) const; // PS2 name (no PC body; return type not attested)
	int HasCarUpgradeForWorld(int p_world) const; // PS2 name (no PC body; return type not attested)
	void Reset(); // m_bits = 0 (FOLDED 0x40b340 with cCarLockData::LockAll)
	cCarUpgradeAwards() { Reset(); }
	int FUN_00410de0(int p_id);   // maps 1, 2, 3 to field 0, 2, 1; anything else gives -1
	void AwardAll();          // set every flag and bump every count ten times
	void AwardCarUpgrade(int p_i);   // set flag i
	int HasCarUpgrade(int p_i) const;    // test flag i
	void AwardCarBonus(int p_id);  // set flag of FUN_00410de0(p_id)
	int AwardCarUpgradeForWorld(int p_id);   // test flag of FUN_00410de0(p_id), 0 for an unknown id
	int GetNumCarUpgrades();           // number of flags set
	void FUN_00410f10(int p_i);   // count i = min(count + 1, 10)
	int GetNumCarBonuses(int p_i) const;    // count i
	float GetUpgradeValue(int p_i) const;  // count * 0.08 plus 0.2 when the flag is set

	int m_bits; // 0x00
};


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

// TEMP-HEADER-PAD: G10 symbol count. Dropping sSaveCell / sSaveBackupRecord moved ties in 0x446790 and
// 0x450e70; +52 declarations (mod 64) restores both. Never referenced.
extern int g_padGameProgress00, g_padGameProgress01, g_padGameProgress02, g_padGameProgress03,
	g_padGameProgress04, g_padGameProgress05, g_padGameProgress06, g_padGameProgress07,
	g_padGameProgress08, g_padGameProgress09, g_padGameProgress10, g_padGameProgress11,
	g_padGameProgress12, g_padGameProgress13, g_padGameProgress14, g_padGameProgress15,
	g_padGameProgress16, g_padGameProgress17, g_padGameProgress18, g_padGameProgress19,
	g_padGameProgress20, g_padGameProgress21, g_padGameProgress22, g_padGameProgress23,
	g_padGameProgress24, g_padGameProgress25, g_padGameProgress26, g_padGameProgress27,
	g_padGameProgress28, g_padGameProgress29, g_padGameProgress30, g_padGameProgress31,
	g_padGameProgress32, g_padGameProgress33, g_padGameProgress34, g_padGameProgress35,
	g_padGameProgress36, g_padGameProgress37, g_padGameProgress38, g_padGameProgress39,
	g_padGameProgress40, g_padGameProgress41, g_padGameProgress42, g_padGameProgress43,
	g_padGameProgress44, g_padGameProgress45, g_padGameProgress46, g_padGameProgress47,
	g_padGameProgress48, g_padGameProgress49, g_padGameProgress50, g_padGameProgress51;

// match-only INLINE-PAD: stands in for a missing real inline
inline void FUN_inline_PadSaveRecord() {}

// One race record of the live block: the car saved for that race (sBrickCreationWrapper's layout; only the brick
// count is read here). The constructor is empty and inline, and c2 leaves this one site out of line: the original
// calls the shared empty constructor 0x409190 on each of the ten records. It needs four nested inline sites to
// be refused; the two Vectors are two of them. The bricks stay raw: an array of sBrickCreationInfo would make the
// constructor run the vector constructor iterator, which the original does only for the backup block.
// SIZE 0x2f4
struct sSaveRecord {
	// FUNCTION: LEGORACERS2 0x409190 FOLDED
	sSaveRecord()
	{
		FUN_inline_PadSaveRecord(); // match-only INLINE-PAD: stands in for a missing real inline
		FUN_inline_PadSaveRecord(); // match-only INLINE-PAD: stands in for a missing real inline
	}

	int m_count;           // 0x00 number of bricks
	int m_version;         // 0x04
	int m_chassis;         // 0x08
	Vector m_min;          // 0x0c
	Vector m_max;          // 0x18
	char m_bricks[0x2d0]; // 0x24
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
	cTrackLockData m_raceBits; // 0x1e04
	cCarLockData m_unk0x1e24; // 0x1e24
	float m_unk0x1e28;        // 0x1e28
	int m_magic;              // 0x1e2c 0xb00bface
	int m_unk0x1e30;          // 0x1e30
};
typedef sSaveDataT<sSaveRecord> sSaveData;

// The golden bricks of a world (cGoldenBrick, goldenbrick.h) register in the three slots at 0x3c68 of the
// save game; the bonus vortex (cBonusVortex, bonusvortex.h) asks for its colour scheme and reports activation.
class cGoldenBrick;
class cBonusVortex;

// The other objects this unit uses are Game Manager members (gmglobals.h): 0x554470 cHudResources,
// 0x554474 cRaceManager (startlights.h; +0x70 -> sUnk0x554474Sub0x70), 0x55447c cFoyerManager
// (foyerhotspot.h), 0x554480 cHUDManager (hud.h), 0x554490 cNPCTextManager (voiceplayer.h). The game state
// (0x53e3c0) is terrain.h sGameState: its player slots at 0x4c hold the record at +0x20, the colour
// at +0x324 and the value at +0x334. The settings (0x53e3bc) are gamemanager.h sGameSettings.
struct sUnk0x554474Sub0x70;
typedef sUnk0x554474Sub0x70 sProgressUnk70;

// PS2 names the type; the enumerators are ours.
enum eStoryScript { tStoryScriptNone = -1, tStoryScript0 = 0 }; // UNSURE-ENUM: count guessed

// The Game Manager's m_unk0x8c (g_unk0x554484).
// The saved game. The block at 0x1e34 is the backup of the one at 0. SIZE 0x3c74
class cStoryManager : public sSaveData {
public:
	void Initialise(); // PS2 name (no PC body; return type not attested)
	void ShutDown(); // PS2 name (no PC body; return type not attested)
	cStoryManager();                                  // 0x410fc0
	~cStoryManager();                                 // empty (FOLDED 0x479030)
	void SetDefaultValues();                          // reset to a new game
	void SetPlayerName(const sSaveName& p_name, int p_i);
	void FUN_00410b80(const sSaveVec4* p_colour, int p_value, int p_i);
	void FUN_00410bc0(const sSaveRecord* p_record, int p_a, int p_b);
	sSaveRecord* GetCarCreationData(int p_a, int p_b);
	sSaveVec4* GetCharacter(int p_i, int& p_value);
	void StartAdventure();
	void SetStoryRaceDifficulty();
	int RegisterGoldenBrick(cGoldenBrick* p_obj);
	void UnregisterGoldenBrick(cGoldenBrick* p_obj);
	void GoldenBrickCollected(cGoldenBrick* p_obj);
	int FUN_004112b0(cBonusVortex* p_obj);
	void BonusVortexActivated(const cBonusVortex* p_obj);
	int NotifyBonusGameWon();
	void AwardCarBonus(int p_i);
	void SetNewUnlockedTracks();
	void ResetStoryData();
	void StartLoadedAdventure();                          // restore the backup
	int NewStoryWorldAvailable(const sSaveData* p_data);    // load a block
	void FUN_00411740();                          // back up
	int ShouldFireworksBeOn() const;
	int DoINeedToPlayTheCredits() const;
	void NotifySecondariesHaveFinished();
	int PlayStoryContinuationScript(int p_i);
	int GetJumpPointScript(int p_i);
	void InformRaceResult(sProgressUnk70* p_obj);
	int HasBossBeenDefeated(int p_i);
	int GetStartOfFoyerScript(int p_i);
	void GetFoyerTarget(eStoryScript& p_a, int& p_b);
	void TeleportToWorld(int p_i);
	void AtJumpPointNotTeleporting();
	void SetTargetJumpPoint(int p_i);
	int ActivateCheat(int p_i);

	sSaveDataT<sBrickCreationWrapper> m_backup; // 0x1e34
	cGoldenBrick* m_tracked[3];       // 0x3c68
	int IsBonusVortexActive(const cBonusVortex*); // PS2 (no PC body; return type assumed)
};

// 0x53eb08: the five movies of the career.
extern const char* g_progressMovies[5];
// 0x55e568: the object names of the foyer (gameprogress.cpp; used by foyer.cpp).
extern String24 g_progressScriptNames[7];

#endif // GAMEPROGRESS_H
