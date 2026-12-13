#include "speedconv.h"
#include "startlights.h"
#include "cheatinput.h"

#include "maths.h"
#include "gamemanager.h"
#include "gameview.h"
#include "inputstate.h"
#include "mousecursor.h"
#include "gameprogress.h"
#include "gameflow.h"
#include "terrain.h"

// 0x417550 (jmp thunk) / 0x417560: dynamic initialiser of this unit's DOUBLE_PI (0x56115c), from
// maths.h. Not annotated. 0x417570 / 0x4175a0 are the thunks of the initialisers 0x417580 and
// 0x4175b0 of the two globals below; not annotated either.

// The 16 sequences (a table in the original's data, preceded in .rdata by the sequences themselves,
// each ended by a record with a negative key; they are laid out in address order).
// GLOBAL: LEGORACERS2 0x52fb78
const sComboStep LegoCheatAwardEverything[] = { { 0, 3, 1 }, { 2, 3, 1 }, { 1, 3, 1 }, { 3, 3, 1 }, { 0, 1, 1 }, { 2, 1, 1 }, { 1, 1, 1 }, { 3, 1, 1 }, { -1, -1, 0 } };

// GLOBAL: LEGORACERS2 0x52fbe8
const sComboStep LegoCheatUnlockAllTracks[] = { { 1, 1, 1 }, { 2, 2, 1 }, { 1, 1, 1 }, { 0, 1, 1 }, { 3, 2, 1 }, { 0, 1, 1 }, { -1, -1, 0 } };

// GLOBAL: LEGORACERS2 0x52fc40
const sComboStep LegoCheatUnlockBonusGames[] = { { 2, 1, 1 }, { 1, 2, 1 }, { 2, 1, 1 }, { 3, 1, 1 }, { 0, 2, 1 }, { 3, 1, 1 }, { -1, -1, 0 } };

// GLOBAL: LEGORACERS2 0x52fc98
const sComboStep LegoCheatAwardCarUpgrades[] = { { 3, 1, 1 }, { 0, 1, 1 }, { 2, 3, 1 }, { 3, 1, 1 }, { 1, 1, 1 }, { 2, 3, 1 }, { -1, -1, 0 } };

// GLOBAL: LEGORACERS2 0x52fcf0
const sComboStep LegoCheatFindAllHiddenGoldenBricks[] = { { 0, 1, 1 }, { 1, 1, 1 }, { 0, 1, 1 }, { 1, 1, 1 }, { 0, 1, 1 }, { 1, 1, 1 }, { 0, 1, 1 }, { 1, 1, 1 }, { 2, 1, 1 }, { 0, 1, 1 }, { 3, 1, 1 }, { 1, 1, 1 }, { -1, -1, 0 } };

// GLOBAL: LEGORACERS2 0x52fd90
const sComboStep LegoCheatUnlockDino[] = { { 0, 2, 1 }, { 1, 2, 1 }, { 0, 2, 1 }, { 1, 2, 1 }, { 2, 1, 1 }, { 0, 1, 1 }, { 1, 1, 1 }, { -1, -1, 0 } };

// GLOBAL: LEGORACERS2 0x52fdf0
const sComboStep LegoCheatUnlockMars[] = { { 0, 2, 1 }, { 1, 2, 1 }, { 0, 2, 1 }, { 1, 2, 1 }, { 3, 1, 1 }, { 0, 1, 1 }, { 1, 1, 1 }, { -1, -1, 0 } };

// GLOBAL: LEGORACERS2 0x52fe50
const sComboStep LegoCheatUnlockArctic[] = { { 0, 2, 1 }, { 1, 2, 1 }, { 0, 2, 1 }, { 1, 2, 1 }, { 2, 1, 1 }, { 1, 1, 1 }, { 0, 1, 1 }, { -1, -1, 0 } };

// GLOBAL: LEGORACERS2 0x52feb0
const sComboStep LegoCheatUnlockXalax[] = { { 0, 2, 1 }, { 1, 2, 1 }, { 0, 2, 1 }, { 1, 2, 1 }, { 3, 1, 1 }, { 1, 1, 1 }, { 0, 1, 1 }, { -1, -1, 0 } };

// GLOBAL: LEGORACERS2 0x52ff10
const sComboStep LegoCheatBeMartian[] = { { 1, 1, 1 }, { 0, 1, 1 }, { 1, 1, 1 }, { 2, 1, 1 }, { 3, 1, 1 }, { 0, 1, 1 }, { 1, 1, 1 }, { 2, 2, 1 }, { -1, -1, 0 } };

// GLOBAL: LEGORACERS2 0x52ff80
const sComboStep LegoCheatTopDown[] = { { 0, 1, 1 }, { 2, 3, 1 }, { 1, 1, 1 }, { 2, 3, 1 }, { 0, 1, 1 }, { 2, 3, 1 }, { 1, 1, 1 }, { 2, 3, 1 }, { -1, -1, 0 } };

// GLOBAL: LEGORACERS2 0x52fff0
const sComboStep LegoCheatMirrorMode[] = { { 0, 4, 1 }, { 1, 4, 1 }, { 2, 4, 1 }, { 3, 4, 1 }, { -1, -1, 0 } };

// GLOBAL: LEGORACERS2 0x530030
const sComboStep LegoCheatWideAngleCam[] = { { 0, 3, 1 }, { 1, 3, 1 }, { 2, 3, 1 }, { 3, 3, 1 }, { 0, 3, 1 }, { 1, 3, 1 }, { -1, -1, 0 } };

// GLOBAL: LEGORACERS2 0x530088
const sComboStep LegoCheatSuperSpeed[] = { { 0, 1, 1 }, { 1, 1, 1 }, { 2, 1, 1 }, { 3, 1, 1 }, { 1, 1, 1 }, { 0, 1, 1 }, { 2, 1, 1 }, { 3, 1, 1 }, { 0, 1, 1 }, { 1, 1, 1 }, { 2, 1, 1 }, { 3, 1, 1 }, { 1, 1, 1 }, { 0, 1, 1 }, { 2, 1, 1 }, { 3, 1, 1 }, { 0, 1, 1 }, { 1, 1, 1 }, { 2, 1, 1 }, { 3, 1, 1 }, { -1, -1, 0 } };

// GLOBAL: LEGORACERS2 0x530188
const sComboStep LegoCheatEnableStreamReplay[] = { { 0, 10, 1 }, { -1, -1, 0 } };

// GLOBAL: LEGORACERS2 0x5301a0
const sComboStep LegoCheatEnableStreamStore[] = { { 1, 10, 1 }, { -1, -1, 0 } };

// GLOBAL: LEGORACERS2 0x53ec88
const sComboStep* cLegoCheatDetector::m_pLegoCheatInits[16] = {
	LegoCheatAwardEverything,
	LegoCheatUnlockAllTracks,
	LegoCheatUnlockBonusGames,
	LegoCheatAwardCarUpgrades,
	LegoCheatFindAllHiddenGoldenBricks,
	LegoCheatUnlockArctic,
	LegoCheatUnlockDino,
	LegoCheatUnlockMars,
	LegoCheatUnlockXalax,
	LegoCheatBeMartian,
	LegoCheatTopDown,
	LegoCheatMirrorMode,
	LegoCheatWideAngleCam,
	LegoCheatSuperSpeed,
	LegoCheatEnableStreamReplay,
	LegoCheatEnableStreamStore
};

// The command line switch tested by cLegoCheatDetector::ActivateCheat. It must directly follow the sequence
// table: Initialise uses its address as the table's end (defined here, after the table, so that our
// .data has the same adjacency; standalone build, notes/workers/sb1.md).
// GLOBAL: LEGORACERS2 0x53ecc8
char g_cheatSwitch[] = "fol";
int FUN_004b4a60(const char* p_switch); // is a command line switch present

// FUNCTION: LEGORACERS2 0x4175d0
void cLegoCheatDetector::Initialise()
{
	// Both bounds strength-reduce to &cLegoCheatDetector::m_pLegoCheatInits[16], i.e. the address of g_cheatSwitch.
	for (int i = 0; i < 16; i++) {
		if (i >= (int) (sizeof(cLegoCheatDetector::m_pLegoCheatInits) / sizeof(cLegoCheatDetector::m_pLegoCheatInits[0]))) {
			m_LegoCheats[i].m_begin = 0;
			m_LegoCheats[i].m_last = 0;
		}
		else {
			const sComboStep* step = cLegoCheatDetector::m_pLegoCheatInits[i];
			m_LegoCheats[i].m_begin = step;
			while (step->m_key >= 0) {
				step++;
			}
			m_LegoCheats[i].m_last = step;
		}
	}
	m_active = 0;
}

// FUNCTION: LEGORACERS2 0x417630
void cLegoCheatDetector::Clear()
{
	m_head = -1;
	m_tail = -1;
}

// FUNCTION: LEGORACERS2 0x417640
void cLegoCheatDetector::Update(cSecondaryControls* p_input)
{
	sEdgeControlData rec;
	rec.EdgeAxesBits = 0;
	rec.AxesBits = 0;
	rec.m_pressed = 0;
	rec.m_buttons = 0;
	if (p_input) {
		for (int i = 0; i <= 2; i++) {
			if (p_input->IsControllerActive(i)) {
				rec.MergeControlData(*p_input->GetEdgeControlData(i));
			}
		}
		if (rec.EdgeAxesBits != 0) {
			for (int i = 0; i < 4; i++) {
				if (rec.EdgeAxesBits & (1 << i)) {
					StoreButtonPress(i, 1);
					return;
				}
			}
		}
		else if (rec.m_pressed != 0) {
			for (int i = 0; i < 16; i++) {
				if (rec.m_pressed & (1 << i)) {
					StoreButtonPress(i, 0);
					return;
				}
			}
		}
	}
}

// FUNCTION: LEGORACERS2 0x417700
void cLegoCheatDetector::StoreButtonPress(int p_key, int p_stick)
{
	if (m_head == -1) {
		m_head = 0;
		m_tail = 0;
	}
	else {
		m_tail++;
		if (m_tail >= 20) {
			m_tail = 0;
		}
		if (m_tail == m_head) {
			m_head++;
		}
		if (m_head >= 20) {
			m_head = 0;
		}
	}
	sInputHistoryEntry* entry = &m_history[m_tail];
	entry->m_key = p_key;
	entry->m_unk0x04 = p_stick;
	entry->m_time = GetCurrentTimeInSeconds();
	CheckForCheatsActivated();
}

// FUNCTION: LEGORACERS2 0x417790
void cLegoCheatDetector::CheckForCheatsActivated()
{
	if (m_tail != -1) {
		float now = GetCurrentTimeInSeconds();
		const sComboStep** last = &m_LegoCheats[0].m_last;
		int i = 0;
		do {
			if (last[-1] != 0) {
				int index = m_tail;
				const sComboStep* step = *last - 1;
				int repeat = 0;
				int count = step->m_count;
				float previous = now;
				float time;
				while (1) {
					if (m_history[index].m_key == step->m_key && m_history[index].m_unk0x04 == step->m_unk0x08
						&& (time = m_history[index].m_time, now - time <= 10.0f)) {
						float limit;
						if (repeat) {
							limit = 0.3f;
						}
						else {
							limit = 2.0f;
						}
						if (previous - time > limit) {
							break;
						}
						previous = time;
						count--;
						if (count <= 0) {
							step--;
							if (step < last[-1]) {
								ActivateCheat((eLegoCheats) i);
								return;
							}
							count = step->m_count;
							repeat = 0;
						}
						else {
							repeat = 1;
						}
						if (index == m_head) {
							break;
						}
						index--;
						if (index < 0) {
							index = 19;
						}
					}
					else {
						break;
					}
				}
			}
			i++;
			last += 2;
		} while (i < 16);
	}
}

// FUNCTION: LEGORACERS2 0x4178a0
void cLegoCheatDetector::ActivateCheat(eLegoCheats p_cheat)
{
	if (gpRaceData->m_adventureMode != 0 && gTheGameManager.m_pStoryManager->ActivateCheat(p_cheat) != 0) {
		goto notify;
	}
	switch (p_cheat) {
	case tLegoCheatAwardEverything:
	case tLegoCheatUnlockAllTracks:
		((sSlotOrder*) &gpGameData->m_trackLockData)->FUN_0040b020();
		if (p_cheat == tLegoCheatAwardEverything) {
			gpGameData->m_carLockData.UnlockAll();
		}
		m_active |= 1 << p_cheat;
		break;
	case tLegoCheatUnlockBonusGames:
		gpGameData->m_trackLockData.UnlockAllBonuses();
		m_active |= 1 << tLegoCheatUnlockBonusGames;
		break;
	case tLegoCheatUnlockArctic:
	case tLegoCheatUnlockDino:
	case tLegoCheatUnlockMars:
	case tLegoCheatUnlockXalax: {
		cTrackLockData* manager = &gpGameData->m_trackLockData;
		int device = p_cheat - 4;
		if (manager->IsControllerActive(device)) {
			return;
		}
		manager->UnlockWorld(device);
		manager->UnlockAllTracksForUnlockedWorlds(1, 0);
		m_active |= 1 << p_cheat;
		break;
	}
	case tLegoCheatBeMartian:
	case tLegoCheatTopDown:
	case tLegoCheatMirrorMode:
	case tLegoCheatWideAngleCam:
	case tLegoCheatSuperSpeed: {
		if (p_cheat == tLegoCheatMirrorMode && FUN_004b4a60(g_cheatSwitch) == 0) {
			return;
		}
		unsigned int bit = 1 << p_cheat;
		unsigned int active = m_active;
		if (bit & active) {
			m_active = ~bit & active;
		}
		else {
			m_active = active | bit;
		}
		break;
	}
	default:
		return;
	}
notify:
	cUnk0x554470Vtbl* ui = (cUnk0x554470Vtbl*) gTheGameManager.m_pSecondaryManager->m_pSounds[4]; // 0x164: a sound voice of the game flow
	ui->StopSound();
	ui->StartSound();
}
