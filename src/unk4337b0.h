#ifndef UNK4337B0_H
#define UNK4337B0_H

#include "overlay.h"
#include "random.h"
#include "gmglobals.h"
#include "gameview.h"
#include "mousecursor.h"
#include "secondaryfxmanager.h"
#include "terrain.h"
#include "menulist.h" // FUN_inline_AbsBits
#include "pausemode.h" // cPauseMode::GetCurrentTimeInSeconds
#include "vizshapes.h" // cVizBatch::FUN_00502a10

// Unit 0x4337b0 - 0x4341a0: a five-bar animated overlay display (bars that drift to random
// targets, drawn with 18 overlay sprites). Its purpose and name are unknown; it is probably a
// loading / level-meter display. Called from code that is not decompiled yet.

// The SecondaryFX manager (g_unk0x5544a0, gameview.h view; its m_unk0x58 is secondaryfxmanager.h's
// cUnk0x478bc0), the sprite table g_unk0x554488 (hudgraphics.h cOverlayTextureManager) and the game state
// gpRaceData (terrain.h sGameState) are Game Manager members (gmglobals.h).

// The Game Manager's m_unk0xd4 (g_unk0x5544cc), a loading progress display.
// SIZE 0x98
class cLoadingScreensManager {
public:
	cLoadingScreensManager();          // 0x4338c0
	~cLoadingScreensManager();         // empty (FOLDED 0x479030)
	void Initialise(); // PS2 name (no PC body; return type not attested)
	void ShutDown(); // PS2 name (no PC body; return type not attested)
	void Begin(int p_a); // start
	void End();     // stop
	void Update(int p_paused); // update
	void UpdateBricks(float p_dt);   // move the bars
	void InitialiseOverlays();     // create the sprites
	// 0x434150: current time in seconds (does not use this; pausemode.h cPauseMode, annotated there)
	float GetCurrentTimeInSeconds() { return ((cPauseMode*) this)->GetCurrentTimeInSeconds(); }
	void SetOverlayPositions();     // position the sprites
	void SetBrickPositionAndSize(int p_bar, float p_level);
	// 0x502a10 (store a value; folded with cVizBatch::FUN_00502a10, vizshapes.h, which is annotated). // PS2? cLoadingScreensManager::SetLoadingProgress
	void FUN_00502a10(float p_a); // PS2? cLoadingScreensManager::SetLoadingProgress

	int m_active;            // 0x00
	int m_worldLoading;           // 0x04 -1 or an id
	float m_loadProgress;         // 0x08
	float m_time;            // 0x0c
	float m_TimeOfLastRender;        // 0x10
	float m_target[5];       // 0x14
	float m_level[5];        // 0x28
	float m_rate[5];         // 0x3c
	cOverlay* m_sprites[18]; // 0x50
};

// The "set value" is folded with cVizBatch::FUN_00502a10 (annotated there): every caller goes
// through this inline so that none binds to an empty generated stub of cLoadingScreensManager::FUN_00502a10.
typedef void (cLoadingScreensManager::*tUnk0x4338c0SetFloat)(float);
inline void cLoadingScreensManager::FUN_00502a10(float p_a)
{
	void (cVizBatch::*set)(void*) = &cVizBatch::FUN_00502a10;
	(this->*(*(tUnk0x4338c0SetFloat*) &set))(p_a);
}


#endif // UNK4337B0_H
