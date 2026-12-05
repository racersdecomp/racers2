#ifndef CLOUDS_H
#define CLOUDS_H

#include "flare.h"
#include "model.h"
#include "objectlist.h"
#include "objflags.h"
#include "overlay.h"
#include "random.h"

// Unit 0x46a920 - 0x46b2f0: the sky clouds object, registered with the object factory as
// "cClouds" (string at 0x546fbc).

// The description's flag word: sObjectFlags (objflags.h; constructor 0x404150).

// One vertex of a cloud quad: position, colour and one texture coordinate pair (the pair sits in
// a one-element array, which is why the constructor goes through the vector constructor iterator).
// SIZE 0x18
struct sCloudVertex {
	Vector m_pos;       // 0x00
	unsigned int m_color; // 0x0c
	sVec2 m_uv[1];     // 0x10
};

// The quad handed to the renderer (gpRenderer->m_unk0x7c, slot 0). The constructor is out of
// line (0x46ae60).
// SIZE 0x70
struct sCloudMesh {
	sCloudMesh(); // 0x46ae60

	int m_unk0x00;           // 0x00
	int m_flags;             // 0x04 6 when the description's flag is set, else 2
	short m_unk0x08;         // 0x08
	int m_texture;           // 0x0c
	sCloudVertex m_verts[4]; // 0x10
};

// The camera position object embedded in the camera at gpCurrentCamera + 0x58, as far as this unit
// uses it. Slot 5 returns the camera position.
class cCameraPosView {
public:
	virtual void VTable0x00() = 0;
	virtual void VTable0x04() = 0;
	virtual void VTable0x08() = 0;
	virtual void VTable0x0c() = 0;
	virtual void VTable0x10() = 0;
	virtual Vector* VTable0x14() = 0;
};

// The camera position (the camera pointer goes through a local: the global is reloaded at every
// call and the vtable load follows the `this` adjustment, as in the original).
inline Vector* FUN_inline_CameraPos()
{
	cCamera* camera = gpCurrentCamera;
	return ((cCameraPosView*) ((char*) camera + 0x58))->VTable0x14();
}

// The mesh renderer gpRenderer->m_unk0x7c as this unit calls it (model.h declares the slot for
// model meshes).
class cCloudRenderer {
public:
	virtual void VTable0x00(int p_a, int p_b, sCloudMesh* p_mesh, int p_light) = 0;
};

// gpRenderer as far as the constructor uses it: the detail level (cFlareCircle's
// m_unk0x4d0 reads the neighbouring field).
struct sRendererDetail {
	char m_unk0x00[0x4d4];
	int m_detail; // 0x4d4
};

inline Quaternion FUN_inline_Quat(const Vector& p_v, float p_w)
{
	Quaternion q;
	q.m_z = p_v.m_z;
	q.m_y = p_v.m_y;
	q.m_x = p_v.m_x;
	q.m_w = p_w;
	return q;
}

// One cloud.
// SIZE 0x94
struct sCloud {
	float m_halfWidth;  // 0x00
	float m_halfHeight; // 0x04
	float m_alpha;      // 0x08
	Vector m_pos;        // 0x0c
	Vector m_vel;        // 0x18
	sCloudMesh m_mesh;  // 0x24
};

// The description of a cClouds object. It is longer than sObjectDesc: the object keeps a copy of
// the whole 0x180 bytes. The head is built like sObjectDesc (flags, name, parent name).
// SIZE 0x180
struct sCloudsDesc {
	sCloudsDesc(const sObjectFlags& p_flags, const String24& p_name, const String24& p_parent)
		: m_flags(p_flags.FUN_inline_Bits()), m_name(p_name), m_parentName(p_parent)
	{
	}

	unsigned int m_flags;  // 0x00
	String24 m_name;        // 0x04
	String24 m_parentName;  // 0x1c
	int m_counts[3];       // 0x34 clouds per layer
	float m_unk0x40[3];    // 0x40 per layer
	float m_heights[3];    // 0x4c per layer
	float m_unk0x58;       // 0x58
	float m_unk0x5c;       // 0x5c
	float m_extent;        // 0x60
	float m_unk0x64;       // 0x64
	float m_unk0x68;       // 0x68
	float m_unk0x6c;       // 0x6c
	sFileName m_tex[2];    // 0x70
	int m_unk0x170;        // 0x170
	float m_alphas[3];     // 0x174 per layer
};

// SIZE 0x1e8
// VTABLE: LEGORACERS2 0x5329ac
class cClouds : public cObject {
public:
	// FUNCTION: LEGORACERS2 0x403910 FOLDED
	int VTable0x14() { return 0; }
	cClouds(sObjectDesc* p_desc);
	~cClouds();
	void InitialiseObject();
	int UpdateObject(float p_time); // VTable0x18
	void ShutDownObject();
	void Render();

	sCloudsDesc m_desc; // 0x58
	sCloud* m_clouds;   // 0x1d8
	int m_total;        // 0x1dc
	int m_tex0;         // 0x1e0
	int m_tex1;         // 0x1e4
};

// VTABLE: LEGORACERS2 0x532a08
class cRegisterClouds : public cObjectFactory {
public:
	cRegisterClouds(const char* p_name) : cObjectFactory(p_name) {}

	// FUNCTION: LEGORACERS2 0x46b2c0
	cObject* MakeGameObj(int p_unused, sObjectDesc* p_desc) { return new cClouds(p_desc); }
};

#endif // CLOUDS_H
