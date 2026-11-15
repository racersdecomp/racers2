#ifndef GAMESETTINGS_H
#define GAMESETTINGS_H

// The object behind the pointer at 0x53e3bc (game settings / profile; not decompiled). One
// declaration for every user: g25's glyph table reads the two player names at 0x04, g4's HUD
// positions the language at 0xb0. g11/g15 type more of it. Defined in stubs_integ.cpp.
struct sGameSettings {
	int m_unk0x00;          // 0x00
	wchar_t m_names[2][10]; // 0x04
	char m_unk0x2c[0xb0 - 0x2c];
	int m_language;         // 0xb0
};

extern sGameSettings* g_unk0x53e3bc;

#endif // GAMESETTINGS_H
