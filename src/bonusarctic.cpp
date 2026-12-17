#include "speedconv.h"
#include "gamestatics.h"
#include "bonusarctic.h"
#include "unk447190.h"

#include "bonuspickup.h"
#include "voiceplayer.h"
#include "maths.h"
#include "model.h"
#include "worldproperties.h"
#include "soundmanager.h"

// Unit 0x4955e0-0x495a10. 0x4955e0/0x4955f0 are the maths.h initialiser; 0x495600/0x495610
// (NoName), 0x495620/0x495630 and 0x495650/0x495660 are further dynamic initialisers.

// GLOBAL: LEGORACERS2 0x5343d4
static const float k_unk0x5343d4 = 500.0f;

// GLOBAL: LEGORACERS2 0x5343d8
static const float k_unk0x5343d8 = 0.5f;

// GLOBAL: LEGORACERS2 0x53446c
static const float k_unk0x53446c = 8.5f;

// Indexed by m_numCarriedItems.
// GLOBAL: LEGORACERS2 0x54927c
static const float GravityMultiplier[6] = {1.0f, 1.0f, 0.8f, 0.6f, 0.5f, -0.2f};

// FUNCTION: LEGORACERS2 0x495680
cArcticBonusGame::cArcticBonusGame()
{
	m_pickupModel = "game data\\common\\models\\pickups\\bonus_arctic.md2";
}

// The deleting destructor 0x4956a0 is compiler-generated.
// SYNTHETIC: LEGORACERS2 0x4956a0
// cArcticBonusGame::`scalar deleting destructor'

// FUNCTION: LEGORACERS2 0x4956c0
cArcticBonusGame::~cArcticBonusGame()
{
}

// FUNCTION: LEGORACERS2 0x4956d0
void cArcticBonusGame::Begin(int p_flag)
{
	cBonusGameManager::Begin(p_flag);

	if (p_flag) {
		m_startTime = 300.0f;
	}
	else {
		m_startTime = 360.0f;
	}

	m_targetScore = 8;
	m_gameTimer = m_startTime;
	m_maxCarriedItems = 5;
	m_bShowTarget = 1;
	m_baseGravity = cMobilePhysics::AccelDueToGravity;
}

// FUNCTION: LEGORACERS2 0x495730
void cArcticBonusGame::Restart()
{
	cBonusGameManager::Restart();

	if (m_difficulty) {
		m_startTime = 300.0f;
	}
	else {
		m_startTime = 360.0f;
	}

	m_targetScore = 8;
	m_gameTimer = m_startTime;
	m_maxCarriedItems = 5;
	m_bShowTarget = 1;
	m_baseGravity = cMobilePhysics::AccelDueToGravity;
}

// FUNCTION: LEGORACERS2 0x495780
void cArcticBonusGame::LoadTextures()
{
	cBonusGameManager::LoadTextures();

	m_pickupIconOn = gpRenderer->LoadTexture("Game Data\\HUD\\Bonus Games\\PC\\balloon.tga", tMapTypeBase, -1, 1, 1);
	m_pickupIconOff = gpRenderer->LoadTexture("Game Data\\HUD\\Bonus Games\\PC\\balloon_grey.tga", tMapTypeBase, -1, 1, 1);
}

// FUNCTION: LEGORACERS2 0x4957d0
void cArcticBonusGame::ProcessPickup(void* p_pickup)
{
	if (m_numCarriedItems < m_maxCarriedItems && ((cBonusPickup*) p_pickup)->m_pickupState == 1) {
		if (!((cBonusPickup*) p_pickup)->IgnoreRacerCollision()) {
			m_numCarriedItems++;
			if (m_numCarriedItems == m_maxCarriedItems) {
				m_fullLoadTime = 0;
				m_fullLoadState = 0;
			}

			((cBonusPickup*) p_pickup)->SetState(tBonusPickupStateCarried, 0, 0);
			m_pScoreSound->StartSound();
		}
	}
}

// FUNCTION: LEGORACERS2 0x495830
float cArcticBonusGame::BonusGameGravity()
{
	return GravityMultiplier[m_numCarriedItems] * m_baseGravity;
}

// FUNCTION: LEGORACERS2 0x495850
int cArcticBonusGame::StateActive(float p_time)
{
	m_gameTimer -= p_time;
	if (m_gameTimer < 0.0f) {
		m_gameTimer = 0;
		m_bSuccess = 0;
		PrepareEndState(0x8b);
	}

	if (m_score == m_targetScore) {
		m_bSuccess = 1;
		PrepareEndState(0x23);
	}

	if (m_numCarriedItems != 0) {
		Vector pos = m_vTargetPos;
		const Vector* target = m_pRacer->GetPosition();

		pos -= *target;
		float distSq = pos.GetLengthSquared();
		if (distSq < k_unk0x5343d4) {
			m_dropTimer -= p_time;
			if (m_dropTimer < 0.0f) {
				m_dropTimer = k_unk0x5343d8;
				DropPickup();
			}
		}
	}

	if (m_numCarriedItems == m_maxCarriedItems) {
		m_fullLoadTime += p_time;

		switch (m_fullLoadState) {
		case 0:
			if (m_fullLoadTime > 1.0f) {
				m_fullLoadState = 1;
				cNPCTextManager* voice = gTheGameManager.m_pNPCTextManager;
				voice->StartNPCText(tNPCTypeSparky, String24("BONUS_ARC1"), 7.5f, 0);
				return 1;
			}
			break;
		case 1:
			if (m_fullLoadTime > k_unk0x53446c) {
				DropAllPickups();
				cMobilePhysics::ChangeGravity(m_baseGravity);
				gTheGameManager.m_pNPCTextManager->RemoveNPCText(tNPCTypeSparky);
				m_fullLoadState = 2;
				return 1;
			}
			break;
		}
	}

	return 1;
}
