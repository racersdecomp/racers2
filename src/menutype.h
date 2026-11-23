#ifndef MENUTYPE_H
#define MENUTYPE_H

// The front-end menu ids (PS2 Menus.h enums; enumerators as the PS2 symbols give them). The PC values
// agree: CreateMenu's pause range 0x23 - 0x28 is FirstPauseMenu - LastPauseMenu, menu 7 shows the slots
// "1" / "2" (ChooseMCSlot), PushMenu's item -1 takes the parent's (SameAsParent).
enum eMenuControllers {
	tMenuControlSameAsParent = -1,
	tMenuControlSecondaries = 0,
	tMenuControlAnimationScripting = 1
};

enum eMenuType {
	tMenuTypeInvalid = -1,
	tMenuFirstMenu = 0,
	FirstSecondariesMenu = 1,
	tMenuMainMenu = 1,
	tMenuOnePlayer = 2,
	tMenuMultiPlayer = 3,
	tMenuBuilder = 4,
	tMenuGameOptions = 5,
	tMenuLoadSave = 6,
	tMenuChooseMCSlot = 7,
	tMenuSound = 8,
	tMenuControls = 9,
	tMenuGraphics = 10,
	tMenuLanguage = 11,
	tMenuCatchUp = 12,
	tMenuSFXAdjust = 13,
	tMenuMusicAdjust = 14,
	tMenuSoundQuality = 15,
	tMenuConfigure = 16,
	tMenuChooseButtons = 17,
	tMenuVibration = 18,
	tMenuSplitScreen = 19,
	tMenuNetwork = 20,
	tMenuHost = 21,
	tMenuChooseSession = 22,
	tMenuLobby = 23,
	tMenuChooseP1OrP2 = 24,
	tMenuAdventure = 25,
	tMenuLeague = 26,
	tMenuChooseWorld = 27,
	tMenuChooseTrack = 28,
	tMenuChooseNumberOfLaps = 29,
	tMenuChooseBonusGame = 30,
	tMenuEnterName = 31,
	tMenuChooseRacer = 32,
	tMenuChooseCar = 33,
	tMenuConfirm = 34,
	LastSecondariesMenu = 34,
	FirstPauseMenu = 35,
	tMenuRacePause = 35,
	tMenuFoyerPause = 36,
	tMenuPauseRestartYesNo = 37,
	tMenuPauseMusicAdjust = 38,
	tMenuPauseSFXAdjust = 39,
	tMenuPauseQuitYesNo = 40,
	LastPauseMenu = 40,
	tMenuPostRace = 41,
	tMenuLoadSaveYesNo = 42,
	tMenuBootLoadGame = 43,
	tMenuBootCheckSpace = 44,
	tMenuSparkyFoyer = 45,
	tMenuSparkySaveGame = 46,
	tMenuJumpPoint = 47,
	tMenuBonusAward = 48,
	MaxMenus = 49
};

#endif // MENUTYPE_H
