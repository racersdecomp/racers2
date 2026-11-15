#include "gamemgr.h"

#include "memmanager.h"

// The world object (cGmWorld, constructed by 0x49ae10, loaded by 0x49ae80) in the application
// unit 0x49ae10 - 0x49b5a0.

// FUNCTION: LEGORACERS2 0x49b120
void cGmWorld::FUN_0049b120()
{
	if (m_unk0x32e0 != NULL) {
		m_unk0x32e0->FUN_004a2fe0();

		if (m_unk0x32e0 != NULL) {
			delete m_unk0x32e0;
		}
	}

	cMemManager::GetInstance()->Free(m_unk0xd8);
	cObject::FUN_004a2fe0();
	cMemManager::GetInstance()->Free(m_unk0x32ec);
	cMemManager::GetInstance()->Free(m_unk0x32e8);
}

// Pops the newest frame and destroys the objects it owns (the name argument is not used).
// FUNCTION: LEGORACERS2 0x49b2e0
void cGmWorld::FUN_0049b2e0(const sName24& p_name)
{
	m_unk0x32f0--;
	int count = m_unk0x32f4[m_unk0x32f0].m_count;

	if (count > 0) {
		do {
			m_unk0x32e4--;
			cObject* object = m_unk0x32e8[m_unk0x32e4];

			if (object != NULL) {
				delete object;
			}

			m_unk0x32e8[m_unk0x32e4] = NULL;
			count--;
		} while (count != 0);
	}
}
