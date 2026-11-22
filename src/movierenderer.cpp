// Unit 0x4994e0 - 0x49a370: the game's own DirectShow video renderer (a class derived from the SDK's
// CBaseVideoRenderer, which is in the strmbase code at 0x49b000 and later: its constructor is
// 0x49d070, its destructor 0x49d130, and the 49 slots of its primary vtable at 0x53489c, with the
// IBaseFilter / IAMovieSetup / IQualProp / IQualityControl subobject vtables at 0x534860 /
// 0x53484c / 0x534828 / 0x534814, are the SDK's, with the game's overrides at 0x499a70, 0x499ac0
// and 0x499d30). The class follows the DX8 SDK's texture3d sample (CTextureRenderer) but cuts the
// picture into a grid of small textures, because the display's textures are limited in size.
// 0x4994e0 / 0x4994f0 are the compiler-generated initialiser of this unit's g_twoPi (not annotated).
// 0x4999c0 / 0x4999d0 are the SDK's DECLARE_IUNKNOWN AddRef / Release for the IBaseFilter subobject
// (return GetOwner()->AddRef() / Release(), this adjusted by 8: m_pUnknown); 0x49a300 .. 0x49a360
// are the compiler's adjustor thunks (sub [esp+4], N; jmp) into them and into 0x49d220.
//
// The members start at 0x148 (CBaseVideoRenderer is 0x148 in this SDK) and the object is 0x278
// bytes. Each video frame is split into tiles; every tile has a system-memory texture (locked and
// filled with the converted pixels) and a default-pool texture that UpdateTexture copies it into
// and that is drawn as a screen-space quad.
#include "movierenderer.h"

#include "display.h"
#include "model.h"

#include <stdlib.h>

#pragma comment(lib, "ole32.lib")

#include "display.h"

// GUIDs from strmiids.lib referenced by this unit:
// GLOBAL: LEGORACERS2 0x534c88
// FORMAT_VideoInfo

// GLOBAL: LEGORACERS2 0x534cf8
// MEDIATYPE_Video

// GLOBAL: LEGORACERS2 0x534ce8
// MEDIASUBTYPE_RGB24

// The three GUIDs below are the compiler's uuidof data in the original; defined here with the original
// addresses so references pair by name. The strmiids ones (IID_IGraphBuilder 0x534b68, CLSID_FilterGraph
// 0x534cc8, IID_IBaseFilter 0x534bf8, CLSID_MPEG1Splitter 0x534cb8, CLSID_DSoundRender 0x534ca8) cannot be
// defined here (strmiids.obj is one object: LNK2005), so they are annotated declarations.
// GLOBAL: LEGORACERS2 0x534b68
extern "C" const GUID IID_IGraphBuilder;
// GLOBAL: LEGORACERS2 0x534cc8
extern "C" const GUID CLSID_FilterGraph;
// GLOBAL: LEGORACERS2 0x534bf8
extern "C" const GUID IID_IBaseFilter;
// GLOBAL: LEGORACERS2 0x534cb8
extern "C" const GUID CLSID_MPEG1Splitter;
// GLOBAL: LEGORACERS2 0x534ca8
extern "C" const GUID CLSID_DSoundRender;
// GLOBAL: LEGORACERS2 0x5496a8
const GUID g_iidMediaControl = { 0x56a868b1, 0x0ad4, 0x11ce, { 0xb0, 0x3a, 0x00, 0x20, 0xaf, 0x0b, 0xa7, 0x70 } };
// GLOBAL: LEGORACERS2 0x549698
const GUID g_iidMediaEvent = { 0x56a868b6, 0x0ad4, 0x11ce, { 0xb0, 0x3a, 0x00, 0x20, 0xaf, 0x0b, 0xa7, 0x70 } };
// GLOBAL: LEGORACERS2 0x549770
const GUID g_clsidMovieRenderer = { 0x71771540, 0x2017, 0x11cf, { 0xae, 0x26, 0x00, 0x20, 0xaf, 0xd7, 0x97, 0x67 } };

// The Direct3D device (0x58b8f0).

// FUNCTION: LEGORACERS2 0x499920
cMovieRenderer::cMovieRenderer(LPUNKNOWN p_unknown, HRESULT* p_result)
	: CBaseVideoRenderer(g_clsidMovieRenderer, NULL, p_unknown, p_result), m_numTextures(0)
{
	for (int i = 0; i < 8; i++) {
		m_sysTextures[i] = NULL;
		m_textures[i] = NULL;
	}

	*p_result = 0;
}

// SYNTHETIC: LEGORACERS2 0x4999e0
// cMovieRenderer::`scalar deleting destructor'

// FUNCTION: LEGORACERS2 0x499a00
cMovieRenderer::~cMovieRenderer()
{
	for (int i = m_numTextures - 1; i >= 0; i--) {
		if (m_textures[i] != NULL) {
			m_textures[i]->Release();
		}

		if (m_sysTextures[i] != NULL) {
			m_sysTextures[i]->Release();
		}
	}
}

// CheckMediaType-like (0 = RGB24 video, 1 = refuse); `this` is unused.
// FUNCTION: LEGORACERS2 0x499a70
HRESULT cMovieRenderer::CheckMediaType(const CMediaType* p_type)
{
	HRESULT result = 1;

	if (p_type->formattype == FORMAT_VideoInfo) {
		if (p_type->majortype == MEDIATYPE_Video) {
			if (p_type->subtype == MEDIASUBTYPE_RGB24) {
				result = 0;
			}
		}
	}
	return result;
}

// Picks the texture format and builds the tile grid for the video's size.
// FUNCTION: LEGORACERS2 0x499ac0
HRESULT cMovieRenderer::SetMediaType(const CMediaType* p_type)
{
	VIDEOINFO* info = (VIDEOINFO*) p_type->pbFormat;
	IDirect3DDevice8* device = g_display.m_device;
	int i = 0;

	m_ready = 0;

	switch (info->bmiHeader.biBitCount) {
	case 0x18:
		m_bytesPerPixel = 3;
		break;
	case 0x20:
		m_bytesPerPixel = 4;
		break;
	default:
		return 0;
	}

	int formats[7];
	formats[0] = D3DFMT_X8R8G8B8;
	formats[1] = D3DFMT_A8R8G8B8;
	formats[2] = D3DFMT_R5G6B5;
	formats[3] = D3DFMT_X1R5G5B5;
	formats[4] = D3DFMT_A1R5G5B5;
	formats[5] = D3DFMT_A4R4G4B4;
	formats[6] = D3DFMT_X4R4G4B4;

	int* candidate = formats;
	for (; i < 7; i++, candidate++) {
		if (g_display.FUN_004dc210((D3DFORMAT) *candidate) == 1) {
			m_format = (D3DFORMAT) formats[i];
			break;
		}
	}

	if (i == 7) {
		return 0;
	}

	m_formatInfo.FUN_004ae660(m_format);
	m_width = info->bmiHeader.biWidth;
	m_height = abs(info->bmiHeader.biHeight);
	m_tileWidth = m_width;
	m_pitch = (m_bytesPerPixel * m_width + 3) & ~3;
	m_tileHeight = m_height;
	g_display.FUN_004d9ae0(&m_tileWidth, &m_tileHeight, 0);

	m_rows = 0;
	m_cols = 0;
	if (m_width > 0) {
		int x = 0;
		do {
			m_cols++;
			x += m_tileWidth;
		} while (x < m_width);
	}

	if (m_height > 0) {
		int y = 0;
		do {
			m_rows++;
			y += m_tileHeight;
		} while (y < m_height);
	}

	m_numTextures = m_rows * m_cols;

	for (int n = 0; n < m_numTextures; n++) {
		device->CreateTexture(m_tileWidth, m_tileHeight, 1, 0, m_format, D3DPOOL_SYSTEMMEM, &m_sysTextures[n]);
		device->CreateTexture(m_tileWidth, m_tileHeight, 1, 0, m_format, D3DPOOL_DEFAULT, &m_textures[n]);
	}

	IDirect3DSurface8* surface = NULL;
	device->GetBackBuffer(0, D3DBACKBUFFER_TYPE_MONO, &surface);
	surface->GetDesc(&m_desc);
	surface->Release();

	unsigned char specular[4];
	specular[0] = 0;
	specular[1] = 0;
	specular[2] = 0;
	specular[3] = 0;
	unsigned int specularColour = *(unsigned int*) specular;

	for (int v = 0; v < 4; v++) {
		m_vertices[v].m_z = 0.5f;
		m_vertices[v].m_rhw = 2.0f;
		m_vertices[v].m_diffuse = 0xffffffff;
		m_vertices[v].m_specular = specularColour;
	}

	m_ready = 1;
	return 0;
}

// A new frame: converts it into the system textures, draws the tiles and copies the system textures
// to the default-pool ones.
// FUNCTION: LEGORACERS2 0x499d30
HRESULT cMovieRenderer::DoRenderSample(IMediaSample* p_sample)
{
	IDirect3DTexture8** sysTextures = m_sysTextures;

	if (m_sysTextures[0] != NULL) {
		int bytesPerPixel = m_bytesPerPixel;
		cTextureEntrySub info = m_formatInfo;
		IDirect3DDevice8* device = g_display.m_device;
		unsigned char* source;
		D3DLOCKED_RECT locked;

		p_sample->GetPointer(&source);

		int index = 0;

		for (int row = 0; row < m_rows; row++) {
			for (int col = 0; col < m_cols; col++) {
				if (m_sysTextures[index]->LockRect(0, &locked, NULL, 0) != 0) {
					return E_FAIL;
				}

				unsigned char* src =
					source + (m_width * m_tileHeight * row + m_tileWidth * col) * m_bytesPerPixel;
				unsigned char* dst = (unsigned char*) locked.pBits;

				int width = m_width - m_tileWidth * col < m_tileWidth ? m_width - m_tileWidth * col : m_tileWidth;

				int height = m_height - m_tileHeight * row;
				if (!(height < m_tileHeight)) {
					height = m_tileHeight;
				}

				int srcPad = m_pitch - m_bytesPerPixel * width;
				int dstPad = locked.Pitch - info.m_bytes * width;

				// The two pixel loops are hand-written assembly in the original (it saves and
				// reloads `this` around them and keeps every operand in memory).
				if (m_bytesPerPixel >= 3) {
					if (info.m_bytes == 4) {
						width--;
						srcPad += m_bytesPerPixel;
						dstPad += info.m_bytes;

						// the last pixel of a row is read as 3 bytes so that nothing past the
						// end of the sample is touched
						__asm {
							mov esi, src
							mov edi, dst
							mov ebx, bytesPerPixel
							mov edx, height
							mov ecx, width
						copy32:
							mov eax, [esi]
							add esi, ebx
							mov [edi], eax
							add edi, 4
							dec ecx
							jnz copy32
							mov al, [esi + 2]
							mov ecx, width
							shl eax, 16
							mov ax, [esi]
							add esi, srcPad
							mov [edi], eax
							add edi, dstPad
							dec edx
							jnz copy32
						}
					}
					else if (info.m_bytes == 2) {
						__asm {
							mov esi, src
							mov edi, dst
							mov edx, width
						copy16:
							movzx ebx, byte ptr [esi]
							mov cl, info.m_bBits
							shr ebx, cl
							mov cl, info.m_bShift
							movzx eax, byte ptr [esi + 1]
							shl ebx, cl
							mov cl, info.m_gBits
							shr eax, cl
							mov cl, info.m_gShift
							shl eax, cl
							or ebx, eax
							movzx eax, byte ptr [esi + 2]
							mov cl, info.m_rBits
							add esi, bytesPerPixel
							shr eax, cl
							mov cl, info.m_rShift
							shl eax, cl
							or ebx, eax
							mov [edi], bx
							add edi, 2
							dec edx
							jnz copy16
							mov edx, width
							add esi, srcPad
							add edi, dstPad
							dec height
							jnz copy16
						}
					}
				}

				if (m_sysTextures[index]->UnlockRect(0) != 0) {
					return E_FAIL;
				}

				index++;
			}
		}

		if (device->BeginScene() == 0) {
			g_display.VTable0x098(0);
			g_display.VTable0x0c8(0);

			if (g_display.m_renderStates[D3DRS_ALPHATESTENABLE] != 0) {
				g_display.m_renderStates[D3DRS_ALPHATESTENABLE] = 0;
				device->SetRenderState(D3DRS_ALPHATESTENABLE, 0);
			}

			g_display.m_unk0xc761c = 0;
			if (g_display.m_unk0xc7620 != 0x1c4) {
				g_display.m_unk0xc7620 = 0x1c4;
				device->SetVertexShader(0x1c4);
			}

			float scaleX = (float) (int) m_desc.Width / (float) m_width;
			float scaleY = (float) (int) m_desc.Height / (float) m_height;
			float top = 0.0f;

			for (int tileRow = 0; tileRow < m_rows; tileRow++) {
				int tileHeight = m_tileHeight;
				int bottomRow = m_rows - tileRow - 1;
				int remainingHeight = m_height - bottomRow * tileHeight;
				float left = 0.0f;
				float vFraction;

				if (remainingHeight < tileHeight) {
					vFraction = (float) remainingHeight / (float) tileHeight;
				}
				else {
					vFraction = 1.0f;
				}

				float quadHeight = (float) tileHeight * vFraction * scaleY;
				float bottom = quadHeight + top;

				for (int tileCol = 0; tileCol < m_cols; tileCol++) {
					int tileWidth = m_tileWidth;
					int remainingWidth = m_width - tileWidth * tileCol;
					float uFraction;

					if (remainingWidth < tileWidth) {
						uFraction = (float) remainingWidth / (float) tileWidth;
					}
					else {
						uFraction = 1.0f;
					}

					float right = (float) tileWidth * uFraction * scaleX + left;

					m_vertices[2].m_x = left;
					m_vertices[0].m_x = left;
					m_vertices[1].m_y = top;
					m_vertices[3].m_y = bottom;
					m_vertices[0].m_y = top;
					m_vertices[2].m_y = bottom;
					m_vertices[0].m_tu = 0.0f;
					m_vertices[2].m_tu = 0.0f;
					m_vertices[2].m_tv = 0.0f;
					m_vertices[3].m_x = right;
					m_vertices[1].m_x = right;
					m_vertices[3].m_tv = 0.0f;
					m_vertices[0].m_tv = vFraction;
					m_vertices[1].m_tv = vFraction;
					m_vertices[3].m_tu = uFraction;
					m_vertices[1].m_tu = uFraction;

					device->SetTexture(0, m_textures[bottomRow * m_cols + tileCol]);
					device->DrawPrimitiveUP(D3DPT_TRIANGLESTRIP, 2, m_vertices, sizeof(sMovieVertex));

					left = right;
				}

				top = quadHeight + top;
			}

			device->SetTexture(0, NULL);
		}

		device->EndScene();
		g_renderer->VTable0x24();

		int n = 0;
		if (m_numTextures > 0) {
			do {
				device->UpdateTexture(sysTextures[0], sysTextures[8]);
				n++;
				sysTextures++;
			} while (n < m_numTextures);
		}
	}

	return 0;
}

// Polls the filter graph's event queue: true unless the event is EC_COMPLETE (the code is stored in
// the parameter's own slot, see idioms: spilled locals in parameter slots).
// FUNCTION: LEGORACERS2 0x49a1e0
int cMovieRenderer::FUN_0049a1e0(IMediaEvent* p_events)
{
	LONG_PTR param2;
	LONG_PTR param1;

	p_events->GetEvent((long*) &p_events, &param1, &param2, 0);
	long code = (long) p_events;
	return 1 != code;
}

// Hand-written fill (see display.cpp): the original has the sequence with the destination in a
// spilled local, which a macro reproduces.
#define ZERO_MEMORY(p_dst, p_size, p_label)                                                       \
	{                                                                                              \
		__asm mov edx, p_size __asm mov eax, 0 __asm mov ecx, edx __asm mov edi, p_dst             \
		__asm shr ecx, 2 __asm jecxz p_label##_bytes __asm rep stosd __asm p_label##_bytes:        \
		__asm mov ecx, edx __asm and ecx, 3 __asm je p_label##_done __asm rep stosb                \
		__asm p_label##_done:                                                                      \
	}

// Clears every video texture to black and uploads it.
// FUNCTION: LEGORACERS2 0x49a210
void cMovieRenderer::FUN_0049a210()
{
	IDirect3DTexture8** tex = m_sysTextures;
	int index;
	int rowBytes;
	int row;
	char* dst;
	D3DLOCKED_RECT locked;

	if (m_sysTextures[0] != 0) {
		index = 0;
		rowBytes = m_formatInfo.m_bytes * m_tileWidth;
		for (; index < m_numTextures; index++, tex++) {
			if ((*tex)->LockRect(0, &locked, 0, 0) != 0) {
				return;
			}
			dst = (char*) locked.pBits;
			for (row = 0; row < m_tileHeight; row++) {
				ZERO_MEMORY(dst, rowBytes, row_clear);
				dst += locked.Pitch;
			}
			if ((*tex)->UnlockRect(0) != 0) {
				return;
			}
			g_display.m_device->UpdateTexture(*tex, tex[8]);
		}
	}
}

// Plays the movie file p_file in a filter graph of its own (MPEG splitter -> the game's audio and
// video renderers) and returns when it ends; with p_skippable (or the cheat command-line switch)
// Escape ends it early.
// FUNCTION: LEGORACERS2 0x499500
int FUN_00499500(const char* p_file, int p_skippable)
{
	// NULL-initialised in the original's store order; pin has no initialiser (only Next() writes it)
	IPin* splitterIn = NULL;
	IPin* rendererIn = NULL;
	IPin* audioIn = NULL;
	IPin* sourceOut = NULL;
	IPin* splitterAudio = NULL;
	IPin* splitterVideo = NULL;
	IBaseFilter* audioRenderer = NULL;
	IBaseFilter* splitter = NULL;
	IGraphBuilder* graph = NULL;
	IMediaControl* control = NULL;
	IMediaEvent* events = NULL;
	IBaseFilter* source;
	IEnumPins* enumPins;
	IPin* pin;
	PIN_INFO pinInfo;
	HRESULT hr;
	WCHAR wideName[0x104];

	MultiByteToWideChar(0, 0, p_file, -1, wideName, 0x104);

	if (FUN_004b4a60(g_cheatSwitch)) {
		p_skippable = 1;
	}

	if (CoCreateInstance(CLSID_FilterGraph, NULL, CLSCTX_INPROC_SERVER, IID_IGraphBuilder, (void**) &graph) == 0) {
		if (CoCreateInstance(CLSID_MPEG1Splitter, NULL, CLSCTX_INPROC_SERVER, IID_IBaseFilter, (void**) &splitter) == 0) {
			if (CoCreateInstance(CLSID_DSoundRender, NULL, CLSCTX_INPROC_SERVER, IID_IBaseFilter, (void**) &audioRenderer) == 0) {
				if (graph->AddFilter(splitter, L"MPEGSPLITTER") == 0) {
					// STRING: LEGORACERS2 0x54972c
					if (graph->AddFilter(audioRenderer, L"ATDAUDIORENDERER") == 0) {
						cMovieRenderer* renderer = new cMovieRenderer(NULL, &hr);
						IBaseFilter* rendererFilter = renderer;

						// STRING: LEGORACERS2 0x549704
						if (graph->AddFilter(rendererFilter, L"ATDTEXTURERENDERER") == 0) {
							if (graph->AddSourceFilter(wideName, L"SOURCE", &source) == 0) {
								// the audio renderer's input pin, found by its name
								audioRenderer->EnumPins(&enumPins);
								while (enumPins->Next(1, &pin, NULL) == 0) {
									pin->QueryPinInfo(&pinInfo);
									pin->Release();
									if (pinInfo.dir == PINDIR_INPUT) {
										break;
									}
								}
								enumPins->Release();

								hr = splitter->FindPin(L"Input", &splitterIn);
								hr = rendererFilter->FindPin(L"In", &rendererIn);
								hr = audioRenderer->FindPin(pinInfo.achName, &audioIn);
								hr = source->FindPin(L"Output", &sourceOut);
								hr = graph->Connect(sourceOut, splitterIn);
								// STRING: LEGORACERS2 0x5496c4
								hr = splitter->FindPin(L"Audio", &splitterAudio);
								hr = splitter->FindPin(L"Video", &splitterVideo);
								hr = graph->Connect(splitterAudio, audioIn);
								hr = graph->Connect(splitterVideo, rendererIn);

								if (graph->QueryInterface(g_iidMediaControl, (void**) &control) == 0) {
									if (graph->QueryInterface(g_iidMediaEvent, (void**) &events) == 0) {
										renderer->FUN_0049a210();
										control->Run();
										GetAsyncKeyState(VK_ESCAPE);

										if (renderer->FUN_0049a1e0(events) == 1) {
											do {
												Sleep(100);
												if (p_skippable == 1 && (GetAsyncKeyState(VK_ESCAPE) & 1)) {
													break;
												}
											} while (renderer->FUN_0049a1e0(events) == 1);
										}

										control->Stop();
										events->Release();
									}

									control->Release();
								}

								if (sourceOut != NULL) {
									sourceOut->Release();
								}

								if (rendererIn != NULL) {
									rendererIn->Release();
								}

								if (audioIn != NULL) {
									audioIn->Release();
								}

								if (splitterVideo != NULL) {
									splitterVideo->Release();
								}

								if (splitterAudio != NULL) {
									splitterAudio->Release();
								}

								if (splitterIn != NULL) {
									splitterIn->Release();
								}

								graph->RemoveFilter(source);
								source->Release();
							}

							graph->RemoveFilter(rendererFilter);
						}

						graph->RemoveFilter(audioRenderer);
					}

					graph->RemoveFilter(splitter);
				}

				audioRenderer->Release();
			}

			splitter->Release();
		}

		graph->Release();
	}

	return 1;
}
