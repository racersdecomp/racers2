#include "speedconv.h"
#include "carbuildercollision.h"

#include "file.h"
#include "maths.h"
#include "memmanager.h"
#include "uniquebricks.h"

#include <string.h>

// 0x403450 / 0x403460: the maths.h 2 pi initialiser of this unit (DOUBLE_PI copy at 0x5538b4).
// 0x403470 / 0x403480: the dynamic initialiser of g_brickIdentity (not annotated).

inline Matrix IdentityMatrix()
{
	Matrix m;
	m.m_m[0][0] = 1.0f;
	m.m_m[0][1] = 0.0f;
	m.m_m[0][2] = 0.0f;
	m.m_m[1][0] = 0.0f;
	m.m_m[1][1] = 1.0f;
	m.m_m[1][2] = 0.0f;
	m.m_m[2][0] = 0.0f;
	m.m_m[2][1] = 0.0f;
	m.m_m[2][2] = 1.0f;
	return m;
}

// Identity matrix; nothing reads it.
// UNSURE-NAME
// GLOBAL: LEGORACERS2 0x553890
Matrix g_brickIdentity = IdentityMatrix();

// FUNCTION: LEGORACERS2 0x4034e0
cBrickCollisionData::cBrickCollisionData(cLegoUniqueBlocks* p_bricks)
{
	m_bricks = p_bricks;
	m_buffer = (char*) cMemorySystem::GetMemorySys()->GetMemory(140000, "Memory for storing car builder collision data ");
}

// FUNCTION: LEGORACERS2 0x403510
cBrickCollisionData::~cBrickCollisionData()
{
	cMemorySystem* mm = cMemorySystem::GetMemorySys();
	mm->FreeMemory(m_buffer);
}

// Rotates a cell position by p_rot quarter turns about the vertical axis inside a brick of size p_size.
// FUNCTION: LEGORACERS2 0x403530
void cBrickCollisionData::RotateGridCoords(sBCDGridVector* p_size, sBCDGridVector* p_out, const sBCDGridVector* p_in, int p_rot)
{
	switch (p_rot) {
	case 1:
		p_out->m_x = p_in->m_z;
		p_out->m_y = p_in->m_y;
		p_out->m_z = p_size->m_z - p_in->m_x - 1;
		return;
	case 2:
		p_out->m_x = p_size->m_x - p_in->m_x - 1;
		p_out->m_y = p_in->m_y;
		p_out->m_z = p_size->m_z - p_in->m_z - 1;
		return;
	case 3:
		p_out->m_x = p_size->m_x - p_in->m_z - 1;
		p_out->m_y = p_in->m_y;
		p_out->m_z = p_in->m_x;
		return;
	default:
		*p_out = *p_in;
	}
}

// Loads the .BCD file of every brick that is in use.
// FUNCTION: LEGORACERS2 0x4035d0
void cBrickCollisionData::ReadBrickCollisionData()
{
	char* buffer = m_buffer;
	m_count = m_bricks->m_count;

	for (int i = 0; i < m_count; i++) {
		if (!m_bricks->IsBlockActive(i)) {
			m_headers[i] = 0;
			m_cells[i] = 0;
		}
		else {
			m_headers[i] = (sBrickCollisionHeader*) buffer;
			m_cells[i] = (unsigned char*) buffer + sizeof(sBrickCollisionHeader);

			tBrickType category;
			sFileName name = *m_bricks->GetName(i, category);
			strcpy(name.GetFileExtension(), "BCD");

			cFile file(name.m_name, tFileRead, 0);
			int size = file.Size();
			file.Read(m_headers[i], size, 1);
			file.CloseFile();
			buffer += size;
		}
	}
}

// FUNCTION: LEGORACERS2 0x4036d0
unsigned char* cBrickCollisionData::FindVoxelFlags(int p_brick, int p_rot, const sBCDGridVector* p_cell)
{
	sBCDGridVector size;
	size = m_headers[p_brick]->m_size;
	sBCDGridVector cell;
	RotateGridCoords(&size, &cell, p_cell, 4 - p_rot);
	return m_cells[p_brick] + (cell.m_y * size.m_z + cell.m_z) * size.m_x + cell.m_x;
}

// FUNCTION: LEGORACERS2 0x403770
unsigned char cBrickCollisionData::GetVoxelFlags(int p_brick, int p_rot, const sBCDGridVector& p_cell)
{
	return *FindVoxelFlags(p_brick, p_rot, &p_cell);
}
