#include "model.h"

#include "engineconsts.h"
#include "maths.h"
#include "memmanager.h"
#include "modelinstance.h"
#include "objectlist.h"
#include "rendergroupcache.h"
#include "stubs.h"

// Shadow code of the models: the unit starts at 0x4c5b90 with the maths.h 2 pi initialiser (the
// g_twoPi at 0x67b638), builds the shadow data of a model from its triangles (0x4c5bb0), draws the
// shadow volume of an instance as extruded silhouette quads (0x4c6980) and the projected shadow
// onto the objects around it (0x4c6fe0).

// A triangle of the shadow model; the normal is the cross product of two of its sides.
// SIZE 0x18
struct sShadowFace {
	int m_flag;       // 0x00 1 = used
	short m_idx[3];   // 0x04 vertex indices
	short m_pad;      // 0x0a
	sVec3 m_normal;   // 0x0c
};

// An edge shared by up to 8 faces while the model is processed (the temp buffer).
// SIZE 0x3c
struct sShadowEdge {
	short m_a;         // 0x00 vertex index
	short m_b;         // 0x02 vertex index
	short m_faces[16]; // 0x04 (8 used)
	short m_flips[8];  // 0x24 1 = the face uses the edge in the opposite direction
	int m_pad;         // 0x34
	int m_count;       // 0x38 number of faces
};

// The edge as the shadow data keeps it (cUnk0x38::m_unk0x00).
// SIZE 0x24
struct sShadowOutEdge {
	sVec3 m_v[2];   // 0x00 the two end points
	short m_flip[2]; // 0x18 which end point comes first for each face
	short m_face[2]; // 0x1c the faces
	int m_count;     // 0x20 number of faces (1 or 2)
};

// The start value of the maximum z of the bounds search (the other five start values are immediates).
// GLOBAL: LEGORACERS2 0x535460
const float g_unk0x535460 = -2147483648.0f;

inline sModelMesh* FUN_inline_GroupMeshes(cModel* p_model, int p_type)
{
	sModelGroup* group = p_model->FUN_inline_FindGroup(p_type);
	return group != 0 ? group->m_meshes : 0;
}

inline int FUN_inline_GroupCount(cModel* p_model, int p_type)
{
	sModelGroup* group = p_model->FUN_inline_FindGroup(p_type);
	return group != 0 ? group->m_numMeshes : 0;
}

// Builds the shadow data of the model (the edge list with the face normals) from the triangles of
// its group 2 (or 1), or only counts a user when the model already has it. p_texture is the
// shadow texture name (a char*), 0 = the renderer's default shadow texture.
// FUNCTION: LEGORACERS2 0x4c5bb0
void cModel::FUN_004c5bb0(int p_enable, int p_texture)
{
	int type = 2;
	int retry = 0;
	int i;
	int j;
	int k;
	int numFaces;
	int numVerts;
	int numEdges;
	int vbase;
	int meshIndex;

	g_renderer->FUN_004be650();
	if (m_shadow == 0) {
		m_shadow = new cUnk0x38;
	}

	int user = m_shadow->m_unk0x34++;
	if (p_texture != 0) {
		m_shadow->m_unk0x28 = g_renderer->FUN_004c0b70((const char*) p_texture, 0, -1, 1, 1);
		if (user < 0x20) {
			m_shadow->m_unk0x2c |= 1 << user;
		}
	}

	if (p_enable == 0) {
		return;
	}

	if (m_shadow->m_unk0x04 == 0) {
		if (FUN_inline_FindGroup(2) == 0) {
			type = 1;
		}

		int total = 0;
		for (meshIndex = 0; meshIndex < FUN_inline_GroupCount(this, type); meshIndex++) {
			total += (unsigned short) FUN_inline_GroupMeshes(this, type)[meshIndex].m_unk0x00;
		}

		if (total > 1000) {
			return;
		}

		sShadowFace* faces = (sShadowFace*) cMemManager::GetInstance()->FUN_004a40d0(24000, "Temp shadow faces");
		sShadowEdge* edges = (sShadowEdge*) cMemManager::GetInstance()->FUN_004a40d0(180000, "Temp shadow edges");
		sVec3* vectors = (sVec3*) cMemManager::GetInstance()->FUN_004a40d0(36000, "Temp shadow vectors");

		for (;;) {
			numEdges = 0;
			numFaces = 0;
			numVerts = 0;
			vbase = 0;
			for (meshIndex = 0; meshIndex < FUN_inline_GroupCount(this, type); meshIndex++) {
				cVertexBufferView* vb = FUN_inline_GroupMeshes(this, type)[meshIndex].m_unk0x0c;
				cIndexBufferView* ib = FUN_inline_GroupMeshes(this, type)[meshIndex].m_unk0x10;
				int numTris = (unsigned short) FUN_inline_GroupMeshes(this, type)[meshIndex].m_unk0x00;
				int vcount = vb->VTable0x30();
				if (ib->m_unk0x0c == 0) {
					if (vb->VTable0x04(0, vcount, 0, 0) == 1) {
						vb->VTable0x4c(0);
						if (vcount > 0) {
							sVec3* dst = &vectors[numVerts];
							numVerts += vcount;
							for (i = vcount; i != 0; i--) {
								*dst = *vb->VTable0x58();
								dst++;
								vb->VTable0x50();
							}
						}

						vb->VTable0x08(0);
					}

					if (ib->VTable0x04(0, ib->m_unk0x14 - ib->m_unk0x10, 0) == 1) {
						if (numTris > 0) {
							sShadowFace* face = &faces[numFaces];
							numFaces += numTris;
							for (i = 0; i < numTris; i++) {
								face->m_idx[0] = ib->m_unk0x10[i * 3] + vbase;
								face->m_idx[1] = ib->m_unk0x10[i * 3 + 1] + vbase;
								face->m_idx[2] = ib->m_unk0x10[i * 3 + 2] + vbase;
								sVec3* v0 = &vectors[face->m_idx[0]];
								sVec3* v1 = &vectors[face->m_idx[1]];
								sVec3* v2 = &vectors[face->m_idx[2]];
								sVec3 a;
								sVec3 b;
								a.m_x = v0->m_x - v1->m_x;
								a.m_y = v0->m_y - v1->m_y;
								a.m_z = v0->m_z - v1->m_z;
								b.m_x = v1->m_x - v2->m_x;
								b.m_y = v1->m_y - v2->m_y;
								b.m_z = v1->m_z - v2->m_z;
								face->m_normal.FUN_inline_Cross(a, b);
								face->m_normal.FUN_004a4c80();
								face->m_flag = 1;
								face++;
							}
						}

						ib->VTable0x08(0, 1);
					}

					vbase += vcount;
				}
			}

			// First pass only: weld the vertices that coincide.
			if (retry == 0) {
				for (i = 0; i < numVerts; i++) {
					for (j = i + 1; j < numVerts; j++) {
						if (FUN_inline_Abs(vectors[j].m_x - vectors[i].m_x) <= 0.0001f
							&& FUN_inline_Abs(vectors[j].m_y - vectors[i].m_y) <= 0.0001f
							&& FUN_inline_Abs(vectors[j].m_z - vectors[i].m_z) <= 0.0001f) {
							for (k = 0; k < numFaces; k++) {
								for (int c = 0; c < 3; c++) {
									if (faces[k].m_idx[c] == j) {
										faces[k].m_idx[c] = (short) i;
									}
								}
							}
						}
					}
				}
			}

			// Drop the faces that repeat another face.
			for (i = 1; i <= numFaces - 1 + 1 && i - 1 < numFaces; i++) {
				if (faces[i - 1].m_flag != 0 && i < numFaces) {
					for (j = i; j < numFaces; j++) {
						if (faces[j].m_flag != 0) {
							int a;
							int b = 0;
							for (a = 0; a < 3; a++) {
								for (b = 0; b < 3; b++) {
									if (faces[i - 1].m_idx[a] == faces[j].m_idx[b]) {
										break;
									}
								}

								if (b == 3) {
									break;
								}
							}

							if (a == 3
								&& g_unk0x52f2f0
									< faces[i - 1].m_normal.m_x * faces[j].m_normal.m_x
										+ faces[i - 1].m_normal.m_z * faces[j].m_normal.m_z
										+ faces[j].m_normal.m_y * faces[i - 1].m_normal.m_y) {
								faces[j].m_flag = 0;
							}
						}
					}
				}
			}

			// Collect the edges: one entry per vertex pair with the faces that use it.
			for (i = 0; i < numFaces; i++) {
				if (faces[i].m_flag != 0) {
					for (k = 0; k < 3; k++) {
						int a = faces[i].m_idx[k];
						int b = faces[i].m_idx[(k + 1) % 3];
						for (j = 0; j < numEdges; j++) {
							if (((edges[j].m_a == a && edges[j].m_b == b) || (edges[j].m_a == b && edges[j].m_b == a))
								&& edges[j].m_count < 8) {
								edges[j].m_flips[edges[j].m_count] = edges[j].m_a != a;
								edges[j].m_faces[edges[j].m_count] = (short) i;
								edges[j].m_count++;
								break;
							}
						}

						if (j == numEdges) {
							edges[j].m_flips[0] = 0;
							edges[j].m_a = faces[i].m_idx[k];
							numEdges++;
							edges[j].m_b = faces[i].m_idx[(k + 1) % 3];
							edges[j].m_faces[0] = (short) i;
							edges[j].m_count = 1;
						}
					}
				}
			}

			// An edge with more than two faces (a mesh that is not closed the usual way): redo
			// the whole pass once without welding the vertices.
			if (retry == 0 && numEdges > 0) {
				for (i = 0; i < numEdges; i++) {
					if (edges[i].m_count > 2) {
						retry++;
					}
				}

				if (retry != 0) {
					continue;
				}
			}

			break;
		}

		// Remove the edges whose faces all lie in one plane.
		for (i = 0; i < numEdges; i++) {
			k = 1;
			if (edges[i].m_count > 1) {
				sVec3* first = &faces[edges[i].m_faces[0]].m_normal;
				for (; k < edges[i].m_count; k++) {
					sVec3* other = &faces[edges[i].m_faces[k]].m_normal;
					if (FUN_inline_Abs(other->m_x - first->m_x) > 0.0001f
						|| FUN_inline_Abs(other->m_y - first->m_y) > 0.0001f
						|| FUN_inline_Abs(other->m_z - first->m_z) > 0.0001f) {
						break;
					}
				}
			}

			if (k == edges[i].m_count && edges[i].m_count > 1) {
				edges[i] = edges[numEdges - 1];
				numEdges--;
				i--;
			}
		}

		// Keep only the faces that an edge still refers to, one per distinct normal, and renumber.
		int kept = 0;
		for (i = 0; i < numFaces; i++) {
			if (faces[i].m_flag == 1) {
				int used = 0;
				for (j = 0; j < numEdges; j++) {
					for (k = 0; k < edges[j].m_count; k++) {
						if (edges[j].m_faces[k] == i) {
							used = 1;
						}
					}
				}

				if (used == 1) {
					int index;
					for (index = 0; index < kept; index++) {
						if (i != index && FUN_inline_Abs(faces[index].m_normal.m_x - faces[i].m_normal.m_x) <= 0.0001f
							&& FUN_inline_Abs(faces[index].m_normal.m_y - faces[i].m_normal.m_y) <= 0.0001f
							&& FUN_inline_Abs(faces[index].m_normal.m_z - faces[i].m_normal.m_z) <= 0.0001f) {
							break;
						}
					}

					if (index >= kept) {
						faces[kept] = faces[i];
						index = kept;
						kept++;
					}

					if (i != index) {
						for (j = 0; j < numEdges; j++) {
							for (k = 0; k < edges[j].m_count; k++) {
								if (edges[j].m_faces[k] == i) {
									edges[j].m_faces[k] = (short) index;
								}
							}
						}
					}
				}
			}
		}

		// The edges with more than two faces are written out once per face.
		int outEdges = 0;
		for (i = 0; i < numEdges; i++) {
			if (edges[i].m_count < 3) {
				outEdges++;
			}
			else {
				outEdges += edges[i].m_count;
			}
		}

		m_shadow->m_unk0x04 = (char*) cMemManager::GetInstance()->Alloc(kept * 12, "Shadow face info");
		sVec3* outFace = (sVec3*) m_shadow->m_unk0x04;
		m_shadow->m_unk0x00 = (char*) cMemManager::GetInstance()->Alloc(outEdges * 0x24, "Shadow edge info");
		sShadowOutEdge* out = (sShadowOutEdge*) m_shadow->m_unk0x00;
		m_shadow->m_unk0x08 = outEdges;
		m_shadow->m_unk0x0c = kept;
		for (i = 0; i < kept; i++) {
			*outFace = faces[i].m_normal;
			outFace++;
		}

		for (i = 0; i < numEdges; i++) {
			if (edges[i].m_count < 3) {
				out->m_v[0] = vectors[edges[i].m_a];
				out->m_v[1] = vectors[edges[i].m_b];
				for (k = 0; k < edges[i].m_count; k++) {
					out->m_face[k] = edges[i].m_faces[k];
					out->m_flip[k] = edges[i].m_flips[k];
				}

				out->m_count = edges[i].m_count;
				out++;
			}
			else {
				for (k = 0; k < edges[i].m_count; k++) {
					out->m_v[0] = vectors[edges[i].m_a];
					out->m_v[1] = vectors[edges[i].m_b];
					out->m_face[0] = edges[i].m_faces[k];
					out->m_flip[0] = edges[i].m_flips[k];
					out->m_count = 1;
					out++;
				}
			}
		}

		cMemManager::GetInstance()->Free(vectors);
		cMemManager::GetInstance()->Free(edges);
		cMemManager::GetInstance()->Free(faces);
	}

	if (user < 0x20) {
		m_shadow->m_unk0x30 |= 1 << user;
	}
}


// The dot product of the light with each face normal while a shadow volume is drawn (1000 faces).
// GLOBAL: LEGORACERS2 0x67a698
float g_unk0x67a698[1000];

// Scales each colour byte by p_alpha / 256 (blue, green, red, alpha order of the original).
inline void FUN_inline_ScaleColour(unsigned char* p_colour, unsigned int p_alpha)
{
	p_colour[2] = (unsigned char) ((p_colour[2] * p_alpha) >> 8);
	p_colour[1] = (unsigned char) ((p_colour[1] * p_alpha) >> 8);
	p_colour[0] = (unsigned char) ((p_colour[0] * p_alpha) >> 8);
	p_colour[3] = (unsigned char) ((p_colour[3] * p_alpha) >> 8);
}

// Draws the shadow volume of an instance: for every edge on the silhouette (one face towards the
// light, the other away) a quad from the edge to the edge pushed 50 units along the light.
// FUNCTION: LEGORACERS2 0x4c6980
void cModel::FUN_004c6980(cUnk0x48* p_inst)
{
	sMatrix33 matrix;
	sQuat* rot = &p_inst->m_rot;
	matrix.FUN_004a4d30(rot);
	sVec3 light = *(sVec3*) &p_inst->m_unk0xd8;
	if (g_renderer->VTable0x190() != 0 && m_shadow != 0 && m_shadow->m_unk0x04 != 0 && m_shadow->m_unk0x10 != 0) {
		sMatrix33 transposed;
		transposed.FUN_004a5040(matrix);
		light.FUN_004a4e00(transposed);
		sVec3 ext = light;
		ext.m_x = light.m_x * 50.0f;
		ext.m_y = light.m_y * 50.0f;
		ext.m_z = light.m_z * 50.0f;

		float* dots = g_unk0x67a698;
		sVec3* face = (sVec3*) m_shadow->m_unk0x04;
		for (int n = m_shadow->m_unk0x0c; n > 0; n--) {
			*dots = light.m_z * face->m_z + light.m_y * face->m_y + light.m_x * face->m_x;
			face++;
			dots++;
		}

		sShadowOutEdge* edge = (sShadowOutEdge*) m_shadow->m_unk0x00;
		sShadowOutEdge* end = edge + m_shadow->m_unk0x08;
		cVertexBufferView* vb = g_renderer->VTable0x158();
		int count = 0;
		if (vb != 0 && vb->VTable0x04(0, 0, 1, 1) == 1) {
			char* dst = vb->VTable0x38(0) + vb->VTable0x3c();
			int stride = vb->VTable0x2c();
			vb->VTable0x4c(0);
			int selected = 0;
			for (; edge < end; edge++) {
				int front = 0;
				if ((((unsigned char*) &g_unk0x67a698[edge->m_face[0]])[3] & 0x80) == 0) {
					selected = edge->m_flip[0];
					front = 1;
				}

				if (edge->m_count == 2 && (((unsigned char*) &g_unk0x67a698[edge->m_face[1]])[3] & 0x80) == 0) {
					if (front != 0) {
						continue;
					}

					selected = edge->m_flip[1];
				}
				else if (front != 1) {
					continue;
				}

				sVec3* p0 = &edge->m_v[selected];
				sVec3* p1 = &edge->m_v[1 - selected];
				sVec3 q0;
				sVec3 q1;
				q0.m_x = ext.m_x + p0->m_x;
				q0.m_y = ext.m_y + p0->m_y;
				q0.m_z = ext.m_z + p0->m_z;
				q1.m_x = ext.m_x + p1->m_x;
				q1.m_y = ext.m_y + p1->m_y;
				q1.m_z = ext.m_z + p1->m_z;
				*(sVec3*) dst = *p0;
				dst += stride;
				*(sVec3*) dst = *p1;
				dst += stride;
				*(sVec3*) dst = q0;
				dst += stride;
				*(sVec3*) dst = q1;
				dst += stride;
				count += 4;
			}

			vb->VTable0x08(1);
			if (count > 0) {
				g_renderer->VTable0x2c(rot, &p_inst->m_pos);
				g_renderer->VTable0x150(count);
			}
		}
	}
}

// Releases one user of the shadow data; the last user frees it. The renderer's shadow quad
// loses a reference as well.
// FUNCTION: LEGORACERS2 0x4c6c90
void cModel::FUN_004c6c90()
{
	if (m_shadow != 0) {
		m_shadow->m_unk0x34--;
		if (m_shadow->m_unk0x34 <= 0x1f) {
			unsigned int bit = 1 << m_shadow->m_unk0x34;
			if ((bit & m_shadow->m_unk0x30) != 0) {
				m_shadow->m_unk0x30 &= ~bit;
				if (m_shadow->m_unk0x30 == 0) {
					if (m_shadow->m_unk0x00 != 0) {
						cMemManager::GetInstance()->Free(m_shadow->m_unk0x00);
					}

					if (m_shadow->m_unk0x04 != 0) {
						cMemManager::GetInstance()->Free(m_shadow->m_unk0x04);
					}
				}
			}

			if ((m_shadow->m_unk0x2c & (1 << m_shadow->m_unk0x34)) != 0) {
				g_renderer->FUN_004c0ee0(m_shadow->m_unk0x28, 1);
			}

			if (m_shadow->m_unk0x34 == 0) {
				delete m_shadow;
				m_shadow = 0;
			}
		}

		g_renderer->FUN_004be860();
	}
}

// Makes this shadow data a user of the other model's: the counts and the texture are copied, the
// edge and face lists are duplicated.
// FUNCTION: LEGORACERS2 0x4c6d60
cUnk0x38* cUnk0x38::FUN_004c6d60(cUnk0x38* p_other)
{
	m_unk0x08 = p_other->m_unk0x08;
	m_unk0x0c = p_other->m_unk0x0c;
	m_unk0x10 = p_other->m_unk0x10;
	m_unk0x28 = p_other->m_unk0x28;
	m_unk0x2c = 0;
	m_unk0x30 = 0;
	m_unk0x34 = 0;
	if (p_other->m_unk0x28 != -1) {
		g_renderer->FUN_004c0ec0(m_unk0x28);
		m_unk0x2c |= 1 << m_unk0x34;
	}

	if (p_other->m_unk0x04 != 0) {
		m_unk0x04 = (char*) cMemManager::GetInstance()->Alloc(m_unk0x0c * 12, "Shadow face info");
		m_unk0x00 = (char*) cMemManager::GetInstance()->Alloc(m_unk0x08 * 0x24, "Shadow edge info");
		FUN_inline_Memcpy(m_unk0x00, p_other->m_unk0x00, m_unk0x08 * 0x24);
		FUN_inline_Memcpy(m_unk0x04, p_other->m_unk0x04, m_unk0x0c * 12);
		m_unk0x30 |= 1 << m_unk0x34;
	}

	m_unk0x34++;
	return this;
}

// Reads the "SHA0" chunk of a model file: the face normals and the edges. Any other chunk is
// skipped.
// FUNCTION: LEGORACERS2 0x4c6e80
void cModel::FUN_004c6e80(cFile* p_file, int p_tag, unsigned int p_size)
{
	if (p_tag == 0x30414853) {
		if (g_renderer->VTable0x190() == 1) {
			g_renderer->FUN_004be650();
			m_shadow = new cUnk0x38;
			p_file->FUN_004a2290(&m_shadow->m_unk0x0c, 4, 1);
			m_shadow->m_unk0x04 = (char*) cMemManager::GetInstance()->Alloc(m_shadow->m_unk0x0c * 12, "Shadow face info");
			p_file->FUN_004a2290(m_shadow->m_unk0x04, m_shadow->m_unk0x0c * 12, 1);
			p_file->FUN_004a2290(&m_shadow->m_unk0x08, 4, 1);
			m_shadow->m_unk0x00 = (char*) cMemManager::GetInstance()->Alloc(m_shadow->m_unk0x08 * 0x24, "Shadow edge info");
			p_file->FUN_004a2290(m_shadow->m_unk0x00, m_shadow->m_unk0x08 * 0x24, 1);
			m_shadow->m_unk0x30 |= 1 << m_shadow->m_unk0x34;
			m_shadow->m_unk0x34++;
			m_unk0x04 = 1;
			return;
		}

		p_file->FUN_004a22e0(p_size);
	}
}

// Draws the shadow an instance throws on the objects around it (the renderer's list): the shadow
// quad is projected onto each object's mesh, darker the closer the object is below the instance.
// FUNCTION: LEGORACERS2 0x4c6fe0
void cUnk0x549dfcView::FUN_004c6fe0(cUnk0x48* p_inst)
{
	unsigned int colour = 0xa0a0a0a0;
	sVec3 ox;
	ox.m_x = 0;
	ox.m_y = 0;
	ox.m_z = 0;
	cUnk0x38* shadow = p_inst->m_unk0x08->m_shadow;
	if (shadow->m_unk0x10 != 0 && m_unk0x4c0 >= 1) {
		int texture = shadow->m_unk0x28;
		if (texture == -1) {
			texture = m_unk0x4bc;
		}

		m_unk0x4b4->m_layers.m_layers[0].m_unk0x04.m_unk0x00 = (short) texture;
		cVertexBufferView* vb = m_unk0x4b4->m_unk0x0c;
		cIndexBufferView* ib = m_unk0x4b4->m_unk0x10;
		sMatrix33 matrix;
		matrix.FUN_004a4d30(&p_inst->m_rot);
		float upX = matrix.FUN_inline_Get(1);
		float upY = matrix.FUN_inline_Get(4);
		float upZ = matrix.FUN_inline_Get(7);
		sVec3 pos = p_inst->m_pos;
		if (upY >= g_unk0x52f408) {
			float strength = ((upY - g_unk0x52f408) + (upY - g_unk0x52f408)) * (g_unk0x52f2d0 - p_inst->m_fade);
			unsigned int alpha = FUN_inline_FloatToInt(strength * g_unk0x52f89c);
			if (alpha & 0x80000000) {
				alpha = 0;
			}
			else if (alpha > 0xff) {
				alpha = 0xff;
			}

			FUN_inline_ScaleColour((unsigned char*) &colour, alpha);
			sVec3 fwd;
			fwd.m_x = matrix.FUN_inline_Get(2);
			fwd.m_y = 0;
			fwd.m_z = matrix.FUN_inline_Get(8);
			fwd.FUN_004a4c80();
			sVec3 side;
			side.m_x = g_unk0x52f2f0 - fwd.m_z;
			side.m_y = 0;
			side.m_z = fwd.m_x - g_unk0x52f2f0;
			sVec3 corners[4];
			shadow->FUN_004c7740(corners);
			float invWidth = g_unk0x52f2d0 / (shadow->m_unk0x14 + shadow->m_unk0x14);
			float invDepth = g_unk0x52f2d0 / (shadow->m_unk0x18 + shadow->m_unk0x18);
			for (int c = 0; c < 4; c++) {
				ox.m_x = side.m_x * corners[c].m_x + side.m_y * corners[c].m_y + side.m_z * corners[c].m_z;
				ox.m_z = fwd.m_x * corners[c].m_x + fwd.m_z * corners[c].m_z + fwd.m_y * corners[c].m_y;
				corners[c].m_x = ox.m_x;
				corners[c].m_y = ox.m_y;
				corners[c].m_z = ox.m_z;
				corners[c].m_x = pos.m_x + corners[c].m_x;
				corners[c].m_y = pos.m_y + corners[c].m_y;
				corners[c].m_z = pos.m_z + corners[c].m_z;
			}

			cModel* model = p_inst->m_unk0x08;
			float topY;
			float botY;
			if (model->m_bounds != 0) {
				topY = model->m_bounds->m_corners[0].m_y + pos.m_y;
				botY = model->m_bounds->m_corners[1].m_y + pos.m_y;
			}
			else {
				topY = model->m_radius + pos.m_y;
				botY = pos.m_y - model->m_radius;
			}

			ox.m_x = 0;
			ox.m_y = 0;
			ox.m_z = 0;
			sVec3 q = ox;
			vb->VTable0x1c(1);
			ib->VTable0x10(1);
			sSimpleList* list = m_unk0x4c4;
			int index = 0;
			if (list->m_count > 0) {
				do {
					cObject* object = *(cObject**) (list->m_elemSize * index + list->m_data);
					ox = *object->m_unk0x54->VTable0x14();
					sMatrix33 objectMatrix = *object->m_unk0x54->VTable0x18();
					m_unk0x4b4->m_unk0x00 = 0;
					if (vb->VTable0x04(0, 0, 0, 0) == 1) {
						if (ib->VTable0x04(0, 0, 1) == 1) {
							VTable0xfc(object, &q, corners, 4, m_unk0x4b4, 0);
							int n = (unsigned short) m_unk0x4b4->m_unk0x02;
							q.FUN_004a4e00(objectMatrix);
							q.m_x = ox.m_x + q.m_x;
							q.m_y = ox.m_y + q.m_y;
							q.m_z = q.m_z + ox.m_z;
							ox.m_x = ox.m_x - pos.m_x;
							ox.m_y = ox.m_y - pos.m_y;
							ox.m_z = ox.m_z - pos.m_z;
							if (n > 0 && topY > q.m_y) {
								float depth = botY - q.m_y;
								if (depth < g_unk0x52f2f0) {
									depth = g_unk0x52f2f0;
								}
								else if (depth > g_unk0x52f3e4) {
									depth = g_unk0x52f3e4;
								}

								unsigned int colour2 = colour;
								unsigned int alpha2 = FUN_inline_FloatToInt((g_unk0x52f2d0 - depth * 0.1f) * strength * g_unk0x52f89c);
								if (alpha2 & 0x80000000) {
									alpha2 = 0;
								}
								else if (alpha2 > 0xff) {
									alpha2 = 0xff;
								}

								FUN_inline_ScaleColour((unsigned char*) &colour2, alpha2);
								vb->VTable0x4c(0);
								do {
									sVec3 r = *vb->VTable0x58();
									r.FUN_004a4e00(objectMatrix);
									r.m_x = r.m_x + ox.m_x;
									r.m_y = r.m_y + ox.m_y;
									r.m_z = r.m_z + ox.m_z;
									float uv[2];
									uv[0] = (r.m_x * side.m_x + r.m_z * side.m_z + r.m_y * side.m_y) * invWidth + g_unk0x52f408;
									uv[1] = (r.m_y * fwd.m_y + r.m_x * fwd.m_x + r.m_z * fwd.m_z) * invDepth + g_unk0x52f408;
									vb->VTable0x90(0, uv);
									vb->VTable0x88((unsigned char*) &colour2);
									vb->VTable0x50();
									n--;
								} while (n != 0);
							}
							else {
								m_unk0x4b4->m_unk0x00 = 0;
							}

							ib->VTable0x08(1, 0);
						}

						vb->VTable0x08(1);
					}

					if ((unsigned short) m_unk0x4b4->m_unk0x00 > 0) {
						sVec3* objectPos = object->m_unk0x54->VTable0x14();
						sMatrix33* objectMat = object->m_unk0x54->VTable0x18();
						VTable0x30(objectMat, objectPos);
						VTable0x4c(m_unk0x4b4);
					}

					list = m_unk0x4c4;
					index++;
				} while (index < list->m_count);
			}

			ib->VTable0x10(0);
			vb->VTable0x1c(0);
		}
	}
}

// Fits the projected shadow to the model's bounding box: the centre of the box in x and z, the
// half extents scaled by the two factors.
// FUNCTION: LEGORACERS2 0x4c75d0
void cUnk0x38::FUN_004c75d0(sModelBounds* p_bounds, float p_a, float p_b)
{
	float minX = 2147483648.0f;
	float minY = 2147483648.0f;
	float minZ = 2147483648.0f;
	float maxX = -2147483648.0f;
	float maxY = -2147483648.0f;
	float maxZ = g_unk0x535460;
	sVec3* corner = p_bounds->m_corners;
	for (int i = 8; i != 0; i--) {
		if (minX > corner->m_x) {
			minX = corner->m_x;
		}

		if (minY > corner->m_y) {
			minY = corner->m_y;
		}

		if (minZ > corner->m_z) {
			minZ = corner->m_z;
		}

		if (maxX < corner->m_x) {
			maxX = corner->m_x;
		}

		if (maxY < corner->m_y) {
			maxY = corner->m_y;
		}

		if (maxZ < corner->m_z) {
			maxZ = corner->m_z;
		}

		corner++;
	}

	float halfX = (maxX - minX) * g_unk0x52f408;
	float halfZ = (maxZ - minZ) * g_unk0x52f408;
	sVec3 centre;
	centre.m_x = halfX + minX;
	centre.m_y = 0;
	centre.m_z = halfZ + minZ;
	*(sVec3*) &m_unk0x1c = centre;
	m_unk0x14 = halfX * p_a;
	m_unk0x18 = halfZ * p_b;
}

// FUNCTION: LEGORACERS2 0x4c7700
void cUnk0x38::FUN_004c7700()
{
	sVec3 zero;
	zero.m_x = 0;
	zero.m_y = 0;
	zero.m_z = 0;
	*(sVec3*) &m_unk0x1c = zero;
}

// The four corners of the projected shadow quad, in a strip order, around the centre (x and z) with
// the half extents m_unk0x14 / m_unk0x18.
// FUNCTION: LEGORACERS2 0x4c7740
void cUnk0x38::FUN_004c7740(sVec3* p_out)
{
	p_out[0].m_x = *(float*) &m_unk0x1c - m_unk0x14;
	p_out[0].m_y = 0;
	p_out[0].m_z = m_unk0x18 + *(float*) &m_unk0x24;
	p_out[1].m_x = m_unk0x14 + *(float*) &m_unk0x1c;
	p_out[1].m_y = 0;
	p_out[1].m_z = m_unk0x18 + *(float*) &m_unk0x24;
	p_out[2].m_x = *(float*) &m_unk0x1c - m_unk0x14;
	p_out[2].m_y = 0;
	p_out[2].m_z = *(float*) &m_unk0x24 - m_unk0x18;
	p_out[3].m_x = m_unk0x14 + *(float*) &m_unk0x1c;
	p_out[3].m_y = 0;
	p_out[3].m_z = *(float*) &m_unk0x24 - m_unk0x18;
}
