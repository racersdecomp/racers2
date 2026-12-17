#ifndef SOUNDMANAGER_H
#define SOUNDMANAGER_H

#include <windows.h>
#include <mmsystem.h>
#include <dsound.h>

#include "maths.h"
#include "name.h"

// Sound manager (0x4af290 - ~0x4b1550, continued at ~0x4ee700 - 0x4ef550). The names are guesses:
// the class mixes and positions sound effects ("SSFX" in its strings), owns a sound driver and
// plays through DirectSound buffers. cSoundInterface::GetSoundSystem (0x4af2f0) is its accessor.

class cObject;

// Sound output back end (cSoundDevice, sounddevice.h), chosen by cPS2SoundInterface's mode: cSoundMono
// (0x4f0aa0), cSoundStereo (0x4f04e0) or the 3D device cSound3D (sound3d.h).
class cSoundDevice;

// Loaded sound sample, 0x100 of them in cPS2SoundInterface (methods at 0x4b0a20 - 0x4b0bd0).
// SIZE 0x98
class cSoundSample {
public:
	cSoundSample();  // 0x4b0a20
	~cSoundSample(); // 0x4b0a80

	void FUN_004b0a40(); // reset
	void FUN_004b0a90(); // release
	int FUN_004b0ad0(sFileName p_name); // load the file into m_unk0x8c (the name is passed by value)
	void FUN_004b0bd0(); // free the loaded file

	int m_refCount;      // 0x00
	sFileName m_name;    // 0x04
	int m_unk0x84;       // 0x84
	int m_unk0x88;       // 0x88
	void* m_unk0x8c;     // 0x8c file data
	IDirectSoundBuffer* m_unk0x90; // 0x90 driver data
	int m_frequency;     // 0x94
};

// SIZE 0x34 (methods at 0x4b0fa0 - 0x4b1010)
class cSoundUnk0x34 {
public:
	cSoundUnk0x34();  // 0x4b0fa0
	~cSoundUnk0x34(); // 0x4b1000

	void FUN_004b0fc0(); // reset
	void FUN_004b1010(); // forwards to FUN_004b0fc0 (the destructor's body)

	int m_unk0x00;     // 0x00
	int m_unk0x04;     // 0x04
	int m_unk0x08;     // 0x08
	String24 m_name;    // 0x0c
	cObject* m_unk0x24; // 0x24 the object the listener follows
	float m_unk0x28;   // 0x28
	float m_unk0x2c;   // 0x2c
	int m_unk0x30;     // 0x30
};

// cSoundVoice::m_unk0xb0, the phase of the on / off cycle. UNSURE-NAME.
enum eVoiceFade { eVoiceFade_Waiting, eVoiceFade_Out, eVoiceFade_In };

// Interface of a playing sound. Only the destructor is not pure.
// VTABLE: LEGORACERS2 0x535b8c
class cSoundVoiceBase {
public:
	virtual ~cSoundVoiceBase() {}
	virtual void SetPriority(unsigned int p_priority) = 0;
	virtual void SetFlags(unsigned int p_flags) = 0;
	virtual void SetOffTimes(float p_min, float p_max) = 0;
	virtual void SetOnTimes(float p_min, float p_max) = 0;
	virtual void SetFadeTimes(float p_fadeIn, float p_fadeOut) = 0;
	virtual void SetVol(float p_volume, float p_pan) = 0;
	virtual void SetPitch(float p_pitch) = 0;
	virtual void SetPosition(float p_x, float p_y, float p_z) = 0;
	virtual void SetVelocity(float p_x, float p_y, float p_z) = 0;
	virtual void SetDirection(float p_x, float p_y, float p_z) = 0;
	virtual void SetObjectDistances(float p_unused, float p_minDist) = 0;
	virtual int GetSoundIndex() = 0;
	virtual void StartSound() = 0;
	virtual void StopSound() = 0;
	virtual void AllowReverb(int p_flag) = 0;
};

// One of the 0x200 voices in cPS2SoundInterface.
// VTABLE: LEGORACERS2 0x535b4c
// SIZE 0xd8
class cSoundVoice : public cSoundVoiceBase {
public:
	cSoundVoice();
	~cSoundVoice();

	void SetPriority(unsigned int p_priority);           // vtable+0x04
	void SetFlags(unsigned int p_flags);              // vtable+0x08
	void SetOffTimes(float p_min, float p_max);          // vtable+0x0c
	void SetOnTimes(float p_min, float p_max);          // vtable+0x10
	void SetFadeTimes(float p_fadeIn, float p_fadeOut);   // vtable+0x14
	void SetVol(float p_volume, float p_pan);       // vtable+0x18
	void SetPitch(float p_pitch);                     // vtable+0x1c
	void SetPosition(float p_x, float p_y, float p_z);   // vtable+0x20
	void SetVelocity(float p_x, float p_y, float p_z);   // vtable+0x24
	void SetDirection(float p_x, float p_y, float p_z);   // vtable+0x28
	void SetObjectDistances(float p_unused, float p_minDist);   // vtable+0x2c
	int GetSoundIndex();                                   // vtable+0x30
	void StartSound();                                  // vtable+0x34 play
	void StopSound();                                  // vtable+0x38 stop
	void AllowReverb(int p_flag);                        // vtable+0x3c

	void FUN_004b03b0(); // reset
	void FUN_004b04e0(); // release and reset
	void FUN_004b0500(); // release // PS2? cPS2SoundInterface::CdStopTrack

	Vector m_pos;                 // 0x04
	Vector m_unk0x10;             // 0x10
	Vector m_direction;             // 0x1c
	int m_index;                 // 0x28
	int m_active;                // 0x2c
	int m_unk0x30;               // 0x30
	int m_unk0x34;               // 0x34
	int m_unk0x38;               // 0x38 audible this frame
	int m_unk0x3c;               // 0x3c
	int m_unk0x40;               // 0x40
	cObject* m_owner;            // 0x44
	int m_unk0x48;               // 0x48 0 for "NON C OBJECT"
	String24 m_ownerName;         // 0x4c
	String24 m_name;              // 0x64
	float m_pitch;               // 0x7c
	float m_volume;              // 0x80
	float m_pan;                 // 0x84
	float m_unk0x88;             // 0x88
	float m_minDistance;             // 0x8c
	float m_unk0x90;             // 0x90
	float m_unk0x94;             // 0x94
	float m_unk0x98;             // 0x98
	float m_unk0x9c;             // 0x9c
	float m_unk0xa0;             // 0xa0
	float m_unk0xa4;             // 0xa4
	float m_unk0xa8;             // 0xa8
	float m_unk0xac;             // 0xac
	int m_unk0xb0;               // 0xb0
	float m_unk0xb4;             // 0xb4
	unsigned int m_flags;        // 0xb8
	cSoundSample* m_sample;      // 0xbc
	LPDIRECTSOUNDBUFFER m_buffer; // 0xc0
	IDirectSound3DBuffer* m_unk0xc4; // 0xc4 the voice's 3D buffer (QueryInterface result, released as IUnknown)
	int m_unk0xc8;               // 0xc8
	int m_frequency;             // 0xcc
	cSoundVoice* m_next;         // 0xd0
	float m_distance;            // 0xd4
};

// Description of a sound effect passed to cPS2SoundInterface::VTable0x34 (PS2 sInitSoundEffect, SfxAddSound's
// argument; PS2 has its constructor out of line in Rain.cpp, 488 bytes). The inline constructor is what
// cCollisionSFXManager (0x43ca10) expands. The name enters the .bss order key of every function-local static of
// this type (rule D17; cFireWork::Initialise's statics, b213).
// SIZE 0x118
struct sInitSoundEffect {
	// p_unk0xd8: 1 everywhere except the start-light sounds (0x40f7e0) and the HUD's "Power spin" (0x42e070), built with 0.
	// Argument order (name, file, owner) as the PS2 build's sInitSoundEffect constructor; the original's callers
	// build their temporaries right to left: owner, file, name (0x496860).
	sInitSoundEffect(const String24& p_name, const sFileName& p_file, const String24& p_ownerName, int p_unk0xd8 = 1)
		: m_ownerName(p_ownerName), m_name(p_name), m_file(p_file), m_volume(1.0f), m_pan(1.0f), m_pitch(1.0f),
		  m_unk0xd4(0), m_unk0xd8(p_unk0xd8), m_unk0xdc(1), m_priority(5), m_unk0xe4(30.0f), m_unk0xe8(150.0f), m_unk0xec(0),
		  m_unk0xf0(0), m_unk0xf4(0), m_unk0xf8(0)
	{
		m_unk0xfc[0] = 0;
		m_unk0xfc[1] = 0;
		m_unk0xfc[2] = 0;
		m_unk0xfc[3] = 0;
		m_unk0xfc[4] = 0;
		m_unk0xfc[5] = 0;
		m_unk0x114 = 0;
		m_unk0xb0 = String24("Empty");
	}

	String24 m_ownerName;     // 0x00
	String24 m_name;          // 0x18
	sFileName m_file;        // 0x30
	String24 m_unk0xb0;       // 0xb0
	float m_volume;          // 0xc8
	float m_pan;             // 0xcc
	float m_pitch;           // 0xd0
	int m_unk0xd4;           // 0xd4
	int m_unk0xd8;           // 0xd8
	int m_unk0xdc;           // 0xdc
	unsigned int m_priority; // 0xe0
	float m_unk0xe4;         // 0xe4
	float m_unk0xe8;         // 0xe8
	int m_unk0xec;           // 0xec
	int m_unk0xf0;           // 0xf0
	int m_unk0xf4;           // 0xf4
	int m_unk0xf8;           // 0xf8
	float m_unk0xfc[6];      // 0xfc
	int m_unk0x114;          // 0x114
};

class cWavStream; // streamed music player (0xb0 bytes, 0x4f13e0 - 0x4f2110): wavstream.h

// Speech commentary player (Ogg Vorbis stream, 0x42f8 bytes, 0x4f2110 - 0x4f2ec0),
// cPS2SoundInterface::m_unk0x24ba4: commentaryplayer.h.
class cUnk0x4f2110;

class cPS2SoundInterface;

// PS2 cSoundInterface (slots 1-3: Suspend / IsSuspended / Restore, PS2 names). Interface of the sound manager. Slots 1-3 and 38 are trivial, the rest pure.
// VTABLE: LEGORACERS2 0x535a9c
class cSoundInterface {
public:
	static cPS2SoundInterface* GetSoundSystem(int p_create); // 0x4af2f0 (PS2 cSoundInterface::GetSoundSystem)
	static int GetReverbType(); // 0x43dcd0 (PS2 cSoundInterface::GetReverbType)
	// PS2 enum name (from the mangled GetQuality / SetQuality); enumerator names UNSURE-NAME, from the driver each
	// value creates ("/nosfx" selects Off).
	enum SoundQuality { eSoundQuality_Mono, eSoundQuality_Stereo, eSoundQuality_3D, eSoundQuality_Off };
	virtual ~cSoundInterface() {}
	// FUNCTION: LEGORACERS2 0x4038d0 FOLDED
	virtual void Suspend() {}
	// FUNCTION: LEGORACERS2 0x403910 FOLDED
	virtual int IsSuspended() { return 0; }
	// FUNCTION: LEGORACERS2 0x4038d0 FOLDED
	virtual void Restore() {}
	virtual void GetQuality(int* p_mode) = 0;
	virtual void SetQuality(int p_mode) = 0;
	virtual void CreateSoundSample() = 0;
	virtual void UpdateSoundSystem(int p_time) = 0;
	virtual void MasterSetVolume(float p_volume, float p_unk) = 0;
	virtual void MasterGetVolume(float* p_volume, float* p_unk) = 0;
	virtual void MasterSetReverb(float p_a, float p_b) = 0;
	virtual void MasterPauseSounds(int p_flag) = 0;
	virtual void MasterStopSounds(int, int) = 0;
	virtual void SfxAddSound(sInitSoundEffect* p_desc, void* p_owner, unsigned int p_unused) = 0;
	virtual void UpLoadAllSounds() = 0;
	virtual void SfxRemoveSound(cSoundVoice* p_voice) = 0;
	virtual void SfxRemoveAllFromObj(cObject* p_owner) = 0;
	virtual cSoundVoice* SfxGetSound(cObject* p_owner, const String24* p_name) = 0;
	virtual int GetSoundStatus(int p_index) = 0;
	virtual void SetCacheSizes(int, int, int) = 0;
	virtual void FlushCache(int) = 0;
	virtual void SetFileRootPath(const char* p_path) = 0;
	virtual void CdSetStreamingMusic(const char* p_path, int p_unused) = 0;
	virtual void CdPlayTrack(int p_track) = 0;
	virtual void CdStopTrack() = 0;
	virtual void CdPauseTrack(int p_pause) = 0;
	virtual void CdSetVol(float p_left, float p_right) = 0;
	virtual void CdGetVol(float* p_left, float* p_right) = 0;
	virtual void ListenerAdd(String24* p_name, cObject* p_owner) = 0; // registers a camera as listener
	virtual void ListenerRemove(cObject* p_object) = 0; // takes the camera that was registered
	virtual void ListenerPause(cObject* p_object, int p_value) = 0;
	virtual void ListenerReverb(cObject* p_object, int p_value) = 0;
	virtual void ListenerVol(cObject* p_object, float p_a, float p_b) = 0;
	virtual void StreamingSFXInit(int p_a, int p_unused1, int p_unused2) = 0;
	virtual void StreamingSFXVol(float p_volume) = 0;
	virtual void StreamingSFXPlay(int p_a, int p_b) = 0;
	virtual void StreamingSFXStop(int p_flush) = 0;
	virtual void StreamingSFXShutDown() = 0;
	// FUNCTION: LEGORACERS2 0x4038d0 FOLDED
	virtual void StreamingSFXMainLoop() {} // vtable+0x98
	virtual void MediaStreamInit(int p_format) = 0;
	virtual void MediaStreamShutdown() = 0;
	virtual void MediaStreamSample(const void* p_data, int p_size, int p_unused) = 0;
	int GetSecondsPerFrame(); // PS2 (no PC body; return type assumed)
	void ObjectGetFromName(String24); // PS2 (no PC body; return type assumed)
	void ObjectHasPhysics(void*); // PS2 (no PC body; return type assumed)
	void ObjectIsMobile(void*); // PS2 (no PC body; return type assumed)
};

// VTABLE: LEGORACERS2 0x5359f4
// SIZE 0x2a624
class cPS2SoundInterface : public cSoundInterface {
public:
	cPS2SoundInterface(int p_unused);
	~cPS2SoundInterface();

	// Slots 0x04 - 0x0c, 0x70 - 0x80 and 0x98 are outside 0x4af000 - 0x4b0800 and 0x4ee700 - 0x4ef630;
	// placeholder bodies.
	void Suspend();                                                       // vtable+0x04 0x4b1020 shut the driver down
	int IsSuspended();                                                    // vtable+0x08 0x4b13d0: inline, defined last in soundmanager.cpp
	void Restore();                                                       // vtable+0x0c 0x4b1150 (re)create the driver and the buffers
	void GetQuality(int* p_mode);                                         // vtable+0x10
	void SetQuality(int p_mode);                                          // vtable+0x14
	// FUNCTION: LEGORACERS2 0x4038d0 FOLDED
	void CreateSoundSample() {}                                                  // vtable+0x18
	void UpdateSoundSystem(int p_time);                                          // vtable+0x1c update
	void MasterSetVolume(float p_volume, float p_unk);                         // vtable+0x20
	void MasterGetVolume(float* p_volume, float* p_unk);                       // vtable+0x24
	void MasterSetReverb(float p_a, float p_b);                                // vtable+0x28
	void MasterPauseSounds(int p_flag);                                          // vtable+0x2c
	// FUNCTION: LEGORACERS2 0x4038e0 FOLDED
	void MasterStopSounds(int, int) {}                                          // vtable+0x30
	void SfxAddSound(sInitSoundEffect* p_desc, void* p_owner, unsigned int p_unused);  // vtable+0x34 play
	// FUNCTION: LEGORACERS2 0x4038d0 FOLDED
	void UpLoadAllSounds() {}                                                  // vtable+0x38
	void SfxRemoveSound(cSoundVoice* p_voice);                                // vtable+0x3c
	void SfxRemoveAllFromObj(cObject* p_owner);                                    // vtable+0x40
	cSoundVoice* SfxGetSound(cObject* p_owner, const String24* p_name);     // vtable+0x44
	int GetSoundStatus(int p_index);                                          // vtable+0x48
	// FUNCTION: LEGORACERS2 0x4aefe0 FOLDED
	void SetCacheSizes(int, int, int) {}                                     // vtable+0x4c
	// FUNCTION: LEGORACERS2 0x403930 FOLDED
	void FlushCache(int) {}                                               // vtable+0x50 0x4ef550 (empty)
	// FUNCTION: LEGORACERS2 0x403930 FOLDED
	void SetFileRootPath(const char*) {}                                         // vtable+0x54 0x403930 (empty)
	void CdSetStreamingMusic(const char* p_path, int p_unused);                    // vtable+0x58 music directory
	void CdPlayTrack(int p_track);                                         // vtable+0x5c play CD track
	void CdStopTrack();                                                    // vtable+0x60 stop CD
	void CdPauseTrack(int p_pause);                                         // vtable+0x64 pause / resume CD
	void CdSetVol(float p_left, float p_right);                         // vtable+0x68 set CD volume
	void CdGetVol(float* p_left, float* p_right);                       // vtable+0x6c get CD volume
	void ListenerAdd(String24* p_name, cObject* p_owner);                   // vtable+0x70 0x4b0c20 add a listener
	void ListenerRemove(cObject* p_object);                                   // vtable+0x74 0x4b0c60 remove it
	void ListenerPause(cObject* p_object, int p_value);                      // vtable+0x78 0x4b0ca0
	void ListenerReverb(cObject* p_object, int p_value);                      // vtable+0x7c 0x4b0cc0
	void ListenerVol(cObject* p_object, float p_a, float p_b);             // vtable+0x80 0x4b0ce0
	void StreamingSFXInit(int p_a, int p_unused1, int p_unused2);               // vtable+0x84 start commentary
	void StreamingSFXVol(float p_volume);                                           // vtable+0x88
	void StreamingSFXPlay(int p_a, int p_b);                                    // vtable+0x8c queue a sample
	void StreamingSFXStop(int p_flush);                                         // vtable+0x90 stop
	void StreamingSFXShutDown();                                                    // vtable+0x94 end commentary
	// FUNCTION: LEGORACERS2 0x4038d0 FOLDED
	void StreamingSFXMainLoop() {}                                                  // vtable+0x98 0x4038d0 (empty)
	void MediaStreamInit(int p_format);                                        // vtable+0x9c create stream buffer
	void MediaStreamShutdown();                                                    // vtable+0xa0 release stream buffer
	void MediaStreamSample(const void* p_data, int p_size, int p_unused);        // vtable+0xa4 stream data

	void FUN_004af4e0(); // init
	void FUN_004af860();
	void FUN_004af8d0();
	void FUN_004af980();
	void FUN_004b02d0();
	void FUN_004b0300();
	cSoundVoice* FUN_004b0320(); // free voice
	void FUN_004b07c0();
	void FUN_004b07e0();
	cSoundSample* FUN_004b0800(const char* p_name); // the loaded sample of that file name // PS2? cPS2SoundInterface::StreamingSFXVol
	cSoundSample* FUN_004b0870();                   // a free sample slot
	void FUN_004b09b0(char* p_dest, const char* p_src); // copy a file name, extension -> "aif", lower case // PS2? cPS2SoundInterface::StreamingSFXPlay
	cSoundSample* FUN_004b08a0(const char* p_file); // find or load a sample
	cSoundUnk0x34* FUN_004b0da0();                  // a free listener slot
	cSoundUnk0x34* FUN_004b0dc0(cObject* p_object); // the listener slot of an object
	void FUN_004b0d80();
	void FUN_004b0df0(const Vector* p_pos, Vector* p_out);
	void FUN_004b0ed0(const Vector* p_pos, cSoundUnk0x34** p_out); // nearest listener to a position?
	int FUN_004b0f90();                 // true while m_unk0x24b9c is positive (listener count?)
	int FUN_004ee880(int p_b, int p_a); // queue a commentary sample
	int FUN_004ee900();                 // play the next queued sample
	void FUN_004eec30();
	void FUN_004ef3b0(int p_track);     // play a music file in place of a CD track
	void FUN_004ef520();
	void FUN_004ef550(int);             // empty
	void FUN_004ef560(float p_left, float p_right);
	void FUN_004ef5a0(float* p_left, float* p_right);
	void FUN_004ef5c0();
	int FUN_004ef630(HRESULT p_result); // DirectSound error check

	int m_unk0x04;                    // 0x04
	int m_suspended;                    // 0x08
	int m_mode;                       // 0x0c
	int m_disabled;                   // 0x10
	float m_dt;                       // 0x14
	int m_unk0x18;                    // 0x18
	int m_maxVoices;                  // 0x1c
	cSoundVoice* m_list;              // 0x20 audible voices, by priority and distance
	float m_volume;                   // 0x24
	float m_unk0x28;                  // 0x28
	float m_unk0x2c;                  // 0x2c
	float m_unk0x30;                  // 0x30
	int m_unk0x34;                    // 0x34
	int m_unk0x38;                    // 0x38
	cSoundVoice m_voices[0x200];      // 0x3c
	cSoundSample m_samples[0x100];    // 0x1b03c
	char m_unk0x2483c[0x10];          // 0x2483c
	MCI_OPEN_PARMS m_mciOpen;         // 0x2484c
	int m_unk0x24860;                 // 0x24860 CD track
	int m_unk0x24864;                 // 0x24864 CD device open
	int m_unk0x24868;                 // 0x24868 music playing
	int m_unk0x2486c;                 // 0x2486c play music files instead of the CD
	int m_unk0x24870;                 // 0x24870 music player created
	char m_unk0x24874[0x80];          // 0x24874 music directory
	WCHAR m_unk0x248f4[0x80];         // 0x248f4 music file
	cWavStream* m_unk0x249f4;         // 0x249f4
	float m_unk0x249f8;               // 0x249f8 music volume
	cSoundUnk0x34 m_unk0x249fc[8];    // 0x249fc
	int m_unk0x24b9c;                 // 0x24b9c
	int m_unk0x24ba0;                 // 0x24ba0 commentary running
	cUnk0x4f2110* m_unk0x24ba4;       // 0x24ba4 commentary player
	int m_unk0x24ba8;                 // 0x24ba8 queue head
	int m_unk0x24bac;                 // 0x24bac queue length
	int m_unk0x24bb0[8];              // 0x24bb0
	int m_unk0x24bd0[8];              // 0x24bd0
	int m_unk0x24bf0[8];              // 0x24bf0
	LPDIRECTSOUNDBUFFER m_unk0x24c10; // 0x24c10 stream buffer
	int m_unk0x24c14;                 // 0x24c14 stream buffer playing
	int m_unk0x24c18;                 // 0x24c18
	int m_unk0x24c1c;                 // 0x24c1c stream buffer size
	int m_unk0x24c20;                 // 0x24c20 stream write position
	char m_unk0x24c24[0x2a624 - 0x24c24]; // 0x24c24 stream data
};


extern cSoundDevice* g_soundDriver; // 0x653124
extern HWND g_soundHwnd;           // 0x653128

// Copies and fills built from inline rep movs / rep stos (0x503390, 0x5033c0), and the
// volume-to-attenuation conversion (0x503340), in another unit.
void FUN_00503390(void* p_dst, const void* p_src, int p_size);
void FUN_005033c0(void* p_dst, int p_size);
float FUN_00503340(float p_volume);

void FUN_004af360();

#endif // SOUNDMANAGER_H
