#ifndef SOUNDDEVICE_H
#define SOUNDDEVICE_H

#include <windows.h>
#include <dsound.h>

#include "soundmanager.h"

// A playing sound is a cSoundVoice (soundmanager.h); the devices read its position (m_unk0x10),
// owner (m_owner, m_unk0x48), volume (0x84 m_pan), range (0x88, 0x8c), 0xb4, flags and buffer.
typedef cSoundVoice cSoundInstance;

// Abstract DirectSound device, 0x10 bytes. The names are guesses.
// VTABLE: LEGORACERS2 0x536f8c
class cSoundDevice {
public:
	cSoundDevice() : m_ds(0), m_primary(0), m_ok(0) {}
	virtual ~cSoundDevice() {}                                // vtable+0x00 (0x4ef9b0)
	virtual void Init(HWND p_hwnd) = 0;                       // vtable+0x04
	virtual void Shutdown();                              // vtable+0x08
	virtual IDirectSoundBuffer* CreateBuffer(void* p_wav, int p_unused); // vtable+0x0c
	virtual void DestroyBuffer(IDirectSoundBuffer** p_buf) = 0; // vtable+0x10
	virtual IDirectSoundBuffer* DuplicateBuffer(IDirectSoundBuffer* p_buf); // vtable+0x14
	virtual void ReleaseSound(cSoundInstance* p_sound) = 0;   // vtable+0x18
	virtual void VTable0x1c() = 0;                            // vtable+0x1c
	virtual int VTable0x20(void* p_wav, int p_unused);                            // vtable+0x20
	virtual int Play(IDirectSoundBuffer* p_buf, int p_loop); // vtable+0x24
	virtual int StopBuffer(IDirectSoundBuffer* p_buf);    // vtable+0x28
	virtual int IsPlaying(IDirectSoundBuffer* p_buf);     // vtable+0x2c
	virtual int SetFrequency(IDirectSoundBuffer* p_buf, int p_freq); // vtable+0x30
	virtual int Rewind(IDirectSoundBuffer* p_buf);        // vtable+0x34
	virtual void Update(cSoundInstance* p_sound) = 0;         // vtable+0x38

	IDirectSound8* m_ds;               // 0x04
	IDirectSoundBuffer* m_primary;     // 0x08
	int m_ok;                          // 0x0c
};

// Not decompiled yet (placeholders in stubs.cpp); all cdecl. FUN_005033c0 / FUN_00503390 (zero /
// copy memory) and FUN_00503340 (linear volume to a log scale): soundmanager.h.
int FUN_00502fc0(void* p_wav, WAVEFORMATEX** p_format, void** p_data, int* p_length, int* p_bits); // parse a WAV/AIFF image
void FUN_00502f40(void* p_dst, const void* p_src, int p_count, int p_bits);                       // copy samples (8-bit: sign flip, 16: byte swap)

// DirectSound 3D device (0x4ef910 - 0x4f04c0, not decompiled; placeholders in stubs.cpp).
// SIZE 0x24
class cSoundDriver0x4ef930 : public cSoundDevice {
public:
	cSoundDriver0x4ef930(HWND p_hwnd);
	void Init(HWND p_hwnd);
	void DestroyBuffer(IDirectSoundBuffer** p_buf);
	void ReleaseSound(cSoundInstance* p_sound);
	void VTable0x1c();
	void Update(cSoundInstance* p_sound);

	int m_unk0x10[5]; // 0x10
};

#endif // SOUNDDEVICE_H
