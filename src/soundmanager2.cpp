#include "soundmanager.h"

#include "commentaryplayer.h"
#include "debug.h"
#include "engineconsts.h"
#include "file.h"
#include "memmanager.h"
#include "objectaccess.h"
#include "objectlist.h"
#include "sound3d.h"
#include "sounddevice.h"
#include "soundmono.h"
#include "soundstereo.h"
#include "wavstream.h"

#include <string.h>

// The second half of the sound manager unit (0x4af290 - 0x4b13e0): the loaded samples, the listeners
// and the driver (re)start and shut down. The first half is soundmanager.cpp.

// Finds the loaded sample of a file name.
// FUNCTION: LEGORACERS2 0x4b0800
cSoundSample* cPS2SoundInterface::FUN_004b0800(const char* p_name)
{
	for (int i = 0; i < 0x100; i++) {
		cSoundSample* p = &m_samples[i];
		if (p->m_unk0x84 != 0 && strcmp(p->m_name.m_name, p_name) == 0) {
			return p;
		}
	}

	return 0;
}

// Finds a sample slot that is not in use.
// FUNCTION: LEGORACERS2 0x4b0870
cSoundSample* cPS2SoundInterface::FUN_004b0870()
{
	int i = 0;
	cSoundSample* p = m_samples;
	for (; i < 0x100; i++, p++) {
		if (p->m_unk0x84 == 0) {
			return p;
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

		sample->m_unk0x90 = (int) g_soundDriver->CreateBuffer((void*) sample->m_unk0x8c, sample->m_unk0x88);
		sample->m_frequency = g_soundDriver->VTable0x20((void*) sample->m_unk0x8c, sample->m_unk0x88);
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

	_strlwr(p_dest);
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
	m_name.FUN_004a23e0(g_unk0x553888);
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
		g_soundDriver->DestroyBuffer((IDirectSoundBuffer**) &m_unk0x90);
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
	cFile file(p_name.m_name, 0, &result);
	if (result == 0) {
		return 0;
	}

	m_unk0x88 = file.FUN_004a22c0();
	if (m_unk0x88 <= 0) {
		return 0;
	}

	cMemorySystem::GetInstance()->m_useCrt = 1;
	m_unk0x8c = (int) operator new(m_unk0x88);
	cMemorySystem::GetInstance()->m_useCrt = 0;
	if (m_unk0x8c == 0) {
		return 0;
	}

	if (file.FUN_004a2290((void*) m_unk0x8c, m_unk0x88, 1) == 0) {
		return 0;
	}

	file.FUN_004a22b0();
	return 1;
}

// Frees the loaded file data.
// FUNCTION: LEGORACERS2 0x4b0bd0
void cSoundSample::FUN_004b0bd0()
{
	if (m_unk0x8c != 0) {
		cMemorySystem::GetInstance()->m_useCrt = 1;
		operator delete((void*) m_unk0x8c);
		cMemorySystem::GetInstance()->m_useCrt = 0;
		m_unk0x8c = 0;
		m_unk0x88 = 0;
	}
}

// Adds a listener (the camera) under an object.
// FUNCTION: LEGORACERS2 0x4b0c20
void cPS2SoundInterface::VTable0x70(sName24* p_name, cObject* p_owner)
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
void cPS2SoundInterface::VTable0x74(cObject* p_object)
{
	cSoundUnk0x34* listener = FUN_004b0dc0(p_object);
	if (listener != 0) {
		listener->m_unk0x00 = 0;
		m_unk0x24b9c--;
		if (m_unk0x24b9c < 0) {
			FUN_004ab2a0("Invalid amount of listeners <0");
		}
	}
}

// FUNCTION: LEGORACERS2 0x4b0ca0
void cPS2SoundInterface::VTable0x78(cObject* p_object, int p_value)
{
	cSoundUnk0x34* listener = FUN_004b0dc0(p_object);
	if (listener != 0) {
		listener->m_unk0x04 = p_value;
	}
}

// FUNCTION: LEGORACERS2 0x4b0cc0
void cPS2SoundInterface::VTable0x7c(cObject* p_object, int p_value)
{
	cSoundUnk0x34* listener = FUN_004b0dc0(p_object);
	if (listener != 0) {
		listener->m_unk0x30 = p_value;
	}
}

// Sets two values of a listener, each limited to 0 - 1.
// FUNCTION: LEGORACERS2 0x4b0ce0
void cPS2SoundInterface::VTable0x80(cObject* p_object, float p_a, float p_b)
{
	cSoundUnk0x34* listener = FUN_004b0dc0(p_object);
	if (listener != 0) {
		float a = p_a;
		if (a < 0.0f) {
			a = 0.0f;
		}
		else if (a > 1.0f) {
			a = 1.0f;
		}
		listener->m_unk0x28 = a;
		float b = p_b;
		if (!(b < 0.0f)) {
			if (b > 1.0f) {
				b = 1.0f;
			}
		}
		else {
			b = 0.0f;
		}
		listener->m_unk0x2c = b;
	}
}

// FUNCTION: LEGORACERS2 0x4b0d80
void cPS2SoundInterface::FUN_004b0d80()
{
	int i = 0;
	cSoundUnk0x34* p = m_unk0x249fc;
	for (; i < 8; i++, p++) {
		p->FUN_004b0fc0();
		p->m_unk0x08 = i;
	}
}

// FUNCTION: LEGORACERS2 0x4b0da0
cSoundUnk0x34* cPS2SoundInterface::FUN_004b0da0()
{
	int i = 0;
	cSoundUnk0x34* p = m_unk0x249fc;
	for (; i < 8; i++, p++) {
		if (p->m_unk0x00 == 0) {
			return p;
		}
	}

	return 0;
}

// FUNCTION: LEGORACERS2 0x4b0dc0
cSoundUnk0x34* cPS2SoundInterface::FUN_004b0dc0(cObject* p_object)
{
	int i = 0;
	cSoundUnk0x34* p = m_unk0x249fc;
	for (; i < 8; i++, p++) {
		if (p->m_unk0x00 != 0 && p->m_unk0x24 == p_object) {
			return p;
		}
	}

	return 0;
}

// The position of the listener nearest to a position. As in the original, the result is an
// uninitialised vector when there is no listener (same frame, so the same stack contents).
// FUNCTION: LEGORACERS2 0x4b0df0
void cPS2SoundInterface::FUN_004b0df0(const sVec3* p_pos, sVec3* p_out)
{
	float nearest = 900001000.0f;
	sVec3 best; // original: returns an uninitialised vector when no listener qualifies
	for (int i = 0; i < 8; i++) {
		sVec3 pos = *p_pos;
		if (m_unk0x249fc[i].m_unk0x00 != 0 && m_unk0x249fc[i].m_unk0x04 == 0 && m_unk0x249fc[i].m_unk0x24 != 0) {
			sVec3 listener;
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
void cPS2SoundInterface::FUN_004b0ed0(const sVec3* p_pos, sSoundListener** p_out)
{
	float nearest = 1000000000.0f;
	for (int i = 0; i < 8; i++) {
		sVec3 pos = *p_pos;
		if (m_unk0x249fc[i].m_unk0x00 != 0 && m_unk0x249fc[i].m_unk0x04 == 0 && m_unk0x249fc[i].m_unk0x24 != 0) {
			sVec3 listener;
			FUN_004f11e0(m_unk0x249fc[i].m_unk0x24, &listener);
			float dx = pos.m_x - listener.m_x;
			float dy = pos.m_y - listener.m_y;
			float dz = pos.m_z - listener.m_z;
			float distance = dx * dx + dy * dy + dz * dz;
			if (distance < nearest) {
				nearest = distance;
				*p_out = (sSoundListener*) &m_unk0x249fc[i];
			}
		}
	}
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
	sName24 name(g_unk0x553888);
	m_unk0x24 = 0;
	m_name = name;
	m_unk0x30 = 0;
	m_unk0x28 = 0;
	m_unk0x2c = 0;
}

// The destructor forwards to 0x4b1010, which forwards to the reset (two tail jumps).
// match-only (G10): 0x4b1010 is most likely a member of cSoundUnk0x34; declaring one more member in
// soundmanager.h flips gameflow.cpp 0x4297d0's file-context tie, so it is a file-local __fastcall
// function here (same code: `this` arrives in ecx either way).
static void __fastcall FUN_004b1010(cSoundUnk0x34* p_this);

// FUNCTION: LEGORACERS2 0x4b1000
cSoundUnk0x34::~cSoundUnk0x34()
{
	FUN_004b1010(this);
}

// FUNCTION: LEGORACERS2 0x4b1010
static void __fastcall FUN_004b1010(cSoundUnk0x34* p_this)
{
	p_this->FUN_004b0fc0();
}

// Shuts the driver down: releases every voice and sample buffer, reports what is still in use and
// deletes the driver.
// FUNCTION: LEGORACERS2 0x4b1020
void cPS2SoundInterface::VTable0x04()
{
	if (m_unk0x08 == 0 && m_disabled == 0) {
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
				g_soundDriver->DestroyBuffer((IDirectSoundBuffer**) &m_samples[i].m_unk0x90);
			}
		}

		for (i = 0; i < 0x200; i++) {
			if (m_voices[i].m_unk0xc4 != 0 || m_voices[i].m_buffer != 0) {
				FUN_004ab3b0("Monkeys on fire: %s", m_voices[i].m_ownerName.m_name);
			}
		}

		for (i = 0; i < 0x100; i++) {
			if (m_samples[i].m_unk0x90 != 0) {
				FUN_004ab3b0("Monkeys exploding: %s %x", m_samples[i].m_name.m_name, m_samples[i].m_unk0x90);
			}
		}

		cMemorySystem::GetInstance()->m_useCrt = 1;
		if (g_soundDriver != 0) {
			delete g_soundDriver;
			g_soundDriver = 0;
		}

		cMemorySystem::GetInstance()->m_useCrt = 0;
		m_unk0x08 = 1;
	}
}

// Creates the driver for the current mode again and gives it the buffers of the samples and voices.
// FUNCTION: LEGORACERS2 0x4b1150
void cPS2SoundInterface::VTable0x0c()
{
	int i;
	cMemorySystem::GetInstance()->m_useCrt = 1;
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

	cMemorySystem::GetInstance()->m_useCrt = 0;
	if (m_disabled == 0) {
		for (i = 0; i < 0x100; i++) {
			if (m_samples[i].m_unk0x84 != 0 && &m_samples[i] != 0) {
				m_samples[i].FUN_004b0ad0(m_samples[i].m_name);
				int len = m_samples[i].m_unk0x88;
				m_samples[i].m_unk0x90 = (int) g_soundDriver->CreateBuffer((void*) m_samples[i].m_unk0x8c, len);
				m_samples[i].FUN_004b0bd0();
			}
		}

		for (i = 0; i < 0x200; i++) {
			if (m_voices[i].m_sample != 0) {
				m_voices[i].m_buffer = g_soundDriver->DuplicateBuffer((IDirectSoundBuffer*) m_voices[i].m_sample->m_unk0x90);
			}

			if (m_voices[i].m_unk0x38 != 0) {
				m_voices[i].VTable0x34();
			}
		}

		if (m_unk0x24ba0 != 0 && m_unk0x24ba4 != 0) {
			m_unk0x24ba4->FUN_004f2ec0((LPDIRECTSOUND) g_soundDriver->m_ds, 0x5622, 1);
		}

		if (m_unk0x2486c != 0 && m_unk0x249f4 != 0) {
			m_unk0x249f4->FUN_004f1c00((IDirectSound*) g_soundDriver->m_ds, 0x5622, 2);
		}

		m_unk0x08 = 0;
	}
}
