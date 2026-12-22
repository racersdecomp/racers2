#include "Engine/Core/maths.h"
#include "Engine/Input/Control Generic.h"
#include "Engine/Windows/Multimedia Timer.h"

// Compilation unit 0x4b93b0 - 0x4b95c0: the controller manager instance and its polling thread.
// Not annotated (compiler-generated): 0x4b93b0 (jmp thunk) / 0x4b93c0, the maths.h 2 pi
// initialiser, and 0x4b93d0 (jmp thunk) / 0x4b93e0, the dynamic initialiser that runs
// cControlInterface's inline constructor on g_controlInterface (the class has no destructor, so no atexit).

// UNSURE-NAME
// GLOBAL: LEGORACERS2 0x679d48
cControlInterface g_controlInterface;

// GLOBAL: LEGORACERS2 0x54a330
cControlInterface* gpControlInterface = &g_controlInterface;

// FUNCTION: LEGORACERS2 0x4b94c0
HANDLE cControlInterface::LockControlInterface()
{
	return g_pTimer->LockNamedMutex("ATDControlInterfacePollMutex", 0);
}

// FUNCTION: LEGORACERS2 0x4b94e0
void cControlInterface::UnlockControlInterface(HANDLE p_mutex)
{
	g_pTimer->UnlockNamedMutex(&p_mutex);
}

void CALLBACK PollInputTimerProc(UINT p_id, UINT p_msg, DWORD p_user, DWORD p_dw1, DWORD p_dw2);

// FUNCTION: LEGORACERS2 0x4b9500
int cControlInterface::InitialiseThread()
{
	cMMTimer::Start();
	g_pTimer->CreateNamedMutex("ATDControlInterfacePollMutex", &m_Mutex);
	g_pTimer->StartPeriodicEvent(&m_Timer, PollInputTimerProc, m_TicksPerFrame * 1000 / m_Rate - 5);
	PollInputDevices(1);
	return 1;
}

// FUNCTION: LEGORACERS2 0x4b9560
void cControlInterface::ShutdownThread()
{
	HANDLE mutex = LockControlInterface();
	while (!mutex) {
		mutex = LockControlInterface();
	}

	g_pTimer->KillPeriodicEvent(&m_Timer);
	UnlockControlInterface(mutex);
	g_pTimer->CloseMutex(&m_Mutex);
	cMMTimer::Stop();
}

// Multimedia timer callback: polls the controllers once per frame.
// UNSURE-NAME
// FUNCTION: LEGORACERS2 0x4b95b0
void CALLBACK PollInputTimerProc(UINT p_id, UINT p_msg, DWORD p_user, DWORD p_dw1, DWORD p_dw2)
{
	g_controlInterface.PollInputDevices(1);
}
