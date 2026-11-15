#include "screenshot.h"

#include "display.h"
#include "filecat.h"
#include "maths.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

// 0x4bb1b0 / 0x4bb1c0: g_twoPi initialiser from maths.h (compiler-generated).
// 0x4bb1d0 / 0x4bb1e0: constructor call for g_unk0x679ef8 (compiler-generated).

// Directory the screenshots are written to.
// GLOBAL: LEGORACERS2 0x679ef8
sFileName g_unk0x679ef8;

// GLOBAL: LEGORACERS2 0x679f80
int g_unk0x679f80 = 0;

// The Direct3D device of the display (cDisplay instance 0x58b140, member m_device at 0x7b0).
extern IDirect3DDevice8* g_unk0x58b8f0;

// FUNCTION: LEGORACERS2 0x4bb1f0
void FUN_004bb1f0(const sFileName* p_dir)
{
	g_unk0x679ef8 = *p_dir;
	g_unk0x679f80 = 1;
}

// FUNCTION: LEGORACERS2 0x4bb210
void FUN_004bb210()
{
	IDirect3DSurface8* surface = 0;
	unsigned short screenWidth = GetSystemMetrics(SM_CXSCREEN);
	unsigned short screenHeight = GetSystemMetrics(SM_CYSCREEN);
	unsigned int number = 0;

	if (!g_unk0x679f80) {
		return;
	}

	g_unk0x58b8f0->CreateImageSurface(screenWidth, screenHeight, D3DFMT_A8R8G8B8, &surface);
	g_unk0x58b8f0->GetFrontBuffer(surface);

	int x0;
	int y0;
	int x1;
	int y1;
	RECT rect;

	if (!g_unk0x65307c->m_fullscreen) {
		RECT client;
		GetClientRect(g_unk0x67a4a0.m_view, &client);
		unsigned short windowWidth = FUN_004b4b80(g_unk0x67a4a0.m_view);
		unsigned short windowHeight = FUN_004b4bb0(g_unk0x67a4a0.m_view);
		x0 = (windowWidth - client.right) / 2;
		y0 = windowHeight - client.bottom - x0;
		x1 = client.right - x0;
		y1 = y0 + client.bottom;
		rect.left = FUN_004b4be0(g_unk0x67a4a0.m_view) + client.left;
		rect.right = FUN_004b4be0(g_unk0x67a4a0.m_view) + client.right;
		rect.bottom = FUN_004b4c00(g_unk0x67a4a0.m_view) + client.bottom;
		rect.top = FUN_004b4c00(g_unk0x67a4a0.m_view) + client.top;
	}
	else {
		x1 = g_unk0x65307c->m_width & 0xffff;
		y1 = g_unk0x65307c->m_height & 0xffff;
		y0 = 0;
		x0 = 0;
		rect.left = 0;
		rect.right = x1;
		rect.bottom = y1;
		rect.top = 0;
	}

	D3DLOCKED_RECT locked;
	if (FAILED(surface->LockRect(&locked, &rect, D3DLOCK_READONLY))) {
		if (surface) {
			surface->Release();
		}
		return;
	}

	int width = x1 - x0;
	unsigned char* pixels = (unsigned char*) malloc((y1 * 3 - y0 * 3) * width);
	unsigned char* dst = pixels;

	for (int y = y1 - 1; y >= y0; y--) {
		unsigned int* src = (unsigned int*) ((char*) locked.pBits + locked.Pitch * y + x0 * 4);
		for (int x = x0; x < x1; x++) {
			unsigned int pixel = *src++;
			*(unsigned short*) dst = pixel;
			dst += 2;
			*dst++ = pixel >> 16;
		}
	}

	BITMAPFILEHEADER fileHeader;
	BITMAPINFOHEADER infoHeader;
	int height = y1 - y0;
	fileHeader.bfType = 0x4d42;
	fileHeader.bfSize = (x1 * 3 - x0 * 3) * height + 0x36;
	fileHeader.bfReserved1 = 0;
	fileHeader.bfReserved2 = 0;
	fileHeader.bfOffBits = 0x36;
	infoHeader.biSize = 0x28;
	infoHeader.biWidth = width;
	infoHeader.biHeight = height;
	infoHeader.biPlanes = 1;
	infoHeader.biBitCount = 24;
	infoHeader.biCompression = 0;
	infoHeader.biSizeImage = 0;
	infoHeader.biXPelsPerMeter = 0xb12;
	infoHeader.biYPelsPerMeter = 0xb12;
	infoHeader.biClrUsed = 0;
	infoHeader.biClrImportant = 0;

	CreateDirectoryA(g_unk0x679ef8.m_name, NULL);
	cFileCat::FUN_004a2500()->FUN_004a2d80(1, 1);

	int found = 0;
	char path[0x80];
	do {
		char name[0x20];
		strcpy(path, g_unk0x679ef8.m_name);
		sprintf(name, "\\Photo%03d.bmp", number++);
		strcat(path, name);

		if (!cFile::FUN_004a2300(path)) {
			found = 1;
			break;
		}
	} while (number < 1000);

	if (found) {
		cFile file(path, 1, &found);
		if (found) {
			file.Write(&fileHeader, sizeof(fileHeader));
			file.Write(&infoHeader, sizeof(infoHeader));
			file.Write(pixels, infoHeader.biHeight * infoHeader.biWidth * 3);
		}
		file.FUN_004a22b0();
	}

	cFileCat::FUN_004a2500()->FUN_004a2d80(1, 0);
	free(pixels);
	surface->UnlockRect();
	if (surface) {
		surface->Release();
	}
}
