#ifndef MODELINSTANCE_H
#define MODELINSTANCE_H

#include "maths.h"
#include "model.h"
#include "name.h"

class cObject;

// Vector helper that is not in maths.h yet. 0x43f200 is outside this unit.
struct sVec3Ext : public Vector {
	void FUN_0043f1c0(const Vector& p_other); // componentwise minimum
	void FUN_0043f200(const Vector& p_other); // componentwise maximum
};

// The original's constructor of a placed model (0x4aa410 expanded, 0x4c8e90 out of line) stores the vtable
// pointer AFTER every member is set, so all its data lives in non-virtual base classes, constructed in
// declaration order: the placement (0x04 - 0xa7), the draw state (0xa8 - 0xd3) and the 16-byte tail
// (0xd4, out-of-line copy 0x43b880, called where the nested inline share runs out: 0x43b550).
// 0x43b550's cut (sUnk0x08 and tail ctors called, placement and draw state expanded) is exactly what this
// split gives with ~2 inline sites after the new (notes/workers/mi1.md); the a8 / sUnk0x08 boundary is
// fixed by 0x4aa410's store order.

// SIZE 0xa4 (0x04 - 0xa7 in cRenderObject)
class cUnk0x48Place {
public:
	cUnk0x48Place(cObject* p_owner, const sFileName& p_name, const Vector& p_pos, const Quaternion& p_rot)
		: m_owner(p_owner), m_unk0x08(0), m_name(p_name), m_rot(p_rot), m_pos(p_pos)
	{
	}
	// At the origin with no rotation, the model file name given as a string (cGoldenBrick, 0x43b550).
	cUnk0x48Place(cObject* p_owner, const char* p_name)
		: m_owner(p_owner), m_unk0x08(0), m_name(p_name)
	{
		Vector axis;
		axis.m_x = 0.0f;
		axis.m_y = 0.0f;
		axis.m_z = 0.0f;
		m_rot.m_w = 1.0f;
		m_rot.m_x = axis.m_x;
		m_rot.m_y = axis.m_y;
		m_rot.m_z = axis.m_z;
		m_pos.m_x = 0.0f;
		m_pos.m_y = 0.0f;
		m_pos.m_z = 0.0f;
	}

	cObject* m_owner;  // 0x04
	cModel* m_unk0x08; // 0x08 model
	sFileName m_name;  // 0x0c
	Quaternion m_rot;       // 0x8c
	Vector m_pos;       // 0x9c
};

// SIZE 0x2c (0xa8 - 0xd3 in cRenderObject)
class cUnk0x48Draw {
public:
	cUnk0x48Draw(int p_flag) : m_unk0xa8(-1)
	{
		m_bits.m_bit0 = p_flag;
		m_bits.m_bit1 = 0;
		m_bits.m_bit2 = 0;
		m_bits.m_bit3 = 1;
		m_bits.m_bit4 = 0;
		m_bits.m_bit5 = 0;
		m_fade = 0.0f;
		m_unk0xc4 = 1.0f / (g_unk0x549c78 - g_unk0x549c74);
		m_near = g_unk0x549c74;
		m_far = g_unk0x549c78;
		m_bounds = 0;
	}

	// GLOBAL: LEGORACERS2 0x549c74
	static float g_unk0x549c74; // fade start distance

	// GLOBAL: LEGORACERS2 0x549c78
	static float g_unk0x549c78; // fade end distance

	// GLOBAL: LEGORACERS2 0x549c7c
	static float g_unk0x549c7c; // distance scale

	int m_unk0xa8;      // 0xa8
	sUnk0x08 m_unk0xac; // 0xac
	union {
		unsigned int m_flags; // 0xb4
		struct {
			unsigned int m_bit0 : 1; // own copy of the model (not from the model cache)
			unsigned int m_bit1 : 1; // casts a shadow
			unsigned int m_bit2 : 1; // shadow registered
			unsigned int m_bit3 : 1;
			unsigned int m_bit4 : 1;
			unsigned int m_bit5 : 1;
		} m_bits;
	};
	float m_dist;           // 0xb8 distance to the camera
	float m_unk0xbc;        // 0xbc
	float m_fade;           // 0xc0
	float m_unk0xc4;        // 0xc4 1 / (m_far - m_near)
	float m_near;           // 0xc8
	float m_far;            // 0xcc
	sModelBounds* m_bounds; // 0xd0
};

// SIZE 0x10 (0xd4 - 0xe3 in cRenderObject)
struct sUnk0x48Tail {
	// FUNCTION: LEGORACERS2 0x43b880
	sUnk0x48Tail() : m_unk0xd4(-1), m_unk0xd8(0), m_unk0xdc(0), m_unk0xe0(0) {}

	int m_unk0xd4; // 0xd4
	int m_unk0xd8; // 0xd8
	int m_unk0xdc; // 0xdc
	int m_unk0xe0; // 0xe0
};

// Placed model: a cModel (shared through the model cache unless m_flags bit 0 is set) with its own
// position, rotation, bounding box and fade distances. cObject::m_unk0x48 points at one; it is
// created by cObject::CreateRenderObject. The class name is kept as cRenderObject because objectlist.h uses it.
// SIZE 0xe4
// VTABLE: LEGORACERS2 0x530f98
class cRenderObject : public cUnk0x48Place, public cUnk0x48Draw, public sUnk0x48Tail {
public:
	// Expanded at 0x4aa410; in the cTerrain2 unit the original CALLS an out-of-line copy (0x4c8e90) from the
	// expanded cRenderTerrain constructor. terrain2.cpp reproduces that by defining
	// LR2_UNK0X48_CTOR_OUTOFLINE before its includes. match-only: one definition seen two ways (I9, as
	// LR2_DTOR_5308D0_OUTOFLINE); the original's own reason (a charged > 40 IL constructor) is not known.
#ifdef LR2_UNK0X48_CTOR_OUTOFLINE
	cRenderObject(cObject* p_owner, const sFileName& p_name, const Vector& p_pos, const Quaternion& p_rot, int p_flag);
#else
	cRenderObject(cObject* p_owner, const sFileName& p_name, const Vector& p_pos, const Quaternion& p_rot, int p_flag)
		: cUnk0x48Place(p_owner, p_name, p_pos, p_rot), cUnk0x48Draw(p_flag)
	{
	}
#endif
	// At the origin with no rotation, the model file name given as a string (cGoldenBrick, 0x43b550).
	cRenderObject(cObject* p_owner, const char* p_name)
		: cUnk0x48Place(p_owner, p_name), cUnk0x48Draw(0)
	{
	}

	virtual ~cRenderObject();          // vtable+0x00 (0x4a9870)
	virtual void Render();  // vtable+0x04, draw

	void Initialise();          // load the model
	void ShutDown();          // release the model
	void RenderShadow();
	Vector* GetCentreOffset();        // centre
	void SetPosition(int p_pos); // set position, p_pos is a const Vector*
	void SetOrientation(int p_rot); // set rotation, p_rot is a const Quaternion*
	void SetShadowable(int p_a, int p_b, int p_c);
	void SetForcedTexture(const sUnk0x08* p_state);
	void FUN_0043ff70(); // 0x43ff70: set or clear flag 0x10 from m_unk0xa8 / m_unk0xac
	void SetFading(int p_a);

	static void FUN_004aa300(int p_level);
	static void FUN_004aa3c0(float p_a, float p_b);

	void FUN_inline_UpdateBounds(sModelBounds* p_bounds, const sModelBounds* p_src, const sMatrix33& p_matrix);
};

// objectlist.cpp still uses the old placeholder name for the model.
typedef cModel sUnk0x48Inner;

#endif // MODELINSTANCE_H
