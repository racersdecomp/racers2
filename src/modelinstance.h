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

// Placed model: a cModel (shared through the model cache unless m_flags bit 0 is set) with its own
// position, rotation, bounding box and fade distances. cObject::m_unk0x48 points at one; it is
// created by cObject::CreateRenderObject. PS2 cRenderObject: one class, no bases (notes/ps2_types.md).
// SIZE 0xe4
// VTABLE: LEGORACERS2 0x530f98
class cRenderObject {
public:
	// PS2 cRenderObject(cObject*, const sFileName&, const Vector*, const Quaternion*, int), inline in the
	// header: expanded at 0x4aa410; the out-of-line copy 0x4c8e90 sits in the terrain unit (PS2 "Terrain
	// Generic.cpp"), where it is called.
#ifdef LR2_UNK0X48_CTOR_OUTOFLINE
	cRenderObject(cObject* p_owner, const sFileName& p_name, const Vector* p_pos, const Quaternion* p_rot, int p_flag);
#else
	cRenderObject(cObject* p_owner, const sFileName& p_name, const Vector* p_pos, const Quaternion* p_rot, int p_flag)
		: m_owner(p_owner), m_unk0x08(0), m_name(p_name), m_rot(*p_rot), m_pos(*p_pos), m_unk0xa8(-1),
		  m_bit0(p_flag), m_bit1(0), m_bit2(0), m_bit3(1), m_bit4(0), m_bit5(0), m_fade(0.0f),
		  m_unk0xc4(1.0f / (g_unk0x549c78 - g_unk0x549c74)), m_near(g_unk0x549c74), m_far(g_unk0x549c78), m_bounds(0)
	{
	}
#endif
	// At the origin with no rotation, the model file name given as a string (cGoldenBrick, 0x43b550; the PS2
	// goldenbrick expands the same sFileName(const char*) form).
	cRenderObject(cObject* p_owner, const char* p_name)
		: m_owner(p_owner), m_unk0x08(0), m_name(p_name), m_rot(Vector(0.0f, 0.0f, 0.0f), 1.0f), m_pos(0.0f, 0.0f, 0.0f),
		  m_unk0xa8(-1), m_bit0(0), m_bit1(0), m_bit2(0), m_bit3(1), m_bit4(0), m_bit5(0), m_fade(0.0f),
		  m_unk0xc4(1.0f / (g_unk0x549c78 - g_unk0x549c74)), m_near(g_unk0x549c74), m_far(g_unk0x549c78), m_bounds(0)
	{
	}

	virtual ~cRenderObject();          // vtable+0x00 (0x4a9870)
	virtual void Render();  // vtable+0x04, draw

	void Initialise();          // load the model
	void ShutDown();          // release the model
	void RenderShadow();
	Vector* GetCentreOffset();        // centre
	void SetPosition(const Vector& p_pos);
	void SetOrientation(const Quaternion& p_rot);
	void SetShadowable(int p_a, int p_b, int p_c);
	void SetForcedTexture(const sUnk0x08* p_state);
	void FUN_0043ff70(); // 0x43ff70: set or clear flag 0x10 from m_unk0xa8 / m_unk0xac
	void SetFading(int p_a);
	int IsFading() { return *(int*) &m_fade != 0; }
	int HasLayer() { return m_unk0xac.m_unk0x00 != -1; }

	static void FUN_004aa300(int p_level);
	static void FUN_004aa3c0(float p_a, float p_b);

	void FUN_inline_UpdateBounds(sModelBounds* p_bounds, const sModelBounds* p_src);

	// GLOBAL: LEGORACERS2 0x549c74
	static float g_unk0x549c74; // fade start distance

	// GLOBAL: LEGORACERS2 0x549c78
	static float g_unk0x549c78; // fade end distance

	// GLOBAL: LEGORACERS2 0x549c7c
	static float g_unk0x549c7c; // distance scale

	cObject* m_owner;  // 0x04
	cModel* m_unk0x08; // 0x08 model
	sFileName m_name;  // 0x0c
	Quaternion m_rot;  // 0x8c
	Vector m_pos;      // 0x9c
	int m_unk0xa8;      // 0xa8 material index
	sUnk0x08 m_unk0xac; // 0xac texture blend
	union {
		unsigned int m_flags; // 0xb4
		struct {
			unsigned int m_bit0 : 1; // PS2 IsUniqueModel: own copy of the model (not from the model cache)
			unsigned int m_bit1 : 1; // PS2 ShadowPresent: casts a shadow
			unsigned int m_bit2 : 1; // PS2 ControlShadow: shadow registered
			unsigned int m_bit3 : 1; // PS2 NeedsClipping
			unsigned int m_bit4 : 1; // PS2 RenderProperties
			unsigned int m_bit5 : 1; // PS2 OverrideType
		};
	};
	float m_dist;           // 0xb8 distance to the camera
	float m_unk0xbc;        // 0xbc
	float m_fade;           // 0xc0
	float m_unk0xc4;        // 0xc4 1 / (m_far - m_near)
	float m_near;           // 0xc8
	float m_far;            // 0xcc
	sModelBounds* m_bounds; // 0xd0
	sUnk0x48Tail m_lights; // 0xd4 active lights
};

// objectlist.cpp still uses the old placeholder name for the model.
typedef cModel sUnk0x48Inner;

#endif // MODELINSTANCE_H
