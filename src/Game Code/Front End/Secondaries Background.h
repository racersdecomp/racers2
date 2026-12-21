#ifndef BACKDROP_H
#define BACKDROP_H

#include "Game Code/Front End/Mouse Control.h"

// cSecondaryBackGroundManager::m_mode (SetMode). UNSURE-NAME
enum eBackGroundMode { tBackGroundModeOff = 0, tBackGroundModeManual = 1, tBackGroundModeFollowState = 2 };

// Front-end background picture made of four tiles (a 2 x 2 grid of sprites, drawn from a run of
// four entries of the 0x554488 texture table) that cross-fades to the next picture when the
// menu state changes. The object is 0x3c bytes and is held at +0x80 of the front-end state. The
// name is a guess from the behaviour.
// SIZE 0x3c
class cSecondaryBackGroundManager {
public:
	cSecondaryBackGroundManager();
	void Initialise();                   // reset
	void ShutDown();                   // release the texture table
	void Update(float p_dt);         // update
	void Begin();                   // create the sprites
	void End();                   // free the sprites
	void SetMode(int p_mode);         // 0 off, 1 manual, 2 follow the state
	void ClearBackGround();                   // hide the sprites
	int GetNextMenuBackGround();                    // picture for the current state, -1 none

	cOverlay* m_pOverlays[8]; // 0x00 tiles of the new picture at 0-3, of the old one at 4-7
	int m_CurrBackGroundIndex;                // 0x20 picture shown, -1 = none
	int m_NextBackGroundIndex;                 // 0x24
	int m_OldBackGroundIndex;               // 0x28 picture fading out
	int m_Mode;                   // 0x2c
	int m_FadeMode;                 // 0x30
	float m_Timer;                // 0x34 time left of the fade
	int m_TexturesLoaded;                // 0x38 sprites exist
	void DisplayBackground(int); // PS2, dead-stripped; STAND-IN body (op304)
};

// Duration of the cross-fade, in seconds (defined in Secondaries Background.cpp).
extern const float g_backdropFadeTime;

#endif // BACKDROP_H
