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

// Placed model: a cModel (shared through the model cache unless m_flags bit 0 is set) with its own
// position, rotation, bounding box and fade distances. cObject::m_unk0x48 points at one; it is
// created by cObject::FUN_004aa410. The class name is kept as cUnk0x48 because objectlist.h uses it.
// SIZE 0xe4
// VTABLE: LEGORACERS2 0x530f98
class cUnk0x48 {
public:
	cUnk0x48(cObject* p_owner, const sFileName& p_name, const sVec3& p_pos, const sQuat& p_rot, int p_flag)
		: m_owner(p_owner), m_unk0x08(0), m_name(p_name), m_rot(p_rot), m_pos(p_pos), m_unk0xa8(-1)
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
		m_unk0xd4 = -1;
		m_unk0xd8 = 0;
		m_unk0xdc = 0;
		m_unk0xe0 = 0;
	}
	// The same with the model file name given as a string (built in place; cGoldenBrick, 0x43b550).
	cUnk0x48(cObject* p_owner, const char* p_name, const sVec3& p_pos, const sQuat& p_rot, int p_flag)
		: m_owner(p_owner), m_unk0x08(0), m_name(p_name), m_rot(p_rot), m_pos(p_pos), m_unk0xa8(-1)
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
		m_unk0xd4 = -1;
		m_unk0xd8 = 0;
		m_unk0xdc = 0;
		m_unk0xe0 = 0;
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

	// GLOBAL: LEGORACERS2 0x549c74
	static float g_unk0x549c74; // fade start distance

	// GLOBAL: LEGORACERS2 0x549c78
	static float g_unk0x549c78; // fade end distance

	// GLOBAL: LEGORACERS2 0x549c7c
	static float g_unk0x549c7c; // distance scale

	cObject* m_owner;       // 0x04
	cModel* m_unk0x08;      // 0x08 model
	sFileName m_name;       // 0x0c
	sQuat m_rot;            // 0x8c
	sVec3 m_pos;            // 0x9c
	int m_unk0xa8;          // 0xa8
	sUnk0x08 m_unk0xac;     // 0xac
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
	int m_unk0xd4;          // 0xd4
	int m_unk0xd8;          // 0xd8
	int m_unk0xdc;          // 0xdc
	int m_unk0xe0;          // 0xe0
};

// objectlist.cpp still uses the old placeholder name for the model.
typedef cModel sUnk0x48Inner;

#endif // MODELINSTANCE_H
