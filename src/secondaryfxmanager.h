#ifndef SECONDARYFXMANAGER_H
#define SECONDARYFXMANAGER_H

#include "objectlist.h"
#include "fade.h"

// Unit 0x478bc0: the screen fade (fade.h), owned by cSecondaryEffectsManager. Constructed inline.
typedef cEffectScreenFades cUnk0x478bc0;

// PS2 sInitSecondaryEffectsManager (cSecondaryEffectsManager::cSecondaryEffectsManager(sInitSecondaryEffectsManager*)): the description is an sInitCObject head built as a temporary and copied in
// (op66, plan S2: these ctor heads were the invented ManagerDesc helper).
struct sInitSecondaryEffectsManager : public sInitCObject {
	sInitSecondaryEffectsManager(const sInitCObject& p_head) : sInitCObject(p_head) {}
};

// Unit 0x478f10 - 0x479040: the "SecondaryFX Manager" object (cGameManager::InitialiseObject creates it under that
// name). The class name follows the object name.
// SIZE 0x5c
// VTABLE: LEGORACERS2 0x533024
class cSecondaryEffectsManager : public cObject {
public:
	// FUNCTION: LEGORACERS2 0x403910 FOLDED
	int ReInitialisable() { return 0; } // VTable0x14
	cSecondaryEffectsManager(sInitSecondaryEffectsManager* p_desc);
	~cSecondaryEffectsManager();

	void InitialiseObject();         // vtable+0x10
	int UpdateObject(float p_time);  // VTable0x18: vtable+0x18
	void ShutDownObject();         // vtable+0x1c
	void Render();         // vtable+0x30
	// Starts a screen fade (shared by foyer.cpp and bonusgame.cpp; by-value float gives the original fld/fstp). UNSURE-NAME
	void FadeScreen(int p_mode, float p_time) { m_pScreenFades->ScreenFade(p_mode, p_time); }

	cUnk0x478bc0* m_pScreenFades; // 0x58
};

#endif // SECONDARYFXMANAGER_H
