#ifndef SCREENPRINTER_H
#define SCREENPRINTER_H

#include "gameview.h"

class cTextString;

// Screen printer (unit 0x45f750 - 0x45f9c0): an object that owns four overlay texts and prints
// formatted debug text through them ("TempString too small in ScreenPrinter()"). The name is a
// guess from that string. Created by code that is not decompiled yet (the constructor at
// 0x45f770 has one caller).

// The font holder gTheGameManager.m_pFontManager (cLegoFontManager, fontset.h) is a Game Manager member (gamemanager.h).

// PS2 sInitScreenPrint (cScreenPrint::cScreenPrint(sInitScreenPrint&)): the description is an sInitCObject head built as a temporary and copied in
// (op66, plan S2: these ctor heads were the invented ManagerDesc helper).
struct sInitScreenPrint : public sInitCObject {
	sInitScreenPrint(const sInitCObject& p_head) : sInitCObject(p_head) {}
};

// SIZE 0x68
// VTABLE: LEGORACERS2 0x5325b8
class cScreenPrint : public cObject {
public:
	// FUNCTION: LEGORACERS2 0x403910 FOLDED
	int ReInitialisable() { return 0; } // VTable0x14
	cScreenPrint(sInitScreenPrint& p_desc); // 0x45f770, out of line
	void InitialiseObject();                 // slot 4 (0x45f7a0): create the texts
	int UpdateObject(float p_time);        // VTable0x18: slot 6 (0x45f8a0): clear the texts
	void ShutDownObject();                 // slot 7 (0x45f870): free the texts
	int GetObjectSize() { return sizeof(*this); } // VTable0x50: 0x410380 (shared)

	void FixUpFonts();                              // give every text the current font
	void SetStringText(char* p_text, int p_slot); // set one text
	void ClearString(int p_slot);                    // clear one text
	void PrintSpec(int p_slot, char* p_format, ...); // printf into one text

	cTextString* m_texts[4]; // 0x58
	void Print(char*, ...); // PS2 (no PC body; return type assumed)
};

#endif // SCREENPRINTER_H
