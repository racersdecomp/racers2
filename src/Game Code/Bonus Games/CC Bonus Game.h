#ifndef BONUSXALAX_H
#define BONUSXALAX_H

#include "Game Code/Bonus Games/Bonus Games Common.h"

// Bonus game with the "bonus_xalax.md2" model and the "power crystals" HUD graphics. The name is a
// guess from the model name. Vtable 0x534610 (36 slots); size is that of cBonusGameManager.
// VTABLE: LEGORACERS2 0x534610
class cCarCrazeBonusGame : public cBonusGameManager {
public:
	cCarCrazeBonusGame();          // 0x4982c0
	virtual ~cCarCrazeBonusGame(); // 0x498300 (body), 0x4982e0 (deleting)
	virtual void Begin(int p_flag);
	virtual void Restart();
	virtual void LoadTextures();
	virtual void ProcessPickup(void* p_pickup); // 0x4984f0 (ICF-folded with the Mars / Adventurers copies)
public: // PS2-DECL block: PS2 method names; return types unknown (void placeholder), all UNSURE-SIG
};

#endif // BONUSXALAX_H
