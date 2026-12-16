#include "speedconv.h"
#include "chardb.h"

#include <string.h>
#include <stdio.h>

#include "file.h"
#include "gamestatics.h"
#include "memmanager.h"
#include "textparse.h"
#include "model.h"
#include "renderer.h"

// Unit 0x44cc60 - 0x44e320. Static initialisers: 2 pi (0x44cc60/0x44cc70, maths.h) and the
// statics of gamestatics.h (0x44cc80 - 0x44cce0).

// FUNCTION: LEGORACERS2 0x44cd00
void cBodypartManager::InitialiseObject()
{
	char path[256];
	char word[256];
	int list;

	for (list = 0; list < tListCount; list++) {
		char* buffer;
		int size;
		switch (list) {
		case tListTorsos: {
			cFile file(m_torsosFile.m_name, tFileRead, 0);
			size = file.Size();
			buffer = (char*) cMemorySystem::GetMemorySys()->GetMemoryHigh(size + 0x40, "torso texture names");
			file.Read(buffer, size, 1);
			break;
		}
		case tListLegs: {
			cFile file(m_legsFile.m_name, tFileRead, 0);
			size = file.Size();
			buffer = (char*) cMemorySystem::GetMemorySys()->GetMemoryHigh(size + 0x40, "leg texture names");
			file.Read(buffer, size, 1);
			break;
		}
		case tListFaces: {
			cFile file(m_facesFile.m_name, tFileRead, 0);
			size = file.Size();
			buffer = (char*) cMemorySystem::GetMemorySys()->GetMemoryHigh(size + 0x40, "face texture names");
			file.Read(buffer, size, 1);
			break;
		}
		case tListAlienHeads: {
			cFile file(m_alienHeadsFile.m_name, tFileRead, 0);
			size = file.Size();
			buffer = (char*) cMemorySystem::GetMemorySys()->GetMemoryHigh(size + 0x40, "alienhead names");
			file.Read(buffer, size, 1);
			break;
		}
		case tListAlienTorsos: {
			cFile file(m_alienTorsosFile.m_name, tFileRead, 0);
			size = file.Size();
			buffer = (char*) cMemorySystem::GetMemorySys()->GetMemoryHigh(size + 0x40, "alientorso names");
			file.Read(buffer, size, 1);
			break;
		}
		case tListRamaHeads: {
			cFile file(m_ramaHeadsFile.m_name, tFileRead, 0);
			size = file.Size();
			buffer = (char*) cMemorySystem::GetMemorySys()->GetMemoryHigh(size + 0x40, "Ramahead names");
			file.Read(buffer, size, 1);
			break;
		}
		case tListRamaTorsos: {
			cFile file(m_ramaTorsosFile.m_name, tFileRead, 0);
			size = file.Size();
			buffer = (char*) cMemorySystem::GetMemorySys()->GetMemoryHigh(size + 0x40, "Ramatorso names");
			file.Read(buffer, size, 1);
			break;
		}
		default: {
			cFile file(m_headsFile.m_name, tFileRead, 0);
			size = file.Size();
			buffer = (char*) cMemorySystem::GetMemorySys()->GetMemoryHigh(size + 0x40, "head model names");
			file.Read(buffer, size, 1);
		}
		}

		// count the entries
		char* cursor = buffer;
		char* end = buffer + size - 1;
		int count = 0;
		unsigned int kind;
		while (cursor < end && (kind = cAsciiParser::LineChecker(cursor, end)) != 3) {
			if (kind == 0) {
				count++;
			}
		}

		// the path prefix and the record array of this list
		switch (list) {
		case tListTorsos:
			strcpy(path, "game data\\characters\\bodies\\textures\\");
			m_unk0x464 = new sCharTexturePart[count];
			break;
		case tListLegs:
			strcpy(path, "game data\\characters\\bodies\\textures\\");
			m_unk0x46c = new sCharTexturePart[count];
			break;
		case tListFaces:
			strcpy(path, "game data\\characters\\heads\\textures\\");
			m_unk0x478 = new sCharTexturePart[count];
			break;
		case tListAlienHeads:
			strcpy(path, "game data\\Aliens\\alien heads\\models\\");
			m_unk0x480 = new sCharModelPart[count];
			break;
		case tListAlienTorsos:
			strcpy(path, "game data\\Aliens\\Alien Bodies\\textures\\");
			m_unk0x488 = new sCharTexturePart[count];
			break;
		case tListRamaHeads:
			strcpy(path, "game data\\Ramas\\Rama heads\\models\\");
			m_unk0x490 = new sCharModelPart[count];
			break;
		case tListRamaTorsos:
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
			cAsciiParser::GetNextString(cursor, end, word, 1, 1, 1);
			if (list == tListHeads) {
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
			case tListTorsos:
				PreCatString(word, " torso.TGA");
				m_unk0x464[i].m_name.SetName(word);
				m_unk0x464[i].m_texture = -1;
				break;
			case tListLegs:
				PreCatString(word, " legs.TGA");
				m_unk0x46c[i].m_name.SetName(word);
				m_unk0x46c[i].m_texture = -1;
				break;
			case tListFaces:
				PreCatString(word, " face.TGA");
				m_unk0x478[i].m_name.SetName(word);
				m_unk0x478[i].m_texture = -1;
				break;
			case tListAlienHeads:
				PreCatString(word, ".MD2");
				m_unk0x480[i].m_name.SetName(word);
				m_unk0x480[i].m_flags = 0;
				break;
			case tListAlienTorsos:
				PreCatString(word, " torso.TGA");
				m_unk0x488[i].m_name.SetName(word);
				m_unk0x488[i].m_texture = -1;
				break;
			case tListRamaHeads:
				PreCatString(word, ".MD2");
				m_unk0x490[i].m_name.SetName(word);
				m_unk0x490[i].m_flags = 0;
				break;
			case tListRamaTorsos:
				PreCatString(word, " torso.TGA");
				m_unk0x498[i].m_name.SetName(word);
				m_unk0x498[i].m_texture = -1;
				break;
			default:
				PreCatString(word, ".MD2");
				m_unk0x45c[i].m_name.SetName(word);
				m_unk0x45c[i].m_flags = 0;
				if (store) {
					m_unk0x45c[i].m_flags = 1;
				}
			}
		}

		cMemorySystem::GetMemorySys()->FreeMemory(buffer);

		switch (list) {
		case tListTorsos:
			m_unk0x460 = i;
			break;
		case tListLegs:
			m_unk0x468 = i;
			break;
		case tListFaces:
			m_unk0x470 = i >> 3;
			m_unk0x474 = 8;
			break;
		case tListAlienHeads:
			m_unk0x47c = i;
			break;
		case tListAlienTorsos:
			m_unk0x484 = i;
			break;
		case tListRamaHeads:
			m_unk0x48c = i;
			break;
		case tListRamaTorsos:
			m_unk0x494 = i;
			break;
		default:
			m_unk0x458 = i;
		}
	}

	cObject::InitialiseObject();
}

// FUNCTION: LEGORACERS2 0x44d870
const sFileName* cBodypartManager::GetHeadModelName(int p_index, int p_kind)
{
	if (p_kind == tRaceAlien) {
		return &m_unk0x480[p_index].m_name;
	}
	if (p_kind == tRaceRama) {
		return &m_unk0x490[p_index].m_name;
	}
	return &m_unk0x45c[p_index].m_name;
}

// FUNCTION: LEGORACERS2 0x44d8c0
int cBodypartManager::GetTorsoTextureID(int p_index, int p_kind)
{
	if (p_kind == tRaceAlien) {
		return m_unk0x488[p_index].m_texture;
	}
	if (p_kind == tRaceRama) {
		return m_unk0x498[p_index].m_texture;
	}
	return m_unk0x464[p_index].m_texture;
}

// FUNCTION: LEGORACERS2 0x44d920
int cBodypartManager::GetLegTextureID(int p_index)
{
	return m_unk0x46c[p_index].m_texture;
}

// FUNCTION: LEGORACERS2 0x44d940
int cBodypartManager::GetFaceTextureID(int p_group, int p_index)
{
	return m_unk0x478[m_unk0x474 * p_group + p_index].m_texture;
}

// FUNCTION: LEGORACERS2 0x44d970
void cBodypartManager::CacheAllHeadsThatNeedIt()
{
	for (int i = 0; i < m_unk0x458; i++) {
		if (m_unk0x45c[i].m_flags & 1) {
			m_unk0x45c[i].m_model = cModel::Read(m_unk0x45c[i].m_name.m_name, 0, 1, 0);
			m_unk0x45c[i].m_flags |= 2;
		}
	}
}

// FUNCTION: LEGORACERS2 0x44d9e0
void cBodypartManager::ClearHeadCache()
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
cModel* cBodypartManager::GetHeadModel(int p_index)
{
	if (m_unk0x45c[p_index].m_flags & 2) {
		return m_unk0x45c[p_index].m_model;
	}
	return 0;
}

// FUNCTION: LEGORACERS2 0x44daa0
void GetSmallerName(char* p_out, const char* p_path)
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
int cBodypartManager::GetHeadID(char* p_name, int& p_result)
{
	char head[64];
	char base[64];
	int i;

	sprintf(head, "%s head", p_name);
	for (i = 0; i < m_unk0x458; i++) {
		GetSmallerName(base, m_unk0x45c[i].m_name.m_name);
		if (strcmp(base, p_name) == 0) {
			p_result = 0;
			return i;
		}
	}
	for (i = 0; i < m_unk0x47c; i++) {
		GetSmallerName(base, m_unk0x480[i].m_name.m_name);
		if (strcmp(base, head) == 0) {
			p_result = 1;
			return i;
		}
	}
	for (i = 0; i < m_unk0x48c; i++) {
		GetSmallerName(base, m_unk0x490[i].m_name.m_name);
		if (strcmp(base, head) == 0) {
			p_result = 2;
			return i;
		}
	}
	return -1;
}

// FUNCTION: LEGORACERS2 0x44dcf0
int cBodypartManager::GetTorsoID(char* p_name, int& p_result)
{
	char torso[64];
	char base[64];
	int i;

	sprintf(torso, "%s torso", p_name);
	for (i = 0; i < m_unk0x460; i++) {
		GetSmallerName(base, m_unk0x464[i].m_name.m_name);
		if (strcmp(base, torso) == 0) {
			p_result = 0;
			return i;
		}
	}
	for (i = 0; i < m_unk0x484; i++) {
		GetSmallerName(base, m_unk0x488[i].m_name.m_name);
		if (strcmp(base, torso) == 0) {
			p_result = 1;
			return i;
		}
	}
	for (i = 0; i < m_unk0x494; i++) {
		GetSmallerName(base, m_unk0x498[i].m_name.m_name);
		if (strcmp(base, torso) == 0) {
			p_result = 2;
			return i;
		}
	}
	return -1;
}

// FUNCTION: LEGORACERS2 0x44dec0
int cBodypartManager::GetLegsID(char* p_name)
{
	char legs[64];
	char base[64];
	int i;

	sprintf(legs, "%s legs", p_name);
	for (i = 0; i < m_unk0x468; i++) {
		GetSmallerName(base, m_unk0x46c[i].m_name.m_name);
		if (strcmp(base, legs) == 0) {
			return i;
		}
	}
	return -1;
}

// FUNCTION: LEGORACERS2 0x44df70
void cBodypartManager::GetCharacterInfo(char* p_name, sCharacterInfo& p_info)
{
	int kind;

	p_info.m_headID = GetHeadID(p_name, kind);
	p_info.m_torsoID = GetTorsoID(p_name, kind);
	if (kind == 0) {
		p_info.m_legsID = GetLegsID(p_name);
		p_info.m_faceID = p_info.m_headID;
		return;
	}
	if (kind == 1) {
		p_info.m_faceID = -1;
		return;
	}
	p_info.m_faceID = -2;
}

// FUNCTION: LEGORACERS2 0x44dfe0
void cBodypartManager::CacheLegs(int p_index, int p_load)
{
	if (p_load != 0) {
		m_unk0x46c[p_index].m_texture = gpRenderer->LoadTexture(m_unk0x46c[p_index].m_name.m_name, 0, -1, 1, 1);
	} else {
		gpRenderer->UnloadTexture(m_unk0x46c[p_index].m_texture, 1);
	}
}

// FUNCTION: LEGORACERS2 0x44e060
void cBodypartManager::CacheTorso(int p_index, int p_kind, int p_load)
{
	if (p_load != 0) {
		if (p_kind == tRaceAlien) {
			m_unk0x488[p_index].m_texture = gpRenderer->LoadTexture(m_unk0x488[p_index].m_name.m_name, 0, -1, 1, 1);
			return;
		}
		if (p_kind == tRaceRama) {
			m_unk0x498[p_index].m_texture = gpRenderer->LoadTexture(m_unk0x498[p_index].m_name.m_name, 0, -1, 1, 1);
			return;
		}
		m_unk0x464[p_index].m_texture = gpRenderer->LoadTexture(m_unk0x464[p_index].m_name.m_name, 0, -1, 1, 1);
		return;
	}
	if (p_kind == tRaceAlien) {
		gpRenderer->UnloadTexture(m_unk0x488[p_index].m_texture, 1);
	}
	else if (p_kind == tRaceRama) {
		gpRenderer->UnloadTexture(m_unk0x498[p_index].m_texture, 1);
	}
	else {
		gpRenderer->UnloadTexture(m_unk0x464[p_index].m_texture, 1);
	}
}

// FUNCTION: LEGORACERS2 0x44e190
void cBodypartManager::CacheFace(int p_group, int p_index, int p_load)
{
	int idx = m_unk0x474 * p_group + p_index;
	if (p_load != 0) {
		m_unk0x478[idx].m_texture = gpRenderer->LoadTexture(m_unk0x478[idx].m_name.m_name, 0, -1, 1, 1);
	} else {
		gpRenderer->UnloadTexture(m_unk0x478[idx].m_texture, 1);
	}
}

// FUNCTION: LEGORACERS2 0x44e210
void cBodypartManager::CacheAllTheThingsThatNeedCaching()
{
	int i;
	int end;

	CacheAllHeadsThatNeedIt();
	end = m_unk0x460;
	for (i = end - 9; i < end; i++) {
		CacheTorso(i, 0, 1);
	}
	end = m_unk0x468;
	for (i = end - 9; i < end; i++) {
		CacheLegs(i, 1);
	}
	end = m_unk0x470;
	for (i = end - 9; i < end; i++) {
		CacheFace(i, 0, 1);
		CacheFace(i, 1, 1);
		CacheFace(i, 6, 1);
	}
}

// FUNCTION: LEGORACERS2 0x44e290
void cBodypartManager::TrashAllTheThingsThatNeedTrashing()
{
	int i;
	int end1;

	for (i = m_unk0x470 - 1, end1 = m_unk0x470 - 9; i >= end1; i--) {
		CacheFace(i, 6, 0);
		CacheFace(i, 1, 0);
		CacheFace(i, 0, 0);
	}
	for (i = m_unk0x468 - 1, end1 = m_unk0x468 - 9; i >= end1; i--) {
		CacheLegs(i, 0);
	}
	for (i = m_unk0x460 - 1, end1 = m_unk0x460 - 9; i >= end1; i--) {
		CacheTorso(i, 0, 0);
	}
	ClearHeadCache();
}
