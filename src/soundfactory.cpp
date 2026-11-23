#include "speedconv.h"
#include "maths.h"
#include "soundfactory.h"

#include "soundmanager.h"

#include <string.h>

// Compilation unit 0x4ff8e0 - 0x4ff970. 0x4ff8e0 (jmp thunk) / 0x4ff8f0: compiler-generated
// initialiser of this unit's DOUBLE_PI (0x6f9afc), from maths.h; 0x4ff900 / 0x4ff910: constructs the
// factory object g_soundFactory. Not annotated.

// GLOBAL: LEGORACERS2 0x6f9ae0
cRegisterSound g_soundFactory = cRegisterSound("Sound");

// GLOBAL: LEGORACERS2 0x54b9cc
cObjectFactory* g_unk0x54b9cc = &g_soundFactory;

// FUNCTION: LEGORACERS2 0x4ff930
cObject* cRegisterSound::MakeGameObj(int p_unused, sObjectDesc* p_desc)
{
	char* name = (char*) p_desc + 0x34;

	if (strlen(name) != 0) {
		FUN_004af2f0(1)->VTable0x34((sSoundDesc*) name, 0, 1);
	}

	return (cObject*) 1;
}
