#include "chardb.h"

#include <string.h>
#include <stdio.h>

#include "file.h"
#include "gamestatics.h"
#include "memmanager.h"

// Unit 0x44cc60 - 0x44e320. Static initialisers: 2 pi (0x44cc60/0x44cc70, maths.h) and the
// statics of gamestatics.h (0x44cc80 - 0x44cce0).

// FUNCTION: LEGORACERS2 0x44cd00
void cBodypartManager::FUN_004a2f10()
{
	char path[256];
	char word[256];
	int list;

	for (list = 0; list < 8; list++) {
		char* buffer;
		int size;
		switch (list) {
		case 1: {
			cFile file(m_names[1].m_name, 0, 0);
			size = file.FUN_004a22c0();
			buffer = (char*) cMemorySystem::GetInstance()->FUN_004a40d0(size + 0x40, "torso texture names");
			file.FUN_004a2290(buffer, size, 1);
			break;
		}
		case 2: {
			cFile file(m_names[2].m_name, 0, 0);
			size = file.FUN_004a22c0();
			buffer = (char*) cMemorySystem::GetInstance()->FUN_004a40d0(size + 0x40, "leg texture names");
			file.FUN_004a2290(buffer, size, 1);
			break;
		}
		case 3: {
			cFile file(m_names[3].m_name, 0, 0);
			size = file.FUN_004a22c0();
			buffer = (char*) cMemorySystem::GetInstance()->FUN_004a40d0(size + 0x40, "face texture names");
			file.FUN_004a2290(buffer, size, 1);
			break;
		}
		case 4: {
			cFile file(m_names[4].m_name, 0, 0);
			size = file.FUN_004a22c0();
			buffer = (char*) cMemorySystem::GetInstance()->FUN_004a40d0(size + 0x40, "alienhead names");
			file.FUN_004a2290(buffer, size, 1);
			break;
		}
		case 5: {
			cFile file(m_names[5].m_name, 0, 0);
			size = file.FUN_004a22c0();
			buffer = (char*) cMemorySystem::GetInstance()->FUN_004a40d0(size + 0x40, "alientorso names");
			file.FUN_004a2290(buffer, size, 1);
			break;
		}
		case 6: {
			cFile file(m_names[6].m_name, 0, 0);
			size = file.FUN_004a22c0();
			buffer = (char*) cMemorySystem::GetInstance()->FUN_004a40d0(size + 0x40, "Ramahead names");
			file.FUN_004a2290(buffer, size, 1);
			break;
		}
		case 7: {
			cFile file(m_names[7].m_name, 0, 0);
			size = file.FUN_004a22c0();
			buffer = (char*) cMemorySystem::GetInstance()->FUN_004a40d0(size + 0x40, "Ramatorso names");
			file.FUN_004a2290(buffer, size, 1);
			break;
		}
		default: {
			cFile file(m_names[0].m_name, 0, 0);
			size = file.FUN_004a22c0();
			buffer = (char*) cMemorySystem::GetInstance()->FUN_004a40d0(size + 0x40, "head model names");
			file.FUN_004a2290(buffer, size, 1);
		}
		}

		// count the entries
		char* cursor = buffer;
		char* end = buffer + size - 1;
		int count = 0;
		unsigned int kind;
		while (cursor < end && (kind = FUN_0045dcb0(&cursor, end)) != 3) {
			if (kind == 0) {
				count++;
			}
		}

		// the path prefix and the record array of this list
		switch (list) {
		case 1:
			strcpy(path, "game data\\characters\\bodies\\textures\\");
			m_unk0x464 = new sCharTexturePart[count];
			break;
		case 2:
			strcpy(path, "game data\\characters\\bodies\\textures\\");
			m_unk0x46c = new sCharTexturePart[count];
			break;
		case 3:
			strcpy(path, "game data\\characters\\heads\\textures\\");
			m_unk0x478 = new sCharTexturePart[count];
			break;
		case 4:
			strcpy(path, "game data\\Aliens\\alien heads\\models\\");
			m_unk0x480 = new sCharModelPart[count];
			break;
		case 5:
			strcpy(path, "game data\\Aliens\\Alien Bodies\\textures\\");
			m_unk0x488 = new sCharTexturePart[count];
			break;
		case 6:
			strcpy(path, "game data\\Ramas\\Rama heads\\models\\");
			m_unk0x490 = new sCharModelPart[count];
			break;
		case 7:
			strcpy(path, "game data\\Ramas\\Rama Bodies\\textures\\");
			m_unk0x498 = new sCharTexturePart[count];
			break;
		default:
			strcpy(path, "game data\\characters\\heads\\models\\");
			m_unk0x45c = new sCharModelPart[count];
		}

		// read the entries
		cursor = buffer;
		int i;
		for (i = 0; i < count; i++) {
			int store = 0;
			FUN_0045de20(&cursor, end, word, 1, 1, 1);
			if (list == 0) {
				int len = strlen(word);
				if (strcmp(word + len - 5, "store") == 0) {
					store = 1;
					char* p = word + len - 6;
					int found = 0;
					do {
						if (*p >= '0' && *p <= 'z') {
							p[1] = '\0';
							found = 1;
						}
						p--;
					} while (p != word && !found);
				}
			}

			FUN_0045df40(word, path);
			switch (list) {
			case 1:
				FUN_0045dfd0(word, " torso.TGA");
				m_unk0x464[i].m_name.FUN_004a23e0(word);
				m_unk0x464[i].m_texture = -1;
				break;
			case 2:
				FUN_0045dfd0(word, " legs.TGA");
				m_unk0x46c[i].m_name.FUN_004a23e0(word);
				m_unk0x46c[i].m_texture = -1;
				break;
			case 3:
				FUN_0045dfd0(word, " face.TGA");
				m_unk0x478[i].m_name.FUN_004a23e0(word);
				m_unk0x478[i].m_texture = -1;
				break;
			case 4:
				FUN_0045dfd0(word, ".MD2");
				m_unk0x480[i].m_name.FUN_004a23e0(word);
				m_unk0x480[i].m_flags = 0;
				break;
			case 5:
				FUN_0045dfd0(word, " torso.TGA");
				m_unk0x488[i].m_name.FUN_004a23e0(word);
				m_unk0x488[i].m_texture = -1;
				break;
			case 6:
				FUN_0045dfd0(word, ".MD2");
				m_unk0x490[i].m_name.FUN_004a23e0(word);
				m_unk0x490[i].m_flags = 0;
				break;
			case 7:
				FUN_0045dfd0(word, " torso.TGA");
				m_unk0x498[i].m_name.FUN_004a23e0(word);
				m_unk0x498[i].m_texture = -1;
				break;
			default:
				FUN_0045dfd0(word, ".MD2");
				m_unk0x45c[i].m_name.FUN_004a23e0(word);
				m_unk0x45c[i].m_flags = 0;
				if (store) {
					m_unk0x45c[i].m_flags = 1;
				}
			}
		}

		cMemorySystem::GetInstance()->Free(buffer);

		switch (list) {
		case 1:
			m_unk0x460 = i;
			break;
		case 2:
			m_unk0x468 = i;
			break;
		case 3:
			m_unk0x470 = i >> 3;
			m_unk0x474 = 8;
			break;
		case 4:
			m_unk0x47c = i;
			break;
		case 5:
			m_unk0x484 = i;
			break;
		case 6:
			m_unk0x48c = i;
			break;
		case 7:
			m_unk0x494 = i;
			break;
		default:
			m_unk0x458 = i;
		}
	}

	cObject::FUN_004a2f10();
}

// FUNCTION: LEGORACERS2 0x44d870
const sFileName* cBodypartManager::FUN_0044d870(int p_index, int p_kind)
{
	if (p_kind == 1) {
		return &m_unk0x480[p_index].m_name;
	}
	if (p_kind == 2) {
		return &m_unk0x490[p_index].m_name;
	}
	return &m_unk0x45c[p_index].m_name;
}

// FUNCTION: LEGORACERS2 0x44d8c0
int cBodypartManager::FUN_0044d8c0(int p_index, int p_kind)
{
	if (p_kind == 1) {
		return m_unk0x488[p_index].m_texture;
	}
	if (p_kind == 2) {
		return m_unk0x498[p_index].m_texture;
	}
	return m_unk0x464[p_index].m_texture;
}

// FUNCTION: LEGORACERS2 0x44d920
int cBodypartManager::FUN_0044d920(int p_index)
{
	return m_unk0x46c[p_index].m_texture;
}

// FUNCTION: LEGORACERS2 0x44d940
int cBodypartManager::FUN_0044d940(int p_group, int p_index)
{
	return m_unk0x478[m_unk0x474 * p_group + p_index].m_texture;
}

// FUNCTION: LEGORACERS2 0x44d970
void cBodypartManager::FUN_0044d970()
{
	for (int i = 0; i < m_unk0x458; i++) {
		if (m_unk0x45c[i].m_flags & 1) {
			m_unk0x45c[i].m_model = cModel::FUN_004a7d40(m_unk0x45c[i].m_name.m_name, 0, 1, 0);
			m_unk0x45c[i].m_flags |= 2;
		}
	}
}

// FUNCTION: LEGORACERS2 0x44d9e0
void cBodypartManager::FUN_0044d9e0()
{
	for (int i = m_unk0x458 - 1; i >= 0; i--) {
		if (m_unk0x45c[i].m_flags & 2) {
			delete m_unk0x45c[i].m_model;
			m_unk0x45c[i].m_model = 0;
			m_unk0x45c[i].m_flags &= ~2;
		}
	}
}

// FUNCTION: LEGORACERS2 0x44da70
cModel* cBodypartManager::FUN_0044da70(int p_index)
{
	if (m_unk0x45c[p_index].m_flags & 2) {
		return m_unk0x45c[p_index].m_model;
	}
	return 0;
}

// FUNCTION: LEGORACERS2 0x44daa0
void FUN_0044daa0(char* p_out, const char* p_path)
{
	const char* name = strrchr(p_path, '\\');
	if (name == 0) {
		name = p_path;
	}
	else {
		name++;
	}
	strcpy(p_out, name);
	char* dot = strrchr(p_out, '.');
	if (dot) {
		*dot = '\0';
	}
}

// FUNCTION: LEGORACERS2 0x44db00
int cBodypartManager::FUN_0044db00(const char* p_name, int* p_result)
{
	char head[64];
	char base[64];
	int i;

	sprintf(head, "%s head", p_name);
	for (i = 0; i < m_unk0x458; i++) {
		FUN_0044daa0(base, m_unk0x45c[i].m_name.m_name);
		if (strcmp(base, p_name) == 0) {
			*p_result = 0;
			return i;
		}
	}
	for (i = 0; i < m_unk0x47c; i++) {
		FUN_0044daa0(base, m_unk0x480[i].m_name.m_name);
		if (strcmp(base, head) == 0) {
			*p_result = 1;
			return i;
		}
	}
	for (i = 0; i < m_unk0x48c; i++) {
		FUN_0044daa0(base, m_unk0x490[i].m_name.m_name);
		if (strcmp(base, head) == 0) {
			*p_result = 2;
			return i;
		}
	}
	return -1;
}

// FUNCTION: LEGORACERS2 0x44dcf0
int cBodypartManager::FUN_0044dcf0(const char* p_name, int* p_result)
{
	char torso[64];
	char base[64];
	int i;

	sprintf(torso, "%s torso", p_name);
	for (i = 0; i < m_unk0x460; i++) {
		FUN_0044daa0(base, m_unk0x464[i].m_name.m_name);
		if (strcmp(base, torso) == 0) {
			*p_result = 0;
			return i;
		}
	}
	for (i = 0; i < m_unk0x484; i++) {
		FUN_0044daa0(base, m_unk0x488[i].m_name.m_name);
		if (strcmp(base, torso) == 0) {
			*p_result = 1;
			return i;
		}
	}
	for (i = 0; i < m_unk0x494; i++) {
		FUN_0044daa0(base, m_unk0x498[i].m_name.m_name);
		if (strcmp(base, torso) == 0) {
			*p_result = 2;
			return i;
		}
	}
	return -1;
}

// FUNCTION: LEGORACERS2 0x44dec0
int cBodypartManager::FUN_0044dec0(const char* p_name)
{
	char legs[64];
	char base[64];
	int i;

	sprintf(legs, "%s legs", p_name);
	for (i = 0; i < m_unk0x468; i++) {
		FUN_0044daa0(base, m_unk0x46c[i].m_name.m_name);
		if (strcmp(base, legs) == 0) {
			return i;
		}
	}
	return -1;
}

// FUNCTION: LEGORACERS2 0x44df70
void cBodypartManager::FUN_0044df70(const char* p_name, void* p_indices)
{
	sCharPartIndices* p_out = (sCharPartIndices*) p_indices;
	int kind;

	p_out->m_unk0x00 = FUN_0044db00(p_name, &kind);
	p_out->m_unk0x08 = FUN_0044dcf0(p_name, &kind);
	if (kind == 0) {
		p_out->m_unk0x0c = FUN_0044dec0(p_name);
		p_out->m_unk0x04 = p_out->m_unk0x00;
		return;
	}
	if (kind == 1) {
		p_out->m_unk0x04 = -1;
		return;
	}
	p_out->m_unk0x04 = -2;
}

// FUNCTION: LEGORACERS2 0x44dfe0
void cBodypartManager::FUN_0044dfe0(int p_index, int p_load)
{
	if (p_load != 0) {
		m_unk0x46c[p_index].m_texture = g_renderer->FUN_004c0b70(m_unk0x46c[p_index].m_name.m_name, 0, -1, 1, 1);
	} else {
		g_renderer->FUN_004c0ee0(m_unk0x46c[p_index].m_texture, 1);
	}
}

// FUNCTION: LEGORACERS2 0x44e060
void cBodypartManager::FUN_0044e060(int p_index, int p_kind, int p_load)
{
	if (p_load != 0) {
		if (p_kind == 1) {
			m_unk0x488[p_index].m_texture = g_renderer->FUN_004c0b70(m_unk0x488[p_index].m_name.m_name, 0, -1, 1, 1);
			return;
		}
		if (p_kind == 2) {
			m_unk0x498[p_index].m_texture = g_renderer->FUN_004c0b70(m_unk0x498[p_index].m_name.m_name, 0, -1, 1, 1);
			return;
		}
		m_unk0x464[p_index].m_texture = g_renderer->FUN_004c0b70(m_unk0x464[p_index].m_name.m_name, 0, -1, 1, 1);
		return;
	}
	if (p_kind == 1) {
		g_renderer->FUN_004c0ee0(m_unk0x488[p_index].m_texture, 1);
	}
	else if (p_kind == 2) {
		g_renderer->FUN_004c0ee0(m_unk0x498[p_index].m_texture, 1);
	}
	else {
		g_renderer->FUN_004c0ee0(m_unk0x464[p_index].m_texture, 1);
	}
}

// FUNCTION: LEGORACERS2 0x44e190
void cBodypartManager::FUN_0044e190(int p_group, int p_index, int p_load)
{
	int idx = m_unk0x474 * p_group + p_index;
	if (p_load != 0) {
		m_unk0x478[idx].m_texture = g_renderer->FUN_004c0b70(m_unk0x478[idx].m_name.m_name, 0, -1, 1, 1);
	} else {
		g_renderer->FUN_004c0ee0(m_unk0x478[idx].m_texture, 1);
	}
}

// FUNCTION: LEGORACERS2 0x44e210
void cBodypartManager::FUN_0044e210()
{
	int i;
	int end;

	FUN_0044d970();
	end = m_unk0x460;
	for (i = end - 9; i < end; i++) {
		FUN_0044e060(i, 0, 1);
	}
	end = m_unk0x468;
	for (i = end - 9; i < end; i++) {
		FUN_0044dfe0(i, 1);
	}
	end = m_unk0x470;
	for (i = end - 9; i < end; i++) {
		FUN_0044e190(i, 0, 1);
		FUN_0044e190(i, 1, 1);
		FUN_0044e190(i, 6, 1);
	}
}

// FUNCTION: LEGORACERS2 0x44e290
void cBodypartManager::FUN_0044e290()
{
	int i;
	int end1;

	for (i = m_unk0x470 - 1, end1 = m_unk0x470 - 9; i >= end1; i--) {
		FUN_0044e190(i, 6, 0);
		FUN_0044e190(i, 1, 0);
		FUN_0044e190(i, 0, 0);
	}
	for (i = m_unk0x468 - 1, end1 = m_unk0x468 - 9; i >= end1; i--) {
		FUN_0044dfe0(i, 0);
	}
	for (i = m_unk0x460 - 1, end1 = m_unk0x460 - 9; i >= end1; i--) {
		FUN_0044e060(i, 0, 0);
	}
	FUN_0044d9e0();
}
