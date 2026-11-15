#include "display.h"
#include "maths.h"
#include "renderstate.h"

// Texture management of the display (0x4d87e0 - 0x4dc570): texture slots (cTexture), the table of
// texture entries at cDisplay+0x23960, size and format choices. The class is declared in display.h.

extern IDirect3DDevice8* g_unk0x58b8f0;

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

// FUNCTION: LEGORACERS2 0x4d9030
int FUN_004d9030(unsigned int p_a, unsigned int p_b)
{
	if (p_a < p_b) {
		p_b = p_a;
	}
	int n = 0;
	for (; (int) p_b > 3; p_b = (int) p_b >> 1) {
		n++;
	}
	return n;
}

// FUNCTION: LEGORACERS2 0x4d9ae0
void cDisplay::FUN_004d9ae0(int* p_width, int* p_height)
{
	unsigned int limit = m_curAdapter->m_caps.MaxTextureHeight;
	if (limit >= 0x400) {
		limit = 0x400;
	}
	int w = *p_width;
	if (w <= 4) {
		w = 4;
	}
	*p_width = w;
	int h = *p_height;
	if (h <= 4) {
		h = 4;
	}
	*p_height = h;
	w = *p_width;
	if (w >= (int) limit) {
		w = limit;
	}
	*p_width = FUN_004a5dc0(w);
	h = *p_height;
	if (h >= (int) limit) {
		h = limit;
	}
	h = FUN_004a5dc0(h);
	*p_height = h;
	if (m_curAdapter->m_caps.TextureCaps & D3DPTEXTURECAPS_SQUAREONLY) {
		if (*p_width > h) {
			h = *p_width;
		}
		*p_height = h;
		*p_width = h;
	}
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

// Nearest palette entry (squared RGB distance) among those with the same alpha bit; the palette
// has 256 four-byte entries.
// FUNCTION: LEGORACERS2 0x4db5c0
unsigned char FUN_004db5c0(const unsigned char* p_palette, unsigned int p_colour)
{
	unsigned int bestDistance = 0xffffffff;
	unsigned char alpha = -((p_colour & 0x80000000) != 0);
	unsigned int best = 0;
	for (unsigned int i = 0; i < 0x100; i++, p_palette += 4) {
		if (alpha == p_palette[3]) {
			int dr = (p_colour & 0xff) - p_palette[0];
			int dg = ((p_colour >> 8) & 0xff) - p_palette[1];
			int db = ((p_colour >> 16) & 0xff) - p_palette[2];
			unsigned int distance = (dg * dg) + (db * db) + (dr * dr);
			if (bestDistance > distance) {
				bestDistance = distance;
				best = i;
			}
		}
	}
	return (unsigned char) best;
}

// FUNCTION: LEGORACERS2 0x4db900
void cDisplay::VTable0x11c(int p_index, int p_value)
{
	m_unk0x22cdc[p_index] = p_value;
}

// FUNCTION: LEGORACERS2 0x4db920
void cTexture::FUN_004db920(const sTextureSource* p_source, int p_totalPhys)
{
	unsigned int flags;
	if (p_source->m_bpp == 8) {
		flags = m_d3dFlags & 0xffc0003f;
	}
	else if (p_source->m_bpp == 16) {
		flags = (m_d3dFlags & 0xffc0007f) | 0x40;
	}
	else if (p_source->m_bpp == 24) {
		flags = (m_d3dFlags & 0xffc000bf) | 0x80;
	}
	else {
		flags = (m_d3dFlags & 0xffc000ff) | 0xc0;
	}
	m_d3dFlags = flags;
	if (p_totalPhys < 0x6400000) {
		if ((m_d3dFlags & 0x3fffc0) > 0x40) {
			m_d3dFlags = (m_d3dFlags & 0xffc0007f) | 0x40;
		}
	}
	if (p_source->m_unk0x0f & 8) {
		m_d3dFlags |= 0x100;
	}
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

// FUNCTION: LEGORACERS2 0x4dc210
int cDisplay::FUN_004dc210(D3DFORMAT p_format)
{
	return m_d3d->CheckDeviceFormat(m_curAdapter->m_adapter, D3DDEVTYPE_HAL, m_mode.Format, 0, D3DRTYPE_TEXTURE, p_format) == 0;
}

// FUNCTION: LEGORACERS2 0x4dc4c0
int cDisplay::VTable0x178()
{
	if (m_totalPhys < 0x9600000) {
		return 0;
	}
	if (m_unk0x4d8 >= 4) {
		return 0;
	}
	if (GetUnk0x7ec() > 0) {
		return 0;
	}
	return m_textureMem >= 0x1000000;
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
