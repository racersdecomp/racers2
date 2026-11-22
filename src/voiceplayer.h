#ifndef VOICEPLAYER_H
#define VOICEPLAYER_H

#include "localisation.h"
#include "overlay.h"
#include "gmglobals.h"
#include "hud.h"
#include "soundmanager.h"
#include "unk4337b0.h"
#include "textbox.h"

// Voice / speech object (unit 0x45f9c0 - 0x4604a0): shows a speech bubble with a localised text
// for a while and loads the voice sound files ("Game Data\Sounds\Voices\%s0%d.vag"). The names
// are guesses from behaviour; the classes it uses are not decompiled yet.

// A bubble created by the speech bubble system: the text box (textbox.h); m_active is non-zero while it exists.
typedef cTextBox cUnk0x438fd0Bubble;

// The speech bubble system: the Game Manager's "Text Box Manager" (m_unk0x94, g_unk0x55448c;
// 0x5c bytes, ctor 0x438e50).
// It is textbox.h's cTextBoxManager (w/u16).
typedef cTextBoxManager cUnk0x55448c;

// The HUD manager g_unk0x554480 (cHUDManager, hud.h), the localisation g_unk0x55446c: gmglobals.h.

// Tables of voice sample indices per speaker (data at 0x543c14 - 0x543d38).
extern int g_unk0x543c14[];
extern int g_unk0x543c80;
extern int g_unk0x543c84[];
extern int g_unk0x543ca8;
extern int g_unk0x543cac[];
extern int g_unk0x543ccc;
extern int g_unk0x543cd0[];
extern int g_unk0x543cf0;
extern int g_unk0x543cf4[];
extern int g_unk0x543d34;
extern int g_unk0x570c54[];
extern int g_unk0x543d38;
// One set of voice samples: "<key>%d" are the sample names, "Game Data\Sounds\Voices\<stem>0%d.vag" the files.
struct sVoiceSet {
	int m_count;       // 0x00
	const char* m_key; // 0x04
	const char* m_stem; // 0x08
};
// 0x5436e0 is textbox.h g_textBoxVoices (the same 0x0c-byte entries; data in stubs_u16.cpp).
struct sTextBoxVoiceSet;
extern sTextBoxVoiceSet g_textBoxVoices[];
#define g_unk0x5436e0 ((sVoiceSet*) g_textBoxVoices)
// 5 ints per voice sample; the first one is the bit index in the speaker mask (data at 0x543730).
// 0x543730 is +0x08 of the speaker table at 0x543728 (textbox.h g_textBoxSpeakers, 0x14 = 5 ints per entry).
struct sTextBoxSpeaker;
extern sTextBoxSpeaker g_textBoxSpeakers[];
#define g_unk0x543730 ((int*) ((char*) g_textBoxSpeakers + 8))

// The sound description as this unit builds it: the same layout as sSoundDesc, but m_unk0xd8 is 0
// and the numeric members are assigned in the constructor body.
// SIZE 0x118
struct sVoiceSoundDesc {
	sVoiceSoundDesc(const String24& p_ownerName, const String24& p_name, const sFileName& p_file)
		: m_ownerName(p_ownerName), m_name(p_name), m_file(p_file)
	{
		m_volume = 1.0f;
		m_pan = 1.0f;
		m_pitch = 1.0f;
		m_unk0xd4 = 0;
		m_unk0xd8 = 0;
		m_unk0xdc = 1;
		m_priority = 5;
		m_unk0xe4 = 30.0f;
		m_unk0xe8 = 150.0f;
		m_unk0xec = 0;
		m_unk0xf0 = 0;
		m_unk0xf4 = 0;
		m_unk0xf8 = 0;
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

// SIZE 0x70
// VTABLE: LEGORACERS2 0x532628
class cNPCTextManager : public cObject {
public:
	cNPCTextManager(sObjectDesc* p_desc);                 // 0x45f9e0, out of line
	~cNPCTextManager();                                   // 0x45fa50 (deleting destructor 0x45fa30)
	// GetObjectSize on the PS2 (multidef there: an in-class definition); a virtual slot 20.
	// FUNCTION: LEGORACERS2 0x45fa20
	virtual int VTable0x50() { return sizeof(*this); } // shared (aitrack.h)
	void InitialiseObject();                               // slot 4 (0x45fa60)
	int VTable0x18(float p_time);                      // slot 6 (0x45fa80)

	void SetTimerSpeed(float p_speed);
	void FUN_0045faf0(unsigned int p_flags, int p_kind, float p_time, int p_arg);
	void FUN_0045feb0(int p_id, const char* p_key, float p_time, int p_arg);
	// The bonus games pass the key as a name (its characters are at offset 0).
	void FUN_0045feb0(int p_id, const String24& p_key, float p_time, int p_arg)
	{
		FUN_0045feb0(p_id, (const char*) &p_key, p_time, p_arg);
	}
	void FUN_0045ffb0(int p_id, int p_textId, float p_time, int p_arg);
	void FUN_00460050(int p_id);
	void FUN_00460070();
	int* FUN_004600a0(int p_speaker, int* p_count);       // does not use this
	unsigned int GetJibberMask(int p_speaker);             // does not use this
	void LoadNPCs(int p_speaker);
	void DestroyNPCs(int p_speaker);

	cUnk0x55448c* m_manager;     // 0x58
	int m_id;                    // 0x5c -1 when idle
	cUnk0x438fd0Bubble* m_bubble; // 0x60
	float m_time;                // 0x64 time left
	float m_speed;               // 0x68
	int m_unk0x6c;               // 0x6c
};

int FUN_0045fe80(const short* p_text);

#endif // VOICEPLAYER_H
