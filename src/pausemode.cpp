#include "speedconv.h"
#include "pausemode.h"
#include "controller.h"
#include "inputdevice.h"
#include "soundmanager.h"
#include "overlay.h"
extern char g_unk0x553888[];

// Static initialisers: 0x4bb640/0x4bb650 (2 pi, from maths.h); 0x4bb660 constructs
// gPauseMode (0x4bb670) and registers its destructor (0x4bb6d0 / 0x4bb6e0, which only calls
// cObject::~cObject).

// GLOBAL: LEGORACERS2 0x679f88
cPauseMode gPauseMode = cPauseMode(sInitCObject(cObjectControl(1, 1, 0, 0, 0, 0, 0, 0, 0, 0), &String24("Global Pause Mode"), &String24(g_unk0x553888)));

// FUNCTION: LEGORACERS2 0x4bb6f0
cPauseMode::cPauseMode(const sInitCObject& p_desc)
	: cObject(tGeneral, (sObjectDesc*) &p_desc, 0), m_paused(0), m_pauseRequested(0), m_unpauseRequested(0), m_pauseArg(0),
	  m_unpauseArg(0), m_time(0), m_timerEnd(-1.0f), m_listener(0)
{
}

// FUNCTION: LEGORACERS2 0x4bb740
void cPauseMode::RegisterPMController(cPauseModeController* p_listener)
{
	m_listener = p_listener;
}

// FUNCTION: LEGORACERS2 0x4bb750
void cPauseMode::UnregisterPMController(cPauseModeController* p_listener)
{
	m_listener = 0;
}

// FUNCTION: LEGORACERS2 0x4bb760
void cPauseMode::PauseGame(cObject* p_a)
{
	m_pauseRequested = 1;
	m_pauseArg = p_a;
}

// FUNCTION: LEGORACERS2 0x4bb780
void cPauseMode::UnpauseGame(int p_a)
{
	m_unpauseRequested = 1;
	m_unpauseArg = p_a;
}

// FUNCTION: LEGORACERS2 0x4bb7a0
void cPauseMode::ProcessPause()
{
	m_time = GetCurrentTimeInSeconds();

	if (m_listener) {
		m_listener->BeginPauseMode(m_pauseArg);
	}

	gpControlInterface->FUN_004b8f40(1);
	cSoundInterface::GetSoundSystem(1)->MasterPauseSounds(1);
	gpInputSystem->SwitchAllForceFeedback(0);
	m_paused = 1;
}

// FUNCTION: LEGORACERS2 0x4bb7f0
void cPauseMode::ProcessUnpause()
{
	m_time = GetCurrentTimeInSeconds();

	if (m_listener) {
		m_listener->EndPauseMode();
	}

	gpControlInterface->FUN_004b8f40(0);

	if (m_unpauseArg) {
		cSoundInterface::GetSoundSystem(1)->MasterPauseSounds(0);
		gpInputSystem->SwitchAllForceFeedback(1);
	}

	m_paused = 0;
}

// FUNCTION: LEGORACERS2 0x4bb850
void cPauseMode::UpdatePauseMode()
{
	if (m_pauseRequested == 1) {
		m_pauseRequested = 0;
		ProcessPause();
	}

	if (m_unpauseRequested == 1) {
		m_unpauseRequested = 0;
		ProcessUnpause();
	}

	if (m_paused) {
		float now = GetCurrentTimeInSeconds();
		float dt = now - m_time;
		m_time = now;

		if (m_listener) {
			m_listener->UpdatePauseMode(dt);
		}

		cSoundInterface::GetSoundSystem(1)->UpdateSoundSystem(FUN_inline_GetFrameTimer()->m_ticks);
	}
}

// FUNCTION: LEGORACERS2 0x4bb8f0
void cPauseMode::FUN_004bb8f0(float p_delay)
{
	m_timerEnd = GetCurrentTimeInSeconds() + p_delay;
}

// FUNCTION: LEGORACERS2 0x4bb910
int cPauseMode::IsPauseTimeBlockOn()
{
	if (m_timerEnd < 0.0f) {
		return 0;
	}

	float now = GetCurrentTimeInSeconds();

	if (now < m_time) {
		m_timerEnd = -1.0f;
		return 0;
	}

	if (now > m_timerEnd) {
		m_timerEnd = -1.0f;
		return 0;
	}

	return 1;
}

// FUNCTION: LEGORACERS2 0x4bb970
void cPauseMode::CleanupPossiblePauseLock()
{
	m_pauseRequested = 0;
}

// FUNCTION: LEGORACERS2 0x4bb980
void cPauseModeController::Initialise()
{
	gPauseMode.RegisterPMController(this);
}

// FUNCTION: LEGORACERS2 0x4bb990
void cPauseModeController::ShutDown()
{
	gPauseMode.UnregisterPMController(this);
}

// FUNCTION: LEGORACERS2 0x4bb9a0
void cPauseModeController::BeginPauseMode(cObject* p_a)
{
	m_unk0x04 = p_a;
}

// FUNCTION: LEGORACERS2 0x4bb9b0
void cPauseModeController::UpdatePauseMode(float p_dt)
{
	g_overlayManager.UpdateObject(p_dt);
}
