#ifndef SOUNDFACTORY_H
#define SOUNDFACTORY_H

#include "objectfactory.h"
#include "soundmanager.h"
#include <string.h>

class cObject;

// Object factory "Sound" (0x6f9ae0, vtable 0x537320). Its create slot does not build an object: the
// description carries a sound description at +0x34, which is played through the sound manager.
// VTABLE: LEGORACERS2 0x537320
class cRegisterSound : public cObjectFactory {
public:
	cRegisterSound(const char* p_name) : cObjectFactory(p_name) {}

	// FUNCTION: LEGORACERS2 0x4ff930
	cObject* MakeGameObj(int p_unused, void* p_desc)
	{
		char* name = (char*) p_desc + 0x34;

		if (strlen(name) != 0) {
			cSoundInterface::GetSoundSystem(1)->SfxAddSound((sInitSoundEffect*) name, 0, 1);
		}

		return (cObject*) 1;
	}
};

extern cObjectFactory* g_unk0x54b9cc;

#endif // SOUNDFACTORY_H
