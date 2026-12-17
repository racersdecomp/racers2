#include "soundstereo.h"

#include <math.h>

#include "maths.h"
#include "objectaccess.h"

// 0x4f04c0 jmp thunk and 0x4f04d0 initialiser for DOUBLE_PI (0x6e47f0): see maths.h

// FUNCTION: LEGORACERS2 0x4efd30 FOLDED
void cSoundStereo::DestroyBuffer(IDirectSoundBuffer** p_buf)
{
	if (*p_buf) {
		StopBuffer(*p_buf);
		(*p_buf)->Release();
		*p_buf = 0;
	}
}

// GLOBAL: LEGORACERS2 0x6e47f4
static cPS2SoundInterface* s_sound;

// UNSURE-NAME
// GLOBAL: LEGORACERS2 0x6e47f8
static float s_volumeScale;

// original hand-written asm: the dot product with the sum started from s_volumeScale (0x4f0730's three dots;
// the pointer parameters and the result live in the caller's frame, which is why 0x4f0730 has an ebp frame).
static inline float Dot(const Vector* p_a, const Vector* p_b)
{
	float r;
	__asm {
		mov ecx, p_a
		mov edx, p_b
		fld s_volumeScale
		fld dword ptr [ecx]
		fmul dword ptr [edx]
		fld dword ptr [ecx + 4]
		fmul dword ptr [edx + 4]
		fxch st(1)
		faddp st(2), st
		fld dword ptr [ecx + 8]
		fmul dword ptr [edx + 8]
		fxch st(1)
		faddp st(2), st
		faddp st(1), st
		fstp r
	}
	return r;
}

// FUNCTION: LEGORACERS2 0x4f04e0
cSoundStereo::cSoundStereo(HWND p_hwnd)
{
	m_ok = 0;
	m_primary = 0;
	m_ds = 0;
	Init(p_hwnd);
}

// SYNTHETIC: LEGORACERS2 0x4f0510
// cSoundStereo::`scalar deleting destructor'

// FUNCTION: LEGORACERS2 0x4f0530
cSoundStereo::~cSoundStereo()
{
	Shutdown();
}

// FUNCTION: LEGORACERS2 0x4f0550
void cSoundStereo::Init(HWND p_hwnd)
{
	IDirectSound8** ds = &m_ds;

	if (DirectSoundCreate8(0, ds, 0)) {
		*ds = 0;
		return;
	}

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
	format.nChannels = 2;
	format.nSamplesPerSec = 22100;
	format.wBitsPerSample = 16;
	format.cbSize = 0;
	format.nBlockAlign = 4;
	format.nAvgBytesPerSec = 88400;

	if ((*primary)->SetFormat(&format)) {
		(*primary)->Release();
		(*ds)->Release();
		return;
	}

	if ((*primary)->Release()) {
		(*ds)->Release();
		return;
	}

	m_ok = 1;
	*primary = 0;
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

// FUNCTION: LEGORACERS2 0x4f06c0
void cSoundStereo::ReleaseSound(cSoundInstance* p_sound)
{
	if (p_sound->m_buffer) {
		cSoundStereo::StopBuffer(p_sound->m_buffer);
		p_sound->m_buffer->Release();
		p_sound->m_buffer = 0;
	}
}

// FUNCTION: LEGORACERS2 0x4f06f0
int cSoundStereo::StopBuffer(IDirectSoundBuffer* p_buf)
{
	if (!p_buf) {
		return 0;
	}

	if (IsPlaying(p_buf)) {
		if (p_buf->Stop()) {
			return 0;
		}
	}

	return 1;
}

// FUNCTION: LEGORACERS2 0x4f0730
void cSoundStereo::Update(cSoundInstance* p_sound)
{
	IDirectSoundBuffer* buffer = p_sound->m_buffer;

	if (buffer) {
		if (!s_sound) {
			s_sound = cSoundInterface::GetSoundSystem(1);
		}

		if (p_sound->m_justAdded == 1) {
			buffer->SetVolume(-8000);
			return;
		}

		if (p_sound->m_flags & 0x80) {
			Vector pos;

			if (!p_sound->m_hasOwnerObject) {
				pos = p_sound->m_position;
			}
			else if (ObjectHasPhysics(p_sound->m_owner)) {
				ObjectGetPositionVector(p_sound->m_owner, &pos);
			}
			else {
				pos = p_sound->m_position;
			}

			cSoundUnk0x34* listener = 0;
			s_sound->FindNearestListener(&pos, &listener);

			if (listener) {
				Vector listenerPos;
				ObjectGetPositionVector(listener->m_object, &listenerPos);

				Vector delta = pos;
				delta -= listenerPos;

				Vector axis[3];
				ObjectGetOrientMat(listener->m_object, &axis[0], &axis[1], &axis[2]);

				Vector local;
				local.m_x = Dot(&delta, &axis[0]);
				local.m_y = Dot(&delta, &axis[1]);
				local.m_z = Dot(&delta, &axis[2]);
				delta = local;

				float pan = local.m_x;

				if (pan != 0.0f) {
					float length = delta.Magnitude();

					if (length != 0.0f) {
						float scale;
						delta.m_x *= (scale = 1.0f / length);
						delta.m_y *= scale;
						delta.m_z *= scale;
					}

					pan = delta.m_x;
				}

				buffer->SetPan((long) (fabsf(pan) * pan * 10000.0f));

				pos.m_x = pos.m_x - listenerPos.m_x;
				pos.m_y = pos.m_y - listenerPos.m_y;
				pos.m_z = pos.m_z - listenerPos.m_z;

				float dist = pos.Magnitude();
				float range = p_sound->m_minDistance + p_sound->m_maxDistance;
				float ratio = (range - dist) / range;

				if (ratio > 1.0f) {
					ratio = 1.0f;
				}
				else if (ratio < 0.0f) {
					ratio = 0.0f;
				}

				float volume = s_sound->m_sfxVolume * p_sound->m_gain * p_sound->m_pan * ratio;
				long db = VolumeToDb(volume);
				buffer->SetVolume(db);
			}
		}
		else {
			long db = VolumeToDb(s_sound->m_sfxVolume * p_sound->m_pan);
			buffer->SetVolume(db);
		}
	}
}
