#include "speedconv.h"
#include "gamestatics.h"
#include "bonusdino.h"
#include "bonuspickup.h"

#include "maths.h"
#include "model.h"
#include "soundmanager.h"

// Unit 0x4953e0-0x4955e0. 0x4953e0/0x4953f0 are the maths.h initialiser; 0x495400/0x495410
// (NoName), 0x495420/0x495430 and 0x495450/0x495460 are further dynamic initialisers.

// FUNCTION: LEGORACERS2 0x495480
cAdventurersBonusGame::cAdventurersBonusGame()
{
	m_pickupModel = "game data\\common\\models\\pickups\\bonus_dino.md2";
}

// The deleting destructor 0x4954c0 is compiler-generated.
// SYNTHETIC: LEGORACERS2 0x4954c0
// cAdventurersBonusGame::`scalar deleting destructor'

// FUNCTION: LEGORACERS2 0x4954e0
cAdventurersBonusGame::~cAdventurersBonusGame()
{
}

// FUNCTION: LEGORACERS2 0x4954f0
void cAdventurersBonusGame::Begin(int p_flag)
{
	cBonusGameManager::Begin(p_flag);

	if (p_flag) {
		m_startTime = 270.0f;
		m_targetScore = 8;
	}
	else {
		m_startTime = 330.0f;
		m_targetScore = 6;
	}

	m_maxCarriedItems = 5;
	m_gameTimer = m_startTime;
	m_bShowTarget = 1;
}

// FUNCTION: LEGORACERS2 0x495540
void cAdventurersBonusGame::Restart()
{
	cBonusGameManager::Restart();

	if (m_difficulty) {
		m_startTime = 270.0f;
		m_targetScore = 8;
	}
	else {
		m_startTime = 330.0f;
		m_targetScore = 6;
	}

	m_maxCarriedItems = 5;
	m_gameTimer = m_startTime;
	m_bShowTarget = 1;
}

// FUNCTION: LEGORACERS2 0x495590
void cAdventurersBonusGame::LoadTextures()
{
	cBonusGameManager::LoadTextures();

	m_pickupIconOn = gpRenderer->LoadTexture("Game Data\\HUD\\Bonus Games\\PC\\barrel.tga", tMapTypeBase, -1, 1, 1);
	m_pickupIconOff = gpRenderer->LoadTexture("Game Data\\HUD\\Bonus Games\\PC\\barrel0.tga", tMapTypeBase, -1, 1, 1);
}

// PS2 has one copy per bonus game (identical bodies in each game's file); the PC link folded them (ICF) into 0x4984f0.
// FUNCTION: LEGORACERS2 0x4984f0 FOLDED
void cAdventurersBonusGame::ProcessPickup(void* p_pickup)
{
	if (m_numCarriedItems < m_maxCarriedItems && ((cBonusPickup*) p_pickup)->m_pickupState == 1) {
		if (!((cBonusPickup*) p_pickup)->IgnoreRacerCollision()) {
			m_numCarriedItems++;
			((cBonusPickup*) p_pickup)->SetState(tBonusPickupStateCarried, 0, 0);
			m_pScoreSound->StartSound();
		}
	}
}
