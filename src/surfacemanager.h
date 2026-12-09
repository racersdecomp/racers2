#ifndef SURFACEMANAGER_H
#define SURFACEMANAGER_H

#include "objectlist.h"

// One surface description, 0x14 bytes. cTerrain2::VTable0x0c (0x4cb6d0) fills one in from the terrain.
struct sSurface {
	float m_unk0x00;           // 0x00
	float m_unk0x04;           // 0x04
	float m_unk0x08;           // 0x08
	unsigned char m_unk0x0c;   // 0x0c
	unsigned char m_unk0x0d;   // 0x0d
	unsigned char m_unk0x0e;   // 0x0e
	unsigned char m_unk0x0f;   // 0x0f
	short m_unk0x10;           // 0x10
	union {
		unsigned short m_unk0x12;  // 0x12 bit 0 / bit 1: two flags
		struct {
			unsigned short m_bit0 : 1;
			unsigned short m_bit1 : 1;
		} m_flags;
	};
};

// The part of the object description that the surface manager copies (from description + 0x34).
struct sSurfaceTable {
	sSurface m_surfaces[0x40]; // 0x00
	char m_unk0x500[0x600];    // 0x500
};

// Description passed to the surface manager's factory: the generic header, then the table.
struct sSurfaceManagerDesc {
	unsigned int m_flags;   // 0x00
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

#endif // SURFACEMANAGER_H
