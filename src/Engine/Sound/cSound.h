#ifndef SOUNDFACTORY_H
#define SOUNDFACTORY_H

#include "Engine/Core/ClassRegister.h"
#include "Engine/Objects/Object Flags.h"
#include "Engine/Sound/PC Sound Engine.h"
#include <string.h>

class cObject;

// The description of the "Sound" factory: the common head, then the sound effect description to play.
struct sSoundObjectDesc : public sInitCObject {
	sInitSoundEffect m_Sound; // 0x34
};

// Object factory "Sound" (0x6f9ae0, vtable 0x537320). Its create slot does not build an object: the
// description carries a sound description at +0x34, which is played through the sound manager.
// VTABLE: LEGORACERS2 0x537320
class cRegisterSound : public cObjectFactory {
public:
	cRegisterSound(const char* p_name) : cObjectFactory(p_name) {}

	// FUNCTION: LEGORACERS2 0x4ff930
	cObject* MakeGameObj(int p_unused, void* p_desc)
	{
		sSoundObjectDesc* desc = (sSoundObjectDesc*) p_desc;
		char* name = desc->m_Sound.m_OwnerName.GetString();

		if (strlen(name) != 0) {
			cSoundInterface::GetSoundSystem(1)->SfxAddSound(&desc->m_Sound, 0, 1);
		}

		return (cObject*) 1;
	}
};

extern cObjectFactory* pRegisterSound;

#endif // SOUNDFACTORY_H
