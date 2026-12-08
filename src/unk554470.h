#ifndef UNK554470_H
#define UNK554470_H

// The game state / resource manager object at 0x554470 (unit around 0x427d90; not decompiled).
// +0x58 is the game mode (9 = racing). The resource methods 0x4290b0 - 0x429320 load and release
// cameras, models, scenes and lights by handle (the character builder, unk463b60.cpp).
#include "hudwidget.h"

class cUnk0x42b330;
class cCarBuilderChassis; // carbuilder.h
class cNetSound;          // gamenet.h
class cLegoMiniFig;       // minifig.h

class cUnk0x554470 {
public:
	int FUN_inline_GetState() { return m_unk0x58; }
	int IsYesNoSubMenuActive(); // cSecondaryManager methods (gameflow.h; inline in cutscene.cpp)
	int GetLastYesNoSubMenuResult();
	void SetRaceData() { FUN_inline_Hud()->SetRaceData(); } // (bonusgame.cpp)
	void StartYesNoSubMenu(float* p_a, int p_b, int p_c, int p_d, int p_e, int p_f) { FUN_inline_Hud()->StartYesNoSubMenu((int) p_a, p_b, p_c, p_d, p_e, p_f); }

	// The object is cSecondaryManager (gameflow.h, = cHudResources); this view forwards to it.
	cHudResources* FUN_inline_Hud() { return (cHudResources*) this; }
	void StartMenu(eMenuType p_a) { FUN_inline_Hud()->StartMenu(p_a); }
	int GetCamera3D(void** p_ptr) { return FUN_inline_Hud()->GetCamera3D((cObject**) p_ptr); }
	int GetMiniFig(cLegoMiniFig*& p_ptr) { return FUN_inline_Hud()->GetMiniFig(p_ptr); }
	int GetAmbientLight(void** p_ptr) { return FUN_inline_Hud()->GetAmbientLight((cObject**) p_ptr); }
	int GetDirectionalLight(void** p_ptr) { return FUN_inline_Hud()->GetDirectionalLight((cObject**) p_ptr); }
	void ReturnCamera3D(void** p_ptr, int p_handle) { FUN_inline_Hud()->ReturnCamera3D((cObject**) p_ptr, p_handle); }
	void ReturnMiniFig(cLegoMiniFig*& p_ptr, int p_handle) { FUN_inline_Hud()->ReturnMiniFig(p_ptr, p_handle); }
	void ReturnAmbientLight(void** p_ptr, int p_handle) { FUN_inline_Hud()->ReturnAmbientLight((cObject**) p_ptr, p_handle); }
	void ReturnDirectionalLight(void** p_ptr, int p_handle) { FUN_inline_Hud()->ReturnDirectionalLight((cObject**) p_ptr, p_handle); }

	char m_unk0x00[0x58];
	int m_unk0x58;  // 0x58
	char m_unk0x5c[0x10];
	cCarBuilderChassis* m_unk0x6c; // 0x6c (carbuilder.cpp)
	char m_unk0x70[0x8];
	cUnk0x42b330* m_unk0x78; // 0x78
	char m_unk0x7c[0x10];
	cNetSound* m_unk0x8c;    // 0x8c sound / event object (gamenet.cpp)
};

class cUnk0x42b330 {
public:
	unsigned int ReadButtons();
};

inline cUnk0x554470* FUN_inline_Unk554470() { return (cUnk0x554470*) g_unk0x554470; }

#endif // UNK554470_H
