#ifndef LAYERMANAGER_H
#define LAYERMANAGER_H

#include "objectlist.h"
#include "objectfactory.h"

#include <string.h>

// Object description of a cLayerManager (PS2 cLayerManager::cLayerManager(sInitLayerManager*), HIGH). The layer
// manager is not placed: the ctor (PC and PS2 alike) reads only the masks at 0x2f8 and the names at 0x438, so the
// head is the bare sInitCObject that cObject takes (op168; was sObjectDesc with the placement in the padding).
// SIZE 0x528
struct sInitLayerManager : public sInitCObject {
	char m_unk0x34[0x2c4];     // 0x034
	cLayerMask m_masks[10];      // 0x2f8
	String24 m_layerNames[10]; // 0x438
};

// The layer masks of a cLayerManager; the constructor clears all ten with a single memset.
// SIZE 0x140
struct sLayerMasks {
	sLayerMasks() { memset(m_masks, 0, sizeof(m_masks)); }

	cLayerMask m_masks[10]; // 0x00
};

struct sInitLayerManager;
// Named object-category masks ("layers"). The world (vtable 0x534ac8) finds its layer manager by
// the class name "ceLayerManager" (0x49b06c) and asks it for masks with GetLayerMask.
// SIZE 0x288
// VTABLE: LEGORACERS2 0x536bf0
class cLayerManager : public cObject {
public:
	cLayerManager(sInitLayerManager* p_desc);

	// FUNCTION: LEGORACERS2 0x4e6600
	virtual int GetObjectSize() { return sizeof(cLayerManager); }

	int GetLayerMask(const String24& p_name, cLayerMask& p_mask);

	sLayerMasks m_layers;     // 0x058
	String24 m_layerNames[10]; // 0x198
};

// Factory registered as "cLayerManager" (0x67dd20).
// VTABLE: LEGORACERS2 0x536be0
class cRegisterLayerManager : public cObjectFactory {
public:
	cRegisterLayerManager() : cObjectFactory("cLayerManager") {}

	// FUNCTION: LEGORACERS2 0x4e6510
	cObject* MakeGameObj(int p_unused, void* p_desc) { return new cLayerManager((sInitLayerManager*) p_desc); }
};

// Base of the world object (vtable 0x534ac8, constructor inlined at 0x49ae00): an object that loads
// the objects listed in a file. Only its vtable+0x10 override is in this unit. The name is unknown.
// VTABLE: LEGORACERS2 0x534b18
class cWorld : public cObject {
public:
	// Inlined into cLegoWorld's constructor (0x49ae10): type category 1, no description.
	cWorld(const sFileName& p_fileName) : cObject(tWorld, 0, 0), m_fileName(p_fileName) {}

	void InitialiseObject(); // vtable+0x10, 0x4e63b0 here

	sFileName m_fileName; // 0x58
};

// Header of each object record in the file loaded by cWorld::InitialiseObject.
// SIZE 0x20
struct sObjectRecordHeader {
	int m_unk0x00;  // 0x00
	String24 m_name; // 0x04 class name
	int m_unk0x1c;  // 0x1c
};

extern cObjectFactory* pRegisterLayerManager;

extern cRegisterLayerManager g_layerManagerFactory;

#endif // LAYERMANAGER_H
