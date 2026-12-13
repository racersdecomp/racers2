#ifndef GMGLOBALS_H
#define GMGLOBALS_H

// The "Game Manager" object lives at 0x5543f8 (cGameManager, gamemanager.h; size 0x9be0). The
// original has NO separate variables at 0x554470 - 0x5544d4: those addresses are the manager's
// sub-object pointers (members 0x78 - 0xdc), which its init function (0x407250) fills in, and
// other units read them as plain globals. Each g_unk0x5544xx below is therefore a name for one of
// those members (same code: mov reg, [0x5543f8 + off]). The two initialised pointers at 0x53e3bc /
// 0x53e3c0 point into the manager too (+0x130 settings, +0x80ec game state; terrain.h).
// This header only needs forward declarations, so any header can include it.
//
// Types: the name the existing users gave the object (one class per object; where a real class
// lands, its name replaces the placeholder here).

// PS2 eGameStateType: what the Game Manager is doing (its member at +0x58).
enum eGameStateType {
	tGSSecondaries = 0,
	tGSLoadWorld = 1,
	tGSDestroyWorld = 2,
	tGSFoyer = 3,
	tGSRace = 4,
	tGSBattle = 5,
	tGSBonus = 6
};

class cGameManager;
extern cGameManager g_unk0x5543f8;

#define LR2_GM_MEMBER(type, offset) (*(type*) ((char*) &g_unk0x5543f8 + (offset)))

class cLocalisationStringsManager;     // 0x74 the localisation object
class cSecondaryManager;         // 0x78 the front-end / game flow manager (ctor 0x426f20; gameflow.h)
typedef cSecondaryManager cHudResources;
struct cRaceManager;     // 0x7c "Race Manager" (ctor 0x40b9c0)
class cBattleManager;    // 0x80 "Battle Manager" (ctor 0x406040; battlemanager.h)
typedef cBattleManager cUnk0x554478;
class cFoyerManager;      // 0x84 "Foyer Manager" (ctor 0x43a2f0; foyer.h)
class cStoryManager;         // 0x8c game progress / save data (ctor 0x410fc0; gameprogress.h)
class cHUDManager;       // 0x88 "HUD Manager" (ctor 0x432e40; hud.h)
class cOverlayTextureManager; // 0x90 PS2 pOverlayTextureManager (ctor 0x434240; hudgraphics.h)
class cNPCTextManager;      // 0x98 "NPC Text Manager" (ctor 0x45f9e0; voiceplayer.h)
class cTextBoxManager;   // 0x94 "Text Box Manager" (ctor 0x438e50; textbox.h)
typedef cTextBoxManager cUnk0x55448c;
class cBodypartManager;      // 0x9c "Bodypart Manager"
class cEffectsManager;   // 0xa4 "Effects Manager" (ctor 0x470c80)
class cSecondaryEffectsManager; // 0xa8 "SecondaryFX Manager" (ctor 0x478f30; secondaryfxmanager.h)
class cWeaponsManager;    // 0xac "Weapons Manager" (ctor 0x48fdd0; pickupmanager.h)
class cMenuManager;         // 0xb0 "Menu Manager" (ctor 0x41c310; frontend.h)
class cNetworkControl;    // 0xb8 "Network App Layer" (ctor 0x4935b0; gamenet.h, PS2 pNetControl)
class cBonusGameManager;        // 0xbc the current bonus game
class cSpecialCharManager; // 0xb4 (specialglyphs.h)
class cDemoManager;      // 0xc8 the attract mode (attractmode.h)
class cReverbAreaManager;    // 0xc4 "ReverbManager" (ctor 0x43d720)
class cLegoFontManager;  // 0xcc PS2 pFontManager (ctor 0x42ce60; fontset.h)
class cLoadingScreensManager;      // 0xd4 loading progress display (ctor 0x4338c0; unk4337b0.h)
class cLegoUniqueBlocks; // 0xa0 PS2 pUniqueBlocksManager (uniquebricks.h)
class cAIWorld;          // 0xc0 (aicommon.h view)
class cCollisionSFXManager;     // 0xd0 (legocar.h)
struct sObjectDesc;
class cScreenPrint;    // 0x9bdc "ScreenPrinter" (ctor 0x45f770; screenprinter.h)

// Plain fields read as globals: 0x554450 = +0x58 (the game state), 0x5544dc = +0xe4 (cameras then
// cars, read as an int array).
#define g_unk0x554450 LR2_GM_MEMBER(eGameStateType, 0x58)
#define g_unk0x554454 LR2_GM_MEMBER(int, 0x5c)
#define g_unk0x554460 LR2_GM_MEMBER(int, 0x68)
#define g_unk0x554458 LR2_GM_MEMBER(int, 0x60)
#define g_unk0x5544dc ((int*) ((char*) &g_unk0x5543f8 + 0xe4))
// 0x55dfd4 = +0x9bdc, the "ScreenPrinter" (ctor 0x45f770; read as a plain pointer).
#define g_unk0x55dfd4 LR2_GM_MEMBER(cScreenPrint*, 0x9bdc)

#define g_unk0x55446c LR2_GM_MEMBER(cLocalisationStringsManager*, 0x74)
#define g_unk0x554470 LR2_GM_MEMBER(cSecondaryManager*, 0x78)
#define g_unk0x554474 LR2_GM_MEMBER(cRaceManager*, 0x7c)
#define g_unk0x554478 LR2_GM_MEMBER(cUnk0x554478*, 0x80)
#define g_unk0x55447c LR2_GM_MEMBER(cFoyerManager*, 0x84)
#define g_unk0x554484 LR2_GM_MEMBER(cStoryManager*, 0x8c)
#define g_unk0x554488 LR2_GM_MEMBER(cOverlayTextureManager*, 0x90)
#define g_unk0x554480 LR2_GM_MEMBER(cHUDManager*, 0x88)
#define g_unk0x55448c LR2_GM_MEMBER(cUnk0x55448c*, 0x94)
#define g_unk0x554490 LR2_GM_MEMBER(cNPCTextManager*, 0x98)
#define g_unk0x554494 LR2_GM_MEMBER(cBodypartManager*, 0x9c)
#define g_unk0x55449c LR2_GM_MEMBER(cEffectsManager*, 0xa4)
#define g_unk0x5544a0 LR2_GM_MEMBER(cSecondaryEffectsManager*, 0xa8)
#define g_unk0x5544a4 LR2_GM_MEMBER(cWeaponsManager*, 0xac)
#define g_unk0x5544a8 LR2_GM_MEMBER(cMenuManager*, 0xb0)
#define g_unk0x5544b0 LR2_GM_MEMBER(cNetworkControl*, 0xb8)
#define g_unk0x5544b4 LR2_GM_MEMBER(cBonusGameManager*, 0xbc)
#define g_unk0x5544bc LR2_GM_MEMBER(cReverbAreaManager*, 0xc4)
#define g_unk0x5544c4 LR2_GM_MEMBER(cLegoFontManager*, 0xcc)
#define g_unk0x5544e8 ((int*) ((char*) &g_unk0x5543f8 + 0xf0))
#define g_unk0x5544ac LR2_GM_MEMBER(cSpecialCharManager*, 0xb4)
#define g_unk0x5544c0 LR2_GM_MEMBER(cDemoManager*, 0xc8)
#define g_unk0x5544cc LR2_GM_MEMBER(cLoadingScreensManager*, 0xd4)
#define g_unk0x554498 LR2_GM_MEMBER(cLegoUniqueBlocks*, 0xa0)
#define g_unk0x5544b8 LR2_GM_MEMBER(cAIWorld*, 0xc0)
#define g_unk0x5544c8 LR2_GM_MEMBER(cCollisionSFXManager*, 0xd0)
#define g_unk0x554508 ((sObjectDesc**) ((char*) &g_unk0x5543f8 + 0x110))

#endif // GMGLOBALS_H
