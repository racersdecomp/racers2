#include "carbrickdisplay.h"
#include "maths.h"

// Static initialisers (not reproduced): 0x46a240/0x46a250 (2 pi, from maths.h), 0x46a260/0x46a270
// (a "noname" sName24 global at 0x571628), 0x46a280 - 0x46a2c0 (float globals computed at start-up,
// e.g. 0x571618 = 1.0 / the constant at 0x546f84).

// This unit's pi (0x532990); the copy maths.h makes is only used by its 2 pi initialiser.
// GLOBAL: LEGORACERS2 0x532990
const float c_carBrickPi = 3.1415927f;

// STUB: LEGORACERS2 0x46a2e0
void cCarBrickDisplay::FUN_0046a2e0()
{
}

// FUNCTION: LEGORACERS2 0x46a4a0
void cCarBrickDisplay::FUN_0046a4a0()
{
	int i;
	int j;
	cObject** p = &m_objs[35];
	for (i = 9; i != 0; i--) {
		for (j = 4; j != 0; j--, p--) {
			(*p)->FUN_004a2fe0();
			if (*p) {
				delete *p;
			}
		}
	}

	for (i = 0x8c; i >= 0; i -= 4) {
		FUN_004042a0(*(cObject**) (i + (int) m_bricks));
	}

	cMemManager* mm = cMemManager::GetInstance();
	mm->Free(m_bricks);
}

// STUB: LEGORACERS2 0x46a500
void cCarBrickDisplay::FUN_0046a500(int* p_data, float* p_pos, int p_c, int p_d)
{
}

// FUNCTION: LEGORACERS2 0x46a880
void cCarBrickDisplay::FUN_0046a880()
{
	int i;
	int j;
	cObject** p = m_objs;
	for (i = 9; i != 0; i--) {
		for (j = 4; j != 0; j--, p++) {
			FUN_inline_SetFlagNotify(&(*p)->m_flags, 8);
		}
	}

	for (i = m_count - 1; i >= 0; i--) {
		((cCarBrick*) m_bricks[i])->FUN_00403d50();
	}

	m_count = 0;
	m_unk0x0c = 0;
}

// FUNCTION: LEGORACERS2 0x46a8e0
void cCarBrickDisplay::FUN_0046a8e0(int* p_data, float* p_pos, int p_c, int p_d)
{
	if (m_count > 0) {
		FUN_0046a880();
	}

	FUN_0046a500(p_data, p_pos, p_c, p_d);
	m_unk0x0c = p_data;
}
