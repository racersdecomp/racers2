#include "speedconv.h"
#include "uniquebricks.h"
#include "mathmacros.h"

#include "carbuildercollision.h"
#include "file.h"
#include "gmglobals.h"
#include "maths.h"
#include "memmanager.h"
#include "model.h"
#include "unk4337b0.h"

#include <math.h>
#include <string.h>

// Unit 0x404a30 - 0x405f50: the second half of cLegoUniqueBlocks (uniquebricks.cpp is the first): it loads
// the models of the bricks, makes the turned copies and works out each copy's bounding box and its
// offset from the grid. 0x404a20 (jmp thunk) / 0x404a30 is the maths.h 2 pi initialiser (not
// annotated; the DOUBLE_PI copy at 0x553a4c). 0x405f40 onward are the initialisers of the next unit.

// One word per brick: bit 0 = used, bit n = used turned by n quarter turns; 0xf = all.
// GLOBAL: LEGORACERS2 0x553a50
unsigned int g_brickMask[0x200];

// A vector built in place (0x405cf0 zeroes its output through a temporary and copies it).
struct sSeatVec3 : public Vector {
	sSeatVec3(float p_x, float p_y, float p_z)
	{
		m_x = p_x;
		m_y = p_y;
		m_z = p_z;
	}
};

// The variant records of a brick.
static inline sUniqueBrickVariant* FUN_inline_Variants(sUniqueBrick* p_brick)
{
	return (sUniqueBrickVariant*) p_brick->m_unk0x8c;
}

// Loads the models of the bricks that are used (the mask is made from the world's lists and the
// lists of the cLegoUniqueBlocks description), makes the turned copies of the ones that can turn and
// reports the progress. p_turn: make the copies.
// FUNCTION: LEGORACERS2 0x404a40
void cLegoUniqueBlocks::InitialiseUniqueModelBlocks(int p_turn)
{
	float range = FCAST(m_unk0x27a00 - m_unk0x279fc); // match-only DOUBLE-PAREN: macro guess (ilsolve ilm10: +2 op_59 = 100)
	cLoadingScreensManager* progress = 0;
	if (m_unk0x279fc >= 0.0f && m_unk0x27a00 >= 0.0f) {
		progress = g_unk0x5544cc;
	}

	for (int n = 0; n < m_count; n++) {
		g_brickMask[n] = 0;
	}
	FUN_00404e70(m_unk0xe0.m_name, g_brickMask, -1);
	FUN_00404e70(m_unk0x160.m_name, g_brickMask, -1);

	int i;
	if (m_unk0x1ec + m_unk0x1e4 != 0) {
		for (i = 0; i < m_unk0x1ec + m_unk0x1e4; i++) {
			void** list;
			int index;
			if (i < m_unk0x1e4) {
				list = m_unk0x1e0;
				index = i;
			}
			else {
				list = m_unk0x1e8;
				index = i - m_unk0x1e4;
			}
			int* entry = (int*) list[index];
			for (int k = 0; k < entry[0]; k++) {
				int* rec = entry + 0xc + k * 5;
				g_brickMask[rec[0]] |= 1;
				g_brickMask[rec[0]] |= 1 << rec[1];
			}
		}
	}

	int count = m_count;
	m_unk0x27a0c = count;
	float step = 0.8f / (float) count;
	for (i = 0; i < m_count; i++) {
		if (progress) {
			progress->FUN_00502a10((float) (i + 1) * step * range + m_unk0x279fc);
			progress->Update(0);
		}
		sUniqueBrick* brick = &m_bricks[i];

		if (g_brickMask[i] == 0) {
			brick->m_unk0x00 = 0;
			for (int v = 0; v < 4; v++) {
				FUN_inline_Variants(brick)[v].m_model = 0;
			}
			continue;
		}

		int category;
		brick->m_unk0x00 = 1;
		FUN_inline_Variants(brick)[0].m_model = cModel::FUN_004a7d40((const char*) GetName(i, &category), 1, 0, 1);
		brick->m_unk0x84 = i;
		CentreUniqueModel(brick);
		cModel* model = FUN_inline_Variants(brick)[0].m_model;
		for (int v = 1; v < 4; v++) {
			if (p_turn && (g_brickMask[i] & (1 << v)) && category) {
				FUN_inline_Variants(brick)[v].m_min = FUN_inline_Variants(brick)[0].m_min;
				FUN_inline_Variants(brick)[v].m_max = FUN_inline_Variants(brick)[0].m_max;
				cModel* copy = new cModel;
				FUN_inline_Variants(brick)[v].m_model = copy;
				copy->FUN_004a9070(*model);
				RotateUniqueModel(brick, v);
				GridAlignUniqueModel(brick, v);
			}
			else {
				FUN_inline_Variants(brick)[v].m_model = 0;
			}
		}
		GridAlignUniqueModel(brick, 0);
	}

	if (progress) {
		progress->FUN_00502a10(range * 0.9f + m_unk0x279fc);
		progress->Update(0);
	}
	if (m_useCollision) {
		m_collision->ReadBrickCollisionData();
	}
	if (progress) {
		progress->FUN_00502a10(range + m_unk0x279fc);
		progress->Update(0);
	}
}

// Frees the models, last brick and last rotation first.
// FUNCTION: LEGORACERS2 0x404e00
void cLegoUniqueBlocks::ShutDownUniqueModelBlocks()
{
	for (int i = m_count - 1; i >= 0; i--) {
		sUniqueBrick* brick = &m_bricks[i];
		for (int variant = 3; variant >= 0; variant--) {
			cModel* model = FUN_inline_Variants(brick)[variant].m_model;
			if (model) {
				if (variant == 0) {
					ModelTracker.DeleteModel(model);
				}
				else {
					delete model;
				}
			}
		}
	}
}

// Reads a list of brick names and marks the bricks: all rotations in p_mask (when given) and the
// slot's bit in the brick's m_unk0x138.
// FUNCTION: LEGORACERS2 0x404e70
int cLegoUniqueBlocks::FUN_00404e70(const char* p_name, unsigned int* p_mask, int p_slot)
{
	if (*p_name == 0) {
		return 0;
	}

	cFile file(p_name, 0, 0);
	int size = file.FUN_004a22c0();
	char* buffer = (char*) cMemorySystem::GetMemorySys()->GetMemory(size + 0x40, "temp buffer for Unique Blocks mask");
	file.FUN_004a2290(buffer, size, 1);
	file.Size();

	char* end = buffer + size - 1;
	char* cursor = buffer;
	*end = 0;

	sBrickInfo info;
	int done;
	do {
		done = FUN_00404450(&cursor, end, &info, 1);
		if (info.m_name.m_name[0]) {
			int id = GetUniqueIDFromName(info.m_name.m_name);
			if (id > -1) {
				if (p_mask) {
					p_mask[id] |= 0xf;
				}
				if (p_slot >= 0 && p_slot < 5) {
					m_bricks[id].m_unk0x138 |= 1 << p_slot;
				}
			}
		}
	} while (!done);

	cMemorySystem::GetMemorySys()->Free(buffer);
	return 1;
}

// Marks the bricks of the three lists of a world.
// FUNCTION: LEGORACERS2 0x404f90
void cLegoUniqueBlocks::SetWorldMask(int p_world, sFileName* p_generic, sFileName* p_list, sFileName* p_extra)
{
	FUN_00404e70(p_generic->m_name, 0, p_world);
	FUN_00404e70(p_list->m_name, 0, p_world);
	FUN_00404e70(p_extra->m_name, 0, p_world);
}

// The model of a brick in a rotation.
// FUNCTION: LEGORACERS2 0x404fd0
cModel* cLegoUniqueBlocks::GetUniqueModel(int p_brick, int p_rot)
{
	return FUN_inline_Variants(&m_bricks[p_brick])[p_rot].m_model;
}

// Turns the copy of the model by p_rot quarter turns about the vertical axis (positions, normals and
// the texture coordinates of the pin / hole meshes) and rotates the bounding box.
// FUNCTION: LEGORACERS2 0x404ff0
void cLegoUniqueBlocks::RotateUniqueModel(sUniqueBrick* p_brick, int p_rot)
{
	cModel* model = FUN_inline_Variants(p_brick)[p_rot].m_model;
	int meshCount = model->m_groups->m_numMeshes;
	int i;

	for (i = 0; i < meshCount; i++) {
		cVertexBufferView* vb = model->m_groups->m_meshes[i].m_unk0x0c;
		vb->VTable0x04(0, vb->VTable0x30(), 0, 0);
		vb->VTable0x4c(0);
		for (int n = vb->VTable0x30(); n > 0; n--) {
			Vector* pos = vb->VTable0x58();
			Vector* normal = vb->VTable0x60();
			switch (p_rot) {
			case 3: {
				float oldZ = pos->m_z;
				pos->m_z = pos->m_x;
				pos->m_x = -oldZ;
				oldZ = normal->m_z;
				normal->m_z = normal->m_x;
				normal->m_x = -oldZ;
				break;
			}
			case 2:
				pos->m_x = -pos->m_x;
				pos->m_z = -pos->m_z;
				normal->m_x = -normal->m_x;
				normal->m_z = -normal->m_z;
				break;
			case 1: {
				float oldZ = pos->m_z;
				pos->m_z = -pos->m_x;
				pos->m_x = oldZ;
				oldZ = normal->m_z;
				normal->m_z = -normal->m_x;
				normal->m_x = oldZ;
				break;
			}
			}
			vb->VTable0x50();
		}
		vb->VTable0x08(1);
	}

	for (i = 0; i < meshCount; i++) {
		cRenderGroup* mesh = &model->m_groups->m_meshes[i];
		if (UniquePinTypeTextureExists(mesh)) {
			int set = ((unsigned char*) mesh->FUN_inline_FindLayer(0))[6] & 0xf;
			cVertexBufferView* vb = mesh->m_unk0x0c;
			vb->VTable0x04(0, vb->VTable0x30(), 0, 0);
			vb->VTable0x4c(0);
			for (int n = vb->VTable0x30(); n > 0; n--) {
				vb->VTable0x58();
				float* uv = vb->VTable0x70(set);
				switch (p_rot) {
				case 3: {
					float oldZ = uv[1];
					uv[1] = uv[0];
					uv[0] = -oldZ;
					break;
				}
				case 2:
					uv[0] = -uv[0];
					uv[1] = -uv[1];
					break;
				case 1: {
					float oldZ = uv[1];
					uv[1] = -uv[0];
					uv[0] = oldZ;
					break;
				}
				}
				vb->VTable0x50();
			}
			vb->VTable0x08(1);
		}
	}

	Vector min = FUN_inline_Variants(p_brick)[0].m_min;
	Vector max = FUN_inline_Variants(p_brick)[0].m_max;
	switch (p_rot) {
	case 3: {
		float oldZ = min.m_z;
		min.m_z = min.m_x;
		min.m_x = -oldZ;
		oldZ = max.m_z;
		max.m_z = max.m_x;
		max.m_x = -oldZ;
		break;
	}
	case 2:
		min.m_x = -min.m_x;
		min.m_z = -min.m_z;
		max.m_x = -max.m_x;
		max.m_z = -max.m_z;
		break;
	case 1: {
		float oldZ = min.m_z;
		min.m_z = -min.m_x;
		min.m_x = oldZ;
		oldZ = max.m_z;
		max.m_z = -max.m_x;
		max.m_x = oldZ;
		break;
	}
	}
	// The original copies the whole upper corner before ordering the two (its y is never read).
	Vector old = max;
	if (min.m_x > max.m_x) {
		max.m_x = min.m_x;
		min.m_x = old.m_x;
	}
	if (min.m_z > max.m_z) {
		max.m_z = min.m_z;
		min.m_z = old.m_z;
	}
	FUN_inline_Variants(p_brick)[p_rot].m_min = min;
	FUN_inline_Variants(p_brick)[p_rot].m_max = max;
}

// Snaps the rotation's box to the grid (m_unk0x58 across, m_unk0x5c high) around the stud / pin
// position and works out the offset of the model's origin from the grid.
// FUNCTION: LEGORACERS2 0x405330
void cLegoUniqueBlocks::GridAlignUniqueModel(sUniqueBrick* p_brick, int p_rot)
{
	float invGrid = 1.0f / m_unk0x58;
	Vector shift;
	shift.m_x = 0.0f;
	shift.m_y = 0.0f;
	shift.m_z = 0.0f;
	cModel* model = FUN_inline_Variants(p_brick)[p_rot].m_model;
	int meshCount = model->m_groups->m_numMeshes;
	Vector min = FUN_inline_Variants(p_brick)[p_rot].m_min;
	Vector size = FUN_inline_Variants(p_brick)[p_rot].m_max;
	float invHeight = 1.0f / m_unk0x5c;
	size -= min;

	// Dead in the original too (the result is never read), but the compiler kept the loop.
	int remainder[2];
	for (int axis = 0; axis < 2; axis++) {
		float comp = axis == 0 ? size.m_x : size.m_z;
		if ((float) FUN_inline_FloatToInt(comp * invGrid) * m_unk0x58 != comp) {
			remainder[axis] = 0;
		}
	}

	Vector centre = size;
	centre *= 0.5f;
	centre.m_y = min.m_y;
	centre.m_x += min.m_x;
	centre.m_z += min.m_z;

	int found = 0;
	Vector base;
	for (int meshIndex = 0; meshIndex < meshCount; meshIndex++) {
		cRenderGroup* mesh = &model->m_groups->m_meshes[meshIndex];
		Vector pos;
		if (UniquePinTypeTextureExists(mesh) && GetPointOnGridFromRenderGroup(mesh, &pos.m_x)) {
			pos.m_x = pos.m_x - centre.m_x;
			pos.m_y = pos.m_y - min.m_y;
			pos.m_z = pos.m_z - centre.m_z;
			float cellX = pos.m_x * invGrid;
			float cellY = pos.m_y * invHeight;
			float cellZ = pos.m_z * invGrid;
			int indexX = FUN_inline_FloatToInt(cellX);
			int indexY = FUN_inline_FloatToInt(cellY);
			int indexZ = FUN_inline_FloatToInt(cellZ);
			float fracX = cellX - (float) indexX;
			float fracY = cellY - (float) indexY;
			float fracZ = cellZ - (float) indexZ;
			if (fracX > 0.0f) {
				fracX = fracX - 1.0f;
			}
			if (fracY > 0.4f) {
				fracY = fracY - 1.0f;
			}
			if (fracY < -0.6f) {
				fracY = fracY + 1.0f;
			}
			if (fracZ > 0.0f) {
				fracZ = fracZ - 1.0f;
			}
			shift.m_x = fracX * m_unk0x58;
			shift.m_y = fracY * m_unk0x5c;
			shift.m_z = fracZ * m_unk0x58;
			found = 1;
			break;
		}
	}
	if (!found) {
		float sx = size.m_x * invGrid;
		if (FUN_inline_FloatToInt(sx) & 1) {
			shift.m_x = -(m_unk0x58 * 0.5f);
		}
		float sz = size.m_z * invGrid;
		if (FUN_inline_FloatToInt(sz) & 1) {
			shift.m_z = -(m_unk0x58 * 0.5f);
		}
	}

	if (p_brick->m_category == 0 && FindSeatPosition(p_brick->m_unk0x84, p_rot, &base, 0)) {
		float height = (base.m_y - min.m_y) * invHeight;
		float rounded = (float) FUN_inline_FloatToInt(height + 0.49f);
		shift.m_y = -((rounded - height) * m_unk0x5c);
	}

	// The snapped box: `lo` is the new minimum corner, `pos` (a new variable, F3) the new maximum corner.
	float minX;
	Vector lo = centre;
	lo.m_x = minX = lo.m_x + shift.m_x;
	lo.m_z += shift.m_z;
	float limit = FUN_inline_Variants(p_brick)[p_rot].m_min.m_x + 0.01f;
	if (limit < lo.m_x) {
		do {
			lo.m_x -= m_unk0x58;
		} while (lo.m_x > limit);
	}
	float limitZ = FUN_inline_Variants(p_brick)[p_rot].m_min.m_z + 0.01f;
	while (lo.m_z > limitZ) {
		lo.m_z -= m_unk0x58;
	}
	FUN_inline_Variants(p_brick)[p_rot].m_min = lo;
	Vector pos = centre;
	pos.m_x = minX;
	pos.m_z += shift.m_z;
	float limitMaxX = FUN_inline_Variants(p_brick)[p_rot].m_max.m_x - 0.01f;
	if (limitMaxX > pos.m_x) {
		do {
			pos.m_x += m_unk0x58;
		} while (pos.m_x < limitMaxX);
	}
	while (pos.m_y < FUN_inline_Variants(p_brick)[p_rot].m_max.m_y) {
		pos.m_y += m_unk0x5c;
	}
	float limitMaxZ = FUN_inline_Variants(p_brick)[p_rot].m_max.m_z - 0.01f;
	while (pos.m_z < limitMaxZ) {
		pos.m_z += m_unk0x58;
	}
	FUN_inline_Variants(p_brick)[p_rot].m_max = pos;

	int cellsX = FUN_inline_FloatToInt((pos.m_x - lo.m_x) * invGrid);
	int cellsZ = FUN_inline_FloatToInt((pos.m_z - lo.m_z) * invGrid);
	FUN_inline_Variants(p_brick)[p_rot].m_offset = lo;
	FUN_inline_Variants(p_brick)[p_rot].m_offset.m_x =
		(float) (cellsX >> 1) * m_unk0x58 + FUN_inline_Variants(p_brick)[p_rot].m_offset.m_x;
	FUN_inline_Variants(p_brick)[p_rot].m_offset.m_y = shift.m_y + FUN_inline_Variants(p_brick)[p_rot].m_offset.m_y;
	FUN_inline_Variants(p_brick)[p_rot].m_offset.m_z =
		(float) (cellsZ >> 1) * m_unk0x58 + FUN_inline_Variants(p_brick)[p_rot].m_offset.m_z;
	FUN_inline_Variants(p_brick)[p_rot].m_offset *= -1.0f;
}

// The bounding box of rotation 0 over every vertex of every mesh.
// FUNCTION: LEGORACERS2 0x405820
void cLegoUniqueBlocks::CentreUniqueModel(sUniqueBrick* p_brick)
{
	Vector min;
	Vector max;
	min.m_x = 9999.9f;
	min.m_y = 9999.9f;
	min.m_z = 9999.9f;
	max.m_x = -9999.9f;
	max.m_y = -9999.9f;
	max.m_z = -9999.9f;

	cModel* model = FUN_inline_Variants(p_brick)[0].m_model;
	int meshCount = model->m_groups->m_numMeshes;
	if (meshCount > 0) {
		int offset = 0;
		for (int remaining = meshCount; remaining != 0; remaining--, offset += 0x3c) {
			cVertexBufferView* vb = ((cRenderGroup*) ((char*) model->m_groups->m_meshes + offset))->m_unk0x0c;
			vb->VTable0x04(0, vb->VTable0x30(), 0, 0);
			vb->VTable0x4c(0);
			for (int n = vb->VTable0x30(); n > 0; n--) {
				{
					Vector* vertex = vb->VTable0x58();
					if (vertex->m_x < min.m_x) {
						min.m_x = vertex->m_x;
					}
					if (vertex->m_x > max.m_x) {
						max.m_x = vertex->m_x;
					}
					if (vertex->m_y < min.m_y) {
						min.m_y = vertex->m_y;
					}
					if (vertex->m_y > max.m_y) {
						max.m_y = vertex->m_y;
					}
					if (vertex->m_z < min.m_z) {
						min.m_z = vertex->m_z;
					}
					if (vertex->m_z > max.m_z) {
						max.m_z = vertex->m_z;
					}
					vb->VTable0x50();
				}
			}
			vb->VTable0x08(0);
		}
	}

	sUniqueBrickVariant* variant = FUN_inline_Variants(p_brick);
	variant->m_min = min;
	variant->m_max = max;
}

// Substring test: is p_needle in p_haystack?
// FUNCTION: LEGORACERS2 0x4059a0
int FUN_004059a0(const char* p_needle, const char* p_haystack)
{
	int needleLength = (int) strlen(p_needle);
	int start = 0;
	int length = (int) strlen(p_haystack);
	int matched = 0;
	for (; start < length;) {
		if (p_needle[matched] == p_haystack[matched + start]) {
			matched++;
		}
		else {
			start = matched + start + 1;
			matched = 0;
		}
		if (matched == needleLength) {
			return 1;
		}
	}
	return 0;
}

// The pin / hole meshes: the ones whose layer-0 texture name has PIN (but not PINK), HOLE or UND in it.
// Returns the vertex count of the mesh.
// FUNCTION: LEGORACERS2 0x405a00
int cLegoUniqueBlocks::UniquePinTypeTextureExists(cRenderGroup* p_mesh)
{
	sUnk0x08* layer = p_mesh->FUN_inline_FindLayer(0);
	int id = layer ? layer->m_unk0x04.m_unk0x00 : -1;
	char* name = ((cRenderer*) gpRenderer)->VTable0x114(id)->m_name;
	if ((FUN_004059a0("PIN", name) && !FUN_004059a0("PINK", name)) || FUN_004059a0("HOLE", name) || FUN_004059a0("UND", name)) {
		return p_mesh->m_unk0x0c->VTable0x30();
	}
	return 0;
}

// The centre of a pin mesh's footprint when it is a whole number of grid cells wide (or narrower
// than one cell); writes x, the top y and z to p_out.
// FUNCTION: LEGORACERS2 0x405ab0
int cLegoUniqueBlocks::GetPointOnGridFromRenderGroup(cRenderGroup* p_mesh, float* p_out)
{
	cVertexBufferView* vb = p_mesh->m_unk0x0c;
	int n = vb->VTable0x30();
	if (n != 0) {
		Vector min;
		min.m_x = 3.4028235e+38f;
		min.m_y = 3.4028235e+38f;
		min.m_z = 3.4028235e+38f;
		Vector max;
		max.m_x = -3.4028235e+38f;
		max.m_y = -3.4028235e+38f;
		max.m_z = -3.4028235e+38f;
		vb->VTable0x04(0, n, 0, 0);
		for (int i = 0; i < n; i++) {
			vb->VTable0x4c(i);
			Vector* vertex = vb->VTable0x58();
			if (vertex->m_x < min.m_x) {
				min.m_x = vertex->m_x;
			}
			if (vertex->m_y < min.m_y) {
				min.m_y = vertex->m_y;
			}
			if (vertex->m_z < min.m_z) {
				min.m_z = vertex->m_z;
			}
			if (vertex->m_x > max.m_x) {
				max.m_x = vertex->m_x;
			}
			if (vertex->m_y > max.m_y) {
				max.m_y = vertex->m_y;
			}
			if (vertex->m_z > max.m_z) {
				max.m_z = vertex->m_z;
			}
		}
		vb->VTable0x08(0);

		Vector centre = min;
		centre += max;
		centre *= 0.5f;
		Vector size = max;
		size -= min;

		float cellsX = (1.0f / m_unk0x58) * size.m_x;
		if (cellsX < 0.02f) {
			return 0;
		}
		if (cellsX < 0.9f) {
			p_out[0] = m_unk0x58 * 0.5f + centre.m_x;
		}
		else {
			if (fabs(cellsX - (float) FUN_inline_FloatToInt(cellsX)) >= 0.05f) {
				return 0;
			}
			p_out[0] = min.m_x;
		}
		p_out[1] = max.m_y;
		float cellsZ = (1.0f / m_unk0x58) * size.m_z;
		if (cellsZ < 0.02f) {
			return 0;
		}
		if (cellsZ < 0.9f) {
			p_out[2] = m_unk0x58 * 0.5f + centre.m_z;
			return 1;
		}
		if (fabs(cellsZ - (float) FUN_inline_FloatToInt(cellsZ)) >= 0.05f) {
			return 0;
		}
		p_out[2] = min.m_z;
		return 1;
	}
	return 0;
}

// The seat position of a brick: the average x / z of the SEAT_POS mesh's vertices, y at the lowest
// float; p_flag adds the rotation's offset.
// FUNCTION: LEGORACERS2 0x405cf0
int cLegoUniqueBlocks::FindSeatPosition(int p_brick, int p_rot, Vector* p_out, int p_flag)
{
	*p_out = sSeatVec3(0.0f, 0.0f, 0.0f);
	sUniqueBrick* brick = &m_bricks[p_brick];
	if (brick->m_category != 0) {
		return 0;
	}

	int found = 0;
	cModel* model = FUN_inline_Variants(brick)[p_rot].m_model;
	int meshCount = model->m_groups->m_numMeshes;
	for (int meshIndex = 0; meshIndex < meshCount; meshIndex++) {
		cRenderGroup* mesh = &model->m_groups->m_meshes[meshIndex];
		int n = UniqueSeatPosTextureExists(mesh);
		if (n) {
			cVertexBufferView* vb = mesh->m_unk0x0c;
			found = 1;
			float highest = -3.4028235e+38f;
			vb->VTable0x04(0, n, 0, 0);
			vb->VTable0x4c(0);
			for (int i = 0; i < n; i++) {
				Vector* vertex = vb->VTable0x58();
				p_out->m_x = p_out->m_x + vertex->m_x;
				p_out->m_y = p_out->m_y + vertex->m_y;
				p_out->m_z = vertex->m_z + p_out->m_z;
				if (vertex->m_y > highest) {
					highest = vertex->m_y;
				}
				vb->VTable0x50();
			}
			vb->VTable0x08(0);
			float inverse = 1.0f / (float) n;
			p_out->m_y = highest;
			p_out->m_x = inverse * p_out->m_x;
			p_out->m_z = inverse * p_out->m_z;
			break;
		}
	}

	if (p_flag && found) {
		Vector offset = FUN_inline_Variants(&m_bricks[p_brick])[p_rot].m_offset;
		p_out->m_x = offset.m_x + p_out->m_x;
		p_out->m_y = offset.m_y + p_out->m_y;
		p_out->m_z = offset.m_z + p_out->m_z;
	}
	return found;
}

// The vertex count of the SEAT_POS mesh (the layer-0 texture is named SEAT_POS), else 0.
// FUNCTION: LEGORACERS2 0x405ed0
int cLegoUniqueBlocks::UniqueSeatPosTextureExists(cRenderGroup* p_mesh)
{
	sUnk0x08* layer = p_mesh->FUN_inline_FindLayer(0);
	int id = layer ? layer->m_unk0x04.m_unk0x00 : -1;
	char* name = ((cRenderer*) gpRenderer)->VTable0x114(id)->m_name;
	if (FUN_004059a0("SEAT_POS", name)) {
		return p_mesh->m_unk0x0c->VTable0x30();
	}
	return 0;
}
