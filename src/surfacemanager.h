#ifndef SURFACEMANAGER_H
#define SURFACEMANAGER_H

#include "objectlist.h"
#include "rgba.h"

// One surface description, 0x14 bytes (PS2 sPhysicalSurfaceProps): the surface manager's table entries and what
// cAtomPhysics::GetSurfacePropsAtPos (slot 3) fills in. Every contact handler (0x4402b0, 0x445990, 0x44b3d0, 0x451640)
// and the terrain's fallback (0x4cb780) start from the same defaults: the inline default constructor. The
// wheel's copy calls the colour constructor out of line (0x44bda0, flushed after 0x44b3d0).
struct sSurface {
	sSurface() : m_unk0x00(1.0f), m_unk0x04(0.0f), m_unk0x08(0.0f), m_colour(0, 0, 0, 0), m_type(0)
	{
		m_flags.m_bit0 = 0;
		m_flags.m_bit1 = 1;
		m_flags.m_rest = 0;
	}

	// Reset of the racer's surface record (cLegoRacer +0xe4) at the start of each physics step (cLegoCar::PreparePhysics
	// 0x442f20; the stores go through the materialised `add eax, 0xe4`) and by the minifig (car1/car2 sAISurface).
	void FUN_inline_ResetGrip()
	{
		m_type = 0;
		m_unk0x04 = 1.0f;
		m_unk0x00 = 1.0f;
	}

	float m_unk0x00;           // 0x00
	float m_unk0x04;           // 0x04
	float m_unk0x08;           // 0x08 amount (the dust / spark effects need >= 0.1)
	cRGBA m_colour;            // 0x0c
	short m_type;              // 0x10 priority; 100 = the surface that sets the wheel's m_unk0x2ac to 5
	union {
		unsigned short m_unk0x12;  // 0x12 bit 0: skid mark / ice, bit 1: dust
		struct {
			unsigned short m_bit0 : 1;
			unsigned short m_bit1 : 1;
			unsigned short m_rest : 14;
		} m_flags;
	};
};

// One entry of the surface manager's table as the description holds it: plain data with sSurface's layout. Not
// sSurface itself: the manager's constructor (0x4e7e20) has no element constructor loop, and it assigns the table
// in its body after storing g_surfaceManager, so the element type has no initialising constructor.
struct sSurfaceInit {
	float m_unk0x00;           // 0x00
	float m_unk0x04;           // 0x04
	float m_unk0x08;           // 0x08
	cRGBA m_colour;            // 0x0c (cRGBA's constructors initialise nothing by default)
	short m_type;              // 0x10
	unsigned short m_flags;    // 0x12
};

// The part of the object description that the surface manager copies (from description + 0x34); PS2
// sSurfaceManagerData.
struct sSurfaceTable {
	sSurfaceInit m_surfaces[0x40]; // 0x00
	char m_unk0x500[0x600];    // 0x500
};

// Description passed to the surface manager's factory: the generic header, then the table.
struct sSurfaceManagerDesc {
	cObjectControl m_flags;   // 0x00
	String24 m_name;         // 0x04
	String24 m_parentName;   // 0x1c
	sSurfaceTable m_table;  // 0x34
};

class cSurfaceManagerBase;

// Abstract base of the surface manager, 0xb58 bytes (a cObject followed by the surface table). Its constructor records the
// instance in cSurfaceManagerBase::pSurfaceManager.
// 0x4e7e90 is cSurfaceManagerBase's and cSurfaceManager's scalar deleting destructor, folded into one body (in the
// original and in our link); reccmp names the folded body after the first symbol in the PDB.
// SYNTHETIC: LEGORACERS2 0x4e7e90
// cSurfaceManager::`scalar deleting destructor'

// VTABLE: LEGORACERS2 0x536d64
class cSurfaceManagerBase : public cObject {
public:
	static cSurfaceManagerBase* pSurfaceManager; // PS2 cSurfaceManagerBase::pSurfaceManager (0x6843dc)
	cSurfaceManagerBase(int p_type, sSurfaceManagerDesc* p_desc)
		: cObject(p_type, (sObjectDesc*) p_desc, 0)
	{
		cSurfaceManagerBase::pSurfaceManager = this;
		m_table = p_desc->m_table;
	}

	virtual ~cSurfaceManagerBase() { cSurfaceManagerBase::pSurfaceManager = 0; }
	virtual sSurface* GetpSurface(int p_index) = 0; // vtable+0x50
	virtual void CheatMode_RallySurfaces() = 0;               // vtable+0x54

	sSurfaceTable m_table; // 0x58
};

// VTABLE: LEGORACERS2 0x536d08
class cSurfaceManager : public cSurfaceManagerBase {
public:
	cSurfaceManager(int p_type, sSurfaceManagerDesc* p_desc)
		: cSurfaceManagerBase(p_type, p_desc)
	{
	}
	virtual sSurface* GetpSurface(int p_index);
	virtual void CheatMode_RallySurfaces();
	// FUNCTION: LEGORACERS2 0x4e7e80
	virtual int GetSize() { return 0xb58; }
};

class cObjectFactory;
extern cObjectFactory* g_unk0x54af40;

#endif // SURFACEMANAGER_H
