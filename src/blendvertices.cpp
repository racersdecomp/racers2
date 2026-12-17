#include "speedconv.h"
#include "model.h"
#include "skeleton.h"

#include "file.h"
#include "memmanager.h"

// FUNCTION: LEGORACERS2 0x4e7f10
cRenderSkin::cRenderSkin(cModel* p_model, cFile& p_file)
{
	m_pSkeleton = 0;
	m_model = p_model;
	m_unk0x08 = 1;
	p_file.Read(&m_numBlendVertices, 4, 1);

	int size;
	p_file.Read(&size, 4, 1);
	cMemorySystem* mm = cMemorySystem::GetMemorySys();
	m_blend = mm->GetMemory(size, "blend vertices");
	p_file.Read(m_blend, size, 1);

	int* count = &m_numVertices;
	p_file.Read(count, 4, 1);
	sBlendVertex* vertex = m_vertices = (sBlendVertex*) operator new(*count * sizeof(sBlendVertex));

	for (int i = 0; i < *count; vertex++, i++) {
		p_file.Read(vertex, 4, 1);
		p_file.Read(&size, 4, 1);
		mm = cMemorySystem::GetMemorySys();
		vertex->m_lookup = (short*) mm->GetMemory(size, "BlendVertex lookup array");
		p_file.Read(vertex->m_lookup, size, 1);
		mm = cMemorySystem::GetMemorySys();
		vertex->m_positions = (Vector*) mm->GetMemory(vertex->m_count * sizeof(Vector), "Vector positions");
	}
}

// FUNCTION: LEGORACERS2 0x4e8030
cRenderSkin::~cRenderSkin()
{
	sBlendVertex* vertex = &m_vertices[m_numVertices - 1];

	for (int i = m_numVertices; i > 0; i--, vertex--) {
		cMemorySystem* mm = cMemorySystem::GetMemorySys();
		mm->FreeMemory(vertex->m_positions);
		mm = cMemorySystem::GetMemorySys();
		mm->FreeMemory(vertex->m_lookup);
	}

	delete m_vertices;
	cMemorySystem* mm = cMemorySystem::GetMemorySys();
	mm->FreeMemory(m_blend);
}

// Skinning update: when m_blendDirty is set, clears it, builds a 3x3 matrix (from the quaternion at
// +0x2c) and a translation (+0x3c) for each bone of the skeleton, then for each skin vertex writes
// the weighted sum of matrix[bone] * pos + translation[bone] to its output.
// FUNCTION: LEGORACERS2 0x4e8090
void cRenderSkin::ProcessBlendVertices()
{
	Matrix rots[64];
	Vector trans[64];

	if (m_blendDirty == 0) {
		return;
	}
	m_blendDirty = 0;

	cBone* bone = m_pSkeleton->m_bones;
	int numBones = m_pSkeleton->m_numBones;
	Matrix* rot = rots;
	Vector* tr = trans;
	for (int b = 0; b < numBones; b++, bone++, rot++, tr++) {
		*rot = bone->m_worldRot;
		*tr = bone->m_worldPos;
	}

	sSkinVertex* vertex = (sSkinVertex*) m_blend;
	for (int i = m_numBlendVertices; i > 0; i--, vertex++) {
		sSkinInfluence* inf = &vertex->m_inf[0];
		Matrix& r = rots[inf->m_bone];
		Vector& t = trans[inf->m_bone];
		Vector out;
		out.m_x = ((((r.m_m[0][1] * inf->m_y)) + (r.m_m[0][2] * inf->m_z)) + r.m_m[0][0] * inf->m_x) + t.m_x; // match-only DOUBLE-PAREN: SUMWALK temp ids (r01*y loads first). op59: PS2 rows are uniform x,y,z (t + m0j*p_j); uniform rows = 87.21 for every ref/ptr/term order, so the layers stand for an address-temp id shift, cause not identified
		out.m_y = ((r.m_m[1][0] * inf->m_x + r.m_m[1][1] * inf->m_y) + r.m_m[1][2] * inf->m_z) + t.m_y;
		out.m_z = ((r.m_m[2][0] * inf->m_x + r.m_m[2][1] * inf->m_y) + r.m_m[2][2] * inf->m_z) + t.m_z;
		if (vertex->m_count > 1) {
			float w = (float) inf->m_weight * 0.00390625f;
			out *= w;
			for (int k = vertex->m_count - 1; k > 0; k--) {
				inf++;
				Matrix& cr = rots[inf->m_bone];
				Vector& ct = trans[inf->m_bone];
				Vector v;
				v.m_x = ((cr.m_m[0][1] * inf->m_y)) + cr.m_m[0][2] * inf->m_z + cr.m_m[0][0] * inf->m_x + ct.m_x; // match-only DOUBLE-PAREN: SUMWALK temp ids (r01*y loads first)
				v.m_y = (cr.m_m[1][1] * inf->m_y + cr.m_m[1][0] * inf->m_x) + cr.m_m[1][2] * inf->m_z + ct.m_y;
				v.m_z = (cr.m_m[2][0] * inf->m_x) + (cr.m_m[2][1] * inf->m_y) + (cr.m_m[2][2] * inf->m_z) + ct.m_z;

				w = (float) inf->m_weight * 0.00390625f;
				out.AddScaled(v, w);
			}
		}
		vertex->m_out = out;
	}
}

// FUNCTION: LEGORACERS2 0x4e82b0
void cRenderSkin::UpdateModel()
{
	cRenderGroup* mesh = m_model->m_groups->m_meshes;
	sBlendVertex* vertex = m_vertices;

	for (int i = m_numVertices; i > 0; i--, mesh++, vertex++) {
		cVertexBuffer* vb = mesh->m_pVertexBuffer;
		int count = vertex->m_count;
		vb->SetDirectAccess(1);

		if (vb->Open(0, count, 1, 0) == 1) {
			short* lookup = vertex->m_lookup;
			sSkinVertex* blend = (sSkinVertex*) m_blend;
			vb->SetVertex(0);
			char* dst = (char*) vb->GetVector();
			int stride = vb->GetVertexSize();

			for (int j = count; j > 0; j--) {
				*(Vector*) dst = blend[*lookup].m_out;
				dst += stride;
				lookup++;
			}

			vb->Close(1);
		}

		vb->SetDirectAccess(0);
	}
}
