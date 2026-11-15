#ifndef UNK554490_H
#define UNK554490_H

#include "objectlist.h"

// Object behind g_unk0x554490 (HUD / game state?).
class cUnk0x554490 {
public:
	void FUN_0045ffb0(int p_a, int p_b, float p_c, int p_d);
	void FUN_0045feb0(int p_a, const sName24& p_name, float p_time, int p_b);
	void FUN_00460050(int p_a);
	void FUN_0045fad0(float p_a); // (cutscene.cpp)
	void FUN_00460070();          // (cutscene.cpp)
	void FUN_0045faf0(int p_a, int p_b, float p_c, int p_d);

	char m_unk0x00[0x5c]; // 0x00
	int m_unk0x5c;        // 0x5c (unk463b60.cpp)
	char m_unk0x60[0xc];  // 0x60
	int m_unk0x6c;        // 0x6c (event.cpp)
};

extern cUnk0x554490* g_unk0x554490;

#endif // UNK554490_H
