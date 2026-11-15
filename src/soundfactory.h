#ifndef SOUNDFACTORY_H
#define SOUNDFACTORY_H

#include "objectlist.h"

// Object factory "Sound" (0x6f9ae0, vtable 0x537320). Its create slot does not build an object: the
// description carries a sound description at +0x34, which is played through the sound manager.
// VTABLE: LEGORACERS2 0x537320
class cSoundFactory : public cObjectFactory {
public:
	cSoundFactory(const char* p_name) : cObjectFactory(p_name) {}

	cObject* FUN_004a3e60(int p_unused, sObjectDesc* p_desc); // 0x4ff930
};

#endif // SOUNDFACTORY_H
