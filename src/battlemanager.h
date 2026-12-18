#ifndef BATTLEMANAGER_H
#define BATTLEMANAGER_H

#include "objectlist.h"

class cLegoRacer;

// One player's entry in the battle manager: the score that decides the ranking, whether the
// player is out, and the ranking position.
// SIZE 0x0c
struct sBattleSlot {
	float m_score; // 0x00 the car's life (0x2bc / 0x2b0 of the car), or the order in which it went out
	int m_out;     // 0x04 1: the player has been knocked out
	int m_rank;    // 0x08 1 = best, -1 = not ranked yet
};

// PS2 sInitBattleManager (cBattleManager::cBattleManager(sInitBattleManager*)): the description is an sInitCObject head built as a temporary and copied in
// (op66, plan S2: these ctor heads were the invented ManagerDesc helper).
struct sInitBattleManager : public sInitCObject {
	sInitBattleManager(const sInitCObject& p_head) : sInitCObject(p_head) {}
};

// cBattleManager::m_state. UNSURE-NAME: invented, named from what UpdateObject does in each state.
enum eBattleState {
	tBattleStateStart = 0,       // start the round
	tBattleStateIntro = 1,       // 5 s
	tBattleStateWaitToPlay = 2,  // 1 s
	tBattleStatePlaying = 3,     // until all but one are out
	tBattleStateResult = 4,      // show the result (5 s)
	tBattleStateNetWaitEnd = 5,  // wait for the network session
	tBattleStateWaitButton = 6,
	tBattleStateFinished = 7,
	tBattleStateEnded = 8        // EndBattle done
};

// The "Battle Manager" (gTheGameManager.m_pBattleManager, member 0x80 of the Game Manager): runs a battle mode round
// (last car standing). It has no factory; the Game Manager creates it. The state machine:
// 0 start the round, 1 intro (5 s), 2 wait 1 s, 3 play (until all but one are out), 4 show the
// result (5 s), 5 wait for the network session, 6 wait for a button, 7 and 8 finished.
// SIZE 0xc4
// VTABLE: LEGORACERS2 0x52f444
class cBattleManager : public cObject {
public:
	cBattleManager(sInitBattleManager* p_desc);        // 0x406040
	virtual ~cBattleManager();                        // 0x4060a0
	void InitialiseObject() { cObject::InitialiseObject(); }  // slot 4, 0x43a3c0 (shared jmp thunk)
	virtual int UpdateObject(float p_dt);               // VTable0x18: slot 6, 0x4060b0: the state machine
	// FUNCTION: LEGORACERS2 0x406070
	virtual int GetObjectSize() { return sizeof(*this); }

	void UpdateBattleInfo();                  // score and rank the players
	cLegoRacer* GetOpponent(cLegoRacer* p_car); // the other player (the last one that is not p_car)
	int CheckHumanRacersForButtonPress(int p_mask); // true when a button of the mask is held (does not use this)
	void EndBattle(int p_flag);        // shut the round down
	void RestartBattle();                  // shut down and go back to state 0
	void QuitBattle();                  // shut down (network) and tell the front end to go on
	int GetFightPosition(cLegoRacer* p_car);     // the ranking of p_car, 0 if it is not a player

	int m_state;             // 0x58
	float m_time;            // 0x5c seconds in the current state
	sBattleSlot m_slots[8];  // 0x60
	float m_nextScore;       // 0xc0 score of the next player to go out
	int GetLoser(cLegoRacer*); // PS2 (no PC body; return type assumed)
};

#endif // BATTLEMANAGER_H
