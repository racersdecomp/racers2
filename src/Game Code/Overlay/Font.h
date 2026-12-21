#ifndef FONTSET_H
#define FONTSET_H

struct cFont;

// Unit 0x42ce40 - 0x42d0b0: the set of four on-screen fonts (two bases loaded from
// "game data\fonts\small_font.tga" / "normal_font.tga" and two variants derived from them), built
// from the table at 0x53fa20. The class name is a guess. The mode argument of the load / release
// functions selects which fonts: 0 = all four, 2 = only the last (index 1), else the first two.
// PS2 eLegoFontHandle: index into cLegoFontManager::m_pFonts.
enum eLegoFontHandle {
	FontHandleTextBox = 0,
	FontHandleMenuTitle = 1,
	FontHandleMenu = 2,
	FontHandleHUDNormal = 3,
	MaxLegoFonts = 4
};

// SIZE 0x20 (PS2 DWARF: m_pFonts cFont*[4], m_FontCharOrderIndex int[4]). The Game Manager holds it at +0xcc
// (gTheGameManager.m_pFontManager, PS2 pFontManager); index 0 is the screen printer's font, 1 the normal one, 2 the large one,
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

	cFont* m_pFonts[MaxLegoFonts];  // 0x00
	int m_FontCharOrderIndex[MaxLegoFonts]; // 0x10 character set index of each font
public: // PS2-DECL block: PS2 method names; return types unknown (void placeholder), all UNSURE-SIG
	void IsCharInFont(eLegoFontHandle, unsigned short) const; // stripped on PS2, absent from PS2 function list (unused in LR2.MAP): cLegoFontManager::IsCharInFont(eLegoFontHandle,unsigned short) const
	void GetFontCharOrder(eLegoFontHandle) const; // stripped on PS2, absent from PS2 function list (unused in LR2.MAP): cLegoFontManager::GetFontCharOrder(eLegoFontHandle) const
};

#endif // FONTSET_H
