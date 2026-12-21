#ifndef BONUSARCTIC_H
#define BONUSARCTIC_H

#include "Game Code/Bonus Games/Bonus Games Common.h"

// Bonus game with the "bonus_arctic.md2" model and the balloon HUD graphics.
// VTABLE: LEGORACERS2 0x5343dc
class cArcticBonusGame : public cBonusGameManager {
public:
	cArcticBonusGame();          // 0x495680
	virtual ~cArcticBonusGame(); // 0x4956c0 (body), 0x4956a0 (deleting)
	virtual void Begin(int p_flag);
	virtual void Restart();
	virtual void LoadTextures();
	virtual void ProcessPickup(void* p_pickup);
	virtual float BonusGameGravity();
	virtual int StateActive(float p_time);

	float m_BaseGravity;   // 0x15c gravity before the balloon scaling. UNSURE-NAME
	float m_FullLoadTime;  // 0x160 time spent carrying the maximum load. UNSURE-NAME
	int m_FullLoadState;   // 0x164 0 = warning pending, 1 = warned, 2 = load dropped. UNSURE-NAME
	void Reset(); // PS2 (no PC body; return type assumed)
};

#endif // BONUSARCTIC_H
