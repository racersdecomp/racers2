#ifndef BODYBITS_H
#define BODYBITS_H

#include "stubs.h"

// Sets the body's bit 0 (cUnk0x54::m_unk0x0c). The `!= 0` normalisation keeps a load / and / store through a
// register even for a constant argument (c2 folds the value late); a plain `m_bit0 = 0` becomes `and [m],~1`
// (mcn1: 0x4d7300, 0x4d65a0 -> 100). Its own header: adding it to splineskeleton.h (or stubs.h) moved
// 0x450e70 / 0x428650 in units that include those headers (G10-style header ties).
inline void FUN_inline_SetBit0(cUnk0x54* p_body, int p_on)
{
	p_body->m_unk0x0cBits.m_bit0 = p_on != 0;
}

#endif
