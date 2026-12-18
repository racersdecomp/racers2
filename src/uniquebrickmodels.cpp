#include "speedconv.h"
#include "uniquebricks.h"

#include "brickcreation.h"
#include "carbuildercollision.h"
#include "file.h"
#include "gamemanager.h"
#include "maths.h"
#include "mathmacros.h"
#include "memmanager.h"
#include "model.h"
#include "unk4337b0.h"
#include "display.h"

#include <math.h>
#include <string.h>

// Unit 0x404a30 - 0x405f50: the second half of cLegoUniqueBlocks (uniquebricks.cpp is the first): it loads
// the models of the bricks, makes the turned copies and works out each copy's bounding box and its
// offset from the grid. 0x404a20 (jmp thunk) / 0x404a30 is the maths.h 2 pi initialiser (not
// annotated; the DOUBLE_PI copy at 0x553a4c). 0x405f40 onward are the initialisers of the next unit.

// One word per brick: bit 0 = used, bit n = used turned by n quarter turns; 0xf = all.
// GLOBAL: LEGORACERS2 0x553a50
int BlockMask[0x200];


// Loads the models of the bricks that are used (the mask is made from the world's lists and the
// lists of the cLegoUniqueBlocks description), makes the turned copies of the ones that can turn and
// reports the progress. p_turn: make the copies.
// FUNCTION: LEGORACERS2 0x404a40
void cLegoUniqueBlocks::InitialiseUniqueModelBlocks(int p_turn)
{
	float range = FDIFF(m_ProgressEnd, m_ProgressStart);
	cLoadingScreensManager* progress = 0;
	if (m_ProgressStart >= 0.0f && m_ProgressEnd >= 0.0f) {
		progress = gTheGameManager.pLoadingScreensManager;
	}

	for (int n = 0; n < m_Count; n++) {
		BlockMask[n] = 0;
	}
	SetUniqueBlockMask(m_GenericList, BlockMask, -1);
	SetUniqueBlockMask(m_WorldList, BlockMask, -1);

	int i;
	if (m_numGarageCars + m_numCars != 0) {
		for (i = 0; i < m_numGarageCars + m_numCars; i++) {
			sBrickCreationWrapper** list;
			int index;
			if (i < m_numCars) {
				list = m_ppCars;
				index = i;
			}
			else {
				list = m_ppGarageCars;
				index = i - m_numCars;
			}
			sBrickCreationWrapper* car = list[index];
			for (int k = 0; k < car->ActiveBricks; k++) {
				BlockMask[car->BrickData[k].UniqueID] |= 1;
				BlockMask[car->BrickData[k].UniqueID] |= 1 << car->BrickData[k].UniqueRotation;
			}
		}
	}

	int count = m_Count;
	m_numModels = count;
	float step = 0.8f / (float) count;
	for (i = 0; i < m_Count; i++) {
		if (progress) {
			progress->SetLoadingProgress((float) (i + 1) * step * range + m_ProgressStart);
			progress->Update(0);
		}
		sUniqueBlockData* brick = &m_Bricks[i];

		if (BlockMask[i] == 0) {
			brick->m_InUse = 0;
			for (int v = 0; v < 4; v++) {
				brick->m_Variants[v].m_pModel = 0;
			}
			continue;
		}

		tBrickType category;
		brick->m_InUse = 1;
		brick->m_Variants[0].m_pModel = cModel::Read((const char*) GetName(i, category), 1, 0, 1);
		brick->m_Id = i;
		CentreUniqueModel(brick);
		cModel* model = brick->m_Variants[0].m_pModel;
		for (int v = 1; v < 4; v++) {
			if (p_turn && (BlockMask[i] & (1 << v)) && category) {
				brick->m_Variants[v].m_Min = brick->m_Variants[0].m_Min;
				brick->m_Variants[v].m_Max = brick->m_Variants[0].m_Max;
				cModel* copy = new cModel;
				brick->m_Variants[v].m_pModel = copy;
				*copy = *model;
				RotateUniqueModel(brick, v);
				GridAlignUniqueModel(brick, v);
			}
			else {
				brick->m_Variants[v].m_pModel = 0;
			}
		}
		GridAlignUniqueModel(brick, 0);
	}

	if (progress) {
		progress->SetLoadingProgress(range * 0.9f + m_ProgressStart);
		progress->Update(0);
	}
	if (m_UseCollision) {
		m_pCollision->ReadBrickCollisionData();
	}
	if (progress) {
		progress->SetLoadingProgress(range + m_ProgressStart);
		progress->Update(0);
	}
}

// Frees the models, last brick and last rotation first.
// FUNCTION: LEGORACERS2 0x404e00
void cLegoUniqueBlocks::ShutDownUniqueModelBlocks()
{
	for (int i = m_Count - 1; i >= 0; i--) {
		sUniqueBlockData* brick = &m_Bricks[i];
		for (int variant = 3; variant >= 0; variant--) {
			cModel* model = brick->m_Variants[variant].m_pModel;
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
// slot's bit in the brick's m_worldMask.
// FUNCTION: LEGORACERS2 0x404e70
int cLegoUniqueBlocks::SetUniqueBlockMask(const sFileName& p_name, int* p_mask, int p_slot)
{
	if (p_name.Name[0] == 0) {
		return 0;
	}

	cFile file(p_name.Name, tFileRead, 0);
	int size = file.Size();
	char* buffer = (char*) cMemorySystem::GetMemorySys()->GetMemory(size + 0x40, "temp buffer for Unique Blocks mask");
	file.Read(buffer, size, 1);
	file.CloseFile();

	char* end = buffer + size - 1;
	char* cursor = buffer;
	*end = 0;

	sUniqueBlockDataFromUBFile info;
	int done;
	do {
		done = ParseUniqueBricksLine(&cursor, end, &info, 1);
		if (info.m_Name.Name[0]) {
			int id = GetUniqueIDFromName(info.m_Name);
			if (id > -1) {
				if (p_mask) {
					p_mask[id] |= 0xf;
				}
				if (p_slot >= 0 && p_slot < 5) {
					m_Bricks[id].m_WorldMask |= 1 << p_slot;
				}
			}
		}
	} while (!done);

	cMemorySystem::GetMemorySys()->FreeMemory(buffer);
	return 1;
}

// Marks the bricks of the three lists of a world.
// FUNCTION: LEGORACERS2 0x404f90
void cLegoUniqueBlocks::SetWorldMask(int p_world, const sFileName& p_generic, const sFileName& p_list, const sFileName& p_extra)
{
	SetUniqueBlockMask(p_generic, 0, p_world);
	SetUniqueBlockMask(p_list, 0, p_world);
	SetUniqueBlockMask(p_extra, 0, p_world);
}

// The model of a brick in a rotation.
// FUNCTION: LEGORACERS2 0x404fd0
cModel* cLegoUniqueBlocks::GetUniqueModel(int p_brick, int p_rot)
{
	return m_Bricks[p_brick].m_Variants[p_rot].m_pModel;
}

// Turns the copy of the model by p_rot quarter turns about the vertical axis (positions, normals and
// the texture coordinates of the pin / hole meshes) and rotates the bounding box.
// FUNCTION: LEGORACERS2 0x404ff0
void cLegoUniqueBlocks::RotateUniqueModel(sUniqueBlockData* p_brick, int p_rot)
{
	cModel* model = p_brick->m_Variants[p_rot].m_pModel;
	int meshCount = model->pDetailLevels->NumRenderGroups;
	int i;

	for (i = 0; i < meshCount; i++) {
		cVertexBuffer* vb = model->pDetailLevels->pRenderGroups[i].m_pVertexBuffer;
		vb->Open(0, vb->GetNumVertices(), 0, 0);
		vb->SetVertex(0);
		for (int n = vb->GetNumVertices(); n > 0; n--) {
			Vector* pos = vb->GetVector();
			Vector* normal = vb->GetNormal();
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
			vb->SetNextVertex();
		}
		vb->Close(1);
	}

	for (i = 0; i < meshCount; i++) {
		cRenderGroup* mesh = &model->pDetailLevels->pRenderGroups[i];
		if (UniquePinTypeTextureExists(mesh)) {
			int set = mesh->FUN_inline_FindLayer(0)->CoordIndex & 0xf;
			cVertexBuffer* vb = mesh->m_pVertexBuffer;
			vb->Open(0, vb->GetNumVertices(), 0, 0);
			vb->SetVertex(0);
			for (int n = vb->GetNumVertices(); n > 0; n--) {
				vb->GetVector();
				cTextureUV* uv = vb->GetTextureCoord(set);
				switch (p_rot) {
				case 3: {
					float oldZ = uv->V;
					uv->V = uv->U;
					uv->U = -oldZ;
					break;
				}
				case 2:
					uv->U = -uv->U;
					uv->V = -uv->V;
					break;
				case 1: {
					float oldZ = uv->V;
					uv->V = -uv->U;
					uv->U = oldZ;
					break;
				}
				}
				vb->SetNextVertex();
			}
			vb->Close(1);
		}
	}

	Vector min = p_brick->m_Variants[0].m_Min;
	Vector max = p_brick->m_Variants[0].m_Max;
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
	p_brick->m_Variants[p_rot].m_Min = min;
	p_brick->m_Variants[p_rot].m_Max = max;
}

// Snaps the rotation's box to the grid (m_gridWidth across, m_gridHeight high) around the stud / pin
// position and works out the offset of the model's origin from the grid.
// FUNCTION: LEGORACERS2 0x405330
void cLegoUniqueBlocks::GridAlignUniqueModel(sUniqueBlockData* p_brick, int p_rot)
{
	float invGrid = 1.0f / m_GridWidth;
	Vector shift;
	shift.m_x = 0.0f;
	shift.m_y = 0.0f;
	shift.m_z = 0.0f;
	cModel* model = p_brick->m_Variants[p_rot].m_pModel;
	int meshCount = model->pDetailLevels->NumRenderGroups;
	Vector min = p_brick->m_Variants[p_rot].m_Min;
	Vector size = p_brick->m_Variants[p_rot].m_Max;
	float invHeight = 1.0f / m_GridHeight;
	size -= min;

	// Dead in the original too (the result is never read), but the compiler kept the loop.
	int remainder[2];
	for (int axis = 0; axis < 2; axis++) {
		float comp = axis == 0 ? size.m_x : size.m_z;
		if ((float) FloatToInt(comp * invGrid) * m_GridWidth != comp) {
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
		cRenderGroup* mesh = &model->pDetailLevels->pRenderGroups[meshIndex];
		Vector pos;
		if (UniquePinTypeTextureExists(mesh) && GetPointOnGridFromRenderGroup(mesh, pos)) {
			pos.m_x = pos.m_x - centre.m_x;
			pos.m_y = pos.m_y - min.m_y;
			pos.m_z = pos.m_z - centre.m_z;
			float cellX = pos.m_x * invGrid;
			float cellY = pos.m_y * invHeight;
			float cellZ = pos.m_z * invGrid;
			int indexX = FloatToInt(cellX);
			int indexY = FloatToInt(cellY);
			int indexZ = FloatToInt(cellZ);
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
			shift.m_x = fracX * m_GridWidth;
			shift.m_y = fracY * m_GridHeight;
			shift.m_z = fracZ * m_GridWidth;
			found = 1;
			break;
		}
	}
	if (!found) {
		float sx = size.m_x * invGrid;
		if (FloatToInt(sx) & 1) {
			shift.m_x = -(m_GridWidth * 0.5f);
		}
		float sz = size.m_z * invGrid;
		if (FloatToInt(sz) & 1) {
			shift.m_z = -(m_GridWidth * 0.5f);
		}
	}

	if (p_brick->m_Category == 0 && FindSeatPosition(p_brick->m_Id, p_rot, base, 0)) {
		float height = (base.m_y - min.m_y) * invHeight;
		float rounded = (float) FloatToInt(height + 0.49f);
		shift.m_y = -((rounded - height) * m_GridHeight);
	}

	// The snapped box: `lo` is the new minimum corner, `pos` (a new variable, F3) the new maximum corner.
	float minX;
	Vector lo = centre;
	lo.m_x = minX = lo.m_x + shift.m_x;
	lo.m_z += shift.m_z;
	float limit = p_brick->m_Variants[p_rot].m_Min.m_x + 0.01f;
	if (limit < lo.m_x) {
		do {
			lo.m_x -= m_GridWidth;
		} while (lo.m_x > limit);
	}
	float limitZ = p_brick->m_Variants[p_rot].m_Min.m_z + 0.01f;
	while (lo.m_z > limitZ) {
		lo.m_z -= m_GridWidth;
	}
	p_brick->m_Variants[p_rot].m_Min = lo;
	Vector pos = centre;
	pos.m_x = minX;
	pos.m_z += shift.m_z;
	float limitMaxX = p_brick->m_Variants[p_rot].m_Max.m_x - 0.01f;
	if (limitMaxX > pos.m_x) {
		do {
			pos.m_x += m_GridWidth;
		} while (pos.m_x < limitMaxX);
	}
	while (pos.m_y < p_brick->m_Variants[p_rot].m_Max.m_y) {
		pos.m_y += m_GridHeight;
	}
	float limitMaxZ = p_brick->m_Variants[p_rot].m_Max.m_z - 0.01f;
	while (pos.m_z < limitMaxZ) {
		pos.m_z += m_GridWidth;
	}
	p_brick->m_Variants[p_rot].m_Max = pos;

	int cellsX = FloatToInt((pos.m_x - lo.m_x) * invGrid);
	int cellsZ = FloatToInt((pos.m_z - lo.m_z) * invGrid);
	p_brick->m_Variants[p_rot].m_Offset = lo;
	p_brick->m_Variants[p_rot].m_Offset.m_x =
		(float) (cellsX >> 1) * m_GridWidth + p_brick->m_Variants[p_rot].m_Offset.m_x;
	p_brick->m_Variants[p_rot].m_Offset.m_y = shift.m_y + p_brick->m_Variants[p_rot].m_Offset.m_y;
	p_brick->m_Variants[p_rot].m_Offset.m_z =
		(float) (cellsZ >> 1) * m_GridWidth + p_brick->m_Variants[p_rot].m_Offset.m_z;
	p_brick->m_Variants[p_rot].m_Offset *= -1.0f;
}

// The bounding box of rotation 0 over every vertex of every mesh.
// FUNCTION: LEGORACERS2 0x405820
void cLegoUniqueBlocks::CentreUniqueModel(sUniqueBlockData* p_brick)
{
	Vector min;
	Vector max;
	min.m_x = 9999.9f;
	min.m_y = 9999.9f;
	min.m_z = 9999.9f;
	max.m_x = -9999.9f;
	max.m_y = -9999.9f;
	max.m_z = -9999.9f;

	cModel* model = p_brick->m_Variants[0].m_pModel;
	int meshCount = model->pDetailLevels->NumRenderGroups;
	if (meshCount > 0) {
		for (int meshIndex = 0; meshIndex < meshCount; meshIndex++) {
			cVertexBuffer* vb = model->pDetailLevels->pRenderGroups[meshIndex].m_pVertexBuffer;
			vb->Open(0, vb->GetNumVertices(), 0, 0);
			vb->SetVertex(0);
			for (int n = vb->GetNumVertices(); n > 0; n--) {
				{
					Vector* vertex = vb->GetVector();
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
					vb->SetNextVertex();
				}
			}
			vb->Close(0);
		}
	}

	sUniqueBrickVariant* variant = p_brick->m_Variants;
	variant->m_Min = min;
	variant->m_Max = max;
}

// Substring test: is p_needle in p_haystack?
// FUNCTION: LEGORACERS2 0x4059a0
int cLegoUniqueBlocks::FindStringInString(char* p_needle, char* p_haystack)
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
	cTextureBlend* layer = p_mesh->FUN_inline_FindLayer(0);
	int id = layer ? layer->TextureIndex : -1;
	char* name = gpRenderer->GetTexture(id)->m_Name;
	if ((cLegoUniqueBlocks::FindStringInString("PIN", name) && !cLegoUniqueBlocks::FindStringInString("PINK", name)) || cLegoUniqueBlocks::FindStringInString("HOLE", name) || cLegoUniqueBlocks::FindStringInString("UND", name)) {
		return p_mesh->m_pVertexBuffer->GetNumVertices();
	}
	return 0;
}

// The centre of a pin mesh's footprint when it is a whole number of grid cells wide (or narrower
// than one cell); writes x, the top y and z to p_out.
// FUNCTION: LEGORACERS2 0x405ab0
int cLegoUniqueBlocks::GetPointOnGridFromRenderGroup(cRenderGroup* p_mesh, Vector& p_out)
{
	cVertexBuffer* vb = p_mesh->m_pVertexBuffer;
	int n = vb->GetNumVertices();
	if (n != 0) {
		Vector min;
		min.m_x = 3.4028235e+38f;
		min.m_y = 3.4028235e+38f;
		min.m_z = 3.4028235e+38f;
		Vector max;
		max.m_x = -3.4028235e+38f;
		max.m_y = -3.4028235e+38f;
		max.m_z = -3.4028235e+38f;
		vb->Open(0, n, 0, 0);
		for (int i = 0; i < n; i++) {
			vb->SetVertex(i);
			Vector* vertex = vb->GetVector();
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
		vb->Close(0);

		Vector centre = min;
		centre += max;
		centre *= 0.5f;
		Vector size = max;
		size -= min;

		float cellsX = (1.0f / m_GridWidth) * size.m_x;
		if (cellsX < 0.02f) {
			return 0;
		}
		if (cellsX < 0.9f) {
			p_out.m_x = m_GridWidth * 0.5f + centre.m_x;
		}
		else {
			if (fabs(cellsX - (float) FloatToInt(cellsX)) >= 0.05f) {
				return 0;
			}
			p_out.m_x = min.m_x;
		}
		p_out.m_y = max.m_y;
		float cellsZ = (1.0f / m_GridWidth) * size.m_z;
		if (cellsZ < 0.02f) {
			return 0;
		}
		if (cellsZ < 0.9f) {
			p_out.m_z = m_GridWidth * 0.5f + centre.m_z;
			return 1;
		}
		if (fabs(cellsZ - (float) FloatToInt(cellsZ)) >= 0.05f) {
			return 0;
		}
		p_out.m_z = min.m_z;
		return 1;
	}
	return 0;
}

// The seat position of a brick: the average x / z of the SEAT_POS mesh's vertices, y at the lowest
// float; p_flag adds the rotation's offset.
// FUNCTION: LEGORACERS2 0x405cf0
int cLegoUniqueBlocks::FindSeatPosition(int p_brick, int p_rot, Vector& p_out, int p_flag)
{
	p_out = Vector(0.0f, 0.0f, 0.0f);
	sUniqueBlockData* brick = &m_Bricks[p_brick];
	if (brick->m_Category != 0) {
		return 0;
	}

	int found = 0;
	cModel* model = brick->m_Variants[p_rot].m_pModel;
	int meshCount = model->pDetailLevels->NumRenderGroups;
	for (int meshIndex = 0; meshIndex < meshCount; meshIndex++) {
		cRenderGroup* mesh = &model->pDetailLevels->pRenderGroups[meshIndex];
		int n = UniqueSeatPosTextureExists(mesh);
		if (n) {
			cVertexBuffer* vb = mesh->m_pVertexBuffer;
			found = 1;
			float highest = -3.4028235e+38f;
			vb->Open(0, n, 0, 0);
			vb->SetVertex(0);
			for (int i = 0; i < n; i++) {
				Vector* vertex = vb->GetVector();
				p_out.m_x = p_out.m_x + vertex->m_x;
				p_out.m_y = p_out.m_y + vertex->m_y;
				p_out.m_z = vertex->m_z + p_out.m_z;
				if (vertex->m_y > highest) {
					highest = vertex->m_y;
				}
				vb->SetNextVertex();
			}
			vb->Close(0);
			float inverse = 1.0f / (float) n;
			p_out.m_y = highest;
			p_out.m_x = inverse * p_out.m_x;
			p_out.m_z = inverse * p_out.m_z;
			break;
		}
	}

	if (p_flag && found) {
		Vector offset = m_Bricks[p_brick].m_Variants[p_rot].m_Offset;
		p_out.m_x = offset.m_x + p_out.m_x;
		p_out.m_y = offset.m_y + p_out.m_y;
		p_out.m_z = offset.m_z + p_out.m_z;
	}
	return found;
}

// The vertex count of the SEAT_POS mesh (the layer-0 texture is named SEAT_POS), else 0.
// FUNCTION: LEGORACERS2 0x405ed0
int cLegoUniqueBlocks::UniqueSeatPosTextureExists(cRenderGroup* p_mesh)
{
	cTextureBlend* layer = p_mesh->FUN_inline_FindLayer(0);
	int id = layer ? layer->TextureIndex : -1;
	char* name = gpRenderer->GetTexture(id)->m_Name;
	if (cLegoUniqueBlocks::FindStringInString("SEAT_POS", name)) {
		return p_mesh->m_pVertexBuffer->GetNumVertices();
	}
	return 0;
}
