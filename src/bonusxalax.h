#ifndef BONUSXALAX_H
#define BONUSXALAX_H

#include "bonusgame.h"

// Bonus game with the "bonus_xalax.md2" model and the "power crystals" HUD graphics. The name is a
// guess from the model name. Vtable 0x534610 (36 slots); size is that of cBonusGameManager.
// VTABLE: LEGORACERS2 0x534610
class cCarCrazeBonusGame : public cBonusCollectGame {
public:
	void FUN_004aa790() {}
	cCarCrazeBonusGame();          // 0x4982c0
	virtual ~cCarCrazeBonusGame(); // 0x498300 (body), 0x4982e0 (deleting)
	virtual void VTable0x54(int p_flag);
	virtual void VTable0x58();
	virtual void VTable0x60();
};

#endif // BONUSXALAX_H
