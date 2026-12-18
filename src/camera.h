#ifndef CAMERA_H
#define CAMERA_H

#include "app.h"
#include "objectlist.h"
#include "mobilebody.h"
#include "objectfactory.h"
#include "cullingplanes.h"
#include "viewport.h"

#include <string.h>

// What GetCameraMode returns: how a camera follows its target (cCamera::UpdatePhysics). UNSURE-NAME (from the
// methods it dispatches to).
enum eCameraMode {
	tCameraModeObjectCentre = 0,
	tCameraModeOnPole = 1,
	tCameraModeBackAbove = 2,
	tCameraModeFly = 3,
	tCameraModeFromHost = 4
};

// Camera game object ("cCamera", 0x4b9a20 - 0x4bb1a8). World files (RC2W) carry cCamera records
// named "Camera 1" .. "Camera 4"; the factory renames the old names "Camera", "Camera (2)" ..
// "Camera (4)" on load.


struct sQuatC : public Quaternion {
	sQuatC(float p_x, float p_y, float p_z, float p_w)
	{
		V.m_x = p_x;
		V.m_y = p_y;
		V.m_z = p_z;
		R = p_w;
	}
};


// cRect: viewport.h.

// Bits of sInitCamera +0x60.
struct sCameraBits {
	unsigned int m_camera : 3;
	unsigned int m_b3 : 1;
	unsigned int m_b4 : 1;
	unsigned int m_b56 : 2;
	unsigned int m_b7 : 1;
};

// PS2 sInitCamera (cCamera::cCamera(sInitCamera*) HIGH; its ctor signature is PS2 sInitCamera::sInitCamera(const sInitCObject&,
// cRect, Quaternion, Vector, unsigned int, int, int, unsigned char, int, float)). Was sCameraDesc (op167). Also the world-file layout.
// SIZE 0x68
struct sInitCamera : public sInitCObject { // 0x00 head (flags, names) = PS2 sInitCObject
	sInitCamera(const sInitCObject& p_head, cRect p_view, Quaternion p_rot, Vector p_pos, unsigned int p_camera,
		int p_b3, int p_b4, unsigned char p_b56, int p_b7, float p_f)
		: sInitCObject(p_head), m_viewport(p_view)
	{
		m_rot = p_rot;
		m_pos = p_pos;
		m_bits.m_camera = p_camera;
		m_bits.m_b3 = p_b3;
		m_bits.m_b4 = p_b4;
		m_bits.m_b56 = p_b56;
		m_bits.m_b7 = p_b7;
		m_unk0x64 = p_f;
	}

	cRect m_viewport;       // 0x34
	Quaternion m_rot;       // 0x44
	Vector m_pos;           // 0x54
	sCameraBits m_bits;     // 0x60 bits 0-4 cleared by the factory, bit 7 -> cCamera::m_perspective
	float m_unk0x64;        // 0x64
};

// sInitMobilePhysics and the body class cMobilePhysics (vtable 0x535398): mobilebody.h.

// The camera frustum planes (camera space 0x1d8, world space 0x270): cullingplanes.h cCullingPlanes.

// SIZE 0x350
// VTABLE: LEGORACERS2 0x536050 cObject
// VTABLE: LEGORACERS2 0x536000 cMobilePhysics
class cCamera : public cObject, public cMobilePhysics {
public:
	cCamera(sInitCamera* p_desc);
	~cCamera();

	// Sphere test against the world-space culling planes.
	int FUN_inline_SphereVisible(const Vector* p_pos, float p_radius)
	{
		return m_transCullingPlanes.IsSphereInside(p_pos, p_radius);
	}

	void StoreSubFrameState(const Vector& p_pos, const Quaternion& p_rot); // vtable+0x04: set position and rotation
	void InitialiseObject();                     // vtable+0x10
	void ShutDownObject();                     // vtable+0x1c
	int UpdatePhysics();                        // vtable+0x20 (also slot 0x2c of the body)
	// In-class (PS2 cCamera::GetCameraMode multidef): the original folds it with the inline register
	// VTable0x08s at 0x4ba110, apart from the out-of-line UserFunc_GetFileSysMode 0x49ada0.
	// FUNCTION: LEGORACERS2 0x4ba110 FOLDED
	int GetCameraMode() { return tCameraModeFly; } // VTable0x40: vtable+0x40

	virtual int GetObjectSize();                                // 0x50: sizeof(cCamera)
	virtual int GetTargetCameraMode();                                // 0x54: mode, from m_pTarget
	virtual float GetTargetInterpolant() const;                              // 0x58
	// FUNCTION: LEGORACERS2 0x403910 FOLDED
	virtual Quaternion* GetRequiredQuat() { return 0; }                // 0x5c: 0x403910
	virtual float GetRequiredQuatInterpolant() { return 0.0f; }              // 0x60: folded with 0x4ba130
	virtual void GetBackAndAboveParams(float* p_back, float* p_up);     // 0x64: offsets for mode 2
	virtual void GetPoleParams(float* p_back, float* p_up);     // 0x68: offsets for mode 1

	void Use();
	float GetZOrder(const Vector* p_point);
	void SetCameraActive();
	void SetDimensions(cRect p_viewport);
	void StoreCamVel();
	int LookFromObjectCentre(cMobilePhysics* p_target);
	int CameraOnPole(cMobilePhysics* p_target);
	int CameraBackAbove(cMobilePhysics* p_target);
	int FlyCamera();
	int PointAtObjectFromHost(cMobilePhysics* p_other, cMobilePhysics* p_target);
	int PointAtThereFromHere(const Vector& p_a, const Vector& p_b, const Vector& p_c);

	cObject* m_pTarget;        // 0x180 controller / target
	cObject* m_pHost;        // 0x184
	Vector m_pos;                // 0x188
	Quaternion m_rot;                // 0x194
	float m_fov;                // 0x1a4 degrees
	float m_near;               // 0x1a8
	float m_far;                // 0x1ac
	cRect m_windowCoords;       // 0x1b0
	int m_cameraIsActive;             // 0x1c0 frustum needs updating
	int m_viewport;             // 0x1c4 viewport handle
	int m_viewOverlaysType;             // 0x1c8
	int m_bViewObjects;             // 0x1cc
	float m_horizFOV;           // 0x1d0 horizontal field of view, radians
	float m_vertFOV;           // 0x1d4 vertical field of view, radians
	// Arrays of one: the original builds each frustum with the vector constructor iterator for its
	// points (a plain member is expanded to nothing).
	cCullingPlanes m_cullingPlanes; // 0x1d8 camera space
	cCullingPlanes m_transCullingPlanes; // 0x270 world space
	Vector m_zDirection;           // 0x308 view direction
	int m_perspective;             // 0x314
	int m_variableAspect;             // 0x318
	float m_orthogonalZoom;           // 0x31c
	float m_motionSpeed;           // 0x320 free-fly speed
	Vector m_rotAngles;           // 0x324 free-fly angles
	Vector m_shakeDelta;           // 0x330 position offset
	Vector m_hostOffset;           // 0x33c offset for mode 4
	int m_justTeleported;             // 0x348
	int m_hasListenerAttached;             // 0x34c
};

// SIZE 0x1c
// VTABLE: LEGORACERS2 0x535ff0
class cRegisterCamera : public cObjectFactory {
public:
	cRegisterCamera() : cObjectFactory("cCamera") {}

	// FUNCTION: LEGORACERS2 0x4b9a70
	cObject* MakeGameObj(int p_unused, void* p_desc)
	{
		// Set when the first camera has been created outside the editor (PS2: a local static, CamInited).
		// static local at 0x679ef4 (not a reccmp GLOBAL: D8; paired by tools/staticpairs.py)
		// ?CamInited@?1??MakeGameObj@cRegisterCamera@@UAEPAVcObject@@HPAUsObjectDesc@@@Z@4HA
		static int CamInited = 0;
		sInitCamera* desc = (sInitCamera*) p_desc;

		if (!cApplication::GetApp()->IsEditor()) {
			if (CamInited) {
				return 0;
			}

			CamInited = 1;
			desc->m_viewport = cRect(0, 0, 0, 0);
			desc->m_bits.m_camera = 0;
			desc->m_bits.m_b3 = 0;
			desc->m_bits.m_b4 = 0;
		}

		return new cCamera(desc);
	}
	// FUNCTION: LEGORACERS2 0x4b9ae0
	int ConvertInitDataToNewFormat(void* p_descV, unsigned int& p_bV, int p_c, unsigned int p_dV)
	{
		int p_desc = (int) p_descV;
		int p_b = (int) &p_bV;
		int p_d = (int) p_dV;
		if (p_c) {
			return 0;
		}

		String24* name = &((sInitCamera*) p_desc)->m_name;

		if (!strcmp(name->m_name, "Camera")) {
			*name = String24("Camera 1");
			return 1;
		}

		if (!strcmp(name->m_name, "Camera (2)")) {
			*name = String24("Camera 2");
			return 1;
		}

		if (!strcmp(name->m_name, "Camera (3)")) {
			*name = String24("Camera 3");
			return 1;
		}

		if (!strcmp(name->m_name, "Camera (4)")) {
			*name = String24("Camera 4");
			return 1;
		}

		if (!strcmp(name->m_name, "Camera 1") || !strcmp(name->m_name, "Camera 2") ||
			!strcmp(name->m_name, "Camera 3")) {
			return 1;
		}

		return strcmp(name->m_name, "Camera 4") == 0;
	}
};

extern cCamera* gpCurrentCamera;

class cCamera;

#endif // CAMERA_H
