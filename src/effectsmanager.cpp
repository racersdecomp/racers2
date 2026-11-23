#include "speedconv.h"
#include "effectsmanager.h"
#include "firework.h"
#include "rageflame.h"
#include "smokeparticles.h"

#include "dustpuffs.h"
#include "flarelist.h"
#include "maths.h"

// Compiler-generated: the maths.h 2 pi initialiser (0x470c60/0x470c70).

// FUNCTION: LEGORACERS2 0x470c80
cEffectsManager::cEffectsManager(sObjectDesc* p_desc) : cObject(9, p_desc, 0)
{
}

// SYNTHETIC: LEGORACERS2 0x470cb0
// cEffectsManager::`scalar deleting destructor'

// FUNCTION: LEGORACERS2 0x470cd0
cEffectsManager::~cEffectsManager()
{
}

// FUNCTION: LEGORACERS2 0x470ce0
void cEffectsManager::InitialiseObject()
{
	if (!(m_flags & 0x800000)) {
		if (g_unk0x67a318.m_flags & 1) {
			g_unk0x67a318.InitialiseObject();
		}

		m_unk0x5c = new cEffectWind;
		m_unk0x58 = new cUnk0x532d28;
		m_unk0x58->Initialise();
		m_unk0x60 = new cUnk0x532d14;
		m_unk0x60->Initialise();
		m_unk0x68 = new cEffectCameraShaker;
		m_unk0x68->FUN_00479030a();
		m_unk0x6c = new cUnk0x47a2d0(tTyreSkidmarks, 0x200, 0x20);
		m_unk0x6c->Initialise();
		m_unk0x70 = new cUnk0x532d00;
		m_unk0x70->Initialise();
		m_unk0x74 = new cUnk0x532cec;
		m_unk0x74->Initialise();
		m_unk0x78 = new cEffectDustPuffs;
		m_unk0x78->Initialise();
		m_unk0x7c = new cEffectGeyser;
		m_unk0x7c->FUN_00478030();
		m_unk0x80 = new cFireWorkManager;
		m_unk0x80->FUN_00475ab0();
		m_unk0x84 = new cEffectFlares;
		m_unk0x84->Initialise();
		m_unk0x88 = new cUnk0x475c90;
		m_unk0x88->Initialise();
		m_unk0x64 = new cExplosionManager;
	}

	cObject::InitialiseObject();

	m_unk0x64->Initialise();
	m_unk0x6c->Reset();
	m_unk0x74->Reset();
	m_unk0x70->Reset();
	m_unk0x78->FreeAllParticles();
}

// FUNCTION: LEGORACERS2 0x470f50
void cEffectsManager::ShutDownObject()
{
	m_unk0x64->Shutdown();
	delete m_unk0x64;
	m_unk0x88->VTable0x10();
	delete m_unk0x88;
	m_unk0x84->VTable0x10();
	delete m_unk0x84;
	m_unk0x80->FUN_00475ad0();
	delete m_unk0x80;
	m_unk0x7c->FUN_00478050();
	delete m_unk0x7c;
	m_unk0x78->VTable0x10();
	delete m_unk0x78;
	m_unk0x74->VTable0x10();
	delete m_unk0x74;
	m_unk0x70->VTable0x10();
	delete m_unk0x70;
	m_unk0x6c->VTable0x10();
	delete m_unk0x6c;
	m_unk0x68->FUN_00479030b();
	delete m_unk0x68;
	m_unk0x60->VTable0x10();
	delete m_unk0x60;
	m_unk0x58->VTable0x10();
	delete m_unk0x58;
	delete m_unk0x5c;

	cObject::ShutDownObject();
}

// FUNCTION: LEGORACERS2 0x471080
int cEffectsManager::VTable0x18(float p_time)
{
	m_unk0x5c->Update();
	m_unk0x58->VTable0x04();
	m_unk0x60->VTable0x04();
	m_unk0x64->FUN_00473bf0();
	m_unk0x68->Update(p_time);
	m_unk0x6c->VTable0x04();
	m_unk0x70->VTable0x04();
	m_unk0x74->VTable0x04();
	m_unk0x84->VTable0x04();
	m_unk0x7c->FUN_00478070();
	m_unk0x80->FUN_00475af0();
	m_unk0x88->VTable0x04();
	return 1;
}

// FUNCTION: LEGORACERS2 0x471100
void cEffectsManager::Render()
{
	m_unk0x58->VTable0x08();
	m_unk0x60->VTable0x08();
	m_unk0x64->FUN_00473c60();
	m_unk0x6c->VTable0x08();
	m_unk0x70->VTable0x08();
	m_unk0x74->VTable0x08();
	m_unk0x84->VTable0x08();
	m_unk0x7c->FUN_00478090();
	m_unk0x80->FUN_00475b20();
	m_unk0x88->VTable0x08();
}
