#include "particlepool.h"

// Unit 0x4bd250 - 0x4bd5cc. Compiler-generated: the maths.h 2 pi initialiser (0x4bd250/0x4bd260,
// g_twoPi at 0x67a3c4) and g_unk0x67a318's constructor / atexit thunks (0x4bd270, 0x4bd280,
// 0x4bd2c0, 0x4bd2d0).

// GLOBAL: LEGORACERS2 0x67a318
cParticleManager g_unk0x67a318;

// FUNCTION: LEGORACERS2 0x4bd2e0
void cParticleManager::InitialiseObject()
{
	sUnk0x67a318Node* prev = 0;

	cObject::InitialiseObject();

	m_pool = new sUnk0x67a318Node[4000];
	m_used = 0;
	m_free = m_pool;

	sUnk0x67a318Node* node = m_pool;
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
int cParticleManager::VTable0x50()
{
	return 0xac;
}

// FUNCTION: LEGORACERS2 0x4bd3c0
int cParticleManager::VTable0x18(float p_time)
{
	cUnk0x67a318Client** p = m_clients;
	for (int i = 0; i < m_count; i++, p++) {
		(*p)->VTable0x04();
	}

	return 1;
}

// FUNCTION: LEGORACERS2 0x4bd3f0
void cParticleManager::Render()
{
	cUnk0x549dfcParticleView* renderer = (cUnk0x549dfcParticleView*) gpRenderer;
	renderer->VTable0x124(0);
	renderer->m_unk0x4c8 = 0;
	renderer->m_unk0x4cc = 0;
	cUnk0x549dfcParticleView*& r2 = renderer; // match-only
	r2->m_unk0x80->VTable0x04();
	if (renderer->m_unk0x4c8) {
		renderer->VTable0x124(0xe);
	}

	((cUnk0x549dfcParticleView*) gpRenderer)->VTable0x124(5);

	cUnk0x67a318Client** p = m_clients;
	for (int i = 0; i < m_count; i++, p++) {
		(*p)->VTable0x08();
	}

	((cUnk0x549dfcParticleView*) gpRenderer)->VTable0x124(6);
}

// FUNCTION: LEGORACERS2 0x4bd480
void cParticleManager::RegisterRenderer(cUnk0x67a318Client* p_client)
{
	m_clients[m_count] = p_client;
	m_count++;
}

// FUNCTION: LEGORACERS2 0x4bd4a0
void cParticleManager::UnregisterRenderer(cUnk0x67a318Client* p_client)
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
sUnk0x67a318Node* cParticleManager::GetParticle()
{
	sUnk0x67a318Node* node = m_free;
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

	node->m_unk0x1c = -1;
	node->m_unk0x0c = -1;
	node->m_unk0x38 = 1.0f;
	node->m_unk0x3c = 1.0f;
	node->m_unk0x34 = 1.0f;
	sVec3 zero = {0.0f, 0.0f, 0.0f};
	node->m_unk0x48 = 0;
	node->m_unk0x44 = 0;
	node->m_unk0x40 = 0;
	node->m_unk0x00 = zero;
	return node;
}

// FUNCTION: LEGORACERS2 0x4bd590
void cParticleManager::FreeParticle(sUnk0x67a318Node* p_node)
{
	if (p_node) {
		sUnk0x67a318Node* next = p_node->m_next;
		sUnk0x67a318Node* prev = p_node->m_prev;
		if (next) {
			next->m_prev = prev;
		}
		if (prev) {
			prev->m_next = next;
		}
		else {
			m_used = next;
		}
		p_node->m_next = m_free;
		p_node->m_prev = 0;
		m_free = p_node;
	}
}
