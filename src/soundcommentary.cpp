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
	if (m_commentaryRunning == 1) {
		MyPrintf("SSFX Commentary already running");
		return;
	}

	m_queueHead = 0;
	m_queueCount = 0;
	m_commentaryPlayer = 0;
	for (int i = 0; i < 8; i++) {
		m_queueLength[i] = 0;
		m_queueOffset[i] = 0;
		m_queueUsed[i] = 0;
	}

	m_commentaryPlayer = new cCommentaryPlayer(p_a, g_soundDriver->m_ds, 0x5622, 1);
	if (m_commentaryPlayer) {
		m_commentaryRunning = 1;
	}
}

// FUNCTION: LEGORACERS2 0x4ee7a0
void cPS2SoundInterface::StreamingSFXShutDown()
{
	StreamingSFXStop(1);
	delete m_commentaryPlayer;
	m_commentaryPlayer = 0;
}

// FUNCTION: LEGORACERS2 0x4ee7e0
void cPS2SoundInterface::StreamingSFXVol(float p_volume)
{
	if (m_commentaryRunning) {
		m_commentaryPlayer->FUN_004f2560(p_volume);
	}
}

// FUNCTION: LEGORACERS2 0x4ee800
void cPS2SoundInterface::StreamingSFXPlay(int p_clip, int p_param)
{
	if (m_commentaryRunning) {
		QueueCommentary(p_clip, p_param);
	}
}

// FUNCTION: LEGORACERS2 0x4ee820
void cPS2SoundInterface::StreamingSFXStop(int p_flush)
{
	if (m_commentaryRunning) {
		if (p_flush) {
			m_commentaryPlayer->FUN_004f24e0();
			m_queueHead = 0;
			m_queueCount = 0;
			for (int i = 0; i < 8; i++) {
				m_queueLength[i] = 0;
				m_queueOffset[i] = 0;
				m_queueUsed[i] = 0;
			}
			return;
		}

		m_commentaryPlayer->FUN_004f24e0();
		PlayNextCommentary();
	}
}

// FUNCTION: LEGORACERS2 0x4ee880
int cPS2SoundInterface::QueueCommentary(int p_offset, int p_length)
{
	if (m_queueCount >= 8) {
		return 0;
	}

	int slot = m_queueHead + m_queueCount;
	if (slot > 7) {
		slot -= 8;
	}

	m_queueLength[slot] = p_length;
	m_queueOffset[slot] = p_offset;
	m_queueUsed[slot] = 1;
	m_queueCount++;
	if (!m_commentaryPlayer->FUN_004f2590() && !m_commentaryPlayer->m_unk0x00) {
		PlayNextCommentary();
	}

	return 1;
}

// FUNCTION: LEGORACERS2 0x4ee900
int cPS2SoundInterface::PlayNextCommentary()
{
	if (!m_queueCount) {
		return 0;
	}

	if (m_commentaryPlayer->FUN_004f2590()) {
		return 0;
	}

	m_queueCount--;
	m_commentaryPlayer->FUN_004f2450(m_queueOffset[m_queueHead], m_queueLength[m_queueHead]);
	m_queueLength[m_queueHead] = 0;
	m_queueOffset[m_queueHead] = 0;
	m_queueUsed[m_queueHead] = 0;
	m_queueHead++;
	if (m_queueHead > 7) {
		m_queueHead -= 8;
	}

	return 1;
}

// FUNCTION: LEGORACERS2 0x4ee9b0
void cPS2SoundInterface::MediaStreamInit(int p_format)
{
	m_streamBufferSize = 0x15888;
	m_streamWritePos = 0;
	m_streamPlaying = 0;
	m_unk0x24c18 = 1;
	g_commentaryStarted = 1;

	DSBUFFERDESC desc;
	memset(&desc, 0, sizeof(desc));
	desc.dwSize = sizeof(desc);
	desc.dwFlags = 0x10180;
	desc.dwBufferBytes = m_streamBufferSize;
	desc.lpwfxFormat = (LPWAVEFORMATEX) p_format;
	if (g_soundDriver->m_ds->CreateSoundBuffer(&desc, &m_streamBuffer, NULL) == DS_OK) {
		void* ptr = NULL;
		DWORD size = 0;
		CheckResult(m_streamBuffer->Lock(0, 0, &ptr, &size, NULL, NULL, DSBLOCK_ENTIREBUFFER));
		ZeroBytes(ptr, size);
		CheckResult(m_streamBuffer->Unlock(ptr, size, NULL, 0));
		g_soundDriver->m_ds->Compact();
	}
}

// FUNCTION: LEGORACERS2 0x4eeaa0
void cPS2SoundInterface::MediaStreamShutdown()
{
	m_streamBuffer->Stop();
	m_streamBuffer->Release();
	m_streamPlaying = 0;
	m_streamWritePos = 0;
}

// FUNCTION: LEGORACERS2 0x4eead0
void cPS2SoundInterface::MediaStreamSample(const void* p_data, int p_size, int p_unused)
{
	if (g_commentaryStarted) {
		if (m_streamWritePos + p_size >= 0x15888) {
			void* ptr1;
			DWORD size1;
			void* ptr2;
			DWORD size2;
			g_commentaryStarted = 0;
			m_streamBuffer->Lock(0, m_streamWritePos, &ptr1, &size1, &ptr2, &size2, DSBLOCK_ENTIREBUFFER);
			CopyBytes(ptr1, m_streamData, size1);
			if (size2 > 0) {
				CopyBytes(ptr2, m_streamData + size1, size2);
			}
			m_streamBuffer->Unlock(ptr1, size1, ptr2, size2);
			m_streamBuffer->Play(0, 0, DSBPLAY_LOOPING);
			m_streamPlaying = 1;
			return;
		}

		CopyBytes(m_streamData + m_streamWritePos, p_data, p_size);
	}
	else {
		if (m_streamWritePos + p_size >= 0xac44) {
			m_streamWritePos = 0;
		}

		CopyBytes(m_streamData + m_streamWritePos, p_data, p_size);
	}

	m_streamWritePos += p_size;
}
