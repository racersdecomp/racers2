#ifndef MINIFIGFACTORY_H
#define MINIFIGFACTORY_H

#include "minifig.h"

// VTABLE: LEGORACERS2 0x531028
class cMiniFigFactory : public cObjectFactory {
public:
	cMiniFigFactory(const char* p_name) : cObjectFactory(p_name) {}

	cObject* FUN_004a3e60(int p_unused, sObjectDesc* p_desc);
};

#endif // MINIFIGFACTORY_H
