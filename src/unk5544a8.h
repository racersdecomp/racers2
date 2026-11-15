#ifndef UNK5544A8_H
#define UNK5544A8_H

// The screen / menu object at 0x5544a8 (unit around 0x41dcc0; not decompiled).
class cUnk0x5544a8 {
public:
	void FUN_0041dcc0(int p_a, int p_b); // (gamenet.cpp)
	void FUN_0041de70(int p_a);          // (cutscene.cpp)
};

extern cUnk0x5544a8* g_unk0x5544a8;

#endif // UNK5544A8_H
