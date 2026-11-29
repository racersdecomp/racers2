#include "speedconv.h"
#include "bonusmars.h"
#include "bonuspickup.h"
#include "model.h" // g_renderer

#include "maths.h"

// Unit 0x498400-0x498540. 0x498400/0x498410 are the maths.h initialiser.

// FUNCTION: LEGORACERS2 0x498420
cMarsBonusGame::cMarsBonusGame()
{
	m_unk0xdc = "game data\\common\\models\\pickups\\bonus_mars.md2";
}

// The deleting destructor 0x498440 is compiler-generated.
// SYNTHETIC: LEGORACERS2 0x498440
// cMarsBonusGame::`scalar deleting destructor'

// FUNCTION: LEGORACERS2 0x498460
cMarsBonusGame::~cMarsBonusGame()
{
}

// FUNCTION: LEGORACERS2 0x498470
void cMarsBonusGame::VTable0x54(int p_flag)
{
	cBonusGameManager::VTable0x54(p_flag);

	if (p_flag) {
		m_unk0x68 = 240.0f;
	}
	else {
		m_unk0x68 = 300.0f;
	}

	m_unk0x58 = 10;
	m_unk0x64 = m_unk0x68;
	m_unk0x70 = 5;
	m_unk0x94 = 1;
}

// FUNCTION: LEGORACERS2 0x4984c0
void cMarsBonusGame::VTable0x58()
{
	cBonusGameManager::VTable0x58();

	if (m_unk0x7c) {
		m_unk0x58 = 10;
	}
	else {
		m_unk0x58 = 10;
	}

	m_unk0x70 = 5;
	m_unk0x64 = m_unk0x68;
	m_unk0x94 = 1;
}

// FUNCTION: LEGORACERS2 0x4984f0
void cBonusCollectGame::VTable0x68(cBonusPickup* p_pickup)
{
	if (m_unk0x78 < m_unk0x70 && p_pickup->m_unk0x180 == 1) {
		if (!p_pickup->IgnoreRacerCollision()) {
			m_unk0x78++;
			p_pickup->SetState(2, 0, 0);
			m_unk0xe4->VTable0x34();
		}
	}
}

// Defined last (sib3): if the ICF survivor of this pair is this copy rather than bonusxalax.cpp's, it must not sit
// between this unit's maths.h initialisers and its first function (initpairs aligns per gap between matched functions).
// Same code as cCarCrazeBonusGame::VTable0x60 (0x4983b0): the original's cMarsBonusGame vtable points at it.
// FUNCTION: LEGORACERS2 0x4983b0 FOLDED
void cMarsBonusGame::VTable0x60()
{
	cBonusGameManager::VTable0x60();

	m_unk0x84 = g_renderer->LoadTexture("Game Data\\HUD\\Bonus Games\\PC\\power crystals full.tga", 0, -1, 1, 1);
	m_unk0x80 = g_renderer->LoadTexture("Game Data\\HUD\\Bonus Games\\PC\\power crystals grey.tga", 0, -1, 1, 1);
}
