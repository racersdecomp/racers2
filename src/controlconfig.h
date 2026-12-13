#ifndef CONTROLCONFIG_H
#define CONTROLCONFIG_H

#include "inputdevice.h"
#include "gamemanager.h" // eLanguageType

#include "menuitems.h"
#include "hudwidget.h"
#include "vec2.h"

struct cFont;
class cTextString;

// The "controller configuration" screen (0x4131c0 - 0x416b00): a HUD widget (vtable 0x52fae4)
// that lists the nine bindable actions of one player's configuration and lets the player rebind
// them. The names are guesses from the behaviour: a configuration holds a device type (1:
// keyboard, 3: a pad / mouse device) and nine { kind, value } pairs per action; the widget shows
// the key name of every binding and waits for a key press when a row is activated.
//
// The unit also holds the tables of the key names: sMenuString entries (a short text, or a
// localised string id when the id is not -1) and sKeyMap entries (the character a key produces
// for each of the nine languages).

// A text of at most 15 characters stored as UTF-16, or a localised string id.
// SIZE 0x24
struct sMenuString {
	// FUNCTION: LEGORACERS2 0x4132c0
	sMenuString(const char* p_text, int p_id)
	{
		if (p_text != 0) {
			const char* src = p_text;
			wchar_t* dest = &m_text[0];
			do {
				*dest = *src;
				dest++;
			} while (*src++);
			m_id = p_id;
			return;
		}

		m_text[0] = 0;
		m_id = p_id;
	}

	wchar_t m_text[16]; // 0x00
	int m_id;           // 0x20 localisation index, -1: use m_text
};

// One character, written as a pair of shorts (the second one is the terminator).
// SIZE 0x04
struct sKeyChar {
	// One constructor with a default argument: arrays are built through its default constructor
	// closure (0x4154d0, annotated in controlconfig.cpp).
	sKeyChar(unsigned char p_ch = 0) : m_ch(p_ch), m_end(0) {}

	short m_ch;  // 0x00
	short m_end; // 0x02
};

// The character produced by one key for each of the nine languages.
// SIZE 0x28
struct sKeyMap {
	// FUNCTION: LEGORACERS2 0x4153d0
	sKeyMap(int p_key, unsigned char p_c0, unsigned char p_c1, unsigned char p_c2, unsigned char p_c3,
	        unsigned char p_c4, unsigned char p_c5, unsigned char p_c6, unsigned char p_c7, unsigned char p_c8)
	    : m_key(p_key)
	{
		m_chars[0] = sKeyChar(p_c0);
		m_chars[1] = sKeyChar(p_c1);
		m_chars[2] = sKeyChar(p_c2);
		m_chars[3] = sKeyChar(p_c3);
		m_chars[4] = sKeyChar(p_c4);
		m_chars[5] = sKeyChar(p_c5);
		m_chars[6] = sKeyChar(p_c6);
		m_chars[7] = sKeyChar(p_c7);
		m_chars[8] = sKeyChar(p_c8);
	}

	int m_key;           // 0x00
	sKeyChar m_chars[9]; // 0x04
};

// { kind, value } of one binding: kind 0 is a button (value: its number), 1 and 2 are the
// negative and positive direction of an axis (value: the axis).
// SIZE 0x08
struct sCtlPair {
	sCtlPair() : m_kind(0), m_value(0) {}

	int m_kind;  // 0x00
	int m_value; // 0x04
};

// One player's controller configuration; the same layout as sControllerConfig (gamemanager.h)
// with constructed pairs. SIZE 0xac
struct sCtlConfig {
	int m_device;           // 0x00
	eDeviceType m_mode;     // 0x04 chosen device: keyboard or joystick
	int m_unk0x08;          // 0x08
	sCtlPair m_pairs0[2];   // 0x0c
	sCtlPair m_pairs1[9];   // 0x1c used when m_mode is tKeyboard
	sCtlPair m_pairs2[9];   // 0x64 used otherwise
};

// The input state the widget is given (a few members of what gpInputSystem / the controller
// units produce).
struct sCtlInput {
	unsigned char m_flags0; // 0x00 bit 0: confirm still held
	char m_unk0x01[3];
	unsigned int m_buttons; // 0x04 bit 0: confirm, 1 and 9: cancel
	int m_unk0x08;          // 0x08
	unsigned int m_nav;     // 0x0c bit 2: up, bit 3: down
};

// View of the object at *0x554470 (cHudResources) members used here.
struct sCtlResources {
	char m_unk0x00[0x4cc];
	eLanguageType m_language; // 0x4cc PS2 m_KeyboardLayoutLanguage
};

// View of the object at *0x5544a8.
struct sCtlPlayerState {
	char m_unk0x00[0x218];
	unsigned int m_flags; // 0x218 bit 0: player two
};

// A widget (vtable 0x52fafc, 0xac bytes) that lets the player choose one of a few entries
// (the controller type); it lives in the next unit and is only used through its virtual functions
// here.
typedef cStringSelect cHudChoiceList; // = menuitems.h cStringSelect (w/g21)

// SIZE 0x18c
// VTABLE: LEGORACERS2 0x52fae4
class cControllerConfig : public cHudWidget {
public:
	static wchar_t* GetUnicodeStringFromMapping(eDeviceType p_type, const sCtlPair& p_binding); // 0x4155b0 (PS2 cControllerConfig::GetUnicodeStringFromMapping)
	cControllerConfig();                                                     // 0x415760

	virtual void FindMenuItemBounds();                                          // 0x416130 slot 0
	virtual void Initialise(cFont* p_font);                                   // 0x4157f0 slot 1
	virtual void ShutDown();                                          // 0x4158b0 slot 2
	virtual void End();                                          // 0x415a60 slot 3
	virtual int Update(int& p_out, const sEdgeControlData& p_input);                    // 0x415ae0 slot 4
	virtual void SetClipWindow(const sVec2& p_a, const sVec2& p_b);                    // 0x416090 slot 5

	// PS2: a member that ignores this; called on the Game Manager's +0x78 object (0x438ac0).
	const wchar_t* FUN_00415570(sCtlConfig* p_config, int p_index); // 0x415570
	void Begin(int p_id, const sVec2& p_pos, int p_index, const sCtlConfig& p_config, const sCtlConfig* p_other,
	                  int p_wrap);
	void SetUpOptions();
	void HighlightOption(int p_index, int p_on);
	float GetMaxOptionStringWidth();
	float GetMaxButtonStringWidth();
	void FUN_00416a80(sCtlConfig* p_out);
	int HasOtherPlayerAlreadyMappedThisButton(int p_value, int p_kind, eDeviceType p_type) const;

	float m_posX;                 // 0x48
	float m_posY;                 // 0x4c
	float m_extentL;              // 0x50
	float m_extentR;              // 0x54
	sCtlConfig m_config;          // 0x58
	const sCtlConfig* m_other;    // 0x104 the other player's configuration
	int m_index;                  // 0x108 player index
	cTextString* m_texts[15];    // 0x10c
	int m_selected;               // 0x148 selected row
	cTextString* m_binds[11];    // 0x14c
	int m_editing;                // 0x178 row being rebound, -1: none
	cHudChoiceList* m_list1;      // 0x17c
	cHudChoiceList* m_list2;      // 0x180
	float m_unk0x184;             // 0x184
	int m_waiting;                // 0x188
};


extern char g_unk0x553888[];
extern wchar_t g_unk0x6ff400[];
struct sFeColour; // frontend.h (front-end unit statics)
extern sFeColour NiceRedColour;
extern sFeColour NiceBlueColour;

#endif // CONTROLCONFIG_H
