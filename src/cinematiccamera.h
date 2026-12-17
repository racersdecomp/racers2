#ifndef CINEMATICCAMERA_H
#define CINEMATICCAMERA_H

#include "objectlist.h"

// MakeVector: maths.h.

// Spline follower created by cCinematicCamera::SetSpline (0x30 bytes; its methods are the unit
// at 0x45daf0, w/g15 cinespline.cpp). The name is unknown.
class cSpline; // the spline (spline.h)
typedef cSpline cUnk0x4d1d90;
class cAtomPhysics;
class cCinematicSpline {
public:
	cCinematicSpline() : m_unk0x10(0) {}
	~cCinematicSpline() {}

	Vector* GetPoint(float p_t);
	void GetPointAtDistance(Vector& p_out, float p_dist, int& p_cp); // PS2 CinematicSpline.cpp; no PC body found
	void SetLastCPPosition();
	void SetSpline(cObject* p_spline);
	float GetLength();
	void GetDirection(Vector* p_out, float p_t, int* p_cp);

	cUnk0x4d1d90* m_spline; // 0x00
	Vector m_unk0x04;         // 0x04
	int m_unk0x10;           // 0x10
	char m_unk0x14[0x20 - 0x14];
	cAtomPhysics* m_unk0x20;  // 0x20
	char m_unk0x24[0x30 - 0x24];
	void AttachLastCP(cAtomPhysics* p_physics, Vector& p_offset); // PS2, unreferenced (no PC code) (hdr28)
};

// The object a camera tracks: only the pointer at +0x58 is used, to two positions.
struct sUnk0x45b5d0State {
	Vector m_unk0x00;     // 0x00
	char m_unk0x0c[0x14]; // 0x0c
	Vector m_unk0x20;     // 0x20
};

class cUnk0x45b5d0Obj : public cObject {
public:
	sUnk0x45b5d0State* m_unk0x58; // 0x58
};

// Camera used by the race cinematics ("cCinematicCamera"), 0xa4 bytes.
// VTABLE: LEGORACERS2 0x532310
class cCinematicCamera : public cObject {
public:
	static const float MAX_DISTANCE_TO_CAMERA; // PS2 cCinematicCamera::MAX_DISTANCE_TO_CAMERA (0x5322e8)
	static const float MIN_DISTANCE_TO_CAMERA; // PS2 cCinematicCamera::MIN_DISTANCE_TO_CAMERA (0x5322ec)
	// FUNCTION: LEGORACERS2 0x403910 FOLDED
	int ReInitialisable() { return 0; } // VTable0x14
	cCinematicCamera(struct sInitCinematicCamera* p_desc);
	virtual void InitialiseObject();
	virtual void ShutDownObject();
	virtual int CanFilmPosition(const Vector& p_pos); // in range and in front of the camera
	// FUNCTION: LEGORACERS2 0x45b3c0
	virtual int HasTrackSpline() { return m_trackSpline != 0; }

	void SetSpline(cObject* p_spline);
	cCinematicSpline* FUN_0045b5c0();
	void SetTrackSpline(const cUnk0x45b5d0Obj* p_target);
	float GetTrackPosition(const Vector* p_pos);

	Vector m_unk0x58;           // 0x58
	Vector m_unk0x64;           // 0x64 horizontal direction
	Vector m_unk0x70;           // 0x70
	cCinematicSpline* m_spline;   // 0x7c
	cUnk0x45b5d0Obj* m_trackSpline; // 0x80
	Vector m_unk0x84;           // 0x84
	Vector m_unk0x90;           // 0x90
	float m_unk0x9c;           // 0x9c
	int m_unk0xa0;             // 0xa0
public: // PS2-DECL block: PS2 method names; return types unknown (void placeholder), all UNSURE-SIG
	void GetSpline(); // PS2-DECL: cCinematicCamera::GetSpline()
};

// Marker object for a camera or target position ("cCinematicTarget"), 0x64 bytes.
// VTABLE: LEGORACERS2 0x532368
class cCinematicTarget : public cObject {
public:
	cCinematicTarget(sObjectDesc* p_desc);

	Vector m_trackPosition; // 0x58
};

// Statically constructed camera without a placement (gNULLCamera).
// VTABLE: LEGORACERS2 0x5323b8
class cCinematicNullCamera : public cCinematicCamera {
public:
	cCinematicNullCamera();
	// FUNCTION: LEGORACERS2 0x49a640 FOLDED
	virtual int CanFilmPosition(const Vector& p_pos) { return 1; } // 0x49a640
	virtual int HasTrackSpline() { return 0; }                    // 0x403910
};

extern void* gpNULLCamera;

class cObjectFactory;
extern cObjectFactory* g_unk0x5435bc;
extern cObjectFactory* g_unk0x5435c0;

#endif // CINEMATICCAMERA_H
