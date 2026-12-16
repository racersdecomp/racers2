#ifndef VOICEPLAYER_H
#define VOICEPLAYER_H

#include "gamemanager.h"
#include "unk4337b0.h"
#include "textbox.h"

// Voice / speech object (unit 0x45f9c0 - 0x4604a0): shows a speech bubble with a localised text
// for a while and loads the voice sound files ("Game Data\Sounds\Voices\%s0%d.vag"). The names
// are guesses from behaviour; the classes it uses are not decompiled yet.

// A bubble created by the speech bubble system: the text box (textbox.h); m_active is non-zero while it exists.
typedef cTextBox cUnk0x438fd0Bubble;

// The speech bubble system: the Game Manager's "Text Box Manager" (m_unk0x94, gTheGameManager.m_pTextBoxManager;
// 0x5c bytes, ctor 0x438e50).
// It is textbox.h's cTextBoxManager (w/u16).
typedef cTextBoxManager cUnk0x55448c;

// The HUD manager gTheGameManager.m_pHUDManager (cHUDManager, hud.h), the localisation gTheGameManager.m_pLocalisationStringsManager: gamemanager.h.

// Tables of voice sample indices per speaker (data at 0x543c14 - 0x543d38).
extern int SandyNPCs[];
extern int g_unk0x543c80;
extern int ArcticNPCs[];
extern int g_unk0x543ca8;
extern int DinoNPCs[];
extern int g_unk0x543ccc;
extern int MarsNPCs[];
extern int g_unk0x543cf0;
extern int XalaxNPCs[];
extern int g_unk0x543d34;
extern int g_noVoiceList[];
extern int g_unk0x543d38;
// The voice set and speaker tables (types: textbox.h; data: voiceplayer.cpp).
extern sTextBoxVoiceSet g_textBoxVoices[];
extern sTextBoxSpeaker g_textBoxSpeakers[];

// Kind of prompt for the first StartNPCText. PS2 names the type; the enumerators are ours.
// UNSURE-NAME: from the string keys each prompt shows (NPC_PV_*) and its callers.
enum eNPCTextType { tNPCTextSave = 0, tNPCTextTrack1 = 1, tNPCTextCharacterBuilder = 2, tNPCTextCarBuilder = 3, tNPCTextBonus = 4 }; // count: PS2 StartNPCText handles exactly 0..4 (a trailing count enumerator is unrecoverable)

// PS2 sInitNPCTextManager (cNPCTextManager::cNPCTextManager(sInitNPCTextManager*)): the description is an sInitCObject head built as a temporary and copied in
// (op66, plan S2: these ctor heads were the invented ManagerDesc helper).
struct sInitNPCTextManager : public sInitCObject {
	sInitNPCTextManager(const sInitCObject& p_head) : sInitCObject(p_head) {}
};

// SIZE 0x70
// VTABLE: LEGORACERS2 0x532628
class cNPCTextManager : public cObject {
public:
	cNPCTextManager(sInitNPCTextManager* p_desc);                 // 0x45f9e0, out of line
	~cNPCTextManager();                                   // 0x45fa50 (deleting destructor 0x45fa30)
	// FUNCTION: LEGORACERS2 0x45fa20 FOLDED
	virtual int GetObjectSize() { return sizeof(*this); } // slot 0x50, 0x45fa20 (PS2 GetObjectSize multidef)
	void InitialiseObject();                               // slot 4 (0x45fa60)
	int UpdateObject(float p_time);                      // VTable0x18: slot 6 (0x45fa80)

	void SetTimerSpeed(float p_speed);
	void StartNPCText(eNPCType p_type, eNPCTextType p_kind, float p_time, int p_arg);
	void StartNPCText(eNPCType p_id, const String24& p_key, float p_time, int p_arg);
	void StartNPCText(eNPCType p_id, int p_textId, float p_time, int p_arg);
	void RemoveNPCText(eNPCType p_id);
	void RemoveNPCText();
	int* GetNPCList(int p_world, int& p_count);         // does not use this
	unsigned int GetJibberMask(int p_speaker);             // does not use this
	void LoadNPCs(int p_speaker);
	void DestroyNPCs(int p_speaker);

	cUnk0x55448c* m_manager;     // 0x58
	int m_id;                    // 0x5c -1 when idle
	cUnk0x438fd0Bubble* m_bubble; // 0x60
	float m_time;                // 0x64 time left
	float m_speed;               // 0x68
	eTextBoxJibberFlags m_unk0x6c; // 0x6c voice mode of the bubbles
};

int mywcslen(wchar_t* p_text);

#endif // VOICEPLAYER_H
