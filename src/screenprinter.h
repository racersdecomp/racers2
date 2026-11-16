#ifndef SCREENPRINTER_H
#define SCREENPRINTER_H

#include "overlay.h"
#include "gameview.h"

// Screen printer (unit 0x45f750 - 0x45f9c0): an object that owns four overlay texts and prints
// formatted debug text through them ("TempString too small in ScreenPrinter()"). The name is a
// guess from that string. Created by code that is not decompiled yet (the constructor at
// 0x45f770 has one caller).

// The font holder g_unk0x5544c4 (sHudFontHolder, gameview.h) is a Game Manager member (gmglobals.h).

// SIZE 0x68
// VTABLE: LEGORACERS2 0x5325b8
class cScreenPrinter : public cObject {
public:
	// FUNCTION: LEGORACERS2 0x403910 FOLDED
	int VTable0x14() { return 0; }
	cScreenPrinter(sObjectDesc* p_desc); // 0x45f770, out of line
	void FUN_004a2f10();                 // slot 4 (0x45f7a0): create the texts
	int VTable0x18(float p_time);        // slot 6 (0x45f8a0): clear the texts
	void FUN_004a2fe0();                 // slot 7 (0x45f870): free the texts
	int VTable0x50() { return sizeof(*this); } // 0x410380 (shared)

	void FUN_0045f8d0();                              // give every text the current font
	void FUN_0045f900(const char* p_text, int p_slot); // set one text
	void FUN_0045f930(int p_slot);                    // clear one text
	void FUN_0045f950(int p_slot, const char* p_format, ...); // printf into one text

	cOverlayText* m_texts[4]; // 0x58
};

#endif // SCREENPRINTER_H
