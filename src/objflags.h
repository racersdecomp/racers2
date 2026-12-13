#ifndef OBJFLAGS_H
#define OBJFLAGS_H

#include "name.h"

// The inline constructor's out-of-line copy (0x404150) is emitted by carbuilderwheel.cpp.
// sObjectDesc::m_flags. PS2: cObjectControl (Object Control.cpp), ctor (int PhysicsSleep, int RenderSleep,
// int UpdateSleep, int NeedsIniting, unsigned char LayerNumber, int EditorSleepAll, unsigned char AIData,
// int NoAutoDelete, int MemAlloced, int NoRenderInterp); bits: 0 NeedsIniting, 1 PhysicsSleep, 2 UpdateSleep,
// 3 RenderSleep, 4 EditorSleepAll, 5-12 LayerNumber, 13-20 AIData, 21 FixedToTerrain (= 0), 22 NoAutoDelete,
// 23 MemAlloced, 24 StripInGame (= 0), 25 NoRenderInterp, 26-27 EyeCandyness (= 0), 28-31 Padding (= 0).
// It is an inline header ctor (PS2 multidef): called out of line from 0x403fd0 0x4297d0 0x4409a0 0x451d80
// 0x46a940 0x47c090 0x4ce3c0 0x4cfe60 0x4f6f70 0x4fdd30 in the original, expanded elsewhere. Several of those
// callers expand it in our build because their own later inline sites are still missing (ipad3 expected drops).
// SIZE 0x04
struct sObjectFlags {
	unsigned int FUN_inline_Bits() const { return *(const unsigned int*) this; } // the whole word (clouds.h)
	unsigned int& FUN_inline_BitsRef() { return *(unsigned int*) this; } // the word as an lvalue (raw RMW code)
	void FUN_inline_SetBits(unsigned int p_bits) { *(unsigned int*) this = p_bits; }
	// The word updated as a whole (the object units kept these as file-local twins; no PS2 member name survives).
	void FUN_inline_Or(unsigned int p_bits) { *(unsigned int*) this |= p_bits; }
	void FUN_inline_SetMask(unsigned int p_clear, unsigned int p_set) { *(unsigned int*) this = *(unsigned int*) this & p_clear | p_set; }
	// Set / clear one bit. In the original the helper received the ADDRESS of the word (hst4); the member
	// operates on *this through a pointer, which is the same thing at every call site.
	void FUN_inline_SetFlag(unsigned int p_flag)
	{
		unsigned int* p_flags = (unsigned int*) this;
		if ((*p_flags & p_flag) != p_flag) {
			*p_flags |= p_flag;
		}
	}
	void FUN_inline_ClearFlag(unsigned int p_flag)
	{
		unsigned int* p_flags = (unsigned int*) this;
		if (*p_flags & p_flag) {
			*p_flags &= ~p_flag;
		}
	}
	// Flag set / clear that notify (0x2000000 is set when the flag ends up clear).
	void FUN_inline_SetFlagNotify(unsigned int p_flag)
	{
		unsigned int* p_flags = (unsigned int*) this;
		if ((*p_flags & p_flag) != p_flag) {
			*p_flags |= p_flag;
			if (!(*p_flags & p_flag)) {
				*p_flags |= 0x2000000;
			}
		}
	}
	void FUN_inline_ClearFlagNotify(unsigned int p_flag)
	{
		unsigned int* p_flags = (unsigned int*) this;
		if (*p_flags & p_flag) {
			*p_flags &= ~p_flag;
			if (!(*p_flags & p_flag)) {
				*p_flags |= 0x2000000;
			}
		}
	}
	sObjectFlags(int p_a, int p_b, int p_c, int p_d, unsigned char p_e, int p_f, unsigned char p_g, int p_h, int p_i, int p_j);
	explicit sObjectFlags(unsigned int p_bits) { *(unsigned int*) this = p_bits; }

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

// FUNCTION: LEGORACERS2 0x404150
inline sObjectFlags::sObjectFlags(int p_a, int p_b, int p_c, int p_d, unsigned char p_e, int p_f, unsigned char p_g, int p_h, int p_i, int p_j)
{
	m_bit0 = p_d;
	m_bit1 = p_a;
	m_bit2 = p_c;
	m_bit3 = p_b;
	m_bit4 = p_f;
	m_bits5 = p_e;
	m_bits13 = p_g;
	m_bit21 = 0;
	m_bit22 = p_h;
	m_bit23 = p_i;
	m_bit24 = 0;
	m_bit25 = p_j;
	m_bits26 = 0;
}

// PS2 sInitCObject (multidef = inline; out-of-line PS2 copy in Weapon Slizer.cpp): the head of an object
// description - the flag word and the two names, copied from the pointed-to strings.
// SIZE 0x34
struct sInitCObject {
	// FUNCTION: LEGORACERS2 0x4041e0
	sInitCObject(const sObjectFlags& p_state, const String24* p_name, const String24* p_parentName)
		: m_flags(p_state), m_name(*p_name), m_parentName(*p_parentName)
	{
	}

	sObjectFlags m_flags;   // 0x00 State
	String24 m_name;         // 0x04 ObjName
	String24 m_parentName;   // 0x1c ParentName
};

#endif // OBJFLAGS_H
