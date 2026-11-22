#ifndef BONUSMARS_H
#define BONUSMARS_H

#include "bonusgame.h"

// Bonus game with the "bonus_mars.md2" model. The name is a guess from the model name. Vtable
// 0x5346ac (36 slots); size is that of cBonusGameManager.
// VTABLE: LEGORACERS2 0x5346ac
class cMarsBonusGame : public cBonusCollectGame {
public:
	void FUN_004aa790() {}
	cMarsBonusGame();          // 0x498420
	virtual ~cMarsBonusGame(); // 0x498460 (body), 0x498440 (deleting)
	virtual void VTable0x54(int p_flag);
	virtual void VTable0x58();
	virtual void VTable0x60(); // 0x4983b0, shared with cCarCrazeBonusGame (power crystals graphics)
};

#endif // BONUSMARS_H
