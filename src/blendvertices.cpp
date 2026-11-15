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

// Skinning update: when m_unk0x14 is set, clears it, builds a 3x3 matrix (from the quaternion at
// +0x2c) and a translation (+0x3c) for each bone of the skeleton, then for each skin vertex writes
// the weighted sum of matrix[bone] * pos + translation[bone] to its output.
// GLOBAL: LEGORACERS2 0x5309ec
const float g_unk0x5309ec = 0.00390625f;

// FUNCTION: LEGORACERS2 0x4e8090
void cUnk0x4e7f10::FUN_004e8090()
{
	sMatrix33 rots[64];
	sVec3 trans[64];

	if (m_unk0x14 == 0) {
		return;
	}
	m_unk0x14 = 0;

	int numBones = m_unk0x00->m_numBones;
	sSkinBone* bone = m_unk0x00->m_bones;
	for (int b = 0; b < numBones; b++, bone++) {
		rots[b].FUN_004a4d30(&bone->m_rot);
		trans[b] = bone->m_pos;
	}

	sSkinVertex* vertex = (sSkinVertex*) m_blend;
	for (int i = m_unk0x0c; i > 0; i--, vertex++) {
		sSkinInfluence* inf = &vertex->m_inf[0];
		sMatrix33& r = rots[inf->m_bone];
		sVec3& t = trans[inf->m_bone];
		vertex->m_unk0x2e = 0;
		float w = (float) inf->m_weight * g_unk0x5309ec;
		float x = inf->m_y * r.m_m[0][1] + inf->m_z * r.m_m[0][2] + inf->m_x * r.m_m[0][0] + t.m_x;
		float y = inf->m_x * r.m_m[1][0] + inf->m_y * r.m_m[1][1] + inf->m_z * r.m_m[1][2] + t.m_y;
		float z = inf->m_x * r.m_m[2][0] + inf->m_y * r.m_m[2][1] + inf->m_z * r.m_m[2][2] + t.m_z;
		if (vertex->m_count < 2) {
			vertex->m_out[0] = x;
			vertex->m_out[1] = y;
			vertex->m_out[2] = z;
		}
		else {
			vertex->m_out[0] = x * w;
			vertex->m_out[1] = y * w;
			vertex->m_out[2] = z * w;
			sSkinInfluence* prev = inf;
			for (int k = (unsigned short) vertex->m_count - 1; k != 0; k--) {
				sSkinInfluence* cur = prev + 1;
				sMatrix33& cr = rots[prev[1].m_bone];
				sVec3& ct = trans[prev[1].m_bone];
				w = (float) prev[1].m_weight * g_unk0x5309ec;
				vertex->m_out[0] = (cur->m_x * cr.m_m[0][0] + cur->m_y * cr.m_m[0][1] + cur->m_z * cr.m_m[0][2] + ct.m_x) * w + vertex->m_out[0];
				vertex->m_out[1] = (cur->m_x * cr.m_m[1][0] + cur->m_y * cr.m_m[1][1] + cur->m_z * cr.m_m[1][2] + ct.m_y) * w + vertex->m_out[1];
				vertex->m_out[2] = (cur->m_x * cr.m_m[2][0] + cur->m_y * cr.m_m[2][1] + cur->m_z * cr.m_m[2][2] + ct.m_z) * w + vertex->m_out[2];
				prev = cur;
			}
		}
	}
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
