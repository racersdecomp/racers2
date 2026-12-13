#include "display.h"
#include "app.h"
#include "maths.h"
#include "renderer.h"
#include "renderstate.h"
#include "texture.h"

#include "file.h"
#include "image.h"
#include "memmanager.h"

// LIBRARY: LEGORACERS2 0x52ded6
// _strupr

// LIBRARY: LEGORACERS2 0x5252f6
// _D3DXLoadSurfaceFromSurface@32

#include <d3dx8tex.h>
#include <stdlib.h>
#include <string.h>
#include "memops.h"
#include "asmmem.h"

// Options of a bitmap read from its .BIF file by FUN_004da9f0 (private to this unit).
// SIZE 0x14
struct sMipOptions {
	int m_magic;     // 0x00 "AIF1"
	int m_maxLevel;  // 0x04 MIP_MAPS (100: no limit)
	int m_recommend; // 0x08 RECOMMEND_COMPRESSION
	int m_allow;     // 0x0c ALLOW_COMPRESSION
	int m_alpha;     // 0x10 ALPHA_CHANNEL

	int GetRecommend() const { return m_recommend; }
	int GetAllow() const { return m_allow; }
	int GetAlpha() const { return m_alpha; }
};

int FUN_004da9f0(const char* p_name, sMipOptions* p_options);


// Zero fill with the destination in a block local (the sequence display.cpp uses as well).
#define ZERO_MEMORY(p_dst, p_size, p_label)                                                       	{                                                                                              		void* zeroDst = (p_dst);                                                                   		__asm mov edx, p_size __asm mov eax, 0 __asm mov ecx, edx __asm mov edi, zeroDst          		__asm shr ecx, 2 __asm jecxz p_label##_bytes __asm rep stosd __asm p_label##_bytes:        		__asm mov ecx, edx __asm and ecx, 3 __asm je p_label##_done __asm rep stosb                		__asm p_label##_done:                                                                      	}

// Texture management of the display (0x4d87e0 - 0x4dc570): texture slots (cTexture), the table of
// texture entries at cDisplay+0x23960, size and format choices. The class is declared in display.h.


#pragma comment(lib, "d3dx8.lib")

int FUN_004dabe0(const char* p_haystack, const char* p_needle, int* p_out);
// A palette entry / averaged colour of the mip builder (bytes b, g, r, a).
struct sMipColour {
	unsigned char m_b; // 0x00
	unsigned char m_g; // 0x01
	unsigned char m_r; // 0x02
	unsigned char m_a; // 0x03
};

// GLOBAL: LEGORACERS2 0x54acdc
D3DCUBEMAP_FACES g_unk0x54acdc[6] = {
	D3DCUBEMAP_FACE_POSITIVE_X, D3DCUBEMAP_FACE_NEGATIVE_X, D3DCUBEMAP_FACE_POSITIVE_Y,
	D3DCUBEMAP_FACE_NEGATIVE_Y, D3DCUBEMAP_FACE_POSITIVE_Z, D3DCUBEMAP_FACE_NEGATIVE_Z
};

// GLOBAL: LEGORACERS2 0x67bb6c
HRESULT g_unk0x67bb6c;

// FUNCTION: LEGORACERS2 0x4d8800
void cDisplay::FUN_004d8800(int p_value)
{
	sTextureEntry* entry = &m_entries[m_numEntries];
	if (m_numEntries < 0x40) {
		entry->m_unk0x04 = 0;
		entry->m_unk0x00 = p_value;
		entry->m_sub.FUN_004ae660(p_value);
		m_numEntries++;
	}
}

// FUNCTION: LEGORACERS2 0x4d8840
int cDisplay::FUN_004d8840()
{
	int formats[13] = {
		D3DFMT_R8G8B8, D3DFMT_A8R8G8B8, D3DFMT_X8R8G8B8, D3DFMT_R5G6B5, D3DFMT_X1R5G5B5, D3DFMT_A1R5G5B5,
		D3DFMT_A4R4G4B4, D3DFMT_X4R4G4B4, D3DFMT_DXT1, D3DFMT_DXT2, D3DFMT_DXT3, D3DFMT_DXT4, D3DFMT_DXT5
	};
	int* format = formats;
	for (int n = 13; n != 0; n--, format++) {
		int type = *format;
		if (m_d3d->CheckDeviceFormat(m_curAdapter->m_adapter, D3DDEVTYPE_HAL, m_mode.Format, 0, D3DRTYPE_TEXTURE, (D3DFORMAT) type) == 0) {
			FUN_004d8800(type);
		}
	}
	for (int i = 0; i < 8; i++) {
		int index = FUN_004da240(i, 1, 0);
		sTextureEntry* entry = &m_entries[index];
		m_unk0x824[8 + i] = entry;
		index = FUN_004da240(i, 0, entry->m_unk0x04);
		m_unk0x824[i] = &m_entries[index];
	}
	return 1;
}

// Size and pixels of one mip level of an image (the level is a short, as the original's shifts show).
inline short FUN_inline_TexWidth(const cBitmap* p_image, short p_level)
{
	return p_image->GetWidth() >> p_level;
}

inline short FUN_inline_TexHeight(const cBitmap* p_image, short p_level)
{
	return p_image->GetHeight() >> p_level;
}

inline void* FUN_inline_TexLevel(const cBitmap* p_image, int p_level)
{
	int bytes = p_image->GetBitsPerPixel() >> 3;
	if (p_image->GetLevels() > 1) {
		int offset = 0;
		for (int i = 0; i < p_level; i++) {
			offset += FUN_inline_TexWidth(p_image, i) * FUN_inline_TexHeight(p_image, i) * bytes;
		}

		return (char*) p_image->GetData() + offset;
	}

	return p_image->GetData();
}

// FUNCTION: LEGORACERS2 0x4d8950
void cDisplay::FUN_004d8950(const cBitmap* p_src, cBitmap* p_dst)
{
	// Point-sampled resize of every mip level of p_src into p_dst (8 or 32 bits per pixel).
	int levels;
	if (p_src->GetLevels() < p_dst->GetLevels()) {
		levels = p_src->GetLevels();
	}
	else {
		levels = p_dst->GetLevels();
	}

	int level;
	int stepX;
	int stepY;
	unsigned int y;
	if (p_src->GetBitsPerPixel() == 8) {
		for (level = 0; level < levels; level++) {
			unsigned char* dst = (unsigned char*) FUN_inline_TexLevel(p_dst, level);
			unsigned char* src = (unsigned char*) FUN_inline_TexLevel(p_src, level);
			stepX = (FUN_inline_TexWidth(p_src, level) << 16) / FUN_inline_TexWidth(p_dst, level);
			stepY = (FUN_inline_TexHeight(p_src, level) << 16) / FUN_inline_TexHeight(p_dst, level);
			y = 0;
			for (int rows = FUN_inline_TexHeight(p_dst, level); rows > 0; rows--) {
				unsigned char* line = src + FUN_inline_TexWidth(p_src, level) * (y >> 16);
				unsigned int x = 0;
				for (int n = FUN_inline_TexWidth(p_dst, level); n > 0; n--) {
					*dst++ = line[x >> 16];
					x += stepX;
				}

				y += stepY;
			}
		}
	}
	else {
		for (level = 0; level < levels; level++) {
			unsigned int* dst = (unsigned int*) FUN_inline_TexLevel(p_dst, level);
			unsigned int* src = (unsigned int*) FUN_inline_TexLevel(p_src, level);
			stepX = (FUN_inline_TexWidth(p_src, level) << 16) / FUN_inline_TexWidth(p_dst, level);
			stepY = (FUN_inline_TexHeight(p_src, level) << 16) / FUN_inline_TexHeight(p_dst, level);
			y = 0;
			for (int rows = FUN_inline_TexHeight(p_dst, level); rows > 0; rows--) {
				unsigned int* line = src + FUN_inline_TexWidth(p_src, level) * (y >> 16);
				unsigned int x = 0;
				for (int n = FUN_inline_TexWidth(p_dst, level); n > 0; n--) {
					*dst++ = line[x >> 16];
					x += stepX;
				}

				y += stepY;
			}
		}
	}
}

// FUNCTION: LEGORACERS2 0x4d8c90
void cDisplay::FUN_004d8c90(int p_level, cBitmap* p_source, sTextureEntry* p_entry, D3DLOCKED_RECT* p_rect)
{
	// Converts one mip level of a 32-bit (RGBA or BGRA byte order) or 8-bit palettised source
	// image into the locked surface, in the 16- or 32-bit format described by p_entry.
	cTextureEntrySub* pixelFormat = &p_entry->m_sub;
	unsigned int rShift = pixelFormat->m_rBits;
	unsigned int gShift = pixelFormat->m_gBits;
	unsigned int bShift = pixelFormat->m_bBits;
	unsigned int aShift = pixelFormat->m_aBits;
	unsigned int rPos = pixelFormat->m_rShift;
	unsigned int gPos = pixelFormat->m_gShift;
	unsigned int bPos = pixelFormat->m_bShift;
	unsigned int aPos = pixelFormat->m_aShift;
	int bytes = pixelFormat->m_bytes;
	unsigned int rows = p_source->GetHeight() >> (short) p_level;
	unsigned int width = p_source->GetWidth() >> (short) p_level;
	int pixelBytes = p_source->GetBitsPerPixel() >> 3;
	unsigned char* src;
	if (p_source->GetLevels() > 1) {
		int offset = 0;
		for (int i = 0; i < p_level; i++) {
			offset += (p_source->GetWidth() >> (short) i) * (p_source->GetHeight() >> (short) i) * pixelBytes;
		}
		src = (unsigned char*) p_source->GetData() + offset;
	}
	else {
		src = (unsigned char*) p_source->GetData();
	}
	unsigned char* dst = (unsigned char*) p_rect->pBits;
	int skip = p_rect->Pitch - width * bytes;
	int n;
	switch (p_source->GetKind()) {
	case 0:
		// the pixel loops below are hand-written assembly in the original
		switch (bytes) {
		case 2:
			__asm {
				mov esi, src
				mov edi, dst
				mov edx, rows
			rgba2Row:
				push edx
				mov edx, width
			rgba2Pix:
				movzx eax, byte ptr [esi]
				mov ecx, rShift
				shr eax, cl
				mov ecx, rPos
				shl eax, cl
				movzx ebx, byte ptr [esi + 1]
				mov ecx, gShift
				shr ebx, cl
				mov ecx, gPos
				shl ebx, cl
				or eax, ebx
				movzx ebx, byte ptr [esi + 2]
				mov ecx, bShift
				shr ebx, cl
				mov ecx, bPos
				shl ebx, cl
				or eax, ebx
				movzx ebx, byte ptr [esi + 3]
				mov ecx, aShift
				shr ebx, cl
				mov ecx, aPos
				shl ebx, cl
				or eax, ebx
				add esi, 4
				mov word ptr [edi], ax
				add edi, 2
				dec edx
				jne rgba2Pix
				pop edx
				add edi, skip
				dec edx
				jne rgba2Row
			}
			break;
		case 4:
			__asm {
				mov esi, src
				mov edi, dst
				mov edx, rows
			rgba4Row:
				push edx
				mov edx, width
			rgba4Pix:
				movzx eax, byte ptr [esi]
				mov ecx, rShift
				shr eax, cl
				mov ecx, rPos
				shl eax, cl
				movzx ebx, byte ptr [esi + 1]
				mov ecx, gShift
				shr ebx, cl
				mov ecx, gPos
				shl ebx, cl
				or eax, ebx
				movzx ebx, byte ptr [esi + 2]
				mov ecx, bShift
				shr ebx, cl
				mov ecx, bPos
				shl ebx, cl
				or eax, ebx
				movzx ebx, byte ptr [esi + 3]
				mov ecx, aShift
				shr ebx, cl
				mov ecx, aPos
				shl ebx, cl
				or eax, ebx
				add esi, 4
				mov [edi], eax
				add edi, 4
				dec edx
				jne rgba4Pix
				pop edx
				add edi, skip
				dec edx
				jne rgba4Row
			}
			break;
		}
		break;
	case 1:
		switch (bytes) {
		case 2:
			__asm {
				mov esi, src
				mov edi, dst
				mov edx, rows
			bgra2Row:
				push edx
				mov edx, width
			bgra2Pix:
				movzx eax, byte ptr [esi + 2]
				mov ecx, rShift
				shr eax, cl
				mov ecx, rPos
				shl eax, cl
				movzx ebx, byte ptr [esi + 1]
				mov ecx, gShift
				shr ebx, cl
				mov ecx, gPos
				shl ebx, cl
				or eax, ebx
				movzx ebx, byte ptr [esi]
				mov ecx, bShift
				shr ebx, cl
				mov ecx, bPos
				shl ebx, cl
				or eax, ebx
				movzx ebx, byte ptr [esi + 3]
				mov ecx, aShift
				shr ebx, cl
				mov ecx, aPos
				shl ebx, cl
				or eax, ebx
				add esi, 4
				mov word ptr [edi], ax
				add edi, 2
				dec edx
				jne bgra2Pix
				pop edx
				add edi, skip
				dec edx
				jne bgra2Row
			}
			break;
		case 4:
			__asm {
				mov esi, src
				mov edi, dst
				mov edx, rows
			bgra4Row:
				push edx
				mov edx, width
			bgra4Pix:
				movzx eax, byte ptr [esi + 2]
				mov ecx, rShift
				shr eax, cl
				mov ecx, rPos
				shl eax, cl
				movzx ebx, byte ptr [esi + 1]
				mov ecx, gShift
				shr ebx, cl
				mov ecx, gPos
				shl ebx, cl
				or eax, ebx
				movzx ebx, byte ptr [esi]
				mov ecx, bShift
				shr ebx, cl
				mov ecx, bPos
				shl ebx, cl
				or eax, ebx
				movzx ebx, byte ptr [esi + 3]
				mov ecx, aShift
				shr ebx, cl
				mov ecx, aPos
				shl ebx, cl
				or eax, ebx
				add esi, 4
				mov [edi], eax
				add edi, 4
				dec edx
				jne bgra4Pix
				pop edx
				add edi, skip
				dec edx
				jne bgra4Row
			}
			break;
		}
		break;
	case 2: {
		unsigned int palette[256];
		unsigned char* entry = (unsigned char*) p_source->GetPalette();
		// original hand-written asm
		__asm {
			mov esi, entry
			lea edi, palette
			mov edx, 0x100
		palLoop:
			movzx ebx, byte ptr [esi]
			mov ecx, bShift
			shr ebx, cl
			mov ecx, bPos
			movzx eax, byte ptr [esi + 1]
			shl ebx, cl
			mov ecx, gShift
			shr eax, cl
			mov ecx, gPos
			shl eax, cl
			or ebx, eax
			movzx eax, byte ptr [esi + 2]
			mov ecx, rShift
			shr eax, cl
			mov ecx, rPos
			shl eax, cl
			or ebx, eax
			movzx eax, byte ptr [esi + 3]
			mov ecx, aShift
			shr eax, cl
			mov ecx, aPos
			shl eax, cl
			or ebx, eax
			add esi, 4
			mov [edi], ebx
			add edi, 4
			dec edx
			jne palLoop
		}
		switch (bytes) {
		case 2:
			__asm {
				lea ebx, palette
				mov esi, src
				mov edi, dst
				mov edx, rows
			pal2Row:
				push edx
				mov edx, width
			pal2Pix:
				movzx eax, byte ptr [esi]
				inc esi
				mov eax, [ebx + eax*4]
				mov word ptr [edi], ax
				add edi, 2
				dec edx
				jne pal2Pix
				pop edx
				add edi, skip
				dec edx
				jne pal2Row
			}
			break;
		case 4:
			__asm {
				lea ebx, palette
				mov esi, src
				mov edi, dst
				mov edx, rows
			pal4Row:
				push edx
				mov edx, width
			pal4Pix:
				movzx eax, byte ptr [esi]
				inc esi
				mov eax, [ebx + eax*4]
				mov [edi], eax
				add edi, 4
				dec edx
				jne pal4Pix
				pop edx
				add edi, skip
				dec edx
				jne pal4Row
			}
			break;
		}
		break;
	}
	}
}

// FUNCTION: LEGORACERS2 0x4d9030
int cDisplay::FUN_004d9030(unsigned int p_width, unsigned int p_height)
{
	if (p_width < p_height) {
		p_height = p_width;
	}
	int levels = 0;
	for (; (int) p_height >= 4; p_height = (int) p_height >> 1) {
		levels++;
	}
	return levels;
}

// FUNCTION: LEGORACERS2 0x4d9050
int cDisplay::FUN_004d9050(cTexture* p_texture, int p_flag)
{
	if (p_texture->m_d3d.m_cube == 1 || p_texture->m_d3d.m_bit2 == 1) {
		p_flag = 0;
	}
	if (p_texture->m_d3d.m_bit2 == 1) {
		p_texture->m_d3d.m_bit4 = 0;
	}
	else {
		sTextureEntry* entry = m_unk0x824[p_texture->m_d3d.m_format];
		sTextureEntry* other;
		if (p_flag == 1) {
			other = m_unk0x824[8 + p_texture->m_d3d.m_format];
		}
		else {
			other = entry;
		}
		p_texture->m_d3d.m_bit4 = other != entry;
		if (p_texture->m_d3d.m_cube == 1) {
			g_unk0x67bb6c = m_device->CreateCubeTexture(p_texture->m_width, p_texture->m_shared >> 9, 0, (D3DFORMAT) entry->m_unk0x00, D3DPOOL_SYSTEMMEM,
													  (IDirect3DCubeTexture8**) &p_texture->m_d3dTextures[0]);
		}
		else {
			g_unk0x67bb6c = m_device->CreateTexture(p_texture->m_width, p_texture->m_height, p_texture->m_shared >> 9, 0, (D3DFORMAT) entry->m_unk0x00,
												  D3DPOOL_SYSTEMMEM, (IDirect3DTexture8**) &p_texture->m_d3dTextures[0]);
		}
		if (g_unk0x67bb6c != 0) {
			return 0;
		}
	}
	return 1;
}

static inline D3DFORMAT FUN_inline_ModeFormat(cDisplay* p_d)
{
	return p_d->m_mode.Format;
}

// FUNCTION: LEGORACERS2 0x4d9160
int cDisplay::FUN_004d9160(cTexture* p_texture)
{
	if (p_texture->m_d3dTextures[0] && !p_texture->m_d3dTextures[1]) {
		if (p_texture->m_d3d.m_bit2 == 1) {
			int result;
			if (p_texture->m_d3d.m_cube == 1) {
				result = m_device->CreateCubeTexture(p_texture->m_width, p_texture->m_shared >> 9, D3DUSAGE_RENDERTARGET, FUN_inline_ModeFormat(this), D3DPOOL_DEFAULT,
												   (IDirect3DCubeTexture8**) &p_texture->m_d3dTextures[1]);
			}
			else {
				result = m_device->CreateTexture(p_texture->m_width, p_texture->m_height, p_texture->m_shared >> 9, D3DUSAGE_RENDERTARGET, FUN_inline_ModeFormat(this),
											   D3DPOOL_DEFAULT, (IDirect3DTexture8**) &p_texture->m_d3dTextures[1]);
			}
			if (result != 0) {
				return 0;
			}
		}
		else {
			sTextureEntry* entry;
			if (p_texture->m_d3d.m_bit4 == 1) {
				entry = m_unk0x824[8 + p_texture->m_d3d.m_format];
			}
			else {
				entry = m_unk0x824[p_texture->m_d3d.m_format];
			}
			int result;
			if (p_texture->m_d3d.m_cube == 1) {
				result = m_device->CreateCubeTexture(p_texture->m_width, p_texture->m_shared >> 9, 0, (D3DFORMAT) entry->m_unk0x00, D3DPOOL_DEFAULT,
												   (IDirect3DCubeTexture8**) &p_texture->m_d3dTextures[1]);
			}
			else {
				result = m_device->CreateTexture(p_texture->m_width, p_texture->m_height, p_texture->m_shared >> 9, 0, (D3DFORMAT) entry->m_unk0x00,
											   D3DPOOL_DEFAULT, (IDirect3DTexture8**) &p_texture->m_d3dTextures[1]);
			}
			if (result != 0) {
				return 0;
			}
		}
	}
	return 1;
}

// FUNCTION: LEGORACERS2 0x4d92a0
int cDisplay::FUN_004d92a0(cTexture* p_texture, cBitmap* p_source, int p_mode)
{
	// Uploads the image into every mip level of the texture (or of cube face p_mode). When no
	// source mip level has the texture's size, the image is first rescaled into a temporary copy.
	int srcWidth = p_source->GetWidth();
	cBitmap image = *p_source;
	int levels = p_source->GetLevels();
	int start = 0;
	int srcHeight = p_source->GetHeight();
	if (p_texture->m_d3d.m_bit5 == 1) {
		start = 1;
	}

	short width = p_texture->m_width;
	if (width != srcWidth >> start || p_texture->m_height != srcHeight >> start) {
		int i;
		for (i = 0; i < levels; i++) {
			if (width == p_source->GetWidth() >> (start + i) && p_texture->m_height == p_source->GetHeight() >> (start + i)) {
				start += i;
				break;
			}
		}

		if (i == levels) {
			image.m_width = width << start;
			image.m_height = p_texture->m_height << start;
			int n = 0;
			// The copy's just-written short fields, read directly (acs2: int GetWidth()/GetHeight() here 74.5 -> 37.4,
			// short locals 36.5; the original compares the two stored shorts).
			for (int s = image.m_width < image.m_height ? image.m_width : image.m_height; s > 0; s >>= 1) {
				n++;
			}

			n &= 0xff;
			if (levels > n) {
				levels = n;
			}

			image.m_levels = levels;
			image.m_data = (unsigned char*) cMemorySystem::GetMemorySys()->GetMemoryHigh(image.GetRequiredMemory(0), "Temporary scaled bitmap");
			FUN_004d8950(p_source, &image);
		}
	}

	IDirect3DSurface8* surface;
	D3DLOCKED_RECT rect;
	int level;
	if (p_texture->m_d3d.m_cube == 1) {
		D3DCUBEMAP_FACES face;
		switch (p_mode) {
		case 1:
			face = D3DCUBEMAP_FACE_NEGATIVE_X;
			break;
		case 2:
			face = D3DCUBEMAP_FACE_POSITIVE_Y;
			break;
		case 3:
			face = D3DCUBEMAP_FACE_NEGATIVE_Y;
			break;
		case 4:
			face = D3DCUBEMAP_FACE_POSITIVE_Z;
			break;
		case 5:
			face = D3DCUBEMAP_FACE_NEGATIVE_Z;
			break;
		case 0:
			face = D3DCUBEMAP_FACE_POSITIVE_X;
			break;
		default:
			face = D3DCUBEMAP_FACE_POSITIVE_X;
			break;
		}
		for (level = 0; level < (p_texture->m_shared >> 9); level++) {
			((IDirect3DCubeTexture8*) p_texture->m_d3dTextures[0])->GetCubeMapSurface(face, level, &surface);
			if (FUN_004aeac0(0, surface, &rect) == 1) {
				FUN_004d8c90(level + start, &image, m_unk0x824[p_texture->m_d3d.m_format], &rect);
				FUN_004aeaf0(surface);
			}
			surface->Release();
		}
	}
	else {
		for (level = 0; level < (p_texture->m_shared >> 9); level++) {
			((IDirect3DTexture8*) p_texture->m_d3dTextures[0])->GetSurfaceLevel(level, &surface);
			if (FUN_004aeac0(0, surface, &rect) == 1) {
				FUN_004d8c90(level + start, &image, m_unk0x824[p_texture->m_d3d.m_format], &rect);
				FUN_004aeaf0(surface);
			}
			surface->Release();
		}
	}
	if (image.GetData() != p_source->GetMipMapData(0)) {
		cMemorySystem::GetMemorySys()->FreeMemory(image.GetData());
	}
	return 1;
}

// FUNCTION: LEGORACERS2 0x4d9610
void cTexture::FUN_004d9610()
{
	// Drops the largest mip level: recreates the Direct3D texture at half size and copies mip
	// levels 1.. of the old texture into levels 0.. of the new one.
	// i = cube face / plain-texture level, j = cube level (one i shared by both branches: frame).
	if (m_d3d.m_bit5 == 1) {
		return;
	}
	unsigned short bits = m_shared;
	unsigned short levels = bits & 0xfe00;
	if (levels < 0x400) {
		return;
	}
	m_width >>= 1;
	m_height >>= 1;
	m_shared = (levels - 0x200) | (bits & 0x1ff);
	m_d3d.m_bit5 = 1;
	int i;
	int j;
	int y;
	if (m_d3d.m_cube == 1) {
		IDirect3DCubeTexture8* oldCube = (IDirect3DCubeTexture8*) m_d3dTextures[0];
		GetDisplay()->FUN_004d9050(this, m_d3d.m_bit4);
		if (oldCube == 0) {
			return;
		}
		char* cubeDst;
		char* cubeSrc;
		for (i = 0; i < 6; i++) {
			D3DCUBEMAP_FACES d3dFace;
			switch (i) {
			case 1:
				d3dFace = D3DCUBEMAP_FACE_NEGATIVE_X;
				break;
			case 2:
				d3dFace = D3DCUBEMAP_FACE_POSITIVE_Y;
				break;
			case 3:
				d3dFace = D3DCUBEMAP_FACE_NEGATIVE_Y;
				break;
			case 4:
				d3dFace = D3DCUBEMAP_FACE_POSITIVE_Z;
				break;
			case 5:
				d3dFace = D3DCUBEMAP_FACE_NEGATIVE_Z;
				break;
			case 0:
				d3dFace = D3DCUBEMAP_FACE_POSITIVE_X;
				break;
			default:
				d3dFace = D3DCUBEMAP_FACE_POSITIVE_X;
				break;
			}
			for (j = 0; j < (m_shared >> 9); j++) {
				IDirect3DSurface8* surface[2];
				D3DLOCKED_RECT rect[2];
				oldCube->GetCubeMapSurface(d3dFace, j + 1, &surface[0]);
				((IDirect3DCubeTexture8*) m_d3dTextures[0])->GetCubeMapSurface(d3dFace, j, &surface[1]);
				if (GetDisplay()->FUN_004aeac0(0, surface[0], &rect[0]) == 1) {
					if (GetDisplay()->FUN_004aeac0(0, surface[1], &rect[1]) == 1) {
						for (y = (m_height >> j) - 1; y >= 0; y--) {
							cubeSrc = (char*) rect[0].pBits + rect[0].Pitch * y;
							cubeDst = (char*) rect[1].pBits + rect[1].Pitch * y;
							COPY_VARS(cubeDst, cubeSrc, rect[0].Pitch, cubeCopy);
						}
						GetDisplay()->FUN_004aeaf0(surface[1]);
					}
					GetDisplay()->FUN_004aeaf0(surface[0]);
				}
				surface[1]->Release();
				surface[0]->Release();
			}
		}
		oldCube->Release();
	}
	else {
		IDirect3DTexture8* oldTexture = (IDirect3DTexture8*) m_d3dTextures[0];
		char* texDst;
		char* texSrc;
		GetDisplay()->FUN_004d9050(this, m_d3d.m_bit4);
		if (oldTexture == 0) {
			return;
		}
		for (i = 0; i < (m_shared >> 9); i++) {
			IDirect3DSurface8* surface[2];
			D3DLOCKED_RECT rect[2];
			oldTexture->GetSurfaceLevel(i + 1, &surface[0]);
			((IDirect3DTexture8*) m_d3dTextures[0])->GetSurfaceLevel(i, &surface[1]);
			if (GetDisplay()->FUN_004aeac0(0, surface[0], &rect[0]) == 1) {
				if (GetDisplay()->FUN_004aeac0(0, surface[1], &rect[1]) == 1) {
					for (y = (m_height >> i) - 1; y >= 0; y--) {
						texSrc = (char*) rect[0].pBits + rect[0].Pitch * y;
						texDst = (char*) rect[1].pBits + rect[1].Pitch * y;
						COPY_VARS(texDst, texSrc, rect[0].Pitch, texCopy);
					}
					GetDisplay()->FUN_004aeaf0(surface[1]);
				}
				GetDisplay()->FUN_004aeaf0(surface[0]);
			}
			surface[1]->Release();
			surface[0]->Release();
		}
		oldTexture->Release();
	}
}

// FUNCTION: LEGORACERS2 0x4d9970
int cDisplay::FUN_004d9970(cTexture* p_texture, unsigned int p_width, unsigned int p_height, unsigned int p_levels, unsigned int p_flag1,
						   unsigned int p_byte, unsigned int p_flag2)
{
	int halved = 0;
	if (p_width < 4 || p_height < 4) {
		return 0;
	}
	unsigned int levels;
	if (p_flag2 == 0) {
		if (!(m_curAdapter->m_caps.TextureCaps & D3DPTEXTURECAPS_MIPMAP)) {
			levels = 1;
			goto chosen;
		}
	}
	else {
		if (!(m_curAdapter->m_caps.TextureCaps & D3DPTEXTURECAPS_MIPCUBEMAP)) {
			levels = 1;
			goto chosen;
		}
	}
	levels = p_levels;
chosen:
	int width = p_width;
	int height = p_height;
	FUN_004d9ae0(&width, &height, p_flag2);
	if (levels == 0) {
		levels = 100;
	}
	if (levels >= (unsigned int) FUN_004d9030(width, height)) {
		levels = FUN_004d9030(width, height);
	}
	if ((GetVideoRAMScheme() >= tVRAMLowerMIPLevel || m_compressionLevel >= 8) && levels > 4) {
		width >>= 1;
		height >>= 1;
		levels--;
		halved = 1;
	}
	p_texture->m_d3dTextures[1] = 0;
	p_texture->m_d3dTextures[0] = 0;
	p_texture->m_width = (short) width;
	p_texture->m_height = (short) height;
	p_texture->m_alphaMapType = 0;
	p_texture->m_mip.m_unk2 = p_byte;
	p_texture->m_mip.m_levels = levels;
	p_texture->m_d3d.m_bit2 = p_flag1;
	p_texture->m_d3d.m_cube = p_flag2;
	p_texture->m_d3d.m_bit5 = halved;
	return 1;
}

// FUNCTION: LEGORACERS2 0x4d9ae0
void cDisplay::FUN_004d9ae0(int* p_width, int* p_height, int p_unused)
{
	unsigned int limit = m_curAdapter->m_caps.MaxTextureHeight;
	if (limit >= 0x400) {
		limit = 0x400;
	}
	int size = *p_width;
	if (size <= 4) {
		size = 4;
	}
	*p_width = size;
	size = *p_height;
	if (size <= 4) {
		size = 4;
	}
	*p_height = size;
	size = *p_width;
	if (size >= (int) limit) {
		size = limit;
	}
	size = Power2(size);
	*p_width = size;
	size = *p_height;
	if (size >= (int) limit) {
		size = limit;
	}
	size = Power2(size);
	*p_height = size;
	int side = size;
	if (m_curAdapter->m_caps.TextureCaps & D3DPTEXTURECAPS_SQUAREONLY) {
		if (*p_width > side) {
			side = *p_width;
		}
		*p_height = side;
		*p_width = side;
	}
}

// FUNCTION: LEGORACERS2 0x4d9b70
void cDisplay::FUN_004d9b70(cBitmap* p_source)
{
	// Expands 16-bit (X1R5G5B5, bit 15 set = transparent) or 24-bit pixels to 32 bits in place,
	// all mip levels, working backwards from the end of the buffer. The two pixel loops are
	// hand-written assembly in the original.
	int bpp = p_source->GetBitsPerPixel();
	switch (bpp) {
	case 24: {
		int total = 0;
		int levels = p_source->GetLevels();
		for (int i = 0; i < levels; i++) {
			int h = p_source->GetHeight();
			int w = p_source->GetWidth();
			total += (w >> (short) i) * (h >> (short) i);
		}
		int count;
		unsigned char* src;
		unsigned int* dst;
		count = total;
		src = (unsigned char*) FUN_inline_TexLevel(p_source, 0) + count * 3 - 3;
		dst = (unsigned int*) FUN_inline_TexLevel(p_source, 0) + count - 1;
		// original hand-written asm
		__asm {
			mov esi, src
			mov edi, dst
			mov edx, count
		expand24:
			mov eax, [esi]
			sub esi, 3
			or eax, 0xff000000
			mov [edi], eax
			sub edi, 4
			dec edx
			jne expand24
		}
		break;
	}
	case 16: {
		int total = 0;
		int levels = p_source->GetLevels();
		for (int i = 0; i < levels; i++) {
			int h = p_source->GetHeight();
			int w = p_source->GetWidth();
			total += (w >> (short) i) * (h >> (short) i);
		}
		int count;
		short* src;
		unsigned int* dst;
		count = total;
		src = (short*) FUN_inline_TexLevel(p_source, 0) + count - 1;
		dst = (unsigned int*) FUN_inline_TexLevel(p_source, 0) + count - 1;
		// original hand-written asm
		__asm {
			mov esi, src
			mov edi, dst
		expand16:
			movsx eax, word ptr [esi]
			sub esi, 2
			mov ebx, eax
			mov edx, eax
			shl ebx, 9
			mov ecx, eax
			shl edx, 6
			and ebx, 0xf80000
			shl ecx, 3
			and edx, 0xf800
			and ecx, 0xf8
			or ebx, edx
			or ebx, ecx
			mov ecx, eax
			not ecx
			and ecx, 0xff000000
			or ebx, ecx
			mov [edi], ebx
			sub edi, 4
			dec count
			jne expand16
		}
		break;
	}
	}
	if (p_source->GetBitsPerPixel() != 8) {
		p_source->m_bpp = 32;
	}
}

// FUNCTION: LEGORACERS2 0x4d9cb0
int cDisplay::UploadTexture(int p_id, cTGABitmap& p_source, int p_type, char* p_name)
{
	SetupTextureRedirection(p_id, p_id);
	cTexture* texture = &m_textures[p_id];
	if (!FUN_004d9970(texture, p_source.GetWidth(), p_source.GetHeight(), p_source.GetLevels(), 0, p_source.GetBitsPerPixel(), 0)) {
		return 0;
	}
	texture->FUN_004db920(&p_source, m_totalPhys);
	unsigned int bits;
	if (GetVideoRAMScheme() < tVRAMCompressAll && m_compressionLevel < 6) {
		bits = (p_source.m_flagBits >> 9) & 1;
	}
	else {
		bits = (p_source.m_flagBits >> 10) & 1;
	}
	if (m_compressionLevel == 1) {
		if (GetVideoRAMScheme() <= tVRAMNormalQuality) {
			bits = 0;
		}
	}
	if (!FUN_004d9050(texture, bits)) {
		texture->Remove();
		texture->m_unk0x06 &= 0xfffe;
		return 0;
	}
	if (m_unk0xc7ed4 == 1) {
		FUN_004d9160(texture);
	}
	FUN_004d9b70(&p_source);
	if (!FUN_004d92a0(texture, &p_source, 0)) {
		return 0;
	}
	texture->FUN_004da020();
	return 1;
}

// FUNCTION: LEGORACERS2 0x4d9dc0
int cDisplay::UploadCubeTexture(int p_id, cTGABitmap& p_source, char* p_name, int p_mode)
{
	SetupTextureRedirection(p_id, p_id);
	cTexture* texture;
	if (p_mode == 0) {
		texture = &m_textures[p_id];
		if (!FUN_004d9970(texture, p_source.GetWidth(), p_source.GetHeight(), p_source.GetLevels(), 0, p_source.GetBitsPerPixel(), 1)) {
			return 0;
		}
		short width = texture->m_width;
		if (width > texture->m_height) {
			texture->m_height = width;
		}
		if (width < texture->m_height) {
			texture->m_width = texture->m_height;
		}
		texture->FUN_004db920(&p_source, m_totalPhys);
		unsigned int bits;
		if (GetVideoRAMScheme() < tVRAMCompressAll && m_compressionLevel < 6) {
			bits = (p_source.m_flagBits >> 9) & 1;
		}
		else {
			bits = (p_source.m_flagBits >> 10) & 1;
		}
			if (m_compressionLevel == 1) {
			if (GetVideoRAMScheme() <= tVRAMNormalQuality) {
				bits = 0;
			}
		}
		if (!FUN_004d9050(texture, bits)) {
			texture->Remove();
			texture->m_unk0x06 &= 0xfffe;
			return 0;
		}
		if (m_unk0xc7ed4 == 1) {
			FUN_004d9160(texture);
		}
	}
	else {
		texture = &m_textures[p_id];
	}
	FUN_004d9b70(&p_source);
	if (!FUN_004d92a0(texture, &p_source, p_mode)) {
		return 0;
	}
	texture->FUN_004da020();
	return 1;
}

// FUNCTION: LEGORACERS2 0x4d9f20
int cDisplay::CreateTexture(int p_mode, int p_id, unsigned int p_width, unsigned int p_height, unsigned int p_levels, int* p_out, unsigned int p_flag)
{
	SetupTextureRedirection(p_id, p_id);
	cTexture* texture = &m_textures[p_id];
	if (!FUN_004d9970(texture, p_width, p_height, p_levels, p_flag, 0, 0)) {
		return 0;
	}
	*p_out = 0;
	switch (p_mode) {
	case 0:
		texture->m_d3d.m_format = 7;
		break;
	case 1:
		texture->m_d3d.m_format = 7;
		if (m_unk0x824[texture->m_d3d.m_format]->m_unk0x00 == 0x15) {
			*p_out = 1;
		}
		break;
	case 2:
		texture->m_d3d.m_format = 3;
		break;
	}
	if (!FUN_004d9050(texture, 0)) {
		texture->Remove();
		texture->m_unk0x06 &= 0xfffe;
		return 0;
	}
	if (m_unk0xc7ed4 == 1) {
		FUN_004d9160(texture);
	}
	return 1;
}

// FUNCTION: LEGORACERS2 0x4da020
void cTexture::FUN_004da020()
{
	// Pushes the system-memory copy (m_d3dTextures[0]) to the video-memory texture
	// (m_d3dTextures[1]). With flag 0x10 the levels go through a temporary system texture in the
	// video texture's format (D3DXLoadSurfaceFromSurface converts them).
	if (m_d3dTextures[1] == 0 || m_d3d.m_bit2) {
		return;
	}
	if (m_d3d.m_cube == 1) {
		for (int i = 0; i < 6; i++) {
			((IDirect3DCubeTexture8*) m_d3dTextures[0])->AddDirtyRect(g_unk0x54acdc[i], NULL);
		}
	}
	else {
		((IDirect3DTexture8*) m_d3dTextures[0])->AddDirtyRect(NULL);
	}
	if (m_d3d.m_bit4 == 1) {
		IDirect3DSurface8* surface;
		D3DSURFACE_DESC desc;
		IDirect3DTexture8* temp;
		((IDirect3DTexture8*) m_d3dTextures[1])->GetSurfaceLevel(0, &surface);
		surface->GetDesc(&desc);
		surface->Release();
		HRESULT result;
		if (m_d3d.m_cube == 1) {
			result = GetDisplay()->m_device->CreateCubeTexture(m_width, m_shared >> 9, 0, desc.Format, D3DPOOL_SYSTEMMEM,
															   (IDirect3DCubeTexture8**) &temp);
		}
		else {
			result = GetDisplay()->m_device->CreateTexture(m_width, m_height, m_shared >> 9, 0, desc.Format, D3DPOOL_SYSTEMMEM, &temp);
		}
		if (result != 0) {
			return;
		}
		for (int level = 0; level < (m_shared >> 9); level++) {
			IDirect3DSurface8* src;
			IDirect3DSurface8* dst;
			((IDirect3DTexture8*) m_d3dTextures[0])->GetSurfaceLevel(level, &src);
			temp->GetSurfaceLevel(level, &dst);
			D3DXLoadSurfaceFromSurface(dst, NULL, NULL, src, NULL, NULL, D3DX_FILTER_NONE, 0);
			dst->Release();
			src->Release();
		}
		GetDisplay()->m_device->UpdateTexture(temp, m_d3dTextures[1]);
		temp->Release();
	}
	else {
		GetDisplay()->m_device->UpdateTexture(m_d3dTextures[0], m_d3dTextures[1]);
	}
}

// FUNCTION: LEGORACERS2 0x4da1e0
void cDisplay::RemoveTexture(int p_index)
{
	if (p_index != -1) {
		cTexture* texture = &m_textures[p_index];
		IDirect3DBaseTexture8** slot = texture->m_d3dTextures;
		for (int i = 2; i != 0; i--) {
			IDirect3DBaseTexture8* object = *slot;
			if (object) {
				if (texture->m_d3d.m_cube == 1) {
					object->Release();
				}
				else {
					object->Release();
				}
				*slot = 0;
			}
			slot++;
		}
	}
}

// FUNCTION: LEGORACERS2 0x4da240
int cDisplay::FUN_004da240(int p_flags, int p_compressed, int p_exact)
{
	// Chooses the texture format (index into m_entries). p_flags bits 0-1: wanted depth (16, 16,
	// 24, 32), bit 2: needs alpha. p_compressed 1: prefer a DXTn format the device offers.
	int best = 0;
	int index = 0;
	unsigned int bestAlpha = 0;
	int i;
	int b;
	int bits = 0x20;
	switch (p_flags & 3) {
	case 0:
	case 1:
		bits = 0x10;
		break;
	case 2:
		bits = 0x18;
		break;
	case 3:
		bits = 0x20;
		break;
	}
	if (p_compressed == 0) {
		if (p_exact == 1) {
			bits = 0x20;
			goto search;
		}
	}
	else if (p_compressed == 1) {
		int opaque[5];
		int alpha[5];
		opaque[0] = MAKEFOURCC('D', 'X', 'T', '3');
		opaque[1] = MAKEFOURCC('D', 'X', 'T', '1');
		opaque[2] = MAKEFOURCC('D', 'X', 'T', '5');
		opaque[3] = MAKEFOURCC('D', 'X', 'T', '2');
		opaque[4] = MAKEFOURCC('D', 'X', 'T', '4');
		alpha[0] = MAKEFOURCC('D', 'X', 'T', '3');
		alpha[1] = MAKEFOURCC('D', 'X', 'T', '5');
		alpha[2] = MAKEFOURCC('D', 'X', 'T', '2');
		alpha[3] = MAKEFOURCC('D', 'X', 'T', '4');
		alpha[4] = MAKEFOURCC('D', 'X', 'T', '4');
		int* formats = (p_flags & 4) ? alpha : opaque;
		for (int f = 0; f < 5; f++, formats++) {
			sTextureEntry* entry = m_entries;
			for (i = 0; i < m_numEntries; i++, entry++) {
				if (entry->m_unk0x00 == *formats) {
					entry->m_unk0x04 = 1;
					return i;
				}
			}
		}
	}
	if (p_exact == 0 && (GetVideoRAMScheme() >= 5 || m_compressionLevel >= 6) && bits > 0x10) {
		bits = 0x10;
	}
search:
	if (p_flags & 4) {
		// With alpha: the most alpha bits that do not exceed the green bits.
		for (b = bits; b <= 0x20 && bestAlpha == 0; b += 8) {
			for (i = 0; i < m_numEntries; i++) {
				cTextureEntrySub* f = &m_entries[i].m_sub;
				if ((f->m_aMask >> f->m_aShift) > 0 && (f->m_aMask >> f->m_aShift) > bestAlpha && f->m_bpp <= b
					&& (f->m_aMask >> f->m_aShift) <= f->m_gMask >> f->m_gShift) {
					bestAlpha = f->m_aMask >> f->m_aShift;
					index = i;
				}
			}
		}
		if (bestAlpha != 0) {
			return index;
		}
	}
	for (b = bits; b <= 0x20 && best == 0; b += 8) {
		for (i = 0; i < m_numEntries; i++) {
			cTextureEntrySub* f = &m_entries[i].m_sub;
			if (f->m_bpp <= b && (f->m_gMask >> f->m_gShift) > (unsigned int) best && f->m_aMask != 0
				&& ((unsigned int) MaskToBits(f->m_gMask >> f->m_gShift) >= 8 || (f->m_aMask >> f->m_aShift) < 0x20)) {
				index = i;
				best = f->m_gMask >> f->m_gShift;
			}
		}
	}
	return index;
}

// FUNCTION: LEGORACERS2 0x4da490
int cTexture::Lock(void** p_bits, int p_unused, int* p_pitch)
{
	IDirect3DSurface8* surface;
	D3DLOCKED_RECT rect;

	((IDirect3DTexture8*) m_d3dTextures[0])->GetSurfaceLevel(0, &surface);
	if (!GetDisplay()->FUN_004aeac0(0, surface, &rect)) {
		surface->Release();
		return 0;
	}
	*p_bits = rect.pBits;
	*p_pitch = rect.Pitch;
	surface->Release();
	return 1;
}

// FUNCTION: LEGORACERS2 0x4da500
void cTexture::Unlock(int p_unused)
{
	IDirect3DSurface8* surface;

	((IDirect3DTexture8*) m_d3dTextures[0])->GetSurfaceLevel(0, &surface);
	GetDisplay()->FUN_004aeaf0(surface);
	surface->Release();
	FUN_004da020();
}

// FUNCTION: LEGORACERS2 0x4da540
void cTexture::UploadBitmap(cBitmap& p_bitmap)
{
	IDirect3DSurface8* surface;
	D3DLOCKED_RECT rect;
	int flag = 0;
	sTextureEntry* table = GetDisplay()->m_unk0x824[m_d3d.m_format];

	((IDirect3DTexture8*) m_d3dTextures[0])->GetSurfaceLevel(0, &surface);
	if (m_d3d.m_bit5 == 1) {
		flag = 1;
	}
	if (GetDisplay()->FUN_004aeac0(0, surface, &rect) == 1) {
		GetDisplay()->FUN_004d8c90(flag, &p_bitmap, table, &rect);
		GetDisplay()->FUN_004aeaf0(surface);
	}
	surface->Release();
	FUN_004da020();
}

// FUNCTION: LEGORACERS2 0x4da5e0
int cDisplay::CreateMipMaps(const char* p_name, const char* p_ext, cTGABitmap* p_image)
{
	// Builds the mip chain of an image and saves it as <name><p_ext> (e.g. .MIP), then the top
	// level alone as <name>.NOMIP. Options in the file name are parsed by FUN_004da9f0.
	cTGABitmap image;
	char path[0x104];
	sMipOptions options;
	options.m_magic = 0x31464941; // "AIF1"
	options.m_maxLevel = 0;
	options.m_recommend = 0;
	options.m_allow = 1;
	options.m_alpha = 0;
	strcpy(path, p_name);
	int i;
	for (i = strlen(path); i >= 0; i--) {
		if (path[i] == '.') {
			strcpy(&path[i], p_ext);
			strupr(path);
			break;
		}
	}
	options.m_allow = 1;
	options.m_recommend = 1;
	options.m_maxLevel = 100;
	FUN_004da9f0(p_name, &options);
	image = *p_image;
	int size;
	if (image.GetWidth() < image.GetHeight()) {
		size = image.GetWidth();
	}
	else {
		size = image.GetHeight();
	}
	int levels = 0;
	for (; size > 0; size >>= 1) {
		levels++;
	}
	image.SetLevels(levels);
	int maxLevel = options.m_maxLevel;
	if (strstr(p_name, "_PACKED") != 0) {
		if (maxLevel == 100) {
			maxLevel = 0;
		}
	}
	else if (maxLevel == 100) {
		goto flags;
	}
	if (image.GetLevels() > maxLevel + 1) {
		image.SetLevels(maxLevel + 1);
	}
flags:
	// The bits go in through cImage's setters fed by the options getters: dword loads and one
	// read-modify-write of the word per bit (BF1).
	image.SetFlag10(options.GetAllow());
	image.SetFlag9(options.GetRecommend());
	image.SetFlag11(options.GetAlpha());
	if (p_image->GetPalette() == 0) {
		image.SetPalette(0);
	}
	else {
		image.SetPalette((unsigned char*) cMemorySystem::GetMemorySys()->GetMemoryHigh(0x400, "MipMap Palette"));
		MemCopy(image.GetPalette(), p_image->GetPalette(), 0x400);
	}
	int level;
	int levels1 = image.GetLevels();
	int bpp = image.GetBitsPerPixel() >> 3;
	int bytes = 0;
	for (level = 0; level < levels1; level++) {
		bytes += (image.GetWidth() >> level) * (image.GetHeight() >> level) * bpp;
	}
	image.SetData((unsigned char*) cMemorySystem::GetMemorySys()->GetMemoryHigh(bytes, "MipMap Bitmap"));
	bytes = 0;
	int levels2 = image.GetLevels();
	bpp = image.GetBitsPerPixel() >> 3;
	for (level = 0; level < levels2; level++) {
		bytes += (image.GetWidth() >> level) * (image.GetHeight() >> level) * bpp;
	}
	ZERO_MEMORY(image.GetData(), bytes, mipZero);
	bytes = 0;
	int levels3 = p_image->GetLevels();
	bpp = p_image->GetBitsPerPixel() >> 3;
	for (level = 0; level < levels3; level++) {
		bytes += (p_image->GetWidth() >> level) * (p_image->GetHeight() >> level) * bpp;
	}
	MemCopy(image.GetMipMapData(0), p_image->GetBitmapData(0), bytes);
	if (image.m_flags.m_bit11 == 1 && image.GetBitsPerPixel() == 8) {
		// Palette alpha = the brightest channel.
		for (i = 0; i < 0x400; i += 4) {
			unsigned char a = image.GetPalette()[i + 2];
			if (a <= image.GetPalette()[i + 1]) {
				a = image.GetPalette()[i + 1];
			}
			if (a <= image.GetPalette()[i]) {
				a = image.GetPalette()[i];
			}
			image.GetPalette()[i + 3] = a;
		}
	}
	for (i = 1; i < image.GetLevels(); i++) {
		FUN_004dac90(i, &image);
	}
	image.LoadHeader(path);
	for (i = strlen(path); i > 0; i--) {
		if (path[i] == '.') {
			break;
		}
	}
	strcpy(&path[i], ".NOMIP");
	image.SetLevels(1);
	image.LoadHeader(path);
	return 1;
}


// FUNCTION: LEGORACERS2 0x4da9f0
int FUN_004da9f0(const char* p_name, sMipOptions* p_options)
{
	// Reads the bitmap options of an image from <name>.BIF, or from "ALL FILES.BIF" in its
	// directory: "MIP MAPS", "RECOMMEND COMPRESSION", "ALLOW COMPRESSION", "ALPHA CHANNEL".
	int result = 0;
	char path[0x104];
	strcpy(path, p_name);
	int i = strlen(path) + 1;
	do {
		i--;
		if (i < 0) {
			break;
		}
	} while (path[i] != '.');
	if (i > 0) {
		strcpy(&path[i], ".BIF");
		if (!cFile::FileExists(path)) {
			i = strlen(path) + 1;
			do {
				i--;
				if (i < 0) {
					break;
				}
			} while (path[i] != '\\');
			strcpy(&path[i + 1], "ALL FILES.BIF");
		}
		if (cFile::FileExists(path) == 1) {
			int ok;
			cFile file(path, tFileRead, &ok);
			if (ok == 1) {
				int size = file.Size();
				char* text = (char*) cMemorySystem::GetMemorySys()->GetMemoryHigh(size + 1, "Temporary bitmap info");
				file.Read(text, size, 0);
				text[size] = 0;
				strupr(text);
				int value;
				if (FUN_004dabe0(text, "MIP MAPS", &value) == 1) {
					p_options->m_maxLevel = value;
				}
				if (FUN_004dabe0(text, "RECOMMEND COMPRESSION", &value) == 1) {
					p_options->m_recommend = value;
				}
				if (FUN_004dabe0(text, "ALLOW COMPRESSION", &value) == 1) {
					p_options->m_allow = value;
				}
				if (FUN_004dabe0(text, "ALPHA CHANNEL", &value) == 1) {
					p_options->m_alpha = value;
				}
				cMemorySystem::GetMemorySys()->FreeMemory(text);
				result = 1;
			}
		}
	}
	return result;
}

// Reads the decimal number that follows p_needle in p_haystack.
// FUNCTION: LEGORACERS2 0x4dabe0
int FUN_004dabe0(const char* p_haystack, const char* p_needle, int* p_out)
{
	char buffer[260] = { g_unk0x553888[0] };
	char* out = buffer;
	char* found = strstr(p_haystack, p_needle);
	if (found) {
		found += strlen(p_needle);
		char ch = *found;
		while (ch != 0) {
			while (ch >= '0' && ch <= '9') {
				*out = ch;
				out++;
				found++;
				ch = *found;
			}
			if (out > buffer) {
				*out = 0;
				*p_out = atoi(buffer);
				return 1;
			}
			found++;
			ch = *found;
		}
	}
	return 0;
}

// Pixels of mip level p_level (0x4dac90's eight level lookups: each expansion has its own `offset`,
// which is what gives the original's slot order; written out by hand they were one 4 x 8-reference group).
static inline unsigned char* FUN_inline_TgaLevel(const cTGABitmap* p_image, int p_level)
{
	int bytes = p_image->GetBitsPerPixel() >> 3;
	unsigned char* data;
	if (p_image->GetLevels() > 1) {
		int offset = 0;
		for (int i = 0; i < p_level; i++) {
			offset += (p_image->GetHeight() >> i) * (p_image->GetWidth() >> i) * bytes;
		}
		data = p_image->GetData() + offset;
	}
	else {
		data = p_image->GetData();
	}
	return data;
}

// FUNCTION: LEGORACERS2 0x4dac90
int cDisplay::FUN_004dac90(int p_level, cTGABitmap* p_image)
{
	// Builds mip level p_level of the image from level p_level - 1 with a 2x2 box filter
	// (8-bit images: average of the palette colours, mapped back to the nearest palette entry).
	int depth = p_image->GetBitsPerPixel();
	int width = p_image->GetWidth() >> p_level;
	int height = p_image->GetHeight() >> p_level;
	int srcWidth = p_image->GetWidth() >> (p_level - 1);
	int y;
	int x;
	switch (depth) {
	case 8:
		for (y = 0; y < height; y++) {
			unsigned char* src = FUN_inline_TgaLevel(p_image, p_level - 1);
			src += (y << 1) * srcWidth;
			unsigned char* lvl = FUN_inline_TgaLevel(p_image, p_level);
			unsigned char* dst = lvl + y * width;
			const sMipColour* palette = (const sMipColour*) p_image->GetPalette();
			for (x = width; x > 0; x--) {
				sMipColour c0 = palette[src[0]];
				sMipColour c1 = palette[src[1]];
				sMipColour c2 = palette[src[srcWidth]];
				sMipColour c3 = palette[src[srcWidth + 1]];
				sMipColour colour;
				colour.m_r = (unsigned int) (c0.m_r + c1.m_r + c2.m_r + c3.m_r) >> 2;
				colour.m_g = (unsigned int) (c0.m_g + c1.m_g + c2.m_g + c3.m_g) >> 2;
				colour.m_b = (unsigned int) (c0.m_b + c1.m_b + c2.m_b + c3.m_b) >> 2;
				colour.m_a = (unsigned int) (c0.m_a + c1.m_a + c2.m_a + c3.m_a) >> 2;
				*dst++ = FUN_004db5c0((const unsigned char*) palette, colour);
				src += 2;
			}
		}
		break;
	case 16:
		for (y = 0; y < height; y++) {
			unsigned short* src = (unsigned short*) (FUN_inline_TgaLevel(p_image, p_level - 1) + y * srcWidth * 4);
			unsigned short* dst = (unsigned short*) (FUN_inline_TgaLevel(p_image, p_level) + y * width * 2);
			for (x = width; x > 0; x--) {
				unsigned short c0 = src[0];
				unsigned short c1 = src[1];
				unsigned short c2 = src[srcWidth];
				unsigned short c3 = src[srcWidth + 1];
				unsigned int a = (unsigned int) ((c0 >> 15) + (c1 >> 15) + (c2 >> 15) + (c3 >> 15)) >> 2;
				unsigned int g = (unsigned int) (((c0 >> 5) & 0x1f) + ((c1 >> 5) & 0x1f) + ((c2 >> 5) & 0x1f) + ((c3 >> 5) & 0x1f)) >> 2;
				unsigned int b = (unsigned int) ((c0 & 0x1f) + (c1 & 0x1f) + (c2 & 0x1f) + (c3 & 0x1f)) >> 2;
				*dst++ = (unsigned short) ((((((unsigned int) (((c0 >> 10) & 0x1f) + ((c1 >> 10) & 0x1f) + ((c2 >> 10) & 0x1f) + ((c3 >> 10) & 0x1f)) >> 2) | a << 5) << 5 | g) << 5) | b);
				src += 2;
			}
		}
		break;
	case 24:
		for (y = 0; y < height; y++) {
			unsigned char* src = FUN_inline_TgaLevel(p_image, p_level - 1) + y * srcWidth * 6;
			unsigned char* dst = FUN_inline_TgaLevel(p_image, p_level) + y * width * 3;
			for (x = width; x > 0; x--) {
				unsigned int c0 = *(unsigned int*) src;
				unsigned int c1 = *(unsigned int*) (src + 3);
				unsigned int c2 = *(unsigned int*) (src + srcWidth * 3);
				unsigned int c3 = *(unsigned int*) (src + srcWidth * 3 + 3);
				src += 6;
				*dst++ = (unsigned char) (((c3 & 0xff) + (c2 & 0xff) + (c1 & 0xff) + (c0 & 0xff)) >> 2);
				*dst++ = (unsigned char) ((((c3 >> 8) & 0xff) + ((c2 >> 8) & 0xff) + ((c1 >> 8) & 0xff) + ((c0 >> 8) & 0xff)) >> 2);
				*dst++ = (unsigned char) ((((c3 >> 16) & 0xff) + ((c2 >> 16) & 0xff) + ((c1 >> 16) & 0xff) + ((c0 >> 16) & 0xff)) >> 2);
			}
		}
		break;
	case 32:
		for (y = 0; y < height; y++) {
			unsigned int* src = (unsigned int*) (FUN_inline_TgaLevel(p_image, p_level - 1) + y * srcWidth * 8);
			unsigned int* dst = (unsigned int*) (FUN_inline_TgaLevel(p_image, p_level) + y * width * 4);
			for (x = width; x > 0; x--) {
				unsigned int c0 = src[0];
				unsigned int c1 = src[1];
				unsigned int c2 = src[srcWidth];
				unsigned int c3 = src[srcWidth + 1];
				unsigned int b0 = ((c3 & 0xff) + (c2 & 0xff) + (c1 & 0xff) + (c0 & 0xff)) >> 2;
				unsigned int b1 = (((c0 >> 8) & 0xff) + ((c1 >> 8) & 0xff) + ((c2 >> 8) & 0xff) + ((c3 >> 8) & 0xff)) >> 2;
				unsigned int b2 = (((c0 >> 16) & 0xff) + ((c1 >> 16) & 0xff) + ((c2 >> 16) & 0xff) + ((c3 >> 16) & 0xff)) >> 2;
				unsigned int b3 = ((c0 >> 24) + (c1 >> 24) + (c2 >> 24) + (c3 >> 24)) >> 2;
				*dst++ = b3 << 24 | b2 << 16 | b1 << 8 | b0;
				src += 2;
			}
		}
		break;
	}
	return 1;
}

// Nearest palette entry (squared RGB distance) among those with the same alpha bit; the palette
// has 256 four-byte entries. The alpha byte of the colour and the best index are kept in the
// parameter slots (best lands in the dead p_palette home slot).
// FUNCTION: LEGORACERS2 0x4db5c0
unsigned char cDisplay::FUN_004db5c0(const unsigned char* p_palette, sMipColour p_colour)
{
	unsigned int bestDistance = 0xffffffff;
	int best;
	p_colour.m_a = (p_colour.m_a & 0x80) ? 0xff : 0;
	for (unsigned int i = 0; i < 0x100; i++, p_palette += 4) {
		if (p_colour.m_a == p_palette[3]) {
			unsigned int distance = (p_colour.m_r - p_palette[2]) * (p_colour.m_r - p_palette[2]) +
									(p_colour.m_g - p_palette[1]) * (p_colour.m_g - p_palette[1]) +
									(p_colour.m_b - p_palette[0]) * (p_colour.m_b - p_palette[0]);
			if (bestDistance > distance) {
				bestDistance = distance;
				best = i;
			}
		}
	}
	return (unsigned char) best;
}

// Height of a palettised pixel for the normal map: its brightness, 0..1.
static inline float FUN_inline_PaletteHeight(const unsigned char* p_palette, unsigned int p_index)
{
	return (float) (p_palette[p_index * 4 + 2] + p_palette[p_index * 4 + 1] + p_palette[p_index * 4]) * 0.0013071897f;
}

// Height of a 32-bit pixel for the normal map: its alpha, 0..1.
static inline float FUN_inline_AlphaHeight(const unsigned char* p_pixel)
{
	return (float) p_pixel[3] * 0.003921569f;
}

// FUNCTION: LEGORACERS2 0x4db650
int cDisplay::CreateNormalMap(const char* p_name, cTGABitmap* p_image)
{
	// Saves a 32-bit normal map (_NM) computed from the image's heights: the brightness of an
	// 8-bit image, or the alpha channel of a 32-bit one.
	cTGABitmap image;
	if (p_image->GetBitsPerPixel() != 8 && p_image->GetBitsPerPixel() != 32) {
		return 0;
	}

	int height = p_image->GetHeight();
	int width = p_image->GetWidth();
	int y = p_image->GetHeight() * width;
	image = *p_image;
	image.m_flagBits &= 0xfe00;
	image.m_bpp = 32;
	image.m_palette = 0;
	image.m_data = (unsigned char*) cMemorySystem::GetMemorySys()->GetMemory(y * 4, "Temporary normal map");
	const unsigned char* palette = p_image->GetPalette();
	unsigned char* out = image.GetData();
	for (y = 0; y < height; y++) {
		for (int x = 0; x < width; x++) {
			float h;
			float right;
			float down;
			if (p_image->GetBitsPerPixel() == 8) {
				const unsigned char* pixels = p_image->GetMipMapData(0);
				unsigned int c = pixels[y * width + x];
				h = FUN_inline_PaletteHeight(palette, c);
				c = pixels[y * width + x + 1];
				right = FUN_inline_PaletteHeight(palette, c);
				c = (p_image->GetData() + ((y + 1) % height) * width)[x];
				down = FUN_inline_PaletteHeight(palette, c);
			}
			else if (p_image->GetBitsPerPixel() == 32) {
				const unsigned char* pixels = p_image->GetMipMapData(0);
				h = FUN_inline_AlphaHeight(&pixels[(y * width + x) * 4]);
				right = FUN_inline_AlphaHeight(&pixels[((x + 1) % width + y * width) * 4]);
				down = FUN_inline_AlphaHeight(&p_image->m_data[(((y + 1) % height) * width + x) * 4]);
			}

			// The height gradient and the normal are small aggregates in the original: their frame
			// slots exist (0x50 frame) though only the gradient's y and the normal's y reach memory.
			float d[2];
			d[0] = (h - right) * 10.0f;
			d[1] = (h - down) * 10.0f;
			float n = 1.0f / (float) sqrt((d[1] * d[1] + d[0] * d[0]) + 1.0f);
			Vector normal;
			normal.FUN_inline_Set(-(n * d[0]), n * d[1], n);
			out[2] = FloatToInt(normal.m_x * 127.0f + 128.0f);
			out[1] = FloatToInt(normal.m_y * 127.0f + 128.0f);
			out[0] = FloatToInt(normal.m_z * 127.0f + 128.0f);
			out[3] = 0xff;
			out += 4;
		}
	}

	image.LoadHeader(p_name);
	return 1;
}

// FUNCTION: LEGORACERS2 0x4db900
void cDisplay::SetupTextureRedirection(int p_index, int p_value)
{
	m_unk0x22cdc[p_index] = p_value;
}

// FUNCTION: LEGORACERS2 0x4db920
void cTexture::FUN_004db920(const cBitmap* p_source, int p_totalPhys)
{
	int bpp = p_source->GetBitsPerPixel();
	switch (bpp) {
	case 8:
		m_d3d.m_format = 0;
		break;
	case 16:
		m_d3d.m_format = 1;
		break;
	case 24:
		m_d3d.m_format = 2;
		break;
	default:
		m_d3d.m_format = 3;
		break;
	}
	if (p_totalPhys < 0x6400000) {
		if (m_d3d.m_format > 1) {
			m_d3d.m_format = 1;
		}
	}
	if ((p_source->m_flagBits >> 8) & 8) {
		m_d3d.m_format |= 4;
	}
}

// FUNCTION: LEGORACERS2 0x4db9c0
void cDisplay::FUN_004db9c0()
{
	int i;
	for (i = 0; i < 800; i++) {
		if (m_textures[i].m_unk0x06 & 1) {
			m_textures[i].ReleaseSystemCopy();
		}
	}
	for (i = 0; i < 0x80; i++) {
		if (m_vertexBuffers[i].m_flagsRaw & 1) {
			m_vertexBuffers[i].FUN_004ea340();
		}
	}
	for (i = 0; i < 5000; i++) {
		if (m_indexBuffers[i].m_flags.m_bit0) {
			m_indexBuffers[i].FUN_004e9f20();
			m_indexBuffers[i].m_flags.m_bit2 = 0;
		}
	}
	for (i = 0; i < 5000; i++) {
		m_vertexBufferObjects[i].m_flagsRaw &= 0xfffffffd;
	}
	if (m_unk0xc7ee0) {
		m_unk0xc7ee0->Release();
		m_unk0xc7ee0 = 0;
	}
	if (m_unk0xc7ee4) {
		m_unk0xc7ee4->Release();
		m_unk0xc7ee4 = 0;
	}
	if (m_unk0xc7ef8) {
		m_unk0xc7ef8->Release();
		m_unk0xc7ef8 = 0;
	}
}

// FUNCTION: LEGORACERS2 0x4dbab0
int cDisplay::SetLoadingState(int p_mode)
{
	int result = 1;
	if (m_unk0xc7ed4 == 0) {
		switch (p_mode) {
		case 0:
			FUN_004db9c0();
			m_unk0xc7ecc = 1;
			m_unk0xc7ed0 = 0;
			break;
		case 1:
			m_unk0xc7ecc = 1;
			m_unk0xc7ed0 = 1;
			break;
		case 2:
			if (m_unk0xc7ed0 == 1) {
				FUN_004db9c0();
			}
			FUN_004dbbe0();
			CreateVertexBuffers();
			while (!FUN_004dc000()) {
				FUN_004db9c0();
				if (DegradeVideoRAMScheme() == 1) {
					if (m_device->TestCooperativeLevel() == D3DERR_DEVICELOST) {
						return result;
					}
					m_device->Reset(&m_presentParams);
					m_device->TestCooperativeLevel();
					FUN_004bf6e0();
					ResetStates();
				}
				if (GetVideoRAMScheme() == 8) {
					return 0;
				}
				CreateVertexBuffers();
			}
			m_unk0xc7ed0 = 1;
			m_unk0xc7ecc = 0;
			break;
		}
	}
	return result;
}

// The Direct3D cube face of sky face p_face.
inline D3DCUBEMAP_FACES FUN_inline_CubeFace(int p_face)
{
	switch (p_face) {
	case 0:
		return D3DCUBEMAP_FACE_POSITIVE_X;
	case 1:
		return D3DCUBEMAP_FACE_NEGATIVE_X;
	case 2:
		return D3DCUBEMAP_FACE_POSITIVE_Y;
	case 3:
		return D3DCUBEMAP_FACE_NEGATIVE_Y;
	case 4:
		return D3DCUBEMAP_FACE_POSITIVE_Z;
	case 5:
		return D3DCUBEMAP_FACE_NEGATIVE_Z;
	}
	return D3DCUBEMAP_FACE_POSITIVE_X;
}

// FUNCTION: LEGORACERS2 0x4dbbe0
void cDisplay::FUN_004dbbe0()
{
	// With a sky box: refreshes every texture whose VTable0x18 says it mirrors the sky (cube
	// textures from the six face textures m_unk0x4e0, others from m_defaultEnvironmentMap): same format as the
	// source, then each mip level copied surface to surface.
	if (m_defaultSkyBox != 1) {
		return;
	}
	cTexture* texture = m_textures;
	for (int n = 800; n != 0; n--, texture++) {
		if ((texture->m_unk0x06 & 1) == 0 || texture->UsesDefaultSkyBox() == 0) {
			continue;
		}
		int index;
		cTexture* source;
		unsigned int tflags = texture->m_d3dFlags;
		if ((tflags & 8) == 8) {
			index = m_defaultSkyBoxTextures[0];
			source = &m_textures[index];
		}
		else {
			index = m_defaultEnvironmentMap;
			if (index == -1) {
				continue;
			}
			source = &m_textures[index];
		}
		// Bits 6-21 of the flags are the format index; the original compares them as a masked xor.
		unsigned int sflags = source->m_d3dFlags;
		if (((sflags ^ tflags) & 0x3fffc0) != 0) {
			int hadVideo = texture->m_d3dTextures[1] != 0;
			for (int i = 0; i < 2; i++) {
				texture->FUN_004dbfb0(i);
			}
			unsigned short format = (unsigned short) (source->m_d3dFlags >> 6);
			texture->m_d3dFlags = (texture->m_d3dFlags & 0xffc0003f) | (format << 6);
			FUN_004d9050(texture, 1);
			if (hadVideo) {
				FUN_004d9160(texture);
			}
		}
		int start = 0;
		int width = source->m_width;
		int target = texture->m_width;
		while (width != target) {
			width >>= 1;
			start++;
		}
		IDirect3DSurface8* src;
		IDirect3DSurface8* dst;
		D3DLOCKED_RECT srcLocked;
		D3DLOCKED_RECT dstLocked;
		D3DSURFACE_DESC dstDesc;
		D3DSURFACE_DESC srcDesc;
		int level;
		if (texture->m_d3d.m_cube == 1) {
			for (int face = 0; face < 6; face++) {
				source = &m_textures[m_defaultSkyBoxTextures[face]];
				for (level = 0; level < (texture->m_shared >> 9); level++) {
					((IDirect3DTexture8*) source->m_d3dTextures[0])->GetSurfaceLevel(start + level, &src);
					((IDirect3DCubeTexture8*) texture->m_d3dTextures[0])->GetCubeMapSurface(FUN_inline_CubeFace(face), level, &dst);
					FUN_004aeac0(0, src, &srcLocked);
					FUN_004aeac0(0, dst, &dstLocked);
					FUN_004aeb10(&srcDesc, src);
					FUN_004aeb10(&dstDesc, dst);
					if (srcDesc.Size == dstDesc.Size) {
						COPY_VARS(dstLocked.pBits, srcLocked.pBits, srcDesc.Size, cubeCopy);
					}
					FUN_004aeaf0(dst);
					FUN_004aeaf0(src);
					dst->Release();
					src->Release();
				}
			}
		}
		else {
			source = &m_textures[m_defaultEnvironmentMap];
			for (level = 0; level < (texture->m_shared >> 9); level++) {
				((IDirect3DTexture8*) source->m_d3dTextures[0])->GetSurfaceLevel(start + level, &src);
				((IDirect3DTexture8*) texture->m_d3dTextures[0])->GetSurfaceLevel(level, &dst);
				FUN_004aeac0(0, src, &srcLocked);
				FUN_004aeac0(0, dst, &dstLocked);
				FUN_004aeb10(&srcDesc, src);
				FUN_004aeb10(&dstDesc, dst);
				if (srcDesc.Size == dstDesc.Size) {
					COPY_VARS(dstLocked.pBits, srcLocked.pBits, srcDesc.Size, texCopy);
				}
				FUN_004aeaf0(dst);
				FUN_004aeaf0(src);
				dst->Release();
				src->Release();
			}
		}
		if (texture->m_d3dTextures[1] != 0) {
			texture->FUN_004da020();
		}
	}
}

// FUNCTION: LEGORACERS2 0x4dbfb0
void cTexture::FUN_004dbfb0(int p_index)
{
	IDirect3DBaseTexture8* object = m_d3dTextures[p_index];
	if (object) {
		if (m_d3d.m_cube == 1) {
			object->Release();
			m_d3dTextures[p_index] = 0;
			return;
		}
		object->Release();
		m_d3dTextures[p_index] = 0;
	}
}

// Restores the device resources after a reset.
// FUNCTION: LEGORACERS2 0x4dc000
int cDisplay::FUN_004dc000()
{
	// Restored-buffer counters, never read. c2 keeps a never-read counter's increment in every loop but the LAST
	// one that bumps it (rule DEAD-IV-KEEP), so the original's kept `inc` in the first vertex / index buffer pass
	// means the second passes counted too.
	int restoredVertexBuffers = 0;
	int restoredIndexBuffers = 0;
	int i;
	for (i = 0; i < 800; i++) {
		if (m_textures[i].m_unk0x06 & 1) {
			if (m_textures[i].m_d3d.m_bit2 == 1) {
				if (!FUN_004d9160(&m_textures[i])) {
					return 0;
				}
			}
			else if (m_textures[i].m_d3d.m_bit0 == 1) {
				if (!FUN_004d9160(&m_textures[i])) {
					return 0;
				}
				m_textures[i].FUN_004da020();
			}
		}
	}
	for (i = 0; i < 0x80; i++) {
		if ((m_vertexBuffers[i].m_flagsRaw & 1) && (m_vertexBuffers[i].m_flagsRaw & 2) == 2) {
			if (!m_vertexBuffers[i].FUN_004ea130()) {
				return 0;
			}
			m_vertexBuffers[i].FUN_004ea180();
			restoredVertexBuffers++;
		}
	}
	for (i = 0; i < 5000; i++) {
		if ((m_indexBuffers[i].m_flagsRaw & 1) && (m_indexBuffers[i].m_flagsRaw & 0x10) == 0x10) {
			if (!m_indexBuffers[i].FUN_004e9ef0()) {
				return 0;
			}
			m_indexBuffers[i].FUN_004e9f40();
			m_indexBuffers[i].m_flagsRaw = ((m_indexBuffers[i].m_flagsRaw & 2) << 1) | (m_indexBuffers[i].m_flagsRaw & 0xfffffffb);
			restoredIndexBuffers++;
		}
	}
	for (i = 0; i < 800; i++) {
		if ((m_textures[i].m_unk0x06 & 1) && m_textures[i].m_d3d.m_bit2 == 0 && m_textures[i].m_d3d.m_bit0 == 0) {
			if (!FUN_004d9160(&m_textures[i])) {
				return 0;
			}
			m_textures[i].FUN_004da020();
		}
	}
	for (i = 0; i < 0x80; i++) {
		if ((m_vertexBuffers[i].m_flagsRaw & 1) && !(m_vertexBuffers[i].m_flagsRaw & 2)) {
			if (!m_vertexBuffers[i].FUN_004ea130()) {
				return 0;
			}
			m_vertexBuffers[i].FUN_004ea180();
			restoredVertexBuffers++;
		}
	}
	for (i = 0; i < 5000; i++) {
		if ((m_indexBuffers[i].m_flagsRaw & 1) && !(m_indexBuffers[i].m_flagsRaw & 0x10)) {
			if (!m_indexBuffers[i].FUN_004e9ef0()) {
				return 0;
			}
			m_indexBuffers[i].FUN_004e9f40();
			m_indexBuffers[i].m_flagsRaw = ((m_indexBuffers[i].m_flagsRaw & 2) << 1) | (m_indexBuffers[i].m_flagsRaw & 0xfffffffb);
			restoredIndexBuffers++;
		}
	}
	for (i = 0; i < 0x7d; i++) {
		GetMaterial(i);
	}
	for (i = 0; i < 5000; i++) {
		m_vertexBufferObjects[i].m_flagsRaw = ((m_vertexBufferObjects[i].m_flagsRaw & 1) << 1) | (m_vertexBufferObjects[i].m_flagsRaw & 0xfffffffd);
	}
	return 1;
}

// FUNCTION: LEGORACERS2 0x4dc210
int cDisplay::FUN_004dc210(D3DFORMAT p_format)
{
	return m_d3d->CheckDeviceFormat(m_curAdapter->m_adapter, D3DDEVTYPE_HAL, m_mode.Format, 0, D3DRTYPE_TEXTURE, p_format) == 0;
}

// Stores a display mode into the options (aspect = height / width); also in display.cpp.
static inline void FUN_inline_SetOptionsMode(sDisplayOptions* p_options, int p_width, int p_height, int p_bpp, int p_fullscreen)
{
	p_options->m_width = p_width;
	p_options->m_height = p_height;
	p_options->m_bpp = p_bpp;
	p_options->m_fullscreen = p_fullscreen;
	p_options->m_aspect = (float) p_height / p_options->m_width;
}

// FUNCTION: LEGORACERS2 0x4dc250
int cDisplay::DegradeVideoRAMScheme()
{
	// Out of video memory: steps down one quality setting per call (state in m_videoRAMScheme) and
	// returns 1 when the device has to be reset with the new settings. 0..2 no multisampling,
	// 3 a single back buffer, 4 compressed / 16-bit texture formats, 6 a smaller display mode,
	// 7 halve all textures.
	switch (m_videoRAMScheme) {
	case tVRAMHighQuality:
		m_videoRAMScheme = tVRAMNormalQuality;
	case tVRAMNormalQuality:
		m_videoRAMScheme = tVRAMNoAntiAliasing;
	case tVRAMNoAntiAliasing:
		if (m_presentParams.MultiSampleType != D3DMULTISAMPLE_NONE) {
			m_presentParams.MultiSampleType = D3DMULTISAMPLE_NONE;
			return 1;
		}
		m_videoRAMScheme = tVRAMLowerSurfaces;
	case tVRAMLowerSurfaces:
		if (m_presentParams.BackBufferCount > 1) {
			m_presentParams.BackBufferCount = 1;
			return 1;
		}
		m_videoRAMScheme = tVRAMCompressAppropriate;
	case tVRAMCompressAppropriate: {
		m_videoRAMScheme = tVRAMCompressAll;
		for (int i = 0; i < 8; i++) {
			int index = FUN_004da240(i, 1, 0);
			sTextureEntry* entry = &m_entries[index];
			m_unk0x824[i + 8] = entry;
			index = FUN_004da240(i, 0, entry->m_unk0x04);
			m_unk0x824[i] = &m_entries[index];
		}
		return 0;
	}
	case tVRAMCompressAll:
		m_videoRAMScheme = tVRAMLowerScreenResolution;
	case tVRAMLowerScreenResolution:
		if (gpDisplayChars->m_fullscreen == 1) {
			int bpp = m_bpp;
			int refresh = m_mode.RefreshRate;
			int width = m_mode.Width - 1;
			int height = m_mode.Height - 1;
			if (width > 640 && height > 480) {
				while (refresh != -1) {
					while (1) {
						if (FindMode(&width, &height, &bpp, &refresh) == 1) {
							m_presentParams.BackBufferWidth = m_mode.Width;
							m_presentParams.BackBufferHeight = m_mode.Height;
							m_presentParams.BackBufferFormat = m_mode.Format;
							FUN_004aebb0();
							FUN_inline_SetOptionsMode(gpDisplayChars, m_mode.Width, m_mode.Height, m_bpp, gpDisplayChars->m_fullscreen);
							sViewport rect(0, 0, m_mode.Width, m_mode.Height);
							SetViewport(m_unk0x24520, rect);
							return 1;
						}
						if (refresh == 0) {
							goto halve;
						}
						if (refresh <= 0) {
							break;
						}
						refresh = 0;
					}
				}
			}
		}
	halve: {
		m_videoRAMScheme = tVRAMLowerMIPLevel;
		cTexture* texture = m_textures;
		for (int n = 800; n != 0; n--, texture++) {
			if (texture->m_unk0x06 & 1) {
				texture->FUN_004d9610();
			}
		}
		return 0;
	}
	case tVRAMLowerMIPLevel:
		m_videoRAMScheme = tVRAMInsufficient;
	default:
		return 0;
	}
}

// FUNCTION: LEGORACERS2 0x4dc4c0
int cDisplay::UseHighResolutionTextures()
{
	if ((int) m_totalPhys < 0x9600000) {
		return 0;
	}
	if (m_compressionLevel >= 4) {
		return 0;
	}
	if (GetVideoRAMScheme() > 0) {
		return 0;
	}
	return (int) m_textureMem >= 0x1000000;
}

// FUNCTION: LEGORACERS2 0x4dc510
void cDisplay::SetVideoRAMScheme(eVideoRAMScheme p_value)
{
	m_videoRAMScheme = p_value;
	for (int i = 0; i < 8; i++) {
		int index = FUN_004da240(i, 1, 0);
		sTextureEntry* entry = &m_entries[index];
		m_unk0x824[8 + i] = entry;
		index = FUN_004da240(i, 0, entry->m_unk0x04);
		m_unk0x824[i] = &m_entries[index];
	}
}
