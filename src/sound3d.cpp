#include "sound3d.h"

#include "maths.h"
#include "objectaccess.h"
#include "soundmanager.h"
#include "stubs.h"

#include <dsound.h>
#include <string.h>

// DirectSound 3D sound driver (0x4ef910 - 0x4f04c0). The unit starts with the maths.h initialiser
// (0x4ef910 thunk, 0x4ef920 initialiser). The functions at 0x4efd30, 0x4efdd0, 0x4efe40, 0x4f0e60,
// 0x4f0ed0, 0x4f0f20, 0x4f0fb0 in the vtable are shared with the other drivers.

// IID_IDirectSound3DBuffer
// GLOBAL: LEGORACERS2 0x5382d8
static const GUID g_iidSound3DBuffer = {0x279afa86, 0x4981, 0x11ce, {0xa5, 0x21, 0x00, 0x20, 0xaf, 0x0b, 0xe5, 0x60}};

// IID_IDirectSound3DListener
// GLOBAL: LEGORACERS2 0x5382e8
static const GUID g_iidSound3DListener = {0x279afa84, 0x4981, 0x11ce, {0xa5, 0x21, 0x00, 0x20, 0xaf, 0x0b, 0xe5, 0x60}};

// DS3DALG_NO_VIRTUALIZATION
// GLOBAL: LEGORACERS2 0x5382b8
static const GUID g_dsAlgorithm = {0xc241333f, 0x1c1b, 0x11d2, {0x94, 0xf5, 0x00, 0xc0, 0x4f, 0xc2, 0x8a, 0xca}};

// FUNCTION: LEGORACERS2 0x4ef930
cSound3D::cSound3D(HWND p_hwnd)
{
	m_unk0x10 = 0;
	m_listener = 0;
	m_unk0x18 = 0;
	m_unk0x20 = 0;
	m_unk0x1c = 0;
	m_primary = 0;
	m_ok = 0;
	m_ds = 0;
	cSound3D::Init(p_hwnd);
}

// SYNTHETIC: LEGORACERS2 0x4ef970
// cSound3D::`scalar deleting destructor'

// FUNCTION: LEGORACERS2 0x4ef990
cSound3D::~cSound3D()
{
	cSound3D::Shutdown();
}

// SYNTHETIC: LEGORACERS2 0x4ef9b0
// cSoundDevice::`scalar deleting destructor'

// FUNCTION: LEGORACERS2 0x4ef9d0
void cSound3D::Init(HWND p_hwnd)
{
	IDirectSound8** ds = &m_ds;

	if (DirectSoundCreate8(0, ds, 0) >= 0) {
		if ((*ds)->SetCooperativeLevel(p_hwnd, DSSCL_PRIORITY)) {
			(*ds)->Release();
			return;
		}

		DSBUFFERDESC desc;
		memset(&desc, 0, sizeof(desc));
		desc.dwBufferBytes = 0;
		desc.lpwfxFormat = 0;
		desc.dwSize = sizeof(desc);
		desc.dwFlags = DSBCAPS_PRIMARYBUFFER | DSBCAPS_CTRL3D;
		LPDIRECTSOUNDBUFFER* primary = &m_primary;

		if ((*ds)->CreateSoundBuffer(&desc, primary, 0)) {
			(*ds)->Release();
			return;
		}

		int result = (*primary)->QueryInterface(g_iidSound3DListener, (void**) &m_listener);

		if (result) {
			FUN_005032f0(result, "DS3d listener creation");
			(*ds)->Release();
			return;
		}

		LPDIRECTSOUND3DLISTENER* listener = &m_listener;
		(*listener)->SetDopplerFactor(0.75f, DS3D_DEFERRED);
		m_ok = 1;
	}
}

// FUNCTION: LEGORACERS2 0x4efab0
void cSound3D::Shutdown()
{
	if (m_primary) {
		IUnknown* unk = m_unk0x18;
		if (unk) {
			unk->Release();
		}

		unk = m_listener;
		if (unk) {
			unk->Release();
		}

		unk = m_unk0x20;
		if (unk) {
			unk->Release();
		}

		unk = m_unk0x1c;
		if (unk) {
			unk->Release();
		}

		m_primary->Release();
		m_primary = 0;
	}

	if (m_ds) {
		m_ds->Release();
		m_ds = 0;
	}
}

// FUNCTION: LEGORACERS2 0x4efb20
IDirectSoundBuffer* cSound3D::CreateBuffer(void* p_wav, int p_unused)
{
	WAVEFORMATEX* format;
	char* data;
	int length;
	void* ptr1;
	DWORD bytes1;
	void* ptr2;
	DWORD bytes2;
	int copied1;
	int copied2;
	int bits;
	LPDIRECTSOUNDBUFFER buffer;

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
		desc.dwBufferBytes = length;
		desc.dwSize = sizeof(desc);
		desc.dwFlags = DSBCAPS_CTRL3D | DSBCAPS_CTRLVOLUME | DSBCAPS_CTRLFREQUENCY | DSBCAPS_LOCDEFER;
		desc.lpwfxFormat = format;
		desc.guid3DAlgorithm = g_dsAlgorithm;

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

			if (buffer->Unlock(ptr1, copied1, ptr2, copied2)) {
				buffer->Release();
			}
			else {
				return buffer;
			}
		}
	}

	return 0;
}

// FUNCTION: LEGORACERS2 0x4efd30 FOLDED
void cSound3D::DestroyBuffer(IDirectSoundBuffer** p_buf)
{
	if (*p_buf) {
		StopBuffer(*p_buf);
		(*p_buf)->Release();
		*p_buf = 0;
	}
}

// FUNCTION: LEGORACERS2 0x4efd60
void cSound3D::ReleaseSound(cSoundInstance* p_sound)
{
	cSoundInstance* voice = p_sound;

	if (voice->m_buffer) {
		StopBuffer(voice->m_buffer);

		if (voice->m_unk0xc8) {
			((IUnknown*) voice->m_unk0xc8)->Release();
			voice->m_unk0xc8 = 0;
		}

		if (voice->m_unk0xc4) {
			((IUnknown*) voice->m_unk0xc4)->Release();
			voice->m_unk0xc4 = 0;
		}

		voice->m_buffer->Release();
		voice->m_buffer = 0;
	}
}

// cSoundDevice members (sounddevice.h) are defined in the unit that holds their one surviving copy in the
// original: 0x4efdd0 / 0x4efe40 here, 0x4f0690 in soundstereo.cpp, 0x4f0c50..0x4f0fb0 in soundmono.cpp.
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

// FUNCTION: LEGORACERS2 0x4efe80
int cSound3D::SetFrequency(IDirectSoundBuffer* p_buffer, int p_frequency)
{
	int result = 1;

	if (!p_buffer) {
		return 0;
	}

	if (p_frequency < 100) {
		p_frequency = 100;
	}
	else if (p_frequency > 100000) {
		p_frequency = 100000;
	}

	if (p_buffer->SetFrequency(p_frequency)) {
		Fatal("DXS_SetBufferFrequency:IDirectSoundBuffer_SetFrequency, frequency=%d", p_frequency);
		result = 0;
	}

	return result;
}

// GLOBAL: LEGORACERS2 0x6e47e8
static cPS2SoundInterface* s_updateManager;

// The 3D voices use a steeper curve than the mono / stereo ones (10, not 4: orig 0x4f02b9 fmul [0x52f3e4]).
static inline long VolumeToDb(float p_volume)
{
	float level = FUN_00503340(p_volume);
	return (long) ((level * 10.0f - 10.0f) * 1000.0f);
}

// FUNCTION: LEGORACERS2 0x4efee0
void cSound3D::Update(cSoundInstance* p_sound)
{
	IDirectSoundBuffer* buffer = p_sound->m_buffer;
	if (!buffer) {
		return;
	}

	if (!s_updateManager) {
		s_updateManager = FUN_004af2f0(1);
	}

	if (!p_sound->m_unk0xc4) {
		FUN_004f02f0(p_sound);
	}

	IDirectSound3DBuffer* buf3d = (IDirectSound3DBuffer*) p_sound->m_unk0xc4;
	// One pointer for the nearest listener and the manager's first listener (orig: one stack slot,
	// cleared before the branch).
	cSoundUnk0x34* listener = 0;
	{ // match-only (deep6-a scope rule, plausible): pos and the listener vectors are scoped to the 3D placement, not buf3d's definition
		Vector pos;

		if (p_sound->m_flags & 0x80) {
			if (!buf3d) {
				return;
			}

			if (!p_sound->m_unk0x48) {
				pos = p_sound->m_unk0x10;
			}
			else if (FUN_004f11c0(p_sound->m_owner)) {
				FUN_004f11e0(p_sound->m_owner, &pos);
			}
			else {
				pos = p_sound->m_unk0x10;
			}

			s_updateManager->FUN_004b0ed0(&pos, (sSoundListener**) &listener);

			if (listener) {
				if (!listener->m_unk0x08) {
					Vector listenerPos;
					buf3d->SetPosition(pos.m_x, pos.m_y, pos.m_z, DS3D_DEFERRED);
					FUN_004f11e0(listener->m_unk0x24, &listenerPos);
					pos.m_x = pos.m_x - listenerPos.m_x;
					pos.m_y = pos.m_y - listenerPos.m_y;
					pos.m_z = pos.m_z - listenerPos.m_z;

					float ratio = (pos.FUN_004af2b0() - p_sound->m_unk0x88) * 0.02f;
					if (ratio > 1.0f) {
						ratio = 1.0f;
					}
					else if (ratio < 0.0f) {
						ratio = 0.0f;
					}

					p_sound->m_unk0xb4 = (1.0f - ratio) * p_sound->m_unk0xb4;
				}
				else {
					Vector mainPos;
					Vector listenerPos;
					FUN_004f11e0(s_updateManager->m_unk0x249fc[0].m_unk0x24, &mainPos);
					FUN_004f11e0(listener->m_unk0x24, &listenerPos);
					pos.m_x = pos.m_x - listenerPos.m_x;
					pos.m_y = pos.m_y - listenerPos.m_y;
					pos.m_z = pos.m_z - listenerPos.m_z;
					pos.m_x = mainPos.m_x + pos.m_x;
					pos.m_y = mainPos.m_y + pos.m_y;
					pos.m_z = mainPos.m_z + pos.m_z;
					buf3d->SetPosition(pos.m_x, pos.m_y, pos.m_z, DS3D_DEFERRED);
					pos.m_x = pos.m_x - mainPos.m_x;
					pos.m_y = pos.m_y - mainPos.m_y;
					pos.m_z = pos.m_z - mainPos.m_z;

					float dist = pos.FUN_004af2b0();
					float range = p_sound->m_unk0x8c + p_sound->m_unk0x88;
					float ratio = (range - dist) / range;
					if (ratio > 1.0f) {
						ratio = 1.0f;
					}
					else if (ratio < 0.0f) {
						ratio = 0.0f;
					}

					p_sound->m_unk0xb4 = ratio * p_sound->m_unk0xb4;
				}

				if (!p_sound->m_unk0x48) {
					pos = p_sound->m_pos;
					buf3d->SetVelocity(pos.m_x, pos.m_y, pos.m_z, DS3D_DEFERRED);
				}
				else if (FUN_004f11c0(p_sound->m_owner)) {
					if (p_sound->m_flags & 0x40) {
						FUN_004f1240(p_sound->m_owner, &pos);
						buf3d->SetVelocity(pos.m_x, pos.m_y, pos.m_z, DS3D_DEFERRED);
					}
					else {
						listener = &s_updateManager->m_unk0x249fc[0];
						if (listener && listener->m_unk0x00) {
							FUN_004f1240(listener->m_unk0x24, &pos);
							buf3d->SetVelocity(pos.m_x, pos.m_y, pos.m_z, DS3D_DEFERRED);
						}
					}
				}
			}
		}
		else {
			if (!buf3d) {
				return;
			}

			listener = &s_updateManager->m_unk0x249fc[0];
			if (listener && listener->m_unk0x00) {
				Vector mainPos;
				FUN_004f11e0(listener->m_unk0x24, &mainPos);
				buf3d->SetPosition(mainPos.m_x, mainPos.m_y, mainPos.m_z, DS3D_DEFERRED);
				FUN_004f1240(listener->m_unk0x24, &mainPos);
				buf3d->SetVelocity(mainPos.m_x, mainPos.m_y, mainPos.m_z, DS3D_DEFERRED);
			}
		}
	}
	buffer->SetVolume(VolumeToDb(s_updateManager->m_unk0x28 * p_sound->m_unk0xb4 * p_sound->m_pan));
}

// FUNCTION: LEGORACERS2 0x4f02f0
void cSound3D::FUN_004f02f0(cSoundInstance* p_voice)
{
	if (p_voice->m_owner) {
		IDirectSound3DBuffer** buf3d = (IDirectSound3DBuffer**) &p_voice->m_unk0xc4;

		if (!p_voice->m_buffer->QueryInterface(g_iidSound3DBuffer, (void**) buf3d)) {
			if ((p_voice->m_unk0x8c > p_voice->m_unk0x88) || (p_voice->m_unk0x88 < 0.0f) || (p_voice->m_unk0x8c < 0.0f)) {
				MyPrintf("Sound Distance weirdness: min %f 	max %f OBJECT %s", (double) p_voice->m_unk0x8c, (double) p_voice->m_unk0x88, p_voice->m_ownerName.m_name);
			}

			(*buf3d)->SetMinDistance(p_voice->m_unk0x8c, DS3D_DEFERRED);
			(*buf3d)->SetMaxDistance(p_voice->m_unk0x88, DS3D_DEFERRED);
		}
	}
}

// GLOBAL: LEGORACERS2 0x6e47ec
static cPS2SoundInterface* s_soundManager;

// FUNCTION: LEGORACERS2 0x4f03b0
void cSound3D::VTable0x1c()
{
	if (!s_soundManager) {
		s_soundManager = FUN_004af2f0(1);
	}

	if (s_soundManager->FUN_004b0f90()) {
		cObject** object = (cObject**) &s_soundManager->m_unk0x249fc[0].m_unk0x24;
		Vector front;
		Vector top;
		Vector side;

		FUN_004f11e0(*object, &front);
		LPDIRECTSOUND3DLISTENER listener = m_listener;

		if (listener) {
			listener->SetPosition(front.m_x, front.m_y, front.m_z, DS3D_DEFERRED);
			FUN_004f1240(*object, &front);
			m_listener->SetVelocity(front.m_x, front.m_y, front.m_z, DS3D_DEFERRED);
			FUN_004f1270(*object, &side, &top, &front);
			m_listener->SetOrientation(front.m_x, front.m_y, front.m_z, top.m_x, top.m_y, top.m_z, DS3D_DEFERRED);
			listener = m_listener;
			int result = listener->CommitDeferredSettings();

			if (result) {
				FUN_005032f0(result, "DS3D Get3dbufint failed");
				Fatal("commit deferred failed");
			}
		}
	}
}
