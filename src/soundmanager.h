#ifndef SOUNDMANAGER_H
#define SOUNDMANAGER_H

#include <windows.h>
#include <dsound.h>

#include "maths.h"
#include "name.h"

// Sound manager (0x4af290 - ~0x4b1550, continued at ~0x4ee700 - 0x4ef550). The names are guesses:
// the class mixes and positions sound effects ("SSFX" in its strings), owns a sound driver and
// plays through DirectSound buffers. FUN_004af2f0 is its accessor.

class cObject;

// Sound output back end, chosen by cSoundManager's mode (0x4f0aa0, 0x4f04e0, 0x4ef930 construct
// the three variants). The name is a guess.
class cSoundDriver {
public:
	virtual ~cSoundDriver();                            // vtable+0x00
	virtual void VTable0x04();                          // vtable+0x04
	virtual void VTable0x08();                          // vtable+0x08
	virtual void VTable0x0c();                          // vtable+0x0c
	virtual void VTable0x10(int* p_data);               // vtable+0x10 release a sample's data
	virtual LPDIRECTSOUNDBUFFER VTable0x14(int p_data); // vtable+0x14 make a buffer for a sample
	virtual void VTable0x18(void* p_voice);             // vtable+0x18 release a voice's buffer
	virtual void VTable0x1c();                          // vtable+0x1c update
	virtual void VTable0x20();                          // vtable+0x20
	virtual void VTable0x24(LPDIRECTSOUNDBUFFER p_buffer, int p_loop); // vtable+0x24 play
	virtual void VTable0x28(LPDIRECTSOUNDBUFFER p_buffer); // vtable+0x28 stop
	virtual int VTable0x2c(LPDIRECTSOUNDBUFFER p_buffer); // vtable+0x2c is playing
	virtual void VTable0x30(LPDIRECTSOUNDBUFFER p_buffer, int p_frequency); // vtable+0x30
	virtual void VTable0x34(LPDIRECTSOUNDBUFFER p_buffer); // vtable+0x34 rewind
	virtual void VTable0x38(void* p_voice);             // vtable+0x38 apply voice parameters

	int m_unk0x04; // 0x04
	int m_unk0x08; // 0x08
	int m_unk0x0c; // 0x0c non-zero when the driver initialised
};

// SIZE 0x10
class cSoundDriver0x4f0aa0 : public cSoundDriver {
public:
	cSoundDriver0x4f0aa0(HWND p_hwnd);
};

// SIZE 0x10
class cSoundDriver0x4f04e0 : public cSoundDriver {
public:
	cSoundDriver0x4f04e0(HWND p_hwnd);
};

// SIZE 0x24
class cSoundDriver0x4ef930 : public cSoundDriver {
public:
	cSoundDriver0x4ef930(HWND p_hwnd);

	int m_unk0x10[5]; // 0x10
};

// Loaded sound sample, 0x100 of them in cSoundManager (methods at 0x4b0a20 - 0x4b0bd0).
// SIZE 0x98
class cSoundSample {
public:
	cSoundSample();  // 0x4b0a20
	~cSoundSample(); // 0x4b0a80

	void FUN_004b0a40(); // reset
	void FUN_004b0a90(); // release

	int m_refCount;      // 0x00
	sFileName m_name;    // 0x04
	int m_unk0x84;       // 0x84
	int m_unk0x88;       // 0x88
	int m_unk0x8c;       // 0x8c
	int m_unk0x90;       // 0x90 driver data
	int m_frequency;     // 0x94
};

// SIZE 0x34 (methods at 0x4b0fa0 - 0x4b1010)
class cSoundUnk0x34 {
public:
	cSoundUnk0x34();  // 0x4b0fa0
	~cSoundUnk0x34(); // 0x4b1000

	void FUN_004b0fc0(); // reset

	int m_unk0x00;     // 0x00
	int m_unk0x04;     // 0x04
	int m_unk0x08;     // 0x08
	sName24 m_name;    // 0x0c
	int m_unk0x24;     // 0x24
	int m_unk0x28;     // 0x28
	int m_unk0x2c;     // 0x2c
	int m_unk0x30;     // 0x30
};

// Interface of a playing sound. Only the destructor is not pure.
// VTABLE: LEGORACERS2 0x535b8c
class cSoundVoiceBase {
public:
	virtual ~cSoundVoiceBase() {}
	virtual void VTable0x04(unsigned int p_priority) = 0;
	virtual void VTable0x08(unsigned int p_flags) = 0;
	virtual void VTable0x0c(float p_min, float p_max) = 0;
	virtual void VTable0x10(float p_min, float p_max) = 0;
	virtual void VTable0x14(float p_fadeIn, float p_fadeOut) = 0;
	virtual void VTable0x18(float p_volume, float p_pan) = 0;
	virtual void VTable0x1c(float p_pitch) = 0;
	virtual void VTable0x20(float p_x, float p_y, float p_z) = 0;
	virtual void VTable0x24(float p_x, float p_y, float p_z) = 0;
	virtual void VTable0x28(float p_x, float p_y, float p_z) = 0;
	virtual void VTable0x2c(float p_unused, float p_minDist) = 0;
	virtual int VTable0x30() = 0;
	virtual void VTable0x34() = 0;
	virtual void VTable0x38() = 0;
	virtual void VTable0x3c(int p_flag) = 0;
};

// One of the 0x200 voices in cSoundManager.
// VTABLE: LEGORACERS2 0x535b4c
// SIZE 0xd8
class cSoundVoice : public cSoundVoiceBase {
public:
	cSoundVoice();
	~cSoundVoice();

	void VTable0x04(unsigned int p_priority);           // vtable+0x04
	void VTable0x08(unsigned int p_flags);              // vtable+0x08
	void VTable0x0c(float p_min, float p_max);          // vtable+0x0c
	void VTable0x10(float p_min, float p_max);          // vtable+0x10
	void VTable0x14(float p_fadeIn, float p_fadeOut);   // vtable+0x14
	void VTable0x18(float p_volume, float p_pan);       // vtable+0x18
	void VTable0x1c(float p_pitch);                     // vtable+0x1c
	void VTable0x20(float p_x, float p_y, float p_z);   // vtable+0x20
	void VTable0x24(float p_x, float p_y, float p_z);   // vtable+0x24
	void VTable0x28(float p_x, float p_y, float p_z);   // vtable+0x28
	void VTable0x2c(float p_unused, float p_minDist);   // vtable+0x2c
	int VTable0x30();                                   // vtable+0x30
	void VTable0x34();                                  // vtable+0x34 play
	void VTable0x38();                                  // vtable+0x38 stop
	void VTable0x3c(int p_flag);                        // vtable+0x3c

	void FUN_004b03b0(); // reset
	void FUN_004b04e0(); // release and reset
	void FUN_004b0500(); // release

	sVec3 m_pos;                 // 0x04
	sVec3 m_unk0x10;             // 0x10
	sVec3 m_unk0x1c;             // 0x1c
	int m_index;                 // 0x28
	int m_active;                // 0x2c
	int m_unk0x30;               // 0x30
	int m_unk0x34;               // 0x34
	int m_unk0x38;               // 0x38 audible this frame
	int m_unk0x3c;               // 0x3c
	int m_unk0x40;               // 0x40
	cObject* m_owner;            // 0x44
	int m_unk0x48;               // 0x48 0 for "NON C OBJECT"
	sName24 m_ownerName;         // 0x4c
	sName24 m_name;              // 0x64
	float m_pitch;               // 0x7c
	float m_volume;              // 0x80
	float m_pan;                 // 0x84
	float m_unk0x88;             // 0x88
	float m_unk0x8c;             // 0x8c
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
	int m_unk0xc4;               // 0xc4
	int m_unk0xc8;               // 0xc8
	int m_frequency;             // 0xcc
	cSoundVoice* m_next;         // 0xd0
	float m_distance;            // 0xd4
};

// Description passed to cSoundManager::VTable0x34. The inline constructor is what
// cImpactSounds (0x43ca10) expands.
// SIZE 0x118
struct sSoundDesc {
	sSoundDesc(const sName24& p_ownerName, const sName24& p_name, const sFileName& p_file)
		: m_ownerName(p_ownerName), m_name(p_name), m_file(p_file), m_volume(1.0f), m_pan(1.0f), m_pitch(1.0f),
		  m_unk0xd4(0), m_unk0xd8(1), m_unk0xdc(1), m_priority(5), m_unk0xe4(30.0f), m_unk0xe8(150.0f), m_unk0xec(0),
		  m_unk0xf0(0), m_unk0xf4(0), m_unk0xf8(0), m_unk0x114(0)
	{
		m_unk0xfc[0] = 0;
		m_unk0xfc[1] = 0;
		m_unk0xfc[2] = 0;
		m_unk0xfc[3] = 0;
		m_unk0xfc[4] = 0;
		m_unk0xfc[5] = 0;
		m_unk0xb0 = sName24("Empty");
	}

	sName24 m_ownerName;     // 0x00
	sName24 m_name;          // 0x18
	sFileName m_file;        // 0x30
	sName24 m_unk0xb0;       // 0xb0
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

class cUnk0x249f4 {
public:
	void FUN_004f1900(int p_flag);
};

// Interface of the sound manager. Slots 1-3 and 38 are trivial, the rest pure.
// VTABLE: LEGORACERS2 0x535a9c
class cSoundManagerBase {
public:
	virtual ~cSoundManagerBase() {}
	virtual void VTable0x04() {}
	virtual int VTable0x08() { return 0; }
	virtual void VTable0x0c() {}
	virtual void VTable0x10(int* p_mode) = 0;
	virtual void VTable0x14(int p_mode) = 0;
	virtual void VTable0x18() = 0;
	virtual void VTable0x1c(int p_time) = 0;
	virtual void VTable0x20(float p_volume, float p_unk) = 0;
	virtual void VTable0x24(float* p_volume, float* p_unk) = 0;
	virtual void VTable0x28(float p_a, float p_b) = 0;
	virtual void VTable0x2c(int p_flag) = 0;
	virtual void VTable0x30(int, int) = 0;
	virtual void VTable0x34(sSoundDesc* p_desc, cObject* p_owner, int p_unused) = 0;
	virtual void VTable0x38() = 0;
	virtual void VTable0x3c(cSoundVoice* p_voice) = 0;
	virtual void VTable0x40(cObject* p_owner) = 0;
	virtual cSoundVoice* VTable0x44(cObject* p_owner, const sName24* p_name) = 0;
	virtual int VTable0x48(int p_index) = 0;
	virtual void VTable0x4c(int, int, int) = 0;
	virtual void VTable0x50() = 0;
	virtual void VTable0x54(int) = 0;
	virtual void VTable0x58() = 0;
	virtual void VTable0x5c() = 0;
	virtual void VTable0x60() = 0;
	virtual void VTable0x64() = 0;
	virtual void VTable0x68() = 0;
	virtual void VTable0x6c() = 0;
	virtual void VTable0x70() = 0;
	virtual void VTable0x74() = 0;
	virtual void VTable0x78() = 0;
	virtual void VTable0x7c() = 0;
	virtual void VTable0x80() = 0;
	virtual void VTable0x84() = 0;
	virtual void VTable0x88() = 0;
	virtual void VTable0x8c() = 0;
	virtual void VTable0x90() = 0;
	virtual void VTable0x94() = 0;
	virtual void VTable0x98() {}
	virtual void VTable0x9c() = 0;
	virtual void VTable0xa0() = 0;
	virtual void VTable0xa4() = 0;
};

// VTABLE: LEGORACERS2 0x5359f4
// SIZE 0x2a624
class cSoundManager : public cSoundManagerBase {
public:
	cSoundManager(int p_unused);
	~cSoundManager();

	// Slots 0x04 - 0x0c and 0x50 - 0xa4 are outside 0x4af000 - 0x4b0800; placeholder bodies.
	void VTable0x04() {}                                                  // vtable+0x04 0x4b1020
	int VTable0x08() { return 0; }                                        // vtable+0x08 0x4b13d0
	void VTable0x0c() {}                                                  // vtable+0x0c 0x4b1150
	void VTable0x10(int* p_mode);                                         // vtable+0x10
	void VTable0x14(int p_mode);                                          // vtable+0x14
	void VTable0x18() {}                                                  // vtable+0x18
	void VTable0x1c(int p_time);                                          // vtable+0x1c update
	void VTable0x20(float p_volume, float p_unk);                         // vtable+0x20
	void VTable0x24(float* p_volume, float* p_unk);                       // vtable+0x24
	void VTable0x28(float p_a, float p_b);                                // vtable+0x28
	void VTable0x2c(int p_flag);                                          // vtable+0x2c
	void VTable0x30(int, int) {}                                          // vtable+0x30
	void VTable0x34(sSoundDesc* p_desc, cObject* p_owner, int p_unused);  // vtable+0x34 play
	void VTable0x38() {}                                                  // vtable+0x38
	void VTable0x3c(cSoundVoice* p_voice);                                // vtable+0x3c
	void VTable0x40(cObject* p_owner);                                    // vtable+0x40
	cSoundVoice* VTable0x44(cObject* p_owner, const sName24* p_name);     // vtable+0x44
	int VTable0x48(int p_index);                                          // vtable+0x48
	void VTable0x4c(int, int, int) {}                                     // vtable+0x4c
	void VTable0x50() {}
	void VTable0x54(int) {}
	void VTable0x58() {}
	void VTable0x5c() {}
	void VTable0x60() {}
	void VTable0x64() {}
	void VTable0x68() {}
	void VTable0x6c() {}
	void VTable0x70() {}
	void VTable0x74() {}
	void VTable0x78() {}
	void VTable0x7c() {}
	void VTable0x80() {}
	void VTable0x84() {}
	void VTable0x88() {}
	void VTable0x8c() {}
	void VTable0x90() {}
	void VTable0x94() {}
	void VTable0x98() {}
	void VTable0x9c() {}
	void VTable0xa0() {}
	void VTable0xa4() {}

	void FUN_004af4e0(); // init
	void FUN_004af860();
	void FUN_004af8d0();
	void FUN_004af980();
	void FUN_004b02d0();
	void FUN_004b0300();
	cSoundVoice* FUN_004b0320(); // free voice
	void FUN_004b07c0();
	void FUN_004b07e0();
	cSoundSample* FUN_004b08a0(const char* p_file); // find or load a sample
	void FUN_004b0d80();
	void FUN_004b0df0(const sVec3* p_pos, sVec3* p_out);
	void FUN_004ee900();
	void FUN_004eec30();

	int m_unk0x04;                    // 0x04
	int m_unk0x08;                    // 0x08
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
	char m_unk0x2483c[0x24];          // 0x2483c
	int m_unk0x24860;                 // 0x24860
	int m_unk0x24864;                 // 0x24864
	int m_unk0x24868;                 // 0x24868
	int m_unk0x2486c;                 // 0x2486c
	int m_unk0x24870;                 // 0x24870
	char m_unk0x24874[0x180];         // 0x24874
	cUnk0x249f4* m_unk0x249f4;        // 0x249f4
	int m_unk0x249f8;                 // 0x249f8
	cSoundUnk0x34 m_unk0x249fc[8];    // 0x249fc
	int m_unk0x24b9c;                 // 0x24b9c
	int m_unk0x24ba0;                 // 0x24ba0
	char m_unk0x24ba4[0x5a80];        // 0x24ba4
};

cSoundManager* FUN_004af2f0(int p_create);

extern char g_unk0x553888[];

#endif // SOUNDMANAGER_H
