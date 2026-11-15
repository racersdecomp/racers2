#ifndef SURFACEMANAGER_H
#define SURFACEMANAGER_H

#include "objectlist.h"

// One surface description, 0x14 bytes. Only the first float is known.
struct sSurface {
	float m_unk0x00;     // 0x00
	float m_unk0x04[4];  // 0x04
};

// The part of the object description that the surface manager copies (from description + 0x34).
struct sSurfaceTable {
	sSurface m_surfaces[0x40]; // 0x00
	char m_unk0x500[0x600];    // 0x500
};

// Description passed to the surface manager's factory: the generic header, then the table.
struct sSurfaceManagerDesc {
	unsigned int m_flags;   // 0x00
	sName24 m_name;         // 0x04
	sName24 m_parentName;   // 0x1c
	sSurfaceTable m_table;  // 0x34
};

class cSurfaceManagerBase;
extern cSurfaceManagerBase* g_surfaceManager;

// Abstract base of the surface manager, 0xb58 bytes (a cObject followed by the surface table). Its constructor records the
// instance in g_surfaceManager.
// SYNTHETIC: LEGORACERS2 0x4e7e90
// cSurfaceManagerBase::`scalar deleting destructor'

// VTABLE: LEGORACERS2 0x536d64
class cSurfaceManagerBase : public cObject {
public:
	cSurfaceManagerBase(int p_type, sSurfaceManagerDesc* p_desc)
		: cObject(p_type, (sObjectDesc*) p_desc, 0)
	{
		g_surfaceManager = this;
		m_table = p_desc->m_table;
	}

	virtual ~cSurfaceManagerBase() { g_surfaceManager = 0; }
	virtual sSurface* GetSurface(int p_index) = 0; // vtable+0x50
	virtual void FUN_004e7ec0() = 0;               // vtable+0x54

	sSurfaceTable m_table; // 0x58
};

// VTABLE: LEGORACERS2 0x536d08
class cSurfaceManager : public cSurfaceManagerBase {
public:
	cSurfaceManager(int p_type, sSurfaceManagerDesc* p_desc)
		: cSurfaceManagerBase(p_type, p_desc)
	{
	}
	virtual sSurface* GetSurface(int p_index);
	virtual void FUN_004e7ec0();
	virtual int GetSize();
};

#endif // SURFACEMANAGER_H
