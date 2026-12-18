#include "speedconv.h"
#include "startlights.h"
#include "attractmode.h"
#include "fontset.h"
#include "maths.h"
#include "frontend.h"
#include "racemanager.h"
#include "timer.h"
#include "terrain.h"
#include "gameflow.h"
#include "gamemanager.h"

// The unit starts with maths.h's DOUBLE_PI initialiser (0x4069c0 jmp -> 0x4069d0, not annotated),
// followed by compiler-generated initialisers of derived constants (0x4069e0 / 0x4069f0,
// 0x406a10 / 0x406a20, not reproduced) and of init (0x406a40 jmp -> 0x406a50).

// Derived constants (loaded from this unit's .rdata, not folded).

// GLOBAL: LEGORACERS2 0x52f4bc
const float g_attractDelay = 45.0f;

// PS2 name: the file-local object `init` of Demo Mode.cpp. Its name puts it first in the unit's .bss, ahead of the
// start-line constants and DOUBLE_PI, as in the original (D10 bucket 0x0aa; op203).
// GLOBAL: LEGORACERS2 0x554280
static sInitCObject init = sInitCObject(cObjectControl(1, 1, 0, 0, 0, 0, 0, 0, 0, 0), &String24("NoName"), &String24(g_emptyName));

// The idle demo table (see gameview.h sIdleDemo).
// GLOBAL: LEGORACERS2 0x53e390
sIdleDemo Demos[5] = { { 0, 1 }, { 1, 1 }, { 2, 1 }, { 3, 1 }, { 4, 1 } };

// FUNCTION: LEGORACERS2 0x406ab0
cDemoManager::cDemoManager()
	: cObject(tGeneral, &init, 0), m_state(tDemoStateAsleep), m_text(0)
{
	m_demoIndex = (int) gpTimer()->GetTimeInMilliSeconds() % 5;
}

// SYNTHETIC: LEGORACERS2 0x406b00
// cDemoManager::`scalar deleting destructor'

// FUNCTION: LEGORACERS2 0x406b20
cDemoManager::~cDemoManager()
{
}

// FUNCTION: LEGORACERS2 0x406b30
int cDemoManager::UpdateObject(float p_dt)
{
	switch (m_state) {
	case tDemoStateCountdown:
		return StateCountdown(p_dt);
	case tDemoStateMenu:
		return StateMenu(p_dt);
	case tDemoStateActive:
		return StateActive(p_dt);
	case tDemoStateAsleep:
		return 0;
	default:
		return 0;
	}
}

// FUNCTION: LEGORACERS2 0x406b80
int cDemoManager::StateCountdown(float p_dt)
{
	m_timer = m_timer - p_dt;
	if (m_timer < 0.0f) {
		StartDemoRace();
	}
	return 1;
}

// FUNCTION: LEGORACERS2 0x406bb0
int cDemoManager::StateActive(float p_dt)
{
	if (gTheGameManager.m_gameState != tGSRace) {
		return 0;
	}

	int active = gTheGameManager.m_pRaceManager->m_state == tRaceManagerStateDemo;
	if (m_text == 0 && active) {
		sTextStringProps desc;
		desc.m_layer = 9;
		desc.m_pos = sPoint(0.5f, 0.8f);
		desc.m_scale = 0.5f;
		desc.m_font = gTheGameManager.m_pFontManager->m_pFonts[FontHandleMenuTitle];
		m_text = g_overlayManager.GetTextString(desc, -1);
		m_text->SetText(0x2b, 9, 0);
		m_text->SetVisibility(1);
		return 1;
	}

	if (m_text != 0 && !active) {
		m_text->SetVisibility(0);
	}
	return 1;
}

// FUNCTION: LEGORACERS2 0x406cd0 FOLDED
int cDemoManager::StateMenu(float p_dt)
{
	return 1;
}

// FUNCTION: LEGORACERS2 0x406cd0 FOLDED
int cDemoManager::StateMenu(int p_a)
{
	return 1;
}

// FUNCTION: LEGORACERS2 0x406ce0
void cDemoManager::StartDemoRace()
{
	sIdleDemo* demo = &Demos[m_demoIndex];
	gpRaceData->m_worldID = demo->m_unk0x00;
	gpRaceData->m_trackID = demo->m_unk0x04;
	gpRaceData->m_raceType = tRaceTypeDemo;
	gpRaceData->m_gameType = tGameTypeOnePlayer;
	gTheGameManager.m_pSecondaryManager->StartTheRace(1);
	gTheGameManager.m_pMenuManager->FinishMenu(1);
	m_state = tDemoStateActive;
	m_timer = 0;
	m_demoIndex = (m_demoIndex + 1) % 5;
}

// FUNCTION: LEGORACERS2 0x406d60
void cDemoManager::Sleep()
{
	m_timer = g_attractDelay;
	if (m_text != 0) {
		m_text->Free();
		m_text = 0;
	}
	m_state = tDemoStateAsleep;
}

// FUNCTION: LEGORACERS2 0x406d90
void cDemoManager::StartTimer()
{
	m_timer = g_attractDelay;
	m_state = tDemoStateCountdown;
	if (m_text != 0) {
		m_text->Free();
		m_text = 0;
	}
}

// FUNCTION: LEGORACERS2 0x406dc0
void cDemoManager::ResetTimer()
{
	m_timer = g_attractDelay;
}
