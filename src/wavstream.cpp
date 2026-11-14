#include "wavstream.h"

#include "maths.h"
#include "sounddevice.h"

// 0x4f1300 jmp thunk and 0x4f1310 initialiser for g_twoPi (0x6e4808): see maths.h

// IID_IDirectSoundNotify, a private copy of the GUID.
// GLOBAL: LEGORACERS2 0x5382c8
static const GUID g_iidDirectSoundNotify = {0xb0210783, 0x89cd, 0x11d0, {0xaf, 0x08, 0x00, 0xa0, 0xc9, 0x25, 0xcd, 0x16}};

static DWORD __stdcall FUN_004f1340(cWavStream* p_stream, void* p_unused);

// Thread entry point.
// FUNCTION: LEGORACERS2 0x4f1320
static DWORD __stdcall FUN_004f1320(void* p_param)
{
	if (p_param) {
		return FUN_004f1340((cWavStream*) p_param, p_param);
	}

	return 0;
}

// Worker thread: wakes when a buffer segment has been played and refills it.
// FUNCTION: LEGORACERS2 0x4f1340
static DWORD __stdcall FUN_004f1340(cWavStream* p_stream, void* p_unused)
{
	int quit = 0;

	do {
		switch (MsgWaitForMultipleObjects(1, &p_stream->m_event, FALSE, INFINITE, 0xbf)) {
		case WAIT_OBJECT_0:
			if (p_stream->m_playing == 1) {
				p_stream->FUN_004f19d0(2);
			}
			break;
		case WAIT_OBJECT_0 + 1:
			MSG msg;
			while (PeekMessage(&msg, 0, 0, 0, PM_REMOVE)) {
				if (msg.message == WM_QUIT) {
					quit = 1;
				}
			}
			break;
		}
	} while (!quit);

	return 0;
}

// FUNCTION: LEGORACERS2 0x4f13e0
cWavStream::cWavStream(const char* p_name, int p_loop, IDirectSound* p_ds)
	: m_file((HANDLE) -1), m_unk0x04(0), m_decoder(0), m_extraBytes(0), m_extra(0), m_ds(0), m_buffer(0), m_event(0),
	  m_thread(0), m_busy(1)
{
	m_event = CreateEvent(0, FALSE, FALSE, 0);
	m_thread = CreateThread(0, 0, FUN_004f1320, this, 0, &m_threadId);
	SetThreadPriority(m_thread, THREAD_PRIORITY_HIGHEST);
	FUN_004f14e0(p_name, p_loop, p_ds);
}

// FUNCTION: LEGORACERS2 0x4f1470
cWavStream::~cWavStream()
{
	FUN_004f1800();

	if (m_thread) {
		PostThreadMessage(m_threadId, WM_QUIT, 0, 0);
		WaitForSingleObject(m_thread, INFINITE);
		CloseHandle(m_thread);
		m_thread = 0;
	}

	if (m_event) {
		CloseHandle(m_event);
		m_event = 0;
	}
}

// STUB: LEGORACERS2 0x4f14e0
int cWavStream::FUN_004f14e0(const char* p_name, int p_loop, IDirectSound* p_ds)
{
	return 0;
}

// FUNCTION: LEGORACERS2 0x4f1800
int cWavStream::FUN_004f1800()
{
	FUN_004f1bc0();

	if (m_decoder) {
		GlobalFree(m_decoder);
		m_decoder = 0;
	}

	if (m_extra) {
		GlobalFree(m_extra);
		m_extra = 0;
	}

	if (m_unk0x04) {
		CloseHandle(m_unk0x04);
		m_unk0x04 = 0;
	}

	if (m_file != (HANDLE) -1) {
		CloseHandle(m_file);
		m_file = (HANDLE) -1;
	}

	return 1;
}

// FUNCTION: LEGORACERS2 0x4f1860
int cWavStream::FUN_004f1860(int p_unused1, int p_unused2)
{
	if (m_buffer && !m_playing) {
		FUN_004f19d0(1);
		m_wasPlaying = 1;
		m_playing = 1;
		m_buffer->SetCurrentPosition(0);
		m_buffer->Play(0, 0, DSBPLAY_LOOPING);
	}

	return 1;
}

// FUNCTION: LEGORACERS2 0x4f18c0
int cWavStream::FUN_004f18c0()
{
	if (m_playing == 1) {
		if (m_buffer) {
			m_buffer->Stop();
		}

		m_wasPlaying = 0;
		m_playing = 0;
	}

	return 1;
}

// FUNCTION: LEGORACERS2 0x4f1900
int cWavStream::FUN_004f1900(int p_pause)
{
	if (p_pause == 1) {
		m_wasPlaying = m_playing;

		if (m_playing == 1) {
			if (m_buffer) {
				m_buffer->Stop();
			}

			m_playing = 0;
			return 1;
		}
	}
	else if (m_wasPlaying == 1) {
		FUN_004f1860(0, -1);
	}

	return 1;
}

// FUNCTION: LEGORACERS2 0x4f1970
int cWavStream::FUN_004f1970()
{
	if (m_decoder) {
		m_decoder->m_blocks = 0;
		m_decoder->m_readPos = 0;
		m_decoder->m_samplesDecoded = 0;

		if (m_filePos != m_dataStart) {
			SetFilePointer(m_file, m_dataStart, 0, FILE_BEGIN);
		}

		return 1;
	}

	return 0;
}

// FUNCTION: LEGORACERS2 0x4f19b0
int cWavStream::FUN_004f19b0()
{
	FUN_004f18c0();
	FUN_004f1970();
	return 1;
}

// FUNCTION: LEGORACERS2 0x4f19d0
int cWavStream::FUN_004f19d0(int p_mode)
{
	volatile LONG* busy = &m_busy;
	DWORD position;
	void* ptr1;
	DWORD bytes1;
	void* ptr2;
	DWORD bytes2;
	int bytes;

	if (!InterlockedExchange((LONG*) busy, 1)) {
		if (m_buffer) {
			if (m_playing != 1) {
				if (p_mode != 1) {
					goto done;
				}

				bytes = m_bufferSize;
				m_writePos = 0;
				m_pending = 0;
			}
			else if (p_mode == 1) {
				bytes = m_bufferSize;
				m_writePos = 0;
				m_pending = 0;
			}
			else if (p_mode == 0) {
				if (m_buffer->GetCurrentPosition(&position, 0)) {
					goto done;
				}

				if (position > (DWORD) m_writePos) {
					bytes = position - m_writePos;
				}
				else {
					bytes = m_bufferSize - m_writePos + position;
				}
			}
			else {
				if (p_mode != 2) {
					goto done;
				}

				int count = (m_pending + 1) % 8;
				bytes = m_segmentSize * count;

				for (int i = count - 1; i > 0; i--) {
					InterlockedDecrement((LONG*) &m_pending);
				}
			}

			if (bytes > 0 && !m_buffer->Lock(m_writePos, bytes, &ptr1, &bytes1, &ptr2, &bytes2, 0)) {
				if (ptr1) {
					FUN_004f1fa0((short*) ptr1, bytes1 >> 1);
				}

				if (ptr2) {
					FUN_004f1fa0((short*) ptr2, bytes2 >> 1);
				}

				int result = m_buffer->Unlock(ptr1, bytes1, ptr2, bytes2);

				if (p_mode == 0) {
					m_writePos = position;
					InterlockedExchange((LONG*) busy, 0);
					return 1;
				}

				if (p_mode == 2) {
					m_writePos += bytes;

					if ((DWORD) m_writePos >= (DWORD) m_bufferSize) {
						m_writePos -= m_bufferSize;
					}
				}
			}
		}

	done:
		InterlockedExchange((LONG*) busy, 0);
		return 1;
	}

	if (p_mode == 2) {
		InterlockedIncrement((LONG*) &m_pending);
	}

	return 0;
}

// FUNCTION: LEGORACERS2 0x4f1bc0
void cWavStream::FUN_004f1bc0()
{
	FUN_004f19b0();

	while (m_busy == 1) {
	}

	if (m_buffer) {
		m_buffer->Release();
		m_buffer = 0;
	}
}

// FUNCTION: LEGORACERS2 0x4f1c00
void cWavStream::FUN_004f1c00(IDirectSound* p_ds, int p_unused1, int p_unused2)
{
	IDirectSoundNotify* notify = 0;

	m_ds = p_ds;
	FUN_005033c0(&m_pcmFormat, sizeof(m_pcmFormat));
	m_pcmFormat.nChannels = m_channels;
	m_pcmFormat.nSamplesPerSec = m_samplesPerSec;
	m_pcmFormat.nBlockAlign = m_channels * 2;
	m_pcmFormat.nAvgBytesPerSec = m_pcmFormat.nBlockAlign * m_samplesPerSec;
	m_pcmFormat.wFormatTag = WAVE_FORMAT_PCM;
	m_pcmFormat.wBitsPerSample = 16;
	m_pcmFormat.cbSize = 0;
	m_segmentSize = (m_samplesPerSec >> 4) * m_channels * 2;
	m_bufferSize = m_segmentSize * 8;

	DSBUFFERDESC desc;
	FUN_005033c0(&desc, sizeof(desc));
	desc.dwBufferBytes = m_bufferSize;
	desc.lpwfxFormat = &m_pcmFormat;
	desc.dwSize = sizeof(desc);
	desc.dwFlags = DSBCAPS_CTRLPOSITIONNOTIFY | DSBCAPS_GETCURRENTPOSITION2 | DSBCAPS_CTRLVOLUME;
	m_ds->CreateSoundBuffer(&desc, &m_buffer, 0);
	m_buffer->QueryInterface(g_iidDirectSoundNotify, (void**) &notify);

	DSBPOSITIONNOTIFY positions[8];
	HANDLE event = m_event;
	int segment = m_segmentSize;
	for (int i = 0; i < 8; i++) {
		positions[i].dwOffset = (i + 1) * segment - 1;
		positions[i].hEventNotify = event;
	}

	notify->SetNotificationPositions(8, positions);
	notify->Release();
}

// FUNCTION: LEGORACERS2 0x4f1d10
void cWavStream::FUN_004f1d10(const char* p_name)
{
	FUN_004f1800();
	FUN_004f14e0(p_name, m_loop, (IDirectSound*) m_ds);
}

// FUNCTION: LEGORACERS2 0x4f1d40
void cWavStream::FUN_004f1d40(float p_volume)
{
	if (m_buffer) {
		m_buffer->SetVolume((long) ((p_volume * 4.0f - 4.0f) * 1000.0f));
	}
}

// STUB: LEGORACERS2 0x4f1d70
void cWavStream::FUN_004f1d70()
{
}

// FUNCTION: LEGORACERS2 0x4f1fa0
int cWavStream::FUN_004f1fa0(short* p_dst, int p_count)
{
	int done = 0;

	while (done < p_count) {
		if (m_decoder->m_samplesDecoded >= m_unk0xac) {
			if (!m_loop) {
				FUN_005033c0(p_dst + done, (p_count - done) * 2);
				return done;
			}

			FUN_004f1970();
		}

		if (m_decoder->m_readPos == 0) {
			FUN_004f1d70();
		}

		int count = p_count - done;
		int available = m_decoder->m_samplesInBlock - m_decoder->m_readPos;
		if (count >= available) {
			count = available;
		}

		FUN_00503390(p_dst + done, m_decoder->m_decoded + m_decoder->m_readPos, count * 2);
		done += count;
		m_decoder->m_readPos += count;

		if (m_decoder->m_readPos >= m_decoder->m_samplesInBlock) {
			m_decoder->m_readPos -= m_decoder->m_samplesInBlock;
		}
	}

	return done;
}

// FUNCTION: LEGORACERS2 0x4f2070
int cWavStream::FUN_004f2070(void* p_buffer, DWORD p_size)
{
	DWORD read;

	if (!ReadFile(m_file, p_buffer, p_size, &read, 0)) {
		return 0;
	}

	if (read != p_size) {
		return 0;
	}

	m_filePos += read;
	return 1;
}

// FUNCTION: LEGORACERS2 0x4f20c0
void cWavStream::FUN_004f20c0(int p_count)
{
	SetFilePointer(m_file, p_count, 0, FILE_CURRENT);
	m_filePos += p_count;
}
