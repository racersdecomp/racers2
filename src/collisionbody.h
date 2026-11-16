#ifndef COLLISIONBODY_H
#define COLLISIONBODY_H

#include "maths.h"
#include "sclist32.h"

#include <math.h>

// Collision models and the bodies placed in the world from them (0x4d7890 - 0x4d87e0). The
// collision interface (cUnk0x535fa0, 0x4f4cc0 - 0x4f5000, decompiled separately) creates a model
// from a terrain source (0x4d7be0) or from a box (0x4d78b0), and a body from a model (0x4d7eb0).

class cUnk0x54;
class cUnk0x4d7eb0;
struct sContact;
struct sSphere;

// Oriented box (0x505300 - ...): centre, axes, half extents.
// SIZE 0x3c
class cUnk0x505300 {
public:
	cUnk0x505300(); // 0x505300

	void FUN_00505370(float* p_dir, float* p_out);        // support point: centre + sign-selected half-axes
	void FUN_005054d0(float* p_dir, float* p_out);        // the opposite corner
	int FUN_00505630(float* p_sphere, int p_flag);        // box vs sphere (x, y, z, radius, radius^2): adds a contact
	int FUN_00505ae0(cUnk0x505300* p_other, sVec3* p_rel, sVec3* p_axes, float* p_depths); // box vs box SAT, 15 axes
	int FUN_00506580(cUnk0x505300* p_other, float* p_rel, float* p_axis, float* p_depth, int* p_index);
	int FUN_005066f0(cUnk0x505300* p_other);              // box vs box: adds a contact
	void FUN_00506a30(float* p_out);                      // minimum corner of the axis-aligned bounds
	void FUN_00506b90(float* p_out);                      // maximum corner
	float FUN_00506cf0(float* p_origin, float* p_dir);    // ray distance to the box faces
	void FUN_00506e60(int p_a, int p_b, int p_c, int p_d); // bounds of a list of bodies (list, count, min, max)

	sVec3 m_centre;  // 0x00
	sVec3 m_axis[3]; // 0x0c
	sVec3 m_half;    // 0x30
};

// Position and orientation (constructor at 0x4f50e0).
// SIZE 0x30
class cUnk0x4f50e0 {
public:
	cUnk0x4f50e0(); // 0x4f50e0

	void FUN_inline_Set(const sVec3& p_pos, const sMatrix33& p_rot)
	{
		m_pos = p_pos;
		m_rot = p_rot;
	}

	// this = inverse(p_other)
	void FUN_inline_Invert(const cUnk0x4f50e0& p_other)
	{
		m_rot.FUN_004a5040(p_other.m_rot);
		m_pos = p_other.m_pos;
		m_pos.FUN_004a4e00(m_rot);
		m_pos *= -1.0f;
	}

	void FUN_inline_Transform(sVec3& p_v) const
	{
		p_v.FUN_004a4e00(m_rot);
		p_v += m_pos;
	}

	// this = parent * local
	void FUN_inline_Combine(const cUnk0x4f50e0& p_parent, const cUnk0x4f50e0& p_local)
	{
		m_pos = p_local.m_pos;
		m_pos.FUN_004a4e00(p_parent.m_rot);
		m_rot.FUN_004a4ea0(p_parent.m_rot, p_local.m_rot);
		m_pos += p_parent.m_pos;
	}

	sVec3 m_pos;     // 0x00
	sMatrix33 m_rot; // 0x0c
};

// Result of a ray test (FUN_004d81b0).
struct sUnk0x4d81b0 {
	sVec3 m_pos;            // 0x00
	sVec3 m_normal;         // 0x0c
	int m_unk0x18[4];       // 0x18
	cUnk0x54* m_unk0x28;    // 0x28
	cUnk0x54* m_unk0x2c;    // 0x2c
};

// A model vertex? (0x14 bytes, position first).
struct sUnk0x14 {
	sVec3 m_pos;      // 0x00
	int m_unk0x0c;    // 0x0c
	int m_unk0x10;    // 0x10
};

// Collision geometry of a model (0x4f9100 - ~0x4fa5e0).
// SIZE 0x18
struct cUnk0x4fa9a0;
struct cUnk0x4faef0;

class cUnk0x4f9100 {
public:
	cUnk0x4f9100();               // 0x4f9100
	cUnk0x4f9100(int p_source);   // 0x4f9110
	~cUnk0x4f9100();              // 0x4f9640

	void FUN_004f9150();
	sVec3* FUN_004f91f0(sVec3* p_out); // minimum corner
	sVec3* FUN_004f9340(sVec3* p_out); // maximum corner
	void FUN_004f9490(int p_a, int p_b, int p_c, int p_d);
	int FUN_004f96a0(cUnk0x4f9100* p_other);                          // contacts with another model
	int FUN_004f97f0(sSphere* p_sphere);                              // contacts with a sphere (in this model's frame)
	int FUN_004f9d50(cUnk0x505300* p_box);                            // contacts with a box
	int FUN_004fa210(sVec3* p_start, sVec3* p_dir, sUnk0x4d81b0* p_out); // ray test
	int FUN_004fa930(int p_base);                                    // unpack (hullnode.cpp)
	int FUN_004fab80(int p_dst, int* p_size, int p_arg);             // pack (hullpack.cpp)
	int FUN_004fa2b0(cUnk0x505300* p_box, sContact* p_out);           // contacts with a box

	cUnk0x4fa9a0* m_unk0x00;    // 0x00
	cUnk0x4faef0* m_unk0x04;    // 0x04
	sUnk0x14* m_unk0x08;        // 0x08
	cUnk0x505300* m_unk0x0c;    // 0x0c
	int m_unk0x10;              // 0x10 last index of m_unk0x08
	int m_unk0x14;              // 0x14
};

class cUnk0x4d7bc0;

// Sub-bodies of a model: placements, model indices and the child models (0x4fa5e0 - 0x4fa8b0,
// hullnodelist.cpp).
// SIZE 0x14
class cUnk0x4fa5e0 {
public:
	cUnk0x4fa5e0();  // 0x4fa5e0
	~cUnk0x4fa5e0(); // 0x4fa600

	int FUN_004fa670(int p_dst, int* p_size, int p_arg);                // pack
	int FUN_004fa790(int p_base);                                       // unpack
	cUnk0x4d7eb0** FUN_004fa7f0(cUnk0x4d7eb0* p_parent, int* p_count); // create the sub-bodies
	cUnk0x4f50e0* FUN_004fa8b0(unsigned int p_index);                   // placement of a sub-body

	cUnk0x4f50e0* m_unk0x00;    // 0x00 placements
	int* m_unk0x04;             // 0x04 model index of each sub-body
	int m_unk0x08;              // 0x08 number of sub-bodies
	cUnk0x4d7bc0** m_unk0x0c;   // 0x0c models
	int m_unk0x10;              // 0x10 number of models
};

// Bounding sphere radius and box corners of a model.
struct sUnk0x1c {
	float m_radius; // 0x00
	sVec3 m_min;    // 0x04
	sVec3 m_max;    // 0x10
};

struct sUnk0x4d7bc0Bounds : public sUnk0x1c {
	sUnk0x4d7bc0Bounds()
	{
		m_radius = 0;
		m_min.m_x = m_max.m_x = m_min.m_y = m_max.m_y = m_min.m_z = m_max.m_z = 0;
	}
};

// Collision model. The type 0x82 is stored first.
// SIZE 0x50
class cUnk0x4d7bc0 {
public:
	cUnk0x4d7bc0(cUnk0x505300* p_box); // 0x4d78b0
	~cUnk0x4d7bc0();                   // 0x4d7bc0
	cUnk0x4d7bc0(int p_source);        // 0x4d7be0

	void FUN_004d7910(cUnk0x505300* p_box); // set the box and recompute the bounds
	void FUN_inline_UpdateBounds()
	{
		sVec3 tmp1;
		sVec3 tmp2;
		const sVec3& max = *m_unk0x04.FUN_004f9340(&tmp1);
		const sVec3& min = *m_unk0x04.FUN_004f91f0(&tmp2);
		sUnk0x1c b;
		b.m_max = max;
		b.m_min = min;

		sVec3 centre = max;
		centre += b.m_min;
		centre *= 0.5f;

		sVec3 half = max;
		half -= b.m_min;
		half *= 0.5f;

		float maxSq = -1e6f;
		float corners[8][3] = {
			{-1.0f, -1.0f, -1.0f},
			{1.0f, -1.0f, -1.0f},
			{-1.0f, 1.0f, -1.0f},
			{1.0f, 1.0f, -1.0f},
			{-1.0f, -1.0f, 1.0f},
			{1.0f, -1.0f, 1.0f},
			{-1.0f, 1.0f, 1.0f},
			{1.0f, 1.0f, 1.0f},
		};
		for (int i = 0; i < 8; i++) {
			sVec3 c = centre;
			c.m_x += half.m_x * corners[i][0];
			c.m_y += half.m_y * corners[i][1];
			c.m_z += half.m_z * corners[i][2];
			float d = c.FUN_00431ef0(c);
			if (d > maxSq) {
				maxSq = d;
			}
		}

		b.m_radius = sqrt(maxSq);
		(sUnk0x1c&) m_bounds = b;
	}
	int FUN_004fa8f0(int p_base);                         // unpack in place (hullnode.cpp)
	int FUN_004fab00(int p_dst, int* p_size, int p_arg);  // pack (hullpack.cpp)
	int FUN_004d8190(sVec3* p_start, sVec3* p_dir, sUnk0x4d81b0* p_out);

	int m_unk0x00;                // 0x00
	cUnk0x4f9100 m_unk0x04;       // 0x04
	sUnk0x4d7bc0Bounds m_bounds;  // 0x1c
	cUnk0x4fa5e0 m_unk0x38;       // 0x38
	int m_unk0x4c;                // 0x4c
};

// sCollisionEntry (0x4fb4f0 - ~0x4fb7a0), a body's link into the collision world: sclist32.h.

struct sUnk0x70 {
	sUnk0x70()
		: m_unk0x00(FUN_inline_Vec3(0.0f, 0.0f, 0.0f)), m_unk0x0c(0), m_unk0x10(0)
	{
	}

	sVec3 m_unk0x00; // 0x00
	int m_unk0x0c;   // 0x0c
	int m_unk0x10;   // 0x10
};

// Collision body: a model placed in the world, with sub-bodies.
// SIZE 0x98
class cUnk0x4d7eb0 {
public:
	cUnk0x4d7eb0(cUnk0x4d7bc0* p_model, cUnk0x54* p_owner); // 0x4d7eb0
	~cUnk0x4d7eb0();                                        // 0x4d7fa0

	void FUN_004d7ff0(const sVec3* p_pos, const sMatrix33* p_rot, int* p_c);
	void FUN_004d8090(const cUnk0x4f50e0* p_parent, const cUnk0x4f50e0* p_local, int* p_c);
	void FUN_004d8110();
	void FUN_004d8150();
	int FUN_004d81b0(const sVec3* p_start, const sVec3* p_dir, sUnk0x4d81b0* p_out);
	void FUN_004d8300(int p_index, const sVec3* p_pos, int p_unused);
	void FUN_004d8330(cUnk0x505300* p_box); // world-space bounding box
	void FUN_004d8460(const sVec3* p_pos, const sVec3* p_axis, float p_scale);

	sCollisionShape* FUN_inline_GetShape() { return (sCollisionShape*) m_owner; }

	void FUN_inline_UpdatePriority()
	{
		m_priority = 0;
		if (m_model) {
			if (m_unk0x88 & 0x80000000) {
				m_priority = 0;
			}
			else {
				if (m_model->m_unk0x04.m_unk0x04) {
					m_priority = 100000000;
				}
				if (m_model->m_unk0x04.m_unk0x00) {
					m_priority += 100000;
				}
				m_priority += m_model->m_unk0x04.m_unk0x10;
				m_priority += m_model->m_unk0x04.m_unk0x14 * 8;
			}
		}
	}

	cUnk0x4d7bc0* m_model;          // 0x00
	cUnk0x4f50e0 m_placement;       // 0x04
	cUnk0x54* m_owner;              // 0x34
	int m_unk0x38;                  // 0x38
	sCollisionEntry m_unk0x3c;      // 0x3c
	sUnk0x70 m_unk0x70;             // 0x70
	cUnk0x4d7eb0* m_parent;         // 0x84
	unsigned int m_unk0x88;         // 0x88 bit 31: priority fixed; low bits: index in the parent
	cUnk0x4d7eb0** m_children;      // 0x8c
	int m_numChildren;              // 0x90
	int m_priority;                 // 0x94
};

// The packed / unpacked model block that the model resource keeps (model.h) and the collision
// interface builds (collision.cpp).
typedef cUnk0x4d7bc0 cUnk0x4fa8f0;

#endif // COLLISIONBODY_H
