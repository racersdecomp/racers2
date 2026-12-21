#ifndef MINIFIGFACTORY_H
#define MINIFIGFACTORY_H

#include "Game Code/Game Objects/Minifigs.h"

// VTABLE: LEGORACERS2 0x531028
class cRegisterMiniFig : public cObjectFactory {
public:
	cRegisterMiniFig(const char* p_name) : cObjectFactory(p_name) {}

	cObject* MakeGameObj(int p_unused, void* p_desc);
};

extern cObjectFactory* pRegisterMiniFig;

#endif // MINIFIGFACTORY_H
