// cFile methods that route through cFileCat, the out-of-line sFileName methods, and cFileCat.
//
// One compilation unit (0x4a2190 - 0x4a2da0). It starts with the compiler-generated dynamic
// initialiser of maths.h's DOUBLE_PI (0x4a2190 jmp -> 0x4a21a0: this unit's copy at 0x578b08, pi at
// 0x535230); the next initialiser pair (start of the next unit) is at 0x4a2db0. The data shows the
// cFile/sFileName part and cFileCat are one file: the "~" literal used by 0x4a2380 (0x549900) sits
// between gCompressInfName/"Compress.Inf" (0x5498ec) and "FileList.Inf", and the DOUBLE_PI copy
// (0x578b08) lies between cFileCat's TempFileName and its instance (0x578b10).
#include "maths.h"
#include "file.h"

#include "filecat.h"
#include "memmanager.h"
#include "name.h"
#include "debug.h"

#include <string.h>

// GLOBAL: LEGORACERS2 0x5498ec
const char* gCompressInfName = "Compress.Inf";

// GLOBAL: LEGORACERS2 0x578908
char TempFileName[0x200]; // the original's object runs to its DOUBLE_PI copy at 0x578b08; a path copy target

// GLOBAL: LEGORACERS2 0x578b60
cFileCat* g_fileCat = 0;

// GLOBAL: LEGORACERS2 0x578b64
int g_fileCatInitialised = 0;

// FUNCTION: LEGORACERS2 0x4a21b0
cFile::cFile(const char* p_name, FileAccessType p_mode, int* p_result)
{
	m_handle = 0;
	m_size = -1;
	m_offset = 0;
	m_pos = 0;
	m_unk0x10 = -1;
	m_compressed = 0;
	OpenFile(p_name, p_mode, p_result);
}

// FUNCTION: LEGORACERS2 0x4a21f0
void cFile::OpenFile(const char* p_name, FileAccessType p_mode, int* p_result)
{
	int result;

	switch (p_mode) {
	case tFileRead:
		if (!cFileCat::GetFileCat()->OpenReleaseFile(p_name, result, this)) {
			result = OpenFileForReading(p_name);
			if (result) {
				cFileCat::GetFileCat()->RegisterFileForReading(p_name, this);
			}
		}
		break;
	case tFileWrite:
		result = OpenFileForWriting(p_name);
		break;
	case tFileAll:
		result = OpenFileForAll(p_name);
		break;
	case tFileAppend:
		result = OpenFileForAppending(p_name);
		break;
	}

	if (p_result) {
		*p_result = result;
	}
}

// FUNCTION: LEGORACERS2 0x4a2290
int cFile::Read(void* p_buf, int p_size, int p_flag)
{
	return cFileCat::GetFileCat()->ReadData(this, p_buf, p_size, p_flag);
}

// FUNCTION: LEGORACERS2 0x4a22b0
void cFile::CloseFile()
{
	cFileCat::GetFileCat()->CloseFile(this);
}

// FUNCTION: LEGORACERS2 0x4a22c0
int cFile::Size()
{
	return cFileCat::GetFileCat()->GetFileSize(this);
}

// FUNCTION: LEGORACERS2 0x4a22d0
cFile::~cFile()
{
	CloseFile();
}

// FUNCTION: LEGORACERS2 0x4a22e0
int cFile::SeekCurrent(int p_delta)
{
	return cFileCat::GetFileCat()->SeekCurrent(this, p_delta);
}

// FUNCTION: LEGORACERS2 0x4a2300
int cFile::FileExists(const char* p_name)
{
	return cFileCat::GetFileCat()->FileExists(p_name);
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
void sFileName::MakeNameTemporary()
{
	strcat(m_name, "~");
}

// FUNCTION: LEGORACERS2 0x4a23c0
char* sFileName::GetFileExtension() const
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

	return const_cast<char*>(&m_name[i + 1]);
}

// FUNCTION: LEGORACERS2 0x4a23e0
void sFileName::SetName(char* p_name)
{
	memset(m_name, 0, sizeof(m_name));
	strcpy(m_name, p_name);
}

// FUNCTION: LEGORACERS2 0x4a2420
void sFileName::GetSmallerName(String24& p_out)
{
	char* name = strrchr(m_name, '\\');
	if (!name) {
		name = m_name;
	}
	else {
		name++;
	}

	strncpy(p_out.m_name, name, 0x11);
	p_out.m_name[0x11] = '\0';

	char* ext = strrchr(p_out.m_name, '.');
	if (ext) {
		*ext = '\0';
	}
}

// FUNCTION: LEGORACERS2 0x4a2460
void sFileName::ConvertToUpperCase()
{
	for (int i = 0; i < 0x80; i++) {
		if (m_name[i] >= 'a' && m_name[i] <= 'z') {
			m_name[i] &= 0xdf;
		}
	}
}

// FUNCTION: LEGORACERS2 0x4a2480
void sFileName::GetFileName(sFileName& p_out, const char* p_name)
{
	strcpy(p_out.m_name, m_name);
	strcat(p_out.m_name, "\\");
	strcat(p_out.m_name, p_name);
}

// FUNCTION: LEGORACERS2 0x4a2500
cFileCat* cFileCat::GetFileCat()
{
	if (!g_fileCat) {
		static cFileCat FileCat;
		g_fileCat = &FileCat;
	}

	return g_fileCat;
}

// FUNCTION: LEGORACERS2 0x4a2560
cFileCat::cFileCat()
	: m_dataSize(0), m_uniqueNames(0), m_numUniqueNames(0), m_entries(0), m_numEntries(0), m_lastIndex(0),
	  m_dataPos(-1), m_flags(0)
{
	m_mode = cFile::UserFunc_GetFileSysMode();
	m_dataName = "GameData.Dat";
	m_listName = "FileList.Inf";
	m_compressName = gCompressInfName;
}

// FUNCTION: LEGORACERS2 0x4a25c0
void cFileCat::Initialise(int p_force)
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
		m_uniqueNames = (sFileName*) cMemorySystem::GetMemorySys()->GetMemory(0x400000, "cFileCat: Unique file list");

		int exists = FileExists(m_dataName) && FileExists(m_listName);
		if (!exists) {
			cFile data(m_dataName, tFileWrite, 0);
			cFile list(m_listName, tFileWrite, 0);
		}
		else {
			cFile list(m_listName, tFileRead, 0);
			int size = list.Size();
			m_entries = (sFileEntry*) cMemorySystem::GetMemorySys()->GetMemory(size, "cFileCat: File entry list");
			list.Read(m_entries, size, 1);
			m_numEntries = size / 0x88;

			for (i = 0; i < m_numEntries; i++) {
				m_entries[i].ConvertToUpperCase();
			}

			sFileEntry* entry = m_entries;
			m_numUniqueNames = m_numEntries;

			for (i = 0; i < m_numUniqueNames; i++, entry++) {
				m_uniqueNames[i] = *entry;
			}

			cMemorySystem* mm = cMemorySystem::GetMemorySys();
			mm->FreeMemory(m_entries);

			cFile data(m_dataName, tFileRead, 0);
			m_dataSize = data.Size();

			if (m_dataSize & 0x7ff) {
				Fatal("offset misaligned");
			}
		}
		break;
	}
	case tFileSysModeCompressed:
	case tFileSysModeCD: {
		cFile list(m_listName, tFileRead, 0);
		int size = list.Size();
		m_entries = (sFileEntry*) cMemorySystem::GetMemorySys()->GetMemory(size, "cFileCat: File entry list");
		list.Read(m_entries, size, 1);
		m_numEntries = size / 0x88;

		for (i = 0; i < m_numEntries; i++) {
			m_entries[i].ConvertToUpperCase();
		}

		m_dataFile.OpenFile(m_dataName, tFileRead, 0);
		break;
	}
	}
}

// FUNCTION: LEGORACERS2 0x4a2810
void cFileCat::RegisterFileForReading(const char* p_name, cFile* p_file)
{
	Initialise(0);

	switch (m_mode) {
	case 0:
		return;
	case 1:
		if (p_name == m_dataName || p_name == m_listName) {
			return;
		}

		strcpy(TempFileName, p_name);
		sFileName name(TempFileName);

		int i;
		for (i = 0; i < m_numUniqueNames; i++) {
			if (name.FUN_inline_EqualsNoCase(m_uniqueNames[i])) {
				break;
			}
		}

		if (i == m_numUniqueNames) {
			if (m_numUniqueNames >= 0x8000) {
				Fatal("cFileCat: Too many files");
			}

			m_uniqueNames[m_numUniqueNames] = name;
			m_numUniqueNames++;

			int size = p_file->Size();
			sFileEntry entry;
			entry.sFileName::operator=(name);
			entry.m_offset = m_dataSize;
			entry.m_size = size;

			cFile list(m_listName, tFileAppend, 0);
			list.Write(&entry, sizeof(entry));

			int padded = (size + 0x7ff) & ~0x7ff;
			void* buf = cMemorySystem::GetMemorySys()->GetMemory(padded, "cFileCat: File transfer buffer");
			if (padded > 0) {
				memset(buf, 0xc7, padded);
			}

			int pos = p_file->SeekCurrent(0);
			p_file->Read(buf, size, 1);
			p_file->Seek(pos);

			cFile data(m_dataName, tFileAppend, 0);
			data.Write(buf, padded);
			cMemorySystem::GetMemorySys()->FreeMemory(buf);
			m_dataSize += padded;
		}
		break;
	}
}

// FUNCTION: LEGORACERS2 0x4a2a30
int cFileCat::OpenReleaseFile(const char* p_name, int& p_found, cFile* p_file)
{
	if (m_mode < tFileSysModeCompressed) {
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

	Initialise(0);

	sFileName name(p_name);
	int start = m_lastIndex;
	if (start) {
		start--;
	}

	name.ConvertToUpperCase();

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
		p_found = 0;
		return 1;
	}

	p_file->m_size = entry->m_size;
	p_file->m_offset = entry->m_offset;
	p_file->m_pos = 0;
	p_found = 1;
	return 1;
}

// FUNCTION: LEGORACERS2 0x4a2ba0
int cFileCat::ReadData(cFile* p_file, void* p_buf, int p_size, int p_flag)
{
	int pos = p_file->m_offset + p_file->m_pos;

	if (p_file->m_size == -1) {
		return p_file->InternalRead(p_buf, p_size, pos, p_flag);
	}

	if (pos != m_dataPos && m_dataFile.m_compressed == 0) {
		m_dataFile.Seek(pos);
	}

	int result = m_dataFile.InternalRead(p_buf, p_size, pos, p_flag);
	p_file->m_pos += p_size;
	m_dataPos = p_file->m_offset + p_file->m_pos;
	return result;
}

// FUNCTION: LEGORACERS2 0x4a2c20
void cFileCat::CloseFile(cFile* p_file)
{
	if (p_file->m_size == -1) {
		p_file->InternalCloseFile();
	}
}

// FUNCTION: LEGORACERS2 0x4a2c40
int cFileCat::GetFileSize(cFile* p_file)
{
	if (p_file->m_size == -1) {
		return p_file->InternalSize();
	}

	return p_file->m_size;
}

// FUNCTION: LEGORACERS2 0x4a2c60
int cFileCat::FileExists(const char* p_name)
{
	if (m_mode < tFileSysModeCompressed || m_flags & 1) {
		return cFile::FindFileExists(p_name);
	}

	Initialise(0);

	sFileName name(p_name);
	name.ConvertToUpperCase();

	for (int i = 0; i < m_numEntries; i++) {
		if (name == m_entries[i]) {
			return 1;
		}
	}

	return 0;
}

// FUNCTION: LEGORACERS2 0x4a2d20
int cFileCat::SeekCurrent(cFile* p_file, int p_delta)
{
	if (p_file->m_size == -1) {
		return p_file->InternalSeekCurrent(p_delta);
	}

	int pos = p_file->m_pos + p_delta + p_file->m_offset;
	if (pos != m_dataPos && m_dataFile.m_compressed == 0) {
		m_dataFile.Seek(pos);
	}

	int newPos = p_file->m_pos += p_delta;
	m_dataPos = newPos + p_file->m_offset;
	return newPos;
}

// FUNCTION: LEGORACERS2 0x4a2d80
void cFileCat::SetFlags(unsigned int p_mask, int p_set)
{
	if (p_set) {
		m_flags |= p_mask;
	}
	else {
		m_flags &= ~p_mask;
	}
}
