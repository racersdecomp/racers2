#include "soundmono.h"

#include <math.h>

#include "maths.h"
#include "objectaccess.h"

// 0x4f0a80 jmp thunk and 0x4f0a90 initialiser for DOUBLE_PI (0x6e47fc): see maths.h

// GLOBAL: LEGORACERS2 0x6e4800
static cUnk0x4af2f0* s_sound;

static inline long VolumeToDb(float p_volume)
{
	return (long) ((FUN_00503340(p_volume) * 4.0f - 4.0f) * 1000.0f);
}

// GLOBAL: LEGORACERS2 0x537048
static const float s_unk0x537048 = 200.0f;

// FUNCTION: LEGORACERS2 0x4f0aa0
cSoundMono::cSoundMono(HWND p_hwnd)
{
	m_ok = 0;
	m_primary = 0;
	m_ds = 0;
	Init(p_hwnd);
}

// SYNTHETIC: LEGORACERS2 0x4f0ad0
// cSoundMono::`scalar deleting destructor'

// FUNCTION: LEGORACERS2 0x4f0af0
cSoundMono::~cSoundMono()
{
	Shutdown();
}

// FUNCTION: LEGORACERS2 0x4f0b10
void cSoundMono::Init(HWND p_hwnd)
{
	IDirectSound8** ds = &m_ds;

	if (!DirectSoundCreate8(0, ds, 0)) {
		if ((*ds)->SetCooperativeLevel(p_hwnd, DSSCL_PRIORITY)) {
			(*ds)->Release();
			return;
		}

		DSBUFFERDESC desc;
		memset(&desc, 0, sizeof(desc));
		desc.dwBufferBytes = 0;
		desc.lpwfxFormat = 0;
		desc.dwSize = sizeof(desc);
		desc.dwFlags = DSBCAPS_PRIMARYBUFFER;
		IDirectSoundBuffer** primary = &m_primary;

		if ((*ds)->CreateSoundBuffer(&desc, primary, 0)) {
			(*ds)->Release();
			return;
		}

		WAVEFORMATEX format;
		memset(&format, 0, sizeof(format));
		format.wFormatTag = WAVE_FORMAT_PCM;
		format.nChannels = 1;
		format.nSamplesPerSec = 22100;
		format.wBitsPerSample = 16;
		format.cbSize = 0;
		format.nBlockAlign = 2;
		format.nAvgBytesPerSec = 44200;

		if ((*primary)->SetFormat(&format)) {
			(*primary)->Release();
			(*ds)->Release();
			return;
		}

		if ((*primary)->Release()) {
			(*ds)->Release();
			return;
		}

		*primary = 0;
		m_ok = 1;
	}
}

// FUNCTION: LEGORACERS2 0x4f0c50
IDirectSoundBuffer* cSoundDevice::CreateBuffer(void* p_wav, int p_unused)
{
	WAVEFORMATEX* format;
	char* data;
	int length;
	int bits;
	void* ptr1;
	DWORD bytes1;
	void* ptr2;
	DWORD bytes2;
	int copied1;
	int copied2;
	IDirectSoundBuffer* buffer;

	ptr1 = 0;
	bytes1 = 0;
	copied1 = 0;
	ptr2 = 0;
	bytes2 = 0;
	copied2 = 0;
	format = 0;
	data = 0;
	length = 0;
	bits = 0;

	if (m_ds && FUN_00502fc0(p_wav, &format, (void**) &data, &length, &bits) && format && data && length > 0) {
		DSBUFFERDESC desc;
		memset(&desc, 0, sizeof(desc));
		desc.dwSize = sizeof(desc);
		desc.dwFlags = DSBCAPS_CTRLPAN | DSBCAPS_CTRLVOLUME | DSBCAPS_CTRLFREQUENCY;
		desc.dwBufferBytes = length;
		desc.lpwfxFormat = format;

		if (!m_ds->CreateSoundBuffer(&desc, &buffer, 0)) {
			if (buffer->Lock(0, length, &ptr1, &bytes1, &ptr2, &bytes2, DSBLOCK_ENTIREBUFFER)) {
				buffer->Release();
				return 0;
			}

			if ((int) bytes1 > length) {
				bytes1 = length;
			}

			if (ptr1 && (int) bytes1 > 0) {
				FUN_00502f40(ptr1, data, bytes1, bits);
				length -= bytes1;
				data += bytes1;
				copied1 = bytes1;
			}

			if ((int) bytes2 > length) {
				bytes2 = length;
			}

			if (ptr2 && (int) bytes2 > 0) {
				FUN_00502f40(ptr2, data, bytes2, bits);
				length -= bytes2;
				data += bytes2;
				copied2 = bytes2;
			}

			if (!buffer->Unlock(ptr1, copied1, ptr2, copied2)) {
				return buffer;
			}

			buffer->Release();
		}
	}

	return 0;
}

// FUNCTION: LEGORACERS2 0x4f0e30
void cSoundMono::DestroyBuffer(IDirectSoundBuffer** p_buf)
{
	if (*p_buf) {
		cSoundDevice::StopBuffer(*p_buf);
		(*p_buf)->Release();
		*p_buf = 0;
	}
}

// FUNCTION: LEGORACERS2 0x4f0e60
IDirectSoundBuffer* cSoundDevice::DuplicateBuffer(IDirectSoundBuffer* p_buf)
{
	if (!p_buf) {
		return 0;
	}

	IDirectSoundBuffer* duplicate;
	if (m_ds->DuplicateSoundBuffer(p_buf, &duplicate)) {
		return 0;
	}

	m_ds->Compact();
	return duplicate;
}

// FUNCTION: LEGORACERS2 0x4f0ea0
void cSoundMono::ReleaseSound(cSoundInstance* p_sound)
{
	if (p_sound->m_buffer) {
		StopBuffer(p_sound->m_buffer);
		p_sound->m_buffer->Release();
		p_sound->m_buffer = 0;
	}
}

// FUNCTION: LEGORACERS2 0x4f0ed0
int cSoundDevice::Play(IDirectSoundBuffer* p_buf, int p_loop)
{
	if (!p_buf) {
		return 0;
	}

	if (!cSoundDevice::IsPlaying(p_buf)) {
		if (p_buf->Play(0, 0, p_loop != 0)) {
			return 0;
		}
	}

	return 1;
}

// FUNCTION: LEGORACERS2 0x4f0f20
int cSoundDevice::IsPlaying(IDirectSoundBuffer* p_buf)
{
	DWORD status;

	if (!p_buf) {
		return 0;
	}

	if (p_buf->GetStatus(&status)) {
		return 0;
	}

	return status & DSBSTATUS_PLAYING;
}

// FUNCTION: LEGORACERS2 0x4f0f50
int cSoundDevice::SetFrequency(IDirectSoundBuffer* p_buf, int p_freq)
{
	int result = 1;

	if (!p_buf) {
		return 0;
	}

	if (p_freq < 100) {
		p_freq = 100;
	}
	else if (p_freq > 100000) {
		p_freq = 100000;
	}

	DWORD current;
	if (p_buf->GetFrequency(&current) || (int) current != p_freq) {
		if (p_buf->SetFrequency(p_freq)) {
			result = 0;
		}
	}

	return result;
}

// FUNCTION: LEGORACERS2 0x4f0fb0
int cSoundDevice::Rewind(IDirectSoundBuffer* p_buf)
{
	if (!p_buf) {
		return 0;
	}

	return p_buf->SetCurrentPosition(0) == 0;
}

// FUNCTION: LEGORACERS2 0x4f0fd0
void cSoundMono::Update(cSoundInstance* p_sound)
{
	IDirectSoundBuffer* buffer = p_sound->m_buffer;

	if (buffer) {
		if (!s_sound) {
			s_sound = FUN_004af2f0(1);
		}

		if (p_sound->m_unk0x40 == 1) {
			buffer->SetVolume(-8000);
			return;
		}

		if (p_sound->m_flags & 0x80) {
			Vector pos;

			if (!p_sound->m_unk0x48) {
				pos = p_sound->m_unk0x10;
			}
			else if (FUN_004f11c0(p_sound->m_owner)) {
				FUN_004f11e0(p_sound->m_owner, &pos);
			}
			else {
				pos = p_sound->m_unk0x10;
			}

			sSoundListener* listener = 0;
			s_sound->FUN_004b0ed0(&pos, &listener);

			Vector listenerPos;
			if (listener) {
				FUN_004f11e0(listener->m_object, &listenerPos);
			}

			pos.m_x = pos.m_x - listenerPos.m_x;
			pos.m_y = pos.m_y - listenerPos.m_y;
			pos.m_z = pos.m_z - listenerPos.m_z;

			float ratio = (s_unk0x537048 - pos.FUN_004af2b0()) * 0.005f;

			if (ratio > 1.0f) {
				ratio = 1.0f;
			}
			else if (ratio < 0.0f) {
				ratio = 0.0f;
			}

			float volume = s_sound->m_unk0x28 * p_sound->m_unk0xb4 * p_sound->m_pan * ratio;
			long db = VolumeToDb(volume);
			buffer->SetVolume(db);
		}
		else {
			long db = VolumeToDb(s_sound->m_unk0x28 * p_sound->m_pan);
			buffer->SetVolume(db);
		}
	}
}
