#ifndef OVERLAYPROPS_H
#define OVERLAYPROPS_H

#include "renderer.h" // eTransparencyType
#include <string.h>

#include "vec2.h" // sPoint
#include "textureuv.h" // cTextureUV (Coords)
#include "bgra.h" // cBGRA (sOverlayProps Colour)

// A texture page and the two corners of the area used (PS2 cTextureRect, size 0x14; Coords is cTextureUV[2]).
// The constructor is inline; where the inliner declines it, callers call its COMDAT copy 0x40b840
// (PS2 sOverlayProps::sOverlayProps runs it for Texture after Colour's). One type for every texture handle +
// rectangle record: the HUD sprite table (PS2 cOverlayTextureManager::TextureInfo), particle nodes, geysers, fireworks.
// SIZE 0x14
struct cTextureRect {
	// FUNCTION: LEGORACERS2 0x40b840
	cTextureRect() : m_page(0) {}
	cTextureRect(int p_page, const cTextureUV& p_uv0, const cTextureUV& p_uv1) : m_page(p_page)
	{
		m_uv[0] = p_uv0;
		m_uv[1] = p_uv1;
	}

	void SetWholeTexture(); // uv (0, 1) - (1, 0). UNSURE-NAME

	int m_page;     // 0x00 PS2 Index
	cTextureUV m_uv[2]; // 0x04 PS2 Coords
};

// PS2 eOverlayCamera (sOverlayProps / sTextStringProps::OverlayCamera).
enum eOverlayCamera {
	tOverlayCameraFull = 0,
	tOverlayCameraSplitscreen1 = 1,
	tOverlayCameraSplitscreen2 = 2,
	tOverlayCameraWorldView = 3
};

// sOverlayProps::m_mode values (PS2 OverlayFlags, an int: no PS2 enum). Behaviour names, UNSURE-NAME (op140):
// Centred = the position is the centre of the rectangle (cOverlay::SetPosition / SetSize), Tiled = the overlay
// manager draws the rectangle as tiles of m_tile (compared as the whole value). 0 = neither.
enum eOverlayFlags {
	tOverlayFlagCentred = 1,
	tOverlayFlagTiled = 2
};

// Description of a sprite; also the quad passed to the renderer (PS2 sOverlayProps, size 0x54). PS2 has the
// constructor out of line in Overlay.cpp (192 bytes): member constructors (Positions / ClipWindow sPoint loops,
// Colour white, Texture), then Angle .. Layer zeroed, Positions[0] = Positions[1] = (0, 0), ClipWindow (0, 0) -
// (1, 1). On PC it is inline.
// SIZE 0x54
struct sOverlayProps {
	sOverlayProps() : m_color(0xffffffffu)
	{
		m_angle = 0;
		m_transparency = tNotTransparent;
		m_mode = 0;
		m_viewport = tOverlayCameraFull;
		m_layer = 0;
		m_rect[0] = m_rect[1] = sPoint(0.0f, 0.0f);
		m_clip[0] = sPoint(0.0f, 0.0f);
		m_clip[1] = sPoint(1.0f, 1.0f);
	}

	// PS2 has a sOverlayProps::operator= (Overlay.cpp, 200 bytes, out of line). On PC it is an inline site: the
	// renderer's clip copy (0x4df260) needs it for its cTextureRect ctor cut; the copy is the original's one
	// rep movsd of 0x15 dwords (shp8; body form memcpy = hypothesis, memberwise would not give rep movsd).
	sOverlayProps& operator=(const sOverlayProps& p_o)
	{
		memcpy(this, &p_o, sizeof(sOverlayProps));
		return *this;
	}

	// Not fully inside the clip window: the renderer clips a copy first.
	int IsClipped() const
	{
		return m_rect[0].m_x < m_clip[0].m_x || m_rect[0].m_y < m_clip[0].m_y || m_rect[1].m_x > m_clip[1].m_x
			|| m_rect[1].m_y > m_clip[1].m_y;
	}

	// Overlaps the clip window at all (otherwise nothing is drawn): the overlay manager and the text
	// string both test this before handing the quad to the renderer.
	int IsInClipWindow() const
	{
		return m_rect[1].m_x >= m_clip[0].m_x && m_rect[1].m_y >= m_clip[0].m_y && m_rect[0].m_x <= m_clip[1].m_x
			&& m_rect[0].m_y <= m_clip[1].m_y;
	}

	sPoint m_rect[2];        // 0x00 PS2 Positions: top left, bottom right (screen fractions)
	sPoint m_clip[2];        // 0x10 PS2 ClipWindow: drawn only when m_rect overlaps this
	sPoint m_tile;           // 0x20 PS2 TileSize: tile size for m_mode 2
	cBGRA m_color;          // 0x28 PS2 Colour: white from the packed word (PS2 ctor: one store of -1)
	cTextureRect m_texture; // 0x2c PS2 Texture
	float m_angle;          // 0x40 PS2 Angle
	eTransparencyType m_transparency; // 0x44 PS2 Transparency
	int m_mode;             // 0x48 PS2 OverlayFlags: bit 0 position is the centre; 2: tiled
	eOverlayCamera m_viewport; // 0x4c PS2 OverlayCamera: 3 = all viewports
	int m_layer;            // 0x50 PS2 Layer: 0 - 15
};

#endif // OVERLAYPROPS_H
