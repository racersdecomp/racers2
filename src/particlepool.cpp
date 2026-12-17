#include "particlepool.h"
#include "enginefactoryrefs.h"
#include "model.h" // cRenderer (gpRenderer)

// Unit 0x4bd250 - 0x4bd5cc. Compiler-generated: the maths.h 2 pi initialiser (0x4bd250/0x4bd260,
// DOUBLE_PI at 0x67a3c4) and gParticleManager's constructor / atexit thunks (0x4bd270, 0x4bd280,
// 0x4bd2c0, 0x4bd2d0).

// GLOBAL: LEGORACERS2 0x67a318
cParticleManager gParticleManager;

// FUNCTION: LEGORACERS2 0x4bd2e0
void cParticleManager::InitialiseObject()
{
	cParticleLink* prev = 0;

	cObject::InitialiseObject();

	m_pool = new cParticleLink[4000];
	m_used = 0;
	m_free = m_pool;

	cParticleLink* node = m_pool;
	for (int i = 0; i < 4000; i++) {
		node->m_prev = prev;
		prev = node;
		node->m_next = node + 1;
		node++;
	}

	m_pool[4000 - 1].m_next = 0;
}

// FUNCTION: LEGORACERS2 0x4bd380
void cParticleManager::ShutDownObject()
{
	if (m_pool) {
		delete[] m_pool;
		m_pool = 0;
	}

	cObject::ShutDownObject();
}

// FUNCTION: LEGORACERS2 0x4bd3b0
int cParticleManager::GetObjectSize()
{
	return 0xac;
}

// FUNCTION: LEGORACERS2 0x4bd3c0
int cParticleManager::UpdateObject(float p_time)
{
	cEffectRenderer** p = m_clients;
	for (int i = 0; i < m_count; i++, p++) {
		(*p)->Update();
	}

	return 1;
}

// FUNCTION: LEGORACERS2 0x4bd3f0
void cParticleManager::Render()
{
	cRenderer* renderer = gpRenderer;
	renderer->SetRenderPipeline(tGenericRendering);
	renderer->m_lastRenderPipeState = tGenericRendering;
	renderer->m_pLastRenderObject = 0;
	cRenderGroupCache*& r2 = renderer->m_caches[1]; // UNSURE-REF: reference local reproduces original order; author intent unverified
	r2->Render();
	if (renderer->m_lastRenderPipeState) {
		renderer->SetRenderPipeline(tUndoLastPipelineState);
	}

	gpRenderer->SetRenderPipeline(tParticleRendering);

	cEffectRenderer** p = m_clients;
	for (int i = 0; i < m_count; i++, p++) {
		(*p)->Render();
	}

	gpRenderer->SetRenderPipeline(tUndoParticleRendering);
}

// FUNCTION: LEGORACERS2 0x4bd480
void cParticleManager::RegisterRenderer(cEffectRenderer* p_client)
{
	m_clients[m_count] = p_client;
	m_count++;
}

// FUNCTION: LEGORACERS2 0x4bd4a0
void cParticleManager::UnregisterRenderer(cEffectRenderer* p_client)
{
	for (int i = 0; i < m_count; i++) {
		if (m_clients[i] == p_client) {
			m_count--;
			for (; i < m_count; i++) {
				m_clients[i] = m_clients[i + 1];
			}
			return;
		}
	}
}

// FUNCTION: LEGORACERS2 0x4bd4f0
cParticle* cParticleManager::GetParticle()
{
	cParticleLink* node = m_free;
	if (node == 0) {
		return 0;
	}

	m_free = node->m_next;
	node->m_next = m_used;
	node->m_prev = 0;
	if (m_used) {
		m_used->m_prev = node;
	}
	m_used = node;

	node->m_colour = cBGRA(0xffffffff);
	node->m_colourStore = cBGRA(0xffffffff);
	node->m_xSize = 1.0f;
	node->m_ySize = 1.0f;
	node->m_maxSize = 1.0f;
	Vector zero(0.0f, 0.0f, 0.0f);
	node->m_transparency = tNotTransparent;
	node->m_zBias = 0;
	node->m_angle = 0;
	node->GetVelocity() = zero;
	return node;
}

// FUNCTION: LEGORACERS2 0x4bd590
void cParticleManager::FreeParticle(cParticle* p_node)
{
	if (p_node) {
		cParticleLink* link = static_cast<cParticleLink*>(p_node);
		cParticleLink* next = link->m_next;
		cParticleLink* prev = link->m_prev;
		if (next) {
			next->m_prev = prev;
		}
		if (prev) {
			prev->m_next = next;
		}
		else {
			m_used = next;
		}
		link->m_next = m_free;
		link->m_prev = 0;
		m_free = link;
	}
}

// Empty on PC; ForceEngineObjectLinking (enginefactoryrefs.cpp) calls it on the pool.
// FUNCTION: LEGORACERS2 0x479030 FOLDED
void cParticleManager::FUN_00479030()
{
}
