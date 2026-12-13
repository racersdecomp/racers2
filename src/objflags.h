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
// The ten-argument ctor is its only constructor (PS2: one out-of-line copy, 94 call sites, all passing the ten
// constants); every object description head builds its flags with it (op61). Member set and names: PS2 DWARF.
// SIZE 0x04
struct cObjectControl {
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
	cObjectControl(int p_PhysicsSleep, int p_RenderSleep, int p_UpdateSleep, int p_NeedsIniting, unsigned char p_LayerNumber, int p_EditorSleepAll, unsigned char p_AIData, int p_NoAutoDelete, int p_MemAlloced, int p_NoRenderInterp);

	unsigned int NeedsIniting : 1;
	unsigned int PhysicsSleep : 1;
	unsigned int UpdateSleep : 1;
	unsigned int RenderSleep : 1; // visible
	unsigned int EditorSleepAll : 1;
	unsigned int LayerNumber : 8;
	unsigned int AIData : 8;
	unsigned int FixedToTerrain : 1;
	unsigned int NoAutoDelete : 1;
	unsigned int MemAlloced : 1;
	unsigned int StripInGame : 1;
	unsigned int NoRenderInterp : 1;
	unsigned int EyeCandyness : 2;
	unsigned int Padding : 4;
};

// FUNCTION: LEGORACERS2 0x404150
inline cObjectControl::cObjectControl(int p_PhysicsSleep, int p_RenderSleep, int p_UpdateSleep, int p_NeedsIniting, unsigned char p_LayerNumber, int p_EditorSleepAll, unsigned char p_AIData, int p_NoAutoDelete, int p_MemAlloced, int p_NoRenderInterp)
{
	NeedsIniting = p_NeedsIniting;
	PhysicsSleep = p_PhysicsSleep;
	UpdateSleep = p_UpdateSleep;
	RenderSleep = p_RenderSleep;
	EditorSleepAll = p_EditorSleepAll;
	LayerNumber = p_LayerNumber;
	AIData = p_AIData;
	FixedToTerrain = 0;
	NoAutoDelete = p_NoAutoDelete;
	MemAlloced = p_MemAlloced;
	StripInGame = 0;
	NoRenderInterp = p_NoRenderInterp;
	EyeCandyness = 0;
	Padding = 0;
}

// PS2 sInitCObject (multidef = inline; out-of-line PS2 copy in Weapon Slizer.cpp): the head of an object
// description - the flag word and the two names, copied from the pointed-to strings.
// SIZE 0x34
struct sInitCObject {
	// FUNCTION: LEGORACERS2 0x4041e0
	sInitCObject(const cObjectControl& p_state, const String24* p_name, const String24* p_parentName)
		: m_flags(p_state), m_name(*p_name), m_parentName(*p_parentName)
	{
	}

	cObjectControl m_flags;   // 0x00 State
	String24 m_name;         // 0x04 ObjName
	String24 m_parentName;   // 0x1c ParentName
};

// PS2 eMainObjType (eObjType::MainType).
enum eMainObjType {
	tUnknown = 0,
	tWorld = 1,
	tSkyBox = 2,
	tCamera = 3,
	tForcePoint = 4,
	tForceUniJoint = 5,
	tForceSpring = 6,
	tGeneralM2 = 7,
	tGeneralM1 = 8,
	tGeneral = 9,
	tGeneralP1 = 10,
	tGeneralP2 = 11,
	tGeneralP3 = 12,
	tGeneralP4 = 13,
	tForceContactControl = 14,
	tViz = 15,
	tObjectLastType = 16,
	ForceDWord = 0xffffff
};

#endif // OBJFLAGS_H
