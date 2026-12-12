#include "maths.h"
#include "image.h"
#include "tgargba.h"

#include "app.h"
#include "file.h"
#include "memmanager.h"
#include "debug.h"

#include <string.h>

// Compilation unit 0x4f5480 - 0x4f5d40 (the .tga image loader). 0x4f5480 (jmp thunk) / 0x4f5490:
// compiler-generated dynamic initialiser of this unit's copy of DOUBLE_PI (0x6e4e7c), from maths.h.
// Not annotated.

#define TGA_MIP_MAGIC 0x31464941 // "AIF1"

#ifndef min
#define min(a, b) (((a) < (b)) ? (a) : (b))
#endif

// FUNCTION: LEGORACERS2 0x4f54a0
int cTGABitmap::LoadFile(const char* p_name, int p_unused)
{
	sTgaHeader header;
	int remaining;
	struct {
		int m_result;
		sTgaMipInfo m_defaults;
	} open;
	unsigned char* data;
	char id[0x100];

	open.m_result = 0;
	open.m_defaults.m_magic = TGA_MIP_MAGIC;
	open.m_defaults.m_levels = 0;
	open.m_defaults.m_flag9 = 0;
	open.m_defaults.m_flag10 = 1;
	open.m_defaults.m_flag11 = 0;
	cFile file(p_name, 0, &open.m_result);
	if (open.m_result == 0) {
		return 0;
	}

	remaining = file.FUN_004a22c0() - 0x12;
	open.m_defaults.m_flag9 = 0;
	open.m_defaults.m_flag10 = 1;
	open.m_defaults.m_levels = 1;
	open.m_defaults.m_flag11 = 0;
	file.FUN_004a2290(&header, 0x12, 1);

	if (cApplication::GetApp()->VTable0x14()) {
		if (header.m_imageType != 1 && header.m_imageType != 3 && header.m_imageType != 2) {
			Fatal("'%s' is not an uncompressed palettised or true colour TGA", p_name);
		}
		if (header.m_bpp != 8 && header.m_bpp != 0x10 && header.m_bpp != 0x18 && header.m_bpp != 0x20) {
			Fatal("'%s' has %d bits per pixel (which is bad)", p_name, header.m_bpp);
		}
	}

	m_width = header.m_width;
	m_height = header.m_height;
	m_bpp = header.m_bpp;
	m_flagBits = ((((unsigned char*) &header.m_mapLength)[0] | ((unsigned char*) &header.m_mapLength)[1] << 8) & 0x1ff) ^ (m_flagBits & 0xfe00);

	if (cApplication::GetApp()->VTable0x14() && header.m_idLength > sizeof(id)) {
		Fatal("ID field too large in TGA");
	}
	file.FUN_004a2290(id, header.m_idLength, 1);
	remaining -= header.m_idLength;

	sTgaMipInfo* info = &open.m_defaults;
	if (header.m_idLength == 0x14) {
		info = (sTgaMipInfo*) id;
		if (info->m_magic != TGA_MIP_MAGIC) {
			info = &open.m_defaults;
		}
	}
	int bits = (((((info->m_flag11 & 1) << 1) | (info->m_flag10 & 1)) << 1 | (info->m_flag9 & 1)) << 9);
	m_flagBits = bits | (m_flagBits & 0xf1ff);
	int levels = info->m_levels;
	m_levels = levels;

	if (header.m_bpp == 8) {
		m_kind = 2;
		// UNSURE-REF: reference local reproduces original order; author intent unverified
		unsigned short& fb = m_flagBits;
		fb = (fb & 0xfe00) ^ 0x100;
		m_palette = (unsigned char*) cMemorySystem::GetMemorySys()->GetMemoryHigh(0x400, "Palette Data TGA::LoadFile");
		m_data = (unsigned char*) cMemorySystem::GetMemorySys()->GetMemoryHigh(FUN_inline_DataSize(), "BitMap Data TGA::LoadFile");
		file.FUN_004a2290(m_palette, (m_flagBits & 0x1ff) * (header.m_mapEntrySize >> 3), 1);
		remaining -= (m_flagBits & 0x1ff) * (header.m_mapEntrySize >> 3);
		switch (header.m_mapEntrySize) {
		case 0x18: {
			// Expand the 3-byte entries to 4 bytes in place, last first.
			int entry = header.m_mapEntrySize >> 3;
			unsigned char* src = m_palette + entry * 0xff;
			unsigned char* dst = m_palette + 0x3fc;
			int n = 0x100;
			do {
				dst[3] = 0;
				dst[2] = src[2];
				dst[1] = src[1];
				dst[0] = src[0];
				src -= entry;
				dst -= 4;
			} while (--n);
			int i = 0;
			do {
				i += 4;
				m_palette[i - 1] = 0xff;
			} while (i < 0x400);
			if (*(unsigned int*) (m_palette + 0x3fc) == 0xff000000) {
				m_palette[0x3ff] = 0;
			}
			break;
		}
		case 0x20:
			break;
		default:
			if (cApplication::GetApp()->VTable0x14() && header.m_imageType != 3) {
				Fatal("'%s' has %d bits per colour map entry (which is bad)", p_name, header.m_mapEntrySize);
			}
			break;
		}
		file.FUN_004a2290(GetMipMapData(0), min(remaining, FUN_inline_DataSize()), 1);
	}
	else {
		m_flagBits &= 0xfe00;
		m_kind = 1;
		m_palette = 0;
		data = (unsigned char*) cMemorySystem::GetMemorySys()->GetMemoryHigh(FUN_inline_DataSize(4), "BitMap Data TGA::LoadFile");
		m_data = data;
		if (header.m_bpp == 0x20) {
			m_flags.m_bit11 = 1;
		}
		int bytes = m_bpp >> 3;
		file.FUN_004a2290(GetMipMapData(0), min(remaining, FUN_inline_DataSize(bytes)), 1);
	}
	return 1;
}

// FUNCTION: LEGORACERS2 0x4f59c0
void cTGABitmap::FUN_004f59c0()
{
	// The pixel pointer goes through the mip-level accessor (orig: its dead `cmp al, 1`).

	unsigned char* data = GetMipMapData(0);
	if (data != 0) {
		cMemorySystem::GetMemorySys()->Free(data);
		m_data = 0;
	}
	unsigned char* palette = m_palette;
	if (palette != 0) {
		cMemorySystem::GetMemorySys()->Free(palette);
		m_palette = 0;
	}
}

// FUNCTION: LEGORACERS2 0x4f5a00
cTGABitmap::~cTGABitmap()
{
	FUN_004f59c0();
}

// FUNCTION: LEGORACERS2 0x4f5a10
int cTGABitmap::LoadHeader(const char* p_name)
{
	sTgaHeader header;
	int result;
	sTgaMipInfo info;
	int mip;

	info.m_magic = TGA_MIP_MAGIC;
	info.m_levels = 0;
	info.m_flag9 = 0;
	info.m_flag10 = 1;
	info.m_flag11 = 0;
	cFile file(p_name, 1, &result);
	mip = 0;
	int len = strlen(p_name);
	if (len > 4 && strcmp(p_name + len - 4, ".MIP") == 0) {
		mip = 1;
	}
	if (result == 1) {
		if (mip == 1) {
			header.m_mapEntrySize = 0x20;
			header.m_idLength = 0x14;
		}
		else {
			header.m_mapEntrySize = 0x18;
			header.m_idLength = 0;
		}
		header.m_mapLength = m_flagBits & 0x1ff;
		header.m_descriptor = 0;
		header.m_yOrigin = 0;
		header.m_xOrigin = 0;
		header.m_mapFirst = 0;
		header.m_bpp = m_bpp;
		header.m_width = m_width;
		header.m_height = m_height;
		if (header.m_bpp == 8) {
			header.m_colourMapType = 1;
			header.m_imageType = 1;
		}
		else {
			header.m_colourMapType = 0;
			header.m_imageType = 2;
		}
		file.Write(&header, 0x12);
		if (mip == 1) {
			unsigned int flags = m_flagBits;
			info.m_flag9 = (flags >> 9) & 1;
			info.m_flag10 = (flags >> 0xa) & 1;
			info.m_flag11 = (flags >> 0xb) & 1;
			info.m_levels = m_levels;
			file.Write(&info, 0x14);
		}
		if (header.m_colourMapType == 1) {
			for (int i = 0; i < (m_flagBits & 0x1ff); i++) {
				file.Write(m_palette + i * 4, header.m_mapEntrySize >> 3);
			}
		}
		file.Write(GetMipMapData(0), FUN_inline_DataSize());
		return 1;
	}
	return 0;
}

// FUNCTION: LEGORACERS2 0x4f5c40
unsigned int cTGABitmap::GetPixelColor(int p_x, int p_y)
{
	unsigned char* data = GetMipMapData(0);
	int bytes = m_bpp >> 3;
	int row = m_width * bytes;
	switch (bytes) {
	case 1:
		return data[row * p_y + p_x];
	case 3:
	{
		unsigned int c = *(unsigned int*) (data + row * p_y + p_x);
		((unsigned char*) &c)[3] = 0xff;
		return c;
	}
	case 4:
		return *(unsigned int*) (data + row * p_y + p_x);
	}
	Fatal("Type of bitmap Unknown.");
	return 0xffffffff;
}

// FUNCTION: LEGORACERS2 0x4f5cc0
sTgaRgba cTGABitmap::FUN_004f5cc0(int p_x, int p_y)
{
	int bytes = m_bpp >> 3;
	if (bytes != 1) {
		if (bytes > 2 && bytes <= 4) {
			return sTgaRgba(GetPixelColor(p_x, p_y));
		}
		Fatal("Type of bitmap Unknown.");
		return sTgaRgba(0xff, 0xff, 0xff, 0xff);
	}
	sTgaRgba colour = ((sTgaRgba*) m_palette)[GetPixelColor(p_x, p_y)];
	return colour;
}
