#ifndef PICKUPMANAGER_H
#define PICKUPMANAGER_H

#include "foyer.h"
#include "generalmobile.h"
#include "model.h"
#include "random.h"
#include "eventnames.h"
#include "particlepool.h"

// Unit 0x48fd30 - 0x491800: the pickup manager (category 7 object, 0x498 bytes, vtable 0x534150).
// It creates the pickups of a race (see 0x490290), hands them out to racers (0x4905a0 picks a type
// at random with the per-position weights of 0x4906f0) and owns two glow effects drawn around
// them: the "pickup band"/"pickup shell" ring (cWeaponPickupBandRenderer, 0x5341b8) and the "bonus game pickup"
// sprite (cBonusPickupRenderer, 0x5341a4). All names are guesses from behaviour.

class cWeaponsManager;

// Weapon pickup / racer side of 0x4896e0 / 0x489850 (not decompiled).
class cPickupWeaponUser {
public:
	void PlayPickupSound();
	void SetStatus(int p_a);
};

// One pickup object owned by the manager (class not decompiled).
class cPickupItem : public cObject {
public:
	virtual int VTable0x50();
	virtual void VTable0x54();
	virtual void VTable0x58(cObject* p_racer);
	virtual void VTable0x5c();
	virtual void VTable0x60();

	void SelectWeapon();

	char m_unk0x58[0x180 - 0x58]; // 0x58
	int m_type;                   // 0x180 1 - 7
	int m_state;                  // 0x184 4 = used up
};

// The racer as far as the pickup weights are concerned.
struct sPickupRacer {
	char m_unk0x00[0x68];
	int m_unk0x68;                 // 0x68
	char m_unk0x6c[0x120 - 0x6c];
	struct cCheckPointObjectInfo* m_progress; // 0x120
};

// The "pickup band" / "pickup shell" glow (a PS2 cEffectRenderer).
// SIZE 0xd8
// VTABLE: LEGORACERS2 0x5341b8
class cWeaponPickupBandRenderer : public cEffectRenderer {
public:
	cWeaponPickupBandRenderer() : m_unk0x08(-1), m_unk0x0c(-1), m_unk0x54(0), m_unk0x70(-1), m_unk0x74(-1), m_unk0xbc(0) {}

	virtual void Initialise();             // 0x490830: load the textures
	virtual int Update();              // 0x490e50
	// FUNCTION: LEGORACERS2 0x4038d0 FOLDED
	virtual void Render() {}               // 0x4038d0
	virtual void RenderDirectly(void* p_object); // 0x491040: draw
	virtual void Shutdown();             // 0x490dc0: shut down

	// Two rings of the same shape: the band (material, texture, angle ... at 0x08) and the shell
	// (the same fields at 0x70). The euler angles turn by the speed each update, the colour is
	// looked up from the angle.
	int m_unk0x04;                         // 0x04 segments of the band
	int m_unk0x08;                         // 0x08 band material
	int m_unk0x0c;                         // 0x0c band texture
	int m_unk0x10;                         // 0x10 hue angle, 0x1680000 = a full turn
	int m_unk0x14;                         // 0x14 its speed
	Vector m_unk0x18;                       // 0x18 euler angles
	Vector m_unk0x24;                       // 0x24 their speed
	Matrix m_unk0x30;                   // 0x30
	cRenderGroup* m_unk0x54;                 // 0x54
	sUnk0x4c06d0* m_unk0x58;               // 0x58 the band's material
	sMaterialColourValue m_unk0x5c;        // 0x5c colour of the band
	float m_unk0x6c;                       // 0x6c brightness of the band's colour
	int m_unk0x70;                         // 0x70 shell material
	int m_unk0x74;                         // 0x74 shell texture
	int m_unk0x78;                         // 0x78 hue angle
	int m_unk0x7c;                         // 0x7c its speed
	Vector m_unk0x80;                       // 0x80 euler angles
	Vector m_unk0x8c;                       // 0x8c their speed
	Matrix m_unk0x98;                   // 0x98
	cRenderGroup* m_unk0xbc;                 // 0xbc
	sUnk0x4c06d0* m_unk0xc0;               // 0xc0 the shell's material
	sMaterialColourValue m_unk0xc4;        // 0xc4 colour of the shell
	float m_unk0xd4;                       // 0xd4 brightness of the shell
};

// The "bonus game pickup" sprite.
// SIZE 0x9c
// VTABLE: LEGORACERS2 0x5341a4
class cBonusPickupRenderer : public cEffectRenderer {
public:
	cBonusPickupRenderer() : m_unk0x04(-1), m_unk0x08(-1), m_unk0x74(0) {}

	virtual void Initialise();             // 0x491220
	virtual int Update();              // 0x4914b0
	// FUNCTION: LEGORACERS2 0x4038d0 FOLDED
	virtual void Render() {}               // 0x4038d0
	virtual void RenderDirectly(void* p_object); // 0x491650
	virtual void Shutdown();             // 0x491460

	int m_unk0x04;                         // 0x04
	int m_unk0x08;                         // 0x08
	int m_angle;                           // 0x0c fixed point angle, 0x1680000 = a full turn
	int m_angleSpeed;                      // 0x10
	Vector m_rot;                           // 0x14
	Vector m_rotSpeed;                      // 0x20
	Matrix m_matrixA;                   // 0x2c
	Matrix m_matrixB;                   // 0x50
	cRenderGroup* m_unk0x74;                 // 0x74
	sUnk0x4c06d0* m_unk0x78;               // 0x78 material
	sMaterialColourValue m_colourA;                 // 0x7c
	sMaterialColourValue m_colourB;                 // 0x8c
};

// An item and the racer it was given to (0x490170).
struct sPickupPair {
	cPickupItem* m_item;  // 0x00
	cObject* m_owner;     // 0x04
};

// SIZE 0x498
// VTABLE: LEGORACERS2 0x534150
class cWeaponsManager : public cObject {
public:
	cWeaponsManager(sObjectDesc* p_desc);
	virtual ~cWeaponsManager();

	void InitialiseObject();
	// FUNCTION: LEGORACERS2 0x403920 FOLDED
	int VTable0x14() { return 1; }
	int UpdateObject(float p_time); // VTable0x18
	void ShutDownObject();
	void ProcessMessage(const String24* p_name, void* p_data); // event handler
	// FUNCTION: LEGORACERS2 0x48fe60
	virtual int GetObjectSize() { return sizeof(*this); }

	void RegisterPickup(int p_a);
	int GiveRacerAWeapon(cObject* p_racer);
	int RacerDemandsAWeapon(cObject* p_racer, int p_type);
	cPickupItem* DoesRacerHaveAWeapon(cObject* p_racer);
	void WeaponIsActive(cPickupItem* p_item, cObject* p_racer);
	void WeaponIsInactive(cPickupItem* p_item, int p_unused);
	void WeaponIsStolen(cPickupItem* p_item, int p_unused);
	void GiveRacerStolenWeapon(cPickupItem* p_item, cObject* p_racer);
	void CreateAllWeaponsForThisGame();
	void FUN_00490570();
	int WeaponBlackBoxAllocator(cObject* p_racer);
	void WeaponInstantAllocator(cObject* p_racer, int p_type);
	void FindProbabilitySpread(float* p_out, sPickupRacer* p_racer);
	void DeActivateAllWeapons();
	void RenderPickupBand(cObject* p_object);
	void RenderBonusPickup(cObject* p_object);

	int m_count;                   // 0x58
	cPickupItem* m_items[80];      // 0x5c
	int m_pairCount;               // 0x19c
	sPickupPair m_pairs[16];       // 0x1a0
	cWeaponPickupBandRenderer m_fxA;              // 0x220
	cBonusPickupRenderer m_fxB;              // 0x2f8
	int m_unk0x394;                // 0x394
	int m_unk0x398[64];            // 0x398
};

// The weapon event names 0x576f80 / 0x576ff8 / 0x577010: eventnames.h.

#endif // PICKUPMANAGER_H
