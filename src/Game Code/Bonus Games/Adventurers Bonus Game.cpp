#include "Engine/Core/Speed Conversion.h"
#include "Game Code/Game Objects/Game Statics.h"
#include "Game Code/Bonus Games/Adventurers Bonus Game.h"
#include "Game Code/Bonus Games/Bonus Game Pickups.h"

#include "Engine/Core/maths.h"
#include "Engine/Render/Models.h"
#include "Engine/Sound/PC Sound Engine.h"

// Unit 0x4953e0-0x4955e0. 0x4953e0/0x4953f0 are the maths.h initialiser; 0x495400/0x495410
// (NoName), 0x495420/0x495430 and 0x495450/0x495460 are further dynamic initialisers.

// FUNCTION: LEGORACERS2 0x495480
cAdventurersBonusGame::cAdventurersBonusGame()
{
	m_PickupModel = "game data\\common\\models\\pickups\\bonus_dino.md2";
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
		m_StartTime = 270.0f;
		m_TargetScore = 8;
	}
	else {
		m_StartTime = 330.0f;
		m_TargetScore = 6;
	}

	m_maxCarriedItems = 5;
	m_GameTimer = m_StartTime;
	m_bShowTarget = 1;
}

// FUNCTION: LEGORACERS2 0x495540
void cAdventurersBonusGame::Restart()
{
	cBonusGameManager::Restart();

	if (m_Difficulty) {
		m_StartTime = 270.0f;
		m_TargetScore = 8;
	}
	else {
		m_StartTime = 330.0f;
		m_TargetScore = 6;
	}

	m_maxCarriedItems = 5;
	m_GameTimer = m_StartTime;
	m_bShowTarget = 1;
}

// FUNCTION: LEGORACERS2 0x495590
void cAdventurersBonusGame::LoadTextures()
{
	cBonusGameManager::LoadTextures();

	m_PickupIconOn = gpRenderer->LoadTexture("Game Data\\HUD\\Bonus Games\\PC\\barrel.tga", tMapTypeBase, -1, 1, 1);
	m_PickupIconOff = gpRenderer->LoadTexture("Game Data\\HUD\\Bonus Games\\PC\\barrel0.tga", tMapTypeBase, -1, 1, 1);
}

// PS2 has one copy per bonus game (identical bodies in each game's file); the PC link folded them (ICF) into 0x4984f0.
// FUNCTION: LEGORACERS2 0x4984f0 FOLDED
void cAdventurersBonusGame::ProcessPickup(void* p_pickup)
{
	if (m_numCarriedItems < m_maxCarriedItems && ((cBonusPickup*) p_pickup)->m_PickupState == 1) {
		if (!((cBonusPickup*) p_pickup)->IgnoreRacerCollision()) {
			m_numCarriedItems++;
			((cBonusPickup*) p_pickup)->SetState(tBonusPickupStateCarried, 0, 0);
			m_pScoreSound->StartSound();
		}
	}
}
