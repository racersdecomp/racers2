#include "soundmanager.h"

#include "debug.h"
#include "memmanager.h"
#include "objectaccess.h"
#include "sound3d.h"
#include "sounddevice.h"
#include "soundmono.h"
#include "soundstereo.h"
#include "wavstream.h"

#include <math.h>
#include <stdlib.h>
#include <string.h>

// 0x4af290 / 0x4af2a0: dynamic initialiser of this unit's copy of g_twoPi (maths.h).

// GLOBAL: LEGORACERS2 0x653124
cSoundDevice* g_soundDriver;

// GLOBAL: LEGORACERS2 0x653128
HWND g_soundHwnd;

// GLOBAL: LEGORACERS2 0x65312c
cPS2SoundInterface* g_soundManager;

// GLOBAL: LEGORACERS2 0x549f50
int g_unk0x549f50 = 1;

HWND FUN_004ee6d0();
int FUN_0043dcd0();

// FUN_inline_FloatToInt (rounds with the FPU mode): maths.h.

// FUNCTION: LEGORACERS2 0x4af2b0
float Vector::FUN_004af2b0() const
{
	return sqrt(m_x * m_x + m_y * m_y + m_z * m_z);
}

void FUN_004af360();

// FUNCTION: LEGORACERS2 0x4af2e0
void FUN_004af2e0()
{
	FUN_004af360();
}

// FUNCTION: LEGORACERS2 0x4af2f0
cPS2SoundInterface* FUN_004af2f0(int p_create)
{
	if (!g_soundManager && p_create == 1) {
		g_soundHwnd = FUN_004ee6d0();
		g_soundManager = new cPS2SoundInterface(FUN_0043dcd0());

		if (g_unk0x549f50) {
			g_unk0x549f50 = 0;
			atexit(FUN_004af2e0);
		}
	}

	return g_soundManager;
}

// FUNCTION: LEGORACERS2 0x4af360
void FUN_004af360()
{
	if (g_soundManager) {
		delete g_soundManager;
		g_soundManager = NULL;
	}
}

// FUNCTION: LEGORACERS2 0x4af380
cPS2SoundInterface::cPS2SoundInterface(int p_unused)
{
	FUN_004af4e0();
}

// SYNTHETIC: LEGORACERS2 0x4af3f0
// cSoundManagerBase::`scalar deleting destructor'

// SYNTHETIC: LEGORACERS2 0x4af410
// cPS2SoundInterface::`scalar deleting destructor'

// FUNCTION: LEGORACERS2 0x4af430
cPS2SoundInterface::~cPS2SoundInterface()
{
	FUN_004b0300();
	FUN_004b07e0();
	FUN_004eec30();

	cMemorySystem::GetMemorySys()->m_useCrt = 1;
	if (g_soundDriver) {
		delete g_soundDriver;
		g_soundDriver = NULL;
	}
	cMemorySystem::GetMemorySys()->m_useCrt = 0;
}

// FUNCTION: LEGORACERS2 0x4af4e0
void cPS2SoundInterface::FUN_004af4e0()
{
	m_maxVoices = 12;
	m_unk0x24ba0 = 0;
	m_unk0x2486c = 0;
	m_unk0x24868 = 0;
	m_unk0x24860 = 0;
	m_unk0x249f8 = 0;
	m_unk0x249f4 = NULL;
	m_unk0x24870 = 0;
	m_unk0x08 = 0;
	m_disabled = 0;
	m_unk0x24b9c = 0;
	VTable0x28(0.0f, 0.0f);
	m_dt = FUN_004f12e0();

	cMemorySystem::GetMemorySys()->m_useCrt = 1;

	switch (m_mode) {
	case 0:
		g_soundDriver = new cSoundMono(g_soundHwnd);
		if (!g_soundDriver->m_ok) {
			m_disabled = 1;
			if (g_soundDriver) {
				delete g_soundDriver;
				g_soundDriver = NULL;
			}
		}
		break;
	case 1:
		g_soundDriver = new cSoundStereo(g_soundHwnd);
		if (!g_soundDriver->m_ok) {
			VTable0x14(0);
		}
		break;
	case 2:
		g_soundDriver = new cSound3D(g_soundHwnd);
		if (!g_soundDriver->m_ok) {
			VTable0x14(1);
		}
		break;
	case 3:
		m_disabled = 1;
		if (g_soundDriver) {
			delete g_soundDriver;
			g_soundDriver = NULL;
		}
		break;
	default:
		g_soundDriver = new cSoundStereo(g_soundHwnd);
		if (!g_soundDriver->m_ok) {
			VTable0x14(0);
		}
		break;
	}

	cMemorySystem::GetMemorySys()->m_useCrt = 0;

	FUN_004b02d0();
	FUN_004b07c0();
	FUN_004b0d80();
	VTable0x20(1.0f, 1.0f);
	VTable0x28(0.0f, 0.0f);
	m_unk0x18 = -1;
	VTable0x2c(0);
}

// FUNCTION: LEGORACERS2 0x4af6c0
void cPS2SoundInterface::VTable0x10(int* p_mode)
{
	*p_mode = m_mode;
}

// FUNCTION: LEGORACERS2 0x4af6d0
void cPS2SoundInterface::VTable0x14(int p_mode)
{
	if (m_mode != p_mode) {
		m_mode = p_mode;
		if (!m_disabled && g_soundDriver->m_ok) {
			VTable0x04();
		}
		VTable0x0c();
	}
}

// FUNCTION: LEGORACERS2 0x4af710
void cPS2SoundInterface::VTable0x20(float p_volume, float p_unk)
{
	float volume = p_volume;
	if (p_volume < 0.0f) {
		volume = 0.0f;
	}
	else {
		if (p_volume > 1.0f) {
			volume = 1.0f;
		}
	}
	m_volume = volume;

	float unk = p_unk;
	if (p_unk >= 0.0f) {
		if (p_unk > 1.0f) {
			unk = 1.0f;
		}
	}
	else {
		unk = 0.0f;
	}
	m_unk0x28 = unk;
}

// FUNCTION: LEGORACERS2 0x4af790
void cPS2SoundInterface::VTable0x24(float* p_volume, float* p_unk)
{
	*p_volume = m_volume;
	*p_unk = m_unk0x28;
}

// FUNCTION: LEGORACERS2 0x4af7b0
void cPS2SoundInterface::VTable0x28(float p_a, float p_b)
{
	m_unk0x34 = 1;
	m_unk0x2c = p_a * 4000.0f - 2000.0f;
	m_unk0x30 = p_b * 0.1f;
}

// FUNCTION: LEGORACERS2 0x4af7e0
void cPS2SoundInterface::VTable0x2c(int p_flag)
{
	m_unk0x38 = p_flag != 0;
	if (m_unk0x249f4) {
		m_unk0x249f4->FUN_004f1900(p_flag);
	}
}

// FUNCTION: LEGORACERS2 0x4af810
void cPS2SoundInterface::VTable0x1c(int p_time)
{
	if (!m_disabled && !m_unk0x08) {
		m_dt = FUN_004f12e0();
		FUN_004af980();
		FUN_004af860();
		FUN_004af8d0();
		g_soundDriver->VTable0x1c();

		if (m_unk0x24ba0) {
			FUN_004ee900();
		}
	}
}

// FUNCTION: LEGORACERS2 0x4af860
void cPS2SoundInterface::FUN_004af860()
{
	cSoundVoice* voice = m_voices;
	for (int i = 0; i < 0x200; i++, voice++) {
		if (voice->m_active && !voice->m_unk0x38 && (!voice->m_unk0x34 || !voice->m_unk0x30)) {
			unsigned int loop = (voice->m_flags >> 10) & 1;
			g_soundDriver->StopBuffer(voice->m_buffer);
			if (loop) {
				voice->m_unk0x30 = 1;
			}
			else {
				voice->m_unk0x34 = 1;
			}
		}
	}
}

// FUNCTION: LEGORACERS2 0x4af8d0
void cPS2SoundInterface::FUN_004af8d0()
{
	for (cSoundVoice* voice = m_list; voice; voice = voice->m_next) {
		unsigned int flags = voice->m_flags;
		LPDIRECTSOUNDBUFFER buffer = voice->m_buffer;
		unsigned int loop = (flags >> 10) & 1;

		if (voice->m_unk0x3c) {
			if (!(flags & 0x400)) {
				g_soundDriver->Rewind(buffer);
			}
			voice->m_unk0x3c = 0;
		}

		if (voice->m_frequency) {
			g_soundDriver->SetFrequency(buffer, FUN_inline_FloatToInt(voice->m_frequency * voice->m_pitch));
		}

		if (voice->m_unk0x30) {
			g_soundDriver->Play(buffer, loop);
			voice->m_unk0x30 = 0;
		}
	}
}

// FUNCTION: LEGORACERS2 0x4af980
void cPS2SoundInterface::FUN_004af980()
{
	m_list = NULL;

	cSoundVoice* voice = m_voices;
	for (int i = 0x200; i != 0; i--, voice++) {
		voice->m_next = NULL;
		voice->m_unk0x38 = 0;

		if (!(voice->m_flags & 0x200) || voice->m_unk0x9c == 0.0f) {
			voice->m_unk0xb4 = 1.0f;
		}
		else if (voice->m_unk0x9c - voice->m_unk0x98 >= 0.0f && voice->m_unk0x94 - voice->m_unk0x90 >= 0.0f) {
			voice->m_unk0xac = m_dt + voice->m_unk0xac;

			switch (voice->m_unk0xb0) {
			case 0:
				if (voice->m_unk0xac >= voice->m_unk0xa8) {
					if (voice->m_unk0x30 == 1 || voice->m_unk0x34 == 1) {
						if (voice->m_unk0xa0 == 0.0f) {
							voice->m_unk0xb0 = 0;
							voice->m_unk0xac = 0.0f;
							if (voice->m_unk0x9c - voice->m_unk0x98 == 0.0f) {
								voice->m_unk0xa8 = voice->m_unk0x98;
								voice->VTable0x34();
							}
							else {
								voice->m_unk0xa8 =
									(float) (rand() % FUN_inline_FloatToInt(voice->m_unk0x9c - voice->m_unk0x98)) +
									voice->m_unk0x98 + 1.0f;
								voice->VTable0x34();
							}
						}
						else {
							voice->VTable0x34();
							voice->m_unk0xb0 = 2;
							voice->m_unk0xac = 0.0f;
							voice->m_unk0xa8 = voice->m_unk0xa0;
						}
					}
					else if (voice->m_unk0xa4 == 0.0f) {
						voice->m_unk0xb0 = 0;
						voice->m_unk0xac = 0.0f;
						if (voice->m_unk0x94 - voice->m_unk0x90 == 0.0f) {
							voice->m_unk0xa8 = voice->m_unk0x90;
							voice->VTable0x38();
						}
						else {
							voice->m_unk0xa8 =
								(float) (rand() % FUN_inline_FloatToInt(voice->m_unk0x94 - voice->m_unk0x90)) +
								voice->m_unk0x90 + 1.0f;
							voice->VTable0x38();
						}
					}
					else {
						voice->m_unk0xb0 = 1;
						voice->m_unk0xac = 0.0f;
						voice->m_unk0xa8 = voice->m_unk0xa4;
					}
				}
				break;
			case 1:
				if (voice->m_unk0xb4 <= 0.0f) {
					voice->VTable0x38();
					voice->m_unk0xac = 0.0f;
					if (voice->m_unk0x9c - voice->m_unk0x98 == 0.0f) {
						voice->m_unk0xa8 = voice->m_unk0x98;
						voice->m_unk0xb0 = 0;
					}
					else {
						voice->m_unk0xa8 =
							(float) (rand() % FUN_inline_FloatToInt(voice->m_unk0x9c - voice->m_unk0x98)) +
							voice->m_unk0x98 + 1.0f;
						voice->m_unk0xb0 = 0;
					}
				}
				else {
					voice->m_unk0xb4 = 1.0f - voice->m_unk0xac / voice->m_unk0xa8;
				}
				break;
			case 2:
				if (voice->m_unk0xb4 >= 1.0f) {
					voice->VTable0x34();
					voice->m_unk0xac = 0.0f;
					if (voice->m_unk0x94 - voice->m_unk0x90 == 0.0f) {
						voice->m_unk0xa8 = voice->m_unk0x90;
						voice->m_unk0xb0 = 0;
					}
					else {
						voice->m_unk0xa8 =
							(float) (rand() % FUN_inline_FloatToInt(voice->m_unk0x94 - voice->m_unk0x90)) +
							voice->m_unk0x90 + 1.0f;
						voice->m_unk0xb0 = 0;
					}
				}
				else {
					voice->m_unk0xb4 = voice->m_unk0xac / voice->m_unk0xa8;
				}
				break;
			}
		}

		g_soundDriver->Update(voice);

		if (!voice->m_active || voice->m_unk0x34 || !(voice->m_flags & 0x10)) {
			continue;
		}

		if (m_unk0x38 && !(voice->m_flags & 0x4000)) {
			continue;
		}

		if (voice->m_unk0x40) {
			voice->m_buffer->SetVolume(-8000);
			if (!voice->m_owner) {
				voice->m_owner = FUN_004f11a0(voice->m_ownerName);
			}
			voice->m_unk0x40 = 0;
		}

		LPDIRECTSOUNDBUFFER buffer = voice->m_buffer;
		if (!(voice->m_flags & 0x400) && !voice->m_unk0x30 && !g_soundDriver->IsPlaying(buffer)) {
			continue;
		}

		if (voice->m_flags & 0x80) {
			Vector pos;
			if (!voice->m_unk0x48) {
				pos = voice->m_pos;
			}
			else if (FUN_004f11c0(voice->m_owner)) {
				FUN_004f11e0(voice->m_owner, &pos);
			}
			else {
				pos = voice->m_unk0x10;
			}

			Vector listener;
			FUN_004b0df0(&pos, &listener);
			pos.m_x -= listener.m_x;
			pos.m_y -= listener.m_y;
			pos.m_z -= listener.m_z;

			voice->m_distance = pos.FUN_004af2b0();
			if (voice->m_unk0x88 + 50.0f < voice->m_distance) {
				continue;
			}
		}

		cSoundVoice** link = &m_list;
		for (int j = 0; j < m_maxVoices; j++) {
			cSoundVoice* other = *link;
			if (!other ||
				(10.0f - (other->m_flags & 0xf)) * 50.0f + other->m_distance >
					(10.0f - (voice->m_flags & 0xf)) * 50.0f + voice->m_distance ||
				!(voice->m_flags & 0x80)) {
				voice->m_next = other;
				*link = voice;
				break;
			}

			link = &other->m_next;
		}
	}

	voice = m_list;
	for (int k = 0; k < m_maxVoices; k++) {
		if (!voice) {
			break;
		}

		voice->m_unk0x38 = 1;
		voice = voice->m_next;
	}
}

// FUNCTION: LEGORACERS2 0x4aff40
void cPS2SoundInterface::VTable0x34(sSoundDesc* p_desc, cObject* p_owner, int p_unused)
{
	cSoundVoice* voice = FUN_004b0320();
	if (!voice) {
		return;
	}

	voice->m_owner = p_owner;
	voice->m_ownerName = p_desc->m_ownerName;
	voice->m_name = p_desc->m_name;

	if (strcmp(voice->m_ownerName.m_name, "NON C OBJECT") == 0) {
		voice->m_unk0x48 = 0;
	}
	else {
		voice->m_unk0x48 = 1;
	}

	float value = p_desc->m_volume;
	if (value < 0.0f) {
		value = 0.0f;
	}
	else if (value > 1.0f) {
		value = 1.0f;
	}
	voice->m_volume = value;

	value = p_desc->m_pan;
	if (value < 0.0f) {
		value = 0.0f;
	}
	else if (value > 1.0f) {
		value = 1.0f;
	}
	voice->m_pan = value;

	value = p_desc->m_pitch;
	if (value < 0.0f) {
		value = 0.0f;
	}
	else if (value > 4.0f) {
		value = 4.0f;
	}
	voice->m_pitch = value;

	voice->m_flags = (p_desc->m_unk0x114 ? 0x4000 : 0) | (p_desc->m_unk0xf0 ? 0x400 : 0) |
					 (p_desc->m_unk0xf4 ? 0x210 : 0) | (p_desc->m_unk0xdc ? 0x100 : 0) |
					 (p_desc->m_unk0xd8 ? 0x80 : 0) | (p_desc->m_unk0xd4 ? 0x40 : 0) |
					 (p_desc->m_unk0xec ? 0x10 : 0) | (p_desc->m_priority & 0xf);

	voice->m_unk0x90 = p_desc->m_unk0xfc[0];
	voice->m_unk0x94 = p_desc->m_unk0xfc[1];
	voice->m_unk0x98 = p_desc->m_unk0xfc[2];
	voice->m_unk0x9c = p_desc->m_unk0xfc[3];
	voice->m_unk0xa0 = p_desc->m_unk0xfc[4];
	voice->m_unk0xa4 = p_desc->m_unk0xfc[5];

	if (p_desc->m_unk0xe8 >= 0.0f && p_desc->m_unk0xe4 >= 0.0f) {
		voice->m_unk0x88 = p_desc->m_unk0xe8;
		voice->m_unk0x8c = p_desc->m_unk0xe4;
	}

	voice->m_unk0x30 = 1;
	voice->m_unk0x40 = 1;
	voice->m_active = 1;
	voice->m_unk0x34 = 0;
	voice->m_unk0x3c = 0;

	cSoundSample* sample = FUN_004b08a0(p_desc->m_file.m_name);
	if (sample) {
		voice->m_buffer = g_soundDriver->DuplicateBuffer((IDirectSoundBuffer*) sample->m_unk0x90);
		voice->m_frequency = sample->m_frequency;
		voice->m_sample = sample;
		sample->m_refCount++;
	}
}

// FUNCTION: LEGORACERS2 0x4b01e0
void cPS2SoundInterface::VTable0x3c(cSoundVoice* p_voice)
{
	if (p_voice) {
		p_voice->FUN_004b04e0();
	}
}

// FUNCTION: LEGORACERS2 0x4b01f0
void cPS2SoundInterface::VTable0x40(cObject* p_owner)
{
	if (p_owner) {
		for (int i = 0; i < 0x200; i++) {
			if (m_voices[i].m_owner == p_owner) {
				m_voices[i].FUN_004b04e0();
			}
		}
	}
}

// FUNCTION: LEGORACERS2 0x4b0220
cSoundVoice* cPS2SoundInterface::VTable0x44(cObject* p_owner, const String24* p_name)
{
	if (p_owner) {
		for (int i = 0; i < 0x200; i++) {
			cSoundVoice* voice = &m_voices[i];
			if (voice->m_active && voice->m_owner == p_owner && voice->m_name.FUN_inline_Equals(p_name)) {
				return voice;
			}
		}
	}

	return NULL;
}

// FUNCTION: LEGORACERS2 0x4b0290
int cPS2SoundInterface::VTable0x48(int p_index)
{
	DWORD status;
	if (m_voices[p_index].m_buffer->GetStatus(&status)) {
		Fatal("Invalid Parameter");
	}

	return (status & 0xff) & DSBSTATUS_PLAYING;
}

// FUNCTION: LEGORACERS2 0x4b02d0
void cPS2SoundInterface::FUN_004b02d0()
{
	for (int i = 0; i < 0x200; i++) {
		cSoundVoice* voice = &m_voices[i];
		voice->FUN_004b03b0();
		voice->m_index = i;
	}
}

// FUNCTION: LEGORACERS2 0x4b0300
void cPS2SoundInterface::FUN_004b0300()
{
	for (int i = 0; i < 0x200; i++) {
		m_voices[i].FUN_004b04e0();
	}
}

// FUNCTION: LEGORACERS2 0x4b0320
cSoundVoice* cPS2SoundInterface::FUN_004b0320()
{
	for (int i = 0; i < 0x200; i++) {
		cSoundVoice* voice = &m_voices[i];
		if (!voice->m_active) {
			return voice;
		}
	}

	return NULL;
}

// FUNCTION: LEGORACERS2 0x4b0340
cSoundVoice::cSoundVoice()
{
	FUN_004b03b0();
}

// SYNTHETIC: LEGORACERS2 0x4b0370
// cSoundVoiceBase::`scalar deleting destructor'

// SYNTHETIC: LEGORACERS2 0x4b0390
// cSoundVoice::`scalar deleting destructor'

// Zeroes a vector, z first (file-local inline; 0x4b03b0 clears its three vectors with it).
static inline void FUN_inline_ZeroVector(Vector& p_v)
{
	p_v.m_z = 0.0f;
	p_v.m_y = 0.0f;
	p_v.m_x = 0.0f;
}

// FUNCTION: LEGORACERS2 0x4b03b0
void cSoundVoice::FUN_004b03b0()
{
	m_next = NULL;
	m_active = 0;
	m_unk0x30 = 0;
	m_unk0x34 = 0;
	m_unk0x3c = 0;
	m_unk0x40 = 1;
	m_unk0x48 = 1;
	m_owner = NULL;
	m_flags = 0;
	{
		String24 name(g_unk0x553888);
		m_ownerName = name;
	}
	{
		String24 name(g_unk0x553888);
		m_name = name;
	}
	m_pan = m_volume = m_pitch = 1.0f;
	m_unk0x90 = 0.0f;
	m_unk0x94 = 0.0f;
	m_unk0x98 = 0.0f;
	m_unk0x9c = 0.0f;
	m_unk0xa0 = 0.0f;
	m_unk0xa4 = 0.0f;
	m_unk0x88 = 150.0f;
	m_unk0x8c = 30.0f;
	m_sample = NULL;
	m_buffer = NULL;
	m_unk0xc4 = 0;
	m_frequency = 0;
	m_unk0xc8 = 0;
	FUN_inline_ZeroVector(m_unk0x1c);
	FUN_inline_ZeroVector(m_unk0x10);
	FUN_inline_ZeroVector(m_pos);
	m_unk0xac = 0.0f;
	m_unk0xb0 = 0;
	m_unk0xb4 = 1.0f;
}

// FUNCTION: LEGORACERS2 0x4b04c0
cSoundVoice::~cSoundVoice()
{
	FUN_004b04e0();
}

// FUNCTION: LEGORACERS2 0x4b04e0
void cSoundVoice::FUN_004b04e0()
{
	FUN_004b0500();
	FUN_004b03b0();
}

// FUNCTION: LEGORACERS2 0x4b0500
void cSoundVoice::FUN_004b0500()
{
	if (m_buffer) {
		g_soundDriver->ReleaseSound(this);
		m_buffer = NULL;

		if (m_sample) {
			m_sample->m_refCount--;
			if (m_sample->m_refCount == 0) {
				m_sample->FUN_004b0a90();
				m_sample = NULL;
			}
		}
	}
}

// FUNCTION: LEGORACERS2 0x4b0550
int cSoundVoice::VTable0x30()
{
	return m_index;
}

// FUNCTION: LEGORACERS2 0x4b0560
void cSoundVoice::VTable0x20(float p_x, float p_y, float p_z)
{
	m_unk0x10.m_x = p_x;
	m_unk0x10.m_y = p_y;
	m_unk0x10.m_z = p_z;
}

// FUNCTION: LEGORACERS2 0x4b0580
void cSoundVoice::VTable0x24(float p_x, float p_y, float p_z)
{
	m_pos.m_x = p_x;
	m_pos.m_y = p_y;
	m_pos.m_z = p_z;
}

// FUNCTION: LEGORACERS2 0x4b05a0
void cSoundVoice::VTable0x28(float p_x, float p_y, float p_z)
{
	m_unk0x1c.m_x = p_x;
	m_unk0x1c.m_y = p_y;
	m_unk0x1c.m_z = p_z;
}

// FUNCTION: LEGORACERS2 0x4b05c0
void cSoundVoice::VTable0x2c(float p_unused, float p_minDist)
{
	m_unk0x8c = p_minDist;
}

// FUNCTION: LEGORACERS2 0x4b05d0
void cSoundVoice::VTable0x04(unsigned int p_priority)
{
	m_flags = (m_flags & ~0xf) | p_priority;
}

// FUNCTION: LEGORACERS2 0x4b05f0
void cSoundVoice::VTable0x08(unsigned int p_flags)
{
	m_flags = (m_flags & 0xf) | p_flags;
}

// FUNCTION: LEGORACERS2 0x4b0610
void cSoundVoice::VTable0x0c(float p_min, float p_max)
{
	m_unk0x90 = p_min;
	m_unk0x94 = p_max;
}

// FUNCTION: LEGORACERS2 0x4b0630
void cSoundVoice::VTable0x10(float p_min, float p_max)
{
	m_unk0x98 = p_min;
	m_unk0x9c = p_max;
}

// FUNCTION: LEGORACERS2 0x4b0650
void cSoundVoice::VTable0x14(float p_fadeIn, float p_fadeOut)
{
	m_unk0xa0 = p_fadeIn;
	m_unk0xa4 = p_fadeOut;
}

// FUNCTION: LEGORACERS2 0x4b0670
void cSoundVoice::VTable0x18(float p_volume, float p_pan)
{
	float volume = p_volume;
	if (p_volume < 0.0f) {
		volume = 0.0f;
	}
	else {
		if (p_volume > 1.0f) {
			volume = 1.0f;
		}
	}
	m_volume = volume;

	float pan = p_pan;
	if (p_pan >= 0.0f) {
		if (p_pan > 1.0f) {
			pan = 1.0f;
		}
	}
	else {
		pan = 0.0f;
	}
	m_pan = pan;
}

// FUNCTION: LEGORACERS2 0x4b0700
void cSoundVoice::VTable0x1c(float p_pitch)
{
	float pitch = p_pitch;
	if (p_pitch >= 0.0f) {
		if (p_pitch > 4.0f) {
			pitch = 4.0f;
		}
	}
	else {
		pitch = 0.0f;
	}
	m_pitch = pitch;
}

// FUNCTION: LEGORACERS2 0x4b0750
void cSoundVoice::VTable0x34()
{
	m_unk0x34 = 0;
	m_flags |= 0x10;
	m_unk0x30 = 1;
	m_unk0x3c = 1;
}

// FUNCTION: LEGORACERS2 0x4b0780
void cSoundVoice::VTable0x38()
{
	m_flags &= ~0x10;
}

// FUNCTION: LEGORACERS2 0x4b0790
void cSoundVoice::VTable0x3c(int p_flag)
{
	if (p_flag) {
		m_flags |= 0x100;
	}
	else {
		m_flags &= ~0x100;
	}
}

// FUNCTION: LEGORACERS2 0x4b07c0
void cPS2SoundInterface::FUN_004b07c0()
{
	for (int i = 0; i < 0x100; i++) {
		m_samples[i].FUN_004b0a40();
	}
}

// FUNCTION: LEGORACERS2 0x4b07e0
void cPS2SoundInterface::FUN_004b07e0()
{
	for (int i = 0; i < 0x100; i++) {
		m_samples[i].FUN_004b0a90();
	}
}

// FUNCTION: LEGORACERS2 0x4b0f90
int cPS2SoundInterface::FUN_004b0f90()
{
	return m_unk0x24b9c > 0;
}
