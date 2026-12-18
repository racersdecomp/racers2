#include "maths.h"
#include "commentaryplayer.h"
#include "soundmanager.h"

// LIBRARY: LEGORACERS2 0x51b1a2
// _exit

#include <stdlib.h>
#include <string.h>

// Speech commentary player (0x4f20f0 - 0x4f2fb0): an Ogg Vorbis file read in 0x1000-byte chunks
// through a small table of async file reads and decoded into a streaming DirectSound buffer.

// SIZE 0x30
struct sAsyncRead {
	int m_active;        // 0x00
	int m_pending;       // 0x04 an overlapped read was issued
	HANDLE m_file;       // 0x08
	DWORD m_size;        // 0x0c bytes requested
	DWORD m_done;        // 0x10 bytes transferred
	char* m_buffer;      // 0x14
	char* m_dest;        // 0x18
	OVERLAPPED m_overlapped; // 0x1c
};

// The name's .bss hash bucket must precede DOUBLE_PI's, so renaming this moves data.
// GLOBAL: LEGORACERS2 0x6e4810
sAsyncRead g_asyncReadTable[32];


// UNSURE-NAME
// GLOBAL: LEGORACERS2 0x6e4e14
int g_commentaryCount;

// GLOBAL: LEGORACERS2 0x54b728
unsigned int g_commentaryWriteCursor = 0x1000; // IDirectSoundBuffer::Lock offset of the next write. UNSURE-NAME

// An int set to 1 that nothing reads, after the write cursor in .data (this unit or network.cpp's first
// variable; the layout cannot tell). UNSURE-NAME
// GLOBAL: LEGORACERS2 0x54b72c
int g_unk0x54b72c = 1;

// FUNCTION: LEGORACERS2 0x4f2110
cCommentaryPlayer::cCommentaryPlayer(int p_file, LPDIRECTSOUND p_dsound, int p_rate, int p_channels)
{
	m_clipActive = 0;
	m_clipOffset = 0;
	m_clipLength = 0;
	m_decoderReady = 0;
	m_buffer = 0;
	m_endReached = 0;
	m_playing = 0;
	m_maxSamplesPerPass = 0x1000;
	m_file = CreateFileA((LPCSTR) p_file, GENERIC_READ, 0, NULL, OPEN_EXISTING, 0x8000080, NULL);
	if (m_file == INVALID_HANDLE_VALUE) {
		__asm int 3
		return;
	}

	m_filePos = 0;
	WAVEFORMATEX format;
	memset(&format, 0, sizeof(format));
	format.wFormatTag = WAVE_FORMAT_PCM;
	format.nChannels = (WORD) p_channels;
	format.cbSize = 0;
	format.nSamplesPerSec = p_rate;
	format.wBitsPerSample = 16;
	format.nBlockAlign = (WORD) (p_channels * 2);
	format.nAvgBytesPerSec = format.nBlockAlign * p_rate;

	DSBUFFERDESC desc;
	memset(&desc, 0, sizeof(desc));
	desc.dwSize = sizeof(desc);
	desc.dwFlags = 0x10080;
	desc.dwBufferBytes = 0x5622;
	desc.lpwfxFormat = &format;
	if (p_dsound->CreateSoundBuffer(&desc, &m_buffer, NULL) != DS_OK) {
		__asm int 3
	}

	void* ptr = NULL;
	DWORD size = 0;
	if (m_buffer->Lock(0, 0, &ptr, &size, NULL, NULL, DSBLOCK_ENTIREBUFFER) == DS_OK) {
		memset(ptr, 0, size);
		m_buffer->Unlock(ptr, size, NULL, 0);
	}
}

// FUNCTION: LEGORACERS2 0x4f2250
cCommentaryPlayer::~cCommentaryPlayer()
{
	Stop();
	m_buffer->Release();
	CloseHandle(m_file);
}

// FUNCTION: LEGORACERS2 0x4f2270
void cCommentaryPlayer::FillBuffer()
{
	if (m_decoderReady) {
		DWORD write = 0;
		DWORD play = 0;
		m_buffer->GetCurrentPosition(&play, &write);
		unsigned int start = g_commentaryWriteCursor;
		unsigned int end = start + 0x2000;
		if ((play <= start || end <= play) && (start <= play || end <= 0x5622 || end - 0x5622 <= play)) {
			char* staging = &m_staging[0];
			int decoded = Decode(staging, 0x2000);
			if (decoded <= 0 || !m_clipActive) {
				DWORD* clear = (DWORD*) staging;
				for (int n = 0x800; n != 0; n--) {
					*clear++ = 0;
				}
				m_endReached = 1;
				void* ptr1;
				DWORD size1;
				void* ptr2;
				DWORD size2;
				if (m_buffer->Lock(g_commentaryWriteCursor, 0x2000, &ptr1, &size1, &ptr2, &size2, 0) == DS_OK) {
					CopyBytes(ptr1, staging, size1);
					g_commentaryWriteCursor += size1;
					if (size2) {
						CopyBytes(ptr2, &m_staging[size1], size2);
						g_commentaryWriteCursor = size2;
					}
					m_buffer->Unlock(ptr1, size1, ptr2, size2);
				}
				if (g_commentaryWriteCursor >= 0x5622) {
					g_commentaryWriteCursor = 0;
				}
				m_clipActive = 0;
			}
			else {
				void* ptr1;
				DWORD size1;
				void* ptr2;
				DWORD size2;
				if (m_buffer->Lock(g_commentaryWriteCursor, decoded, &ptr1, &size1, &ptr2, &size2, 0) == DS_OK) {
					CopyBytes(ptr1, staging, size1);
					g_commentaryWriteCursor += size1;
					if (size2) {
						CopyBytes(ptr2, &m_staging[size1], size2);
						g_commentaryWriteCursor = size2;
					}
					m_buffer->Unlock(ptr1, size1, ptr2, size2);
				}
				else {
					__asm int 3
				}
				if (g_commentaryWriteCursor >= 0x5622) {
					g_commentaryWriteCursor = 0;
					return;
				}
			}
		}
	}
}

// FUNCTION: LEGORACERS2 0x4f2450
void cCommentaryPlayer::Play(int p_offset, int p_length)
{
	if (p_length == -1) {
		p_length = GetFileSize(m_file, NULL);
		if (p_length == -1) {
			__asm int 3
		}
	}

	m_clipActive = 1;
	m_endReached = 0;
	m_clipOffset = p_offset;
	m_clipLength = p_length;
	SetFilePointer(m_file, p_offset, NULL, FILE_BEGIN);
	m_filePos = p_offset;
	if (m_decoderReady) {
		ClearDecoder();
	}
	if (!m_decoderReady) {
		ReadHeaders();
	}
	FillBuffer();
	if (m_buffer->Play(0, 0, DSBPLAY_LOOPING)) {
		__asm int 3
	}
	m_playing = 1;
}

// FUNCTION: LEGORACERS2 0x4f24e0
void cCommentaryPlayer::Stop()
{
	m_playing = 0;
	m_buffer->Stop();
	void* ptr = NULL;
	DWORD size = 0;
	if (m_buffer->Lock(0, 0, &ptr, &size, NULL, NULL, DSBLOCK_ENTIREBUFFER) == DS_OK) {
		memset(ptr, 0, size);
		m_buffer->Unlock(ptr, size, NULL, 0);
	}
}

// FUNCTION: LEGORACERS2 0x4f2560
void cCommentaryPlayer::SetVolume(float p_volume)
{
	m_buffer->SetVolume((long) (((p_volume * 4.0f) - 4.0f) * 1000.0f));
}

// FUNCTION: LEGORACERS2 0x4f2590
int cCommentaryPlayer::IsBusy()
{
	return m_clipActive;
}

// FUNCTION: LEGORACERS2 0x4f25a0
int StartRead(HANDLE p_file, int p_unused, void* p_dest, DWORD p_size)
{
	int i;
	sAsyncRead* entry;
	for (i = 0; i < 32; i++) {
		if (!g_asyncReadTable[i].m_active) {
			goto found;
		}
	}
	return -1;

found:
	entry = &g_asyncReadTable[i];
	entry->m_file = p_file;
	entry->m_size = p_size;
	entry->m_dest = (char*) p_dest;
	entry->m_pending = 0;
	if (!p_dest) {
		entry->m_dest = entry->m_buffer;
	}
	entry->m_active = 1;
	if (!ReadFile(p_file, entry->m_buffer, p_size, &entry->m_done, NULL)) {
		return -1;
	}
	return i;
}

// FUNCTION: LEGORACERS2 0x4f2610
int FinishRead(int p_index, DWORD* p_size)
{
	*p_size = 0;
	if (p_index < 0) {
		return 0;
	}

	sAsyncRead* entry = &g_asyncReadTable[p_index];
	if (entry->m_pending == 1) {
		if (!GetOverlappedResult(entry->m_file, &entry->m_overlapped, &entry->m_done, TRUE)) {
			entry->m_active = 0;
			return 0;
		}
	}
	if (entry->m_dest != entry->m_buffer) {
		CopyBytes(entry->m_dest, entry->m_buffer, entry->m_done);
	}
	*p_size = entry->m_done;
	entry->m_active = 0;
	return 1;
}

// FUNCTION: LEGORACERS2 0x4f2690
int CountActiveReads()
{
	int count = 0;
	for (int i = 0; i < 32; i++) {
		if (g_asyncReadTable[i].m_active == 1) {
			count++;
		}
	}
	return count;
}

// FUNCTION: LEGORACERS2 0x4f26b0
int PollFinishedRead(int* p_index)
{
	int i;
	sAsyncRead* entry;
	for (i = *p_index; i < 32; i++) {
		entry = &g_asyncReadTable[i];
		if (entry->m_active == 1) {
			if (entry->m_pending != 1) {
				goto found;
			}
			if (GetOverlappedResult(entry->m_file, &entry->m_overlapped, &entry->m_done, FALSE)) {
				goto found;
			}
			if (GetLastError() != ERROR_IO_PENDING) {
				entry->m_done = 0;
				goto found;
			}
		}
	}
	return 0;

found:
	entry->m_active = 0;
	*p_index = i;
	return 1;
}

// FUNCTION: LEGORACERS2 0x4f2730
sAsyncRead* GetRead(int p_index)
{
	return &g_asyncReadTable[p_index];
}

// FUNCTION: LEGORACERS2 0x4f2740
void cCommentaryPlayer::ReadHeaders()
{
	DWORD bytes;
	ogg_sync_state* sync = &m_sync;
	ogg_sync_init(sync);
	char* buffer = ogg_sync_buffer(sync, 0x1000);
	m_readBuffer = buffer;
	if (!FinishRead(StartRead(m_file, m_filePos, buffer, 0x1000), &bytes)) {
		return;
	}
	m_filePos += bytes;
	ogg_sync_wrote(sync, bytes);
	ogg_page* page = &m_page;
	if (ogg_sync_pageout(sync, page) != 1) {
		if ((unsigned int) bytes < 0x1000) {
			return;
		}
		exit(1);
	}
	ogg_stream_state* stream = &m_stream;
	ogg_stream_init(stream, ogg_page_serialno(page));
	vorbis_info_init(&m_info);
	vorbis_comment_init(&m_comment);
	if (ogg_stream_pagein(stream, page) < 0) {
		exit(1);
	}
	ogg_packet* packet = &m_packet;
	if (ogg_stream_packetout(stream, packet) != 1) {
		exit(1);
	}
	if (vorbis_synthesis_headerin(&m_info, &m_comment, packet) < 0) {
		exit(1);
	}

	int i = 0;
	while (i < 2) {
		while (i < 2) {
			int result = ogg_sync_pageout(&m_sync, &m_page);
			if (result == 0) {
				break;
			}
			if (result == 1) {
				ogg_stream_pagein(&m_stream, &m_page);
				while (i < 2) {
					result = ogg_stream_packetout(&m_stream, packet);
					if (result == 0) {
						break;
					}
					if (result < 0) {
						exit(1);
					}
					vorbis_synthesis_headerin(&m_info, &m_comment, packet);
					i++;
				}
			}
		}
		buffer = ogg_sync_buffer(&m_sync, 0x1000);
		m_readBuffer = buffer;
		if (!FinishRead(StartRead(m_file, m_filePos, buffer, 0x1000), &bytes)) {
			__asm int 3
			return;
		}
		m_filePos += bytes;
		if (bytes == 0 && i < 2) {
			exit(1);
		}
		ogg_sync_wrote(&m_sync, bytes);
	}

	m_maxSamplesPerPass = 0x1000 / m_info.channels;
	vorbis_dsp_state* dsp = &m_dsp;
	vorbis_synthesis_init(dsp, &m_info);
	vorbis_block_init(dsp, &m_block);
	m_decoderReady = 1;
}

// FUNCTION: LEGORACERS2 0x4f2990
void cCommentaryPlayer::ClearDecoder()
{
	m_decoderReady = 0;
	ogg_stream_clear(&m_stream);
	vorbis_block_clear(&m_block);
	vorbis_dsp_clear(&m_dsp);
	vorbis_comment_clear(&m_comment);
	vorbis_info_clear(&m_info);
	ogg_sync_clear(&m_sync);
}

// libvorbis os.h vorbis_ftoi: the product goes through a double, then fistp.
inline int vorbis_ftoi(double p_f)
{
	int i;
	__asm fld p_f
	__asm fistp i
	return i;
}

// Decodes one packet of the stream into p_dest. Sets p_full when p_dest cannot take more: the caller
// then returns at once.
inline void DecodePacket(cCommentaryPlayer* p_this, char* p_dest, int p_size, int& p_done, bool& p_full, float**& pcm, int& ch)
{
	if (vorbis_synthesis(&p_this->m_block, &p_this->m_packet) == 0) {
		vorbis_synthesis_blockin(&p_this->m_dsp, &p_this->m_block);
	}
	int samples = vorbis_synthesis_pcmout(&p_this->m_dsp, NULL);
	if (samples >= p_this->m_maxSamplesPerPass) {
		samples = p_this->m_maxSamplesPerPass;
	}
	if (p_done + samples * p_this->m_info.channels * 2 > p_size) {
		p_full = true;
	}
	while ((samples = vorbis_synthesis_pcmout(&p_this->m_dsp, &pcm)) > 0) {
		if (p_full) {
			return;
		}
		int bout = samples;
		if (bout >= p_this->m_maxSamplesPerPass) {
			bout = p_this->m_maxSamplesPerPass;
		}
		for (ch = 0; ch < p_this->m_info.channels; ch++) {
			float* src = pcm[ch];
			short* out = &p_this->m_pcm[ch];
			for (int n = bout; n > 0; n--) {
				int value = vorbis_ftoi(32767.0f * *src);
				if (value > 0x7fff) {
					value = 0x7fff;
				}
				else if (value < -0x8000) {
					value = -0x8000;
				}
				*out = (short) value;
				src++;
				out += p_this->m_info.channels;
			}
		}
		CopyBytes(p_dest + p_done, p_this->m_pcm, bout * p_this->m_info.channels * 2);
		p_done += bout * p_this->m_info.channels * 2;
		vorbis_synthesis_read(&p_this->m_dsp, bout);
	}
}

// FUNCTION: LEGORACERS2 0x4f29f0
int cCommentaryPlayer::Decode(char* p_dest, int p_size)
{
	int eof = 0;
	int done = 0;
	bool full = false;
	float** pcmA;
	// Both decode loops share one channel counter and pcmB stays inside the page loop: the stack layout
	// depends on it.
	int ch;

	// Packets left in the stream from the previous call come first.
	while (ogg_stream_packetpeek(&m_stream, NULL) == 1) {
		int result = ogg_stream_packetout(&m_stream, &m_packet);
		if (result == 0) {
			break;
		}
		if (result < 0) {
			continue;
		}
		DecodePacket(this, p_dest, p_size, done, full, pcmA, ch);
		if (full) {
			return done;
		}
	}

	// libvorbis decoder_example: pages until the stream ends.
	while (!eof) {
		while (!eof) {
			int result = ogg_sync_pageout(&m_sync, &m_page);
			if (result == 0) {
				break;
			}
			if (result >= 0) {
				ogg_stream_pagein(&m_stream, &m_page);
				while (1) {
					float** pcmB;
					result = ogg_stream_packetout(&m_stream, &m_packet);
					if (result == 0) {
						break;
					}
					if (result < 0) {
						continue;
					}
					DecodePacket(this, p_dest, p_size, done, full, pcmB, ch);
					if (full) {
						return done;
					}
				}
				if (ogg_page_eos(&m_page)) {
					eof = 1;
				}
			}
		}

		if (!eof) {
			// Need more data: keep one 0x1000-byte read in flight and feed the finished ones.
			if (CountActiveReads() < 1) {
				StartRead(m_file, m_filePos, NULL, 0x1000);
			}
			m_filePos += 0x1000;
			int index = 0;
			while (PollFinishedRead(&index) == 1) {
				sAsyncRead* read = GetRead(index);
				int bytes = read->m_done;
				if (bytes == 0) {
					eof = 1;
				}
				else {
					m_readBuffer = ogg_sync_buffer(&m_sync, 0x1000);
					CopyBytes(m_readBuffer, read->m_buffer, read->m_done);
					ogg_sync_wrote(&m_sync, bytes);
				}
			}
		}
	}

	if (done == 0) {
		return -1;
	}
	else {
		return done;
	}
}

// FUNCTION: LEGORACERS2 0x4f2ea0
void cCommentaryPlayer::ReleaseBuffer()
{
	Stop();
	m_buffer->Release();
	m_buffer = 0;
}

// FUNCTION: LEGORACERS2 0x4f2ec0
void cCommentaryPlayer::CreateBuffer(LPDIRECTSOUND p_dsound, int p_rate, int p_channels)
{
	WAVEFORMATEX format;
	memset(&format, 0, sizeof(format));
	format.wBitsPerSample = 16;
	format.cbSize = 0;
	format.nChannels = (WORD) p_channels;
	format.nSamplesPerSec = p_rate;
	format.nBlockAlign = (WORD) (p_channels * 2);
	format.wFormatTag = WAVE_FORMAT_PCM;
	format.nAvgBytesPerSec = format.nBlockAlign * p_rate;

	DSBUFFERDESC desc;
	memset(&desc, 0, sizeof(desc));
	desc.dwSize = sizeof(desc);
	desc.dwFlags = 0x10080;
	desc.dwBufferBytes = 0x5622;
	desc.lpwfxFormat = &format;
	if (p_dsound->CreateSoundBuffer(&desc, &m_buffer, NULL) != DS_OK) {
		__asm int 3
	}

	void* ptr = NULL;
	DWORD size = 0;
	if (m_buffer->Lock(0, 0, &ptr, &size, NULL, NULL, DSBLOCK_ENTIREBUFFER) == DS_OK) {
		memset(ptr, 0, size);
		m_buffer->Unlock(ptr, size, NULL, 0);
	}
	Play(0, -1);
}
