#include "soundmanager.h"

#include "commentaryplayer.h"
#include "debug.h"
#include "file.h"
#include "memmanager.h"
#include "objectaccess.h"
#include "objectlist.h"
#include "sound3d.h"
#include "sounddevice.h"
#include "soundmono.h"
#include "soundstereo.h"
#include "wavstream.h"

#include <math.h>
#include <stdlib.h>
#include <string.h>
#include "window.h"

// 0x4af290 / 0x4af2a0: dynamic initialiser of this unit's copy of DOUBLE_PI (maths.h).

// GLOBAL: LEGORACERS2 0x653124
cSoundDevice* g_soundDriver;

// GLOBAL: LEGORACERS2 0x653128
HWND g_soundHwnd;

// GLOBAL: LEGORACERS2 0x65312c
cPS2SoundInterface* g_soundManager;

// GLOBAL: LEGORACERS2 0x549f50
int g_unk0x549f50 = 1;

int cSoundInterface::GetReverbType();

// FloatToInt (rounds with the FPU mode): maths.h.

// FUNCTION: LEGORACERS2 0x4af2b0
float Vector::FUN_004af2b0() const
{
	return sqrt(m_x * m_x + m_y * m_y + m_z * m_z);
}


// FUNCTION: LEGORACERS2 0x4af2e0
void FUN_004af2e0()
{
	FUN_004af360();
}

// FUNCTION: LEGORACERS2 0x4af2f0
cPS2SoundInterface* cSoundInterface::GetSoundSystem(int p_create)
{
	if (!g_soundManager && p_create == 1) {
		g_soundHwnd = FUN_004ee6d0();
		g_soundManager = new cPS2SoundInterface(cSoundInterface::GetReverbType());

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
// cSoundInterface::`scalar deleting destructor'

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
	m_suspended = 0;
	m_disabled = 0;
	m_unk0x24b9c = 0;
	MasterSetReverb(0.0f, 0.0f);
	m_dt = FUN_004f12e0();

	cMemorySystem::GetMemorySys()->m_useCrt = 1;

	switch (m_mode) {
	case cSoundInterface::eSoundQuality_Mono:
		g_soundDriver = new cSoundMono(g_soundHwnd);
		if (!g_soundDriver->m_ok) {
			m_disabled = 1;
			if (g_soundDriver) {
				delete g_soundDriver;
				g_soundDriver = NULL;
			}
		}
		break;
	case cSoundInterface::eSoundQuality_Stereo:
		g_soundDriver = new cSoundStereo(g_soundHwnd);
		if (!g_soundDriver->m_ok) {
			SetQuality(eSoundQuality_Mono);
		}
		break;
	case cSoundInterface::eSoundQuality_3D:
		g_soundDriver = new cSound3D(g_soundHwnd);
		if (!g_soundDriver->m_ok) {
			SetQuality(eSoundQuality_Stereo);
		}
		break;
	case cSoundInterface::eSoundQuality_Off:
		m_disabled = 1;
		if (g_soundDriver) {
			delete g_soundDriver;
			g_soundDriver = NULL;
		}
		break;
	default:
		g_soundDriver = new cSoundStereo(g_soundHwnd);
		if (!g_soundDriver->m_ok) {
			SetQuality(eSoundQuality_Mono);
		}
		break;
	}

	cMemorySystem::GetMemorySys()->m_useCrt = 0;

	FUN_004b02d0();
	FUN_004b07c0();
	FUN_004b0d80();
	MasterSetVolume(1.0f, 1.0f);
	MasterSetReverb(0.0f, 0.0f);
	m_unk0x18 = -1;
	MasterPauseSounds(0);
}

// FUNCTION: LEGORACERS2 0x4af6c0
void cPS2SoundInterface::GetQuality(int* p_mode)
{
	*p_mode = m_mode;
}

// FUNCTION: LEGORACERS2 0x4af6d0
void cPS2SoundInterface::SetQuality(int p_mode)
{
	if (m_mode != p_mode) {
		m_mode = p_mode;
		if (!m_disabled && g_soundDriver->m_ok) {
			Suspend();
		}
		Restore();
	}
}

// FUNCTION: LEGORACERS2 0x4af710
void cPS2SoundInterface::MasterSetVolume(float p_volume, float p_unk)
{
	float volume = p_volume;
	if (p_volume < 0.0f || p_volume > 1.0f) {
		if (p_volume < 0.0f) {
			volume = 0.0f;
		}
		else {
			volume = 1.0f;
		}
	}
	m_volume = volume;

	float unk = p_unk;
	if (p_unk < 0.0f || p_unk > 1.0f) {
		if (p_unk < 0.0f) {
			unk = 0.0f;
		}
		else {
			unk = 1.0f;
		}
	}
	m_unk0x28 = unk;
}

// FUNCTION: LEGORACERS2 0x4af790
void cPS2SoundInterface::MasterGetVolume(float* p_volume, float* p_unk)
{
	*p_volume = m_volume;
	*p_unk = m_unk0x28;
}

// FUNCTION: LEGORACERS2 0x4af7b0
void cPS2SoundInterface::MasterSetReverb(float p_a, float p_b)
{
	m_unk0x34 = 1;
	m_unk0x2c = p_a * 4000.0f - 2000.0f;
	m_unk0x30 = p_b * 0.1f;
}

// FUNCTION: LEGORACERS2 0x4af7e0
void cPS2SoundInterface::MasterPauseSounds(int p_flag)
{
	m_unk0x38 = p_flag != 0;
	if (m_unk0x249f4) {
		m_unk0x249f4->FUN_004f1900(p_flag);
	}
}

// FUNCTION: LEGORACERS2 0x4af810
void cPS2SoundInterface::UpdateSoundSystem(int p_time)
{
	if (!m_disabled && !m_suspended) {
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
			g_soundDriver->SetFrequency(buffer, FloatToInt(voice->m_frequency * voice->m_pitch));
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
			case eVoiceFade_Waiting:
				if (voice->m_unk0xac >= voice->m_unk0xa8) {
					if (voice->m_unk0x30 == 1 || voice->m_unk0x34 == 1) {
						if (voice->m_unk0xa0 == 0.0f) {
							voice->m_unk0xb0 = eVoiceFade_Waiting;
							voice->m_unk0xac = 0.0f;
							if (voice->m_unk0x9c - voice->m_unk0x98 == 0.0f) {
								voice->m_unk0xa8 = voice->m_unk0x98;
							}
							else {
								voice->m_unk0xa8 =
									(float) (rand() % FloatToInt(voice->m_unk0x9c - voice->m_unk0x98)) +
									voice->m_unk0x98 + 1.0f;
							}
							voice->StartSound();
						}
						else {
							voice->StartSound();
							voice->m_unk0xb0 = eVoiceFade_In;
							voice->m_unk0xac = 0.0f;
							voice->m_unk0xa8 = voice->m_unk0xa0;
						}
					}
					else if (voice->m_unk0xa4 == 0.0f) {
						voice->m_unk0xb0 = eVoiceFade_Waiting;
						voice->m_unk0xac = 0.0f;
						if (voice->m_unk0x94 - voice->m_unk0x90 == 0.0f) {
							voice->m_unk0xa8 = voice->m_unk0x90;
						}
						else {
							voice->m_unk0xa8 =
								(float) (rand() % FloatToInt(voice->m_unk0x94 - voice->m_unk0x90)) +
								voice->m_unk0x90 + 1.0f;
						}
						voice->StopSound();
					}
					else {
						voice->m_unk0xb0 = eVoiceFade_Out;
						voice->m_unk0xac = 0.0f;
						voice->m_unk0xa8 = voice->m_unk0xa4;
					}
				}
				break;
			case eVoiceFade_Out:
				if (voice->m_unk0xb4 <= 0.0f) {
					voice->StopSound();
					voice->m_unk0xac = 0.0f;
					if (voice->m_unk0x9c - voice->m_unk0x98 == 0.0f) {
						voice->m_unk0xa8 = voice->m_unk0x98;
					}
					else {
						voice->m_unk0xa8 =
							(float) (rand() % FloatToInt(voice->m_unk0x9c - voice->m_unk0x98)) +
							voice->m_unk0x98 + 1.0f;
					}
					voice->m_unk0xb0 = eVoiceFade_Waiting;
				}
				else {
					voice->m_unk0xb4 = 1.0f - voice->m_unk0xac / voice->m_unk0xa8;
				}
				break;
			case eVoiceFade_In:
				if (voice->m_unk0xb4 >= 1.0f) {
					voice->StartSound();
					voice->m_unk0xac = 0.0f;
					if (voice->m_unk0x94 - voice->m_unk0x90 == 0.0f) {
						voice->m_unk0xa8 = voice->m_unk0x90;
					}
					else {
						voice->m_unk0xa8 =
							(float) (rand() % FloatToInt(voice->m_unk0x94 - voice->m_unk0x90)) +
							voice->m_unk0x90 + 1.0f;
					}
					voice->m_unk0xb0 = eVoiceFade_Waiting;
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
void cPS2SoundInterface::SfxAddSound(sInitSoundEffect* p_desc, void* p_owner, unsigned int p_unused)
{
	cSoundVoice* voice = FUN_004b0320();
	if (!voice) {
		return;
	}

	voice->m_owner = (cObject*) p_owner;
	voice->m_ownerName = p_desc->m_ownerName;
	voice->m_name = p_desc->m_name;

	if (strcmp(voice->m_ownerName.m_name, "NON C OBJECT") == 0) {
		voice->m_unk0x48 = 0;
	}
	else {
		voice->m_unk0x48 = 1;
	}

	float value = p_desc->m_volume;
	if (value < 0.0f || value > 1.0f) {
		if (value < 0.0f) {
			value = 0.0f;
		}
		else {
			value = 1.0f;
		}
	}
	voice->m_volume = value;

	value = p_desc->m_pan;
	if (value < 0.0f || value > 1.0f) {
		if (value < 0.0f) {
			value = 0.0f;
		}
		else {
			value = 1.0f;
		}
	}
	voice->m_pan = value;

	value = p_desc->m_pitch;
	if (value < 0.0f || value > 4.0f) {
		if (value < 0.0f) {
			value = 0.0f;
		}
		else {
			value = 4.0f;
		}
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
		voice->m_minDistance = p_desc->m_unk0xe4;
	}

	voice->m_unk0x30 = 1;
	voice->m_unk0x40 = 1;
	voice->m_active = 1;
	voice->m_unk0x34 = 0;
	voice->m_unk0x3c = 0;

	cSoundSample* sample = FUN_004b08a0(p_desc->m_file.m_name);
	if (sample) {
		voice->m_buffer = g_soundDriver->DuplicateBuffer(sample->m_unk0x90);
		voice->m_frequency = sample->m_frequency;
		voice->m_sample = sample;
		sample->m_refCount++;
	}
}

// FUNCTION: LEGORACERS2 0x4b01e0
void cPS2SoundInterface::SfxRemoveSound(cSoundVoice* p_voice)
{
	if (p_voice) {
		p_voice->FUN_004b04e0();
	}
}

// FUNCTION: LEGORACERS2 0x4b01f0
void cPS2SoundInterface::SfxRemoveAllFromObj(cObject* p_owner)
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
cSoundVoice* cPS2SoundInterface::SfxGetSound(cObject* p_owner, const String24* p_name)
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
int cPS2SoundInterface::GetSoundStatus(int p_index)
{
	DWORD status;
	if (m_voices[p_index].m_buffer->GetStatus(&status)) {
		Fatal("Invalid Parameter");
	}

	status &= 0xff;
	return status & DSBSTATUS_PLAYING;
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

// UNSURE-NAME file-local helper (R2, restored from history: writing it out at the site does not reproduce it).
static inline void ZeroVector(Vector& p_v) // HELPER-FIT
{
	p_v.m_x = p_v.m_y = p_v.m_z = 0.0f;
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
		String24 name(g_emptyName);
		m_ownerName = name;
	}
	{
		String24 name(g_emptyName);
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
	m_minDistance = 30.0f;
	m_sample = NULL;
	m_buffer = NULL;
	m_unk0xc4 = 0;
	m_frequency = 0;
	m_unk0xc8 = 0;
	ZeroVector(m_direction);
	ZeroVector(m_unk0x10);
	ZeroVector(m_pos);
	m_unk0xac = 0.0f;
	m_unk0xb0 = eVoiceFade_Waiting;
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
int cSoundVoice::GetSoundIndex()
{
	return m_index;
}

// FUNCTION: LEGORACERS2 0x4b0560
void cSoundVoice::SetPosition(float p_x, float p_y, float p_z)
{
	m_unk0x10.m_x = p_x;
	m_unk0x10.m_y = p_y;
	m_unk0x10.m_z = p_z;
}

// FUNCTION: LEGORACERS2 0x4b0580
void cSoundVoice::SetVelocity(float p_x, float p_y, float p_z)
{
	m_pos.m_x = p_x;
	m_pos.m_y = p_y;
	m_pos.m_z = p_z;
}

// FUNCTION: LEGORACERS2 0x4b05a0
void cSoundVoice::SetDirection(float p_x, float p_y, float p_z)
{
	m_direction.m_x = p_x;
	m_direction.m_y = p_y;
	m_direction.m_z = p_z;
}

// FUNCTION: LEGORACERS2 0x4b05c0
void cSoundVoice::SetObjectDistances(float p_unused, float p_minDist)
{
	m_minDistance = p_minDist;
}

// FUNCTION: LEGORACERS2 0x4b05d0
void cSoundVoice::SetPriority(unsigned int p_priority)
{
	m_flags = (m_flags & ~0xf) | p_priority;
}

// FUNCTION: LEGORACERS2 0x4b05f0
void cSoundVoice::SetFlags(unsigned int p_flags)
{
	m_flags = (m_flags & 0xf) | p_flags;
}

// FUNCTION: LEGORACERS2 0x4b0610
void cSoundVoice::SetOffTimes(float p_min, float p_max)
{
	m_unk0x90 = p_min;
	m_unk0x94 = p_max;
}

// FUNCTION: LEGORACERS2 0x4b0630
void cSoundVoice::SetOnTimes(float p_min, float p_max)
{
	m_unk0x98 = p_min;
	m_unk0x9c = p_max;
}

// FUNCTION: LEGORACERS2 0x4b0650
void cSoundVoice::SetFadeTimes(float p_fadeIn, float p_fadeOut)
{
	m_unk0xa0 = p_fadeIn;
	m_unk0xa4 = p_fadeOut;
}

// FUNCTION: LEGORACERS2 0x4b0670
void cSoundVoice::SetVol(float p_volume, float p_pan)
{
	float volume = p_volume;
	if (p_volume < 0.0f || p_volume > 1.0f) {
		if (p_volume < 0.0f) {
			volume = 0.0f;
		}
		else {
			volume = 1.0f;
		}
	}
	m_volume = volume;

	float pan = p_pan;
	if (p_pan < 0.0f || p_pan > 1.0f) {
		if (p_pan < 0.0f) {
			pan = 0.0f;
		}
		else {
			pan = 1.0f;
		}
	}
	m_pan = pan;
}

// FUNCTION: LEGORACERS2 0x4b0700
void cSoundVoice::SetPitch(float p_pitch)
{
	float pitch = p_pitch;
	if (p_pitch < 0.0f || p_pitch > 4.0f) {
		if (p_pitch < 0.0f) {
			pitch = 0.0f;
		}
		else {
			pitch = 4.0f;
		}
	}
	m_pitch = pitch;
}

// FUNCTION: LEGORACERS2 0x4b0750
void cSoundVoice::StartSound()
{
	m_unk0x34 = 0;
	m_flags |= 0x10;
	m_unk0x30 = 1;
	m_unk0x3c = 1;
}

// FUNCTION: LEGORACERS2 0x4b0780
void cSoundVoice::StopSound()
{
	m_flags &= ~0x10;
}

// FUNCTION: LEGORACERS2 0x4b0790
void cSoundVoice::AllowReverb(int p_flag)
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

// The loaded samples, the listeners and the driver (re)start and shut down (formerly soundmanager2.cpp; one
// unit 0x4af290 - 0x4b13e0 in the original, PS2 Sound Engine).
// Finds the loaded sample of a file name.
// FUNCTION: LEGORACERS2 0x4b0800
cSoundSample* cPS2SoundInterface::FUN_004b0800(const char* p_name)
{
	for (int i = 0; i < 0x100; i++) {
		cSoundSample* sample = &m_samples[i];
		if (sample->m_unk0x84 != 0 && strcmp(sample->m_name.m_name, p_name) == 0) {
			return sample;
		}
	}

	return 0;
}

// Finds a sample slot that is not in use.
// FUNCTION: LEGORACERS2 0x4b0870
cSoundSample* cPS2SoundInterface::FUN_004b0870()
{
	int i = 0;
	cSoundSample* sample = m_samples;
	for (; i < 0x100; i++, sample++) {
		if (sample->m_unk0x84 == 0) {
			return sample;
		}
	}

	return 0;
}

// Finds or loads the sample of a sound file ("aif" in lower case) and gives the driver the data.
// FUNCTION: LEGORACERS2 0x4b08a0
cSoundSample* cPS2SoundInterface::FUN_004b08a0(const char* p_file)
{
	if (m_disabled != 0) {
		return 0;
	}

	sFileName name;
	FUN_004b09b0(name.m_name, p_file);
	cSoundSample* sample = FUN_004b0800(name.m_name);
	if (sample == 0) {
		sample = FUN_004b0870();
		if (sample == 0) {
			return 0;
		}

		if (sample->FUN_004b0ad0(name) == 0) {
			sample->FUN_004b0a90();
			return 0;
		}

		sample->m_unk0x90 = g_soundDriver->CreateBuffer(sample->m_unk0x8c, sample->m_unk0x88);
		sample->m_frequency = g_soundDriver->VTable0x20(sample->m_unk0x8c, sample->m_unk0x88);
		sample->FUN_004b0bd0();
		sample->m_refCount = 0;
		sample->m_unk0x84 = 1;
	}

	return sample;
}

// Copies a file name and changes its extension to "aif", in lower case.
// FUNCTION: LEGORACERS2 0x4b09b0
void cPS2SoundInterface::FUN_004b09b0(char* p_dest, const char* p_src)
{
	char* extension = 0;
	memcpy(p_dest, p_src, 0x80);
	for (unsigned int i = 0; i < 0x7e; i++) {
		if (p_dest[i] == 0) {
			break;
		}

		if (p_dest[i] == '.') {
			extension = &p_dest[i + 1];
		}
	}

	if (extension != 0) {
		strcpy(extension, "aif");
	}

	strlwr(p_dest);
}

// FUNCTION: LEGORACERS2 0x4b0a20
cSoundSample::cSoundSample()
{
	FUN_004b0a40();
}

// FUNCTION: LEGORACERS2 0x4b0a40
void cSoundSample::FUN_004b0a40()
{
	m_unk0x84 = 0;
	m_refCount = 0;
	m_name.SetName(g_emptyName);
	m_unk0x88 = 0;
	m_unk0x8c = 0;
	m_unk0x90 = 0;
	m_frequency = 0;
}

// FUNCTION: LEGORACERS2 0x4b0a80
cSoundSample::~cSoundSample()
{
	FUN_004b0a90();
}

// FUNCTION: LEGORACERS2 0x4b0a90
void cSoundSample::FUN_004b0a90()
{
	if (m_unk0x90 != 0) {
		g_soundDriver->DestroyBuffer(&m_unk0x90);
		m_unk0x90 = 0;
	}

	FUN_004b0bd0();
	FUN_004b0a40();
}

// Reads the sound file into memory (not counted in the heap): m_unk0x88 is its size and m_unk0x8c
// the data.
// FUNCTION: LEGORACERS2 0x4b0ad0
int cSoundSample::FUN_004b0ad0(sFileName p_name)
{
	m_name = p_name;
	int result = 0;
	cFile file(p_name.m_name, tFileRead, &result);
	if (result == 0) {
		return 0;
	}

	m_unk0x88 = file.Size();
	if (m_unk0x88 <= 0) {
		return 0;
	}

	cMemorySystem::GetMemorySys()->m_useCrt = 1;
	m_unk0x8c = operator new(m_unk0x88);
	cMemorySystem::GetMemorySys()->m_useCrt = 0;
	if (m_unk0x8c == 0) {
		return 0;
	}

	if (file.Read(m_unk0x8c, m_unk0x88, 1) == 0) {
		return 0;
	}

	file.CloseFile();
	return 1;
}

// Frees the loaded file data.
// FUNCTION: LEGORACERS2 0x4b0bd0
void cSoundSample::FUN_004b0bd0()
{
	if (m_unk0x8c != 0) {
		cMemorySystem::GetMemorySys()->m_useCrt = 1;
		operator delete(m_unk0x8c);
		cMemorySystem::GetMemorySys()->m_useCrt = 0;
		m_unk0x8c = 0;
		m_unk0x88 = 0;
	}
}

// Adds a listener (the camera) under an object.
// FUNCTION: LEGORACERS2 0x4b0c20
void cPS2SoundInterface::ListenerAdd(String24* p_name, cObject* p_owner)
{
	cSoundUnk0x34* listener = FUN_004b0da0();
	if (listener != 0) {
		listener->m_name = *p_name;
		listener->m_unk0x00 = 1;
		listener->m_unk0x24 = p_owner;
		m_unk0x24b9c++;
	}
}

// Removes the listener of an object.
// FUNCTION: LEGORACERS2 0x4b0c60
void cPS2SoundInterface::ListenerRemove(cObject* p_object)
{
	cSoundUnk0x34* listener = FUN_004b0dc0(p_object);
	if (listener != 0) {
		listener->m_unk0x00 = 0;
		m_unk0x24b9c--;
		if (m_unk0x24b9c < 0) {
			Fatal("Invalid amount of listeners <0");
		}
	}
}

// FUNCTION: LEGORACERS2 0x4b0ca0
void cPS2SoundInterface::ListenerPause(cObject* p_object, int p_value)
{
	cSoundUnk0x34* listener = FUN_004b0dc0(p_object);
	if (listener != 0) {
		listener->m_unk0x04 = p_value;
	}
}

// FUNCTION: LEGORACERS2 0x4b0cc0
void cPS2SoundInterface::ListenerReverb(cObject* p_object, int p_value)
{
	cSoundUnk0x34* listener = FUN_004b0dc0(p_object);
	if (listener != 0) {
		listener->m_unk0x30 = p_value;
	}
}

// Sets two values of a listener, each limited to 0 - 1.
// FUNCTION: LEGORACERS2 0x4b0ce0
void cPS2SoundInterface::ListenerVol(cObject* p_object, float p_unk0x28, float p_unk0x2c)
{
	cSoundUnk0x34* listener = FUN_004b0dc0(p_object);
	if (listener != 0) {
		float value28 = p_unk0x28;
		if (value28 < 0.0f || value28 > 1.0f) {
			if (value28 < 0.0f) {
				value28 = 0.0f;
			}
			else {
				value28 = 1.0f;
			}
		}
		listener->m_unk0x28 = value28;
		float value2c = p_unk0x2c;
		if (value2c < 0.0f || value2c > 1.0f) {
			if (value2c < 0.0f) {
				value2c = 0.0f;
			}
			else {
				value2c = 1.0f;
			}
		}
		listener->m_unk0x2c = value2c;
	}
}

// FUNCTION: LEGORACERS2 0x4b0d80
void cPS2SoundInterface::FUN_004b0d80()
{
	int i = 0;
	cSoundUnk0x34* listener = m_unk0x249fc;
	for (; i < 8; i++, listener++) {
		listener->FUN_004b0fc0();
		listener->m_unk0x08 = i;
	}
}

// FUNCTION: LEGORACERS2 0x4b0da0
cSoundUnk0x34* cPS2SoundInterface::FUN_004b0da0()
{
	int i = 0;
	cSoundUnk0x34* listener = m_unk0x249fc;
	for (; i < 8; i++, listener++) {
		if (listener->m_unk0x00 == 0) {
			return listener;
		}
	}

	return 0;
}

// FUNCTION: LEGORACERS2 0x4b0dc0
cSoundUnk0x34* cPS2SoundInterface::FUN_004b0dc0(cObject* p_object)
{
	int i = 0;
	cSoundUnk0x34* listener = m_unk0x249fc;
	for (; i < 8; i++, listener++) {
		if (listener->m_unk0x00 != 0 && listener->m_unk0x24 == p_object) {
			return listener;
		}
	}

	return 0;
}

// The position of the listener nearest to a position. As in the original, the result is an
// uninitialised vector when there is no listener (same frame, so the same stack contents).
// FUNCTION: LEGORACERS2 0x4b0df0
void cPS2SoundInterface::FUN_004b0df0(const Vector* p_pos, Vector* p_out)
{
	float nearest = 900001000.0f;
	Vector best; // original: returns an uninitialised vector when no listener qualifies
	for (int i = 0; i < 8; i++) {
		Vector pos = *p_pos;
		if (m_unk0x249fc[i].m_unk0x00 != 0 && m_unk0x249fc[i].m_unk0x04 == 0 && m_unk0x249fc[i].m_unk0x24 != 0) {
			Vector listener;
			FUN_004f11e0(m_unk0x249fc[i].m_unk0x24, &listener);
			float dx = pos.m_x - listener.m_x;
			float dy = pos.m_y - listener.m_y;
			float dz = pos.m_z - listener.m_z;
			float distance = dx * dx + dy * dy + dz * dz;
			if (distance < nearest) {
				best = listener;
				nearest = distance;
			}
		}
	}

	*p_out = best;
}

// The listener nearest to a position.
// FUNCTION: LEGORACERS2 0x4b0ed0
void cPS2SoundInterface::FUN_004b0ed0(const Vector* p_pos, cSoundUnk0x34** p_out)
{
	float nearest = 1000000000.0f;
	for (int i = 0; i < 8; i++) {
		Vector pos = *p_pos;
		if (m_unk0x249fc[i].m_unk0x00 != 0 && m_unk0x249fc[i].m_unk0x04 == 0 && m_unk0x249fc[i].m_unk0x24 != 0) {
			Vector listener;
			FUN_004f11e0(m_unk0x249fc[i].m_unk0x24, &listener);
			float dx = pos.m_x - listener.m_x;
			float dy = pos.m_y - listener.m_y;
			float dz = pos.m_z - listener.m_z;
			float distance = dx * dx + dy * dy + dz * dz;
			if (distance < nearest) {
				nearest = distance;
				*p_out = &m_unk0x249fc[i];
			}
		}
	}
}

// FUNCTION: LEGORACERS2 0x4b0f90
int cPS2SoundInterface::FUN_004b0f90()
{
	return m_unk0x24b9c > 0;
}

// FUNCTION: LEGORACERS2 0x4b0fa0
cSoundUnk0x34::cSoundUnk0x34()
{
	FUN_004b0fc0();
}

// FUNCTION: LEGORACERS2 0x4b0fc0
void cSoundUnk0x34::FUN_004b0fc0()
{
	m_unk0x00 = 0;
	m_unk0x04 = 0;
	String24 name(g_emptyName);
	m_unk0x24 = 0;
	m_name = name;
	m_unk0x30 = 0;
	m_unk0x28 = 0;
	m_unk0x2c = 0;
}

// The destructor forwards to 0x4b1010, which forwards to the reset (two tail jumps).
// FUNCTION: LEGORACERS2 0x4b1000
cSoundUnk0x34::~cSoundUnk0x34()
{
	FUN_004b1010();
}

// FUNCTION: LEGORACERS2 0x4b1010
void cSoundUnk0x34::FUN_004b1010()
{
	FUN_004b0fc0();
}

// Shuts the driver down: releases every voice and sample buffer, reports what is still in use and
// deletes the driver.
// FUNCTION: LEGORACERS2 0x4b1020
void cPS2SoundInterface::Suspend()
{
	if (m_suspended == 0 && m_disabled == 0) {
		if (m_unk0x24ba0 != 0 && m_unk0x24ba4 != 0) {
			m_unk0x24ba4->FUN_004f2ea0();
		}

		if (m_unk0x2486c != 0 && m_unk0x249f4 != 0) {
			m_unk0x249f4->FUN_004f1bc0();
		}

		int i;
		for (i = 0; i < 0x200; i++) {
			if (m_voices[i].m_active != 0) {
				g_soundDriver->ReleaseSound(&m_voices[i]);
			}
		}

		for (i = 0; i < 0x100; i++) {
			if (m_samples[i].m_unk0x84 != 0) {
				g_soundDriver->DestroyBuffer(&m_samples[i].m_unk0x90);
			}
		}

		for (i = 0; i < 0x200; i++) {
			if (m_voices[i].m_unk0xc4 != 0 || m_voices[i].m_buffer != 0) {
				MyPrintf("Monkeys on fire: %s", m_voices[i].m_ownerName.m_name);
			}
		}

		for (i = 0; i < 0x100; i++) {
			if (m_samples[i].m_unk0x90 != 0) {
				MyPrintf("Monkeys exploding: %s %x", m_samples[i].m_name.m_name, m_samples[i].m_unk0x90);
			}
		}

		cMemorySystem::GetMemorySys()->m_useCrt = 1;
		if (g_soundDriver != 0) {
			delete g_soundDriver;
			g_soundDriver = 0;
		}

		cMemorySystem::GetMemorySys()->m_useCrt = 0;
		m_suspended = 1;
	}
}

// Creates the driver for the current mode again and gives it the buffers of the samples and voices.
// FUNCTION: LEGORACERS2 0x4b1150
void cPS2SoundInterface::Restore()
{
	int i;
	cMemorySystem::GetMemorySys()->m_useCrt = 1;
	switch (m_mode) {
	case cSoundInterface::eSoundQuality_Mono:
		g_soundDriver = new cSoundMono(g_soundHwnd);
		if (!g_soundDriver->m_ok) {
			m_disabled = 1;
			if (g_soundDriver) {
				delete g_soundDriver;
				g_soundDriver = NULL;
			}
		}
		break;
	case cSoundInterface::eSoundQuality_Stereo:
		g_soundDriver = new cSoundStereo(g_soundHwnd);
		if (!g_soundDriver->m_ok) {
			SetQuality(eSoundQuality_Mono);
		}
		break;
	case cSoundInterface::eSoundQuality_3D:
		g_soundDriver = new cSound3D(g_soundHwnd);
		if (!g_soundDriver->m_ok) {
			SetQuality(eSoundQuality_Stereo);
		}
		break;
	case cSoundInterface::eSoundQuality_Off:
		m_disabled = 1;
		if (g_soundDriver) {
			delete g_soundDriver;
			g_soundDriver = NULL;
		}
		break;
	default:
		g_soundDriver = new cSoundStereo(g_soundHwnd);
		if (!g_soundDriver->m_ok) {
			SetQuality(eSoundQuality_Mono);
		}
		break;
	}

	cMemorySystem::GetMemorySys()->m_useCrt = 0;
	if (m_disabled == 0) {
		for (i = 0; i < 0x100; i++) {
			if (m_samples[i].m_unk0x84 != 0 && &m_samples[i] != 0) {
				m_samples[i].FUN_004b0ad0(m_samples[i].m_name);
				int len = m_samples[i].m_unk0x88;
				m_samples[i].m_unk0x90 = g_soundDriver->CreateBuffer(m_samples[i].m_unk0x8c, len);
				m_samples[i].FUN_004b0bd0();
			}
		}

		for (i = 0; i < 0x200; i++) {
			if (m_voices[i].m_sample != 0) {
				m_voices[i].m_buffer = g_soundDriver->DuplicateBuffer(m_voices[i].m_sample->m_unk0x90);
			}

			if (m_voices[i].m_unk0x38 != 0) {
				m_voices[i].StartSound();
			}
		}

		if (m_unk0x24ba0 != 0 && m_unk0x24ba4 != 0) {
			m_unk0x24ba4->FUN_004f2ec0((LPDIRECTSOUND) g_soundDriver->m_ds, 0x5622, 1);
		}

		if (m_unk0x2486c != 0 && m_unk0x249f4 != 0) {
			m_unk0x249f4->FUN_004f1c00((IDirectSound*) g_soundDriver->m_ds, 0x5622, 2);
		}

		m_suspended = 0;
	}
}

// The last function of the unit in the original, and never folded with the identical extern cVertexBuffer::VTable0x3c
// (0x4ab5e0): a pick-any COMDAT (LINK folds only inside one kind), emitted at its definition because that comes after
// every user (an in-class body would be flushed with the vtable's first user, near the constructor).
// FUNCTION: LEGORACERS2 0x4b13d0
inline int cPS2SoundInterface::IsSuspended()
{
	return m_suspended;
}
