#ifndef IMAGE_H
#define IMAGE_H

// Image loaded from / saved to a .tga file (unit 0x4f5480 - 0x4f5d40: "TGA::LoadFile"). Optional
// mip levels and three flags come from an "AIF1" block stored in the TGA image-ID field (.MIP
// files). The name and the layout are guesses.

#include "tgaflags.h"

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

// RGBA pixel, defined in tgargba.h (kept out of this widely included header: rule G10).
struct sTgaRgba;

// A bitmap in memory: pixels (all mip levels in one block), palette and format (PS2 cBitmap: inline constructor,
// GetMipMapData, GetRequiredMemory, ChangeTo4BitIfPossible; no destructor). The texture upload path takes it
// (PS2 cTexture::UploadBitmap(cBitmap&) = our cTexture slot 0x24) and makes dtor-less working copies of it
// (0x4d92a0's rescaled copy, 0x4ac130's 4x4 white texture), which free only what they allocated.
// SIZE 0x14
struct cBitmap {
	// Inline. 0x4c3d70 (emitted in the font unit) is an out-of-line copy of it or of the (implicit) cTGABitmap
	// constructor, called only in cFont::Load and cDisplay::CreateMipMaps / 0xdc; every other cTGABitmap local
	// (texture.cpp, terrain2.cpp) expands it. The nested share inside cTGABitmap() running out (I2; this body is
	// 101..111 IL, inl3): 0x4db650 calls it again with its real height-sampler sites; 0x4da5e0 / cFont::Load still
	// need ~20 / ~28 more candidate sites after the local (TGA-CTOR-SHARE).
	// FUNCTION: LEGORACERS2 0x4c3d70
	cBitmap()
	{
		m_palette = 0;
		m_data = 0;
		m_width = 0;
		m_height = 0;
		m_bpp = 0;
		m_levels = 1;
		m_flags.m_unk0 = 0x100;
		m_flags.m_bit9 = 0;
		m_flags.m_bit10 = 1;
		m_kind = -1;
	}

	// Bytes of pixel data over all mip levels at p_bytes per pixel, 0 = from m_bpp (PS2 cBitmap::GetRequiredMemory(int),
	// Textures.cpp multidef: size cleared, levels read, then the 0 test).
	int GetRequiredMemory(int p_bytes)
	{
		int size = 0;
		int levels = m_levels;
		if (p_bytes == 0) {
			p_bytes = m_bpp >> 3;
		}
		for (int i = 0; i < levels; i++) {
			size += (m_width >> (short) i) * (m_height >> (short) i) * p_bytes;
		}
		return size;
	}

	// Pixels of mip level p_level, p_bytes per pixel, 0 = from m_bpp (PS2 cBitmap::GetMipMapData(int, int), TGA
	// Reader.cpp: the body below; 0x4d8950 expands it).
	unsigned char* GetMipMapData(int p_level, int p_bytes = 0) const
	{
		if (p_bytes == 0) {
			p_bytes = m_bpp >> 3;
		}
		if (m_levels > 1) {
			int offset = 0;
			for (int i = 0; i < p_level; i++) {
				offset += (m_height >> (short) i) * (m_width >> (short) i) * p_bytes;
			}
			return m_data + offset;
		}
		return m_data;
	}

	// Field accessors (names not attested; inline, used by the font loader and the mip builder: inl3/fnt1 - their call
	// sites are what makes the original call 0x4c3d70 in cFont::Load and cDisplay::CreateMipMaps, TGA-CTOR-SHARE).
	unsigned char* GetPalette() const { return m_palette; }
	unsigned char* GetData() const { return m_data; }
	int GetWidth() const { return m_width; }
	int GetHeight() const { return m_height; }
	int GetBitsPerPixel() const { return m_bpp; }
	int GetLevels() const { return m_levels; }
	int GetKind() const { return m_kind; }
	void SetPalette(unsigned char* p) { m_palette = p; }
	void SetData(unsigned char* p) { m_data = p; }
	void SetWidth(short p) { m_width = p; }
	void SetHeight(short p) { m_height = p; }
	void SetBitsPerPixel(unsigned char p) { m_bpp = p; }
	void SetLevels(unsigned char p) { m_levels = p; }
	void SetKind(int p) { m_kind = p; }
	void SetPaletteSize(int p) { m_flags.m_unk0 = p; }
	void SetFlag9(int p) { m_flags.m_bit9 = p; }
	void SetFlag10(int p) { m_flags.m_bit10 = p; }
	void SetFlag11(int p) { m_flags.m_bit11 = p; }

	unsigned char* m_palette; // 0x00 256 RGBA entries (b, g, r, a) for m_kind 2
	unsigned char* m_data;    // 0x04 pixels
	short m_width;            // 0x08
	short m_height;           // 0x0a
	unsigned char m_bpp;      // 0x0c bits per pixel: 8, 16, 24 or 32
	unsigned char m_levels;   // 0x0d mip levels
	union {
		sTgaImageFlags m_flags;    // 0x0e
		unsigned short m_flagBits; // 0x0e bit 11 (0x800; byte 0x0f bit 3): has alpha
	};
	int m_kind; // 0x10 pixel layout: 0 RGBA bytes, 1 BGRA bytes / true colour, 2 palettised
	void ChangeTo4BitIfPossible(); // PS2 (no PC body; return type assumed)
};

// A bitmap loaded from / saved to a .tga or .MIP file (PS2 cTGABitmap : cBitmap; PS2 cBitmap::cBitmap() and
// cTGABitmap::cTGABitmap() are the same 120-byte body). Its destructor releases the pixels and the palette.
// The renderer's upload slots 0xe0 / 0xec take it (PS2 UploadTexture / UploadCubeTexture).
// SIZE 0x14
struct cTGABitmap : public cBitmap {
	void ReleaseBitmap(); // PS2 name (no PC body; return type not attested)
	~cTGABitmap(); // 0x4f5a00: FUN_004f59c0 (compiled to a jmp)

	void FUN_004f59c0(); // free the pixels and the palette

	// Pixels of mip level p_level (PS2 cTGABitmap::GetBitmapData(int, int); no PS2 body survives). Reads through
	// the getters and leaves through one return (0x4dac90 expands it eight times). The PS2 second parameter
	// (bytes per pixel) is left out: every spelling of it tried scores 99.74 (sco21).
	unsigned char* GetBitmapData(int p_level) const
	{
		int bytes = GetBitsPerPixel() >> 3;
		unsigned char* data;
		if (GetLevels() > 1) {
			int offset = 0;
			for (int i = 0; i < p_level; i++) {
				offset += (GetHeight() >> i) * (GetWidth() >> i) * bytes;
			}
			data = GetData() + offset;
		}
		else {
			data = GetData();
		}
		return data;
	}
	int LoadFile(const char* p_name, int p_unused);                 // load; 0 on failure
	int LoadHeader(const char* p_name);                                // save
	unsigned int GetPixelColor(int p_x, int p_y);                         // raw pixel
	sTgaRgba FUN_004f5cc0(int p_x, int p_y);                             // RGBA
	void SaveFile(const char* p_name); // PS2, unreferenced (no PC code) (hdr28)
};


#endif // IMAGE_H
