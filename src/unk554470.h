#ifndef UNK554470_H
#define UNK554470_H

// The game state / resource manager object at 0x554470 (unit around 0x427d90; not decompiled).
// +0x58 is the game mode (9 = racing). The resource methods 0x4290b0 - 0x429320 load and release
// cameras, models, scenes and lights by handle (the character builder, unk463b60.cpp).
#include "hudwidget.h"

class cUnk0x42b330;
class cCarBuilderChassis; // carbuilder.h
class cNetSound;          // gamenet.h

class cUnk0x554470 {
public:
	int FUN_inline_GetState() { return m_unk0x58; }
	int FUN_00427e90(); // cSecondaryManager methods (gameflow.h; inline in cutscene.cpp)
	int FUN_00427ea0();
	void FUN_00428650() { FUN_inline_Hud()->FUN_00428650(); } // (bonusgame.cpp)
	void FUN_00427e40(float* p_a, int p_b, int p_c, int p_d, int p_e, int p_f) { FUN_inline_Hud()->FUN_00427e40((int) p_a, p_b, p_c, p_d, p_e, p_f); }

	// The object is cSecondaryManager (gameflow.h, = cHudResources); this view forwards to it.
	cHudResources* FUN_inline_Hud() { return (cHudResources*) this; }
	void FUN_00427d90(int p_a) { FUN_inline_Hud()->FUN_00427d90(p_a); }
	int FUN_004290b0(void** p_ptr) { return FUN_inline_Hud()->FUN_004290b0((cObject**) p_ptr); }
	int FUN_00429180(void** p_ptr) { return FUN_inline_Hud()->FUN_00429180((cObject**) p_ptr); }
	int FUN_00429220(void** p_ptr) { return FUN_inline_Hud()->FUN_00429220((cObject**) p_ptr); }
	int FUN_004292a0(void** p_ptr) { return FUN_inline_Hud()->FUN_004292a0((cObject**) p_ptr); }
	void FUN_00429130(void** p_ptr, int p_handle) { FUN_inline_Hud()->FUN_00429130((cObject**) p_ptr, p_handle); }
	void FUN_004291e0(void** p_ptr, int p_handle) { FUN_inline_Hud()->FUN_004291e0((cObject**) p_ptr, p_handle); }
	void FUN_00429280(void** p_ptr, int p_handle) { FUN_inline_Hud()->FUN_00429280((cObject**) p_ptr, p_handle); }
	void FUN_00429320(void** p_ptr, int p_handle) { FUN_inline_Hud()->FUN_00429320((cObject**) p_ptr, p_handle); }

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
	unsigned int FUN_0042b330();
};

inline cUnk0x554470* FUN_inline_Unk554470() { return (cUnk0x554470*) g_unk0x554470; }

#endif // UNK554470_H
