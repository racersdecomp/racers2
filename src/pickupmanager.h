#ifndef PICKUPMANAGER_H
#define PICKUPMANAGER_H

#include "renderer.h"

#include "foyer.h"
#include "particlepool.h"

// Unit 0x48fd30 - 0x491800: the pickup manager (category 7 object, 0x498 bytes, vtable 0x534150).
// It creates the pickups of a race (see 0x490290), hands them out to racers (0x4905a0 picks a type
// at random with the per-position weights of 0x4906f0) and owns two glow effects drawn around
// them: the "pickup band"/"pickup shell" ring (cWeaponPickupBandRenderer, 0x5341b8) and the "bonus game pickup"
// sprite (cBonusPickupRenderer, 0x5341a4). All names are guesses from behaviour; the member names of the two renderers and the
// manager's pickup list are UNSURE-NAME (son174).

class cWeaponsManager;
class cWeaponPickup;
class cBonusPickup;

// The weapons the manager owns are cLegoWeapon (pickup.h; m_unk0x180 the kind 1 - 7, m_state eWeaponState, tWeaponStateReleased = used up).
class cLegoWeapon;

// PS2 name; one probability per weapon kind.
struct sLegoWeaponProbSpread {
	float m_prob[7];
};

class cLegoRacer;

// The "pickup band" / "pickup shell" glow (a PS2 cEffectRenderer).
// SIZE 0xd8
// VTABLE: LEGORACERS2 0x5341b8
class cWeaponPickupBandRenderer : public cEffectRenderer {
public:
	cWeaponPickupBandRenderer() : m_bandMaterialId(-1), m_bandTextureId(-1), m_bandGroup(0), m_shellMaterialId(-1), m_shellTextureId(-1), m_shellGroup(0) {}

	virtual void Initialise();             // 0x490830: load the textures
	virtual int Update();              // 0x490e50
	// FUNCTION: LEGORACERS2 0x4038d0 FOLDED
	virtual void Render() {}               // 0x4038d0
	virtual void RenderDirectly(void* p_object); // 0x491040: draw
	virtual void Shutdown();             // 0x490dc0: shut down

	// Two rings of the same shape: the band (material, texture, angle ... at 0x08) and the shell
	// (the same fields at 0x70). The euler angles turn by the speed each update, the colour is
	// looked up from the angle.
	int m_bandSegments;                         // 0x04 segments of the band
	int m_bandMaterialId;                         // 0x08 band material
	int m_bandTextureId;                         // 0x0c band texture
	int m_bandHue;                         // 0x10 hue angle, 0x1680000 = a full turn
	int m_bandHueSpeed;                         // 0x14 its speed
	Vector m_bandAngles;                       // 0x18 euler angles
	Vector m_bandAngleSpeed;                       // 0x24 their speed
	Matrix m_bandMatrix;                   // 0x30
	cRenderGroup* m_bandGroup;                 // 0x54
	cMaterial* m_bandMaterial;               // 0x58 the band's material
	sMaterialColourValue m_bandColour;        // 0x5c colour of the band
	float m_bandBrightness;                       // 0x6c brightness of the band's colour
	int m_shellMaterialId;                         // 0x70 shell material
	int m_shellTextureId;                         // 0x74 shell texture
	int m_shellHue;                         // 0x78 hue angle
	int m_shellHueSpeed;                         // 0x7c its speed
	Vector m_shellAngles;                       // 0x80 euler angles
	Vector m_shellAngleSpeed;                       // 0x8c their speed
	Matrix m_shellMatrix;                   // 0x98
	cRenderGroup* m_shellGroup;                 // 0xbc
	cMaterial* m_shellMaterial;               // 0xc0 the shell's material
	sMaterialColourValue m_shellColour;        // 0xc4 colour of the shell
	float m_shellBrightness;                       // 0xd4 brightness of the shell
};

// The "bonus game pickup" sprite.
// SIZE 0x9c
// VTABLE: LEGORACERS2 0x5341a4
class cBonusPickupRenderer : public cEffectRenderer {
public:
	cBonusPickupRenderer() : m_materialId(-1), m_textureId(-1), m_group(0) {}

	virtual void Initialise();             // 0x491220
	virtual int Update();              // 0x4914b0
	// FUNCTION: LEGORACERS2 0x4038d0 FOLDED
	virtual void Render() {}               // 0x4038d0
	virtual void RenderDirectly(void* p_object); // 0x491650
	virtual void Shutdown();             // 0x491460

	int m_materialId;                         // 0x04
	int m_textureId;                         // 0x08
	int m_angle;                           // 0x0c fixed point angle, 0x1680000 = a full turn
	int m_angleSpeed;                      // 0x10
	Vector m_rot;                           // 0x14
	Vector m_rotSpeed;                      // 0x20
	Matrix m_matrixA;                   // 0x2c
	Matrix m_matrixB;                   // 0x50
	cRenderGroup* m_group;                 // 0x74
	cMaterial* m_material;               // 0x78 material
	sMaterialColourValue m_colourA;                 // 0x7c
	sMaterialColourValue m_colourB;                 // 0x8c
};

// An item and the racer it was given to (0x490170).
struct sPickupPair {
	cLegoWeapon* m_item;  // 0x00
	cLegoRacer* m_owner;     // 0x04
};

// PS2 sInitWeaponsManager (cWeaponsManager::cWeaponsManager(sInitWeaponsManager*)): the description is an sInitCObject head built as a temporary and copied in
// (op66, plan S2: these ctor heads were the invented ManagerDesc helper).
struct sInitWeaponsManager : public sInitCObject {
	sInitWeaponsManager(const sInitCObject& p_head) : sInitCObject(p_head) {}
};

// SIZE 0x498
// VTABLE: LEGORACERS2 0x534150
class cWeaponsManager : public cObject {
public:
	cWeaponsManager(sInitWeaponsManager* p_desc);
	virtual ~cWeaponsManager();

	void InitialiseObject();
	// FUNCTION: LEGORACERS2 0x403920 FOLDED
	int ReInitialisable() { return 1; } // VTable0x14
	int UpdateObject(float p_time); // VTable0x18
	void ShutDownObject();
	void ProcessMessage(String24& p_name, void* p_data); // event handler
	// FUNCTION: LEGORACERS2 0x48fe60
	virtual int GetObjectSize() { return sizeof(*this); }

	void RegisterPickup(cWeaponPickup* p_pickup);
	int GiveRacerAWeapon(cLegoRacer* p_racer);
	int RacerDemandsAWeapon(cLegoRacer* p_racer, int p_type);
	cLegoWeapon* DoesRacerHaveAWeapon(cObject* p_racer);
	// ARG-CONVERT-OVERLOAD: the racers' own callers (AI, IsStealthy) copy the racer pointer before loading the manager.
	cLegoWeapon* DoesRacerHaveAWeapon(cLegoRacer* p_racer) { return DoesRacerHaveAWeapon((cObject*) p_racer); }
	void WeaponIsActive(cLegoWeapon* p_item, cLegoRacer* p_racer);
	void WeaponIsInactive(cLegoWeapon* p_item, cLegoRacer* p_unused);
	void WeaponIsStolen(cLegoWeapon* p_item, cLegoRacer* p_unused);
	// PS2, unreferenced (dead-stripped there, no PC code found): complete PS2 member set (hdr27 rule).
	void RemoveWeaponFromActiveList(cLegoWeapon* p_weapon);
	void GiveRacerStolenWeapon(cLegoWeapon* p_item, cLegoRacer* p_racer);
	void CreateAllWeaponsForThisGame();
	void DestroyAllWeaponsForThisGame();
	int WeaponBlackBoxAllocator(cLegoRacer* p_racer);
	void WeaponInstantAllocator(cLegoRacer* p_racer, int p_type);
	void FindProbabilitySpread(sLegoWeaponProbSpread& p_out, cLegoRacer* p_racer);
	void DeActivateAllWeapons();
	void RenderPickupBand(cWeaponPickup* p_object);
	void RenderBonusPickup(cBonusPickup* p_object);

	int m_count;                   // 0x58
	cLegoWeapon* m_items[80];      // 0x5c
	int m_pairCount;               // 0x19c
	sPickupPair m_pairs[16];       // 0x1a0
	cWeaponPickupBandRenderer m_pickupBandFx;              // 0x220
	cBonusPickupRenderer m_bonusPickupFx;              // 0x2f8
	int m_pickupCount;                // 0x394
	cWeaponPickup* m_pickups[64];  // 0x398
};

// The weapon event names 0x576f80 / 0x576ff8 / 0x577010: eventnames.h.

#endif // PICKUPMANAGER_H
