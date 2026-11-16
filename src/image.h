#ifndef IMAGE_H
#define IMAGE_H

// Image loaded from / saved to a .tga file (unit 0x4f5480 - 0x4f5d40: "TGA::LoadFile"). Optional
// mip levels and three flags come from an "AIF1" block stored in the TGA image-ID field (.MIP
// files). The name and the layout are guesses.

// Flags at +0x0e: bits 0-8 palette size, bit 9 / 10 / 11 from the AIF1 block (bit 11 is also set
// for 32-bit images).
struct sTgaImageFlags {
	unsigned short m_unk0 : 9; // palette size
	unsigned short m_bit9 : 1;
	unsigned short m_bit10 : 1;
	unsigned short m_bit11 : 1;
	unsigned short m_bit12 : 1; // match-only: keeps the declaration count (file-context tie of 0x450e70, rule G10)
};

// TGA file header.
#pragma pack(push, 1)
// SIZE 0x12
struct sTgaHeader {
	unsigned char m_idLength;      // 0x00
	unsigned char m_colourMapType; // 0x01
	unsigned char m_imageType;     // 0x02 1 palettised, 2 true colour, 3 grey
	unsigned short m_mapFirst;     // 0x03
	unsigned short m_mapLength;    // 0x05
	unsigned char m_mapEntrySize;  // 0x07 bits
	unsigned short m_xOrigin;      // 0x08
	unsigned short m_yOrigin;      // 0x0a
	short m_width;                 // 0x0c
	short m_height;                // 0x0e
	unsigned char m_bpp;           // 0x10
	unsigned char m_descriptor;    // 0x11
};
#pragma pack(pop)

// The extension block in the image-ID field ("AIF1").
// SIZE 0x14
struct sTgaMipInfo {
	int m_magic;  // 0x00 'AIF1'
	int m_levels; // 0x04 mip levels
	int m_flag9;  // 0x08
	int m_flag10; // 0x0c
	int m_flag11; // 0x10
};

// SIZE 0x14
struct sTgaImage {
	sTgaImage()
	{
		m_palette = 0;
		m_data = 0;
		m_width = 0;
		m_height = 0;
		m_unk0x0c = 0;
		m_unk0x0d = 1;
		m_flags.m_unk0 = 0x100;
		m_flags.m_bit9 = 0;
		m_flags.m_bit10 = 1;
		m_unk0x10 = -1;
	}
	~sTgaImage(); // 0x4f5a00: FUN_004f59c0 (compiled to a jmp)

	void FUN_004f59c0(); // free the pixels and the palette

	int FUN_004f54a0(const char* p_name, int p_unused);                 // load; 0 on failure
	int FUN_004f5a10(const char* p_name);                                // save
	unsigned int FUN_004f5c40(int p_x, int p_y);                         // raw pixel
	unsigned char* FUN_004f5cc0(unsigned char* p_out, int p_x, int p_y); // RGBA (a by-value 4-byte class in the original), returns p_out

	// Bytes of pixel data over all mip levels at p_bytes per pixel.
	int FUN_inline_DataSize(int p_bytes)
	{
		int size = 0;
		for (int i = 0; i < m_unk0x0d; i++) {
			size += (m_width >> (short) i) * (m_height >> (short) i) * p_bytes;
		}
		return size;
	}
	int FUN_inline_DataSize()
	{
		int levels = m_unk0x0d;
		int bytes = m_unk0x0c >> 3;
		int size = 0;
		for (int i = 0; i < levels; i++) {
			size += (m_width >> (short) i) * (m_height >> (short) i) * bytes;
		}
		return size;
	}

	// Pixels of mip level p_level.
	unsigned char* FUN_inline_Level(int p_level)
	{
		if (m_unk0x0d == 1) {
			return m_data;
		}
		int offset = 0;
		for (int i = 0; i < p_level; i++) {
			offset += (m_width >> (short) i) * (m_height >> (short) i) * (m_unk0x0c >> 3);
		}
		return m_data + offset;
	}

	unsigned char* m_palette; // 0x00 256 RGBA entries
	unsigned char* m_data;    // 0x04
	short m_width;            // 0x08
	short m_height;           // 0x0a
	unsigned char m_unk0x0c;  // 0x0c bits per pixel
	unsigned char m_unk0x0d;  // 0x0d mip levels
	union {
		sTgaImageFlags m_flags;     // 0x0e
		unsigned short m_flagBits; // 0x0e
	};
	int m_unk0x10; // 0x10 1 true colour, 2 palettised
};

// The same layout with an out-of-line constructor (0x4c3d70, font.cpp) and no destructor of its own: the
// image the font loader and the mip builder (cDisplay::VTable0x0d8) work on, destroyed as an sTgaImage.
// SIZE 0x14
struct sFontTga {
	sFontTga(); // 0x4c3d70

	unsigned char* m_palette; // 0x00
	unsigned char* m_data;    // 0x04
	short m_width;            // 0x08
	short m_height;           // 0x0a
	unsigned char m_bpp;      // 0x0c
	unsigned char m_levels;   // 0x0d
	sTgaImageFlags m_flags;   // 0x0e
	int m_kind;               // 0x10
};

#endif // IMAGE_H
