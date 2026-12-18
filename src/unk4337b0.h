#ifndef UNK4337B0_H
#define UNK4337B0_H

#include "menulist.h" // AbsBits

struct cOverlay;
class cPauseMode;

// Unit 0x4337b0 - 0x4341a0: a five-bar animated overlay display (bars that drift to random
// targets, drawn with 18 overlay sprites). Its purpose and name are unknown; it is probably a
// loading / level-meter display. Called from code that is not decompiled yet.

// The SecondaryFX manager (gTheGameManager.m_pSecondaryEffectsManager, gameview.h view; its m_unk0x58 is secondaryfxmanager.h's
// cEffectScreenFades), the sprite table gTheGameManager.m_pOverlayTextureManager (hudgraphics.h cOverlayTextureManager) and the game state
// gpRaceData (gamemanager.h sRaceData) are Game Manager members (gamemanager.h).

// The Game Manager's m_unk0xd4 (gTheGameManager.m_pLoadingScreensManager), a loading progress display.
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
	// 0x502a10 (store a value; the link folds it with cVizBatch::SetBuffer, vizshapes.cpp).
	void SetLoadingProgress(float p_a); // PS2 name

	int m_Active;            // 0x00
	int m_WorldLoading;           // 0x04 -1 or an id
	float m_LoadProgress;         // 0x08
	float m_ScrollTimer;            // 0x0c
	float m_TimeOfLastRender;        // 0x10
	float m_BrickTargetSize[5];       // 0x14
	float m_BrickCurrSize[5];        // 0x28
	float m_BrickVel[5];         // 0x3c
	cOverlay* m_pOverlays[18]; // 0x50
};

#endif // UNK4337B0_H
