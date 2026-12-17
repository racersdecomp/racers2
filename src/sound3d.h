#ifndef SOUND3D_H
#define SOUND3D_H

#include "sounddevice.h"

// DirectSound 3D device (0x4ef910 - 0x4f04c0, sound3d.cpp), 0x24 bytes: a primary buffer with
// DSBCAPS_CTRL3D, an IDirectSound3DListener driven from the sound manager's first listener object
// and an IDirectSound3DBuffer per voice (cSoundVoice::m_unk0xc4). The name is a guess.
// Slots 0x14, 0x20, 0x24, 0x28, 0x2c, 0x34 are cSoundDevice's; slot 0x10 (0x4efd30) is defined in sound3d.cpp
// between CreateBuffer and ReleaseSound as in the original; cSoundStereo's identical copy folds with it.
// VTABLE: LEGORACERS2 0x536f50
// SIZE 0x24
class cSound3D : public cSoundDevice {
public:
	cSound3D(HWND p_hwnd);
	virtual ~cSound3D();                                                // vtable+0x00 (0x4ef970)
	virtual void Init(HWND p_hwnd);                                     // vtable+0x04
	virtual void Shutdown();                                            // vtable+0x08
	virtual IDirectSoundBuffer* CreateBuffer(void* p_wav, int p_unused); // vtable+0x0c
	virtual void DestroyBuffer(IDirectSoundBuffer** p_buf);              // vtable+0x10 (0x4efd30)
	virtual void ReleaseSound(cSoundInstance* p_sound);                 // vtable+0x18
	virtual void VTable0x1c();                                          // vtable+0x1c update the listener
	virtual int SetFrequency(IDirectSoundBuffer* p_buf, int p_freq);    // vtable+0x30
	virtual void Update(cSoundInstance* p_sound);                       // vtable+0x38 per-voice 3D update

	void Create3DBuffer(cSoundInstance* p_sound); // a voice's 3D buffer with its min/max distance. UNSURE-NAME

	IUnknown* m_unk0x10;                   // 0x10 (never set)
	IDirectSound3DListener* m_listener;    // 0x14
	IUnknown* m_unk0x18;                   // 0x18
	IUnknown* m_unk0x1c;                   // 0x1c
	IUnknown* m_unk0x20;                   // 0x20
};

#endif // SOUND3D_H
