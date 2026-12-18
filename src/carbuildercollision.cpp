#include "speedconv.h"
#include "carbuildercollision.h"

#include "file.h"
#include "maths.h"
#include "memmanager.h"
#include "uniquebricks.h"

#include <string.h>

// LIB-PULL-PAD (op207, track LIB-LINK; temporary scaffolding): the original pulls maths.obj from the engine library right
// after file.obj and before mobilebody.obj, i.e. from a reference between carbuilder.obj's cFile references and
// carbuilderbrick.obj's cAtomPhysics::SetRot; no live code there calls maths.cpp. Candidate real references: this file's
// PS2 functions that are dead-stripped on both builds (FindTriSpan, SpanIntersect, cBrickCollisionBox::FindSpan /
// Intersect / Enclose, GetGridPosFromModelPos) - geometry code that would call an out-of-line maths.cpp function. Their
// bodies are not recoverable (no PS2 code or types), so this directive stands in; which maths.cpp symbol is arbitrary.
#pragma comment(linker, "/include:?Normalise@Vector@@QAEMXZ")

// 0x403450 / 0x403460: the maths.h 2 pi initialiser of this unit (DOUBLE_PI copy at 0x5538b4).
// 0x403470 / 0x403480: the dynamic initialiser of g_brickIdentity (not annotated).

inline Matrix IdentityMatrix()
{
	Matrix m;
	m.m[0][0] = 1.0f;
	m.m[0][1] = 0.0f;
	m.m[0][2] = 0.0f;
	m.m[1][0] = 0.0f;
	m.m[1][1] = 1.0f;
	m.m[1][2] = 0.0f;
	m.m[2][0] = 0.0f;
	m.m[2][1] = 0.0f;
	m.m[2][2] = 1.0f;
	return m;
}

// Identity matrix; nothing reads it.
// UNSURE-NAME
// GLOBAL: LEGORACERS2 0x553890
Matrix g_brickIdentity = IdentityMatrix();

// FUNCTION: LEGORACERS2 0x4034e0
cBrickCollisionData::cBrickCollisionData(cLegoUniqueBlocks* p_bricks)
{
	m_pBricks = p_bricks;
	m_pBuffer = (char*) cMemorySystem::GetMemorySys()->GetMemory(140000, "Memory for storing car builder collision data ");
}

// FUNCTION: LEGORACERS2 0x403510
cBrickCollisionData::~cBrickCollisionData()
{
	cMemorySystem* mm = cMemorySystem::GetMemorySys();
	mm->FreeMemory(m_pBuffer);
}

// Rotates a cell position by p_rot quarter turns about the vertical axis inside a brick of size p_size.
// FUNCTION: LEGORACERS2 0x403530
void cBrickCollisionData::RotateGridCoords(sBCDGridVector* p_size, sBCDGridVector* p_out, const sBCDGridVector* p_in, int p_rot)
{
	switch (p_rot) {
	case 1:
		p_out->m_X = p_in->m_Z;
		p_out->m_Y = p_in->m_Y;
		p_out->m_Z = p_size->m_Z - p_in->m_X - 1;
		return;
	case 2:
		p_out->m_X = p_size->m_X - p_in->m_X - 1;
		p_out->m_Y = p_in->m_Y;
		p_out->m_Z = p_size->m_Z - p_in->m_Z - 1;
		return;
	case 3:
		p_out->m_X = p_size->m_X - p_in->m_Z - 1;
		p_out->m_Y = p_in->m_Y;
		p_out->m_Z = p_in->m_X;
		return;
	default:
		*p_out = *p_in;
	}
}

// Loads the .BCD file of every brick that is in use.
// FUNCTION: LEGORACERS2 0x4035d0
void cBrickCollisionData::ReadBrickCollisionData()
{
	char* buffer = m_pBuffer;
	m_Count = m_pBricks->m_Count;

	for (int i = 0; i < m_Count; i++) {
		if (!m_pBricks->IsBlockActive(i)) {
			m_Headers[i] = 0;
			m_Cells[i] = 0;
		}
		else {
			m_Headers[i] = (sBrickCollisionHeader*) buffer;
			m_Cells[i] = (unsigned char*) buffer + sizeof(sBrickCollisionHeader);

			tBrickType category;
			sFileName name = *m_pBricks->GetName(i, category);
			strcpy(name.GetFileExtension(), "BCD");

			cFile file(name.Name, tFileRead, 0);
			int size = file.Size();
			file.Read(m_Headers[i], size, 1);
			file.CloseFile();
			buffer += size;
		}
	}
}

// FUNCTION: LEGORACERS2 0x4036d0
unsigned char* cBrickCollisionData::FindVoxelFlags(int p_brick, int p_rot, const sBCDGridVector* p_cell)
{
	sBCDGridVector size;
	size = m_Headers[p_brick]->m_Size;
	sBCDGridVector cell;
	RotateGridCoords(&size, &cell, p_cell, 4 - p_rot);
	return m_Cells[p_brick] + (cell.m_Y * size.m_Z + cell.m_Z) * size.m_X + cell.m_X;
}

// FUNCTION: LEGORACERS2 0x403770
unsigned char cBrickCollisionData::GetVoxelFlags(int p_brick, int p_rot, const sBCDGridVector& p_cell)
{
	return *FindVoxelFlags(p_brick, p_rot, &p_cell);
}
