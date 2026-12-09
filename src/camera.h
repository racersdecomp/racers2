#ifndef CAMERA_H
#define CAMERA_H

#include "objectlist.h"
#include "mobilebody.h"
#include "objectfactory.h"
#include "cullingplanes.h"

// Camera game object ("cCamera", 0x4b9a20 - 0x4bb1a8). World files (RC2W) carry cCamera records
// named "Camera 1" .. "Camera 4"; the factory renames the old names "Camera", "Camera (2)" ..
// "Camera (4)" on load.


// Probably an inline setter of the real Vector: the values pass through the FPU (fld / fstp).
inline void FUN_inline_Set(Vector& p_v, float p_x, float p_y, float p_z)
{
	p_v.m_x = p_x;
	p_v.m_y = p_y;
	p_v.m_z = p_z;
}

// Stand-ins for the vector operators the original evidently used (temporaries returned by value).
inline Vector FUN_inline_Mul(const Vector& p_v, float p_f)
{
	return Vector(p_v.m_x * p_f, p_v.m_y * p_f, p_v.m_z * p_f);
}

inline Vector FUN_inline_Add(const Vector& p_a, const Vector& p_b)
{
	return Vector(p_a.m_x + p_b.m_x, p_a.m_y + p_b.m_y, p_a.m_z + p_b.m_z);
}

inline Vector& FUN_inline_AddTo(Vector& p_a, const Vector& p_b)
{
	p_a.m_x += p_b.m_x;
	p_a.m_y += p_b.m_y;
	p_a.m_z += p_b.m_z;
	return p_a;
}

struct sQuatC : public Quaternion {
	sQuatC(float p_x, float p_y, float p_z, float p_w)
	{
		m_x = p_x;
		m_y = p_y;
		m_z = p_z;
		m_w = p_w;
	}
};


// Viewport rectangle (x, y, width, height); the camera initialises it to -1.
// SIZE 0x10
struct sViewport {
	sViewport() : m_x(-1), m_y(-1), m_width(-1), m_height(-1) {}
	sViewport(int p_x, int p_y, int p_width, int p_height)
		: m_x(p_x), m_y(p_y), m_width(p_width), m_height(p_height)
	{
	}

	int m_x;      // 0x00
	int m_y;      // 0x04
	int m_width;  // 0x08 0: whole screen
	int m_height; // 0x0c
};

// Description of a camera as read from a world file (the factory casts sObjectDesc to it).
// SIZE 0x68
struct sCameraDesc {
	unsigned int m_flags;   // 0x00
	String24 m_name;         // 0x04
	String24 m_parentName;   // 0x1c
	sViewport m_viewport;   // 0x34
	Quaternion m_rot;            // 0x44
	Vector m_pos;            // 0x54
	unsigned int m_unk0x60; // 0x60 bits 0-4 cleared by the factory, bit 7 -> cCamera::m_perspective
	float m_unk0x64;        // 0x64
};

// sInitMobilePhysics and the body class cMobilePhysics (vtable 0x535398): mobilebody.h.

// The camera frustum planes (camera space 0x1d8, world space 0x270): cullingplanes.h cCullingPlanes.

// SIZE 0x350
// VTABLE: LEGORACERS2 0x536050 cObject
// VTABLE: LEGORACERS2 0x536000 cMobilePhysics
class cCamera : public cObject, public cMobilePhysics {
public:
	cCamera(sCameraDesc* p_desc);
	~cCamera();

	// Sphere test against the world-space culling planes.
	int FUN_inline_SphereVisible(const Vector* p_pos, float p_radius)
	{
		return m_transCullingPlanes.IsSphereInside(p_pos, p_radius);
	}

	void StoreSubFrameState(const Vector& p_pos, const Quaternion& p_rot); // vtable+0x04: set position and rotation
	void InitialiseObject();                     // vtable+0x10
	void ShutDownObject();                     // vtable+0x1c
	int VTable0x20();                        // vtable+0x20 (also slot 0x2c of the body)
	// In-class (PS2 cCamera::GetCameraMode multidef): the original folds it with the inline register
	// VTable0x08s at 0x4ba110, apart from the out-of-line UserFunc_GetFileSysMode 0x49ada0.
	// FUNCTION: LEGORACERS2 0x4ba110 FOLDED
	int VTable0x40() { return 3; }           // vtable+0x40

	virtual int VTable0x50();                                // 0x50: sizeof(cCamera)
	virtual int VTable0x54();                                // 0x54: mode, from m_pTarget
	virtual float VTable0x58();                              // 0x58
	// FUNCTION: LEGORACERS2 0x403910 FOLDED
	virtual Quaternion* VTable0x5c() { return 0; }                // 0x5c: 0x403910
	virtual float VTable0x60() { return 0.0f; }              // 0x60: folded with 0x4ba130
	virtual void VTable0x64(float* p_back, float* p_up);     // 0x64: offsets for mode 2
	virtual void VTable0x68(float* p_back, float* p_up);     // 0x68: offsets for mode 1

	void Use();
	float GetZOrder(const Vector* p_point);
	void SetCameraActive();
	void SetDimensions(sViewport p_viewport);
	void FUN_004ba9f0();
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
	sViewport m_windowCoords;       // 0x1b0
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
	cObject* MakeGameObj(int p_unused, sObjectDesc* p_desc)
	{
		// Set when the first camera has been created outside the editor (PS2: a local static, CamInited).
		// static local at 0x679ef4 (not a reccmp GLOBAL: D8; paired by tools/staticpairs.py)
		// ?CamInited@?1??MakeGameObj@cRegisterCamera@@UAEPAVcObject@@HPAUsObjectDesc@@@Z@4HA
		static int CamInited = 0;
		sCameraDesc* desc = (sCameraDesc*) p_desc;

		if (!cApplication::GetApp()->VTable0x14()) {
			if (CamInited) {
				return 0;
			}

			CamInited = 1;
			desc->m_viewport = sViewport(0, 0, 0, 0);
			desc->m_unk0x60 &= ~0x1f;
		}

		return new cCamera(desc);
	}
	// FUNCTION: LEGORACERS2 0x4b9ae0
	int ConvertInitDataToNewFormat(void* p_descV, int* p_bV, int p_c, unsigned int p_dV)
	{
		int p_desc = (int) p_descV;
		int p_b = (int) p_bV;
		int p_d = (int) p_dV;
		if (p_c) {
			return 0;
		}

		String24* name = &((sObjectDesc*) p_desc)->m_name;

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

// Free-fly input (FlyCamera); same layout as sControllerState (controller.h), whose inline
// constructor does not match the code here. SetAxis sets an axis from a float.
// SIZE 0x04
struct sUnk0x448750 {
	void SetAxis(int p_index, float p_value);

	unsigned char m_unk0x00;  // 0x00
	union {
		unsigned char m_buttons; // 0x01
		struct {
			unsigned char m_forward : 1; // bit 0
			unsigned char m_back : 1;    // bit 1
		};
	};
	signed char m_dx;         // 0x02
	signed char m_dy;         // 0x03
};

class cCamera;

// The occlusion map cOcclusionDeterminer::pOcclusionDeter (cOcclusionDeterminer): occlusion.h.
#include "occlusion.h"



#endif // CAMERA_H
