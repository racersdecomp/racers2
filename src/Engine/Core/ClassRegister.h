#ifndef OBJECTFACTORY_H
#define OBJECTFACTORY_H

#include "Engine/Core/Misc.h"

class cObject;

// Base of the object factories ("cGeneralStatic", "cMergedGeneralStatic", ...), 0x1c bytes.
// Slot 1 is pure (_purecall in the base vtable); each factory class overrides it with its create function.
// PS2: cClassRegistration (ClassRegister.cpp / Force Objects.cpp).
// VTABLE: LEGORACERS2 0x536318
class cObjectFactory {
public:
	cObjectFactory(const char* p_name); // 0x4bd200
	void InsertSpace(char* p_at, unsigned int p_numBytes, char* p_buffer, unsigned int& p_size, unsigned int p_bufferSize); // PS2, uncalled
	// FUNCTION: LEGORACERS2 0x40ec90 FOLDED
	virtual const char* GetName() { return m_Name.Name; }
	virtual cObject* MakeGameObj(int p_unused, void* p_desc) = 0;        // create
	// FUNCTION: LEGORACERS2 0x403910 FOLDED
	virtual int GetVersionNum() { return 0; }                                      // 0x403910
	// FUNCTION: LEGORACERS2 0x40eca0
	virtual int ConvertInitDataToNewFormat(void* p_buffer, unsigned int& p_size, int p_c, unsigned int p_bufferSize) { return 0; } // fix up a description

	String24 m_Name; // 0x04
};

// Registry of the object factories, sorted by class name (case-insensitive). The data are
// statics; the methods are called on the (empty) instance g_objectFactoryList at 0x67a1cc.
// The name is a guess.
class cObjectFactoryList {
public:
	cObjectFactoryList() {}

	void Register(cObjectFactory* p_factory);                   // add
	cObjectFactory* GetClassRegistration(const char* p_name);               // find
	cObject* ObjectFactory(const String24& p_name, int p_a, void* p_desc, int p_fatal); // create

	static cObjectFactory* S_factories[80];
	static unsigned int S_count;
};

extern cObjectFactoryList g_objectFactoryList;

#endif // OBJECTFACTORY_H
