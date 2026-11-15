#ifndef MOVIERENDERER_H
#define MOVIERENDERER_H

#include <streams.h>

#include <d3d8.h>

#include "display.h" // cTextureEntrySub

// Unit 0x4994e0 - 0x49a370: the game's DirectShow video renderer (see movierenderer.cpp).

int FUN_004b4a60(const char* p_switch);
extern char g_cheatSwitch[]; // 0x53ecc8, "fol"

// One corner of a tile's screen-space quad (FVF 0x1c4: XYZRHW | DIFFUSE | SPECULAR | TEX1).
// SIZE 0x20
struct sMovieVertex {
	sMovieVertex() : m_z(0.0f)
	{
		unsigned char* colours = (unsigned char*) &m_diffuse;
		colours[0] = 0;
		colours[1] = 0;
		colours[2] = 0;
		colours[3] = 0;
		colours[4] = 0;
		colours[5] = 0;
		colours[6] = 0;
		colours[7] = 0;
	}

	float m_x;                // 0x00
	float m_y;                // 0x04
	float m_z;                // 0x08
	float m_rhw;              // 0x0c
	unsigned int m_diffuse;   // 0x10
	unsigned int m_specular;  // 0x14
	float m_tu;               // 0x18
	float m_tv;               // 0x1c
};

// SIZE 0x278
// VTABLE: LEGORACERS2 0x53489c CUnknown
// VTABLE: LEGORACERS2 0x534860 IBaseFilter
// VTABLE: LEGORACERS2 0x53484c IAMovieSetup
// VTABLE: LEGORACERS2 0x534828 IQualProp
// VTABLE: LEGORACERS2 0x534814 IQualityControl
class cMovieRenderer : public CBaseVideoRenderer {
public:
	cMovieRenderer(LPUNKNOWN p_unknown, HRESULT* p_result); // 0x499920
	~cMovieRenderer();                                      // 0x499a00

	HRESULT CheckMediaType(const CMediaType* p_type);       // 0x499a70
	HRESULT SetMediaType(const CMediaType* p_type);         // 0x499ac0
	HRESULT DoRenderSample(IMediaSample* p_sample);         // 0x499d30
	int FUN_0049a1e0(IMediaEvent* p_events);                // 0x49a1e0
	void FUN_0049a210();                                    // 0x49a210

	LONG m_width;                         // 0x148
	LONG m_height;                        // 0x14c
	LONG m_pitch;                         // 0x150 bytes per source row (RGB24 / RGB32, 4-aligned)
	IDirect3DTexture8* m_sysTextures[8];  // 0x154 system-memory tiles, locked and filled
	IDirect3DTexture8* m_textures[8];     // 0x174 the default-pool tiles they are copied to
	int m_numTextures;                    // 0x194
	int m_cols;                           // 0x198 tiles across
	int m_rows;                           // 0x19c tiles down
	int m_bytesPerPixel;                  // 0x1a0 of the source (3 or 4)
	D3DFORMAT m_format;                   // 0x1a4
	int m_tileWidth;                      // 0x1a8
	int m_tileHeight;                     // 0x1ac
	sMovieVertex m_vertices[4];           // 0x1b0
	cTextureEntrySub m_formatInfo;        // 0x230 channel shifts (6 bytes), bytes per pixel at +0x1c
	int m_ready;                          // 0x250
	D3DSURFACE_DESC m_desc;               // 0x254 the back buffer
	int m_unk0x274;                       // 0x274
};

int FUN_00499500(const char* p_file, int p_skippable);

#endif // MOVIERENDERER_H
