#ifndef BONUSDINO_H
#define BONUSDINO_H

#include "Game Code/Bonus Games/Bonus Games Common.h"

// Bonus game with the "bonus_dino.md2" model and the barrel HUD graphics. The name is a guess from
// the model name. Vtable 0x534334 (36 slots); size is that of cBonusGameManager.
// VTABLE: LEGORACERS2 0x534334
class cAdventurersBonusGame : public cBonusGameManager {
public:
	cAdventurersBonusGame();          // 0x495480
	virtual ~cAdventurersBonusGame(); // 0x4954c0 (deleting), 0x4954e0
	virtual void Begin(int p_flag);
	virtual void Restart();
	virtual void LoadTextures();
	virtual void ProcessPickup(void* p_pickup); // 0x4984f0 (ICF-folded with the Mars / CarCraze copies)
public: // PS2-DECL block: PS2 method names; return types unknown (void placeholder), all UNSURE-SIG
};

#endif // BONUSDINO_H
