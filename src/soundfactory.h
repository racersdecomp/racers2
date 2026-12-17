#ifndef SOUNDFACTORY_H
#define SOUNDFACTORY_H

#include "objectfactory.h"
#include "objflags.h"
#include "soundmanager.h"
#include <string.h>

class cObject;

// The description of the "Sound" factory: the common head, then the sound effect description to play.
struct sSoundObjectDesc : public sInitCObject {
	sInitSoundEffect m_sound; // 0x34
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
		char* name = desc->m_sound.m_ownerName.GetString();

		if (strlen(name) != 0) {
			cSoundInterface::GetSoundSystem(1)->SfxAddSound(&desc->m_sound, 0, 1);
		}

		return (cObject*) 1;
	}
};

extern cObjectFactory* pRegisterSound;

#endif // SOUNDFACTORY_H
