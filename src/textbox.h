#ifndef TEXTBOX_H
#define TEXTBOX_H

#include <stddef.h>
#include "hudwidget.h"
#include "objectlist.h"

struct cOverlay;
class cTextString;
class cSoundVoice;

// Speech bubbles (0x4377c0 - 0x439070): a text box object (cTextBox, vtable 0x530a10) that shows a
// speaker's text a line at a time inside a nine-patch frame with the speaker's icon and plays the
// speaker's "Jibber" voice clips, and the manager object (cTextBoxManager, vtable 0x530a68, name
// "Text Box Manager") that owns one box. All class and member names are guesses from behaviour.


// The sprite table at 0x554488 is cOverlayTextureManager (hudgraphics.h): the 9 frame pieces at index 40,
// the cursor at 49, the speaker icons from 50.


// One entry of the speaker table at 0x543728 (63 entries, 0x14 bytes).
// SIZE 0x14
struct sTextBoxSpeaker {
	int m_textId;       // 0x00 localised text for the speaker's name
	int m_icon;         // 0x04 index into cOverlayTextureManager::TextureInfo, -1 none
	int m_voiceSet;     // 0x08 index into g_textBoxVoices
	const char* m_name; // 0x0c
	int m_unk0x10;      // 0x10
};

// One entry of the voice set table at 0x5436e0 (0x0c bytes).
// SIZE 0x0c
struct sTextBoxVoiceSet {
	int m_count;        // 0x00 number of clips
	const char* m_key;  // 0x04 sound name prefix; the clip is "<key><n>"
	const char* m_stem; // 0x08 file stem
};

extern sTextBoxSpeaker g_textBoxSpeakers[];
extern sTextBoxVoiceSet g_textBoxVoices[];
struct sFeColour; // frontend.h
extern sFeColour NiceRedColour; // text colour

// Speaker of a text box / NPC text. PS2 names the type; the enumerators are ours.
enum eNPCType { tNPCTypeNone = -1, tNPCType0 = 0, tNPCType1 = 1, tNPCType2 = 2, tNPCType3 = 3, tNPCType4 = 4, tNPCType5 = 5, tNPCType6 = 6, tNPCType7 = 7, tNPCType8 = 8, tNPCType9 = 9, tNPCType10 = 10, tNPCType11 = 11, tNPCType12 = 12, tNPCType13 = 13, tNPCType14 = 14, tNPCType15 = 15, tNPCType16 = 16, tNPCType17 = 17, tNPCType18 = 18, tNPCType19 = 19, tNPCType20 = 20, tNPCType21 = 21, tNPCType22 = 22, tNPCType23 = 23, tNPCType24 = 24, tNPCType25 = 25, tNPCType26 = 26, tNPCType27 = 27, tNPCType28 = 28, tNPCType29 = 29, tNPCType30 = 30, tNPCType31 = 31, tNPCType32 = 32, tNPCType33 = 33, tNPCType34 = 34, tNPCType35 = 35, tNPCType36 = 36, tNPCType37 = 37, tNPCType38 = 38, tNPCType39 = 39, tNPCType40 = 40, tNPCType41 = 41, tNPCType42 = 42, tNPCType43 = 43, tNPCType44 = 44, tNPCType45 = 45, tNPCType46 = 46, tNPCType47 = 47, tNPCType48 = 48, tNPCType49 = 49, tNPCType50 = 50, tNPCType51 = 51, tNPCType52 = 52, tNPCType53 = 53, tNPCType54 = 54, tNPCType55 = 55, tNPCType56 = 56, tNPCType57 = 57, tNPCType58 = 58, tNPCType59 = 59, tNPCType60 = 60, tNPCTypePlayer1 = 61, tNPCTypePlayer2 = 62 };
// UNSURE-ENUM (hsolve4): count from the 63-entry speaker table g_textBoxSpeakers (0..0x3c named speakers,
// 0x3d / 0x3e = player 1 / 2 in cTextBox::Begin) and the -1 default of cTalkEvent; a trailing count enumerator unattested

// Voice mode of a text box (PS2 Text Box.h).
enum eTextBoxJibberFlags {
	tTextBoxJibberFlagNormal = 0,
	tTextBoxJibberFlagNoJibber = 1,
	tTextBoxJibberFlagAngry = 2
};

// Speaker ids 0x3d / 0x3e are the two players ("~~1UP" / "~~2UP"); their icon and voice come from
// the player slot.
// SIZE 0x18e0
// VTABLE: LEGORACERS2 0x530a10
class cTextBox : public cObject {
public:
	// FUNCTION: LEGORACERS2 0x403910 FOLDED
	int ReInitialisable() { return 0; } // VTable0x14
	cTextBox(sObjectDesc* p_desc);
	virtual ~cTextBox();
	void InitialiseObject();           // slot 4: init
	int UpdateObject(float p_dt);    // VTable0x18: slot 6: update
	void ShutDownObject();           // slot 7: shut down
	// FUNCTION: LEGORACERS2 0x4379f0
	virtual int GetObjectSize() { return sizeof(*this); }

	void Begin(wchar_t* p_text, const sVec2& p_pos, const sVec2& p_size, int p_speaker, eTextBoxJibberFlags p_mode,
					  int p_maxLines, int p_player);                          // show a text
	void End();                                                      // hide (not in this unit's scope)
	float SplitUpText(wchar_t* p_text, const sVec2& p_width);                // lay out; returns the height
	void CopyOverText(wchar_t* p_text, wchar_t* p_out, int p_max, int& p_consumed, int& p_copied);
	int CheckForButtonString(const wchar_t* p_text, wchar_t*& p_out);           // "~~ACC" etc: control text
	void SetTextSpeed(float p_speed);
	int CheckForDownPress();                                                       // a local human player is pressing a button
	void StartJibber();                                                      // start the voice
	void EndJibber();                                                      // stop the voice
	void UpdateJibber(float p_dt);                                            // keep the voice going
	cSoundVoice* GetRandomJibber(int p_speaker, int& p_last);                    // start a random clip

	int m_active;                        // 0x58
	int m_speaker;                       // 0x5c index into g_textBoxSpeakers
	int m_done;                          // 0x60
	eTextBoxJibberFlags m_mode;          // 0x64 1: silent, 2: warrior voice
	int m_player;                        // 0x68 player index for "XXX" (name) and the control texts
	float m_speed;                       // 0x6c
	cSoundVoice* m_voice;                // 0x70
	int m_variant;                       // 0x74 last clip number, -1 none
	float m_voiceTime;                   // 0x78
	cOverlay* m_sprites[11];       // 0x7c 9 frame pieces, icon, cursor
	cTextString* m_text;                // 0xa8 the speaker's name
	cTextString* m_lineTexts[4];        // 0xac
	int m_last;                          // 0xbc line text used last
	wchar_t m_lines[24][0x80];           // 0xc0 the laid out lines
	int m_maxLines;                      // 0x18c0 lines shown at a time
	int m_numLines;                      // 0x18c4
	int m_curLine;                       // 0x18c8 next line to show
	sVec2 m_pos;                         // 0x18cc (PS2 sPoint)
	float m_timer;                       // 0x18d4
	float m_wait;                        // 0x18d8 time until the next line
	float m_baseSpeed;                   // 0x18dc seconds per character
};

// PS2 sInitTextBoxManager (cTextBoxManager::cTextBoxManager(sInitTextBoxManager*)): the description is an sInitCObject head built as a temporary and copied in
// (op66, plan S2: these ctor heads were the invented ManagerDesc helper).
struct sInitTextBoxManager : public sInitCObject {
	sInitTextBoxManager(const sInitCObject& p_head) : sInitCObject(p_head) {}
};

// SIZE 0x5c
// VTABLE: LEGORACERS2 0x530a68
class cTextBoxManager : public cObject {
public:
	cTextBoxManager(sObjectDesc* p_desc);   // 0x438e50 (another unit's)
	virtual ~cTextBoxManager();
	void InitialiseObject();                    // slot 4: create the box
	void ShutDownObject();                    // slot 7: destroy it
	// FUNCTION: LEGORACERS2 0x438e80
	virtual int GetObjectSize() { return sizeof(*this); }

	// The speech bubble calls of the voice player (voiceplayer.cpp; stubs in stubs_ui.cpp).
	cTextBox* StartTextBox(wchar_t* p_text, const sVec2& p_a, const sVec2& p_b, eNPCType p_id, eTextBoxJibberFlags p_unk, int p_mode, int p_arg);
	void FUN_00439030(); // PS2? cTextBoxManager::GetDefaultTextBoxCharTime
	void FUN_00439040(float p_speed);
	void OverrideTextBoxCharTime(float p_speed);
	float ResetTextBoxCharTime();

	cTextBox* m_boxes[1]; // 0x58
	void EndAllTextBoxes(); // PS2 (no PC body; return type assumed)
};

#endif // TEXTBOX_H
