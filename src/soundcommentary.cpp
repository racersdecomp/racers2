#include "commentaryplayer.h"
#include "maths.h"
#include "sounddevice.h"
#include "soundmanager.h"
#include "debug.h"

#include <string.h>

// Sound manager: speech commentary queue and the streaming sound buffer (0x4ee6e0 - 0x4eec10).
// The unit starts with the maths.h initialiser (0x4ee6e0 thunk, 0x4ee6f0).

// UNSURE-NAME
// GLOBAL: LEGORACERS2 0x6e47d8
char g_commentaryStarted;

// FUNCTION: LEGORACERS2 0x4ee700
void cPS2SoundInterface::StreamingSFXInit(int p_a, int p_unused1, int p_unused2)
{
	if (m_unk0x24ba0 == 1) {
		MyPrintf("SSFX Commentary already running");
		return;
	}

	m_unk0x24ba8 = 0;
	m_unk0x24bac = 0;
	m_unk0x24ba4 = 0;
	for (int i = 0; i < 8; i++) {
		m_unk0x24bb0[i] = 0;
		m_unk0x24bd0[i] = 0;
		m_unk0x24bf0[i] = 0;
	}

	m_unk0x24ba4 = new cUnk0x4f2110(p_a, g_soundDriver->m_ds, 0x5622, 1);
	if (m_unk0x24ba4) {
		m_unk0x24ba0 = 1;
	}
}

// FUNCTION: LEGORACERS2 0x4ee7a0
void cPS2SoundInterface::StreamingSFXShutDown()
{
	StreamingSFXStop(1);
	delete m_unk0x24ba4;
	m_unk0x24ba4 = 0;
}

// FUNCTION: LEGORACERS2 0x4ee7e0
void cPS2SoundInterface::StreamingSFXVol(float p_volume)
{
	if (m_unk0x24ba0) {
		m_unk0x24ba4->FUN_004f2560(p_volume);
	}
}

// FUNCTION: LEGORACERS2 0x4ee800
void cPS2SoundInterface::StreamingSFXPlay(int p_clip, int p_param)
{
	if (m_unk0x24ba0) {
		FUN_004ee880(p_clip, p_param);
	}
}

// FUNCTION: LEGORACERS2 0x4ee820
void cPS2SoundInterface::StreamingSFXStop(int p_flush)
{
	if (m_unk0x24ba0) {
		if (p_flush) {
			m_unk0x24ba4->FUN_004f24e0();
			m_unk0x24ba8 = 0;
			m_unk0x24bac = 0;
			for (int i = 0; i < 8; i++) {
				m_unk0x24bb0[i] = 0;
				m_unk0x24bd0[i] = 0;
				m_unk0x24bf0[i] = 0;
			}
			return;
		}

		m_unk0x24ba4->FUN_004f24e0();
		FUN_004ee900();
	}
}

// FUNCTION: LEGORACERS2 0x4ee880
int cPS2SoundInterface::FUN_004ee880(int p_clip, int p_param)
{
	if (m_unk0x24bac >= 8) {
		return 0;
	}

	int slot = m_unk0x24ba8 + m_unk0x24bac;
	if (slot > 7) {
		slot -= 8;
	}

	m_unk0x24bb0[slot] = p_param;
	m_unk0x24bd0[slot] = p_clip;
	m_unk0x24bf0[slot] = 1;
	m_unk0x24bac++;
	if (!m_unk0x24ba4->FUN_004f2590() && !m_unk0x24ba4->m_unk0x00) {
		FUN_004ee900();
	}

	return 1;
}

// FUNCTION: LEGORACERS2 0x4ee900
int cPS2SoundInterface::FUN_004ee900()
{
	if (!m_unk0x24bac) {
		return 0;
	}

	if (m_unk0x24ba4->FUN_004f2590()) {
		return 0;
	}

	m_unk0x24bac--;
	m_unk0x24ba4->FUN_004f2450(m_unk0x24bd0[m_unk0x24ba8], m_unk0x24bb0[m_unk0x24ba8]);
	m_unk0x24bb0[m_unk0x24ba8] = 0;
	m_unk0x24bd0[m_unk0x24ba8] = 0;
	m_unk0x24bf0[m_unk0x24ba8] = 0;
	m_unk0x24ba8++;
	if (m_unk0x24ba8 > 7) {
		m_unk0x24ba8 -= 8;
	}

	return 1;
}

// FUNCTION: LEGORACERS2 0x4ee9b0
void cPS2SoundInterface::MediaStreamInit(int p_format)
{
	m_unk0x24c1c = 0x15888;
	m_unk0x24c20 = 0;
	m_unk0x24c14 = 0;
	m_unk0x24c18 = 1;
	g_commentaryStarted = 1;

	DSBUFFERDESC desc;
	memset(&desc, 0, sizeof(desc));
	desc.dwSize = sizeof(desc);
	desc.dwFlags = 0x10180;
	desc.dwBufferBytes = m_unk0x24c1c;
	desc.lpwfxFormat = (LPWAVEFORMATEX) p_format;
	if (g_soundDriver->m_ds->CreateSoundBuffer(&desc, &m_unk0x24c10, NULL) == DS_OK) {
		void* ptr = NULL;
		DWORD size = 0;
		FUN_004ef630(m_unk0x24c10->Lock(0, 0, &ptr, &size, NULL, NULL, DSBLOCK_ENTIREBUFFER));
		FUN_005033c0(ptr, size);
		FUN_004ef630(m_unk0x24c10->Unlock(ptr, size, NULL, 0));
		g_soundDriver->m_ds->Compact();
	}
}

// FUNCTION: LEGORACERS2 0x4eeaa0
void cPS2SoundInterface::MediaStreamShutdown()
{
	m_unk0x24c10->Stop();
	m_unk0x24c10->Release();
	m_unk0x24c14 = 0;
	m_unk0x24c20 = 0;
}

// FUNCTION: LEGORACERS2 0x4eead0
void cPS2SoundInterface::MediaStreamSample(const void* p_data, int p_size, int p_unused)
{
	if (g_commentaryStarted) {
		if (m_unk0x24c20 + p_size >= 0x15888) {
			void* ptr1;
			DWORD size1;
			void* ptr2;
			DWORD size2;
			g_commentaryStarted = 0;
			m_unk0x24c10->Lock(0, m_unk0x24c20, &ptr1, &size1, &ptr2, &size2, DSBLOCK_ENTIREBUFFER);
			FUN_00503390(ptr1, m_unk0x24c24, size1);
			if (size2 > 0) {
				FUN_00503390(ptr2, m_unk0x24c24 + size1, size2);
			}
			m_unk0x24c10->Unlock(ptr1, size1, ptr2, size2);
			m_unk0x24c10->Play(0, 0, DSBPLAY_LOOPING);
			m_unk0x24c14 = 1;
			return;
		}

		FUN_00503390(m_unk0x24c24 + m_unk0x24c20, p_data, p_size);
	}
	else {
		if (m_unk0x24c20 + p_size >= 0xac44) {
			m_unk0x24c20 = 0;
		}

		FUN_00503390(m_unk0x24c24 + m_unk0x24c20, p_data, p_size);
	}

	m_unk0x24c20 += p_size;
}
