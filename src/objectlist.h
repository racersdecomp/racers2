#ifndef OBJECTLIST_H
#define OBJECTLIST_H

#include "atomphysics.h"
#include "objflags.h"
class cCamera;
class cRenderObject;
struct sFileName;
struct Quaternion;
class cOcclusionDeterminer; // occlusion.h

// Object type (PS2 eObjType): priority in bits 0-7, main type in bits 8-31. The object list sorts on the whole
// word (PS2 and PC both compare it as one unsigned int).
class eObjType {
public:
	// FUNCTION: LEGORACERS2 0x401410
	eObjType(int p_mainType) { m_priority = 0; m_mainType = (eMainObjType) p_mainType; }

	// The sort order: main type, then priority, as one unsigned word. UNSURE-NAME (operator form)
	int operator>(const eObjType& p_other) const { return *(const unsigned int*) this > *(const unsigned int*) &p_other; }
	int operator<=(const eObjType& p_other) const { return *(const unsigned int*) this <= *(const unsigned int*) &p_other; }

	unsigned int m_priority : 8;   // 0x00 bits 0-7 Priority
	eMainObjType m_mainType : 24;  // 0x00 bits 8-31 MainType (signed: read with sar)
};

// Set of up to 256 bits. UNSURE-NAME
class cLayerMask {
public:
	cLayerMask() {}
	cLayerMask(unsigned char p_layer); // PS2 multidef (cReverbArea.cpp): one bit, or all bits for 0xfc
	int IsLayerOn(unsigned char p_bit);
	void FlipLayer(unsigned char p_bit);

	unsigned int m_bits[8]; // 0x00
};

// Object description read from the level files: the sInitCObject head (flags and names, objflags.h), then the
// placement.
struct sObjectDesc : public sInitCObject {
	sPlacementDesc m_placement; // 0x34
	char m_unk0x5c[4];          // 0x5c
};

// Where an object sits in the occlusion map, filled by cOcclusionDeterminer::GetOcclusionLink. It keeps its own
// inline constructor: cObject's member-store order depends on it.
// SIZE 0x04
struct cOcclusionLink {
	cOcclusionLink() : m_layer(-1), m_bitShift(0), m_index(0) {}

	signed char m_layer;    // 0x00 PS2 Layer, -1 = not in the map (-2 after a failed look-up)
	unsigned char m_bitShift; // 0x01 PS2 BitShift (signed char on PS2)
	short m_index;          // 0x02 PS2 Index
};

// Base game object, 0x58 bytes.
// VTABLE: LEGORACERS2 0x535240
class cObject {
public:
	float GetRadius() const { return m_radius; } // bounding radius. UNSURE-NAME
	cObjectControl& GetControl() { return m_flags; } // the object's flag word. UNSURE-NAME
	static cObject* GetcObject(const String24& p_name, int p_unused, cLayerMask* p_mask); // 0x4a37f0 (PS2 cObject::GetcObject)
	cObject(eObjType p_type, sInitCObject* p_desc, cAtomPhysics* p_unk0x54); // PS2 (eObjType, sInitCObject*, cAtomPhysics*)
	virtual ~cObject();
	virtual void StoreSubFrameState(const Vector& p_pos, const Quaternion& p_rot); // vtable+0x04
	// FUNCTION: LEGORACERS2 0x4038d0 FOLDED
	virtual void YouveBeenLinked() {}                 // VTable0x08: vtable+0x08: 0x4038d0 (folded ret)
	// FUNCTION: LEGORACERS2 0x4038d0 FOLDED
	virtual void YouveBeenUnlinked() {}                 // VTable0x0c: vtable+0x0c: 0x4038d0 (folded ret)
	virtual void InitialiseObject();                 // vtable+0x10
	// FUNCTION: LEGORACERS2 0x403920 FOLDED
	virtual int ReInitialisable() { return 1; }      // VTable0x14: vtable+0x14: 0x403920 (folded return 1)
	// FUNCTION: LEGORACERS2 0x403900 FOLDED
	virtual int UpdateObject(float p_time) { return 0; } // VTable0x18: vtable+0x18: 0x403900 (folded xor eax, eax; ret 4)
	virtual void ShutDownObject();                 // vtable+0x1c
	// Vtable slots 0x20 - 0x4c. Apart from Render and LinkToOcclusion these are trivial defaults, inline so that
	// no stub file needs them.
	// FUNCTION: LEGORACERS2 0x403910 FOLDED
	virtual int UpdatePhysics() { return 0; }
	// FUNCTION: LEGORACERS2 0x403910 FOLDED
	virtual int PreparePhysics() { return 0; }
	// FUNCTION: LEGORACERS2 0x4038d0 FOLDED
	virtual void UpdateCollision() {} // VTable0x28
	// FUNCTION: LEGORACERS2 0x4038d0 FOLDED
	virtual void PreRenderFunc() {}
	virtual void Render(); // vtable+0x30 (objectrender.cpp): draw the model instance
	// FUNCTION: LEGORACERS2 0x403930 FOLDED
	virtual void RenderDirectly(void*) {} // VTable0x34
	// FUNCTION: LEGORACERS2 0x403910 FOLDED
	virtual int GetSpecialType() { return 0; } // VTable0x38
	// FUNCTION: LEGORACERS2 0x4038e0 FOLDED
	virtual void ProcessMessage(String24& p_event, void* p_data) {} // event notification (0x4038e0): data is the sender or a value
	// FUNCTION: LEGORACERS2 0x403910 FOLDED
	virtual int GetCameraMode() { return 0; } // VTable0x40
	// FUNCTION: LEGORACERS2 0x4038f0 FOLDED
	virtual int SpecialCameraControl(cCamera*, int&) { return 0; } // VTable0x44
	virtual void LinkToOcclusion(cOcclusionDeterminer* p_a); // 0x4a30e0: add the model's bounding sphere to an occlusion map (objectlist.cpp)
	// FUNCTION: LEGORACERS2 0x403930 FOLDED
	virtual void RelinkToOcclusion(cOcclusionDeterminer*) {} // VTable0x4c

	void LinkToParent(cObject* p_parent, int p_flag);
	void UnlinkFromParent(int p_flag);
	// Empty: ForceEngineObjectLinking() calls it so the unit is linked in. UNSURE-SIG (return type)
	void DontUnlinkMe();
	void SetFading(int p_a);
	void UpdateCollObjectPosition();
	void CreateRenderObject(const sFileName& p_a, const Vector* p_b, const Quaternion* p_c, int p_d);
	void DeleteRenderObject();
	int IsVisible();  // objectrender.cpp: visibility test, also sets the fade
	void SwitchVisOnOff(int p_param); // bonusvortex.cpp: 0 sets the render/active flag bits 1-3, non-zero clears them

	static int ObjectsNeedOccluding; // 0x5499b8 (PS2 cObject::ObjectsNeedOccluding): tell the objects about the occlusion map

	eObjType m_type;            // 0x04
	cObjectControl m_flags;      // 0x08
	cObjectControl m_savedFlags; // 0x0c
	String24 m_name;            // 0x10
	String24 m_parentName;      // 0x28
	cObject* m_parent;         // 0x40
	sInitCObject* m_desc;      // 0x44 PS2 pInitData
	cRenderObject* m_pRenderObject;       // 0x48
	cOcclusionLink m_occlusion; // 0x4c PS2 OcclusionData
	float m_radius;           // 0x50
	cAtomPhysics* m_pPhysicsObject;       // 0x54
};

// "Main Object List" manager. The list itself lives in statics; the instance only has two flags.
struct cCollisionInfo; // collisiongrid.h (hdr28)

class cObjectList {
public:
	cObjectList() : m_unk0x00(0), m_unk0x04(0) {}
	~cObjectList() {}

	static cObjectList* GetpObjList(); // the singleton

	void ReallocList(int p_capacity);
	void AddObjectToList(const cObject* p_object);
	void RemoveObjectFromList(const cObject* p_object);
	void EnsureHeirarchyOrder();
	void ValidatePhysicalAndCollidables();
	void InitialiseAllObjects();
	void ReInitialiseAllObjects();
	void UpdateAllObjects(float p_time);
	void ShutDownAllObjects();
	cObject* GetcObject(const String24* p_name, int p_unused, cLayerMask* p_mask);

	void MoveAllObjects(float p_time);
	int RespondToCollisions(struct cCollisionInfo*& p_out); // PS2 signature; collect the contacts and resolve them; returns their number
	void StoreOldPQ();
	void PassPositionInfoToCollisionSystem(); // PS2 name: update the collision bodies of the collidable objects
	void DoNetworkStoreRecall(unsigned int* p_frame); // platform.cpp
	void MoveRenderObjectsToSubFrame(float p_dt); // objectrender.cpp
	void RenderAllObjects(float p_dt);
	int GetNumWorldCameras();               // objectrender.cpp
	cCamera* GetWorldCamera(int p_index); // objectrender.cpp

	// The object lists (.data / .bss order follows this declaration order).
	static int StaticBuff;                    // the list is still the static StaticObjList buffer
	static cObject** MainpObjectList;         // every object
	static unsigned int MaxObjects;           // capacity of MainpObjectList
	static int NumOfWorldObjects;
	static int NumCollidableObjects;
	static int NumPhysicalObjects;
	static cObject** MainpPhysicalList;
	static cObject** MainpCollidableList;
	static int PhysicalAndCollidablesValid;   // the two sub-lists match the main list

	int m_unk0x00; // 0x00
	int m_unk0x04; // 0x04
	void CalcCollisionPointsOnOtherObjects(cCollisionInfo* p_info, int p_count); // PS2, unreferenced (no PC code) (hdr28)
	void CalcCollisionVel(cCollisionInfo* p_info); // PS2, unreferenced (no PC code) (hdr28)
	void GetTotalVel(cAtomPhysics* p_physics, const Vector& p_pos, Vector& p_out); // PS2, unreferenced (no PC code) (hdr28)
	void SetLayerSleep(unsigned char p_layer, int p_sleep); // PS2, unreferenced (no PC code) (hdr28)
};


// The game loop timer: real time to whole physics ticks (PS2 cGameLoopTimeController).
class cGameLoopTimeController {
public:
	cGameLoopTimeController() { ResetTimer(0); }
	~cGameLoopTimeController() {}

	void ResetTimer(int p_a);
	int UpdateNewFrame(float& p_dt);

	unsigned int m_sec;      // 0x00
	unsigned int m_usec;     // 0x04
	unsigned int m_lastSec;  // 0x08
	unsigned int m_lastUsec; // 0x0c
	unsigned int m_ticks;    // 0x10
};

// The frame timer, shared by cObjectList's frame function, the pause mode and the movement update. A free function
// rather than a static member: a member's local-static guard would get a separate name in every unit, and there is
// one shared guard.
inline cGameLoopTimeController* FUN_inline_GetLoopTimeController()
{
	// The guard of LoopTimeControl.
	// GLOBAL: LEGORACERS2 0x6ff500
	// ??_B?1??FUN_inline_GetLoopTimeController@@YAPAVcGameLoopTimeController@@XZ@51

	// GLOBAL: LEGORACERS2 0x6ff520
	// ?LoopTimeControl@?1??FUN_inline_GetLoopTimeController@@YAPAVcGameLoopTimeController@@XZ@4V2@A
	static cGameLoopTimeController LoopTimeControl;
	return &LoopTimeControl;
}

void AppMainLoop();
void AppShutDown();

#endif // OBJECTLIST_H
