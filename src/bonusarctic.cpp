// The unit has its own gamestatics copies below (orig names, own layout): keep the header's out.
#define GAMESTATICS_H
#include "speedconv.h"
#include "bonusarctic.h"

#include "bonuspickup.h"
#include "voiceplayer.h"
#include "maths.h"
#include "model.h"
#include "worldproperties.h"

// Unit 0x4955e0-0x495a10. 0x4955e0/0x4955f0 are the maths.h initialiser; 0x495600/0x495610
// (g_noName), 0x495620/0x495630 and 0x495650/0x495660 are further dynamic initialisers.

// GLOBAL: LEGORACERS2 0x5780b8
static String24 g_noName = String24("noname");

static const float k_unk0x549278 = 0.5f;
// GLOBAL: LEGORACERS2 0x5343d0
static const float k_unk0x5343d0 = 0.25f;
// GLOBAL: LEGORACERS2 0x5343d4
static const float k_unk0x5343d4 = 500.0f;

// GLOBAL: LEGORACERS2 0x5343d8
static const float k_unk0x5343d8 = 0.5f;

// GLOBAL: LEGORACERS2 0x5780a8
static float g_unk0x5780a8 = 1.0f / k_unk0x549278;

// GLOBAL: LEGORACERS2 0x5780ac
static float g_unk0x5780ac = 1.0f / k_unk0x5343d0;

// GLOBAL: LEGORACERS2 0x53446c
static const float k_unk0x53446c = 8.5f;

// Indexed by m_unk0x78.
// GLOBAL: LEGORACERS2 0x54927c
static const float k_unk0x54927c[6] = {1.0f, 1.0f, 0.8f, 0.6f, 0.5f, -0.2f};

// FUNCTION: LEGORACERS2 0x495680
cArcticBonusGame::cArcticBonusGame()
{
	m_unk0xdc = "game data\\common\\models\\pickups\\bonus_arctic.md2";
}

// The deleting destructor 0x4956a0 is compiler-generated.
// SYNTHETIC: LEGORACERS2 0x4956a0
// cArcticBonusGame::`scalar deleting destructor'

// FUNCTION: LEGORACERS2 0x4956c0
cArcticBonusGame::~cArcticBonusGame()
{
}

// FUNCTION: LEGORACERS2 0x4956d0
void cArcticBonusGame::VTable0x54(int p_flag)
{
	cBonusGameManager::VTable0x54(p_flag);

	if (p_flag) {
		m_unk0x68 = 300.0f;
	}
	else {
		m_unk0x68 = 360.0f;
	}

	m_unk0x58 = 8;
	m_unk0x64 = m_unk0x68;
	m_unk0x70 = 5;
	m_unk0x94 = 1;
	m_unk0x15c = g_unk0x5790cc;
}

// FUNCTION: LEGORACERS2 0x495730
void cArcticBonusGame::VTable0x58()
{
	cBonusGameManager::VTable0x58();

	if (m_unk0x7c) {
		m_unk0x68 = 300.0f;
	}
	else {
		m_unk0x68 = 360.0f;
	}

	m_unk0x58 = 8;
	m_unk0x64 = m_unk0x68;
	m_unk0x70 = 5;
	m_unk0x94 = 1;
	m_unk0x15c = g_unk0x5790cc;
}

// FUNCTION: LEGORACERS2 0x495780
void cArcticBonusGame::VTable0x60()
{
	cBonusGameManager::VTable0x60();

	m_unk0x84 = g_renderer->LoadTexture("Game Data\\HUD\\Bonus Games\\PC\\balloon.tga", 0, -1, 1, 1);
	m_unk0x80 = g_renderer->LoadTexture("Game Data\\HUD\\Bonus Games\\PC\\balloon_grey.tga", 0, -1, 1, 1);
}

// FUNCTION: LEGORACERS2 0x4957d0
void cArcticBonusGame::VTable0x68(cBonusPickup* p_pickup)
{
	if (m_unk0x78 < m_unk0x70 && p_pickup->m_unk0x180 == 1) {
		if (!p_pickup->IgnoreRacerCollision()) {
			m_unk0x78++;
			if (m_unk0x78 == m_unk0x70) {
				m_unk0x160 = 0;
				m_unk0x164 = 0;
			}

			p_pickup->SetState(2, 0, 0);
			m_unk0xe4->VTable0x34();
		}
	}
}

// FUNCTION: LEGORACERS2 0x495830
float cArcticBonusGame::VTable0x74()
{
	return k_unk0x54927c[m_unk0x78] * m_unk0x15c;
}

// FUNCTION: LEGORACERS2 0x495850
int cArcticBonusGame::VTable0x7c(float p_time)
{
	m_unk0x64 -= p_time;
	if (m_unk0x64 < 0.0f) {
		m_unk0x64 = 0;
		m_unk0x5c = 0;
		PrepareEndState(0x8b);
	}

	if (m_unk0x74 == m_unk0x58) {
		m_unk0x5c = 1;
		PrepareEndState(0x23);
	}

	if (m_unk0x78 != 0) {
		Vector pos = m_unk0x88;
		const Vector* target = m_unk0xe0->VTable0x54();

		pos -= *target;
		float distSq = pos.FUN_inline_LengthSq();
		if (distSq < k_unk0x5343d4) {
			m_unk0x6c -= p_time;
			if (m_unk0x6c < 0.0f) {
				m_unk0x6c = k_unk0x5343d8;
				VTable0x78();
			}
		}
	}

	if (m_unk0x78 == m_unk0x70) {
		m_unk0x160 += p_time;

		switch (m_unk0x164) {
		case 0:
			if (m_unk0x160 > 1.0f) {
				m_unk0x164 = 1;
				cNPCTextManager* voice = g_unk0x554490;
				voice->FUN_0045feb0(0, (const char*) &String24("BONUS_ARC1"), 7.5f, 0);
				return 1;
			}
			break;
		case 1:
			if (m_unk0x160 > k_unk0x53446c) {
				VTable0x6c();
				FUN_004a6020(m_unk0x15c);
				g_unk0x554490->FUN_00460050(0);
				m_unk0x164 = 2;
				return 1;
			}
			break;
		}
	}

	return 1;
}
