// Material render-state lists.
//
// Compilation unit: this is the tail of the unit that starts at 0x4e1930 (jmp thunk -> 0x4e1940,
// the compiler-generated dynamic initialiser of the unit's g_twoPi) and ends at 0x4e6380; the next
// unit's initialiser is at 0x4e6390. The head of the unit (0x4e1940 - 0x4e2850, including the
// methods of the class with vtable 0x535554 at 0x4e1f20 - 0x4e24f0 and cMaterialList::FUN_004e1c80
// / FUN_004e27c0) is in another worker's range; merge this file into that one.
//
// 0x4e2850 (9639 bytes, material builder, not in this file) and 0x4e4fd0 build materials from
// function-local static arrays of sRenderState. The arrays are registered with atexit, and their
// compiler-generated destructors are the 1-byte functions at 0x4e4ec0 - 0x4e4fc0 (for 0x4e2850)
// and 0x4e5d90 - 0x4e5e60 (for 0x4e4fd0); sRenderState therefore has an empty user destructor.
// The constructors and sRenderPass::FUN_004e4ea0 are inline in the original (0x4e4fd0 also
// expands some of them in place), the copies here are their out-of-line COMDAT instances.

#include "renderstate.h"

#include "display.h"

// FUNCTION: LEGORACERS2 0x4e4e60
sRenderState::sRenderState(int p_state, int p_value)
{
	m_type = 0;
	m_state = p_state;
	m_value = p_value;
}

// FUNCTION: LEGORACERS2 0x4e4e80
sRenderState::sRenderState(int p_state, int p_value, int p_stage)
{
	m_state = p_state;
	m_type = 1;
	m_value = p_value;
	m_stage = p_stage;
}

// FUNCTION: LEGORACERS2 0x4e4ea0
void sRenderPass::FUN_004e4ea0(int p_value, int p_index)
{
	m_unk0x00[p_index] = p_value;
	if (m_maxIndex < p_index) {
		m_maxIndex = p_index;
	}
}

// 3509 bytes: a switch on p_desc->m_id that fills function-local static sRenderState arrays and
// passes them to FUN_004e5eb0, then FUN_004e5f30.
// STUB: LEGORACERS2 0x4e4fd0
int cMaterialList::FUN_004e4fd0(sMaterialDesc* p_desc, int p_unk)
{
	return 0;
}

// FUNCTION: LEGORACERS2 0x4e5e70
void sRenderPass::FUN_004e5e70(sRenderStateNode* p_node, int p_stage, int p_state, int p_value)
{
	p_node->m_state.m_state = p_state;
	p_node->m_state.m_stage = p_stage;
	p_node->m_state.m_type = 1;
	p_node->m_state.m_value = p_value;
	FUN_004e5ea0(p_node);
}

// FUNCTION: LEGORACERS2 0x4e5ea0
void sRenderPass::FUN_004e5ea0(sRenderStateNode* p_node)
{
	p_node->m_next = m_head;
	m_head = p_node;
}

// FUNCTION: LEGORACERS2 0x4e5eb0
void cMaterialList::FUN_004e5eb0(sMaterial* p_material, int p_pass, const sRenderState* p_states, int p_count)
{
	sRenderPass* pass = &p_material->m_passes[p_pass];
	for (int i = 0; i < p_count; i++, p_states++) {
		sRenderState* state = &m_nodes[m_numNodes].m_state;
		state->m_type = p_states->m_type;
		state->m_state = p_states->m_state;
		state->m_value = p_states->m_value;
		state->m_stage = p_states->m_stage;
		pass->FUN_004e5ea0(&m_nodes[m_numNodes++]);
	}
}

// FUNCTION: LEGORACERS2 0x4e5f30
int cMaterialList::FUN_004e5f30(sMaterial* p_material, sMaterialDesc* p_desc, int p_flag)
{
	if (!g_display.FUN_004e5f90(p_material, p_desc, p_flag)) {
		m_numMaterials = m_savedNumMaterials;
		m_numNodes = m_savedNumNodes;
		m_index[p_desc->m_id] = 0xff;
		return 0;
	}

	return 1;
}

// 972 bytes.
// STUB: LEGORACERS2 0x4e5f90
int cDisplay::FUN_004e5f90(sMaterial* p_material, sMaterialDesc* p_desc, int p_flag)
{
	return 0;
}

// FUNCTION: LEGORACERS2 0x4e6360
void cMaterialList::FUN_004e6360(int p_id, int p_other)
{
	m_index[p_id] = m_index[p_other];
}

// FUNCTION: LEGORACERS2 0x4e6380
int cUnk0x535554::FUN_004e6380()
{
	return m_materialList.FUN_004e1c80(0x18);
}
