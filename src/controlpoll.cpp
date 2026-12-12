#include "maths.h"
#include "controller.h"
#include "mmtimer.h"
#include "stubs.h"

// Compilation unit 0x4b93b0 - 0x4b95c0: the controller manager instance and its polling thread.
// Not annotated (compiler-generated): 0x4b93b0 (jmp thunk) / 0x4b93c0, the maths.h 2 pi
// initialiser, and 0x4b93d0 (jmp thunk) / 0x4b93e0, the dynamic initialiser that runs
// cControlInterface's inline constructor on g_unk0x679d48 (the class has no destructor, so no atexit).

// GLOBAL: LEGORACERS2 0x679d48
cControlInterface g_unk0x679d48;

// GLOBAL: LEGORACERS2 0x54a330
cControlInterface* gpControlInterface = &g_unk0x679d48;

// FUNCTION: LEGORACERS2 0x4b94c0
HANDLE cControlInterface::LockControlInterface()
{
	return g_unk0x6e4e6c->FUN_004f4bb0("ATDControlInterfacePollMutex", 0);
}

// FUNCTION: LEGORACERS2 0x4b94e0
void cControlInterface::UnlockControlInterface(HANDLE p_mutex)
{
	g_unk0x6e4e6c->FUN_004f4c00(&p_mutex);
}

void CALLBACK FUN_004b95b0(UINT p_id, UINT p_msg, DWORD p_user, DWORD p_dw1, DWORD p_dw2);

// FUNCTION: LEGORACERS2 0x4b9500
int cControlInterface::InitialiseThread()
{
	cMMTimer::FUN_004f4a40();
	g_unk0x6e4e6c->FUN_004f4b60("ATDControlInterfacePollMutex", &m_mutex);
	g_unk0x6e4e6c->FUN_004f4b10(&m_timer, FUN_004b95b0, m_ticksPerFrame * 1000 / m_rate - 5);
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

	g_unk0x6e4e6c->FUN_004f4b40(&m_timer);
	UnlockControlInterface(mutex);
	g_unk0x6e4e6c->FUN_004f4b90(&m_mutex);
	cMMTimer::FUN_004f4ad0();
}

// Multimedia timer callback: polls the controllers once per frame.
// FUNCTION: LEGORACERS2 0x4b95b0
void CALLBACK FUN_004b95b0(UINT p_id, UINT p_msg, DWORD p_user, DWORD p_dw1, DWORD p_dw2)
{
	g_unk0x679d48.PollInputDevices(1);
}
