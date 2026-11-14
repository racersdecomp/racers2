#ifndef UNK5331F0_H
#define UNK5331F0_H

#include "stubs_g6.h"

#define FUN_004af2f0 FUN_004af2f0_soundmanager
#include "soundmanager.h"
#undef FUN_004af2f0

// Unit 0x47e130 - 0x47e7d0: a singleton object (pointer at 0x572d08, accessor 0x47e360) that
// shows three overlay sprites with a sliding colour wave and plays the looped sound "FFSND";
// cScriptTrigger::FUN_0047eab0 and cScriptTrigger::FUN_0047ed20 reach it through the accessor. The
// class name is not known.

// Head of an object description (the part cObject's constructor reads).
// SIZE 0x34
struct sObjectDescHead {
	sObjectDescHead(unsigned int p_flags, const char* p_name, const char* p_parentName)
	{
		sName24 parent(p_parentName);
		sName24 name(p_name);
		m_flags = p_flags;
		m_name = name;
		m_parentName = parent;
	}

	unsigned int m_flags; // 0x00
	sName24 m_name;       // 0x04
	sName24 m_parentName; // 0x1c
};

// sSoundDesc (soundmanager.h) as this unit builds it: an inline constructor copies the owner
// name, sample name and file name and sets the defaults.
// SIZE 0x118
struct sSoundDescInline {
	sSoundDescInline(const char* p_ownerName, const char* p_name, const char* p_file)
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
	int m_unk0xfc[6];        // 0xfc
	int m_unk0x114;          // 0x114
};

// Four colour bytes; converts to the packed ARGB value.
struct sColorBytes {
	sColorBytes(unsigned char p_r, unsigned char p_g, unsigned char p_b, unsigned char p_a)
		: m_r(p_r), m_g(p_g), m_b(p_b), m_a(p_a)
	{
	}
	operator unsigned int() const { return *(const unsigned int*) this; }

	unsigned char m_r;
	unsigned char m_g;
	unsigned char m_b;
	unsigned char m_a;
};

struct sClipPair {
	sVec2 m_v[2];
};

// The sprite description as this unit's code builds it: only the clip pair is built by sVec2's
// constructor (the vector constructor iterator), the rectangle and uv pairs are plain floats.
// SIZE 0x54
struct sSpriteDescG6 {
	sSpriteDescG6() : m_color(0xffffffff)
	{
		m_unk0x40 = 0;
		*(sVec2*) &m_clip[0].m_v[0] = sVec2(0.0f, 0.0f);
		*(sVec2*) &m_clip[0].m_v[1] = sVec2(1.0f, 1.0f);
		m_unk0x44 = 0;
		m_mode = 0;
		m_viewport = 0;
		m_layer = 0;
	}

	sPoint2 m_rect[2];     // 0x00
	sClipPair m_clip[1];   // 0x10
	float m_tileW;         // 0x20
	float m_tileH;         // 0x24
	unsigned int m_color;  // 0x28
	sTexHandle m_texture;  // 0x2c
	sPoint2 m_uv[2];       // 0x30
	int m_unk0x40;         // 0x40
	int m_unk0x44;         // 0x44
	int m_mode;            // 0x48
	int m_viewport;        // 0x4c
	int m_layer;           // 0x50
};

// The singleton. Slot 4 builds the sprites, the sound and the light, slot 7 releases them.
// SIZE 0x84
// VTABLE: LEGORACERS2 0x5331f0
class cUnk0x5331f0 : public cObject {
public:
	cUnk0x5331f0();
	virtual ~cUnk0x5331f0();

	void FUN_004a2f10();
	int VTable0x18(int p_dt); // the argument is a float
	void FUN_004a2fe0();

	void FUN_0047e770(int p_active);
	void FUN_0047e7c0(float p_pitch);

	int m_unk0x58;                  // 0x58
	void* m_unk0x5c;                // 0x5c
	int m_active;                   // 0x60
	float m_time;                   // 0x64
	float m_phase;                  // 0x68
	sOverlaySprite* m_sprites[3];   // 0x6c
	cSoundVoice* m_voice;           // 0x78
	sUnk0x67a318Node* m_node;       // 0x7c
	int m_texture;                  // 0x80
};

cUnk0x5331f0* FUN_0047e360();
void FUN_0047e3b0();

#endif // UNK5331F0_H
