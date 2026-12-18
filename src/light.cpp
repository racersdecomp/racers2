#include "light.h"
#include "maths.h"
#include "objectfactory.h"

// The factory objects are built by compiler-generated static initialisers at 0x4ff9a0
// ("cDirectionalLight"), 0x4ffad0, 0x4ffbf0, 0x4ffdc0, 0x500130 (each preceded by a jmp thunk).

// VTABLE: LEGORACERS2 0x537334
class cRegisterLightDir : public cObjectFactory {
public:
	cRegisterLightDir() : cObjectFactory("cDirectionalLight") {}
	// FUNCTION: LEGORACERS2 0x4ff9c0
	virtual cObject* MakeGameObj(int p_unused, void* p_desc) { return new cDirectionalLight((sInitDirectionalLight*) p_desc); }
	// FUNCTION: LEGORACERS2 0x4ffa90
	virtual int ConvertInitDataToNewFormat(void* p_buffer, unsigned int& p_size, int p_c, unsigned int p_bufferSize)
	{
		if (p_c == 0 && p_size == 0x80) {
			p_size = 0x70;
			return 1;
		}

		return 0;
	}
};

// GLOBAL: LEGORACERS2 0x6f9b60
static cRegisterLightDir g_directionalLightFactory;

// GLOBAL: LEGORACERS2 0x54b9d8
cObjectFactory* pRegisterLightDir = &g_directionalLightFactory;

// VTABLE: LEGORACERS2 0x537344
class cRegisterLightPoint : public cObjectFactory {
public:
	cRegisterLightPoint() : cObjectFactory("cPointLight") {}
	virtual cObject* MakeGameObj(int p_unused, void* p_desc);
};

// GLOBAL: LEGORACERS2 0x6f9b00
static cRegisterLightPoint g_pointLightFactory;

// GLOBAL: LEGORACERS2 0x54b9dc
cObjectFactory* pRegisterLightPoint = &g_pointLightFactory;

// FUNCTION: LEGORACERS2 0x4ffaf0
cObject* cRegisterLightPoint::MakeGameObj(int p_unused, void* p_desc)
{
	return new cPointLight((sInitPointLight*) p_desc);
}

// VTABLE: LEGORACERS2 0x537354
class cRegisterLightSpot : public cObjectFactory {
public:
	cRegisterLightSpot() : cObjectFactory("cSpotLight") {}
	// FUNCTION: LEGORACERS2 0x4ffc10
	virtual cObject* MakeGameObj(int p_unused, void* p_desc) { return new cSpotLight((sInitSpotLight*) p_desc); }
};

// GLOBAL: LEGORACERS2 0x6f9b80
static cRegisterLightSpot g_spotLightFactory;

// GLOBAL: LEGORACERS2 0x54b9e0
cObjectFactory* pRegisterLightSpot = &g_spotLightFactory;

// VTABLE: LEGORACERS2 0x5373b8
class cRegisterModelAndSpotLight : public cObjectFactory {
public:
	cRegisterModelAndSpotLight() : cObjectFactory("cModelAndSpotLight") {}
	// FUNCTION: LEGORACERS2 0x4ffde0
	virtual cObject* MakeGameObj(int p_unused, void* p_desc) { return new cModelAndSpotLight((sInitModelAndSpotLight*) p_desc); }
};

// GLOBAL: LEGORACERS2 0x6f9b40
static cRegisterModelAndSpotLight g_modelAndSpotLightFactory;

// GLOBAL: LEGORACERS2 0x54b9e4
cObjectFactory* pRegisterModelAndSpotLight = &g_modelAndSpotLightFactory;

// 0x4ffd40 / 0x4ffd60 (cSpotLight) and 0x4fff70 / 0x4fffc0 / 0x5000c0 (cModelAndSpotLight) are in-class in
// light.h (PS2 multidefs); the original emits them in the flushes after the two MakeGameObj, in that order.

// SYNTHETIC: LEGORACERS2 0x5000e0
// cModelAndSpotLight::`scalar deleting destructor'

// VTABLE: LEGORACERS2 0x53741c
class cRegisterAmbientLight : public cObjectFactory {
public:
	cRegisterAmbientLight() : cObjectFactory("cAmbientLight") {}
	// FUNCTION: LEGORACERS2 0x500150
	virtual cObject* MakeGameObj(int p_unused, void* p_desc) { return new cAmbientLight((sInitAmbientLight*) p_desc); }
	// FUNCTION: LEGORACERS2 0x5001a0
	virtual int ConvertInitDataToNewFormat(void* p_buffer, unsigned int& p_size, int p_c, unsigned int p_bufferSize)
	{
		if (p_c == 0 && p_size == 4 && p_bufferSize >= 0x38) {
			sInitAmbientLight* desc = (sInitAmbientLight*) p_buffer;
			sInitAmbientLight local(
				String24("NoName"),
				String24(g_emptyName),
				*(cRGBA*) p_buffer);
			*desc = local;
			desc->m_name = String24("Ambient Light");
			p_size = 0x38;
			return 1;
		}

		return 0;
	}
};

// GLOBAL: LEGORACERS2 0x6f9b20
static cRegisterAmbientLight g_ambientLightFactory;

// SYNTHETIC: LEGORACERS2 0x42a330
// cPointLight::`scalar deleting destructor'
