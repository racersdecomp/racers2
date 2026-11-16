#include "maths.h"
#include "unk5370a4.h"

// Compilation unit 0x4f5d40 - 0x4f60d0. 0x4f5d40 (jmp thunk) / 0x4f5d50: compiler-generated
// dynamic initialiser of this unit's copy of g_twoPi, from maths.h. Not annotated.
// 0x4f5da0 is the scalar deleting destructor of both classes (folded), 0x4f5dc0 the atexit
// function of the static in FUN_004f5d60 (not annotated).

// FUNCTION: LEGORACERS2 0x4f5d60
cUnk0x5370a4* FUN_004f5d60()
{
	// The guard of s_unk.
	// GLOBAL: LEGORACERS2 0x6e4e80
	// ?$S4@?1??FUN_004f5d60@@YAPAVcUnk0x5370a4@@XZ@4EA

	// GLOBAL: LEGORACERS2 0x6e4e88
	// ?s_unk@?1??FUN_004f5d60@@YAPAVcUnk0x5370a4@@XZ@4VcUnk0x53709c@@A
	static cUnk0x53709c s_unk;
	return &s_unk;
}

// FUNCTION: LEGORACERS2 0x4f5dd0
int cUnk0x53709c::VTable0x04(cUnk0x4e7f10* p_skin)
{
	sMatrix33 rots[64];
	sVec3 trans[64];
	float scale = 0.00390625f;

	if (p_skin->m_unk0x14 == 0) {
		return 1;
	}
	p_skin->m_unk0x14 = 0;

	int numBones = p_skin->m_unk0x00->m_numBones;
	sSkinBone* bone = p_skin->m_unk0x00->m_bones;
	for (int b = 0; b < numBones; b++, bone++) {
		rots[b].FUN_004a4d30(&bone->m_rot);
		trans[b] = bone->m_pos;
	}

	sSkinVertex* vertex = ((sSkinVertex*) p_skin->m_blend);
	for (int i = p_skin->m_unk0x0c; i > 0; i--, vertex++) {
		sSkinInfluence* inf = &vertex->m_inf[0];
		sMatrix33& r = rots[inf->m_bone];
		sVec3& t = trans[inf->m_bone];
		vertex->m_unk0x2e = 0;
		float w = (float) inf->m_weight * scale;
		float x = ((inf->m_x * r.m_m[0][0] + inf->m_y * r.m_m[0][1]) + inf->m_z * r.m_m[0][2]) + t.m_x;
		float y = ((inf->m_x * r.m_m[1][0] + inf->m_y * r.m_m[1][1]) + inf->m_z * r.m_m[1][2]) + t.m_y;
		float z = ((inf->m_x * r.m_m[2][0] + inf->m_y * r.m_m[2][1]) + inf->m_z * r.m_m[2][2]) + t.m_z;
		if (vertex->m_count < 2) {
			vertex->m_out[0] = x;
			vertex->m_out[2] = z;
			vertex->m_out[1] = y;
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
				w = (float) prev[1].m_weight * scale;
				vertex->m_out[0] = (cur->m_z * cr.m_m[0][2] + cur->m_y * cr.m_m[0][1] + cur->m_x * cr.m_m[0][0] + ct.m_x) * w + vertex->m_out[0];
				vertex->m_out[2] = (cur->m_z * cr.m_m[2][2] + cur->m_y * cr.m_m[2][1] + cur->m_x * cr.m_m[2][0] + ct.m_z) * w + vertex->m_out[2];
				vertex->m_out[1] = (cur->m_z * cr.m_m[1][2] + cur->m_y * cr.m_m[1][1] + cur->m_x * cr.m_m[1][0] + ct.m_y) * w + vertex->m_out[1];
				prev = cur;
			}
		}
	}

	sBlendVertex* list = p_skin->m_vertices;
	sModelMesh* mesh = p_skin->m_model->m_groups[0].m_meshes;
	for (int m = p_skin->m_numVertices; m > 0; m--, mesh++, list++) {
		cVertexBufferView* buffer = mesh->m_unk0x0c;
		int count = list->m_count;
		buffer->VTable0x1c(1);
		if (buffer->VTable0x04(0, count, 1, 0) == 1) {
			short* index = list->m_lookup;
			sSkinVertex* vertices = (sSkinVertex*) p_skin->m_blend;
			char* dst = (char*) buffer->VTable0x54(0);
			int stride = buffer->VTable0x2c();
			// copies the skinned position (3 floats at +0x20 of a 0x30-byte vertex) of every index
			// into the vertex buffer (original hand-written asm)
			__asm {
				mov edi, dst
				mov esi, index
				mov edx, count
				sub edi, stride
			copyPos:
				movsx eax, word ptr [esi]
				add esi, 2
				imul eax, eax, 0x30
				add edi, stride
				add eax, vertices
				mov ecx, [eax + 0x20]
				dec edx
				mov [edi], ecx
				mov ebx, [eax + 0x24]
				mov ecx, [eax + 0x28]
				mov [edi + 4], ebx
				mov [edi + 8], ecx
				jne copyPos
			}
			buffer->VTable0x08(1);
		}
		buffer->VTable0x1c(0);
	}
	return 1;
}
