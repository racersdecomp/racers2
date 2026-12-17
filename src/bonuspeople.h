#ifndef BONUSPEOPLE_H
#define BONUSPEOPLE_H

#include "bonusgame.h"

// cSandyBonusGame::m_unk0x200, named after the PS2 State* methods. UNSURE-NAME
enum eTaxiState {
	tTaxiStateDrivingSolo = 0,
	tTaxiStateDrivingWithPassenger = 1,
	tTaxiStatePickingUp = 2,
	tTaxiStateDroppingOff = 3
};

// Bonus game in which people ("pickup%i" objects) are collected at the pickup points and carried
// to their drop-off targets ("target%i", "dropoff%i"), with the "people full/grey" HUD graphics.
// The name is a guess. Vtable 0x534780 (36 slots), objects are at least 0x208 bytes.
// VTABLE: LEGORACERS2 0x534780
class cSandyBonusGame : public cBonusGameManager {
public:
	cSandyBonusGame();          // 0x4985e0
	virtual ~cSandyBonusGame(); // 0x498630 (body), 0x498610 (deleting)
	void Render();                  // 0x499450 (cObject slot 0x30)
	virtual void Begin(int p_flag);  // 0x498640
	virtual void Restart();            // 0x4986b0
	virtual void LoadTextures();            // 0x498720
	// FUNCTION: LEGORACERS2 0x403930 FOLDED
	virtual void ProcessPickup(void* p_pickup) {} // 0x403930
	virtual void DropAllPickups();            // 0x499410
	virtual int StateActive(float p_time); // 0x498770
	virtual void UpdateMapHUDItems();            // 0x498e70
	virtual void LoadPickups();            // 0x498db0

	void StateDrivingSolo(float p_time);
	void StateDrivingWithPassenger(float p_time);
	void StatePickingUp(float p_time);
	void StateDroppingOff(float p_time);
	void PutThePassengerInTheTaxi();
	void MakeThePassengerSitDown();
	void MakeThePassengerStandUpAgain();
	void PutThePassengerByTheStopSign();
	void RemoveMinifigAndUpdateScore();
	void PingThePassengerOutOfTheTaxi();

	cBonusPerson* m_unk0x15c[16];   // 0x15c: drop-off targets
	char m_unk0x19c[0x1a0 - 0x19c]; // 0x19c
	int m_unk0x1a0;                 // 0x1a0
	float m_unk0x1a4;               // 0x1a4
	float m_unk0x1a8;               // 0x1a8
	cBonusSound* m_unk0x1ac;        // 0x1ac
	cBonusSound* m_unk0x1b0;        // 0x1b0
	int m_unk0x1b4;                 // 0x1b4
	int m_unk0x1b8[16];             // 0x1b8: per-person state
	int m_unk0x1f8;                 // 0x1f8: current person, -1 for none
	float m_unk0x1fc;               // 0x1fc
	int m_unk0x200;                 // 0x200: phase, 0..3
	int m_unk0x204;                 // 0x204: nearest person
};

#endif // BONUSPEOPLE_H
