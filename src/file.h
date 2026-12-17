#ifndef FILE_H
#define FILE_H

#include <windows.h>

// cFile access modes. PS2 names the type (FileAccessType); the enumerator names are ours.
enum FileAccessType { tFileRead = 0, tFileWrite = 1, tFileAll = 2, tFileAppend = 3 }; // count: PS2 OpenFile dispatches exactly 0..3 to Reading/Writing/All/Appending

// Values of cFile::UserFunc_GetFileSysMode() (UNSURE-NAME, op152; the PC callback 0x49ada0 always returns 3): from 2 up
// the compressed data archive is read through the chunk cache (0x4a4820); 3 = the shipped CD build, which writes no
// error log (0x4ab310) and runs the boot CD check (0x42ac90). cFileCat alone also tests modes 0 and 1.
enum eFileSysMode { tFileSysModeCompressed = 2, tFileSysModeCD = 3 };

// File handle (0x18 bytes). The methods at 0x4a21b0 - 0x4a2300 route through cFileCat (so a file
// can live inside GAMEDATA.DAT); the raw methods at 0x4a4570 - 0x4a4b80 talk to Win32 directly.
// SIZE 0x18
class cFile {
public:
	static int UserFunc_GetFileSysMode(); // 0x49ada0 (PS2 cFile::UserFunc_GetFileSysMode)
	cFile()
	{
		m_handle = 0;
		m_size = -1;
		m_offset = 0;
		m_pos = 0;
		m_unk0x10 = -1;
		m_compressed = 0;
	}

	// 0x4a21b0 - 0x4a2300 (filecat.cpp)
	cFile(const char* p_name, FileAccessType p_mode, int* p_result); // 0x4a21b0
	~cFile();                                              // 0x4a22d0, a jmp to CloseFile

	void OpenFile(const char* p_name, FileAccessType p_mode, int* p_result); // Open
	int Read(void* p_buf, int p_size, int p_flag);
	void CloseFile();
	int Size();
	int SeekCurrent(int p_delta); // relative
	static int FileExists(const char* p_name);                      // Exists

	// 0x4a4570 - 0x4a4b60 (file.cpp)
	BOOL OpenFileForReading(const char* p_name);                                     // 0x4a4570
	BOOL OpenFileForWriting(const char* p_name);                                   // 0x4a4620
	BOOL OpenFileForAll(const char* p_name);                                   // 0x4a46a0
	DWORD SeekEnd();                                                       // 0x4a4720
	DWORD Seek(int p_offset);                                              // 0x4a4740
	DWORD InternalSeekCurrent(LONG p_offset);                                      // 0x4a4790
	BOOL OpenFileForAppending(const char* p_name);                                   // 0x4a47b0
	BOOL ReadCompressed(void* p_buf, int p_size, int p_offset, int p_unk); // 0x4a49f0
	BOOL InternalRead(void* p_buf, DWORD p_size, int p_offset, int p_unk);         // 0x4a4a90
	BOOL ReadRaw(void* p_buf, DWORD p_size, int p_offset, int p_unk);      // 0x4a4ac0
	BOOL Write(const void* p_buf, DWORD p_size);                           // 0x4a4b00
	DWORD InternalSize();                                                       // 0x4a4b40
	void InternalCloseFile();                                                          // 0x4a4b60

	static int FUN_004a4b80(const char* p_name); // 0x4a4b80: raw exists (FindFirstFileA) // PS2? cFile::InternalSize

	HANDLE m_handle;   // 0x00
	int m_size;        // 0x04 size inside the archive, -1 for a loose file
	int m_offset;      // 0x08 offset of the file inside the archive
	int m_pos;         // 0x0c read position relative to m_offset
	int m_unk0x10;     // 0x10
	BOOL m_compressed; // 0x14 set when GameData.dat is redirected to GameData.gtc
	void ChangeFileExtension(const char*, const char*); // PS2 (no PC body; return type assumed)
	int GetToEndOfFile(); // PS2 (no PC body; return type assumed)
	int IsCatFile(); // PS2 (no PC body; return type assumed)
};

// One record of Compress.Inf
// SIZE 0x14
struct sCompressedChunkInfo {
	int m_offset;     // 0x00 offset of the chunk in GameData.gtc
	int m_compSize;   // 0x04 compressed size
	int m_paddedSize; // 0x08 size on disk; >= 0x20000 means stored uncompressed
	int m_unk0x0c;    // 0x0c
	int m_unk0x10;    // 0x10
};

// Cache of the most recently decompressed 0x20000-byte chunk of GameData.gtc. The class name is a guess.
// SIZE 0x14
class cCompressedChunkCache {
public:
	cCompressedChunkCache();  // 0x4a4820
	~cCompressedChunkCache(); // 0x4a48e0

	void LoadChunk(int p_index); // 0x4a4930

	int m_currentChunk;             // 0x00
	int m_numChunks;                // 0x04
	int m_filePos;                  // 0x08
	sCompressedChunkInfo* m_chunks; // 0x0c
	unsigned char* m_buffer;        // 0x10 0x20080 bytes
};

#endif // FILE_H
