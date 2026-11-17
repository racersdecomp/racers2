#ifndef MODELINSTANCE_H
#define MODELINSTANCE_H

#include "maths.h"
#include "model.h"
#include "name.h"

class cObject;

// sVec3 helper that is not in maths.h yet. 0x43f200 is outside this unit.
struct sVec3Ext : public sVec3 {
	void FUN_0043f1c0(const sVec3& p_other); // componentwise minimum
	void FUN_0043f200(const sVec3& p_other); // componentwise maximum
};

// The original's constructor of a placed model (0x4aa410 expanded, 0x4c8e90 out of line) stores the vtable
// pointer AFTER every member is set, so all its data lives in non-virtual base classes, constructed in
// declaration order: the placement (0x04 - 0xa7), the draw state (0xa8 - 0xd3) and the 16-byte tail
// (0xd4, out-of-line copy 0x43b880, called where the nested inline share runs out: 0x43b550).
// 0x43b550's cut (sUnk0x08 and tail ctors called, placement and draw state expanded) is exactly what this
// split gives with ~2 inline sites after the new (notes/workers/mi1.md); the a8 / sUnk0x08 boundary is
// fixed by 0x4aa410's store order.

// SIZE 0xa4 (0x04 - 0xa7 in cUnk0x48)
class cUnk0x48Place {
public:
	cUnk0x48Place(cObject* p_owner, const sFileName& p_name, const sVec3& p_pos, const sQuat& p_rot)
		: m_owner(p_owner), m_unk0x08(0), m_name(p_name), m_rot(p_rot), m_pos(p_pos)
	{
	}
	// At the origin with no rotation, the model file name given as a string (cGoldenBrick, 0x43b550).
	cUnk0x48Place(cObject* p_owner, const char* p_name)
		: m_owner(p_owner), m_unk0x08(0), m_name(p_name)
	{
		sVec3 axis;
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
	sQuat m_rot;       // 0x8c
	sVec3 m_pos;       // 0x9c
};

// SIZE 0x2c (0xa8 - 0xd3 in cUnk0x48)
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

// SIZE 0x10 (0xd4 - 0xe3 in cUnk0x48)
struct sUnk0x48Tail {
	sUnk0x48Tail() : m_unk0xd4(-1), m_unk0xd8(0), m_unk0xdc(0), m_unk0xe0(0) {}

	int m_unk0xd4; // 0xd4
	int m_unk0xd8; // 0xd8
	int m_unk0xdc; // 0xdc
	int m_unk0xe0; // 0xe0
};

// Placed model: a cModel (shared through the model cache unless m_flags bit 0 is set) with its own
// position, rotation, bounding box and fade distances. cObject::m_unk0x48 points at one; it is
// created by cObject::FUN_004aa410. The class name is kept as cUnk0x48 because objectlist.h uses it.
// SIZE 0xe4
// VTABLE: LEGORACERS2 0x530f98
class cUnk0x48 : public cUnk0x48Place, public cUnk0x48Draw, public sUnk0x48Tail {
public:
	// Expanded at 0x4aa410; in the cTerrain2 unit the original CALLS an out-of-line copy (0x4c8e90) from the
	// expanded cTerrain2Unk0x5367f0 constructor. terrain2.cpp reproduces that by defining
	// LR2_UNK0X48_CTOR_OUTOFLINE before its includes. match-only: one definition seen two ways (I9, as
	// LR2_DTOR_5308D0_OUTOFLINE); the original's own reason (a charged > 40 IL constructor) is not known.
#ifdef LR2_UNK0X48_CTOR_OUTOFLINE
	cUnk0x48(cObject* p_owner, const sFileName& p_name, const sVec3& p_pos, const sQuat& p_rot, int p_flag);
#else
	cUnk0x48(cObject* p_owner, const sFileName& p_name, const sVec3& p_pos, const sQuat& p_rot, int p_flag)
		: cUnk0x48Place(p_owner, p_name, p_pos, p_rot), cUnk0x48Draw(p_flag)
	{
	}
#endif
	// At the origin with no rotation, the model file name given as a string (cGoldenBrick, 0x43b550).
	cUnk0x48(cObject* p_owner, const char* p_name)
		: cUnk0x48Place(p_owner, p_name), cUnk0x48Draw(0)
	{
	}

	virtual ~cUnk0x48();          // vtable+0x00 (0x4a9870)
	virtual void FUN_004a9bd0();  // vtable+0x04, draw

	void FUN_004a9880();          // load the model
	void FUN_004a9b40();          // release the model
	void FUN_004a9cb0();
	sVec3* FUN_004a9d20();        // centre
	void FUN_004a9d90(int p_pos); // set position, p_pos is a const sVec3*
	void FUN_004a9ff0(int p_rot); // set rotation, p_rot is a const sQuat*
	void FUN_004aa260(int p_a, int p_b, int p_c);
	void FUN_004aa2a0(const sUnk0x08* p_state);
	void FUN_0043ff70(); // 0x43ff70: set or clear flag 0x10 from m_unk0xa8 / m_unk0xac
	void FUN_004aa360(int p_a);

	static void FUN_004aa300(int p_level);
	static void FUN_004aa3c0(float p_a, float p_b);

	void FUN_inline_UpdateBounds(sModelBounds* p_bounds, const sModelBounds* p_src, const sMatrix33& p_matrix);

	// match-only: unused accessors; their COUNT balances the file-context tie (G10) of 0x446790 (mech.cpp) and
	// 0x450e70 (minifig.cpp) after the base split (pad scan 0..9: 5, 6, 7, 9 keep both at 100).
	cObject* FUN_inline_GetOwner() { return m_owner; }
	cModel* FUN_inline_GetModel() { return m_unk0x08; }
	sQuat* FUN_inline_GetRot() { return &m_rot; }
	sVec3* FUN_inline_GetPos() { return &m_pos; }
	float FUN_inline_GetFade() { return m_fade; }
	sModelBounds* FUN_inline_GetBounds() { return m_bounds; }
};

// objectlist.cpp still uses the old placeholder name for the model.
typedef cModel sUnk0x48Inner;

#endif // MODELINSTANCE_H
