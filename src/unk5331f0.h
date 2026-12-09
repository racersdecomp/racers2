#ifndef UNK5331F0_H
#define UNK5331F0_H

#include "stubs_g6.h"
#include "profile.h"

#include "mousecursor.h" // sPoint2

#include "soundmanager.h"

// Unit 0x47e130 - 0x47e7d0: a singleton object (pointer at 0x572d08, accessor 0x47e360) that
// shows three overlay sprites with a sliding colour wave and plays the looped sound "FFSND";
// cScriptTrigger::FUN_0047eab0 and cScriptTrigger::FUN_0047ed20 reach it through the accessor. The
// class name is not known.

// Head of an object description (the part cObject's constructor reads).
// SIZE 0x34
struct sObjectDescHeadG6 {
	sObjectDescHeadG6(unsigned int p_flags, const char* p_name, const char* p_parentName)
	{
		String24 parent(p_parentName);
		String24 name(p_name);
		m_flags = p_flags;
		m_name = name;
		m_parentName = parent;
	}

	unsigned int m_flags; // 0x00
	String24 m_name;       // 0x04
	String24 m_parentName; // 0x1c
};

// sInitSoundEffect (soundmanager.h) as this unit builds it: an inline constructor copies the owner
// name, sample name and file name and sets the defaults.
// SIZE 0x118
struct sSoundDescInline {
	sSoundDescInline(const String24& p_name, const sFileName& p_file, const String24& p_ownerName)
		: m_ownerName(p_ownerName), m_name(p_name), m_file(p_file), m_volume(1.0f), m_pan(1.0f), m_pitch(1.0f),
		  m_unk0xd4(0), m_unk0xd8(1), m_unk0xdc(1), m_priority(5), m_unk0xe4(30.0f), m_unk0xe8(150.0f), m_unk0xec(0),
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
	int m_unk0xfc[6];        // 0xfc
	int m_unk0x114;          // 0x114
};

// Four colour bytes; the packed ARGB value is read through a cast.
struct sColorBytes {
	unsigned char m_r;
	unsigned char m_g;
	unsigned char m_b;
	unsigned char m_a;
};

// The singleton. Slot 4 builds the sprites, the sound and the light, slot 7 releases them.
// SIZE 0x84
// VTABLE: LEGORACERS2 0x5331f0
class cTriggerManager : public cObject {
public:
	static void Delete(); // 0x47e3b0 (PS2 cTriggerManager::Delete)
	static cTriggerManager* Instance(); // 0x47e360 (PS2 cTriggerManager::Instance)
	static cTriggerManager* m_pInstance; // PS2 cTriggerManager::m_pInstance (0x572d08)
	cTriggerManager();
	virtual ~cTriggerManager();

	void InitialiseObject();
	int UpdateObject(float p_dt); // VTable0x18
	void ShutDownObject();

	void SetFFEffectEnabled(int p_active);
	void SetFFSoundPitch(float p_pitch);

	int m_unk0x58;                  // 0x58
	void* m_unk0x5c;                // 0x5c
	int m_active;                   // 0x60
	float m_time;                   // 0x64
	float m_phase;                  // 0x68
	cOverlay* m_sprites[3];   // 0x6c
	cSoundVoice* m_voice;           // 0x78
	cParticle* m_node;       // 0x7c
	int m_texture;                  // 0x80
};


#endif // UNK5331F0_H
