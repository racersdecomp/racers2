#ifndef CINEMATICMANAGER_H
#define CINEMATICMANAGER_H

#include "camera.h"

class cCinematicCamera;
class cCinematicSpline;

// sCineEntry::m_kind: the shot kind (the "$shot" tokens, 1 - 9): camera source (fixed / object / path) x look-at
// target (static / object / path). The values index g_cineUpdateTable (PS2 UpdateShot<Source><Target>; 0 is
// UpdateShotNULL); 7 (PathStatic) has no PC body and is promoted to 8 by cCinematicEvent::Initialise. UNSURE-NAME
enum eShotKind {
	tShotNone = 0,
	tShotFixedStatic,
	tShotFixedObject,
	tShotFixedPath,
	tShotObjectStatic,
	tShotObjectObject,
	tShotObjectPath,
	tShotPathStatic,
	tShotPathObject,
	tShotPathPath
};

// sCineEntry::m_zoomMode: index into g_cineFovTable, named after the PS2 zoom methods; 0 is also "not chosen
// yet" (SetShotParameters then picks one by range). UNSURE-NAME
enum eShotZoom {
	tZoomNone = 0,
	tZoomDefault,
	tZoomInHold,
	tZoomIn,
	tZoomHoldOut,
	tZoomOut,
	tZoomFixedValue,
	tZoomFixedSize,
	tZoomCustomSize
};

// cCinematicOperator::m_state: who drives a viewport's camera (cRaceManager switches Off / Directed, the event
// scripts use External). UNSURE-NAME
enum eViewportState {
	tViewportOff = 0,
	tViewportDirected,
	tViewportExternal
};

// sCineEntry::m_startMode (object / static shots): look from the followed car, or start at the "$startrelative"
// offset; the default becomes first person. UNSURE-NAME
enum eShotStart {
	tShotStartFirstPerson = 8,
	tShotStartRelative,
	tShotStartDefault
};

// Result of UpdateShot / TimeCondition: keep the shot, past its minimum duration (a higher priority shot may
// replace it), or it must be replaced. UNSURE-NAME
enum eShotStatus {
	tShotKeep = 0,
	tShotMayChange,
	tShotMustChange
};

struct sCineEntry;

// Abstract interface the manager uses to ask the game about the cinematic slots (PS2:
// cCinematicGameInterface, destructor in CinematicDirector.cpp). Slots 1 to 5 are pure (_purecall).
// VTABLE: LEGORACERS2 0x5324a0
class cCinematicGameInterface {
public:
	cCinematicGameInterface() {}
	virtual ~cCinematicGameInterface() {}
	virtual void InitGameInterface() = 0; // VTable0x04
	virtual void ShutdownGameInterface() = 0; // VTable0x08
	virtual int GetNumViewports() = 0;
	virtual cCamera* GetViewportCamera(int p_slot) = 0;
	virtual int BuildShotList(int p_slot, int p_count, sCineEntry* p_entries) = 0;
};

// The game's implementation (unit 0x45c230, see cinecontroller.cpp; PS2 cCinematicGameInterfaceLR2).
// Slots 1 and 2 are empty (shared 0x479030).
// VTABLE: LEGORACERS2 0x532488
class cCinematicGameInterfaceLR2 : public cCinematicGameInterface {
public:
	cCinematicGameInterfaceLR2(); // 0x45c330
	virtual ~cCinematicGameInterfaceLR2() {}
	virtual void InitGameInterface(); // VTable0x04: 0x479030 (shared; cinecontroller.cpp)
	virtual void ShutdownGameInterface(); // VTable0x08: 0x479030 (shared)
	virtual int GetNumViewports();
	virtual cCamera* GetViewportCamera(int p_slot);
	virtual int BuildShotList(int p_slot, int p_count, sCineEntry* p_entries);

	int m_unk0x04; // 0x04
};

// Passing the value through a float parameter makes the copy use the FPU (shared with cineslot.cpp). UNSURE-NAME
inline void SetCameraFov(cCamera* p_camera, float p_value)
{
	p_camera->m_fov = p_value;
}

// A candidate cinematic (0x5c bytes); cCinematicOperator::m_ClearShot is the default value (w/g15 cineslot.cpp).
struct sCineEntry {
	sCineEntry(); // 0x45c660

	int m_kind;                  // 0x00 eShotKind
	int m_priority;              // 0x04
	int m_zoomMode;              // 0x08 eShotZoom
	float m_zoomValue;             // 0x0c
	int m_unk0x10;               // 0x10
	cAtomPhysics* m_lookAtTarget; // 0x14
	int m_startMode;             // 0x18 eShotStart
	Vector m_startOffset;             // 0x1c
	Vector m_endOffset;             // 0x28
	cAtomPhysics* m_followTarget; // 0x34
	float m_trackingRate;             // 0x38
	Vector m_offset;             // 0x3c
	cCinematicSpline* m_spline;       // 0x48 camera path
	cCinematicSpline* m_lookAtSpline; // 0x4c look-at path
	cCinematicCamera* m_camera;  // 0x50
	float m_minDuration;         // 0x54
	float m_maxDuration;         // 0x58
};


// One of the four cinematic slots, 0x100 bytes (methods: w/g15 cineslot.cpp).
struct cCinematicOperator {
	static sCineEntry m_ClearShot; // PS2 cCinematicOperator::m_ClearShot (0x56fa28)
	static cCinematicGameInterfaceLR2* m_pGame; // PS2 cCinematicOperator::m_pGame (0x56fb34)
	static const float MIN_ZOOM_FACTOR; // PS2 cCinematicOperator::MIN_ZOOM_FACTOR (0x5324d0)
	static const float MAX_ZOOM_FACTOR; // PS2 cCinematicOperator::MAX_ZOOM_FACTOR (0x5324d4)
	static const float ZOOM_FACTOR_RANGE; // PS2 cCinematicOperator::ZOOM_FACTOR_RANGE (0x5324d8)
	// PS2 statics with no PC body that uses them (never defined here). Names from the PS2 map; types from their
	// sections and sizes (12-byte read-only vectors, a pointer-sized zero object).
	static const Vector WORLD_FORWARD_VECTOR;
	static const Vector WORLD_RIGHT_VECTOR;
	static const Vector WORLD_UP_VECTOR;
	static cCinematicCamera* m_pNULLCam; // UNSURE type: pointee not recorded
	static const float INV_INTERPOLATE_TIME; // PS2 (dead on PC: SetZoom uses a literal; UNSURE type: a float by its use)
	cCinematicOperator();  // 0x45c6b0
	~cCinematicOperator(); // 0x479030

	void InitShotObjectStatic();
	void InitShotObjectObject();
	void InitShotPathObject();
	void InitializeShot();
	int UpdateShot(float p_dt);
	// The manager passes its argument through unchanged (the same dword).
	int TimeCondition(float p_dt);
	void SetZoom(float p_dist);
	float NoZoom(float p_unused);
	float DefaultZoom(float p_unused);
	float ZoomInHold(float p_dist);
	float ZoomIn(float p_dist);
	float HoldZoomOut(float p_dist);
	float ZoomOut(float p_dist);
	float FixedSizeZoom(float p_dist);
	float CustomSizeZoom(float p_dist);
	float FixedValueZoom(float p_unused);
	int UpdateShotFixedStatic(float p_dt);
	int UpdateShotFixedObject(float p_dt);
	int UpdateShotFixedPath(float p_dt);
	int UpdateShotObjectStatic(float p_dt);
	int UpdateShotObjectObject(float p_dt);
	int UpdateShotObjectPath(float p_dt);
	int UpdateShotNULL(float p_dt);
	int UpdateShotPathObject(float p_dt);
	int UpdateShotPathPath(float p_dt);
	float GetBoundingRadius(const cAtomPhysics* p_target);
	void UpdateCamTargetPosition(float p_dt);
	void InitializeCamTargetPosition();
	void GetObjectBoundCameraPosition(Vector& p_out, float p_dt);
	void DoFirstPersonView();
	int ObjectStaticRayCast(Vector& p_pos);
	void InitShotNULL(); // PS2 name; the shared empty function 0x479030

	int m_state;                  // 0x00 eViewportState
	cCamera* m_camera;            // 0x04
	int m_unk0x08;                // 0x08
	float m_baseFov;              // 0x0c restored when the director lets go of the camera
	float m_fov;                  // 0x10 current field of view
	float m_followRadius;              // 0x14
	float m_lookAtRadius;              // 0x18
	sCineEntry m_entry;           // 0x1c
	float m_time;                 // 0x78
	float m_invMinDuration;              // 0x7c
	float m_invMaxDuration;              // 0x80
	float m_halfMinDuration;              // 0x84
	float m_invHalfMinDuration;              // 0x88
	float m_replaySpeed;              // 0x8c
	int m_firstUpdate;            // 0x90
	Vector m_followPos;              // 0x94
	Vector m_smoothPos;              // 0xa0
	Vector m_lookAtPos;              // 0xac
	float m_smoothRate;              // 0xb8
	int m_hasOffset;                // 0xbc
	Vector m_camOffset;              // 0xc0
	Vector m_camEndOffset;              // 0xcc
	float m_camOffsetRate;              // 0xd8
	Vector m_forward;              // 0xdc
	Vector m_targetForward;              // 0xe8
	float m_pathTargetDist;              // 0xf4
	float m_pathDist;              // 0xf8
	float m_pathLength;              // 0xfc
};

// State of the manager (0xc20 bytes).
struct cCinematicDirectorImp {
	void SelectShot(int p_slot);
	void InitOperators();
	void SortShotList();
	void SelectObjectBoundShot(int p_slot);
	// UNSURE-NAME: dead-stripped on PS2 (inlined into SelectShot); paired by signature
	int VerifyProposedShot(int p_slot, sCineEntry* p_entry);
	cCinematicCamera* FindCameraForShot(sCineEntry* p_entry);
	void SetShotParameters(sCineEntry* p_entry);
	int RangeForDistanceSquared(float p_value);

	cCinematicGameInterfaceLR2* m_pGame;       // 0x000
	cCinematicOperator m_slots[4];              // 0x004
	int m_slotCount;                   // 0x404
	cCinematicCamera* m_cameras[0x40]; // 0x408
	int m_cameraCount;                 // 0x508
	char m_unk0x50c[0x610 - 0x50c];    // 0x50c
	sCineEntry m_entries[16];          // 0x610
	sCineEntry* m_sorted[16];          // 0xbd0
	int m_sortedCount;                 // 0xc10
	int m_onlyHigherPriority;          // 0xc14 the current shot may only give way to a higher priority one
	int m_targetRange;                 // 0xc18 RangeForDistanceSquared of the camera to the followed object
	int m_aheadRange;                  // 0xc1c ... and to the look-ahead point
};

// Manager of the race cinematics, 0x5c bytes.
// VTABLE: LEGORACERS2 0x53241c
class cCinematicDirector : public cObject {
public:
	static cCinematicDirector* m_pInstance; // PS2 cCinematicDirector::m_pInstance (0x56f988)
	// FUNCTION: LEGORACERS2 0x403910 FOLDED
	int ReInitialisable() { return 0; } // VTable0x14
	cCinematicDirector();
	~cCinematicDirector();
	virtual void InitialiseObject();
	virtual void ShutDownObject();

	static cCinematicDirector* Instance();
	static void Delete();
	void RegisterCamera(cCinematicCamera* p_camera);
	void SetViewportState(int p_slot, int p_mode);
	void SetViewportReplaySpeed(int p_slot, float p_value);
	void SetViewportShot(int p_slot, sCineEntry& p_entry);
	virtual int UpdateObject(float p_time); // VTable0x18: 0x45bcf0
	int GetViewportState(int p_slot) const;

	cCinematicDirectorImp* m_viewportState; // 0x58
};


#endif // CINEMATICMANAGER_H
