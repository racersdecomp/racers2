#include "speedconv.h"
#include "bonusxalax.h"

#include "maths.h"

// Unit 0x4982a0-0x498400. 0x4982a0/0x4982b0 are the maths.h initialiser. Slot 0x68 (0x4984f0) is
// shared with the other bonus games and is defined in bonusmars.cpp.

// FUNCTION: LEGORACERS2 0x4982c0
cCarCrazeBonusGame::cCarCrazeBonusGame()
{
	m_unk0xdc = "game data\\common\\models\\pickups\\bonus_xalax.md2";
}

// The deleting destructor 0x4982e0 is compiler-generated.
// SYNTHETIC: LEGORACERS2 0x4982e0
// cCarCrazeBonusGame::`scalar deleting destructor'

// FUNCTION: LEGORACERS2 0x498300
cCarCrazeBonusGame::~cCarCrazeBonusGame()
{
}

// FUNCTION: LEGORACERS2 0x498310
void cCarCrazeBonusGame::VTable0x54(int p_flag)
{
	cBonusGameManager::VTable0x54(p_flag);

	if (p_flag) {
		m_unk0x68 = 180.0f;
		m_unk0x58 = 10;
	}
	else {
		m_unk0x68 = 240.0f;
		m_unk0x58 = 8;
	}

	m_unk0x70 = 5;
	m_unk0x64 = m_unk0x68;
	m_unk0x94 = 1;
}

// FUNCTION: LEGORACERS2 0x498360
void cCarCrazeBonusGame::VTable0x58()
{
	cBonusGameManager::VTable0x58();

	if (m_unk0x7c) {
		m_unk0x68 = 180.0f;
		m_unk0x58 = 10;
	}
	else {
		m_unk0x68 = 240.0f;
		m_unk0x58 = 8;
	}

	m_unk0x70 = 5;
	m_unk0x64 = m_unk0x68;
	m_unk0x94 = 1;
}

// FUNCTION: LEGORACERS2 0x4983b0 FOLDED
void cCarCrazeBonusGame::VTable0x60()
{
	cBonusGameManager::VTable0x60();

	m_unk0x84 = g_renderer->LoadTexture("Game Data\\HUD\\Bonus Games\\PC\\power crystals full.tga", 0, -1, 1, 1);
	m_unk0x80 = g_renderer->LoadTexture("Game Data\\HUD\\Bonus Games\\PC\\power crystals grey.tga", 0, -1, 1, 1);
}
