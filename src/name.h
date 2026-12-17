#ifndef NAME_H
#define NAME_H

// Fixed-size name strings. String24's out-of-line members are in name.cpp; sFileName's are in
// filewrap.cpp (they sit in the same compilation unit as the cFile wrappers and cFileCat).

// 0x18-byte name.
// SIZE 0x18
struct String24 {
	String24();                   // 0x4a2170: clear
	String24(const char* p_name); // 0x4a2130: clear and copy

	char* GetString() { return m_name; } // op63: was effectspawner.cpp's file-local accessor. UNSURE-NAME
	// PS2 String24::operator==(const String24&) const (out of line there, Object Control.cpp). FUN_inline_Equals below
	// is the same compare taking a pointer; sites are not renamed yet (hdr2 son106).
	int operator==(const String24& p_other) const { return FUN_inline_Equals(&p_other); }
	int FUN_inline_Equals(const String24* p_other) const
	{
		for (int i = 0; i < 0x18; i++) {
			if (p_other->m_name[i] != m_name[i]) {
				return 0;
			}

			if (!m_name[i]) {
				break;
			}
		}

		return 1;
	}

	char m_name[0x18]; // 0x00
};

// 0x80-byte file name, compared as 32 dwords.
// SIZE 0x80
struct sFileName {
	sFileName();                   // 0x4a2360: clear
	sFileName(const char* p_name); // 0x4a2320: clear and copy

	void MakeNameTemporary();                                        // append "~"
	char* GetFileExtension() const;                                       // extension (after the first '.'), or NULL
	void SetName(char* p_name);                      // clear and copy (assign)
	void GetSmallerName(String24& p_out);                          // base name: no directory, no extension, max 17 chars
	void FUN_004a2460();                                        // upper-case in place // PS2? sDirectoryName::sDirectoryName
	void GetFileName(sFileName& p_out, const char* p_name);    // p_out = this + "\\" + p_name

	int operator==(const sFileName& p_other) const
	{
		const int* a = (const int*) m_name;
		const int* b = (const int*) p_other.m_name;
		for (; a < (const int*) (m_name + sizeof(m_name)); a++, b++) {
			if (*a != *b) {
				return 0;
			}
		}
		return 1;
	}

	int FUN_inline_EqualsNoCase(const sFileName& p_other) const
	{
		for (int i = 0;;) {
			char a = m_name[i];
			char b = p_other.m_name[i];
			if (a >= 'a' && a <= 'z') {
				a &= 0xdf;
			}
			if (b >= 'a' && b <= 'z') {
				b &= 0xdf;
			}
			if (a != b) {
				return 0;
			}
			if (!m_name[i]) {
				return 1;
			}
			if (++i >= 0x80) {
				return 1;
			}
		}
	}

	char m_name[0x80]; // 0x00
	void ConvertToUpperCase(); // PS2, unreferenced (no PC code) (hdr28)
	int IsTemporary() const; // PS2, unreferenced (no PC code) (hdr28)
	void MakeNamePermanent(); // PS2, unreferenced (no PC code) (hdr28)
};

// A file name kept in raw char[0x80] storage, read or assigned as an sFileName. Description records that are built
// on the stack keep their names this way (sInitGeneralStatic::m_model, sInitLegoUniqueBlocks): the original runs no
// sFileName constructor for them (0x404260 copies the model with rep movsd; sFileName() is out of line, 0x4a2360).
// Measured PC form, recorded in research/pc_ps2_divergence.md (op166). UNSURE-NAME
inline sFileName& AsFileName(char* p_storage)
{
	return *(sFileName*) p_storage;
}

// Pooled empty string literal (0x553888, defined in carbuilder.cpp). C linkage: the C vorbis
// code (third_party/xiph time0.c) returns this same empty name.
extern "C" char g_emptyName[];

#endif // NAME_H
