#ifndef BONUSARCTIC_H
#define BONUSARCTIC_H

#include "bonusgame.h"

// Bonus game with the "bonus_arctic.md2" model and the balloon HUD graphics. The name is a guess
// from the model name. Vtable 0x5343dc (36 slots).
// VTABLE: LEGORACERS2 0x5343dc
class cArcticBonusGame : public cBonusGameManager {
public:
	void Render() {}
	cArcticBonusGame();          // 0x495680
	virtual ~cArcticBonusGame(); // 0x4956c0 (body), 0x4956a0 (deleting)
	virtual void Begin(int p_flag);
	virtual void Restart();
	virtual void LoadTextures();
	virtual void ProcessPickup(cBonusPickup* p_pickup);
	virtual float BonusGameGravity();
	virtual int StateActive(float p_time);

	float m_unk0x15c; // 0x15c
	float m_unk0x160; // 0x160
	int m_unk0x164;   // 0x164
	void Reset(); // PS2 (no PC body; return type assumed)
};

#endif // BONUSARCTIC_H
