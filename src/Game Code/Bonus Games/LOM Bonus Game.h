#ifndef BONUSMARS_H
#define BONUSMARS_H

#include "Game Code/Bonus Games/Bonus Games Common.h"

// Bonus game with the "bonus_mars.md2" model. The name is a guess from the model name. Vtable
// 0x5346ac (36 slots); size is that of cBonusGameManager.
// VTABLE: LEGORACERS2 0x5346ac
class cMarsBonusGame : public cBonusGameManager {
public:
	cMarsBonusGame();          // 0x498420
	virtual ~cMarsBonusGame(); // 0x498460 (body), 0x498440 (deleting)
	virtual void Begin(int p_flag);
	virtual void Restart();
	virtual void LoadTextures(); // 0x4983b0, shared with cCarCrazeBonusGame (power crystals graphics)
	virtual void ProcessPickup(void* p_pickup); // 0x4984f0 (ICF survivor; PS2 has one copy per bonus game)
};

#endif // BONUSMARS_H
