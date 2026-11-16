// cFile methods that route through cFileCat, the out-of-line sFileName methods, and cFileCat.
//
// One compilation unit (0x4a2190 - 0x4a2da0). It starts with the compiler-generated dynamic
// initialiser of maths.h's g_twoPi (0x4a2190 jmp -> 0x4a21a0: this unit's copy at 0x578b08, pi at
// 0x535230); the next initialiser pair (start of the next unit) is at 0x4a2db0. The data shows the
// cFile/sFileName part and cFileCat are one file: the "~" literal used by 0x4a2380 (0x549900) sits
// between g_compressInfName/"Compress.Inf" (0x5498ec) and "FileList.Inf", and the g_twoPi copy
// (0x578b08) lies between cFileCat's g_unk0x578908 and its instance (0x578b10).
#include "maths.h"
#include "file.h"

#include "filecat.h"
#include "memmanager.h"
#include "name.h"

#include <string.h>

// GLOBAL: LEGORACERS2 0x5498ec
const char* g_compressInfName = "Compress.Inf";

// GLOBAL: LEGORACERS2 0x578908
char g_unk0x578908[0x200]; // the original's object runs to its g_twoPi copy at 0x578b08; a path copy target

// GLOBAL: LEGORACERS2 0x578b60
cFileCat* g_fileCat = 0;

// GLOBAL: LEGORACERS2 0x578b64
int g_fileCatInitialised = 0;

// FUNCTION: LEGORACERS2 0x4a21b0
cFile::cFile(const char* p_name, int p_mode, int* p_result)
{
	m_handle = 0;
	m_size = -1;
	m_offset = 0;
	m_pos = 0;
	m_unk0x10 = -1;
	m_compressed = 0;
	FUN_004a21f0(p_name, p_mode, p_result);
}

// FUNCTION: LEGORACERS2 0x4a21f0
void cFile::FUN_004a21f0(const char* p_name, int p_mode, int* p_result)
{
	int result;

	switch (p_mode) {
	case 0:
		if (!cFileCat::FUN_004a2500()->FUN_004a2a30(p_name, &result, this)) {
			result = OpenRead(p_name);
			if (result) {
				cFileCat::FUN_004a2500()->FUN_004a2810(p_name, this);
			}
		}
		break;
	case 1:
		result = OpenCreate(p_name);
		break;
	case 2:
		result = OpenAlways(p_name);
		break;
	case 3:
		result = OpenAppend(p_name);
		break;
	}

	if (p_result) {
		*p_result = result;
	}
}

// FUNCTION: LEGORACERS2 0x4a2290
int cFile::FUN_004a2290(void* p_buf, int p_size, int p_flag)
{
	return cFileCat::FUN_004a2500()->FUN_004a2ba0(this, p_buf, p_size, p_flag);
}

// FUNCTION: LEGORACERS2 0x4a22b0
void cFile::FUN_004a22b0()
{
	cFileCat::FUN_004a2500()->FUN_004a2c20(this);
}

// FUNCTION: LEGORACERS2 0x4a22c0
int cFile::FUN_004a22c0()
{
	return cFileCat::FUN_004a2500()->FUN_004a2c40(this);
}

// FUNCTION: LEGORACERS2 0x4a22d0
cFile::~cFile()
{
	FUN_004a22b0();
}

// FUNCTION: LEGORACERS2 0x4a22e0
int cFile::FUN_004a22e0(int p_delta)
{
	return cFileCat::FUN_004a2500()->FUN_004a2d20(this, p_delta);
}

// FUNCTION: LEGORACERS2 0x4a2300
int cFile::FUN_004a2300(const char* p_name)
{
	return cFileCat::FUN_004a2500()->FUN_004a2c60(p_name);
}

// FUNCTION: LEGORACERS2 0x4a2320
sFileName::sFileName(const char* p_name)
{
	memset(m_name, 0, sizeof(m_name));
	strcpy(m_name, p_name);
}

// FUNCTION: LEGORACERS2 0x4a2360
sFileName::sFileName()
{
	memset(m_name, 0, sizeof(m_name));
}

// FUNCTION: LEGORACERS2 0x4a2380
void sFileName::FUN_004a2380()
{
	strcat(m_name, "~");
}

// FUNCTION: LEGORACERS2 0x4a23c0
char* sFileName::FUN_004a23c0()
{
	int i;
	for (i = 0; i < 0x80; i++) {
		if (m_name[i] == '.') {
			break;
		}
	}

	if (i == 0x80) {
		return NULL;
	}

	return &m_name[i + 1];
}

// FUNCTION: LEGORACERS2 0x4a23e0
void sFileName::FUN_004a23e0(const char* p_name)
{
	memset(m_name, 0, sizeof(m_name));
	strcpy(m_name, p_name);
}

// FUNCTION: LEGORACERS2 0x4a2420
void sFileName::FUN_004a2420(sName24* p_out)
{
	char* name = strrchr(m_name, '\\');
	if (!name) {
		name = m_name;
	}
	else {
		name++;
	}

	strncpy(p_out->m_name, name, 0x11);
	p_out->m_name[0x11] = '\0';

	char* ext = strrchr(p_out->m_name, '.');
	if (ext) {
		*ext = '\0';
	}
}

// FUNCTION: LEGORACERS2 0x4a2460
void sFileName::FUN_004a2460()
{
	for (int i = 0; i < 0x80; i++) {
		if (m_name[i] >= 'a' && m_name[i] <= 'z') {
			m_name[i] &= 0xdf;
		}
	}
}

// FUNCTION: LEGORACERS2 0x4a2480
void sFileName::FUN_004a2480(sFileName* p_out, const char* p_name)
{
	strcpy(p_out->m_name, m_name);
	strcat(p_out->m_name, "\\");
	strcat(p_out->m_name, p_name);
}

// FUNCTION: LEGORACERS2 0x4a2500
cFileCat* cFileCat::FUN_004a2500()
{
	if (!g_fileCat) {
		// GLOBAL: LEGORACERS2 0x578b10
		static cFileCat g_fileCatInstance;
		g_fileCat = &g_fileCatInstance;
	}

	return g_fileCat;
}

// FUNCTION: LEGORACERS2 0x4a2560
cFileCat::cFileCat()
	: m_dataSize(0), m_uniqueNames(0), m_numUniqueNames(0), m_entries(0), m_numEntries(0), m_lastIndex(0),
	  m_dataPos(-1), m_flags(0)
{
	m_mode = FUN_0049ada0();
	m_dataName = "GameData.Dat";
	m_listName = "FileList.Inf";
	m_compressName = g_compressInfName;
}

// FUNCTION: LEGORACERS2 0x4a25c0
void cFileCat::FUN_004a25c0(int p_force)
{
	int i;

	if (!p_force) {
		if (g_fileCatInitialised) {
			return;
		}

		g_fileCatInitialised = 1;
	}

	m_flags = 0;

	switch (m_mode) {
	case 0:
		return;
	case 1: {
		m_uniqueNames = (sFileName*) cMemManager::GetInstance()->Alloc(0x400000, "cFileCat: Unique file list");

		int exists = FUN_004a2c60(m_dataName) && FUN_004a2c60(m_listName);
		if (!exists) {
			cFile data(m_dataName, 1, 0);
			cFile list(m_listName, 1, 0);
		}
		else {
			cFile list(m_listName, 0, 0);
			int size = list.FUN_004a22c0();
			m_entries = (sFileEntry*) cMemManager::GetInstance()->Alloc(size, "cFileCat: File entry list");
			list.FUN_004a2290(m_entries, size, 1);
			m_numEntries = size / 0x88;

			for (i = 0; i < m_numEntries; i++) {
				m_entries[i].FUN_004a2460();
			}

			sFileEntry* entry = m_entries;
			m_numUniqueNames = m_numEntries;

			for (i = 0; i < m_numUniqueNames; i++, entry++) {
				m_uniqueNames[i] = *entry;
			}

			cMemManager* mm = cMemManager::GetInstance();
			mm->Free(m_entries);

			cFile data(m_dataName, 0, 0);
			m_dataSize = data.FUN_004a22c0();

			if (m_dataSize & 0x7ff) {
				FUN_004ab2a0("offset misaligned");
			}
		}
		break;
	}
	case 2:
	case 3: {
		cFile list(m_listName, 0, 0);
		int size = list.FUN_004a22c0();
		m_entries = (sFileEntry*) cMemManager::GetInstance()->Alloc(size, "cFileCat: File entry list");
		list.FUN_004a2290(m_entries, size, 1);
		m_numEntries = size / 0x88;

		for (i = 0; i < m_numEntries; i++) {
			m_entries[i].FUN_004a2460();
		}

		m_dataFile.FUN_004a21f0(m_dataName, 0, 0);
		break;
	}
	}
}

// FUNCTION: LEGORACERS2 0x4a2810
void cFileCat::FUN_004a2810(const char* p_name, cFile* p_file)
{
	FUN_004a25c0(0);

	switch (m_mode) {
	case 0:
		return;
	case 1:
		if (p_name == m_dataName || p_name == m_listName) {
			return;
		}

		strcpy(g_unk0x578908, p_name);
		sFileName name(g_unk0x578908);

		int i;
		for (i = 0; i < m_numUniqueNames; i++) {
			if (name.FUN_inline_EqualsNoCase(m_uniqueNames[i])) {
				break;
			}
		}

		if (i == m_numUniqueNames) {
			if (m_numUniqueNames >= 0x8000) {
				FUN_004ab2a0("cFileCat: Too many files");
			}

			m_uniqueNames[m_numUniqueNames] = name;
			m_numUniqueNames++;

			int size = p_file->FUN_004a22c0();
			sFileEntry entry;
			(sFileName&) entry = name;
			entry.m_offset = m_dataSize;
			entry.m_size = size;

			cFile list(m_listName, 3, 0);
			list.Write(&entry, sizeof(entry));

			int padded = (size + 0x7ff) & ~0x7ff;
			void* buf = cMemManager::GetInstance()->Alloc(padded, "cFileCat: File transfer buffer");
			if (padded > 0) {
				memset(buf, 0xc7, padded);
			}

			int pos = p_file->FUN_004a22e0(0);
			p_file->FUN_004a2290(buf, size, 1);
			p_file->Seek(pos);

			cFile data(m_dataName, 3, 0);
			data.Write(buf, padded);
			cMemManager::GetInstance()->Free(buf);
			m_dataSize += padded;
		}
		break;
	}
}

// FUNCTION: LEGORACERS2 0x4a2a30
int cFileCat::FUN_004a2a30(const char* p_name, int* p_found, cFile* p_file)
{
	if (m_mode < 2) {
		return 0;
	}

	if (p_name == m_dataName) {
		return 0;
	}

	if (p_name == m_listName) {
		return 0;
	}

	if (p_name == m_compressName) {
		return 0;
	}

	if (m_flags & 1) {
		return 0;
	}

	FUN_004a25c0(0);

	sFileName name(p_name);
	int start = m_lastIndex;
	if (start) {
		start--;
	}

	name.FUN_004a2460();

	sFileEntry* entry = 0;
	for (int i = 0; i < m_numEntries; i++) {
		int index = (i + start) % m_numEntries;
		if (name == m_entries[index]) {
			m_lastIndex = index;
			entry = &m_entries[index];
			break;
		}
	}

	if (!entry) {
		*p_found = 0;
		return 1;
	}

	p_file->m_size = entry->m_size;
	p_file->m_offset = entry->m_offset;
	p_file->m_pos = 0;
	*p_found = 1;
	return 1;
}

// FUNCTION: LEGORACERS2 0x4a2ba0
int cFileCat::FUN_004a2ba0(cFile* p_file, void* p_buf, int p_size, int p_flag)
{
	int pos = p_file->m_offset + p_file->m_pos;

	if (p_file->m_size == -1) {
		return p_file->Read(p_buf, p_size, pos, p_flag);
	}

	if (pos != m_dataPos && m_dataFile.m_compressed == 0) {
		m_dataFile.Seek(pos);
	}

	int result = m_dataFile.Read(p_buf, p_size, pos, p_flag);
	p_file->m_pos += p_size;
	m_dataPos = p_file->m_offset + p_file->m_pos;
	return result;
}

// FUNCTION: LEGORACERS2 0x4a2c20
void cFileCat::FUN_004a2c20(cFile* p_file)
{
	if (p_file->m_size == -1) {
		p_file->Close();
	}
}

// FUNCTION: LEGORACERS2 0x4a2c40
int cFileCat::FUN_004a2c40(cFile* p_file)
{
	if (p_file->m_size == -1) {
		return p_file->GetSize();
	}

	return p_file->m_size;
}

// FUNCTION: LEGORACERS2 0x4a2c60
int cFileCat::FUN_004a2c60(const char* p_name)
{
	if (m_mode < 2 || m_flags & 1) {
		return cFile::FUN_004a4b80(p_name);
	}

	FUN_004a25c0(0);

	sFileName name(p_name);
	name.FUN_004a2460();

	for (int i = 0; i < m_numEntries; i++) {
		if (name == m_entries[i]) {
			return 1;
		}
	}

	return 0;
}

// FUNCTION: LEGORACERS2 0x4a2d20
int cFileCat::FUN_004a2d20(cFile* p_file, int p_delta)
{
	if (p_file->m_size == -1) {
		return p_file->SeekCurrent(p_delta);
	}

	int pos = p_file->m_pos + p_delta + p_file->m_offset;
	if (pos != m_dataPos && m_dataFile.m_compressed == 0) {
		m_dataFile.Seek(pos);
	}

	p_file->m_pos += p_delta;
	m_dataPos = p_file->m_offset + p_file->m_pos;
	return p_file->m_pos;
}

// FUNCTION: LEGORACERS2 0x4a2d80
void cFileCat::FUN_004a2d80(unsigned int p_mask, int p_set)
{
	if (p_set) {
		m_flags |= p_mask;
	}
	else {
		m_flags &= ~p_mask;
	}
}
