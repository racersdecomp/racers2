#ifndef OBJECTLIST_H
#define OBJECTLIST_H

#include "atomphysics.h"
#include "objflags.h"
class cCamera;
class cRenderObject;
struct sFileName;
struct Quaternion;
class cOcclusionDeterminer; // occlusion.h

// Object type id; the constructor at 0x401410 stores p_category << 8. The name is a guess.
class cTypeId {
public:
	// FUNCTION: LEGORACERS2 0x401410
	cTypeId(int p_category) { m_id = p_category << 8; }

	unsigned int m_id; // 0x00
};

// Set of up to 256 bits. The name is a guess.
class cLayerMask {
public:
	cLayerMask() {}
	cLayerMask(unsigned char p_layer); // PS2 multidef (cReverbArea.cpp): one bit, or all bits for 0xfc
	int IsLayerOn(unsigned char p_bit);
	void FlipLayer(unsigned char p_bit);

	unsigned int m_bits[8]; // 0x00
};

// Object description read from the level files: the PS2 sInitCObject head (flags and names, 0x34 bytes, objflags.h)
// then the placement. PS2 cObject takes the head as sInitCObject* (op128, D0 of initdesc_hierarchy_1215).
struct sObjectDesc : public sInitCObject {
	sPlacementDesc m_placement; // 0x34
	char m_unk0x5c[4];          // 0x5c
};

// PS2 cOcclusionLink (Terrain Oclusion.cpp, cObject::OcclusionData): where an object sits in the occlusion map,
// filled by cOcclusionDeterminer::GetOcclusionLink. Its inline constructor (cObject's init list) is what gives the
// original's member-store order in 0x4a2e20 (sch2: the stores of an inlined sub-object constructor may-alias the outer
// stores, rule Q1).
// SIZE 0x04
struct cOcclusionLink {
	cOcclusionLink() : m_layer(-1), m_bitShift(0), m_index(0) {}

	signed char m_layer;    // 0x00 PS2 Layer, -1 = not in the map (-2 after a failed look-up)
	unsigned char m_bitShift; // 0x01 PS2 BitShift (signed char on PS2)
	short m_index;          // 0x02 PS2 Index
};

// Base game object, 0x58 bytes. The name cObject is a guess.
// VTABLE: LEGORACERS2 0x535240
class cObject {
public:
	float GetRadius() const { return m_radius; } // op63: was a file-local copy in objectrender.cpp. UNSURE-NAME
	cObjectControl& GetControl() { return m_flags; } // UNSURE-NAME: the flags word is reached through one inline site (R0, 0x48bf10 / 0x487e20)
	static cObject* GetcObject(const String24& p_name, int p_unused, cLayerMask* p_mask); // 0x4a37f0 (PS2 cObject::GetcObject)
	cObject(cTypeId p_type, sInitCObject* p_desc, cAtomPhysics* p_unk0x54); // PS2 (eObjType, sInitCObject*, cAtomPhysics*)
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
	// Slots 0x20 - 0x4c of the original vtable. Placeholder bodies (inline so that no stub file
	// needs them), except 0x30 (0x4aa790, objectrender.cpp); 0x48 is 0x4a30e0 in the original, the rest are shared
	// trivial functions.
	// FUNCTION: LEGORACERS2 0x403910 FOLDED
	virtual int UpdatePhysics() { return 0; }
	// FUNCTION: LEGORACERS2 0x403910 FOLDED
	virtual int PreparePhysics() { return 0; }
	// FUNCTION: LEGORACERS2 0x4038d0 FOLDED
	virtual void UpdateCollision() {} // VTable0x28
	// FUNCTION: LEGORACERS2 0x4038d0 FOLDED
	virtual void PreRenderFunc() {}
	virtual void Render(); // vtable+0x30 (objectrender.cpp): draw the model instance; named after
	                             // its address because cAtomPhysics has an int VTable0x30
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
	// PS2 name: an empty function, the one thing ForceEngineObjectLinking() calls. On PC that call (first one in
	// ForceEngineObjectLinking) goes to the folded empty function 0x479030. The return type is a guess.
	void DontUnlinkMe();
	void SetFading(int p_a);
	void UpdateCollObjectPosition();
	void CreateRenderObject(const sFileName& p_a, const Vector* p_b, const Quaternion* p_c, int p_d);
	void DeleteRenderObject();
	int IsVisible();  // objectrender.cpp: visibility test, also sets the fade
	void SwitchVisOnOff(int p_param); // bonusvortex.cpp: 0 sets the render/active flag bits 1-3, non-zero clears them

	static int ObjectsNeedOccluding; // 0x5499b8 (PS2 cObject::ObjectsNeedOccluding): tell the objects about the occlusion map

	cTypeId m_type;            // 0x04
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

// "Main Object List" manager. The list itself lives in globals; the instance only has a flag.
// The name cObjectList is a guess.
struct cCollisionInfo; // collisiongrid.h (hdr28)

class cObjectList {
public:
	cObjectList() : m_unk0x00(0), m_unk0x04(0) {}
	~cObjectList() {}

	static cObjectList* GetpObjList(); // GetMemorySys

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

	// The object lists (PS2 cObjectList statics, LR2.MAP Object Control.cpp; .data / .bss order on PC the same).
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

// The frame timer: a function-local static (0x6ff520, guard 0x6ff500) shared by cObjectList's frame function, the
// pause mode and the movement update. PS2 has this body as the static member
// cGameLoopTimeController::GetLoopTimeController() (local static LoopTimeControl); on PC it is a free function (VC6
// gives a member's local-static guard a separate ?$S name in every unit, the original has one shared guard).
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
