#ifndef FONTSET_H
#define FONTSET_H

#include "profile.h" // cUnk0x4c3540 (font)

// Unit 0x42ce40 - 0x42d0b0: the set of four on-screen fonts (two bases loaded from
// "game data\fonts\small_font.tga" / "normal_font.tga" and two variants derived from them), built
// from the table at 0x53fa20. The class name is a guess. The mode argument of the load / release
// functions selects which fonts: 0 = all four, 2 = only the last (index 1), else the first two.
// SIZE 0x20 (PS2 DWARF: m_pFonts cFont*[4], m_FontCharOrderIndex int[4]). The Game Manager holds it at +0xcc
// (g_unk0x5544c4, PS2 pFontManager); index 0 is the screen printer's font, 1 the normal one, 2 the large one,
// 3 the HUD's.

// PS2 DWARF eLegoFontMode.
enum eLegoFontMode { tLegoFontModeRace = 0, tLegoFontModeSecondaries = 1, tLegoFontModeBootCDCheck = 2 };

class cLegoFontManager {
public:
	cLegoFontManager();                     // 0x42ce60
	~cLegoFontManager();                    // empty (FOLDED 0x479030)
	void Initialise(); // PS2 name (no PC body; return type not attested)
	void ShutDown();            // release all four fonts
	void LoadFonts(eLegoFontMode p_mode); // create the selected fonts
	void DestroyFonts(eLegoFontMode p_mode);          // release the selected fonts

	cFont* m_pFonts[4];        // 0x00
	int m_FontCharOrderIndex[4];           // 0x10 character set index of each font
};

#endif // FONTSET_H
