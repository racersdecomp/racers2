#include "skybox.h"

#include "modelinstance.h"

// GLOBAL: LEGORACERS2 0x6844e0
cSkyBoxFactory g_skyBoxFactory = cSkyBoxFactory("cSkyBox");

// GLOBAL: LEGORACERS2 0x54aff4
cObjectFactory* g_unk0x54aff4 = &g_skyBoxFactory;

// FUNCTION: LEGORACERS2 0x4e8ea0
cSkyBox::cSkyBox(sObjectDesc* p_desc) : cObject(2, p_desc, 0), m_unk0x58(-1)
{
	if (!((sObjectDesc*) &m_flags)->FUN_004a3140()) {
		g_renderer->VTable0xa4(1);
	}

	sVec3 pos;
	sQuat rot;
	pos.m_x = 0;
	pos.m_y = 0;
	pos.m_z = 0;
	rot.m_x = pos.m_x;
	rot.m_y = pos.m_y;
	rot.m_z = pos.m_z;
	rot.m_w = 1.0f;
	pos.m_x = 0;
	pos.m_y = 0;
	pos.m_z = 0;
	rot.m_x = pos.m_x;
	FUN_004aa410((char*) &p_desc->m_placement, &pos.m_x, &rot.m_x, 1);
}

// FUNCTION: LEGORACERS2 0x4e8f80
cSkyBox::~cSkyBox()
{
	if (!((sObjectDesc*) &m_flags)->FUN_004a3140()) {
		g_renderer->VTable0xa4(0);
	}

	FUN_004aa530();
}

// STUB: LEGORACERS2 0x4e8fc0
void cSkyBox::FUN_004a2f10()
{
}

// FUNCTION: LEGORACERS2 0x4e9360
void cSkyBox::FUN_004a2fe0()
{
	g_renderer->FUN_004c0ee0(m_unk0x58, 1);
	cObject::FUN_004a2fe0();
	m_unk0x48->FUN_004a9b40();
}

// FUNCTION: LEGORACERS2 0x4e9390
void cSkyBox::FUN_004e9390(int p_pos)
{
	m_unk0x48->FUN_004a9d90(p_pos);
}

// FUNCTION: LEGORACERS2 0x4e93d0
cObject* cSkyBoxFactory::FUN_004a3e60(int p_unused, sObjectDesc* p_desc)
{
	return new cSkyBox(p_desc);
}
