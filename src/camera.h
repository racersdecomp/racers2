#ifndef CAMERA_H
#define CAMERA_H

#include "objectlist.h"
#include "mobilebody.h"

// Camera game object ("cCamera", 0x4b9a20 - 0x4bb1a8). World files (RC2W) carry cCamera records
// named "Camera 1" .. "Camera 4"; the factory renames the old names "Camera", "Camera (2)" ..
// "Camera (4)" on load.

// 12-byte vector whose default constructor is empty but not trivial: arrays of it are built with
// the vector constructor iterator (0x401020) and the shared empty constructor 0x409190.
// It is not simply Vector with constructors: in 0x4b9e40 the original runs the iterator over each
// frustum's m_points but not over the m_normals array beside it, so the normals' type had no
// default constructor (measured by hdr17: giving maths.h's Vector the constructors costs 12
// exact functions, notes/workers/hdr17.md).
struct sVec3C : public Vector {
	// FUNCTION: LEGORACERS2 0x409190 FOLDED
	sVec3C() {} // 0x409190 when emitted (folded with every empty constructor)
	sVec3C(float p_x, float p_y, float p_z)
	{
		m_x = p_x;
		m_y = p_y;
		m_z = p_z;
	}
};

// Adds three floats; the arguments pass through stack slots (0x4bac80).
inline void FUN_inline_AddXYZ(Vector& p_v, float p_x, float p_y, float p_z)
{
	p_v.m_x += p_x;
	p_v.m_y += p_y;
	p_v.m_z += p_z;
}

// Probably an inline setter of the real Vector: the values pass through the FPU (fld / fstp).
inline void FUN_inline_Set(Vector& p_v, float p_x, float p_y, float p_z)
{
	p_v.m_x = p_x;
	p_v.m_y = p_y;
	p_v.m_z = p_z;
}

// Stand-ins for the vector operators the original evidently used (temporaries returned by value).
inline sVec3C FUN_inline_Mul(const Vector& p_v, float p_f)
{
	return sVec3C(p_v.m_x * p_f, p_v.m_y * p_f, p_v.m_z * p_f);
}

inline sVec3C FUN_inline_Add(const Vector& p_a, const Vector& p_b)
{
	return sVec3C(p_a.m_x + p_b.m_x, p_a.m_y + p_b.m_y, p_a.m_z + p_b.m_z);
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

struct sPlacementDescC : public sPlacementDesc {
	sPlacementDescC(const Vector& p_pos, const Quaternion& p_rot, float p_a, float p_b, float p_c)
	{
		m_pos = p_pos;
		m_rot = p_rot;
		m_unk0x1c = p_a;
		m_unk0x20 = p_b;
		m_unk0x24 = p_c;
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
	unsigned int m_unk0x60; // 0x60 bits 0-4 cleared by the factory, bit 7 -> cCamera::m_unk0x314
	float m_unk0x64;        // 0x64
};

// sUnk0x535398Desc and the body class cMobilePhysics (vtable 0x535398): mobilebody.h.

// The renderer gpRenderer, as far as this unit uses it (stubs.h has a placeholder cUnk0x549dfc
// without virtual functions; display.h has the class as cDisplay, with other signatures for 0x28
// and 0x38).
class cUnk0x549dfcCameraView {
public:
	virtual void VTable0x00() = 0;
	virtual void VTable0x04() = 0;
	virtual void VTable0x08() = 0;
	virtual void VTable0x0c() = 0;
	virtual void VTable0x10() = 0;
	virtual void VTable0x14() = 0;
	virtual void VTable0x18() = 0;
	virtual void VTable0x1c() = 0;
	virtual void VTable0x20() = 0;
	virtual void VTable0x24() = 0;
	virtual void VTable0x28(float p_fov, float p_fovX, float p_fovY, float p_near, float p_far, int p_flag) = 0; // projection
	virtual void VTable0x2c() = 0;
	virtual void VTable0x30() = 0;
	virtual void VTable0x34() = 0;
	virtual void VTable0x38(Matrix* p_rot, Vector* p_pos) = 0; // view transform
	virtual void VTable0x3c() = 0;
	virtual void VTable0x40() = 0;
	virtual void VTable0x44() = 0;
	virtual void VTable0x48() = 0;
	virtual void VTable0x4c() = 0;
	virtual void VTable0x50() = 0;
	virtual void VTable0x54() = 0;
	virtual void VTable0x58() = 0;
	virtual void VTable0x5c() = 0;
	virtual void VTable0x60() = 0;
	virtual void VTable0x64() = 0;
	virtual void VTable0x68() = 0;
	virtual void VTable0x6c() = 0;
	virtual void VTable0x70() = 0;
	virtual void VTable0x74() = 0;
	virtual void VTable0x78() = 0;
	virtual void VTable0x7c() = 0;
	virtual void VTable0x80() = 0;
	virtual void VTable0x84() = 0;
	virtual void VTable0x88() = 0;
	virtual void VTable0x8c() = 0;
	virtual void VTable0x90() = 0;
	virtual void VTable0x94() = 0;
	virtual void VTable0x98() = 0;
	virtual void VTable0x9c() = 0;
	virtual void VTable0xa0() = 0;
	virtual void VTable0xa4() = 0;
	virtual void VTable0xa8() = 0;
	virtual void VTable0xac() = 0;
	virtual int VTable0xb0(sViewport p_viewport) = 0;              // create a viewport, returns its handle
	virtual void VTable0xb4(int p_handle, sViewport p_viewport) = 0; // move a viewport
	virtual void VTable0xb8(int p_handle) = 0;                    // select a viewport
	virtual void VTable0xbc(int p_handle) = 0;                    // release a viewport
};

inline cUnk0x549dfcCameraView* FUN_inline_CameraDisplay()
{
	return (cUnk0x549dfcCameraView*) gpRenderer;
}

// Six planes (normal, point) plus a pointer and a count. The camera keeps one in camera space
// (0x1d8) and one in world space (0x270).
// SIZE 0x98
struct sCameraFrustum {
	sCameraFrustum() : m_normalsEnd(m_points), m_count(6) {}

	int IsSphereClipped(const Vector* p_pos, float p_radius); // model.cpp
	int IsSphereInside(const Vector* p_pos, float p_radius); // objectrender.cpp

	// Inline copy of IsSphereInside = the real 0x4aa730 body (nx local: x, y, then z evaluation order; used by cWaterFall::Render).
	int FUN_inline_IsVisibleXYZ(const Vector* p_pos, float p_radius)
	{
		p_radius = -p_radius;
		for (Vector* normal = m_normals; normal < m_normalsEnd; normal++) {
			Vector* point = normal + 6;
			float nx = normal->m_x;
			if ((p_pos->m_z - point->m_z) * normal->m_z +
					((p_pos->m_y - point->m_y) * normal->m_y + (p_pos->m_x - point->m_x) * nx) <=
				p_radius) {
				return 0;
			}
		}

		return 1;
	}

	// Inline copy of IsSphereInside (used by cModel::RenderShadowVolume).
	int FUN_inline_IsVisible(const Vector* p_pos, float p_radius)
	{
		p_radius = -p_radius;
		for (Vector* normal = m_normals; normal < m_normalsEnd; normal++) {
			Vector* point = normal + 6;
			if ((p_pos->m_z - point->m_z) * normal->m_z +
					((p_pos->m_x - point->m_x) * normal->m_x + (p_pos->m_y - point->m_y) * normal->m_y) <=
				p_radius) {
				return 0;
			}
		}

		return 1;
	}

	// Bit of the first plane p_pos is behind, 0 if it is inside.
	int FUN_inline_Outcode(const Vector* p_pos)
	{
		for (int i = 0; i < m_count; i++) {
			const Vector* normal = &m_normals[i];
			const Vector* point = &m_points[i];
			float d = (p_pos->m_z - point->m_z) * normal->m_z +
					  ((p_pos->m_x - point->m_x) * normal->m_x + (p_pos->m_y - point->m_y) * normal->m_y);
			if (*(unsigned int*) &d & 0x80000000) {
				return 1 << i;
			}
		}

		return 0;
	}


	Vector m_normals[6]; // 0x00
	sVec3C m_points[6]; // 0x48
	Vector* m_normalsEnd; // 0x90 end of m_normals
	int m_count;        // 0x94
};

// SIZE 0x350
// VTABLE: LEGORACERS2 0x536050 cObject
// VTABLE: LEGORACERS2 0x536000 cMobilePhysics
class cCamera : public cObject, public cMobilePhysics {
public:
	cCamera(sCameraDesc* p_desc);
	~cCamera();

	void StoreSubFrameState(const Vector& p_pos, const Quaternion& p_rot); // vtable+0x04: set position and rotation
	void InitialiseObject();                     // vtable+0x10
	void ShutDownObject();                     // vtable+0x1c
	int VTable0x20();                        // vtable+0x20 (also slot 0x2c of the body)
	// In-class (PS2 cCamera::GetCameraMode multidef): the original folds it with the inline register
	// VTable0x08s at 0x4ba110, apart from the out-of-line UserFunc_GetFileSysMode 0x49ada0.
	// FUNCTION: LEGORACERS2 0x4ba110 FOLDED
	int VTable0x40() { return 3; }           // vtable+0x40

	virtual int VTable0x50();                                // 0x50: sizeof(cCamera)
	virtual int VTable0x54();                                // 0x54: mode, from m_unk0x180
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
	int FUN_004bab60(cMobilePhysics* p_target);
	int CameraBackAbove(cMobilePhysics* p_target);
	int FlyCamera();
	int PointAtObjectFromHost(cMobilePhysics* p_other, cMobilePhysics* p_target);
	int PointAtThereFromHere(const Vector& p_a, const Vector& p_b, const Vector& p_c);

	cObject* m_unk0x180;        // 0x180 controller / target
	cObject* m_unk0x184;        // 0x184
	Vector m_pos;                // 0x188
	Quaternion m_rot;                // 0x194
	float m_fov;                // 0x1a4 degrees
	float m_near;               // 0x1a8
	float m_far;                // 0x1ac
	sViewport m_viewport;       // 0x1b0
	int m_unk0x1c0;             // 0x1c0 frustum needs updating
	int m_unk0x1c4;             // 0x1c4 viewport handle
	int m_unk0x1c8;             // 0x1c8
	int m_unk0x1cc;             // 0x1cc
	float m_unk0x1d0;           // 0x1d0 horizontal field of view, radians
	float m_unk0x1d4;           // 0x1d4 vertical field of view, radians
	// Arrays of one: the original builds each frustum with the vector constructor iterator for its
	// points (a plain member is expanded to nothing).
	sCameraFrustum m_unk0x1d8[1]; // 0x1d8 camera space
	sCameraFrustum m_unk0x270[1]; // 0x270 world space
	Vector m_unk0x308;           // 0x308 view direction
	int m_unk0x314;             // 0x314
	int m_unk0x318;             // 0x318
	float m_unk0x31c;           // 0x31c
	float m_unk0x320;           // 0x320 free-fly speed
	Vector m_unk0x324;           // 0x324 free-fly angles
	Vector m_unk0x330;           // 0x330 position offset
	Vector m_unk0x33c;           // 0x33c offset for mode 4
	int m_unk0x348;             // 0x348
	int m_unk0x34c;             // 0x34c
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

		if (!GetApp()->VTable0x14()) {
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

// The occlusion map g_unk0x67bafc (cOcclusionDeterminer): occlusion.h.
#include "occlusion.h"
extern float g_unk0x5790d4; // frame time



#endif // CAMERA_H
