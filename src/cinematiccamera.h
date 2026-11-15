#ifndef CINEMATICCAMERA_H
#define CINEMATICCAMERA_H

#include "objectlist.h"

// FUN_inline_Vec3: maths.h.

// Spline object created by cCinematicCamera::FUN_0045b580 (0x30 bytes; its methods are in the unit
// at 0x45dc40, not decompiled). The name is unknown.
class cUnk0x45dc40 {
public:
	cUnk0x45dc40() : m_unk0x10(0) {}
	~cUnk0x45dc40() {}

	void FUN_0045dc40(cObject* p_spline);

	char m_unk0x00[0x10];
	int m_unk0x10; // 0x10
	char m_unk0x14[0x30 - 0x14];
};

// The object a camera tracks: only the pointer at +0x58 is used, to two positions.
struct sUnk0x45b5d0State {
	sVec3 m_unk0x00;     // 0x00
	char m_unk0x0c[0x14]; // 0x0c
	sVec3 m_unk0x20;     // 0x20
};

class cUnk0x45b5d0Obj : public cObject {
public:
	sUnk0x45b5d0State* m_unk0x58; // 0x58
};

// Camera used by the race cinematics ("cCinematicCamera"), 0xa4 bytes.
// VTABLE: LEGORACERS2 0x532310
class cCinematicCamera : public cObject {
public:
	cCinematicCamera(sObjectDesc* p_desc);
	virtual void FUN_004a2f10();
	virtual void FUN_004a2fe0();
	virtual int VTable0x50(const sVec3* p_pos); // in range and in front of the camera
	virtual int VTable0x54();                   // has a track target

	void FUN_0045b580(cObject* p_spline);
	cUnk0x45dc40* FUN_0045b5c0();
	void FUN_0045b5d0(cUnk0x45b5d0Obj* p_target);
	float FUN_0045b660(const sVec3* p_pos);

	sVec3 m_unk0x58;           // 0x58
	sVec3 m_unk0x64;           // 0x64 horizontal direction
	sVec3 m_unk0x70;           // 0x70
	cUnk0x45dc40* m_unk0x7c;   // 0x7c
	cUnk0x45b5d0Obj* m_unk0x80; // 0x80
	sVec3 m_unk0x84;           // 0x84
	sVec3 m_unk0x90;           // 0x90
	float m_unk0x9c;           // 0x9c
	int m_unk0xa0;             // 0xa0
};

// Marker object for a camera or target position ("cCinematicTarget"), 0x64 bytes.
// VTABLE: LEGORACERS2 0x532368
class cCinematicTarget : public cObject {
public:
	cCinematicTarget(sObjectDesc* p_desc);

	sVec3 m_unk0x58; // 0x58
};

// Statically constructed camera without a placement (g_unk0x56f888).
// VTABLE: LEGORACERS2 0x5323b8
class cCinematicNullCamera : public cCinematicCamera {
public:
	cCinematicNullCamera();
};

#endif // CINEMATICCAMERA_H
