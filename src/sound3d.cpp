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

// FUNCTION: LEGORACERS2 0x4ef970
// scalar deleting destructor

// FUNCTION: LEGORACERS2 0x4ef990
cSound3D::~cSound3D()
{
	cSound3D::Shutdown();
}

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
		FUN_004ab2a0("DXS_SetBufferFrequency:IDirectSoundBuffer_SetFrequency, frequency=%d", p_frequency);
		result = 0;
	}

	return result;
}

// STUB: LEGORACERS2 0x4efee0
void cSound3D::Update(cSoundInstance* p_sound)
{
}

// FUNCTION: LEGORACERS2 0x4f02f0
void cSound3D::FUN_004f02f0(cSoundInstance* p_voice)
{
	if (p_voice->m_owner) {
		IDirectSound3DBuffer** buf3d = (IDirectSound3DBuffer**) &p_voice->m_unk0xc4;

		if (!p_voice->m_buffer->QueryInterface(g_iidSound3DBuffer, (void**) buf3d)) {
			if ((p_voice->m_unk0x8c > p_voice->m_unk0x88) || (p_voice->m_unk0x88 < 0.0f) || (p_voice->m_unk0x8c < 0.0f)) {
				FUN_004ab3b0("Sound Distance weirdness: min %f 	max %f OBJECT %s", (double) p_voice->m_unk0x8c, (double) p_voice->m_unk0x88, p_voice->m_ownerName.m_name);
			}

			(*buf3d)->SetMinDistance(p_voice->m_unk0x8c, DS3D_DEFERRED);
			(*buf3d)->SetMaxDistance(p_voice->m_unk0x88, DS3D_DEFERRED);
		}
	}
}

// GLOBAL: LEGORACERS2 0x6e47ec
static cSoundManager* s_soundManager;

// FUNCTION: LEGORACERS2 0x4f03b0
void cSound3D::VTable0x1c()
{
	if (!s_soundManager) {
		s_soundManager = FUN_004af2f0(1);
	}

	if (s_soundManager->FUN_004b0f90()) {
		cObject** object = (cObject**) &s_soundManager->m_unk0x249fc[0].m_unk0x24;
		sVec3 front;
		sVec3 top;
		sVec3 side;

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
				FUN_004ab2a0("commit deferred failed");
			}
		}
	}
}
