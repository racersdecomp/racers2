// Placeholders for code that the controller configuration screen (controlconfig.cpp) calls but
// that belongs to other units.

#include "controlconfig.h"

// GLOBAL: LEGORACERS2 0x6ff400
wchar_t g_unk0x6ff400[0x40];
// GLOBAL: LEGORACERS2 0x561714
unsigned int g_unk0x561714;
// GLOBAL: LEGORACERS2 0x561238
unsigned int g_unk0x561238;

// STUB: LEGORACERS2 0x419730
void cHudWidget::FUN_00419730()
{
}

// STUB: LEGORACERS2 0x42b370
int sCtlTimer::FUN_0042b370(int p_type)
{
	return 0;
}

// STUB: LEGORACERS2 0x41bc20
void cHudChoiceList::FUN_0041bc20(int p_a, sVec2* p_pos, int* p_ids, int p_count, int p_selected,
                                  int* p_values, int p_flag, float p_scale, float p_f, int p_g)
{
}

void cHudChoiceList::FUN_00419a30()
{
}

void cHudChoiceList::FUN_00419760()
{
}

int cHudChoiceList::FUN_004038f0(int* p_out, int p_a)
{
	return 0;
}

void cHudChoiceList::FUN_00419a00(float* p_a, float* p_b)
{
}
