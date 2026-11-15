#ifndef CONTROLCONFIG_H
#define CONTROLCONFIG_H

#include "controller.h"
#include "hudwidget.h"
#include "overlay.h"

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
			wchar_t* dest = m_text;
			const char* src = p_text;
			char c;
			do {
				*dest = *src;
				c = *src;
				dest++;
				src++;
			} while (c != 0);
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
	// FUNCTION: LEGORACERS2 0x4154d0
	sKeyChar() : m_ch(0), m_end(0) {}
	sKeyChar(unsigned char p_ch) : m_ch(p_ch), m_end(0) {}

	short m_ch;  // 0x00
	short m_end; // 0x02
};

// The character produced by one key for each of the nine languages.
// SIZE 0x28
struct sKeyMap {
	// FUNCTION: LEGORACERS2 0x4153d0
	sKeyMap(int p_key, unsigned char p_c0, unsigned char p_c1, unsigned char p_c2, unsigned char p_c3,
	        unsigned char p_c4, unsigned char p_c5, unsigned char p_c6, unsigned char p_c7, unsigned char p_c8)
	{
		m_key = p_key;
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
	int m_mode;             // 0x04 1 or 3
	int m_unk0x08;          // 0x08
	sCtlPair m_pairs0[2];   // 0x0c
	sCtlPair m_pairs1[9];   // 0x1c used when m_mode is 1
	sCtlPair m_pairs2[9];   // 0x64 used otherwise
};

// The input state the widget is given (a few members of what g_unk0x549e80 / the controller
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
	int m_language; // 0x4cc
};

// View of the timer at *0x554470 + 0x78.
struct sCtlTimer {
	int FUN_0042b370(int p_type);
};

// View of the object at *0x5544a8.
struct sCtlPlayerState {
	char m_unk0x00[0x218];
	unsigned int m_flags; // 0x218 bit 0: player two
};

// A widget (vtable 0x52fafc, 0xac bytes) that lets the player choose one of a few entries
// (the controller type); it lives in the next unit and is only used through its virtual functions
// here.
class cHudChoiceList : public cHudWidget {
public:
	cHudChoiceList() : cHudWidget(-1), m_unk0x98(0), m_unk0x9c(0), m_unk0xa0(0) {}
	~cHudChoiceList() { FUN_00419730(); }

	virtual void FUN_00419a30();                          // 0x41bef0 slot 0
	virtual void FUN_00419760();                          // 0x41be00 slot 3
	virtual int FUN_004038f0(int* p_out, int p_a);        // 0x41be30 slot 4
	virtual void FUN_00419a00(float* p_a, float* p_b);    // 0x41bec0 slot 5

	void FUN_0041bc20(int p_a, sVec2* p_pos, int* p_ids, int p_count, int p_selected, int* p_values,
	                  int p_flag, float p_scale, float p_f, int p_g);

	char m_unk0x48[0x50];
	int m_unk0x98; // 0x98
	int m_unk0x9c; // 0x9c selected entry
	int m_unk0xa0; // 0xa0
	char m_unk0xa4[0x08];
};

// SIZE 0x18c
// VTABLE: LEGORACERS2 0x52fae4
class cControlConfig : public cHudWidget {
public:
	cControlConfig();                                                     // 0x415760

	virtual void FUN_00419a30();                                          // 0x416130 slot 0
	virtual void FUN_00419720(int p_a);                                   // 0x4157f0 slot 1
	virtual void FUN_004038d0();                                          // 0x4158b0 slot 2
	virtual void FUN_00419760();                                          // 0x415a60 slot 3
	virtual int FUN_004038f0(int* p_out, int p_input);                    // 0x415ae0 slot 4
	virtual void FUN_00419a00(float* p_a, float* p_b);                    // 0x416090 slot 5

	void FUN_00415930(int p_id, sHudVec2* p_pos, int p_index, sCtlConfig* p_config, sCtlConfig* p_other,
	                  int p_wrap);
	void FUN_00416210();
	void FUN_00416700(int p_index, int p_on);
	float FUN_00416780();
	float FUN_004167e0();
	void FUN_00416a80(sCtlConfig* p_out);
	int FUN_00416aa0(int p_value, int p_kind, int p_type);

	float m_posX;                 // 0x48
	float m_posY;                 // 0x4c
	float m_extentL;              // 0x50
	float m_extentR;              // 0x54
	sCtlConfig m_config;          // 0x58
	sCtlConfig* m_other;          // 0x104 the other player's configuration
	int m_index;                  // 0x108 player index
	cOverlayText* m_texts[15];    // 0x10c
	int m_selected;               // 0x148 selected row
	cOverlayText* m_binds[11];    // 0x14c
	int m_editing;                // 0x178 row being rebound, -1: none
	cHudChoiceList* m_list1;      // 0x17c
	cHudChoiceList* m_list2;      // 0x180
	float m_unk0x184;             // 0x184
	int m_waiting;                // 0x188
};

const wchar_t* FUN_004155b0(int p_type, sCtlPair* p_binding);
const wchar_t* __stdcall FUN_00415570(sCtlConfig* p_config, int p_index);

extern char g_unk0x553888[];
extern wchar_t g_unk0x6ff400[];
extern unsigned int g_unk0x561714;
extern unsigned int g_unk0x561238;

#endif // CONTROLCONFIG_H
