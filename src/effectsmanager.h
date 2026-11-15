#ifndef EFFECTSMANAGER_H
#define EFFECTSMANAGER_H

#include "model.h"
#include "objectlist.h"
#include "particlepool.h"
#include "random.h"
#include "secondaryfxmanager.h"
#include "visualise.h"

// ---------------------------------------------------------------------------
// The renderer g_unk0x549dfc as the effects use it.
// ---------------------------------------------------------------------------

class cUnk0x549dfcQueue {
public:
	virtual void VTable0x00(int p_type, int p_a, void* p_item, int p_b) = 0; // queue an item
};

class cUnk0x549dfcEffectView {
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
	virtual void VTable0x28() = 0;
	virtual void VTable0x2c() = 0;
	virtual void VTable0x30() = 0;
	virtual void VTable0x34() = 0;
	virtual void VTable0x38() = 0;
	virtual void VTable0x3c() = 0;
	virtual void VTable0x40() = 0;
	virtual void VTable0x44() = 0;
	virtual void VTable0x48() = 0;
	virtual void VTable0x4c() = 0;
	virtual void VTable0x50() = 0;
	virtual void VTable0x54() = 0;
	virtual void VTable0x58() = 0;
	virtual void VTable0x5c() = 0;
	virtual float VTable0x60(const sVec3* p_pos, sVec3* p_out) = 0; // project to the screen?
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
	virtual void VTable0xb0() = 0;
	virtual void VTable0xb4() = 0;
	virtual void VTable0xb8() = 0;
	virtual void VTable0xbc() = 0;
	virtual void VTable0xc0() = 0;
	virtual void VTable0xc4() = 0;
	virtual void VTable0xc8() = 0;
	virtual void VTable0xcc() = 0;
	virtual void VTable0xd0() = 0;
	virtual void VTable0xd4() = 0;
	virtual void VTable0xd8() = 0;
	virtual void VTable0xdc() = 0;
	virtual void VTable0xe0() = 0;
	virtual void VTable0xe4() = 0;
	virtual void VTable0xe8() = 0;
	virtual void VTable0xec() = 0;
	virtual void VTable0xf0() = 0;
	virtual void VTable0xf4() = 0;
	virtual void VTable0xf8() = 0;
	virtual void VTable0xfc() = 0;
	virtual void VTable0x100() = 0;
	virtual void VTable0x104() = 0;
	virtual void VTable0x108() = 0;
	virtual void VTable0x10c() = 0;
	virtual void VTable0x110() = 0;
	virtual void VTable0x114() = 0;
	virtual void VTable0x118() = 0;
	virtual void VTable0x11c() = 0;
	virtual void VTable0x120() = 0;
	virtual void VTable0x124(int p_state) = 0; // set render state
	virtual void VTable0x128() = 0;
	virtual void VTable0x12c() = 0;
	virtual void VTable0x130() = 0;
	virtual void VTable0x134() = 0;
	virtual void VTable0x138() = 0;
	virtual void VTable0x13c() = 0;
	virtual void VTable0x140() = 0;
	virtual void VTable0x144(int p_tex, int p_a, float p_b, float p_c) = 0;
	virtual void VTable0x148(sUnk0x67a318Node* p_node) = 0;

	// The original pushes the floats through stack slots, as for a float parameter of an inline.
	void FUN_inline_SetSprite(int p_tex, int p_a, float p_b, float p_c) { VTable0x144(p_tex, p_a, p_b, p_c); }

	// Non-virtual renderer methods (declared on model.h's cUnk0x549dfcView).
	int FUN_004bdf00(const sVec3* p_pos) { return ((cUnk0x549dfcView*) this)->FUN_004bdf00((sVec3*) p_pos); }
	int FUN_004c0b70(const char* p_name, int p_a, int p_b, int p_c, int p_d) // load a texture
	{
		return ((cUnk0x549dfcView*) this)->FUN_004c0b70(p_name, p_a, p_b, p_c, p_d);
	}
	void FUN_004c0ee0(int p_tex, int p_flag) { ((cUnk0x549dfcView*) this)->FUN_004c0ee0(p_tex, p_flag); } // release a texture

	char m_unk0x04[0x78];        // 0x04
	cUnk0x549dfcQueue* m_unk0x7c; // 0x7c
	char m_unk0x80[0x450];       // 0x80
	int m_unk0x4d0;              // 0x4d0 detail level?
};

inline cUnk0x549dfcEffectView* FUN_inline_EffectView()
{
	return (cUnk0x549dfcEffectView*) g_unk0x549dfc;
}

// ---------------------------------------------------------------------------
// Effects owned by cEffectsManager that are not decompiled yet (named by constructor or vtable).
// ---------------------------------------------------------------------------

// Unit 0x4700f0: the smoke particles (cSmokeParticles, smokeparticles.h). Constructed inline by the
// effects manager.
class cSmokeParticles;
typedef cSmokeParticles cUnk0x532d28;

// Unit 0x47b210.
// SIZE 0x3c
class cUnk0x47b230 {
public:
	cUnk0x47b230();
	void FUN_0047b260(); // update
	sVec3* FUN_0047b400(float p_scale); // a random offset vector scaled by p_scale (smokeparticles.cpp)

	sVec3 m_pos;          // 0x00 (smokeparticles.cpp: the particles move by m_pos - m_oldPos)
	sVec3 m_oldPos;       // 0x0c
	char m_unk0x18[0x24]; // 0x18
};

// Unit 0x47a9c0. Constructed inline by the effects manager.
// SIZE 0x7dc
// VTABLE: LEGORACERS2 0x532d14
class cUnk0x532d14 : public cUnk0x67a318Client {
public:
	cUnk0x532d14() : m_unk0x7d4(0) {}

	void VTable0x00();
	int VTable0x04();
	void VTable0x08();
	void VTable0x0c(int p_a);
	void VTable0x10();

	char m_unk0x04[0x7d0]; // 0x004
	int m_unk0x7d4;        // 0x7d4
	int m_unk0x7d8;        // 0x7d8
};

// SIZE 0xd0
class cUnk0x4731f0 {
public:
	cUnk0x4731f0();
	void FUN_00473250(); // after the manager's init
	void FUN_00473bf0(); // update
	void FUN_00473c60(); // draw
	void FUN_00473c80(); // shut down
	void FUN_00473f80(sVec3* p_pos, float p_scale);
	void FUN_00473fb0(sVec3* p_pos, float p_a, float p_b, int p_c, sColour p_colour, float p_d);
	void FUN_00474170(sVec3* p_pos, int p_a, int p_b, cModel* p_model); // spawn rock particles (boulderspitter.cpp)

	char m_unk0x00[0xd0]; // 0x00
};

// No vtable. Its init and shut-down functions are empty and folded with 0x479030.
// SIZE 0x684
class cUnk0x684 {
public:
	void FUN_0046ff90(float p_a, float p_b, int p_c); // (event.cpp)
	cUnk0x684() : m_unk0x680(0) {}
	// Init and shut down: both 0x479030, the shared bare ret (annotated as
	// cSecondaryFXManager::FUN_004aa790), so they call that copy.
	void FUN_00479030a() { ((cSecondaryFXManager*) this)->cSecondaryFXManager::FUN_004aa790(); }
	void FUN_00479030b() { ((cSecondaryFXManager*) this)->cSecondaryFXManager::FUN_004aa790(); }
	void FUN_0046fb50(float p_time); // update

	char m_unk0x00[0x680]; // 0x000
	int m_unk0x680;        // 0x680
};

// Unit 0x47a2d0 (vtable set by its constructor).
// SIZE 0x34
class cUnk0x47a2d0 : public cUnk0x67a318Client {
public:
	cUnk0x47a2d0(int p_type, int p_count, int p_size);

	void VTable0x00();
	int VTable0x04();
	void VTable0x08();
	void VTable0x0c(int p_a);
	void VTable0x10();

	void FUN_0047a330(); // after the manager's init

	char m_unk0x04[0x30]; // 0x04
};

// Subclasses without overrides, constructed inline by the effects manager.
// VTABLE: LEGORACERS2 0x532d00
class cUnk0x532d00 : public cUnk0x47a2d0 {
public:
	cUnk0x532d00() : cUnk0x47a2d0(1, 0x80, 0x10) {}
};

// VTABLE: LEGORACERS2 0x532cec
class cUnk0x532cec : public cUnk0x47a2d0 {
public:
	cUnk0x532cec() : cUnk0x47a2d0(2, 0x80, 0x10) {}
};

// SIZE 0x24
class cUnk0x477fd0 {
public:
	cUnk0x477fd0();
	~cUnk0x477fd0();     // 0x478010
	void FUN_00478030(); // init
	void FUN_00478050(); // shut down
	void FUN_00478070(); // update
	void FUN_00478090(); // draw

	char m_unk0x00[0x24]; // 0x00
};

// SIZE 0x14
class cUnk0x475a50 {
public:
	cUnk0x475a50();
	~cUnk0x475a50();     // 0x475a90
	void FUN_00475ab0(); // init
	void FUN_00475ad0(); // shut down
	void FUN_00475af0(); // update
	void FUN_00475b20(); // draw

	char m_unk0x00[0x14]; // 0x00
};

// SIZE 0x4440
class cUnk0x475c90 : public cUnk0x67a318Client {
public:
	cUnk0x475c90();

	void VTable0x00();
	int VTable0x04();
	void VTable0x08();
	void VTable0x0c(int p_a);
	void VTable0x10();

	char m_unk0x04[0x443c]; // 0x04
};


class cDustPuffs;
class cUnk0x477170;

// Unit 0x470c60 - 0x471160: the "Effects Manager" object (FUN_00408bf0 creates it under that
// name). It owns the particle effects, creates
// them in its init, updates them (VTable0x18) and queues them for drawing (VTable0x30). The
// class name follows the object name.
// SIZE 0x8c
// VTABLE: LEGORACERS2 0x532c88
class cEffectsManager : public cObject {
public:
	cEffectsManager(sObjectDesc* p_desc);
	~cEffectsManager();

	void FUN_004a2f10();         // vtable+0x10
	int VTable0x18(float p_time);  // vtable+0x18
	void FUN_004a2fe0();         // vtable+0x1c
	void FUN_004aa790();         // vtable+0x30

	cUnk0x532d28* m_unk0x58;  // 0x58
	cUnk0x47b230* m_unk0x5c;  // 0x5c
	cUnk0x532d14* m_unk0x60;  // 0x60
	cUnk0x4731f0* m_unk0x64;  // 0x64
	cUnk0x684* m_unk0x68;     // 0x68
	cUnk0x47a2d0* m_unk0x6c;  // 0x6c
	cUnk0x47a2d0* m_unk0x70;  // 0x70 (a cUnk0x532d00)
	cUnk0x47a2d0* m_unk0x74;  // 0x74 (a cUnk0x532cec)
	cDustPuffs* m_unk0x78;    // 0x78
	cUnk0x477fd0* m_unk0x7c;  // 0x7c
	cUnk0x475a50* m_unk0x80;  // 0x80
	cUnk0x477170* m_unk0x84;  // 0x84 flares
	cUnk0x475c90* m_unk0x88;  // 0x88
};

#endif // EFFECTSMANAGER_H
