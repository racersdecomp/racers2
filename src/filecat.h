#ifndef FILECAT_H
#define FILECAT_H

#include "file.h"
#include "name.h"

// FILELIST.INF record
struct sFileEntry : public sFileName {
	int m_offset; // 0x80 - offset into GAMEDATA.DAT
	int m_size;   // 0x84
};

// File catalogue: FILELIST.INF index over GAMEDATA.DAT.
class cFileCat {
public:
	cFileCat();

	static cFileCat* GetFileCat(); // GetMemorySys

	void Initialise(int p_force);
	void RegisterFileForReading(const char* p_name, cFile* p_file);
	int OpenReleaseFile(const char* p_name, int& p_found, cFile* p_file);
	int ReadData(cFile* p_file, void* p_buf, int p_size, int p_flag);
	void CloseFile(cFile* p_file);
	int GetFileSize(cFile* p_file);
	int FileExists(const char* p_name);
	int SeekCurrent(cFile* p_file, int p_delta);
	void FUN_004a2d80(unsigned int p_mask, int p_set);

	int m_mode;                 // 0x00
	const char* m_dataName;     // 0x04
	const char* m_listName;     // 0x08
	const char* m_compressName; // 0x0c
	int m_unk0x10;              // 0x10
	int m_dataSize;             // 0x14
	sFileName* m_uniqueNames;   // 0x18
	int m_numUniqueNames;       // 0x1c
	sFileEntry* m_entries;      // 0x20
	int m_numEntries;           // 0x24
	int m_lastIndex;            // 0x28
	cFile m_dataFile;           // 0x2c
	int m_dataPos;              // 0x44
	unsigned int m_flags;       // 0x48
	void AddFileToConcatBuild(const char*, int); // PS2 (no PC body; return type assumed)
	void ConvertMipToNomip(char*); // PS2 (no PC body; return type assumed)
	void ConvertNomipToMip(char*); // PS2 (no PC body; return type assumed)
	int IsMipFile(char*); // PS2 (no PC body; return type assumed)
	int IsNomipFile(char*); // PS2 (no PC body; return type assumed)
	void ReadFlags(); // PS2 (no PC body; return type assumed)
	void RemoveFileFromConcatBuild(const char*); // PS2 (no PC body; return type assumed)
	void SetFlags(unsigned int, int); // PS2 (no PC body; return type assumed)
	void StartANewConcatBuild(); // PS2 (no PC body; return type assumed)
};

extern const char* gCompressInfName; // "Compress.Inf"

#endif // FILECAT_H
