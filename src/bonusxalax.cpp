#include "speedconv.h"
#include "bonusxalax.h"
#include "bonuspickup.h"

#include "maths.h"
#include "soundmanager.h"

// Unit 0x4982a0-0x498400. 0x4982a0/0x4982b0 are the maths.h initialiser. Slot 0x68 (0x4984f0) is
// ICF-folded with the other bonus games' copies (the survivor is bonusmars.cpp's).

// FUNCTION: LEGORACERS2 0x4982c0
cCarCrazeBonusGame::cCarCrazeBonusGame()
{
	m_pickupModel = "game data\\common\\models\\pickups\\bonus_xalax.md2";
}

// The deleting destructor 0x4982e0 is compiler-generated.
// SYNTHETIC: LEGORACERS2 0x4982e0
// cCarCrazeBonusGame::`scalar deleting destructor'

// FUNCTION: LEGORACERS2 0x498300
cCarCrazeBonusGame::~cCarCrazeBonusGame()
{
}

// FUNCTION: LEGORACERS2 0x498310
void cCarCrazeBonusGame::Begin(int p_flag)
{
	cBonusGameManager::Begin(p_flag);

	if (p_flag) {
		m_startTime = 180.0f;
		m_targetScore = 10;
	}
	else {
		m_startTime = 240.0f;
		m_targetScore = 8;
	}

	m_maxCarriedItems = 5;
	m_gameTimer = m_startTime;
	m_bShowTarget = 1;
}

// FUNCTION: LEGORACERS2 0x498360
void cCarCrazeBonusGame::Restart()
{
	cBonusGameManager::Restart();

	if (m_difficulty) {
		m_startTime = 180.0f;
		m_targetScore = 10;
	}
	else {
		m_startTime = 240.0f;
		m_targetScore = 8;
	}

	m_maxCarriedItems = 5;
	m_gameTimer = m_startTime;
	m_bShowTarget = 1;
}

// FUNCTION: LEGORACERS2 0x4983b0 FOLDED
void cCarCrazeBonusGame::LoadTextures()
{
	cBonusGameManager::LoadTextures();

	m_pickupIconOn = gpRenderer->LoadTexture("Game Data\\HUD\\Bonus Games\\PC\\power crystals full.tga", tMapTypeBase, -1, 1, 1);
	m_pickupIconOff = gpRenderer->LoadTexture("Game Data\\HUD\\Bonus Games\\PC\\power crystals grey.tga", tMapTypeBase, -1, 1, 1);
}

// PS2 has one copy per bonus game (identical bodies in each game's file); the PC link folded them (ICF) into 0x4984f0.
// FUNCTION: LEGORACERS2 0x4984f0 FOLDED
void cCarCrazeBonusGame::ProcessPickup(void* p_pickup)
{
	if (m_numCarriedItems < m_maxCarriedItems && ((cBonusPickup*) p_pickup)->m_pickupState == 1) {
		if (!((cBonusPickup*) p_pickup)->IgnoreRacerCollision()) {
			m_numCarriedItems++;
			((cBonusPickup*) p_pickup)->SetState(tBonusPickupStateCarried, 0, 0);
			m_pScoreSound->StartSound();
		}
	}
}
