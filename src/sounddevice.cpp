#include "sounddevice.h"

// The functions below are shared by every DirectSound device class (the linker folded the identical
// copies in the individual classes, so only one address is left). They are written here as members of
// the common base class.

// FUNCTION: LEGORACERS2 0x4efdd0
int cSoundDevice::VTable0x20(void* p_wav, int p_unused)
{
	WAVEFORMATEX* format = 0;
	char* data = 0;
	int length = 0;

	if (FUN_00502fc0(p_wav, &format, (void**) &data, &length, 0) && format && data && length > 0) {
		return format->nSamplesPerSec;
	}

	return 0;
}

// FUNCTION: LEGORACERS2 0x4efe40
int cSoundDevice::StopBuffer(IDirectSoundBuffer* p_buf)
{
	if (!p_buf) {
		return 0;
	}

	if (cSoundDevice::IsPlaying(p_buf)) {
		if (p_buf->Stop()) {
			return 0;
		}
	}

	return 1;
}

// FUNCTION: LEGORACERS2 0x4f0690
void cSoundDevice::Shutdown()
{
	if (m_primary) {
		m_primary->Release();
		m_primary = 0;
	}

	if (m_ds) {
		m_ds->Release();
		m_ds = 0;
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

// SYNTHETIC: LEGORACERS2 0x4ef9b0
// cSoundDevice::`scalar deleting destructor'
