#include "Engine/Core/Speed Conversion.h"
#include "Game Code/Effects/Effects Manager.h"
#include "Game Code/Effects/FireWorks.h"
#include "Game Code/Effects/Flame Trail.h"
#include "Game Code/Effects/Car Smoke.h"

#include "Game Code/Effects/Dust Puffs.h"
#include "Game Code/Effects/FlareFX.h"
#include "Engine/Core/maths.h"
#include "Game Code/Effects/Camera Shaker.h"

// Compiler-generated: the maths.h 2 pi initialiser (0x470c60/0x470c70).

// FUNCTION: LEGORACERS2 0x470c80
cEffectsManager::cEffectsManager(sInitEffectsManager* p_desc) : cObject(tGeneral, p_desc, 0)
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
	if (!(GetControl().GetMemAlloced())) {
		if (gParticleManager.GetControl().GetNeedsIniting()) {
			gParticleManager.InitialiseObject();
		}

		m_pFXWind = new cEffectWind;
		m_pFXCarSmoke = new cEffectCarSmoke;
		m_pFXCarSmoke->Initialise();
		m_pFXSparkles = new cEffectSparkles;
		m_pFXSparkles->Initialise();
		m_pCameraShaker = new cEffectCameraShaker;
		m_pCameraShaker->Initialise();
		m_pSkidmarks = new cEffectSkidmarks(tTyreSkidmarks, 0x200, 0x20);
		m_pSkidmarks->Initialise();
		m_pCorkFurrow = new cEffectCorkFurrow;
		m_pCorkFurrow->Initialise();
		m_pIceCracks = new cEffectIceCracks;
		m_pIceCracks->Initialise();
		m_pDustPuffs = new cEffectDustPuffs;
		m_pDustPuffs->Initialise();
		m_pGeysers = new cEffectGeyser;
		m_pGeysers->Initialise();
		m_pFireWorks = new cFireWorkManager;
		m_pFireWorks->Initialise();
		m_pFXFlares = new cEffectFlares;
		m_pFXFlares->Initialise();
		m_pFlameTrails = new cEffectFlameTrails;
		m_pFlameTrails->Initialise();
		m_pExplosionManager = new cExplosionManager;
	}

	cObject::InitialiseObject();

	m_pExplosionManager->Initialise();
	m_pSkidmarks->Reset();
	m_pIceCracks->Reset();
	m_pCorkFurrow->Reset();
	m_pDustPuffs->FreeAllParticles();
}

// FUNCTION: LEGORACERS2 0x470f50
void cEffectsManager::ShutDownObject()
{
	m_pExplosionManager->Shutdown();
	delete m_pExplosionManager;
	m_pFlameTrails->Shutdown();
	delete m_pFlameTrails;
	m_pFXFlares->Shutdown();
	delete m_pFXFlares;
	m_pFireWorks->Shutdown();
	delete m_pFireWorks;
	m_pGeysers->Shutdown();
	delete m_pGeysers;
	m_pDustPuffs->Shutdown();
	delete m_pDustPuffs;
	m_pIceCracks->Shutdown();
	delete m_pIceCracks;
	m_pCorkFurrow->Shutdown();
	delete m_pCorkFurrow;
	m_pSkidmarks->Shutdown();
	delete m_pSkidmarks;
	m_pCameraShaker->Shutdown();
	delete m_pCameraShaker;
	m_pFXSparkles->Shutdown();
	delete m_pFXSparkles;
	m_pFXCarSmoke->Shutdown();
	delete m_pFXCarSmoke;
	delete m_pFXWind;

	cObject::ShutDownObject();
}

// FUNCTION: LEGORACERS2 0x471080
int cEffectsManager::UpdateObject(float p_time)
{
	m_pFXWind->Update();
	m_pFXCarSmoke->Update();
	m_pFXSparkles->Update();
	m_pExplosionManager->Update();
	m_pCameraShaker->Update(p_time);
	m_pSkidmarks->Update();
	m_pCorkFurrow->Update();
	m_pIceCracks->Update();
	m_pFXFlares->Update();
	m_pGeysers->Update();
	m_pFireWorks->Update();
	m_pFlameTrails->Update();
	return 1;
}

// FUNCTION: LEGORACERS2 0x471100
void cEffectsManager::Render()
{
	m_pFXCarSmoke->Render();
	m_pFXSparkles->Render();
	m_pExplosionManager->Render();
	m_pSkidmarks->Render();
	m_pCorkFurrow->Render();
	m_pIceCracks->Render();
	m_pFXFlares->Render();
	m_pGeysers->Render();
	m_pFireWorks->Render();
	m_pFlameTrails->Render();
}
