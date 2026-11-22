#include "light.h"
#include "maths.h"

// The factory objects are built by compiler-generated static initialisers at 0x4ff9a0
// ("cDirectionalLight"), 0x4ffad0, 0x4ffbf0, 0x4ffdc0, 0x500130 (each preceded by a jmp thunk).

// VTABLE: LEGORACERS2 0x537334
class cDirectionalLightFactory : public cObjectFactory {
public:
	cDirectionalLightFactory() : cObjectFactory("cDirectionalLight") {}
	virtual cObject* FUN_004a3e60(int p_unused, sObjectDesc* p_desc);
	virtual int VTable0x0c(void* p_buffer, int* p_size, int p_c, unsigned int p_bufferSize);
};

// GLOBAL: LEGORACERS2 0x6f9b60
static cDirectionalLightFactory g_directionalLightFactory;

// GLOBAL: LEGORACERS2 0x54b9d8
cObjectFactory* g_unk0x54b9d8 = &g_directionalLightFactory;

// FUNCTION: LEGORACERS2 0x4ff9c0
cObject* cDirectionalLightFactory::FUN_004a3e60(int p_unused, sObjectDesc* p_desc)
{
	return new cDirectionalLight(p_desc);
}

// FUNCTION: LEGORACERS2 0x4ffa90
int cDirectionalLightFactory::VTable0x0c(void* p_buffer, int* p_size, int p_c, unsigned int p_bufferSize)
{
	if (p_c == 0 && *p_size == 0x80) {
		*p_size = 0x70;
		return 1;
	}

	return 0;
}

// VTABLE: LEGORACERS2 0x537344
class cPointLightFactory : public cObjectFactory {
public:
	cPointLightFactory() : cObjectFactory("cPointLight") {}
	virtual cObject* FUN_004a3e60(int p_unused, sObjectDesc* p_desc);
};

// GLOBAL: LEGORACERS2 0x6f9b00
static cPointLightFactory g_pointLightFactory;

// GLOBAL: LEGORACERS2 0x54b9dc
cObjectFactory* g_unk0x54b9dc = &g_pointLightFactory;

// FUNCTION: LEGORACERS2 0x4ffaf0
cObject* cPointLightFactory::FUN_004a3e60(int p_unused, sObjectDesc* p_desc)
{
	return new cPointLight(p_desc);
}

// VTABLE: LEGORACERS2 0x537354
class cSpotLightFactory : public cObjectFactory {
public:
	cSpotLightFactory() : cObjectFactory("cSpotLight") {}
	virtual cObject* FUN_004a3e60(int p_unused, sObjectDesc* p_desc);
};

// GLOBAL: LEGORACERS2 0x6f9b80
static cSpotLightFactory g_spotLightFactory;

// GLOBAL: LEGORACERS2 0x54b9e0
cObjectFactory* g_unk0x54b9e0 = &g_spotLightFactory;

// FUNCTION: LEGORACERS2 0x4ffc10
cObject* cSpotLightFactory::FUN_004a3e60(int p_unused, sObjectDesc* p_desc)
{
	return new cSpotLight(p_desc);
}

// FUNCTION: LEGORACERS2 0x4ffd40
void cSpotLight::SetDirection(const sVec3* p_direction)
{
	m_direction = *p_direction;
}

// VTABLE: LEGORACERS2 0x5373b8
class cModelAndSpotLightFactory : public cObjectFactory {
public:
	cModelAndSpotLightFactory() : cObjectFactory("cModelAndSpotLight") {}
	virtual cObject* FUN_004a3e60(int p_unused, sObjectDesc* p_desc);
};

// GLOBAL: LEGORACERS2 0x6f9b40
static cModelAndSpotLightFactory g_modelAndSpotLightFactory;

// GLOBAL: LEGORACERS2 0x54b9e4
cObjectFactory* g_unk0x54b9e4 = &g_modelAndSpotLightFactory;

// FUNCTION: LEGORACERS2 0x4ffde0
cObject* cModelAndSpotLightFactory::FUN_004a3e60(int p_unused, sObjectDesc* p_desc)
{
	return new cModelAndSpotLight(p_desc);
}

// FUNCTION: LEGORACERS2 0x4fff70
void cModelAndSpotLight::SetDirection(const sVec3* p_direction)
{
	m_direction = *p_direction;
	m_rotation.CreateDirectionOri(m_direction, m_up, 0);
	m_unk0x48->SetOrientation((int) &m_rotation);
}

// FUNCTION: LEGORACERS2 0x4fffc0
void cModelAndSpotLight::FUN_004a2f10()
{
	if (m_direction.m_x <= 0.5f) {
		m_up = sVec3Init(1.0f, 0.0f, 0.0f);
	}
	else {
		m_up = sVec3Init(0.0f, 1.0f, 0.0f);
	}

	m_rotation.CreateDirectionOri(m_direction, m_up, 0);
	m_unk0x48->SetPosition((int) &m_position);
	m_unk0x48->SetOrientation((int) &m_rotation);
	m_unk0x48->Initialise();
	cSpotLight::FUN_004a2f10();
}

// FUNCTION: LEGORACERS2 0x5000c0
void cModelAndSpotLight::FUN_004a2fe0()
{
	cObject::FUN_004a2fe0();
	m_unk0x48->ShutDown();
}

// SYNTHETIC: LEGORACERS2 0x5000e0
// cModelAndSpotLight::`scalar deleting destructor'

// VTABLE: LEGORACERS2 0x53741c
class cAmbientLightFactory : public cObjectFactory {
public:
	cAmbientLightFactory() : cObjectFactory("cAmbientLight") {}
	virtual cObject* FUN_004a3e60(int p_unused, sObjectDesc* p_desc);
	virtual int VTable0x0c(void* p_buffer, int* p_size, int p_c, unsigned int p_bufferSize);
};

// GLOBAL: LEGORACERS2 0x6f9b20
static cAmbientLightFactory g_ambientLightFactory;

// FUNCTION: LEGORACERS2 0x500150
cObject* cAmbientLightFactory::FUN_004a3e60(int p_unused, sObjectDesc* p_desc)
{
	return new cAmbientLight(p_desc);
}

// FUNCTION: LEGORACERS2 0x5001a0
int cAmbientLightFactory::VTable0x0c(void* p_buffer, int* p_size, int p_c, unsigned int p_bufferSize)
{
	if (p_c == 0 && *p_size == 4 && p_bufferSize >= 0x38) {
		sAmbientLightDesc* desc = (sAmbientLightDesc*) p_buffer;
		sAmbientLightDesc local(
			sName24("NoName"),
			sName24(g_unk0x553888),
			desc->m_flags);
		*desc = local;
		desc->m_name = sName24("Ambient Light");
		*p_size = 0x38;
		return 1;
	}

	return 0;
}

// SYNTHETIC: LEGORACERS2 0x42a330
// cPointLight::`scalar deleting destructor'
