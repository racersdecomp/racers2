#ifndef CARBUILDERBRICK_H
#define CARBUILDERBRICK_H

#include "generalstatic.h"
#include "model.h"
#include "modelinstance.h"

// A brick (or wheel, see CreateALegoBrick) shown in the car builder. It can be hidden, highlighted and
// animated up and down between two heights (StartFadingWireframeEffect / SetNewWireframeEffectPos). The methods at
// 0x4037b0 - 0x403850 are in the previous unit. The name is a guess.
// SIZE 0x104
// VTABLE: LEGORACERS2 0x52f368 cObject
// VTABLE: LEGORACERS2 0x52f318 cUnk0x54
class cLegoBrickObject : public cGeneralStatic {
public:
	cLegoBrickObject(sObjectDesc* p_desc);
	~cLegoBrickObject();

	void InitialiseObject();                          // vtable+0x10
	int UpdateObject(float p_time);                   // VTable0x18: vtable+0x18 (p_time is a float)
	void ShutDownObject();                          // vtable+0x1c
	void Render();                          // vtable+0x30
	// FUNCTION: LEGORACERS2 0x403970
	virtual int VTable0x50() { return sizeof(*this); } // vtable+0x50 (0x403970)

	void ChangeBrickModel(int p_a, int p_b, cModel* p_model); // previous unit
	cModel* GetModelPointer();                                // previous unit: current model
	void MoveThisBrick(const Vector* p_delta);                      // previous unit: move by
	void FUN_00403850(const Vector* p_pos);                        // previous unit: move to

	void Activate();
	void Deactivate();
	void SelectBrick();
	void DeselectBrick();
	void StartFadingWireframeEffect(const Vector* p_target, const Vector* p_from, int p_unk);
	void SetNewWireframeEffectPos(const Vector* p_target, const Vector* p_from, int p_unk);
	void EndFadingWireframeEffect();

	// The position (cUnk0x54 slot 5, 0x403940) without a null check on the brick (carbuilder.cpp).
	Vector* FUN_inline_Pos()
	{
		cUnk0x54* base = (cUnk0x54*) ((char*) this + 0x58);
		return base->GetPos();
	}

	// cObject::m_flags bit 3 (0x08) is "visible"; 0x2000000 is set whenever it is cleared.
	void FUN_inline_Changed()
	{
		unsigned int& flags = m_flags;
		if (!(flags & 8)) {
			flags |= 0x2000000;
		}
	}
	void FUN_inline_Show()
	{
		unsigned int& flags = m_flags;
		if ((flags & 8) != 8) {
			flags |= 8;
			FUN_inline_Changed();
		}
	}
	void FUN_inline_Hide()
	{
		unsigned int& flags = m_flags;
		if (flags & 8) {
			flags &= ~8;
			FUN_inline_Changed();
		}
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
	int m_unk0xf4;                 // 0xf4
	float m_speed;                 // 0xf8
	int m_phase;                   // 0xfc
	float m_timer;                 // 0x100
};

#endif // CARBUILDERBRICK_H
