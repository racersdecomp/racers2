#ifndef BACKDROP_H
#define BACKDROP_H

#include "mousecursor.h"

// Front-end background picture made of four tiles (a 2 x 2 grid of sprites, drawn from a run of
// four entries of the 0x554488 texture table) that cross-fades to the next picture when the
// menu state changes. The object is 0x3c bytes and is held at +0x80 of the front-end state. The
// name is a guess from the behaviour.
// SIZE 0x3c
class cSecondaryBackGroundManager {
public:
	cSecondaryBackGroundManager();
	void FUN_004267e0();                   // reset
	void FUN_00426800();                   // release the texture table
	void FUN_00426820(float p_dt);         // update
	void FUN_00426a30();                   // create the sprites
	void FUN_00426b60();                   // free the sprites
	void FUN_00426bb0(int p_mode);         // 0 off, 1 manual, 2 follow the state
	void FUN_00426bd0();                   // hide the sprites
	int FUN_00426c00();                    // picture for the current state, -1 none

	cOverlay* m_sprites[8]; // 0x00 tiles of the new picture at 0-3, of the old one at 4-7
	int m_current;                // 0x20 picture shown, -1 = none
	int m_target;                 // 0x24
	int m_previous;               // 0x28 picture fading out
	int m_mode;                   // 0x2c
	int m_fading;                 // 0x30
	float m_timer;                // 0x34 time left of the fade
	int m_created;                // 0x38 sprites exist
};

#endif // BACKDROP_H
