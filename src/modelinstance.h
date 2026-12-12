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
	// header: expanded at 0x4aa410; refused by the budget in 0x4c84c0, whose unit (PS2 "Terrain Generic.cpp")
	// emits the out-of-line copy 0x4c8e90.
	// FUNCTION: LEGORACERS2 0x4c8e90
	cRenderObject(cObject* p_owner, const sFileName& p_name, const Vector* p_pos, const Quaternion* p_rot, int p_flag)
		: m_owner(p_owner), m_pModel(0), m_name(p_name), m_rot(*p_rot), m_pos(*p_pos), m_materialIndex(-1),
		  m_bit0(p_flag), m_bit1(0), m_bit2(0), m_bit3(1), m_bit4(0), m_bit5(0), m_fade(0.0f),
		  m_fadeScalar(1.0f / (DefaultFadeBack - DefaultFadeFront)), m_near(DefaultFadeFront), m_far(DefaultFadeBack), m_bounds(0)
	{
	}
	// At the origin with no rotation, the model file name given as a string (cGoldenBrick, 0x43b550; the PS2
	// goldenbrick expands the same sFileName(const char*) form).
	cRenderObject(cObject* p_owner, const char* p_name)
		: m_owner(p_owner), m_pModel(0), m_name(p_name), m_rot(Vector(0.0f, 0.0f, 0.0f), 1.0f), m_pos(0.0f, 0.0f, 0.0f),
		  m_materialIndex(-1), m_bit0(0), m_bit1(0), m_bit2(0), m_bit3(1), m_bit4(0), m_bit5(0), m_fade(0.0f),
		  m_fadeScalar(1.0f / (DefaultFadeBack - DefaultFadeFront)), m_near(DefaultFadeFront), m_far(DefaultFadeBack), m_bounds(0)
	{
	}

	virtual ~cRenderObject();          // vtable+0x00 (0x4a9870)
	virtual void Render();  // vtable+0x04, draw

	void Initialise();          // load the model
	void ShutDown();          // release the model
	void RenderShadow();
	Vector* GetCentreOffset() const;        // centre
	void SetPosition(const Vector& p_pos);
	void SetOrientation(const Quaternion& p_rot);
	void SetShadowable(int p_a, int p_b, int p_c);
	void SetForcedTexture(cTextureBlend& p_texture); // PS2 signature
	void FUN_0043ff70(); // 0x43ff70: set or clear flag 0x10 from m_materialIndex / m_textureBlend
	void SetFading(int p_a);
	int IsFading() { return *(int*) &m_fade != 0; }
	int HasLayer() { return m_textureBlend.m_effect != -1; }
	float GetFadeFront() const { return DistanceScalar * m_near; } // PS2 FadeFront, scaled (SetDistanceScalar)
	float GetFadeBack() const { return DistanceScalar * m_far; }   // PS2 FadeBack, scaled
	float GetFadeScalar() const { return m_fadeScalar; } // PS2 FadeScalar
	void SetFade(float p_fade) { m_fade = p_fade; } // PS2 Fade

	static void FUN_004aa300(int p_level); // PS2? cRenderObject::ChangeDetailLevel
	static void FUN_004aa3c0(float p_a, float p_b); // PS2? cRenderObject::SetDistanceScalar

	void FUN_inline_UpdateBounds(sModelBounds* p_bounds, const sModelBounds* p_src);

	// GLOBAL: LEGORACERS2 0x549c74
	static float DefaultFadeFront; // fade start distance

	// GLOBAL: LEGORACERS2 0x549c78
	static float DefaultFadeBack; // fade end distance

	// GLOBAL: LEGORACERS2 0x549c7c
	static float DistanceScalar; // distance scale

	cObject* m_owner;  // 0x04
	cModel* m_pModel; // 0x08 model
	sFileName m_name;  // 0x0c
	Quaternion m_rot;  // 0x8c
	Vector m_pos;      // 0x9c
	int m_materialIndex;      // 0xa8 material index
	cTextureBlend m_textureBlend; // 0xac texture blend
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
	float m_projectedRadius;        // 0xbc
	float m_fade;           // 0xc0
	float m_fadeScalar;        // 0xc4 1 / (m_far - m_near)
	float m_near;           // 0xc8
	float m_far;            // 0xcc
	sModelBounds* m_bounds; // 0xd0
	cActiveLights m_lights; // 0xd4 PS2 ActiveLights
	void SetModelName(char* p_name); // PS2, unreferenced (no PC code) (hdr28)
};

// objectlist.cpp still uses the old placeholder name for the model.
typedef cModel sUnk0x48Inner;

#endif // MODELINSTANCE_H
