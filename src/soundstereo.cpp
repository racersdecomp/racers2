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
static cUnk0x4af2f0* s_sound;

// GLOBAL: LEGORACERS2 0x6e47f8
static float s_unk0x6e47f8;

static inline long VolumeToDb(float p_volume)
{
	return (long) ((FUN_00503340(p_volume) * 4.0f - 4.0f) * 1000.0f);
}

// original hand-written asm: the dot product with the sum started from s_unk0x6e47f8 (0x4f0730's three dots;
// the pointer parameters and the result live in the caller's frame, which is why 0x4f0730 has an ebp frame).
static inline float Dot(const Vector* p_a, const Vector* p_b)
{
	float r;
	__asm {
		mov ecx, p_a
		mov edx, p_b
		fld s_unk0x6e47f8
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

			if (listener) {
				Vector listenerPos;
				FUN_004f11e0(listener->m_object, &listenerPos);

				Vector delta = pos;
				delta -= listenerPos;

				Vector axisX;
				Vector axisY;
				Vector axisZ;
				FUN_004f1270(listener->m_object, &axisX, &axisY, &axisZ);

				Vector local;
				local.m_x = Dot(&delta, &axisX);
				local.m_y = Dot(&delta, &axisY);
				local.m_z = Dot(&delta, &axisZ);
				delta = local;

				float x = local.m_x;
				if (x != 0.0f) {
					float length = delta.FUN_004af2b0();

					if (length != 0.0f) {
						float scale;
						delta.m_x *= (scale = 1.0f / length);
						delta.m_y *= scale;
						delta.m_z *= scale;
					}
					x = delta.m_x;
				}

				buffer->SetPan((long) (fabsf(x) * x * 10000.0f));

				pos.m_x = pos.m_x - listenerPos.m_x;
				pos.m_y = pos.m_y - listenerPos.m_y;
				pos.m_z = pos.m_z - listenerPos.m_z;

				float dist = pos.FUN_004af2b0();
				float range = p_sound->m_unk0x8c + p_sound->m_unk0x88;
				float ratio = (range - dist) / range;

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
		}
		else {
			long db = VolumeToDb(s_sound->m_unk0x28 * p_sound->m_pan);
			buffer->SetVolume(db);
		}
	}
}
