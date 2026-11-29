#ifndef OBJECTFACTORY_H
#define OBJECTFACTORY_H

#include "stubs.h"

// Registry of the object factories, sorted by class name (case-insensitive). The data are
// statics; the methods are called on the (empty) instance g_objectFactoryList at 0x67a1cc.
// The name is a guess.
class cObjectFactoryList {
public:
	cObjectFactoryList() {}

	void Register(cObjectFactory* p_factory);                   // add
	cObjectFactory* GetClassRegistration(const char* p_name);               // find
	cObject* ObjectFactory(const char* p_name, int p_a, sObjectDesc* p_desc, int p_fatal); // create

	static cObjectFactory* s_factories[80];
	static unsigned int s_count;
};

extern cObjectFactoryList g_objectFactoryList;

#endif // OBJECTFACTORY_H
