#ifndef LAYERMANAGER_H
#define LAYERMANAGER_H

#include "objectlist.h"

#include <string.h>

// Object description of a cLayerManager.
struct sLayerManagerDesc : public sObjectDesc {
	char m_unk0x60[0x298];    // 0x060
	cBitSet m_masks[10];      // 0x2f8
	sName24 m_layerNames[10]; // 0x438
};

// The layer masks of a cLayerManager; the constructor clears all ten with a single memset.
// SIZE 0x140
struct sLayerMasks {
	sLayerMasks() { memset(m_masks, 0, sizeof(m_masks)); }

	cBitSet m_masks[10]; // 0x00
};

// Named object-category masks ("layers"). The world (vtable 0x534ac8) finds its layer manager by
// the class name "ceLayerManager" (0x49b06c) and asks it for masks with FUN_004e6610.
// SIZE 0x288
// VTABLE: LEGORACERS2 0x536bf0
class cLayerManager : public cObject {
public:
	cLayerManager(sObjectDesc* p_desc);

	virtual int FUN_004e6600(); // vtable+0x50, size of the object

	int FUN_004e6610(const char* p_name, cBitSet* p_mask);

	sLayerMasks m_layers;     // 0x058
	sName24 m_layerNames[10]; // 0x198
};

// Factory registered as "cLayerManager" (0x67dd20).
// VTABLE: LEGORACERS2 0x536be0
class cLayerManagerFactory : public cObjectFactory {
public:
	cLayerManagerFactory() : cObjectFactory("cLayerManager") {}

	cObject* FUN_004a3e60(int p_unused, sObjectDesc* p_desc); // vtable+0x04, 0x4e6510 here
};

// Base of the world object (vtable 0x534ac8, constructor inlined at 0x49ae00): an object that loads
// the objects listed in a file. Only its vtable+0x10 override is in this unit. The name is unknown.
// VTABLE: LEGORACERS2 0x534b18
class cUnk0x534b18 : public cObject {
public:
	// Inlined into cGmWorld's constructor (0x49ae10): type category 1, no description.
	cUnk0x534b18(const sFileName& p_fileName) : cObject(1, 0, 0), m_fileName(p_fileName) {}

	void FUN_004a2f10(); // vtable+0x10, 0x4e63b0 here

	sFileName m_fileName; // 0x58
};

// Header of each object record in the file loaded by cUnk0x534b18::FUN_004a2f10.
// SIZE 0x20
struct sObjectRecordHeader {
	int m_unk0x00;  // 0x00
	sName24 m_name; // 0x04 class name
	int m_unk0x1c;  // 0x1c
};

#endif // LAYERMANAGER_H
