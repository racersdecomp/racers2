// Placeholders for code and data of other units that textbox.cpp uses. Data tables carry the
// original contents (read from the executable).
#include "textbox.h"

// The colour of the text box text; written elsewhere at run time (bss, 0x561714).
unsigned int g_unk0x561714;

// The object at 0x554488 (the HUD resources). Unannotated: 0x554488 is inside the cGameManager.
cTextBoxResources* g_unk0x554488;

// STUB: LEGORACERS2 0x4359a0
int cTextBoxResources::FUN_004359a0(const void* p_player)
{
	return -1;
}

// STUB: LEGORACERS2 0x415570
const wchar_t* cTextBoxControls::FUN_00415570(const void* p_controls, int p_index)
{
	return L"";
}

// The speaker table (0x543728) and the voice sets (0x5436e0).
sTextBoxSpeaker g_textBoxSpeakers[63] = {
	{333, 81, 2, "sparky", -2},
	{487, -1, 2, "mr cunningham", -2},
	{488, 52, 1, "pippin", -2},
	{489, -1, 2, "baron rosso", -2},
	{226, 56, 2, "johnny thunder", -2},
	{490, -1, 3, "cassiopeia", -2},
	{491, -1, 2, "mac", -2},
	{492, -1, 2, "frankie solido", -2},
	{210, 65, 2, "workman2", 6},
	{205, 63, 2, "postman", 5},
	{206, 62, 2, "fireman", 4},
	{207, 64, 2, "policeman", 0},
	{204, 67, 2, "workman1", 3},
	{211, 69, 2, "workman3", 3},
	{203, 66, 2, "professor", -1},
	{212, 68, 2, "foreman", -1},
	{208, 60, 2, "doctor", -1},
	{209, 61, 1, "nurse", -1},
	{213, 59, 2, "lighthouse keeper", -1},
	{214, 71, 1, "Jan", -1},
	{215, 72, 1, "Gillian", -1},
	{216, 73, 1, "Suzie", -1},
	{217, 70, 2, "Steve", 1},
	{218, 78, 2, "generic male1", -1},
	{219, 79, 2, "generic male2", -1},
	{220, 80, 2, "generic male3", -1},
	{221, 75, 1, "generic female1", -1},
	{222, 76, 1, "generic female2", -1},
	{223, 77, 1, "generic female3", -1},
	{224, 58, 2, "coastguard", 2},
	{493, 74, 2, "fisherman", -1},
	{494, 57, 2, "sam sanister", 15},
	{495, 53, 2, "slyboots", 16},
	{496, 51, 2, "achu", 18},
	{497, 54, 2, "tribesman1", 21},
	{498, 55, 2, "tribesman2", 19},
	{225, 50, 1, "alexis sanister", 20},
	{499, 99, 2, "mike", 17},
	{500, 89, 0, "", -1},
	{501, 86, 2, "eskimo1", 7},
	{502, 87, 2, "eskimo2", 8},
	{503, 85, 2, "ross", 11},
	{504, 84, 2, "crystal", 13},
	{505, 83, 2, "cosmo", 9},
	{506, 88, 2, "scooter", 12},
	{263, 82, 2, "arctic doc", 10},
	{265, 94, 3, "rigel", 23},
	{262, 93, 2, "bb", 24},
	{507, 92, 2, "doc", 25},
	{264, 90, 3, "vega", 30},
	{266, 91, 3, "altair", 27},
	{508, 97, 3, "scientist", 28},
	{509, 98, 3, "antares", 29},
	{510, 95, 2, "rocket racer", 37},
	{511, -1, 4, "lightor", 42},
	{512, 96, 4, "warrior", 44},
	{513, -1, 4, "halloween", 41},
	{514, -1, 4, "xmas2", 38},
	{515, -1, 4, "beige racer", 39},
	{516, -1, 4, "xmas1", 40},
	{517, -1, 4, "green racer", 43},
	{-1, -1, 2, "", -1},
	{-1, -1, 2, "", -1},
};

sTextBoxVoiceSet g_textBoxVoices[6] = {
	{7, "JibberBerg", "Berg\\berg"},
	{10, "JibberGenFemale", "Generic Females\\Genf3"},
	{8, "JibberGenMale", "Generic Men\\Genmn1"},
	{10, "JibberMartian", "Martians\\Alien"},
	{10, "JibberWarrior", "Warrior\\War"},
	{6, "JibberAngry", "Generic Men\\Angry"},
};
