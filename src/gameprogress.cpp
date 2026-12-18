#include "speedconv.h"
#include "startlights.h"
#include "gamestatics.h"
#include "gameprogress.h"
#include "aisupervisor.h"

#include "maths.h"
#include "hudwidget.h"
#include "foyerhotspot.h"
#include "hud.h"
#include "voiceplayer.h"

// ci-ui merge: views of other units forward inline to the real classes.
#include "goldenbrick.h"
#include "bonusvortex.h"
#include "racemanager.h"
#include "terrain.h"
#include "foyer.h"
#include "gameflow.h"
#include "menutype.h"
#include "gamemanager.h"
#include "cheatinput.h"

// 0x4108b0 (jmp thunk) / 0x4108c0: dynamic initialiser of this unit's copy of DOUBLE_PI, from
// maths.h. Not annotated. The other jmp thunk + initialiser pairs below (0x4108d0/0x4108e0,
// 0x410900/0x410910, 0x410930/0x410940, 0x410950/0x410960, 0x410980/0x410990 and the one at
// 0x4109c0) are the compiler generated initialisers of the globals of this unit, in order.

// Names of the career scripts / cutscenes, indexed by the mode id.
// GLOBAL: LEGORACERS2 0x53eb08
const char* g_progressMovies[5] = {
	"Game Data\\Movies\\test2.mpg", "Game Data\\Movies\\ARCTIC.mpg", "Game Data\\Movies\\DINO.mpg",
	"Game Data\\Movies\\MARS.mpg", "Game Data\\Movies\\XALAX.mpg"
};

// GLOBAL: LEGORACERS2 0x55e568
String24 g_progressScriptNames[7] = {
	"intro", "intro2", "intro3", "workmanchallenge", "postmanchallenge", "firemanchallenge", "policemanchallenge"
};

// Medal / unlock requirements per career stage: unlock set A count, total count, medal count.
// GLOBAL: LEGORACERS2 0x52f9d0
const int WorldAccess[5][3] = {
	{ 0, 0, 0 }, { 4, 9, 0 }, { 4, 4, 0 }, { 4, 8, 0 }, { 4, 16, 3 }
};

// FUNCTION: LEGORACERS2 0x410a30
void cStoryManager::SetDefaultValues()
{
	m_valid = 1;
	m_magic = 0xb00bface;
	m_numPlayers = gpRaceData->m_gameType == tGameTypeSplitScreen ? 2 : 1;
	int i;
	for (i = 0; i < m_numPlayers; i++) {
		SetPlayerName(gpGameData->m_playerName[i], i);
	}
	for (i = 0; i < m_numPlayers; i++) {
		m_colours[i] = sCharacterInfo(0, 0, 0, 0);
	}
	for (i = 0; i < m_numPlayers; i++) {
		m_values[i] = 1;
	}
	for (i = 0; i < m_numPlayers * 5; i++) {
		m_records[i].m_count = 0;
	}
	m_worldID = 0;
	m_storyScript = -1;
	m_finishAction = tStoryFinishNewWorld;
	m_targetJumpPoint = 10;
	m_foyerStartSlot = 8;
	m_unlocks.Reset();
	m_medals.Reset();
	m_xalaxBossBeaten = 0;
	m_raceBits.LockAll();
	m_wonCars.LockAll();
	m_difficultyOffset = 0;
}

// FUNCTION: LEGORACERS2 0x410b60
void cStoryManager::SetPlayerName(const sSaveName& p_name, int p_index)
{
	m_names[p_index] = p_name;
}

// FUNCTION: LEGORACERS2 0x410b80
void cStoryManager::SetCharacter(const sCharacterInfo* p_colour, int p_value, int p_index)
{
	m_colours[p_index] = *p_colour;
	m_values[p_index] = p_value;
}

// FUNCTION: LEGORACERS2 0x410bc0
void cStoryManager::SetCarCreationData(const sSaveRecord* p_record, int p_player, int p_world)
{
	m_records[p_player * 5 + p_world] = *p_record;
}

// FUNCTION: LEGORACERS2 0x410bf0
sSaveRecord* cStoryManager::GetCarCreationData(int p_player, int p_world)
{
	return &m_records[p_player * 5 + p_world];
}

// FUNCTION: LEGORACERS2 0x410c10
sCharacterInfo* cStoryManager::GetCharacter(int p_index, int& p_value)
{
	p_value = m_values[p_index];
	return &m_colours[p_index];
}

// FUNCTION: LEGORACERS2 0x410c30
void cGoldenBrickAwards::Reset()
{
	for (int i = 0; i < 2; i++) {
		m_sets[i] = 0;
	}
}

// FUNCTION: LEGORACERS2 0x410c40
void cGoldenBrickAwards::AwardAllRace()
{
	for (int i = 0; i < 5; i++) {
		for (int race = 0; race < 4; race++) {
			if (!HasGoldenBrickRace(i, race + 1)) {
				AwardGoldenBrickRace(i, race + 1);
			}
		}
	}
}

// FUNCTION: LEGORACERS2 0x410c80
void cGoldenBrickAwards::AwardAllHidden()
{
	for (int i = 0; i < 5; i++) {
		for (int j = 0; j < 3; j++) {
			if (!HasGoldenBrickHidden(i, j)) {
				AwardGoldenBrickHidden(i, j);
			}
		}
	}
}

// FUNCTION: LEGORACERS2 0x410cb0
int cGoldenBrickAwards::GetNumGoldenBricks() const
{
	int hidden = GetNumGoldenBricksHidden();
	return GetNumGoldenBricksRace() + hidden;
}

// FUNCTION: LEGORACERS2 0x410cd0
int cGoldenBrickAwards::GetNumGoldenBricksRace() const
{
	int n = 0;
	for (int i = 0; i < 5; i++) {
		for (int race = 0; race < 4; race++) {
			if (HasGoldenBrickRace(i, race + 1)) {
				n++;
			}
		}
	}
	return n;
}

// FUNCTION: LEGORACERS2 0x410d10
int cGoldenBrickAwards::GetNumGoldenBricksHidden() const
{
	int n = 0;
	for (int i = 0; i < 5; i++) {
		for (int j = 0; j < 3; j++) {
			if (HasGoldenBrickHidden(i, j)) {
				n++;
			}
		}
	}
	return n;
}

// FUNCTION: LEGORACERS2 0x410d40
void cGoldenBrickAwards::AwardGoldenBrickRace(int p_world, int p_race)
{
	m_sets[0] |= 1 << (p_world * 4 + p_race - 1);
	gTheGameManager.m_pStoryManager->SetNewUnlockedTracks();
}

// FUNCTION: LEGORACERS2 0x410d70
int cGoldenBrickAwards::HasGoldenBrickRace(int p_world, int p_race) const
{
	char bits = m_sets[0] >> (p_world * 4 + p_race - 1);
	if (bits & 1) {
		return 1;
	}
	return 0;
}

// FUNCTION: LEGORACERS2 0x410d90
void cGoldenBrickAwards::AwardGoldenBrickHidden(int p_world, int p_brick)
{
	m_sets[1] |= 1 << (p_world * 3 + p_brick);
	gTheGameManager.m_pStoryManager->SetNewUnlockedTracks();
}

// FUNCTION: LEGORACERS2 0x410dc0
int cGoldenBrickAwards::HasGoldenBrickHidden(int p_world, int p_brick) const
{
	char bits = m_sets[1] >> (p_world * 3 + p_brick);
	if (bits & 1) {
		return 1;
	}
	return 0;
}

// FUNCTION: LEGORACERS2 0x410de0
int cCarUpgradeAwards::GetCarUpgradeFromWorld(int p_id) const
{
	int result = -1;
	switch (p_id) {
	case tWorldArctic:
		result = tCarUpgradeWheels;
		break;
	case tWorldDino:
		result = tCarUpgradeEngine;
		break;
	case tWorldMars:
		result = tCarUpgradeShield;
		break;
	}
	return result;
}

// FUNCTION: LEGORACERS2 0x410e10
void cCarUpgradeAwards::AwardAll()
{
	for (int i = 0; i < 3; i++) {
		AwardCarUpgrade(i);
		for (int j = 0; j < 10; j++) {
			AwardCarBonus((eCarUpgradeType) i);
		}
	}
}

// FUNCTION: LEGORACERS2 0x410e40
void cCarUpgradeAwards::AwardCarUpgrade(int p_world)
{
	m_bits |= 1 << (p_world * 5 + 4);
	gTheGameManager.m_pStoryManager->SetNewUnlockedTracks();
}

// FUNCTION: LEGORACERS2 0x410e70
int cCarUpgradeAwards::HasCarUpgrade(eCarUpgradeType p_world) const
{
	char bits = m_bits >> (p_world * 5 + 4);
	if (bits & 1) {
		return 1;
	}
	return 0;
}

// FUNCTION: LEGORACERS2 0x410e90
void cCarUpgradeAwards::AwardCarUpgradeForWorld(int p_world)
{
	AwardCarUpgrade(GetCarUpgradeFromWorld(p_world));
}

// FUNCTION: LEGORACERS2 0x410eb0
int cCarUpgradeAwards::HasCarUpgradeForWorld(int p_world) const
{
	int i = GetCarUpgradeFromWorld(p_world);
	if (i == -1) {
		return 0;
	}
	return HasCarUpgrade((eCarUpgradeType) i);
}

// FUNCTION: LEGORACERS2 0x410ee0
int cCarUpgradeAwards::GetNumCarUpgrades()
{
	int n = 0;
	for (int i = 0; i < 3; i++) {
		if (HasCarUpgrade((eCarUpgradeType) i)) {
			n++;
		}
	}
	return n;
}

// FUNCTION: LEGORACERS2 0x410f10
void cCarUpgradeAwards::AwardCarBonus(eCarUpgradeType p_type)
{
	int count = GetNumCarBonuses(p_type);
	if (count < 10) {
		int shift = p_type * 5;
		m_bits = (m_bits & ~(0xf << shift)) | (((count + 1) & 0xf) << shift);
	}
}

// FUNCTION: LEGORACERS2 0x410f50
int cCarUpgradeAwards::GetNumCarBonuses(eCarUpgradeType p_world) const
{
	return (m_bits >> (p_world * 5)) & 0xf;
}

// GLOBAL: LEGORACERS2 0x52fa0c
const float c_medalCountScale = 0.08f;
// FUNCTION: LEGORACERS2 0x410f70
float cCarUpgradeAwards::GetUpgradeValue(eCarUpgradeType p_world) const
{
	float bonus = 0.0f;
	if (HasCarUpgrade((eCarUpgradeType) p_world)) {
		bonus = 0.2f;
	}
	int count = GetNumCarBonuses((eCarUpgradeType) p_world);
	return count * c_medalCountScale + bonus;
}

// Both blocks' constructors are the implicit inline ones: the records' and bit sets' constructors are expanded
// except sSaveRecord's (called, the shared 0x409190).
// FUNCTION: LEGORACERS2 0x410fc0
cStoryManager::cStoryManager()
{
	for (int i = 0; i < 3; i++) {
		m_tracked[i] = 0;
	}
	m_valid = 0;
	m_backup.m_valid = 0;
}

// FUNCTION: LEGORACERS2 0x4110e0
void cStoryManager::StartAdventure()
{
	SetDefaultValues();
	m_raceBits.UnlockWorld(0);
	m_raceBits.UnlockTrack(0, 1);
}

// FUNCTION: LEGORACERS2 0x411110
void cStoryManager::SetStoryRaceDifficulty()
{
	int n = m_raceBits.GetWorldUnlockOrder(gpRaceData->m_worldID);
	float difficulty = n * 0.14f + 0.3f;
	if (n == 0 && gpRaceData->m_trackID == 1) {
		difficulty = 0.15f;
	}
	difficulty += m_difficultyOffset;
	if (gpRaceData->m_worldID == tWorldDino && gpRaceData->m_trackID == 5) {
		difficulty -= 0.2f;
	}
	if (difficulty > 1.0f) {
		gpRaceData->m_currentDifficulty = 1.0f;
	} else if (difficulty < 0.03f) {
		gpRaceData->m_currentDifficulty = 0.03f;
	} else {
		gpRaceData->m_currentDifficulty = difficulty;
	}
}

// FUNCTION: LEGORACERS2 0x4111b0
int cStoryManager::RegisterGoldenBrick(cGoldenBrick* p_obj)
{
	if (!gpRaceData->m_adventureMode) {
		return 0;
	}
	const char* end = p_obj->m_name.m_name;
	if (*end) {
		do {
			end++;
		} while (*end);
	}
	char last = end[-1];
	int i = -1;
	if (last >= '1' && last < '4') {
		i = last - '1';
	}
	if (i < 0) {
		return 0;
	}
	int unlocked = m_unlocks.HasGoldenBrickHidden(gpRaceData->m_worldID, i);
	if (!unlocked) {
		m_tracked[i] = p_obj;
	}
	return unlocked == 0;
}

// FUNCTION: LEGORACERS2 0x411230
void cStoryManager::UnregisterGoldenBrick(cGoldenBrick* p_obj)
{
	for (int i = 0; i < 3; i++) {
		if (m_tracked[i] == p_obj) {
			m_tracked[i] = 0;
			break;
		}
	}
}

// FUNCTION: LEGORACERS2 0x411260
void cStoryManager::GoldenBrickCollected(cGoldenBrick* p_obj)
{
	int i;
	for (i = 0; i < 3; i++) {
		if (m_tracked[i] == p_obj) {
			break;
		}
	}
	if (i < 3) {
		m_unlocks.AwardGoldenBrickHidden(gpRaceData->m_worldID, i);
		p_obj->GoldenBrickCollected();
	}
}

// FUNCTION: LEGORACERS2 0x4112b0
int cStoryManager::IsBonusVortexActive(const cBonusVortex* p_obj)
{
	if (!gpRaceData->m_adventureMode) {
		return -2;
	}
	int obj = p_obj->m_vortexIndex;
	cTrackLockData bits = m_raceBits;
	int bonus = -1;
	int bonus0 = bits.IsBonusUnlocked(gpRaceData->m_worldID, 0);
	int bonus1 = bits.IsBonusUnlocked(gpRaceData->m_worldID, 1);
	if (bonus0 || bonus1) {
		bonus = bits.GetBonusUnlockOrder(gpRaceData->m_worldID);
	}
	int found = 0;
	int unlocked = 0;
	if (gpRaceData->m_raceType == tRaceTypeAdventureRace) {
		found = 1;
	} else if (gpRaceData->m_raceType == tRaceTypeFoyer) {
		int world = gpRaceData->m_worldID;
		if (!world) {
			found = 1;
		}
		int flag;
		if (gTheGameManager.m_pFoyerManager->m_state == tFoyerStateNone) {
			flag = gTheGameManager.m_pFoyerManager->m_exploreRequested;
		} else {
			flag = gTheGameManager.m_pFoyerManager->m_exploreMode;
		}
		if (flag) {
			found = 1;
		} else if (!found) {
			if (m_raceBits.IsBonusUnlocked(world, obj)) {
				found = 1;
				unlocked = 1;
			}
		}
	}
	int result = -2;
	if (found) {
		if (bonus == -1) {
			result = bonus;
		} else if (unlocked) {
			result = obj;
		} else {
			result = bonus != obj;
		}
	}
	return result;
}

// FUNCTION: LEGORACERS2 0x4113e0
void cStoryManager::BonusVortexActivated(const cBonusVortex* p_obj)
{
	int flag = p_obj->m_bonusGame == 1;
	if (!m_raceBits.IsBonusUnlocked(gpRaceData->m_worldID, flag)) {
		m_raceBits.UnlockBonus(gpRaceData->m_worldID, flag, p_obj->m_vortexIndex);
		gpGameData->m_trackLockData.Merge(m_raceBits);
		gpGameData->m_trackLockData.UnlockAllTracksForUnlockedWorlds(1, 0);
	}
	eRaceType mode = gpRaceData->m_raceType;
	if (mode == tRaceTypeFoyer) {
		if (gTheGameManager.m_pFoyerManager->m_state == 1) {
			gTheGameManager.m_pFoyerManager->GoToBonus(flag, p_obj->m_vortexIndex);
		}
	} else if (mode == tRaceTypeAdventureRace) {
		gTheGameManager.m_pRaceManager->QuitRaceToBonus(flag);
	}
}

// FUNCTION: LEGORACERS2 0x4114a0
int cStoryManager::NotifyBonusGameWon()
{
	sRaceData* state = gpRaceData;
	if (!state->m_adventureMode) {
		return 0;
	}
	int bit = state->m_trackID - 1;
	if (m_raceBits.IsBonusCompleted(state->m_worldID, bit)) {
		return 0;
	}
	m_raceBits.SetBonusCompleted(gpRaceData->m_worldID, bit);
	return 1;
}

// FUNCTION: LEGORACERS2 0x4114f0
void cStoryManager::AwardCarBonus(int p_world)
{
	cCarUpgradeAwards* medals = &m_medals;
	if (medals->GetNumCarBonuses((eCarUpgradeType) p_world) < 10) {
		medals->AwardCarBonus((eCarUpgradeType) p_world);
	}
}

// FUNCTION: LEGORACERS2 0x411520
void cStoryManager::SetNewUnlockedTracks()
{
	if (!gpRaceData->m_adventureMode) {
		return;
	}
	cGoldenBrickAwards* awards = &m_unlocks;
	int raceBricks = awards->GetNumGoldenBricksRace();
	int hiddenBricks = awards->GetNumGoldenBricks();
	int upgrades = m_medals.GetNumCarUpgrades();
	for (int i = 0; i < 5; i++) {
		if (!m_raceBits.IsControllerActive(i) && raceBricks >= WorldAccess[i][0] && hiddenBricks >= WorldAccess[i][1]
			&& upgrades >= WorldAccess[i][2]) {
			m_raceBits.UnlockWorld(i);
		}
		for (int j = 1; j <= 5; j++) {
			if (i == 0 && j == 5) {
				continue;
			}
			if (m_raceBits.IsTrackUnlocked(i, j)) {
				continue;
			}
			if (!m_raceBits.IsControllerActive(i)) {
				continue;
			}
			if (i == 0) {
				if (j != 1 && !awards->HasGoldenBrickRace(i, j - 1)) {
					continue;
				}
			} else if (j >= 5) {
				int ok = 1;
				for (int race = 1; race < 5; race++) {
					if (!awards->HasGoldenBrickRace(i, race)) {
						ok = 0;
					}
				}
				if (!ok) {
					continue;
				}
			}
			m_raceBits.UnlockTrack(i, j);
		}
	}
	gpGameData->m_trackLockData.Merge(m_raceBits);
	gpGameData->m_trackLockData.UnlockAllTracksForUnlockedWorlds(1, 0);
}

// FUNCTION: LEGORACERS2 0x411670
void cStoryManager::ResetStoryData()
{
	StartAdventure();
	gpRaceData->m_worldID = tWorldSandyBay;
}

// FUNCTION: LEGORACERS2 0x411690
void cStoryManager::StartLoadedAdventure()
{
	sSaveData* save = this;
	*save = m_backup;
	for (int i = 0; i < m_numPlayers; i++) {
		gpGameData->SetPlayerName(m_names[i], i);
	}
	gpRaceData->m_worldID = m_worldID;
	gpRaceData->m_raceType = tRaceTypeFoyer;
	m_finishAction = tStoryFinishLoadedGame;
}

// FUNCTION: LEGORACERS2 0x411700
int cStoryManager::SetLoadedStoryData(sSaveData* p_data)
{
	if (p_data->m_valid == 0) {
		return 1;
	}
	if (p_data->m_magic != 0xb00bface) {
		return 0;
	}
	m_backup = *p_data;
	return 1;
}

// FUNCTION: LEGORACERS2 0x411740
void cStoryManager::SaveStoryData()
{
	sSaveData* save = this;
	m_backup = *save;
}

// FUNCTION: LEGORACERS2 0x411760
int cStoryManager::ShouldFireworksBeOn() const
{
	if (!gpRaceData->m_adventureMode) {
		return 0;
	}
	if (gpRaceData->m_worldID) {
		return 0;
	}
	if (!m_xalaxBossBeaten) {
		return 0;
	}
	return m_unlocks.GetNumGoldenBricks() >= 0x23;
}

// FUNCTION: LEGORACERS2 0x4117a0
int cStoryManager::DoINeedToPlayTheCredits() const
{
	if (!gpRaceData->m_adventureMode) {
		return 0;
	}
	if (gpRaceData->m_worldID != tWorldXalax) {
		return 0;
	}
	if (gpRaceData->m_trackID != 5) {
		return 0;
	}
	if (gTheGameManager.m_gameState != tGSRace) {
		return 0;
	}
	cLegoRacer* progress = gTheGameManager.m_pRaceManager->m_winner;
	if (!progress) {
		return 0;
	}
	return progress->m_controlType == 1;
}

// FUNCTION: LEGORACERS2 0x4117f0
void cStoryManager::NotifySecondariesHaveFinished()
{
	switch (m_finishAction) {
	case tStoryFinishLoadedGame:
		m_finishAction = tStoryFinishNone;
		gpRaceData->m_raceType = tRaceTypeFoyer;
		gTheGameManager.m_gameState = tGSLoadWorld;
		gTheGameManager.m_waiting = 0;
		break;
	case tStoryFinishNewWorld: {
		for (int i = 0; i < m_numPlayers; i++) {
			if (gpRaceData->m_worldID == tWorldSandyBay) {
				SetPlayerName(gpGameData->m_playerName[i], i);
				SetCharacter(&gpRaceData->m_racerData[i].m_character, gpRaceData->m_racerData[i].m_male, i);
			}
			SetCarCreationData(&gpRaceData->m_racerData[i].m_bricks, i, gpRaceData->m_worldID);
		}
		m_finishAction = tStoryFinishNone;
		gpRaceData->m_raceType = tRaceTypeFoyer;
		gTheGameManager.m_gameState = tGSLoadWorld;
		gTheGameManager.m_waiting = 0;
		break;
	}
	case tStoryFinishVisitedWorld:
		m_finishAction = tStoryFinishNone;
		gpRaceData->m_raceType = tRaceTypeFoyer;
		gTheGameManager.m_gameState = tGSLoadWorld;
		gTheGameManager.m_waiting = 0;
		break;
	case tStoryFinishJumpPointSave:
		if (m_storyScript > 6 && gpRaceData->m_worldID == tWorldSandyBay) {
			m_finishAction = tStoryFinishJumpPointHint;
			gTheGameManager.m_pSecondaryManager->StartMenu(tMenuJumpPoint);
			gTheGameManager.m_pNPCTextManager->StartNPCText(tNPCTypeSparky, 0x14f, -1.0f, 0);
			return;
		}
		gTheGameManager.m_pNPCTextManager->RemoveNPCText(tNPCTypeSparky);
		gTheGameManager.m_pFoyerManager->FreezePlayers(0);
		m_finishAction = tStoryFinishNone;
		break;
	case tStoryFinishJumpPointHint:
		gTheGameManager.m_pNPCTextManager->StartNPCText(tNPCTypeSparky, 0x150, 8.0f, 0);
		gTheGameManager.m_pFoyerManager->FreezePlayers(0);
		m_finishAction = tStoryFinishNone;
		break;
	}
}

// FUNCTION: LEGORACERS2 0x4119b0
int cStoryManager::PlayStoryContinuationScript(eStoryScript p_stage)
{
	if (!gpRaceData->m_adventureMode) {
		return 0;
	}
	int result = 0;
	switch (p_stage) {
	case tStoryScriptIntro2:
	case tStoryScriptIntro3:
		if (p_stage != m_storyScript) {
			break;
		}
		m_storyScript = p_stage + 1;
		result = 1;
		gTheGameManager.m_pFoyerManager->NotifyScriptHasStarted(p_stage);
		break;
	case tStoryScriptWorkmanChallenge:
	case tStoryScriptPostmanChallenge:
	case tStoryScriptFiremanChallenge:
	case tStoryScriptPolicemanChallenge:
		if (p_stage > m_storyScript) {
			break;
		}
		result = 1;
		gTheGameManager.m_pFoyerManager->NotifyScriptHasStarted(p_stage);
		break;
	}
	return result;
}

// FUNCTION: LEGORACERS2 0x411a30
int cStoryManager::GetJumpPointScript(int p_world)
{
	if (!gpRaceData->m_adventureMode) {
		return -1;
	}
	if (gTheGameManager.m_pFoyerManager->m_exploreMode) {
		return -1;
	}
	int result = -1;
	if (HasBossBeenDefeated(p_world)) {
		if (p_world != tWorldXalax) {
			if (!m_xalaxBossBeaten) {
				result = 0xd;
			}
		} else if (m_unlocks.GetNumGoldenBricks() < 0x23) {
			result = 0xd;
		}
	} else if (!m_raceBits.HasWorldBeenVisited(p_world)) {
		if (p_world == tWorldSandyBay) {
			result = tStoryScriptIntro;
			m_storyScript = tStoryScriptIntro2;
		} else {
			result = 0xc;
		}
	}
	m_raceBits.SetWorldVisited(p_world);
	return result;
}

// FUNCTION: LEGORACERS2 0x411b10
void cStoryManager::InformRaceResult(cLegoRacer* p_obj)
{
	if (p_obj->m_controlType == 1) {
		if (gpRaceData->m_trackID == 5) {
			if (gpRaceData->m_worldID == tWorldXalax) {
				m_xalaxBossBeaten = 1;
			} else {
				if (!m_medals.HasCarUpgradeForWorld(gpRaceData->m_worldID)) {
					m_medals.AwardCarUpgradeForWorld(gpRaceData->m_worldID);
					int best = 999999;
					int bestIdx = -1;
					for (int j = 1; j < 5; j++) {
						if (!HasBossBeenDefeated(j) && WorldAccess[j][1] < best) {
							best = WorldAccess[j][1];
							bestIdx = j;
						}
					}
					if (bestIdx != -1) {
						m_targetJumpPoint = bestIdx + 8;
					}
				}
				int v;
				if (gpRaceData->m_worldID == tWorldDino) {
					v = 0xf;
				} else if (gpRaceData->m_worldID == tWorldXalax) {
					v = 0x25;
				} else {
					goto done;
				}
				m_wonCars.UnlockCar(v);
				gpGameData->m_carLockData.Merge(m_wonCars);
			}
		} else {
			if (!m_unlocks.HasGoldenBrickRace(gpRaceData->m_worldID, gpRaceData->m_trackID)) {
				m_unlocks.AwardGoldenBrickRace(gpRaceData->m_worldID, gpRaceData->m_trackID);
			}
		}
	done:
		if (gpRaceData->m_worldID == tWorldSandyBay) {
			int stage = m_storyScript;
			if (stage >= tStoryScriptWorkmanChallenge && stage <= tStoryScriptPolicemanChallenge && gpRaceData->m_trackID == stage - 2) {
				m_storyScript = stage + 1;
				if (gpRaceData->m_trackID == 4) {
					m_targetJumpPoint = 10;
				}
			}
		}
	}
}

// FUNCTION: LEGORACERS2 0x411c80
int cStoryManager::HasBossBeenDefeated(int p_world)
{
	if (p_world == tWorldSandyBay) {
		return p_world;
	}
	if (p_world == tWorldXalax) {
		return m_xalaxBossBeaten;
	}
	return m_medals.HasCarUpgradeForWorld(p_world);
}

// FUNCTION: LEGORACERS2 0x411cb0
int cStoryManager::GetStartOfFoyerScript(int p_world)
{
	cGoldenBrickAwards* unlocks = &m_unlocks;
	if (unlocks->GetNumGoldenBricksRace() < WorldAccess[p_world][0]) {
		return 9;
	}
	if (unlocks->GetNumGoldenBricks() < WorldAccess[p_world][1]) {
		return 10;
	}
	if (m_medals.GetNumCarUpgrades() < WorldAccess[p_world][2]) {
		return 11;
	}
	return m_raceBits.HasWorldBeenVisited(p_world) ? 7 : 8;
}

// FUNCTION: LEGORACERS2 0x411d40
void cStoryManager::GetFoyerTarget(eStoryScript& p_stage, int& p_b)
{
	if (gpRaceData->m_worldID == tWorldSandyBay) {
		int stage = m_storyScript;
		if (stage >= tStoryScriptIntro2 && stage <= tStoryScriptPolicemanChallenge) {
			p_stage = (eStoryScript) stage;
		} else {
			p_stage = tStoryScriptNone;
		}
		p_b = m_targetJumpPoint;
	} else {
		p_stage = tStoryScriptNone;
		p_b = -1;
	}
}

// FUNCTION: LEGORACERS2 0x411db0
void cStoryManager::TeleportToWorld(int p_world)
{
	gpRaceData->m_worldID = p_world;
	m_worldID = p_world;
	if (p_world != 0) {
		const char* movie = g_progressMovies[p_world];
		gTheGameManager.m_gameState = tGSDestroyWorld;
		gTheGameManager.m_waiting = 0;
		gTheGameManager.m_pSecondaryManager->SetVideoToPlay(movie);
		if (m_raceBits.HasWorldBeenVisited(p_world)) {
			m_finishAction = tStoryFinishVisitedWorld;
		} else {
			m_finishAction = tStoryFinishNewWorld;
		}
	} else {
		m_finishAction = tStoryFinishNone;
		gpRaceData->m_raceType = tRaceTypeFoyer;
		gTheGameManager.m_gameState = tGSDestroyWorld;
		gTheGameManager.m_waiting = 0;
		gTheGameManager.m_nextWorld = 0;
	}
}

// FUNCTION: LEGORACERS2 0x411e50
void cStoryManager::AtJumpPointNotTeleporting()
{
	gTheGameManager.m_pFoyerManager->FreezePlayers(1);
	m_finishAction = tStoryFinishJumpPointSave;
	gTheGameManager.m_pSecondaryManager->StartMenu(tMenuSparkySaveGame);
	gTheGameManager.m_pNPCTextManager->StartNPCText(tNPCTypeSparky, 0x35, -1.0f, 0);
}

// FUNCTION: LEGORACERS2 0x411e90
void cStoryManager::SetTargetJumpPoint(int p_trigger)
{
	if (p_trigger >= 9 && p_trigger <= 12) {
		m_targetJumpPoint = p_trigger;
	}
}

// Cheat / unlock command: 0 everything, 1 the basics, 2 race bits, 3 medals, 4 set B, 5-8 stage 1-4.
// FUNCTION: LEGORACERS2 0x411eb0
int cStoryManager::ActivateCheat(int p_i)
{
	int i;
	int bRace = 0;
	int bSetA = 0;
	int bFlags = 0;
	int bSetB = 0;
	int bMedals = 0;
	int bOne = 0;
	int bTwo = 0;
	int stage = -1;
	int bBasics = 0;
	int result = 1;

	switch (p_i) {
	case tLegoCheatAwardEverything:
		bSetA = 1;
		bRace = 1;
		bFlags = 1;
		bSetB = 1;
		bMedals = 1;
		bOne = 1;
		bTwo = 1;
		bBasics = 1;
		break;
	case tLegoCheatUnlockAllTracks:
		bSetA = 1;
		bMedals = 1;
		bTwo = 1;
		bBasics = 1;
		break;
	case tLegoCheatUnlockBonusGames:
		bRace = 1;
		break;
	case tLegoCheatAwardCarUpgrades:
		bMedals = 1;
		break;
	case tLegoCheatFindAllHiddenGoldenBricks:
		bSetB = 1;
		break;
	case tLegoCheatUnlockArctic:
	case tLegoCheatUnlockDino:
	case tLegoCheatUnlockMars:
	case tLegoCheatUnlockXalax:
		stage = p_i - 4;
		if (stage == tWorldXalax) {
			bMedals = 1;
		}
		bTwo = 1;
		break;
	default:
		result = 0;
		break;
	}

	if (bBasics) {
		for (i = 0; i < 5; i++) {
			if (m_raceBits.IsControllerActive(i) == 0) {
				m_raceBits.UnlockWorld(i);
			}
		}
	}
	if (bRace) {
		m_raceBits.UnlockAllBonuses();
		gpGameData->m_trackLockData.Merge(m_raceBits);
	}
	if (bFlags) {
		m_wonCars.UnlockAll();
	}
	if (bSetA) {
		m_unlocks.AwardAllRace();
	}
	if (bSetB) {
		m_unlocks.AwardAllHidden();
		for (i = 0; i < 3; i++) {
			if (m_tracked[i] && m_tracked[i]->m_state) {
				m_tracked[i]->GoldenBrickCollected();
			}
		}
	}
	if (bMedals) {
		m_medals.AwardAll();
		if (gTheGameManager.m_pHUDManager) {
			gTheGameManager.m_pHUDManager->NotifyBonusHasBeenAwarded();
		}
	}
	if (bOne) {
		m_xalaxBossBeaten = 1;
	}
	if (bTwo) {
		for (i = 1; i < 5; i++) {
			m_unlocks.AwardGoldenBrickRace(0, i);
		}
		m_storyScript = 7;
	}
	if (stage != -1) {
		for (int a = 1; a < 4; a++) {
			for (int b = 1; b < 5; b++) {
				if (m_unlocks.GetNumGoldenBricks() < WorldAccess[stage][1]) {
					m_unlocks.AwardGoldenBrickRace(a, b);
				}
			}
		}
	}
	return result;
}

// Empty on PC (PS2 name; the Game Manager calls it, 0x407250 / 0x407f40); shared with the other empty functions.
// FUNCTION: LEGORACERS2 0x479030 FOLDED
void cStoryManager::Initialise()
{
}

// Empty on PC (PS2 name; the Game Manager calls it, 0x407250 / 0x407f40); shared with the other empty functions.
// FUNCTION: LEGORACERS2 0x479030 FOLDED
void cStoryManager::ShutDown()
{
}

// Empty on PC (PS2 name; the Game Manager calls it, 0x407250 / 0x407f40); shared with the other empty functions.
// FUNCTION: LEGORACERS2 0x479030 FOLDED
cStoryManager::~cStoryManager()
{
}

// PS2 cCarUpgradeAwards::Reset; the same body as cCarLockData::LockAll, so the link shares it.
// FUNCTION: LEGORACERS2 0x40b340 FOLDED
void cCarUpgradeAwards::Reset()
{
	m_bits = 0;
}
