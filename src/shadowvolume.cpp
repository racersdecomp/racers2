#include "speedconv.h"
#include "model.h"

#include "engineconsts.h"
#include "maths.h"
#include "memmanager.h"
#include "modelinstance.h"
#include "objectlist.h"
#include "rendergroupcache.h"
#include "stubs.h"

// Shadow code of the models: the unit starts at 0x4c5b90 with the maths.h 2 pi initialiser (the
// DOUBLE_PI at 0x67b638), builds the shadow data of a model from its triangles (0x4c5bb0), draws the
// shadow volume of an instance as extruded silhouette quads (0x4c6980) and the projected shadow
// onto the objects around it (0x4c6fe0).

// A triangle of the shadow model; the normal is the cross product of two of its sides.
// SIZE 0x18
struct sShadowFace {
	int m_flag;       // 0x00 1 = used
	short m_idx[3];   // 0x04 vertex indices
	Vector m_normal;   // 0x0c (0x0a: alignment)
};

// An edge shared by up to 8 faces while the model is processed (the temp buffer).
// SIZE 0x3c
struct sShadowEdge {
	unsigned short m_v[2]; // 0x00 the two vertex indices
	short m_faces[16]; // 0x04 (8 used)
	short m_flips[8];  // 0x24 1 = the face uses the edge in the opposite direction
	int m_pad;         // 0x34
	int m_count;       // 0x38 number of faces
};

// The edge as the shadow data keeps it (sShadowInfo::m_unk0x00).
// SIZE 0x24
struct sShadowOutEdge {
	Vector m_v[2];   // 0x00 the two end points
	short m_flip[2]; // 0x18 which end point comes first for each face
	short m_face[2]; // 0x1c the faces
	int m_count;     // 0x20 number of faces (1 or 2)
};

inline cRenderGroup* FUN_inline_GroupMeshes(cModel* p_model, int p_type)
{
	sModelGroup* group = p_model->FUN_inline_FindGroup(p_type);
	if (group != 0) {
		return group->m_meshes;
	}
	return 0;
}

inline int FUN_inline_GroupCount(cModel* p_model, int p_type)
{
	sModelGroup* group = p_model->FUN_inline_FindGroup(p_type);
	return group != 0 ? group->m_numMeshes : 0;
}

// The absolute value through a copy of the bits (model.h FUN_inline_Abs masks in place).
inline float FUN_inline_AbsCopy(float p_x)
{
	unsigned int bits = *(unsigned int*) &p_x & 0x7fffffff;
	return *(float*) &bits;
}

// Whether two points coincide (each component within 0.0001).
inline int FUN_inline_VecNear(const Vector& p_a, const Vector& p_b)
{
	return FUN_inline_AbsCopy(p_a.m_x - p_b.m_x) <= 0.0001f && FUN_inline_AbsCopy(p_a.m_y - p_b.m_y) <= 0.0001f
		&& FUN_inline_AbsCopy(p_a.m_z - p_b.m_z) <= 0.0001f;
}

// Builds the shadow data of the model (the edge list with the face normals) from the triangles of
// its group 2 (or 1), or only counts a user when the model already has it. p_texture is the
// shadow texture name (a char*), 0 = the renderer's default shadow texture.
// FUNCTION: LEGORACERS2 0x4c5bb0
void cModel::ProduceShadowInfo(int p_enable, int p_texture)
{
	int retry = 0;
	int type = 2;
	int i;
	int j;
	int k;
	int numFaces;
	int numVerts;
	int numEdges;
	int vbase;
	int meshIndex;
	Vector* v0;
	Vector* v1;
	Vector* v2;
	int n;
	int t;

	g_renderer->InitialiseProjectedShadows();
	if (m_shadow == 0) {
		m_shadow = new sShadowInfo;
	}

	int user = m_shadow->m_unk0x34++;
	if (p_texture != 0) {
		m_shadow->m_unk0x28 = g_renderer->LoadTexture((const char*) p_texture, 0, -1, 1, 1);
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

		for (i = 0, numFaces = 0; i < FUN_inline_GroupCount(this, type); i++) {
			numFaces += (unsigned short) FUN_inline_GroupMeshes(this, type)[i].m_unk0x00;
		}

		if (numFaces > 1000) {
			return;
		}

		sShadowFace* faces = (sShadowFace*) cMemorySystem::GetMemorySys()->GetMemoryHigh(24000, "Temp shadow faces");
		sShadowEdge* edges = (sShadowEdge*) cMemorySystem::GetMemorySys()->GetMemoryHigh(180000, "Temp shadow edges");
		Vector* vectors = (Vector*) cMemorySystem::GetMemorySys()->GetMemoryHigh(36000, "Temp shadow vectors");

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
							for (n = 0; n < vcount; n++) {
								vectors[numVerts] = *vb->VTable0x58();
								numVerts++;
								vb->VTable0x50();
							}
						}

						vb->VTable0x08(0);
					}

					int locked = ib->VTable0x04(0, ib->m_unk0x14 - ib->m_unk0x10, 0);
					if (locked == 1) {
						if (numTris > 0) {
							for (t = 0; t < numTris; t++) {
								sShadowFace* face = &faces[numFaces];
								face->m_idx[0] = ib->m_unk0x10[t * 3] + vbase;
								face->m_idx[1] = ib->m_unk0x10[t * 3 + 1] + vbase;
								face->m_idx[2] = ib->m_unk0x10[t * 3 + 2] + vbase;
								v0 = &vectors[(int) face->m_idx[0]];
								v1 = &vectors[(int) face->m_idx[1]];
								v2 = &vectors[(int) face->m_idx[2]];
								Vector a = *v0;
								a -= *v1;
								Vector b = *v1;
								b -= *v2;
								face->m_normal.FUN_inline_Cross(a, b);
								face->m_normal.Normalise();
								face->m_flag = 1;
								numFaces++;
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
						if (FUN_inline_VecNear(vectors[j], vectors[i])) {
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
			for (i = 0; i < numFaces; i++) {
				if (faces[i].m_flag != 0) {
					for (j = i + 1; j < numFaces; j++) {
						if (faces[j].m_flag != 0) {
							int a;
							int b = 0;
							for (a = 0; a < 3; a++) {
								for (b = 0; b < 3; b++) {
									if (faces[i].m_idx[a] == faces[j].m_idx[b]) {
										break;
									}
								}

								if (b == 3) {
									break;
								}
							}

							if (a == 3) {
								v1 = &faces[i].m_normal;
								v2 = &faces[j].m_normal;
								if (v1->FUN_inline_Dot(*v2) > 0.0f) {
									faces[j].m_flag = 0;
								}
							}
						}
					}
				}
			}

			// Collect the edges: one entry per vertex pair with the faces that use it.
			for (i = 0; i < numFaces; i++) {
				if (faces[i].m_flag != 0) {
					for (int c = 0; c < 3; c++) {
						int next = (c + 1) % 3;
						for (j = 0; j < numEdges; j++) {
							if (((edges[j].m_v[0] == faces[i].m_idx[c] && edges[j].m_v[1] == faces[i].m_idx[next])
									|| (edges[j].m_v[0] == faces[i].m_idx[next] && edges[j].m_v[1] == faces[i].m_idx[c]))
								&& edges[j].m_count < 8) {
								edges[j].m_flips[edges[j].m_count] = edges[j].m_v[0] != faces[i].m_idx[c];
								edges[j].m_faces[edges[j].m_count] = (short) i;
								edges[j].m_count++;
								break;
							}
						}

						if (j == numEdges) {
							edges[numEdges].m_flips[0] = 0;
							edges[numEdges].m_v[0] = faces[i].m_idx[c];
							edges[numEdges++].m_v[1] = faces[i].m_idx[next];
							edges[numEdges - 1].m_faces[0] = (short) i;
							edges[numEdges - 1].m_count = 1;
						}
					}
				}
			}

			// An edge with more than two faces (a mesh that is not closed the usual way): redo
			// the whole pass once without welding the vertices.
			if (retry == 0) {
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
			for (k = 1; k < edges[i].m_count; k++) {
				if (!FUN_inline_VecNear(faces[edges[i].m_faces[k]].m_normal, faces[edges[i].m_faces[0]].m_normal)) {
					break;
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
				retry = 0;
				for (j = 0; j < numEdges; j++) {
					for (k = 0; k < edges[j].m_count; k++) {
						if (edges[j].m_faces[k] == i) {
							retry = 1;
						}
					}
				}

				if (retry == 1) {
					int index;
					for (j = 0; j < kept; j++) {
						if (i != j && FUN_inline_VecNear(faces[j].m_normal, faces[i].m_normal)) {
							break;
						}
					}

					if (j >= kept) {
						faces[kept] = faces[i];
						index = kept;
						kept++;
					}
					else {
						index = j;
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
		retry = 0;
		for (i = 0; i < numEdges; i++) {
			if (edges[i].m_count > 2) {
				retry += edges[i].m_count;
			}
			else {
				retry++;
			}
		}

		m_shadow->m_unk0x04 = (char*) cMemorySystem::GetMemorySys()->GetMemory(kept * 12, "Shadow face info");
		Vector* outFace = (Vector*) m_shadow->m_unk0x04;
		m_shadow->m_unk0x00 = (char*) cMemorySystem::GetMemorySys()->GetMemory(retry * 0x24, "Shadow edge info");
		sShadowOutEdge* out = (sShadowOutEdge*) m_shadow->m_unk0x00;
		m_shadow->m_unk0x08 = retry;
		m_shadow->m_unk0x0c = kept;
		for (i = 0; i < kept; i++) {
			*outFace = faces[i].m_normal;
			outFace++;
		}

		for (i = 0; i < numEdges; i++) {
			if (edges[i].m_count > 2) {
				for (k = 0; k < edges[i].m_count; k++) {
					for (j = 0; j < 2; j++) {
						out->m_v[j] = vectors[edges[i].m_v[j]];
					}

					out->m_face[0] = edges[i].m_faces[k];
					out->m_flip[0] = edges[i].m_flips[k];
					out->m_count = 1;
					out++;
				}
			}
			else {
				for (j = 0; j < 2; j++) {
					out->m_v[j] = vectors[edges[i].m_v[j]];
				}

				for (k = 0; k < edges[i].m_count; k++) {
					out->m_face[k] = edges[i].m_faces[k];
					out->m_flip[k] = edges[i].m_flips[k];
				}

				out->m_count = edges[i].m_count;
				out++;
			}
		}

		cMemorySystem::GetMemorySys()->Free(vectors);
		cMemorySystem::GetMemorySys()->Free(edges);
		cMemorySystem::GetMemorySys()->Free(faces);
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
void cModel::BuildShadowVolume(cRenderObject* p_inst)
{
	Matrix matrix;
	Quaternion* rot = &p_inst->m_rot;
	matrix.FUN_004a4d30(rot);
	Vector light = *(Vector*) &p_inst->m_unk0xd8;
	if (g_renderer->VTable0x190() != 0 && (m_shadow != 0 ? m_shadow->m_unk0x04 != 0 : 0) && m_shadow->m_unk0x10 != 0) {
		Matrix transposed;
		transposed.Transpose(matrix);
		light.FUN_004a4e00(transposed);
		Vector ext = light;
		ext *= 50.0f;

		float* dots = g_unk0x67a698;
		int n = m_shadow->m_unk0x0c;
		Vector* face = (Vector*) m_shadow->m_unk0x04;
		for (; n > 0; n--) {
			float z = light.m_z * face->m_z;
			*dots = light.m_y * face->m_y + z + light.m_x * face->m_x;
			face++;
			dots++;
		}

		sShadowOutEdge* end = (sShadowOutEdge*) m_shadow->m_unk0x00 + m_shadow->m_unk0x08;
		cVertexBufferView* vb = g_renderer->VTable0x158();
		int count = 0;
		if (vb != 0 && vb->VTable0x04(0, 0, 1, 1) == 1) {
			char* dst = vb->VTable0x38(0) + vb->VTable0x3c();
			int stride = vb->VTable0x2c();
			vb->VTable0x4c(0);
			int selected;
			for (sShadowOutEdge* edge = (sShadowOutEdge*) m_shadow->m_unk0x00; edge < end; edge++) {
				int front = 0;
				if ((*(unsigned int*) &g_unk0x67a698[edge->m_face[0]] & 0x80000000) == 0) {
					front = 1;
					selected = edge->m_flip[0];
				}

				if (edge->m_count == 2 && (*(unsigned int*) &g_unk0x67a698[edge->m_face[1]] & 0x80000000) == 0) {
					if (front != 0) {
						continue;
					}

					selected = edge->m_flip[1];
				}
				else if (front != 1) {
					continue;
				}

				Vector* p0 = &edge->m_v[selected];
				Vector* p1 = &edge->m_v[1 - selected];
				Vector q0;
				Vector q1;
				float qx = ext.m_x + p0->m_x;
				float qy = ext.m_y + p0->m_y;
				float qz = ext.m_z + p0->m_z;
				float r1x = ext.m_x + p1->m_x;
				float r1y = ext.m_y + p1->m_y;
				float r1z = ext.m_z + p1->m_z;
				q0.m_x = qx;
				q0.m_y = qy;
				q0.m_z = qz;
				q1.m_x = r1x;
				q1.m_y = r1y;
				q1.m_z = r1z;
				*(Vector*) dst = *p0;
				dst += stride;
				*(Vector*) dst = *p1;
				dst += stride;
				*(Vector*) dst = q0;
				dst += stride;
				*(Vector*) dst = q1;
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
void cModel::DeleteShadowInfo()
{
	if (m_shadow != 0) {
		m_shadow->m_unk0x34--;
		if (m_shadow->m_unk0x34 <= 0x1f) {
			unsigned int bit = 1 << m_shadow->m_unk0x34;
			if ((bit & m_shadow->m_unk0x30) != 0) {
				m_shadow->m_unk0x30 &= ~bit;
				if (m_shadow->m_unk0x30 == 0) {
					if (m_shadow->m_unk0x00 != 0) {
						cMemorySystem* mm = cMemorySystem::GetMemorySys();
						mm->Free(m_shadow->m_unk0x00);
					}

					if (m_shadow->m_unk0x04 != 0) {
						cMemorySystem* mm = cMemorySystem::GetMemorySys();
						mm->Free(m_shadow->m_unk0x04);
					}
				}
			}

			if ((m_shadow->m_unk0x2c & (1 << m_shadow->m_unk0x34)) != 0) {
				g_renderer->UnloadTexture(m_shadow->m_unk0x28, 1);
			}

			if (m_shadow->m_unk0x34 == 0) {
				delete m_shadow;
				m_shadow = 0;
			}
		}

		g_renderer->ShutdownProjectedShadows();
	}
}

// Makes this shadow data a user of the other model's: the counts and the texture are copied, the
// edge and face lists are duplicated.
// FUNCTION: LEGORACERS2 0x4c6d60
sShadowInfo* sShadowInfo::FUN_004c6d60(sShadowInfo* p_other)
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
		cMemorySystem* faces = cMemorySystem::GetMemorySys();
		m_unk0x04 = (char*) faces->GetMemory(m_unk0x0c * 12, "Shadow face info");
		cMemorySystem* edges = cMemorySystem::GetMemorySys();
		m_unk0x00 = (char*) edges->GetMemory(m_unk0x08 * 0x24, "Shadow edge info");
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
void cModel::ReadShadowInfo(cFile* p_file, int p_tag, unsigned int p_size)
{
	if (p_tag == 0x30414853) {
		if (g_renderer->VTable0x190() == 1) {
			g_renderer->InitialiseProjectedShadows();
			m_shadow = new sShadowInfo;
			p_file->FUN_004a2290(&m_shadow->m_unk0x0c, 4, 1);
			cMemorySystem* mm = cMemorySystem::GetMemorySys();
			m_shadow->m_unk0x04 = (char*) mm->GetMemory(m_shadow->m_unk0x0c * 12, "Shadow face info");
			p_file->FUN_004a2290(m_shadow->m_unk0x04, m_shadow->m_unk0x0c * 12, 1);
			p_file->FUN_004a2290(&m_shadow->m_unk0x08, 4, 1);
			mm = cMemorySystem::GetMemorySys();
			m_shadow->m_unk0x00 = (char*) mm->GetMemory(m_shadow->m_unk0x08 * 0x24, "Shadow edge info");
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
void cRenderer::RenderShadowTexture(cRenderObject* p_inst)
{
	unsigned int colour = 0xa0a0a0a0;
	Vector ox;
	Vector flat;
	unsigned int colour2;
	Vector fwd;
	Vector q;
	Vector r;
	flat.m_x = 0;
	flat.m_y = 0;
	flat.m_z = 0;
	sShadowInfo* shadow = p_inst->m_unk0x08->m_shadow;
	if (shadow->m_unk0x10 != 0 && m_unk0x4c0 >= 1) {
		int texture = shadow->m_unk0x28;
		if (texture == -1) {
			texture = m_unk0x4bc;
		}

		ShadowMaterialIndex->m_layers.m_layers[0].m_unk0x04.m_unk0x00 = (short) texture;
		cVertexBufferView* vb = ShadowMaterialIndex->m_unk0x0c;
		cIndexBufferView* ib = ShadowMaterialIndex->m_unk0x10;
		float uv[2];
		Matrix matrix;
		Matrix objectMatrix;
		matrix.FUN_004a4d30(&p_inst->m_rot);
		Vector up;
		up.FUN_inline_Set(matrix.FUN_inline_Get(1), matrix.FUN_inline_Get(4), matrix.FUN_inline_Get(7));
		Vector pos = p_inst->m_pos;
		float upY;
		// XR2: assigned inside the test (the original compares a copy: fld st(0); fcomp)
		// match-only: the dot named first (ilsolve E3 callname); with the fade named (dvx1: natural form of x87f's
		// FOLD-LATE read-back, orig `fld [fade]; fsubr 1.0`) (inventory)
		float dot = up.FUN_inline_Dot(sVec3C(0.0f, 1.0f, 0.0f));
		if ((upY = dot) >= 0.5f) {
			float fade = p_inst->m_fade;
			float strength = (1.0f - fade) * ((upY - 0.5f) * 2.0f);
			unsigned int alpha = FUN_inline_FloatToInt(strength * 255.0f);
			if (alpha & 0x80000000) {
				alpha = 0;
			}
			else if (alpha > 0xff) {
				alpha = 0xff;
			}

			FUN_inline_ScaleColour((unsigned char*) &colour, alpha);
			fwd.m_x = matrix.FUN_inline_Get(2);
			fwd.m_y = 0;
			fwd.m_z = matrix.FUN_inline_Get(8);
			fwd.Normalise();
			Vector side;
			side.FUN_inline_Cross(fwd, FUN_inline_Vec3(0.0f, 1.0f, 0.0f));
			Vector corners[4];
			shadow->GetCorners(corners);
			up.m_x = 1.0f / (shadow->m_unk0x14 + shadow->m_unk0x14); // match-only: the orig reuses up's slots
			up.m_z = 1.0f / (shadow->m_unk0x18 + shadow->m_unk0x18);
			for (int c = 0; c < 4; c++) {
				Vector* corner = &corners[c];
				// match-only: same value as (x + y) + z and same code here; this spelling makes the uv[0] sum
				// below reload r.m_z as the original does (inventory)
				flat.m_x = side.m_z * corner->m_z + (side.m_y * corner->m_y + side.m_x * corner->m_x);
				flat.m_z = (fwd.m_x * corner->m_x + fwd.m_z * corner->m_z) + fwd.m_y * corner->m_y;
				*corner = flat;
				corner->m_x = pos.m_x + corner->m_x;
				corner->m_y = pos.m_y + corner->m_y;
				corner->m_z = pos.m_z + corner->m_z;
			}

			cModel* model = p_inst->m_unk0x08;
			float topY;
			float botY;
			if (model->m_bounds != 0) {
				float y0 = model->m_bounds->m_corners[0].m_y;
				topY = y0 + pos.m_y;
				float y1 = model->m_bounds->m_corners[1].m_y;
				botY = y1 + pos.m_y;
			}
			else {
				float radius = model->m_radius;
				topY = radius + pos.m_y;
				radius = model->m_radius;
				botY = pos.m_y - radius;
			}

			ox.FUN_inline_Set(0, 0, 0);
			q = ox;
			vb->VTable0x1c(1);
			ib->VTable0x10(1);
			sSimpleList* list = m_unk0x4c4;
			int index = 0;
			if (list->m_count > 0) {
				do {
					cObject* object = *(cObject**) (list->m_elemSize * index + list->m_data);
					Vector* ilp = object->m_unk0x54->GetPos();
					ox = *ilp;
					objectMatrix = *object->m_unk0x54->GetMatrix();
					ShadowMaterialIndex->m_unk0x00 = 0;
					if (vb->VTable0x04(0, 0, 0, 0) == 1) {
						if (ib->VTable0x04(0, 0, 1) == 1) {
							VTable0xfc(object, &q, corners, 4, ShadowMaterialIndex, 0);
							int n = (unsigned short) ShadowMaterialIndex->m_unk0x02;
							q.FUN_004a4e00(objectMatrix);
							// X87-FIRST-REF (xfr1): q and ox are first plainly referenced here (the corner loop
							// uses its own `flat`, ox is zeroed through Set), left operand numbered first; the
							// later-numbered piece loads first: ox for x / y, q for z as in the original
							q.m_x = q.m_x + ox.m_x;
							q.m_y = q.m_y + ox.m_y;
							q.m_z = ox.m_z + q.m_z;
							ox.m_x = ox.m_x - pos.m_x;
							ox.m_y = ox.m_y - pos.m_y;
							ox.m_z = ox.m_z - pos.m_z;
							if (n > 0 && topY > q.m_y) {
								float depth = botY - q.m_y;
								if (depth < 0.0f) {
									depth = 0.0f;
								}
								else if (depth > 10.0f) {
									depth = 10.0f;
								}

								colour2 = colour;
								unsigned int alpha2 = FUN_inline_FloatToInt((1.0f - depth * 0.1f) * strength * 255.0f);
								if (alpha2 & 0x80000000) {
									alpha2 = 0;
								}
								else if (alpha2 > 0xff) {
									alpha2 = 0xff;
								}

								FUN_inline_ScaleColour((unsigned char*) &colour2, alpha2);
								vb->VTable0x4c(0);
								do {
									r = *vb->VTable0x58();
									r.FUN_004a4e00(objectMatrix);
									r.m_x = r.m_x + ox.m_x;
									r.m_y = r.m_y + ox.m_y;
									r.m_z = r.m_z + ox.m_z;
									uv[0] = ((r.m_x * side.m_x + r.m_z * side.m_z) + r.m_y * side.m_y) * up.m_x + 0.5f;
									uv[1] = ((r.m_y * fwd.m_y + r.m_x * fwd.m_x) + r.m_z * fwd.m_z) * up.m_z + 0.5f;
									vb->VTable0x90(0, uv);
									vb->VTable0x88((unsigned char*) &colour2);
									vb->VTable0x50();
									n--;
								} while (n != 0);
							}
							else {
								ShadowMaterialIndex->m_unk0x00 = 0;
							}

							ib->VTable0x08(1, 0);
						}

						vb->VTable0x08(1);
					}

					if ((unsigned short) ShadowMaterialIndex->m_unk0x00 > 0) {
						Vector* objectPos = object->m_unk0x54->GetPos();
						Matrix* objectMat = object->m_unk0x54->GetMatrix();
						VTable0x30(objectMat, objectPos);
						VTable0x4c(ShadowMaterialIndex);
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
void sShadowInfo::SetDimensions(sModelBounds* p_bounds, float p_a, float p_b)
{
	Vector min;
	min.m_x = 2147483648.0f;
	min.m_y = 2147483648.0f;
	min.m_z = 2147483648.0f;
	Vector max;
	max.m_x = -2147483648.0f;
	max.m_y = -2147483648.0f;
	max.m_z = -2147483648.0f;
	Vector* corner = p_bounds->m_corners;
	for (int i = 8; i != 0; i--) {
		if (min.m_x > corner->m_x) {
			min.m_x = corner->m_x;
		}

		if (min.m_y > corner->m_y) {
			min.m_y = corner->m_y;
		}

		if (min.m_z > corner->m_z) {
			min.m_z = corner->m_z;
		}

		if (max.m_x < corner->m_x) {
			max.m_x = corner->m_x;
		}

		if (max.m_y < corner->m_y) {
			max.m_y = corner->m_y;
		}

		if (max.m_z < corner->m_z) {
			max.m_z = corner->m_z;
		}

		corner++;
	}

	// Width and length hold the half extents until they are scaled (PS2 store order).
	m_unk0x14 = (max.m_x - min.m_x) * 0.5f;
	m_unk0x18 = (max.m_z - min.m_z) * 0.5f;
	*(Vector*) &m_unk0x1c = FUN_inline_Vec3(m_unk0x14 + min.m_x, 0, m_unk0x18 + min.m_z);
	m_unk0x14 *= p_a;
	m_unk0x18 *= p_b;
}

// FUNCTION: LEGORACERS2 0x4c7700
void sShadowInfo::SetNoOffset()
{
	Vector zero;
	zero.m_x = 0;
	zero.m_y = 0;
	zero.m_z = 0;
	*(Vector*) &m_unk0x1c = zero;
}

// The four corners of the projected shadow quad, in a strip order, around the centre (x and z) with
// the half extents m_unk0x14 / m_unk0x18.
// FUNCTION: LEGORACERS2 0x4c7740
void sShadowInfo::GetCorners(Vector* p_out)
{
	Vector* p = p_out;
	p->m_x = *(float*) &m_unk0x1c - m_unk0x14;
	p->m_y = 0;
	p->m_z = m_unk0x18 + *(float*) &m_unk0x24;
	p++;
	p->m_x = m_unk0x14 + *(float*) &m_unk0x1c;
	p->m_y = 0;
	p->m_z = m_unk0x18 + *(float*) &m_unk0x24;
	p++;
	p->m_x = *(float*) &m_unk0x1c - m_unk0x14;
	p->m_y = 0;
	p->m_z = *(float*) &m_unk0x24 - m_unk0x18;
	p++;
	p->m_x = m_unk0x14 + *(float*) &m_unk0x1c;
	p->m_y = 0;
	p->m_z = *(float*) &m_unk0x24 - m_unk0x18;
}
