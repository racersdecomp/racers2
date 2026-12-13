#include "speedconv.h"
#include "startlights.h"
#include "gamestatics.h"
#include "maths.h"

#include "gamemanager.h"
#include "carbuilder.h"

#include "gameview.h"
#include "timer.h"
#include "app.h"
#include "gameflow.h"
#include "soundmanager.h"

// The unit starts with maths.h's DOUBLE_PI initialiser (0x40a870 jmp -> 0x40a880, not annotated),
// followed by compiler-generated initialisers of derived constants and of a static String24
// ("noname", 0x40a900), not reproduced.

// FUNCTION: LEGORACERS2 0x40a970
void cGameManager::InitialiseGameData()
{
	m_gameData.m_version.m_unk0x00 = cApplication::GetApp()->GetVersionNumber();
	m_gameData.m_magicNumber = 0xf00cf00c;

	sPlayerName name;
	m_gameData.m_version.SetPlayerName(*name.FUN_0040af10("1UP"), 0);
	m_gameData.m_version.SetPlayerName(*name.FUN_0040af10("2UP"), 1);

	for (int i = 0; i < 25; i++) {
		m_gameData.m_numberOfLapsPerTrack[i] = DefaultNumberOfLapsPerTrack[i];
	}

	m_gameData.m_numberOfRacers = 1;
	m_gameData.m_viewportSetup = tViewportHorizontal;
	m_gameData.m_musicVolume = 0.8f;
	m_gameData.m_sFXVolume = 0.8f;
	m_gameData.m_soundQuality = 1;
	m_gameData.m_catchUp = 1;
	m_gameData.m_rumbleOn = 0;
	m_gameData.m_unk0x1dc = 0;
	m_gameData.m_language = tLanguageEnglish;
	if (cApplication::GetApp()->IsNTSCBuild()) {
		m_gameData.m_language = tLanguageAmerican;
	}

	m_gameData.m_rumbleOn = 1;
	m_gameData.m_unk0x1dc = 1;
	int mode;
	if (FUN_0040a540(0, &mode)) {
		m_gameData.m_language = (eLanguageType) mode;
	}

	m_gameData.m_imageQuality = 8;
	m_gameData.m_graphicsCompression = 3;

	int speed = gpTimer()->GetCPURating();
	if (cRenderer::Instance()->UsingHardwareTransformation() == 1) {
		speed += 10;
	}

	if (speed < 10) {
		speed = 10;
	}
	else if (speed > 0x2e) {
		speed = 0x2e;
	}

	m_gameData.m_vRAMSchemeGame = tVRAMHighQuality;
	m_gameData.m_vRAMSchemeSecondaries = tVRAMHighQuality;
	m_gameData.m_detailLevel = ((speed - 10) / 4) + 1;

	for (int j = 0; j < 2; j++) {
		m_gameData.m_lastSelectedCharacter[j] = 0;
		m_gameData.m_lastSelectedCar[j] = 0;
	}

	m_gameData.m_lastSelectedWorld = 0;
	for (int flag = 0; flag < sGameData::c_flagCount0x80d0; flag++) {
		m_gameData.m_lastSelectedTrack[flag] = 1;
	}

	for (int player = 0; player < 2; player++) {
		SetDefaultControllerMappings(&m_gameData.m_controllerMappings[player], tKeyboard, player);
	}

	m_gameData.m_trackLockData.UnlockWorld(0);
	m_gameData.m_trackLockData.UnlockAllTracksForUnlockedWorlds(1, 0);

	for (int slot = 0; slot < 0x28; slot++) {
		m_gameData.m_garageCars[slot].m_count = 0;
	}

	for (int n = 0; n < 2; n++) {
		m_gameData.m_storedCharacters[n].m_legsID = -1;
		m_gameData.m_storedCharacters[n].m_torsoID = -1;
		m_gameData.m_storedCharacters[n].m_faceID = -1;
		m_gameData.m_storedCharacters[n].m_headID = -1;
	}

	PlayMusic(tMusicMenu, -1);
	m_pSecondaryManager->SetSoundSettings();
	m_pSecondaryManager->SetSoundQuality();
	cSoundInterface::GetSoundSystem(1)->MasterSetReverb(0, 0);
}

// FUNCTION: LEGORACERS2 0x40abc0
void cGameManager::InitialiseRaceData()
{
	m_raceData.m_gameType = tGameTypeOnePlayer;
	m_raceData.m_trackID = 1;
	m_raceData.m_numberOfLaps = 1;
	m_raceData.m_numberOfRacers = 1;
	m_raceData.m_raceType = tRaceTypeArcade;
	m_raceData.m_worldID = tWorldSandyBay;
	m_raceData.m_currentDifficulty = 1.0f;
	m_raceData.m_catchUp = 0;
	for (int i = 0; i < 8; i++) {
		m_raceData.m_pRacer[i] = 0;
	}

	m_raceData.m_pBaseTerrain = 0;
	m_raceData.m_viewportSetup = tViewportSingle;
	m_raceData.m_numLeagueRaces = 0;
	m_raceData.m_currLeagueRace = 0;
}

// FUNCTION: LEGORACERS2 0x40ac30
void cGameManager::InitialiseInitRaceData()
{
	for (int i = 0; i < 8; i++) {
		sInitRacerData* slot = &gpRaceData->m_racerData[i];
		slot->m_racerID = i;
		slot->m_networkID = -1;
		slot->m_racerType = 1;
		slot->m_controlType = 2;
		slot->m_camera = -1;
		slot->m_startGridPos = i + 1;
		slot->m_ghostMode = 0;
		slot->m_forceFeedback = 0;
		if (i == 0) {
			slot->m_ghostMode = 9;
		}

		cBrickManager::LoadInCarCreationData(sFileName(DefaultCarNames[i]), &slot->m_bricks);
		slot->m_seatPos = MakeVector(0.0f, 0.1f, -0.4f);
		slot->m_pWheelData = &WheelData;
		// Character: a cleared local copied in (the original's `lea eax,[esi+0x324]; mov ecx,eax` struct-copy
		// destination; PS2 store order). op50.
		sCharacterInfo character;
		slot->m_character = character;
		slot->m_male = 1;
		slot->m_wheelUpgrade = 0.0f;
		slot->m_shieldUpgrade = 0.0f;
		slot->m_engineUpgrade = 0.0f;
	}

	gpRaceData->m_racerData[0].m_controlType = 1;
	gpRaceData->m_racerData[0].m_camera = 0;
}

// FUNCTION: LEGORACERS2 0x40ad30
void sControlSetup::SetPlayerName(const sPlayerName& p_name, int p_index)
{
	m_names[p_index] = p_name;
	if (g_unk0x679b74 != 0) {
		((cUnk0x679b74Names*) g_unk0x679b74)->SetPlayerName(&p_name, p_index);
	}
}

// FUNCTION: LEGORACERS2 0x40ad60
void sControllerConfig::MapController(cControlSink* p_sink)
{
	sInputEvent event;
	p_sink->m_unk0x14 = 0;
	event.FUN_inline_Init(m_mode, m_joystickDeviceIndex);
	int i = 0;

	if (m_mode == tJoystick) {
		event.m_destControlType = tDestControlAxis;
		event.m_unk0x04 = 0;
		event.m_sourceControlType = m_analog ? tSourceControlAnalogAxis : tSourceControlDigitalAxis;
		event.m_unk0x14 = 0;
		p_sink->AddNewMapping(&event);
	}
	else {
		int* pair = &m_keyboardAxisMappings[0][1];
		do {
			event.m_destControlType = (i & 1) ? tDestControlAxisPositive : tDestControlAxisNegative;
			event.m_unk0x04 = ((unsigned int) i >> 1) & 1;
			switch (pair[-1]) {
			case 1:
				event.m_sourceControlType = (eSourceControlType) ((m_analog ? 3 : 0) + 2);
				break;
			case 2:
				event.m_sourceControlType = (eSourceControlType) ((m_analog ? 3 : 0) + 1);
				break;
			default:
				event.m_sourceControlType = tSourceControlDigitalButton;
				break;
			}

			event.m_unk0x14 = *pair;
			p_sink->AddNewMapping(&event);
			i++;
			pair += 2;
		} while (i < 2);
		i = 0;
	}

	int* pair = &m_keyboardButtonMappings[0][0];
	if (m_mode != tKeyboard) {
		pair = &m_joystickButtonMappings[0][0];
	}

	event.m_destControlType = tDestControlDigitalButton;
	do {
		event.m_unk0x04 = i;
		event.m_unk0x14 = pair[1];
		switch (*pair) {
		case 1:
			event.m_sourceControlType = (eSourceControlType) ((m_analog ? 3 : 0) + 2);
			break;
		case 2:
			event.m_sourceControlType = (eSourceControlType) ((m_analog ? 3 : 0) + 1);
			break;
		default:
			event.m_sourceControlType = tSourceControlDigitalButton;
			break;
		}

		p_sink->AddNewMapping(&event);
		i++;
		pair += 2;
	} while (i < 9);

	unsigned char value;
	if (m_mode == tKeyboard) {
		value = 1;
	}
	else if (m_mode == tJoystick) {
		value = 8;
	}

	event.m_unk0x04 = 9;
	event.m_unk0x14 = value;
	event.m_destControlType = tDestControlDigitalButton;
	event.m_sourceControlType = tSourceControlDigitalButton;
	p_sink->AddNewMapping(&event);
}

inline void FillDwords(unsigned int* p_dst, unsigned int p_value)
{
	for (int i = 0; i < 4; i++)
		p_dst[i] = p_value;
}

// FUNCTION: LEGORACERS2 0x40aef0
sPlayerName* sPlayerName::FUN_0040aef0()
{
	FillDwords((unsigned int*) this, 0x2d002d);
	m_chars[8] = 0;
	return this;
}

// FUNCTION: LEGORACERS2 0x40af10
sPlayerName* sPlayerName::FUN_0040af10(const char* p_name)
{
	wchar_t* dst = m_chars;
	do {
		*dst = *p_name;
		dst++;
	} while (*p_name++ != 0);
	return this;
}

// FUNCTION: LEGORACERS2 0x40af30
sPlayerName* sPlayerName::FUN_0040af30(const wchar_t* p_name)
{
	int diff = (char*) this - (char*) p_name;
	do {
		*(wchar_t*) ((char*) p_name + diff) = *p_name;
	} while (*p_name++ != 0);
	return this;
}

// FUNCTION: LEGORACERS2 0x40af60
void cBestTimes::SetBestLapTime(int p_world, int p_race, const sTableEntry& p_entry)
{
	((sTableEntry*) this)[p_race + p_world * 5 - 1] = p_entry;
}

// FUNCTION: LEGORACERS2 0x40af90
void cBestTimes::SetBestRaceTime(int p_world, int p_index, const sTableEntry* p_entry)
{
	((sTableEntry*) this)[p_index + 0x32 + p_world * 2] = *p_entry;
}

// FUNCTION: LEGORACERS2 0x40afc0
sTableEntry* cBestTimes::GetBestLapTime(int p_world, int p_race)
{
	return &((sTableEntry*) this)[p_race + p_world * 5 - 1];
}

// FUNCTION: LEGORACERS2 0x40afe0
sTableEntry* cBestTimes::GetBestBonusTime(int p_world, int p_index)
{
	return &((sTableEntry*) this)[p_index + 0x32 + p_world * 2];
}

// FUNCTION: LEGORACERS2 0x40b000
void cTrackLockData::LockAll()
{
	m_trackLockData = 0;
	m_bonusLockData = 0;
	for (int i = 0; i < 5; i++) {
		m_ids[i] = -1;
	}
	m_visitedWorlds = 0;
}

// FUNCTION: LEGORACERS2 0x40b020
void sSlotOrder::FUN_0040b020()
{
	m_unk0x00 = -1;
	m_unk0x04 = -1;
	for (int i = 0; i < 5; i++) {
		m_order[i] = i;
	}
}

// FUNCTION: LEGORACERS2 0x40b040
void cTrackLockData::UnlockAllBonuses()
{
	for (int i = 0; i < 5; i++) {
		for (int j = 0; j < 2; j++) {
			if (IsBonusUnlocked(i, j) == 0) {
				UnlockBonus(i, j, 0);
			}
		}
	}
}

// FUNCTION: LEGORACERS2 0x40b070
int cTrackLockData::GetWorldUnlockOrder(int p_id) const
{
	int i;
	for (i = 0; i < 5; i++) {
		if (m_ids[i] == p_id) {
			break;
		}
	}

	if (i >= 5) {
		i = -1;
	}

	return i;
}

// FUNCTION: LEGORACERS2 0x40b0a0
void cTrackLockData::UnlockWorld(int p_id)
{
	m_trackLockData |= 1 << p_id;
	int i = 0;
	for (; i < 5; i++) {
		if (m_ids[i] == -1) {
			break;
		}
	}
	m_ids[i] = p_id;
}

// FUNCTION: LEGORACERS2 0x40b0d0
void cTrackLockData::UnlockTrack(int p_world, int p_track)
{
	m_trackLockData |= 1 << (p_world * 5 + 4 + p_track);
}

// FUNCTION: LEGORACERS2 0x40b0f0
int cTrackLockData::IsTrackUnlocked(int p_world, int p_track) const
{
	return (m_trackLockData & (1 << (p_world * 5 + 4 + p_track))) != 0;
}

// FUNCTION: LEGORACERS2 0x40b120
void cTrackLockData::SetWorldVisited(unsigned int p_bit)
{
	m_visitedWorlds |= 1 << p_bit;
}

// FUNCTION: LEGORACERS2 0x40b140
int cTrackLockData::HasWorldBeenVisited(int p_bit) const
{
	return (m_visitedWorlds & (1 << p_bit)) != 0;
}

// FUNCTION: LEGORACERS2 0x40b160
void cTrackLockData::UnlockBonus(int p_world, int p_bonus, int p_c)
{
	m_bonusLockData |= 1 << (p_world * 3 + p_bonus);
	if (p_bonus == 0 && p_c == 1) {
		m_bonusLockData |= 1 << (p_world * 3 + 2);
	}
}

// FUNCTION: LEGORACERS2 0x40b1b0
int cTrackLockData::IsBonusUnlocked(int p_world, int p_bonus) const
{
	return (m_bonusLockData & (1 << (p_bonus + p_world * 3))) != 0;
}

// FUNCTION: LEGORACERS2 0x40b1e0
int cTrackLockData::GetBonusUnlockOrder(int p_world) const
{
	return ((int) m_bonusLockData >> (p_world * 3 + 2)) & 1;
}

// FUNCTION: LEGORACERS2 0x40b200
void cTrackLockData::SetBonusCompleted(int p_world, int p_index)
{
	m_bonusLockData |= 1 << (p_index + 0xf + p_world * 2);
}

// FUNCTION: LEGORACERS2 0x40b220
int cTrackLockData::IsBonusCompleted(int p_world, int p_index) const
{
	return (m_bonusLockData & (1 << (p_index + 0xf + p_world * 2))) != 0;
}

// FUNCTION: LEGORACERS2 0x40b250
void cTrackLockData::Merge(const cTrackLockData& p_other)
{
	m_trackLockData |= p_other.m_trackLockData;
	m_bonusLockData |= p_other.m_bonusLockData;

	int count = 0;
	for (; count < 5; count++) {
		if (m_ids[count] == -1) {
			break;
		}
	}

	int* dst = &m_ids[count];
	int i = 0;
	const int* src = &p_other.m_ids[0];
	for (; i < 5; i++, src++) {
		int id = *src;
		if (id == -1) {
			return;
		}

		int j = 0;
		for (; j < 5; j++) {
			if (m_ids[j] == id) {
				break;
			}
		}

		if (j >= 5) {
			*dst = id;
			dst++;
		}
	}
}

// FUNCTION: LEGORACERS2 0x40b2c0
void cTrackLockData::UnlockAllTracksForUnlockedWorlds(int p_a, int p_b)
{
	for (int i = 0; i < 5; i++) {
		if (IsControllerActive(i) != 0) {
			for (int j = 1; j <= 5; j++) {
				if (j != 5 || (p_a != 0 && i != 0)) {
					if (IsTrackUnlocked(i, j) == 0) {
						UnlockTrack(i, j);
					}
				}
			}

			if (p_b != 0) {
				for (int bonus = 0; bonus < 2; bonus++) {
					if (IsBonusUnlocked(i, bonus) == 0) {
						UnlockBonus(i, bonus, 0);
					}
				}
			}
		}
	}
}

// FUNCTION: LEGORACERS2 0x40b340 FOLDED
void cCarLockData::LockAll()
{
	m_flags = 0;
}

// FUNCTION: LEGORACERS2 0x40b350
void cCarLockData::UnlockAll()
{
	m_flags = 0xffffffff;
}

// FUNCTION: LEGORACERS2 0x40b360
void cCarLockData::UnlockCar(int p_id)
{
	int bit;
	if (p_id != 0xf) {
		if (p_id != 0x25) {
			return;
		}
		bit = 0;
	}
	else {
		bit = 1;
	}

	m_flags |= 1 << bit;
}

// FUNCTION: LEGORACERS2 0x40b390
int cCarLockData::IsCarUnlocked(int p_id) const
{
	int bit = -1;
	switch (p_id) {
	case 0x25:
		bit = 0;
		break;
	case 0xf:
		bit = 1;
		break;
	}
	if (bit >= 0)
		return (m_flags & (1 << bit)) != 0;
	return 1;
}

// FUNCTION: LEGORACERS2 0x40b3d0
void cCarLockData::Merge(const cCarLockData& p_other)
{
	m_flags |= *((const unsigned int*) &p_other);
}
