#include "wavstream.h"

#include <mmreg.h>

#include "maths.h"
#include "sounddevice.h"

// 0x4f1300 jmp thunk and 0x4f1310 initialiser for DOUBLE_PI (0x6e4808): see maths.h

// IID_IDirectSoundNotify, a private copy of the GUID.
// GLOBAL: LEGORACERS2 0x5382c8
static const GUID g_iidDirectSoundNotify = {0xb0210783, 0x89cd, 0x11d0, {0xaf, 0x08, 0x00, 0xa0, 0xc9, 0x25, 0xcd, 0x16}};

DWORD __stdcall WavStreamThreadLoop(cWavStream* p_stream, void* p_unused);

// Thread entry point.
// FUNCTION: LEGORACERS2 0x4f1320
DWORD __stdcall WavStreamThreadProc(void* p_param)
{
	if (p_param) {
		return WavStreamThreadLoop((cWavStream*) p_param, p_param);
	}

	return 0;
}

// Worker thread: wakes when a buffer segment has been played and refills it.
// FUNCTION: LEGORACERS2 0x4f1340
DWORD __stdcall WavStreamThreadLoop(cWavStream* p_stream, void* p_unused)
{
	int quit = 0;

	do {
		switch (MsgWaitForMultipleObjects(1, &p_stream->m_event, FALSE, INFINITE, QS_ALLEVENTS)) {
		case WAIT_OBJECT_0:
			if (p_stream->m_playing == 1) {
				p_stream->FillBuffer(eWavFill_Segments);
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
	m_thread = CreateThread(0, 0, WavStreamThreadProc, this, 0, &m_threadId);
	SetThreadPriority(m_thread, THREAD_PRIORITY_HIGHEST);
	Open(p_name, p_loop, p_ds);
}

// FUNCTION: LEGORACERS2 0x4f1470
cWavStream::~cWavStream()
{
	Close();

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

// Opens the file and walks its RIFF chunks (fmt, fact, data; the data chunk's position is kept for
// rewinding), then allocates the decoder state and creates the streaming buffer. The chunk tag is
// read into the p_name parameter's own stack slot.
// FUNCTION: LEGORACERS2 0x4f14e0
int cWavStream::Open(const char* p_name, int p_loop, IDirectSound* p_ds)
{
	int flags = 0;
	DWORD chunkSize;
	DWORD riffSize;

	m_file = CreateFileA(p_name, GENERIC_READ, 0, 0, OPEN_EXISTING, FILE_FLAG_SEQUENTIAL_SCAN | FILE_ATTRIBUTE_NORMAL, 0);
	if (m_file == (HANDLE) -1) {
		return 0;
	}

	m_filePos = 0;
	ReadBytes(&p_name, 4);
	if ((DWORD) p_name != eRiffId_Riff) {
		return 0;
	}

	ReadBytes(&riffSize, 4);
	ReadBytes(&p_name, 4);
	if ((DWORD) p_name != eRiffId_Wave) {
		return 0;
	}

	while (ReadBytes(&p_name, 4)) {
		switch ((DWORD) p_name) {
		case eRiffId_Fact:
			ReadBytes(&chunkSize, 4);
			if (chunkSize == 4) {
				ReadBytes(&m_factSamples, chunkSize);
			}
			else {
				SkipBytes(chunkSize);
			}
			break;
		case eRiffId_Data:
			ReadBytes(&m_dataSize, 4);
			if (m_formatTag == WAVE_FORMAT_ADPCM) {
				if (m_dataSize % 2 != 0) {
					m_dataSize++;
				}
			}

			flags |= 2;
			m_dataStart = m_filePos;
			if (flags != 3) {
				SkipBytes(m_dataSize);
			}
			break;
		case eRiffId_Fmt:
			ReadBytes(&chunkSize, 4);
			if (chunkSize > 0xe) {
				FUN_005033c0(&m_formatTag, 0x34);
				if (chunkSize < 0x34) {
					ReadBytes(&m_formatTag, chunkSize);
					m_extraBytes = 0;
				}
				else {
					ReadBytes(&m_formatTag, 0x34);
					m_extraBytes = chunkSize - 0x34;
				}

				if (m_extraBytes > 0) {
					m_extra = GlobalAlloc(0, m_extraBytes);
					if (!m_extra) {
						m_extraBytes = 0;
						SkipBytes(0);
					}
					else {
						ReadBytes(m_extra, m_extraBytes);
					}
				}

				if (m_bitsPerSample != 4) {
					return 0;
				}

				if (m_channels < 1 || m_channels > 2) {
					return 0;
				}

				if (m_numCoef > 7) {
					m_numCoef = 7;
				}
			}
			else if (chunkSize == 0xe) {
				ReadBytes(&m_formatTag, 0xe);
				m_extraBytes = 0;
				m_bitsPerSample = 0;
				m_extraSize = 0;
			}
			else {
				SkipBytes(chunkSize);
			}

			flags |= 1;
			break;
		}

		if (flags == 3) {
			break;
		}
	}

	int twice = m_samplesPerBlock * 2;
	m_blockSamples = twice;
	m_blockExtraBytes = m_blockAlign - m_samplesPerBlock;
	int bytes = m_blockAlign + 0x1c + twice * 2;
	m_decoder = (sAdpcmState*) GlobalAlloc(0, bytes);
	if (!m_decoder) {
		return 0;
	}

	FUN_005033c0(m_decoder, bytes);
	Rewind();
	m_decoder->m_compressed = m_decoder->m_buffer;
	m_decoder->m_decoded = (short*) (m_decoder->m_buffer + m_blockAlign);
	int size = m_dataSize;
	int blocks = size / m_blockAlign;
	m_blockCount = blocks;
	if (size % m_blockAlign != 0) {
		m_blockCount = blocks + 1;
	}

	m_totalSamples = (size - m_blockCount * m_blockExtraBytes) * 2;
	m_wasPlaying = 0;
	m_playing = 0;
	CreateBuffer(p_ds, 0x5622, 1);
	m_loop = p_loop;
	m_busy = 0;
	m_pending = 0;
	return 1;
}

// FUNCTION: LEGORACERS2 0x4f1800
int cWavStream::Close()
{
	ReleaseBuffer();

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
int cWavStream::Play(int p_unused1, int p_unused2)
{
	if (m_buffer && !m_playing) {
		FillBuffer(eWavFill_WholeBuffer);
		m_wasPlaying = 1;
		m_playing = 1;
		m_buffer->SetCurrentPosition(0);
		m_buffer->Play(0, 0, DSBPLAY_LOOPING);
	}

	return 1;
}

// FUNCTION: LEGORACERS2 0x4f18c0
int cWavStream::Stop()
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
int cWavStream::Pause(int p_pause)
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
		Play(0, -1);
	}

	return 1;
}

// FUNCTION: LEGORACERS2 0x4f1970
int cWavStream::Rewind()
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
int cWavStream::StopAndRewind()
{
	Stop();
	Rewind();
	return 1;
}

// FUNCTION: LEGORACERS2 0x4f19d0
int cWavStream::FillBuffer(int p_mode)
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
			if (m_playing != 1 && p_mode != eWavFill_WholeBuffer) {
				goto done;
			}

			// one reset arm; c2's tail duplication (L19) copies it into the not-playing path
			if (p_mode == eWavFill_WholeBuffer) {
				bytes = m_bufferSize;
				m_writePos = 0;
				m_pending = 0;
			}
			else if (p_mode == eWavFill_ToPlayCursor) {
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
				if (p_mode != eWavFill_Segments) {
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
					ReadSamples((short*) ptr1, bytes1 >> 1);
				}

				if (ptr2) {
					ReadSamples((short*) ptr2, bytes2 >> 1);
				}

				m_buffer->Unlock(ptr1, bytes1, ptr2, bytes2);

				if (p_mode == eWavFill_ToPlayCursor) {
					m_writePos = position;
				}
				else if (p_mode == eWavFill_Segments) {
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

	if (p_mode == eWavFill_Segments) {
		InterlockedIncrement((LONG*) &m_pending);
	}

	return 0;
}

// FUNCTION: LEGORACERS2 0x4f1bc0
void cWavStream::ReleaseBuffer()
{
	StopAndRewind();

	while (m_busy == 1) {
	}

	if (m_buffer) {
		m_buffer->Release();
		m_buffer = 0;
	}
}

// FUNCTION: LEGORACERS2 0x4f1c00
void cWavStream::CreateBuffer(IDirectSound* p_ds, int p_unused1, int p_unused2)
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
void cWavStream::Reopen(const char* p_name)
{
	Close();
	Open(p_name, m_loop, m_ds);
}

// FUNCTION: LEGORACERS2 0x4f1d40
void cWavStream::SetVolume(float p_volume)
{
	if (m_buffer) {
		m_buffer->SetVolume((long) ((p_volume * 4.0f - 4.0f) * 1000.0f));
	}
}

// Tables of the MS ADPCM decoder (step adaptation, then the two prediction coefficient sets).
// GLOBAL: LEGORACERS2 0x54b6b0
static const int g_adpcmAdapt[16] = {230, 230, 230, 230, 307, 409, 512, 614, 768, 614, 512, 409, 307, 230, 230, 230};
// GLOBAL: LEGORACERS2 0x54b6f0
static const int g_adpcmCoef1[7] = {256, 512, 0, 192, 240, 460, 392};
// GLOBAL: LEGORACERS2 0x54b70c
static const int g_adpcmCoef2[7] = {0, -256, 0, 64, 0, -208, -232};

// Reads and decodes one ADPCM block into m_decoder->m_decoded (16-bit samples, channels
// interleaved): the block header gives the predictor, step and the first two samples of each
// channel, the 4-bit codes follow.
// FUNCTION: LEGORACERS2 0x4f1d70
void cWavStream::DecodeBlock()
{
	int st[4];
	int channels = m_channels;
	int mask = channels - 1;
	int total = m_totalSamples - m_decoder->m_samplesDecoded;
	int count = m_blockSamples < total ? m_blockSamples : total;

	int back = -channels;
	int back2 = back * 2;
	int bytes = count / channels + m_blockExtraBytes;
	ReadBytes(m_decoder->m_compressed, bytes);
	int header;
	if (m_channels == 1) {
		st[0] = ((sAdpcmMonoHeader*) m_decoder->m_compressed)->m_predictor;
		st[3] = 0;
		st[2] = ((sAdpcmMonoHeader*) m_decoder->m_compressed)->m_delta;
		m_decoder->m_decoded[1] = ((sAdpcmMonoHeader*) m_decoder->m_compressed)->m_sample1;
		m_decoder->m_decoded[0] = ((sAdpcmMonoHeader*) m_decoder->m_compressed)->m_sample2;
		header = sizeof(sAdpcmMonoHeader);
	}
	else {
		st[0] = ((sAdpcmStereoHeader*) m_decoder->m_compressed)->m_predictor[0];
		st[1] = ((sAdpcmStereoHeader*) m_decoder->m_compressed)->m_predictor[1];
		st[2] = ((sAdpcmStereoHeader*) m_decoder->m_compressed)->m_delta[0];
		st[3] = ((sAdpcmStereoHeader*) m_decoder->m_compressed)->m_delta[1];
		m_decoder->m_decoded[2] = ((sAdpcmStereoHeader*) m_decoder->m_compressed)->m_sample1[0];
		m_decoder->m_decoded[3] = ((sAdpcmStereoHeader*) m_decoder->m_compressed)->m_sample1[1];
		m_decoder->m_decoded[0] = ((sAdpcmStereoHeader*) m_decoder->m_compressed)->m_sample2[0];
		m_decoder->m_decoded[1] = ((sAdpcmStereoHeader*) m_decoder->m_compressed)->m_sample2[1];
		header = sizeof(sAdpcmStereoHeader);
	}

	if (st[2] & 0x8000) {
		st[2] -= 0x10000;
	}

	if (st[3] & 0x8000) {
		st[3] -= 0x10000;
	}

	bytes -= header;
	unsigned char* src = m_decoder->m_compressed + header;
	short* p = m_decoder->m_decoded + m_channels * 2;
	// split every code byte into two samples, one per 32-bit word (original hand-written asm)
	__asm {
		mov ebx, src
		mov edi, p
		mov ecx, bytes
		sub edi, 4
	split:
		movzx eax, byte ptr [ebx]
		inc ebx
		add edi, 4
		mov edx, eax
		shr eax, 4
		and edx, 0xf
		shl edx, 0x10
		or eax, edx
		dec ecx
		mov [edi], eax
		jne split
	}

	for (int n = m_channels * 2; n < count; p++, n++) {
		int idx = n & mask;
		int nibble = *p;
		int delta = st[idx + 2];
		int step = (g_adpcmAdapt[nibble] * delta) >> 8;
		st[idx + 2] = step;
		if (step < 0x10) {
			st[idx + 2] = 0x10;
		}

		if (nibble & 8) {
			nibble -= 0x10;
		}

		int s1 = p[back];
		int s2 = p[back2];
		int value = ((s2 * g_adpcmCoef2[st[idx]] + s1 * g_adpcmCoef1[st[idx]]) >> 8) + delta * nibble;
		if (value > 0x7fff) {
			value = 0x7fff;
		}
		else if (value < -0x8000) {
			value = -0x8000;
		}

		*p = (short) value;
	}

	m_decoder->m_blocks++;
	m_decoder->m_samplesDecoded += count;
	m_decoder->m_samplesInBlock = count;
}

// FUNCTION: LEGORACERS2 0x4f1fa0
int cWavStream::ReadSamples(short* p_dst, int p_count)
{
	int done = 0;

	while (done < p_count) {
		if (m_decoder->m_samplesDecoded >= m_totalSamples) {
			if (!m_loop) {
				FUN_005033c0(p_dst + done, (p_count - done) * 2);
				return done;
			}

			Rewind();
		}

		if (m_decoder->m_readPos == 0) {
			DecodeBlock();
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
int cWavStream::ReadBytes(void* p_buffer, DWORD p_size)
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
void cWavStream::SkipBytes(int p_count)
{
	SetFilePointer(m_file, p_count, 0, FILE_CURRENT);
	m_filePos += p_count;
}
