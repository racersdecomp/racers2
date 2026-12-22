#ifndef MOVIERENDERER_H
#define MOVIERENDERER_H

#include <streams.h>

#include <d3d8.h>

#include "Engine/Render/BGRA.h"
#include "Engine/Direct3D/D3D Renderer Setup.h" // cTextureEntrySub
#include "Engine/Direct3D/D3D Display Unused.h"

// Unit 0x4994e0 - 0x49a370: the game's DirectShow video renderer (see DirectShow Renderer.cpp).


// One corner of a tile's screen-space quad (FVF 0x1c4: XYZRHW | DIFFUSE | SPECULAR | TEX1).
// SIZE 0x20
struct sMovieVertex {
	sMovieVertex() : m_Z(0.0f), m_Diffuse(0, 0, 0, 0), m_Specular(0, 0, 0, 0) {}

	float m_X;                // 0x00
	float m_Y;                // 0x04
	float m_Z;                // 0x08
	float m_Rhw;              // 0x0c
	cBGRA m_Diffuse;          // 0x10
	cBGRA m_Specular;         // 0x14
	float m_Tu;               // 0x18
	float m_Tv;               // 0x1c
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
	int IsPlaying(IMediaEvent* p_events); // false once EC_COMPLETE arrives. UNSURE-NAME
	void CopyFrame(); // copy the frame into the textures. UNSURE-NAME

	LONG m_Width;                         // 0x148
	LONG m_Height;                        // 0x14c
	LONG m_Pitch;                         // 0x150 bytes per source row (RGB24 / RGB32, 4-aligned)
	IDirect3DTexture8* m_SysTextures[8];  // 0x154 system-memory tiles, locked and filled
	IDirect3DTexture8* m_Textures[8];     // 0x174 the default-pool tiles they are copied to
	int m_numTextures;                    // 0x194
	int m_Cols;                           // 0x198 tiles across
	int m_Rows;                           // 0x19c tiles down
	int m_BytesPerPixel;                  // 0x1a0 of the source (3 or 4)
	D3DFORMAT m_Format;                   // 0x1a4
	int m_TileWidth;                      // 0x1a8
	int m_TileHeight;                     // 0x1ac
	sMovieVertex m_Vertices[4];           // 0x1b0
	cTextureEntrySub m_FormatInfo;        // 0x230 channel shifts (6 bytes), bytes per pixel at +0x1c
	int m_Ready;                          // 0x250
	D3DSURFACE_DESC m_Desc;               // 0x254 the back buffer
	int m_IsPlaying;                       // 0x274 UNSURE-NAME
};

int PlayMovieFile(const char* p_file, int p_skippable); // UNSURE-NAME

#endif // MOVIERENDERER_H
