#include "display.h"
#include "maths.h"
#include "model.h"
#include "renderstate.h"

#include <stdlib.h>
#include <string.h>

// Texture management of the display (0x4d87e0 - 0x4dc570): texture slots (cTexture), the table of
// texture entries at cDisplay+0x23960, size and format choices. The class is declared in display.h.

extern IDirect3DDevice8* g_unk0x58b8f0;

// GLOBAL: LEGORACERS2 0x67bb6c
HRESULT g_unk0x67bb6c;

inline cDisplay* GetDisplay()
{
	return (cDisplay*) &g_unk0x58b140;
}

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
		int f = *format;
		if (m_d3d->CheckDeviceFormat(m_curAdapter->m_adapter, D3DDEVTYPE_HAL, m_mode.Format, 0, D3DRTYPE_TEXTURE, (D3DFORMAT) f) == 0) {
			FUN_004d8800(f);
		}
	}
	for (int i = 0; i < 8; i++) {
		int r = FUN_004da240(i, 1, 0);
		sTextureEntry* entry = &m_entries[r];
		m_unk0x824[8 + i] = entry;
		r = FUN_004da240(i, 0, entry->m_unk0x04);
		m_unk0x824[i] = &m_entries[r];
	}
	return 1;
}

// FUNCTION: LEGORACERS2 0x4d9030
int cDisplay::FUN_004d9030(unsigned int p_a, unsigned int p_b)
{
	if (p_a < p_b) {
		p_b = p_a;
	}
	int n = 0;
	for (; (int) p_b >= 4; p_b = (int) p_b >> 1) {
		n++;
	}
	return n;
}

// FUNCTION: LEGORACERS2 0x4d9050
int cDisplay::FUN_004d9050(cTexture* p_texture, int p_flag)
{
	unsigned int flags = p_texture->m_d3dFlags;
	if ((flags & 8) == 8 || (flags & 4) == 4) {
		p_flag = 0;
	}
	if ((flags & 4) == 4) {
		p_texture->m_d3dFlags = flags & 0xffffffef;
		return 1;
	}
	sTextureEntry* entry = m_unk0x824[(flags >> 6) & 0xffff];
	sTextureEntry* other;
	if (p_flag == 1) {
		other = m_unk0x824[8 + ((p_texture->m_d3dFlags >> 6) & 0xffff)];
	}
	else {
		other = entry;
	}
	flags = ((other != entry) << 4) | (p_texture->m_d3dFlags & 0xffffffef);
	p_texture->m_d3dFlags = flags;
	IDirect3DDevice8* device = m_device;
	if ((flags & 8) == 8) {
		g_unk0x67bb6c = device->CreateCubeTexture(p_texture->m_width, p_texture->m_unk0x90 >> 9, 0, (D3DFORMAT) entry->m_unk0x00, D3DPOOL_SYSTEMMEM,
												  (IDirect3DCubeTexture8**) &p_texture->m_d3dTextures[0]);
	}
	else {
		g_unk0x67bb6c = device->CreateTexture(p_texture->m_width, p_texture->m_height, p_texture->m_unk0x90 >> 9, 0, (D3DFORMAT) entry->m_unk0x00,
											  D3DPOOL_SYSTEMMEM, (IDirect3DTexture8**) &p_texture->m_d3dTextures[0]);
	}
	if (g_unk0x67bb6c != 0) {
		return 0;
	}
	return 1;
}

// FUNCTION: LEGORACERS2 0x4d9160
int cDisplay::FUN_004d9160(cTexture* p_texture)
{
	if (p_texture->m_d3dTextures[0] && !p_texture->m_d3dTextures[1]) {
		unsigned int flags = p_texture->m_d3dFlags;
		if ((flags & 4) == 4) {
			int result;
			if ((flags & 8) == 8) {
				result = m_device->CreateCubeTexture(p_texture->m_width, p_texture->m_unk0x90 >> 9, D3DUSAGE_RENDERTARGET, m_mode.Format, D3DPOOL_DEFAULT,
												   (IDirect3DCubeTexture8**) &p_texture->m_d3dTextures[1]);
			}
			else {
				result = m_device->CreateTexture(p_texture->m_width, p_texture->m_height, p_texture->m_unk0x90 >> 9, D3DUSAGE_RENDERTARGET, m_mode.Format,
											   D3DPOOL_DEFAULT, (IDirect3DTexture8**) &p_texture->m_d3dTextures[1]);
			}
			if (result != 0) {
				return 0;
			}
		}
		else {
			sTextureEntry* entry;
			if ((flags & 0x10) == 0x10) {
				entry = m_unk0x824[8 + ((flags >> 6) & 0xffff)];
			}
			else {
				entry = m_unk0x824[(flags >> 6) & 0xffff];
			}
			int result;
			if ((flags & 8) == 8) {
				result = m_device->CreateCubeTexture(p_texture->m_width, p_texture->m_unk0x90 >> 9, 0, (D3DFORMAT) entry->m_unk0x00, D3DPOOL_DEFAULT,
												   (IDirect3DCubeTexture8**) &p_texture->m_d3dTextures[1]);
			}
			else {
				result = m_device->CreateTexture(p_texture->m_width, p_texture->m_height, p_texture->m_unk0x90 >> 9, 0, (D3DFORMAT) entry->m_unk0x00,
											   D3DPOOL_DEFAULT, (IDirect3DTexture8**) &p_texture->m_d3dTextures[1]);
			}
			if (result != 0) {
				return 0;
			}
		}
	}
	return 1;
}

// FUNCTION: LEGORACERS2 0x4d9ae0
void cDisplay::FUN_004d9ae0(int* p_width, int* p_height, int p_unused)
{
	unsigned int limit = m_curAdapter->m_caps.MaxTextureHeight;
	if (limit >= 0x400) {
		limit = 0x400;
	}
	int a = *p_width;
	if (a <= 4) {
		a = 4;
	}
	*p_width = a;
	int b = *p_height;
	if (b <= 4) {
		b = 4;
	}
	*p_height = b;
	a = *p_width;
	if ((int) limit <= a) {
		a = limit;
	}
	a = FUN_004a5dc0(a);
	*p_width = a;
	b = *p_height;
	if ((int) limit <= b) {
		b = limit;
	}
	b = FUN_004a5dc0(b);
	*p_height = b;
	if (m_curAdapter->m_caps.TextureCaps & D3DPTEXTURECAPS_SQUAREONLY) {
		if (b < *p_width) {
			b = *p_width;
		}
		*p_height = b;
		*p_width = b;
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
	unsigned int caps = m_curAdapter->m_caps.TextureCaps;
	unsigned int levels;
	if (p_flag2 == 0) {
		if (!(caps & D3DPTEXTURECAPS_MIPMAP)) {
			levels = 1;
			goto chosen;
		}
	}
	else {
		levels = 1;
		if (!(caps & D3DPTEXTURECAPS_MIPCUBEMAP)) {
			goto chosen;
		}
	}
	levels = p_levels;
chosen:
	FUN_004d9ae0((int*) &p_width, (int*) &p_height, p_flag2);
	if (levels == 0) {
		levels = 100;
	}
	if (levels >= (unsigned int) FUN_004d9030(p_width, p_height)) {
		levels = FUN_004d9030(p_width, p_height);
	}
	if ((GetUnk0x7ec() >= 7 || m_unk0x4d8 >= 8) && levels > 4) {
		p_width = (int) p_width >> 1;
		p_height = (int) p_height >> 1;
		levels--;
		halved = 1;
	}
	p_texture->m_d3dTextures[1] = 0;
	p_texture->m_d3dTextures[0] = 0;
	p_texture->m_unk0x8e = 0;
	p_texture->m_width = (short) p_width;
	p_texture->m_height = (short) p_height;
	p_texture->m_unk0x90 = (((p_byte & 0x7f) | (levels << 7)) << 2) | (p_texture->m_unk0x90 & 3);
	p_texture->m_d3dFlags = ((((halved << 2) | (p_flag2 & 1)) << 1 | (p_flag1 & 1)) << 2) | (p_texture->m_d3dFlags & 0xffffffd3);
	return 1;
}

// FUNCTION: LEGORACERS2 0x4d9cb0
int cDisplay::VTable0x0e0(int p_id, sTextureSource* p_source, int, int)
{
	VTable0x11c(p_id, p_id);
	cTexture* texture = &m_textures[p_id];
	if (!FUN_004d9970(texture, p_source->m_width, p_source->m_height, p_source->m_levels, 0, p_source->m_bpp, 0)) {
		return 0;
	}
	texture->FUN_004db920(p_source, m_totalPhys);
	unsigned short bits;
	if (GetUnk0x7ec() < 5 && m_unk0x4d8 < 6) {
		bits = p_source->m_unk0x0e >> 9;
	}
	else {
		bits = p_source->m_unk0x0e >> 10;
	}
	bits &= 1;
	if (m_unk0x4d8 == 1) {
		if (GetUnk0x7ec() <= 1) {
			bits = 0;
		}
	}
	if (!FUN_004d9050(texture, bits)) {
		texture->VTable0x0c();
		texture->m_flags &= 0xfffe;
		return 0;
	}
	if (m_unk0xc7ed4 == 1) {
		FUN_004d9160(texture);
	}
	FUN_004d9b70(p_source);
	if (!FUN_004d92a0(texture, p_source, 0)) {
		return 0;
	}
	texture->FUN_004da020();
	return 1;
}

// FUNCTION: LEGORACERS2 0x4d9dc0
int cDisplay::VTable0x0ec(int p_id, sTextureSource* p_source, int, int p_mode)
{
	VTable0x11c(p_id, p_id);
	cTexture* texture;
	if (p_mode == 0) {
		texture = &m_textures[p_id];
		if (!FUN_004d9970(texture, p_source->m_width, p_source->m_height, p_source->m_levels, 0, p_source->m_bpp, 1)) {
			return 0;
		}
		short width = texture->m_width;
		if (texture->m_height < width) {
			texture->m_height = width;
		}
		if (width < texture->m_height) {
			texture->m_width = texture->m_height;
		}
		texture->FUN_004db920(p_source, m_totalPhys);
		unsigned int bits;
		if (GetUnk0x7ec() < 5 && m_unk0x4d8 < 6) {
			bits = p_source->m_unk0x0e >> 9;
		}
		else {
			bits = p_source->m_unk0x0e >> 10;
		}
		bits &= 1;
		if (m_unk0x4d8 == 1) {
			if (GetUnk0x7ec() <= 1) {
				bits = 0;
			}
		}
		if (!FUN_004d9050(texture, bits)) {
			texture->VTable0x0c();
			texture->m_flags &= 0xfffe;
			return 0;
		}
		if (m_unk0xc7ed4 == 1) {
			FUN_004d9160(texture);
		}
	}
	else {
		texture = &m_textures[p_id];
	}
	FUN_004d9b70(p_source);
	if (!FUN_004d92a0(texture, p_source, p_mode)) {
		return 0;
	}
	texture->FUN_004da020();
	return 1;
}

// FUNCTION: LEGORACERS2 0x4d9f20
int cDisplay::VTable0x0d4(int p_mode, int p_id, unsigned int p_width, unsigned int p_height, unsigned int p_levels, int* p_out, unsigned int p_flag)
{
	VTable0x11c(p_id, p_id);
	cTexture* texture = &m_textures[p_id];
	if (!FUN_004d9970(texture, p_width, p_height, p_levels, p_flag, 0, 0)) {
		return 0;
	}
	*p_out = 0;
	switch (p_mode) {
	case 0:
		texture->m_d3dFlags = (texture->m_d3dFlags & 0xffc001ff) | 0x1c0;
		break;
	case 1:
		texture->m_d3dFlags = (texture->m_d3dFlags & 0xffc001ff) | 0x1c0;
		if (m_unk0x824[(texture->m_d3dFlags >> 6) & 0xffff]->m_unk0x00 == 0x15) {
			*p_out = 1;
		}
		break;
	case 2:
		texture->m_d3dFlags = (texture->m_d3dFlags & 0xffc000ff) | 0xc0;
		break;
	}
	if (!FUN_004d9050(texture, 0)) {
		texture->VTable0x0c();
		texture->m_flags &= 0xfffe;
		return 0;
	}
	if (m_unk0xc7ed4 == 1) {
		FUN_004d9160(texture);
	}
	return 1;
}

// FUNCTION: LEGORACERS2 0x4da1e0
void cDisplay::VTable0x0e4(int p_index)
{
	if (p_index != -1) {
		cTexture* texture = &m_textures[p_index];
		IDirect3DBaseTexture8** slot = texture->m_d3dTextures;
		for (int i = 2; i != 0; i--) {
			IDirect3DBaseTexture8* object = *slot;
			if (object) {
				if ((texture->m_d3dFlags & 8) == 8) {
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

// FUNCTION: LEGORACERS2 0x4da490
int cTexture::FUN_004da490(void** p_bits, int p_unused, int* p_pitch)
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
void cTexture::FUN_004da500(int p_unused)
{
	IDirect3DSurface8* surface;

	((IDirect3DTexture8*) m_d3dTextures[0])->GetSurfaceLevel(0, &surface);
	GetDisplay()->FUN_004aeaf0(surface);
	surface->Release();
	FUN_004da020();
}

// FUNCTION: LEGORACERS2 0x4da540
void cTexture::FUN_004da540(int p_unused)
{
	IDirect3DSurface8* surface;
	D3DLOCKED_RECT rect;
	int flag = 0;
	sTextureEntry* table = GetDisplay()->m_unk0x824[(m_d3dFlags >> 6) & 0xffff];

	((IDirect3DTexture8*) m_d3dTextures[0])->GetSurfaceLevel(0, &surface);
	if ((m_d3dFlags & 0x20) == 0x20) {
		flag = 1;
	}
	if (GetDisplay()->FUN_004aeac0(0, surface, &rect) == 1) {
		GetDisplay()->FUN_004d8c90(flag, p_unused, table, &rect);
		GetDisplay()->FUN_004aeaf0(surface);
	}
	surface->Release();
	FUN_004da020();
}

// Reads the decimal number that follows p_needle in p_haystack.
// FUNCTION: LEGORACERS2 0x4dabe0
int FUN_004dabe0(const char* p_haystack, const char* p_needle, int* p_out)
{
	char buffer[260] = "";
	char* out = buffer;
	char* found = strstr(p_haystack, p_needle);
	if (found) {
		char* p = found + strlen(p_needle);
		char c = *p;
		while (c != 0) {
			while (c >= '0' && c <= '9') {
				*out = c;
				out++;
				p++;
				c = *p;
			}
			if (out > buffer) {
				*out = 0;
				*p_out = atoi(buffer);
				return 1;
			}
			p++;
			c = *p;
		}
	}
	return 0;
}

// Nearest palette entry (squared RGB distance) among those with the same alpha bit; the palette
// has 256 four-byte entries. The alpha byte of the colour and the best index are kept in the
// parameter slots.
// FUNCTION: LEGORACERS2 0x4db5c0
unsigned char __stdcall FUN_004db5c0(const unsigned char* p_palette, int p_colour)
{
	unsigned int bestDistance = 0xffffffff;
	unsigned char* colourBytes = (unsigned char*) &p_colour;
	colourBytes[3] = -((colourBytes[3] & 0x80) != 0);
	const unsigned char* entry = p_palette;
	for (unsigned int i = 0; i < 0x100; i++, entry += 4) {
		if (colourBytes[3] == entry[3]) {
			int dg = ((p_colour >> 8) & 0xff) - entry[1];
			int db = ((p_colour >> 16) & 0xff) - entry[2];
			int dr = (p_colour & 0xff) - entry[0];
			unsigned int distance = (db * db) + (dg * dg) + (dr * dr);
			if (bestDistance > distance) {
				bestDistance = distance;
				p_palette = (const unsigned char*) i;
			}
		}
	}
	return (unsigned char) p_palette;
}

// FUNCTION: LEGORACERS2 0x4db900
void cDisplay::VTable0x11c(int p_index, int p_value)
{
	m_unk0x22cdc[p_index] = p_value;
}

// FUNCTION: LEGORACERS2 0x4db920
void cTexture::FUN_004db920(const sTextureSource* p_source, int p_totalPhys)
{
	int bpp = p_source->m_bpp;
	switch (bpp) {
	case 8:
		m_d3dFlags = m_d3dFlags & 0xffc0003f;
		break;
	case 16:
		m_d3dFlags = (m_d3dFlags & 0xffc0007f) | 0x40;
		break;
	case 24:
		m_d3dFlags = (m_d3dFlags & 0xffc000bf) | 0x80;
		break;
	default:
		m_d3dFlags = (m_d3dFlags & 0xffc000ff) | 0xc0;
		break;
	}
	if (p_totalPhys < 0x6400000) {
		if ((m_d3dFlags & 0x3fffc0) > 0x40) {
			m_d3dFlags = (m_d3dFlags & 0xffc0007f) | 0x40;
		}
	}
	if ((p_source->m_unk0x0e >> 8) & 8) {
		m_d3dFlags |= 0x100;
	}
}

// FUNCTION: LEGORACERS2 0x4db9c0
void cDisplay::FUN_004db9c0()
{
	int i;
	for (i = 0; i < 800; i++) {
		if ((m_textures[i].m_flags & 1) && m_textures[i].m_d3dTextures[1]) {
			if ((m_textures[i].m_d3dFlags & 8) == 8) {
				m_textures[i].m_d3dTextures[1]->Release();
			}
			else {
				m_textures[i].m_d3dTextures[1]->Release();
			}
			m_textures[i].m_d3dTextures[1] = 0;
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
int cDisplay::VTable0x008(int p_mode)
{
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
			return 1;
		case 2:
			if (m_unk0xc7ed0 == 1) {
				FUN_004db9c0();
			}
			FUN_004dbbe0();
			CreateVertexBuffers();
			int ok = FUN_004dc000();
			while (1) {
				if (ok) {
					m_unk0xc7ed0 = 1;
					m_unk0xc7ecc = 0;
					return 1;
				}
				FUN_004db9c0();
				if (VTable0x18c() == 1) {
					if (m_device->TestCooperativeLevel() == D3DERR_DEVICELOST) {
						return 1;
					}
					m_device->Reset(&m_presentParams);
					m_device->TestCooperativeLevel();
					FUN_004bf6e0();
					ResetStates();
				}
				if (GetUnk0x7ec() == 8) {
					break;
				}
				CreateVertexBuffers();
				ok = FUN_004dc000();
			}
			return 0;
		}
	}
	return 1;
}

// FUNCTION: LEGORACERS2 0x4dbfb0
void cTexture::FUN_004dbfb0(int p_index)
{
	IDirect3DBaseTexture8* object = m_d3dTextures[p_index];
	if (object) {
		if ((m_d3dFlags & 8) == 8) {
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
	int a = 0;
	int b = 0;
	int i;
	for (i = 0; i < 800; i++) {
		if (m_textures[i].m_flags & 1) {
			if ((m_textures[i].m_d3dFlags & 4) == 4) {
				if (!FUN_004d9160(&m_textures[i])) {
					return 0;
				}
			}
			else if ((m_textures[i].m_d3dFlags & 1) == 1) {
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
			a++;
		}
	}
	for (a = 0; a < 5000; a++) {
		if ((m_indexBuffers[a].m_flagsRaw & 1) && (m_indexBuffers[a].m_flagsRaw & 0x10) == 0x10) {
			if (!m_indexBuffers[a].FUN_004e9ef0()) {
				return 0;
			}
			m_indexBuffers[a].FUN_004e9f40();
			m_indexBuffers[a].m_flagsRaw = ((m_indexBuffers[a].m_flagsRaw & 2) << 1) | (m_indexBuffers[a].m_flagsRaw & 0xfffffffb);
			b++;
		}
	}
	for (a = 0; a < 800; a++) {
		if ((m_textures[a].m_flags & 1) && (m_textures[a].m_d3dFlags & 5) == 0) {
			if (!FUN_004d9160(&m_textures[a])) {
				return 0;
			}
			m_textures[a].FUN_004da020();
		}
	}
	for (i = 0; i < 0x80; i++) {
		if ((m_vertexBuffers[i].m_flagsRaw & 1) && !(m_vertexBuffers[i].m_flagsRaw & 2)) {
			if (!m_vertexBuffers[i].FUN_004ea130()) {
				return 0;
			}
			m_vertexBuffers[i].FUN_004ea180();
		}
	}
	for (a = 0; a < 5000; a++) {
		if ((m_indexBuffers[a].m_flagsRaw & 1) && !(m_indexBuffers[a].m_flagsRaw & 0x10)) {
			if (!m_indexBuffers[a].FUN_004e9ef0()) {
				return 0;
			}
			m_indexBuffers[a].FUN_004e9f40();
			m_indexBuffers[a].m_flagsRaw = ((m_indexBuffers[a].m_flagsRaw & 2) << 1) | (m_indexBuffers[a].m_flagsRaw & 0xfffffffb);
		}
	}
	for (i = 0; i < 0x7d; i++) {
		((cUnk0x549dfcView*) this)->FUN_004c06d0(i);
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

// FUNCTION: LEGORACERS2 0x4dc4c0
int cDisplay::VTable0x178()
{
	if ((int) m_totalPhys < 0x9600000) {
		return 0;
	}
	if (m_unk0x4d8 >= 4) {
		return 0;
	}
	if (GetUnk0x7ec() > 0) {
		return 0;
	}
	return (int) m_textureMem >= 0x1000000;
}

// FUNCTION: LEGORACERS2 0x4dc510
void cDisplay::VTable0x188(int p_value)
{
	m_unk0x7ec = p_value;
	for (int i = 0; i < 8; i++) {
		int r = FUN_004da240(i, 1, 0);
		sTextureEntry* entry = &m_entries[r];
		m_unk0x824[8 + i] = entry;
		r = FUN_004da240(i, 0, entry->m_unk0x04);
		m_unk0x824[i] = &m_entries[r];
	}
}
