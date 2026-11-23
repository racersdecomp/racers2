// The unit has its own gamestatics copies below (orig names, own layout): keep the header's out.
#define GAMESTATICS_H
#include "speedconv.h"
#include "bonusdino.h"

#include "maths.h"
#include "model.h"

// Unit 0x4953e0-0x4955e0. 0x4953e0/0x4953f0 are the maths.h initialiser; 0x495400/0x495410
// (g_noName), 0x495420/0x495430 and 0x495450/0x495460 are further dynamic initialisers.

// GLOBAL: LEGORACERS2 0x578090
static String24 g_noName = String24("noname");

static const float k_unk0x549278 = 0.5f;
// GLOBAL: LEGORACERS2 0x534330
static const float k_unk0x534330 = 0.25f;

// GLOBAL: LEGORACERS2 0x578080
static float g_unk0x578080 = 1.0f / k_unk0x549278;

// GLOBAL: LEGORACERS2 0x578084
static float g_unk0x578084 = 1.0f / k_unk0x534330;

// FUNCTION: LEGORACERS2 0x495480
cAdventurersBonusGame::cAdventurersBonusGame()
{
	m_unk0xdc = "game data\\common\\models\\pickups\\bonus_dino.md2";
}

// The deleting destructor 0x4954c0 is compiler-generated.
// SYNTHETIC: LEGORACERS2 0x4954c0
// cAdventurersBonusGame::`scalar deleting destructor'

// FUNCTION: LEGORACERS2 0x4954e0
cAdventurersBonusGame::~cAdventurersBonusGame()
{
}

// FUNCTION: LEGORACERS2 0x4954f0
void cAdventurersBonusGame::VTable0x54(int p_flag)
{
	cBonusGameManager::VTable0x54(p_flag);

	if (p_flag) {
		m_unk0x68 = 270.0f;
		m_unk0x58 = 8;
	}
	else {
		m_unk0x68 = 330.0f;
		m_unk0x58 = 6;
	}

	m_unk0x70 = 5;
	m_unk0x64 = m_unk0x68;
	m_unk0x94 = 1;
}

// FUNCTION: LEGORACERS2 0x495540
void cAdventurersBonusGame::VTable0x58()
{
	cBonusGameManager::VTable0x58();

	if (m_unk0x7c) {
		m_unk0x68 = 270.0f;
		m_unk0x58 = 8;
	}
	else {
		m_unk0x68 = 330.0f;
		m_unk0x58 = 6;
	}

	m_unk0x70 = 5;
	m_unk0x64 = m_unk0x68;
	m_unk0x94 = 1;
}

// FUNCTION: LEGORACERS2 0x495590
void cAdventurersBonusGame::VTable0x60()
{
	cBonusGameManager::VTable0x60();

	m_unk0x84 = g_renderer->LoadTexture("Game Data\\HUD\\Bonus Games\\PC\\barrel.tga", 0, -1, 1, 1);
	m_unk0x80 = g_renderer->LoadTexture("Game Data\\HUD\\Bonus Games\\PC\\barrel0.tga", 0, -1, 1, 1);
}
