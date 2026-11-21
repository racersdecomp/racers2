#ifndef OBJFLAGS_H
#define OBJFLAGS_H

// Flag helpers (inline in the original; they take the address of the flags word).
inline void FUN_inline_SetFlag(unsigned int* p_flags, unsigned int p_flag)
{
	if ((*p_flags & p_flag) != p_flag) {
		*p_flags |= p_flag;
	}
}

inline void FUN_inline_ClearFlag(unsigned int* p_flags, unsigned int p_flag)
{
	if (*p_flags & p_flag) {
		*p_flags &= ~p_flag;
	}
}

// Flag helpers that notify (0x2000000 is set when the flag ends up clear).
inline void FUN_inline_SetFlagNotify(unsigned int* p_flags, unsigned int p_flag)
{
	if ((*p_flags & p_flag) != p_flag) {
		*p_flags |= p_flag;
		if (!(*p_flags & p_flag)) {
			*p_flags |= 0x2000000;
		}
	}
}

inline void FUN_inline_ClearFlagNotify(unsigned int* p_flags, unsigned int p_flag)
{
	if (*p_flags & p_flag) {
		*p_flags &= ~p_flag;
		if (!(*p_flags & p_flag)) {
			*p_flags |= 0x2000000;
		}
	}
}

// The constructor (0x404150) is in carbuilderwheel.cpp.
// sObjectDesc::m_flags.
// SIZE 0x04
struct sObjectFlags {
	unsigned int FUN_inline_Bits() const { return *(const unsigned int*) this; } // the whole word (clouds.h)
	sObjectFlags(int p_a, int p_b, int p_c, int p_d, unsigned char p_e, int p_f, unsigned char p_g, int p_h, int p_i, int p_j);

	unsigned int m_bit0 : 1;
	unsigned int m_bit1 : 1;
	unsigned int m_bit2 : 1;
	unsigned int m_bit3 : 1; // visible
	unsigned int m_bit4 : 1;
	unsigned int m_bits5 : 8;
	unsigned int m_bits13 : 8;
	unsigned int m_bit21 : 1;
	unsigned int m_bit22 : 1;
	unsigned int m_bit23 : 1;
	unsigned int m_bit24 : 1;
	unsigned int m_bit25 : 1;
	unsigned int m_bits26 : 6;
};

#endif // OBJFLAGS_H
