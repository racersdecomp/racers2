#include "speedconv.h"
#include "uniquebricks.h"

#include "carbuildercollision.h"
#include "file.h"
#include "maths.h"
#include "memmanager.h"
#include "debug.h"

#include <string.h>

// 0x4042c0 / 0x4042d0: the maths.h 2 pi initialiser of this unit (DOUBLE_PI copy at 0x553a48).
// 0x4042e0 / 0x4042f0: the dynamic initialiser of UniqueBrickNamesFile (not annotated).

// Brick categories: the name of the directory a model is in.
// GLOBAL: LEGORACERS2 0x53e24c
char gBrickDirNames[6][0x18] = {"CHASSIS", "SQUARE", "SLOPED", "WEIRD", "WINDOW", "TRIM"};

// GLOBAL: LEGORACERS2 0x5538c8
sFileName UniqueBrickNamesFile = sFileName("game data\\objects\\bricks\\UniqueBricks.txt");

// Directory name of the model being parsed, upper-cased.
// GLOBAL: LEGORACERS2 0x553948
char g_brickDirectory[0x100];

// FUNCTION: LEGORACERS2 0x404300
void cLegoUniqueBlocks::InitialiseObject()
{
	cObject::InitialiseObject();
	m_count = 0;

	cFile file(m_fileName.m_name, tFileRead, 0);
	int size = file.Size();
	char* buffer = (char*) cMemorySystem::GetMemorySys()->GetMemory(size + 0x40, "temp buffer for ubnames");
	file.Read(buffer, size, 1);
	file.CloseFile();

	char* end = buffer + size - 1;
	char* cursor = buffer;
	*end = 0;

	sUniqueBlockDataFromUBFile info;
	int done;
	do {
		done = ParseUniqueBricksLine(&cursor, end, &info, 0);
		if (info.m_name.m_name[0]) {
			AddName(info);
		}
	} while (!done);

	cMemorySystem::GetMemorySys()->FreeMemory(buffer);

	if (m_useCollision) {
		m_collision = new cBrickCollisionData(this);
	}
	else {
		m_collision = 0;
	}

	InitialiseUniqueModelBlocks(m_turnBricks);
}

// FUNCTION: LEGORACERS2 0x404420
void cLegoUniqueBlocks::ShutDownObject()
{
	ShutDownUniqueModelBlocks();
	if (m_collision) {
		delete m_collision;
	}
	cObject::ShutDownObject();
}

// Parses one line of a brick list: the model file name (up to ".md2"), the category from the
// model's directory, and the SCALE=, ORI= and OFFSET= values. p_out->m_name is left empty for
// comment ('#') lines. With p_skip set only the name is read. Returns nonzero at the end of the
// buffer.
// FUNCTION: LEGORACERS2 0x404450
int cLegoUniqueBlocks::ParseUniqueBricksLine(char** p_cursor, char* p_end, sUniqueBlockDataFromUBFile* p_out, int p_skip)
{
	if (**p_cursor == '#') {
		while (**p_cursor != '\n' && *p_cursor < p_end) {
			(*p_cursor)++;
		}

		(*p_cursor)++;
		p_out->m_name.m_name[0] = 0;
		return *p_cursor >= p_end;
	}

	char* dirStart = *p_cursor;
	int i = 0;
	int scanning = 1;
	char* lastSlash = dirStart - 1;

	while (scanning) {
		p_out->m_name.m_name[i] = **p_cursor;

		char* c = *p_cursor;
		if (c[-3] == '.' && (c[-2] == 'm' || c[-2] == 'M') && (c[-1] == 'd' || c[-1] == 'D') && c[0] == '2') {
			scanning = 0;
		}

		if (*c == '\\') {
			dirStart = lastSlash + 1;
			lastSlash = c;
		}

		c++;
		i++;
		*p_cursor = c;

		if (c >= p_end || *c == '\n') {
			*p_cursor = c + 1;
			p_out->m_name.m_name[0] = 0;
			return *p_cursor >= p_end;
		}
	}

	p_out->m_name.m_name[i] = 0;

	if (!p_skip) {
		int n = 0;
		for (; dirStart < lastSlash; dirStart++) {
			g_brickDirectory[n++] = *dirStart;
		}
		g_brickDirectory[n] = 0;
		strupr(g_brickDirectory);

		p_out->m_category = -1;

		for (int k = 0; k < 6; k++) {
			if (!strcmp(g_brickDirectory, gBrickDirNames[k])) {
				p_out->m_category = k;
				break;
			}
		}

		float scale = 1.0f;
		float scaleFrac = 1.0f;
		float offset = 0.0f;
		float sign = 1.0f;
		int ori = 0;
		float offsetFrac = 1.0f;
		int scaleState = 0;
		int offsetState = 0;
		int oriActive = 0;

		while (**p_cursor != '\r') {
			char* p = *p_cursor;
			char ch = *p;
			if (ch == '\n' || p >= p_end) {
				break;
			}

			if (p[0] == 'S' && p[1] == 'C' && p[2] == 'A') {
				scale = 0.0f;
				scaleFrac = 1.0f;
				oriActive = 0;
				scaleState = 1;
				offsetState = 0;
			}

			if (p[0] == 'O' && p[1] == 'R' && p[2] == 'I') {
				scaleState = 0;
				oriActive = 1;
				offsetState = 0;
			}

			if (p[0] == 'O' && p[1] == 'F' && p[2] == 'F') {
				scaleState = 0;
				oriActive = 0;
				offsetState = 1;
				offsetFrac = 1.0f;
			}

			if (scaleState) {
				if (ch >= '0' && ch <= '9') {
					float d = ch - '0';
					if (scaleState == 1) {
						scale = scale * 10.0f + d;
					}
					else {
						scaleFrac *= 0.1f;
						scale += d * scaleFrac;
					}
				}
				else if (ch == '.') {
					scaleState++;
				}
			}

			if (oriActive && ch >= '0' && ch <= '9') {
				ori = ch - '0' + ori * 10;
			}

			if (offsetState) {
				if (ch >= '0' && ch <= '9') {
					float d = ch - '0';
					if (offsetState == 1) {
						offset = offset * 10.0f + d;
					}
					else {
						offsetFrac *= 0.1f;
						offset = d * offsetFrac + offset;
					}
				}
				else if (ch == '.') {
					offsetState++;
				}
				else if (ch == '-') {
					sign = -1.0f;
				}
			}

			*p_cursor = p + 1;
		}

		p_out->m_scale = scale;
		p_out->m_offset = (sign * offset) * sign;
		p_out->m_ori = ori;
		*p_cursor += 2;
	}
	else {
		while (**p_cursor != '\n' && *p_cursor < p_end) {
			(*p_cursor)++;
		}
		(*p_cursor)++;
	}

	return *p_cursor >= p_end;
}

// 0x4047a0, the shared "return 0" function; annotated as the stub ciCollisionSystem::FUN_004047a0
// (collision.cpp calls it).
// FUNCTION: LEGORACERS2 0x4047a0 FOLDED
int cLegoUniqueBlocks::UpdateObject(float p_time)
{
	return 0;
}

// FUNCTION: LEGORACERS2 0x4047b0
void cLegoUniqueBlocks::AddName(const sUniqueBlockDataFromUBFile& p_info)
{
	int i = m_count;
	m_bricks[i].m_inUse = 0;
	m_bricks[i].m_name = p_info.m_name;
	m_bricks[i].m_category = p_info.m_category;
	m_bricks[i].m_scale = p_info.m_scale;
	m_bricks[i].m_ori = p_info.m_ori;
	m_bricks[i].m_offset = p_info.m_offset;
	m_bricks[i].m_worldMask = 0;
	m_count++;
}

// FUNCTION: LEGORACERS2 0x404830
sFileName* cLegoUniqueBlocks::GetName(int p_id, tBrickType& p_category)
{
	if (p_id >= m_count) {
		Fatal("invalid name ID in uniqueblocknames");
	}

	p_category = (tBrickType) m_bricks[p_id].m_category;
	return &m_bricks[p_id].m_name;
}

// FUNCTION: LEGORACERS2 0x404870
int cLegoUniqueBlocks::GetUniqueIDFromName(const sFileName& p_name)
{
	for (int i = 0; i < m_count; i++) {
		if (!strcmp(m_bricks[i].m_name.m_name, p_name.m_name)) {
			return i;
		}
	}

	return -1;
}

// FUNCTION: LEGORACERS2 0x4048e0
int cLegoUniqueBlocks::IsBlockActive(int p_id)
{
	if (p_id >= m_count) {
		Fatal("invalid name ID in uniqueblocknames");
	}

	return m_bricks[p_id].m_inUse;
}

// FUNCTION: LEGORACERS2 0x404920
float cLegoUniqueBlocks::GetBrickScale(int p_id)
{
	if (p_id >= m_count) {
		Fatal("invalid name ID in uniqueblocknames");
	}

	return m_bricks[p_id].m_scale;
}

// FUNCTION: LEGORACERS2 0x404960
int cLegoUniqueBlocks::GetBrickOriIndex(int p_id)
{
	if (p_id >= m_count) {
		Fatal("invalid name ID in uniqueblocknames");
	}

	return m_bricks[p_id].m_ori;
}

// FUNCTION: LEGORACERS2 0x4049a0
float cLegoUniqueBlocks::GetBrickOffset(int p_id)
{
	if (p_id >= m_count) {
		Fatal("invalid name ID in uniqueblocknames");
	}

	return m_bricks[p_id].m_offset;
}

// FUNCTION: LEGORACERS2 0x4049e0
int cLegoUniqueBlocks::GetWorldMask(int p_id)
{
	if (p_id >= m_count) {
		Fatal("invalid name ID in uniqueblocknames");
	}

	return m_bricks[p_id].m_worldMask;
}

// cLegoUniqueBlocks::`scalar deleting destructor' (0x4534e0) is an ICF fold group: paired through the fold pin in
// third_party/strmbase/library_folds.txt (tools/foldsyms.py), whichever copy the linker keeps.
