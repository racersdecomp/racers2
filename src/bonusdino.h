#ifndef BONUSDINO_H
#define BONUSDINO_H

#include "bonusgame.h"

// Bonus game with the "bonus_dino.md2" model and the barrel HUD graphics. The name is a guess from
// the model name. Vtable 0x534334 (36 slots); size is that of cBonusGameManager.
// VTABLE: LEGORACERS2 0x534334
class cAdventurersBonusGame : public cBonusCollectGame {
public:
	void FUN_004aa790() {}
	cAdventurersBonusGame();          // 0x495480
	virtual ~cAdventurersBonusGame(); // 0x4954c0 (deleting), 0x4954e0
	virtual void VTable0x54(int p_flag);
	virtual void VTable0x58();
	virtual void VTable0x60();
	// Slot 0x68: 0x4984f0 (cBonusCollectGame, bonusgame.h).
};

#endif // BONUSDINO_H
