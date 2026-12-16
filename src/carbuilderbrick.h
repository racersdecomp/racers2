#ifndef CARBUILDERBRICK_H
#define CARBUILDERBRICK_H

#include "generalstatic.h"
#include "model.h"

// PS2 sInitLegoBrickObject (cLegoBrickObject::cLegoBrickObject(sInitLegoBrickObject&) [0x403890 MEDIUM]). No PS2 DWARF
// layout. CreateALegoBrick (0x403fd0) builds an sInitGeneralStatic temporary and copies it (0x37 dwords = 0xdc) into
// its 0xdc local, so the struct adds no members and is constructed from an sInitGeneralStatic (op143; base by the
// sInitAmbientLight DWARF pattern).
// SIZE 0xdc
struct sInitLegoBrickObject : public sInitGeneralStatic {
	sInitLegoBrickObject(const sInitGeneralStatic& p_desc) : sInitGeneralStatic(p_desc) {}
};

// A brick (or wheel, see CreateALegoBrick) shown in the car builder. It can be hidden, highlighted and
// animated up and down between two heights (StartFadingWireframeEffect / SetNewWireframeEffectPos). The methods at
// 0x4037b0 - 0x403850 are in the previous unit. The name is a guess.
// SIZE 0x104
// VTABLE: LEGORACERS2 0x52f368 cObject
// VTABLE: LEGORACERS2 0x52f318 cAtomPhysics
class cLegoBrickObject : public cGeneralStatic {
public:
	cLegoBrickObject(sInitLegoBrickObject& p_desc);
	~cLegoBrickObject();

	void InitialiseObject();                          // vtable+0x10
	int UpdateObject(float p_time);                   // VTable0x18: vtable+0x18 (p_time is a float)
	void ShutDownObject();                          // vtable+0x1c
	void Render();                          // vtable+0x30
	// FUNCTION: LEGORACERS2 0x403970
	virtual int GetObjectSize() { return sizeof(*this); } // VTable0x50: vtable+0x50 (0x403970)

	void ChangeBrickModel(int p_a, int p_b, cModel* p_model); // previous unit
	cModel* GetModelPointer();                                // previous unit: current model
	void MoveThisBrick(Vector& p_delta);                      // previous unit: move by
	void FUN_00403850(const Vector* p_pos);                        // previous unit: move to // PS2? cLegoBrickObject::PositionThisBrick

	void Activate();
	void Deactivate();
	void SelectBrick();
	void DeselectBrick();
	void StartFadingWireframeEffect(const Vector& p_target, const Vector& p_from, int p_unk);
	void SetNewWireframeEffectPos(const Vector& p_target, const Vector& p_from, int p_unk);
	void EndFadingWireframeEffect();

	// The position (cAtomPhysics slot 5, 0x403940) without a null check on the brick (carbuilder.cpp).
	Vector* FUN_inline_Pos()
	{
		return GetPos();
	}

	float FUN_inline_GoalY() { return m_phase == 1 ? m_target.m_y : m_destY; }

	unsigned int m_state;          // 0xb4 0x10 hidden, 0x20 hide locked, 0x80 shown, 0x100 animating
	Vector m_offset;                // 0xb8
	int m_unk0xc4;                 // 0xc4
	int m_unk0xc8;                 // 0xc8
	int m_unk0xcc;                 // 0xcc
	int m_unk0xd0;                 // 0xd0
	cModel* m_model;        // 0xd4 model to show
	cModel* m_origModel;    // 0xd8 model restored by ShutDownObject
	int m_unk0xdc;                 // 0xdc
	Vector m_target;                // 0xe0
	float m_destY;                 // 0xec
	float m_curY;                  // 0xf0
	int m_newWireframeEffectPos;                 // 0xf4
	float m_speed;                 // 0xf8
	int m_phase;                   // 0xfc
	float m_timer;                 // 0x100
	void ChangeBrickProperties(char*); // PS2 (no PC body; return type assumed)
	void HideBrick(int); // PS2 (no PC body; return type assumed)
	void TurnMD2IntoALegoBrickObject(char*); // PS2 (no PC body; return type assumed)
	void UntagBrick(); // PS2 (no PC body; return type assumed)
public: // PS2-DECL block: PS2 method names; return types unknown (void placeholder), all UNSURE-SIG
	void TagBrick(); // PS2-DECL: cLegoBrickObject::TagBrick()
};

#endif // CARBUILDERBRICK_H
