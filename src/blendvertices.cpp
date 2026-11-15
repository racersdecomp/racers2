#include "model.h"

#include "memmanager.h"

// FUNCTION: LEGORACERS2 0x4e7f10
cUnk0x4e7f10::cUnk0x4e7f10(cModel* p_model, cFile* p_file)
{
	m_unk0x00 = 0;
	m_model = p_model;
	m_unk0x08 = 1;
	p_file->FUN_004a2290(&m_unk0x0c, 4, 1);

	int size;
	p_file->FUN_004a2290(&size, 4, 1);
	cMemManager* mm = cMemManager::GetInstance();
	m_blend = mm->Alloc(size, "blend vertices");
	p_file->FUN_004a2290(m_blend, size, 1);

	int* count = &m_numVertices;
	p_file->FUN_004a2290(count, 4, 1);
	sBlendVertex* vertex = m_vertices = (sBlendVertex*) operator new(*count * sizeof(sBlendVertex));

	for (int i = 0; i < *count; i++, vertex++) {
		p_file->FUN_004a2290(vertex, 4, 1);
		p_file->FUN_004a2290(&size, 4, 1);
		mm = cMemManager::GetInstance();
		vertex->m_lookup = (short*) mm->Alloc(size, "BlendVertex lookup array");
		p_file->FUN_004a2290(vertex->m_lookup, size, 1);
		mm = cMemManager::GetInstance();
		vertex->m_positions = (sVec3*) mm->Alloc(vertex->m_count * sizeof(sVec3), "Vector positions");
	}
}

// FUNCTION: LEGORACERS2 0x4e8030
cUnk0x4e7f10::~cUnk0x4e7f10()
{
	sBlendVertex* vertex = &m_vertices[m_numVertices - 1];

	for (int i = m_numVertices; i > 0; i--, vertex--) {
		cMemManager* mm = cMemManager::GetInstance();
		mm->Free(vertex->m_positions);
		mm = cMemManager::GetInstance();
		mm->Free(vertex->m_lookup);
	}

	delete m_vertices;
	cMemManager* mm = cMemManager::GetInstance();
	mm->Free(m_blend);
}

// STUB: LEGORACERS2 0x4e8090
// Skinning update (543 bytes): when m_unk0x14 is set, clears it, builds a 3x3 matrix (0x4a4d30,
// from the quaternion at +0x2c) and a translation (+0x3c) for each of the m_unk0x00->0x190 bones
// (0x48 bytes each, array at +0x194), then for each of the m_unk0x0c entries of m_unk0x18 (0x30
// bytes: two {sVec3 pos; short weight; short bone} influences, output sVec3 at +0x20, short
// influence count at +0x2c) writes the weighted sum of matrix[bone] * pos + translation[bone]
// to +0x20 (weights are short * the constant at 0x5309ec). Not written yet.
void cUnk0x4e7f10::FUN_004e8090()
{
}

// FUNCTION: LEGORACERS2 0x4e82b0
void cUnk0x4e7f10::FUN_004e82b0()
{
	sModelMesh* mesh = m_model->m_groups->m_meshes;
	sBlendVertex* vertex = m_vertices;

	for (int i = m_numVertices; i > 0; i--, vertex++, mesh++) {
		cVertexBufferView* vb = mesh->m_unk0x0c;
		int count = vertex->m_count;
		vb->VTable0x1c(1);

		if (vb->VTable0x04(0, count, 1, 0) == 1) {
			short* lookup = vertex->m_lookup;
			char* blend = (char*) m_blend;
			vb->VTable0x4c(0);
			char* dst = (char*) vb->VTable0x58();
			int stride = vb->VTable0x2c();

			for (int j = count; j > 0; j--) {
				*(sVec3*) dst = *(sVec3*) (blend + *lookup * 0x30 + 0x20);
				lookup++;
				dst += stride;
			}

			vb->VTable0x08(1);
		}

		vb->VTable0x1c(0);
	}
}
