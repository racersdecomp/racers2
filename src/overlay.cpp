#include "speedconv.h"
#include "overlay.h"
#include "model.h" // cRenderer (gpRenderer)
#include "localisation.h"
#include "profile.h"
#include "specialglyphs.h"
#include "camera.h"

#include <math.h>


// 0x4b2d10 (jmp thunk) / 0x4b2d20: compiler-generated dynamic initialiser of this unit's copy of
// DOUBLE_PI (0x655220), from maths.h. Not annotated.

// 0x4b2d30 - 0x4b2db0: compiler-generated dynamic initialiser of g_overlayManager (0x4b2d30
// calls 0x4b2d40, which builds the description and calls the constructor, and 0x4b2da0, which
// registers the destructor thunk 0x4b2db0 with atexit). Not annotated.


// (A macro only so that reccmp's GLOBAL parser sees the variable name last on the line.)
#define OVERLAY_MANAGER_DESC &sInitCObject(cObjectControl(1, 1, 0, 1, 0, 0, 0, 0, 0, 0), &String24("Global Overlay Manager"), &String24(g_emptyName))

// GLOBAL: LEGORACERS2 0x655228
cOverlayManager g_overlayManager(OVERLAY_MANAGER_DESC);

// Conversion buffers for the char* variants.
// GLOBAL: LEGORACERS2 0x654c20
wchar_t CopiedCatText[0x100];

// GLOBAL: LEGORACERS2 0x654e20
wchar_t CopiedText[0x100];

// Text rebuilt by cTextString::CatText.
// GLOBAL: LEGORACERS2 0x655020
wchar_t OverlayTextBuffer[0x100];

// FUNCTION: LEGORACERS2 0x4b2de0
void cOverlay::ReInitialise(const sOverlayProps* p_desc)
{
	m_desc = *p_desc;
	m_flags = 3;
}

// FUNCTION: LEGORACERS2 0x4b2e00
void cOverlay::Free()
{
	m_flags = 0;
	g_overlayManager.UpdateOverlayLists(this, m_desc.m_layer, -1);
}

// FUNCTION: LEGORACERS2 0x4b2e20
void cOverlay::SetVisibility(int p_visible)
{
	if (p_visible == 1) {
		m_flags |= 2;
	}
	else {
		m_flags &= ~2;
	}
}

// FUNCTION: LEGORACERS2 0x4b2e40
void cOverlay::SetPosition(const sPoint& p_pos)
{
	sPoint size = m_desc.m_rect[1];
	size -= m_desc.m_rect[0];
	m_desc.m_rect[0] = p_pos;
	m_desc.m_rect[1] = p_pos;

	if (m_desc.m_mode & tOverlayFlagCentred) {
		sPoint half = size;
		half *= 0.5f;
		m_desc.m_rect[0] -= half;
		m_desc.m_rect[1] += half;
	}
	else {
		m_desc.m_rect[1] += size;
	}
}

// FUNCTION: LEGORACERS2 0x4b2f00
void cOverlay::MovePosition(const sPoint& p_delta)
{
	m_desc.m_rect[0] += p_delta;
	m_desc.m_rect[1] += p_delta;
}

// FUNCTION: LEGORACERS2 0x4b2f30
void cOverlay::SetSize(const sPoint& p_size)
{
	if (p_size.m_x >= 0.0f) {
		if (m_desc.m_mode & tOverlayFlagCentred) {
			float half = (p_size.m_x - (m_desc.m_rect[1].m_x - m_desc.m_rect[0].m_x)) * 0.5f;
			m_desc.m_rect[0].m_x -= half;
			m_desc.m_rect[1].m_x += half;
		}
		else {
			m_desc.m_rect[1].m_x = m_desc.m_rect[0].m_x + p_size.m_x;
		}
	}

	if (p_size.m_y >= 0.0f) {
		if (m_desc.m_mode & tOverlayFlagCentred) {
			float half = (p_size.m_y - (m_desc.m_rect[1].m_y - m_desc.m_rect[0].m_y)) * 0.5f;
			m_desc.m_rect[0].m_y -= half;
			m_desc.m_rect[1].m_y += half;
		}
		else {
			m_desc.m_rect[1].m_y = m_desc.m_rect[0].m_y + p_size.m_y;
		}
	}
}

// FUNCTION: LEGORACERS2 0x4b2fb0
void cOverlay::GetSize(sPoint& p_size)
{
	p_size.m_x = m_desc.m_rect[1].m_x - m_desc.m_rect[0].m_x;
	p_size.m_y = m_desc.m_rect[1].m_y - m_desc.m_rect[0].m_y;
}

// FUNCTION: LEGORACERS2 0x4b2fd0
void cOverlay::GetOverlayBounds(sPoint& p_min, sPoint& p_max) const
{
	p_min = m_desc.m_rect[0];
	p_max = m_desc.m_rect[1];
}

// FUNCTION: LEGORACERS2 0x4b3000
void cOverlay::SetTexture(const cTextureUV& p_uv0, const cTextureUV& p_uv1, int p_texture)
{
	if (p_texture != -1) {
		m_desc.m_texture.m_page = p_texture;
	}

	m_desc.m_texture.m_uv[0] = p_uv0;
	m_desc.m_texture.m_uv[1] = p_uv1;
}

// FUNCTION: LEGORACERS2 0x4b3030
void cOverlay::SetTexturePage(int p_texture)
{
	m_desc.m_texture.m_page = p_texture;
}

// FUNCTION: LEGORACERS2 0x4b3040
void cOverlay::SetColour(const cBGRA& p_color)
{
	m_desc.m_color = p_color;
}

// FUNCTION: LEGORACERS2 0x4b3050
void cOverlay::SetAlpha(unsigned char p_alpha)
{
	m_desc.m_color.m_alpha = p_alpha;
}

// FUNCTION: LEGORACERS2 0x4b3060
void cOverlay::SetAngle(float p_unk)
{
	m_desc.m_angle = p_unk;
}

// FUNCTION: LEGORACERS2 0x4b3070
void cOverlay::SetLayer(int p_layer)
{
	g_overlayManager.UpdateOverlayLists(this, m_desc.m_layer, p_layer);
	m_desc.m_layer = p_layer;
}

// FUNCTION: LEGORACERS2 0x4b3090
void cOverlay::SetClipWindow(const sPoint& p_min, const sPoint& p_max)
{
	m_desc.m_clip[0] = p_min;
	m_desc.m_clip[1] = p_max;
}

// FUNCTION: LEGORACERS2 0x4b30c0
cOverlayManager::cOverlayManager(sInitCObject* p_desc)
	: cObject(tGeneral, p_desc, 0), m_numFrontLayers(0), m_bSplitScreenHorizontal(1), m_pLocalisationManager(0), m_pSpecialCharManager(0)
{
	int i;

	sOverlaySpriteNode* spriteNode = m_spriteNodes;
	for (i = 0; i < 300; i++) {
		spriteNode->m_item = &m_sprites[i];
		spriteNode->m_next = spriteNode + 1;
		spriteNode = spriteNode->m_next;
	}
	m_spriteNodes[299].m_next = 0;
	m_spriteFree = m_spriteNodes;
	for (i = 0; i < 16; i++) {
		m_spriteLayers[i] = 0;
	}

	sOverlayTextNode* textNode = m_textNodes;
	for (i = 0; i < 200; i++) {
		textNode->m_item = &m_texts[i];
		textNode->m_next = textNode + 1;
		textNode = textNode->m_next;
	}
	m_textNodes[199].m_next = 0;
	m_textFree = m_textNodes;
	for (i = 0; i < 16; i++) {
		m_textLayers[i] = 0;
	}
}

// SYNTHETIC: LEGORACERS2 0x4b3330
// cOverlayManager::`scalar deleting destructor'

// FUNCTION: LEGORACERS2 0x4b3370
int cOverlayManager::UpdateObject(float p_time)
{
	cTextString* text = m_texts;
	for (int i = 0; i < 200; i++, text++) {
		if (text->m_flags & 1) {
			text->Update(p_time);
		}
	}

	return 0;
}

// FUNCTION: LEGORACERS2 0x4b33b0
cOverlay* cOverlayManager::GetOverlay(const sOverlayProps& p_desc)
{
	sOverlaySpriteNode* node = m_spriteFree;
	if (!node) {
		return 0;
	}

	UpdateOverlayLists(node->m_item, -1, p_desc.m_layer);
	cOverlay* item = node->m_item;
	item->ReInitialise(&p_desc);
	return item;
}

// FUNCTION: LEGORACERS2 0x4b33f0
void cOverlayManager::UpdateOverlayLists(const cOverlay* p_item, int p_from, int p_to)
{
	sOverlaySpriteNode** head = p_from == -1 ? &m_spriteFree : &m_spriteLayers[p_from];

	sOverlaySpriteNode* node = *head;
	sOverlaySpriteNode* prev = 0;
	for (int i = 0; i < 300; i++) {
		if (!node || node->m_item == p_item) {
			break;
		}

		prev = node;
		node = node->m_next;
	}

	if (node) {
		if (prev) {
			prev->m_next = node->m_next;
		}
		else {
			*head = node->m_next;
		}

		sOverlaySpriteNode** dst = p_to == -1 ? &m_spriteFree : &m_spriteLayers[p_to];
		node->m_next = *dst;
		*dst = node;
	}
}

// FUNCTION: LEGORACERS2 0x4b3470
cTextString* cOverlayManager::GetTextString(const sTextStringProps& p_desc, int p_id)
{
	sOverlayTextNode* node = m_textFree;
	if (!node) {
		return 0;
	}

	UpdateTextStringLists(node->m_item, -1, p_desc.m_layer);
	cTextString* item = node->m_item;
	item->ReInitialise(p_id, p_desc);
	return item;
}

// FUNCTION: LEGORACERS2 0x4b34b0
void cOverlayManager::UpdateTextStringLists(const cTextString* p_item, int p_from, int p_to)
{
	sOverlayTextNode** head = p_from == -1 ? &m_textFree : &m_textLayers[p_from];

	sOverlayTextNode* node = *head;
	sOverlayTextNode* prev = 0;
	for (int i = 0; i < 200; i++) {
		if (!node || node->m_item == p_item) {
			break;
		}

		prev = node;
		node = node->m_next;
	}

	if (node) {
		if (prev) {
			prev->m_next = node->m_next;
		}
		else {
			*head = node->m_next;
		}

		sOverlayTextNode** dst = p_to == -1 ? &m_textFree : &m_textLayers[p_to];
		node->m_next = *dst;
		*dst = node;
	}
}

// FUNCTION: LEGORACERS2 0x4b3530
void cOverlayManager::SetNumLayersOnTop(int p_count)
{
	m_numFrontLayers = p_count;
}

// FUNCTION: LEGORACERS2 0x4b3540
void cOverlayManager::RenderOverlay(int p_front)
{
	int first = 0;
	int last = 15 - m_numFrontLayers;
	if (p_front) {
		if (!m_numFrontLayers) {
			return;
		}

		first = 16 - m_numFrontLayers;
		last = 15;
	}

	int viewport = gpCurrentCamera->m_viewOverlaysType;
	if (viewport == -1) {
		return;
	}

	cTextureBlends state;
	state.m_numCoords = 1;
	state.m_numEffects = 1;
	state.m_blends[0].m_effect = 0;
	state.m_blends[0].m_textureIndex = 0;
	state.m_blends[0].m_coordIndex = 0;
	state.m_blends[0].m_tilingInfo = 0;
	state.m_effects = 1;

	cRenderer::Instance()->SetRenderPipeline(tOverlayRendering);
	cRenderer::Instance()->SetZBuffer(0);

	for (int layer = first; layer <= last; layer++) {
		sOverlaySpriteNode* spriteNode = m_spriteLayers[layer];
		for (int i = 0; i < 300 && spriteNode; i++, spriteNode = spriteNode->m_next) {
			cOverlay* sprite = spriteNode->m_item;

			// viewport 3 = every viewport, when the camera enables it; the original branches here, no 0/1 value
			if (sprite->m_desc.m_viewport == tOverlayCameraWorldView) {
				if (!gpCurrentCamera->m_bViewObjects) {
					continue;
				}
			}
			else if (sprite->m_desc.m_viewport != viewport) {
				continue;
			}

			if ((sprite->m_flags & 2) == 0) {
				continue;
			}

			// written out: through sOverlayProps::IsInClipWindow the inlined `this` (&m_desc) gets its own
			// register (lea edx,[ebp+4]); the original addresses the sprite directly (91.07 vs 99.11)
			if (sprite->m_desc.m_rect[1].m_x < sprite->m_desc.m_clip[0].m_x ||
				sprite->m_desc.m_rect[1].m_y < sprite->m_desc.m_clip[0].m_y ||
				!(sprite->m_desc.m_rect[0].m_x <= sprite->m_desc.m_clip[1].m_x) ||
				!(sprite->m_desc.m_rect[0].m_y <= sprite->m_desc.m_clip[1].m_y)) {
				continue;
			}

			state.m_blends[0].m_textureIndex = sprite->m_desc.m_texture.m_page;

			if (sprite->m_desc.m_mode != tOverlayFlagTiled) {
				cRenderer::Instance()->RenderOverlay(&sprite->m_desc, state);
				continue;
			}

			sOverlayProps quad = sprite->m_desc;
			float halfX = quad.m_tile.m_x * 0.5f;
			float halfY = quad.m_tile.m_y * 0.5f;
			float endX = quad.m_rect[1].m_x - halfX;
			float endY = quad.m_rect[1].m_y - halfY;

			sPoint pos;
			for (pos.m_x = sprite->m_desc.m_rect[0].m_x; pos.m_x < endX; pos.m_x += quad.m_tile.m_x) {
				for (pos.m_y = sprite->m_desc.m_rect[0].m_y; pos.m_y < endY; pos.m_y += quad.m_tile.m_y) {
					quad.m_rect[0] = pos;
					quad.m_rect[1] = sPoint(pos.m_x + quad.m_tile.m_x, pos.m_y + quad.m_tile.m_y);
					cRenderer::Instance()->RenderOverlay(&quad, state);
				}
			}
		}

		sOverlayTextNode* textNode = m_textLayers[layer];
		for (int j = 0; j < 200 && textNode; j++, textNode = textNode->m_next) {
			cTextString* text = textNode->m_item;

			if (text->m_desc.m_viewport == tOverlayCameraWorldView) {
				if (!gpCurrentCamera->m_bViewObjects) {
					continue;
				}
			}
			else if (text->m_desc.m_viewport != viewport) {
				continue;
			}

			if ((text->m_flags & 2) && text->m_text[0]) {
				text->Render(state);
			}
		}
	}

	cRenderer::Instance()->SetRenderPipeline(tUndoOverlayRendering);
	cRenderer::Instance()->SetZBuffer(1);
}

// FUNCTION: LEGORACERS2 0x4b3880
void cOverlayManager::RegisterLocalisationManager(cLocalisationStringsManager* p_unk)
{
	m_pLocalisationManager = p_unk;
}

// FUNCTION: LEGORACERS2 0x4b3890
void cOverlayManager::UnregisterLocalisationManager(cLocalisationStringsManager* p_unk)
{
	if (m_pLocalisationManager == p_unk) {
		m_pLocalisationManager = 0;
	}
}

// FUNCTION: LEGORACERS2 0x4b38b0
void cOverlayManager::RegisterSpecialCharManager(cSpecialCharManager* p_unk)
{
	m_pSpecialCharManager = p_unk;
}

// FUNCTION: LEGORACERS2 0x4b38c0
void cTextString::ReInitialise(int p_id, const sTextStringProps& p_desc)
{
	m_desc = p_desc;
	m_flags = 3;
	SetText(p_id, m_desc.m_flags, m_desc.m_speed);
	SetPosition(m_desc.m_pos, m_desc.m_flags);
}

// FUNCTION: LEGORACERS2 0x4b3920
void cTextString::Free()
{
	m_flags = 0;
	m_text[0] = 0;
	g_overlayManager.UpdateTextStringLists(this, m_desc.m_layer, -1);
}

// FUNCTION: LEGORACERS2 0x4b3950
void cTextString::SetVisibility(int p_visible)
{
	if (p_visible == 1) {
		m_flags |= 2;
	}
	else {
		m_flags &= ~2;
	}
}

// FUNCTION: LEGORACERS2 0x4b3980
void cTextString::SetText(wchar_t* p_text, int p_flags, float p_speed)
{
	wchar_t* src = p_text;
	int done = 0;
	unsigned int oldFlags = m_desc.m_flags;
	wchar_t* dst = m_text;
	m_desc.m_speed = p_speed;
	m_desc.m_flags = p_flags;
	m_time = 0;
	Counter = 0;
	m_numMarkers = 0;
	m_flags |= 2;

	if (p_flags & 0x10) {
		*dst = 0;
		dst++;
	}

	if ((m_desc.m_flags & 0x20) && p_speed != 0.0f) {
		m_desc.m_speed = g_pi * 2.0f / p_speed;
	}

	cSpecialCharManager* glyphs = g_overlayManager.m_pSpecialCharManager;
	do {
		int length = 1;

		if (glyphs) {
			if (glyphs->IsCharASpecialCharString(src, length, dst)) {
				goto next;
			}

			int glyph = glyphs->GetSpecialCharIconIndex(src, length);
			if (glyph > -1) {
				m_markers[m_numMarkers] = dst - m_text;
				m_numMarkers++;
				*dst = glyph + 0xd903;
				dst++;
				goto next;
			}
		}

		if (*src != '\n') {
			*dst = *src;
			dst++;
		}

	next:
		if (!*src) {
			done = 1;
		}

		src += length;
	} while (!done);

	sPoint pos = m_desc.m_pos; // copied as two dwords
	if (oldFlags & 1) {
		pos.m_x += StringWidth * 0.5f;
	}
	else if (oldFlags & 2) {
		pos.m_x += StringWidth;
	}

	SetPosition(pos, p_flags);
}

// FUNCTION: LEGORACERS2 0x4b3b10
void cTextString::SetText(int p_id, int p_flags, float p_speed)
{
	// The parameter's stack slot doubles as the empty string and as the string pointer.
	if (p_id == -1) {
		p_id = 0;
		SetText((wchar_t*) &p_id, p_flags, p_speed);
		return;
	}

	cLocalisationStringsManager* localisation = g_overlayManager.m_pLocalisationManager;
	if (localisation->GetString(p_id, *((wchar_t**) &p_id))) {
		SetText((wchar_t*) p_id, p_flags, p_speed);
	}
}

// FUNCTION: LEGORACERS2 0x4b3b70
void cTextString::SetText(unsigned char* p_text, int p_flags, float p_speed)
{
	wchar_t* dst = CopiedText;
	do {
		*dst = (unsigned char) *p_text;
		dst++;
	} while (*p_text++);

	SetText(CopiedText, p_flags, p_speed);
}

// FUNCTION: LEGORACERS2 0x4b3bb0
void cTextString::CatText(wchar_t* p_text, int p_space)
{
	wchar_t* src = m_text;
	wchar_t* dst = OverlayTextBuffer;
	const wchar_t* suffix = p_text;
	int marker = 0;
	int next = -1;
	int i = 0;

	if (m_numMarkers) {
		next = m_markers[0];
	}

	cSpecialCharManager* glyphs = g_overlayManager.m_pSpecialCharManager;
	while (*src) {
		if (i == next) {
			marker++;
			next = marker < m_numMarkers ? m_markers[marker] : -1;

			const wchar_t* name = glyphs->GetSpecialCharIconCode(*src - 0xd903)->m_code;
			while (*name) {
				*dst = *name;
				name++;
				dst++;
			}
		}
		else {
			*dst = *src;
			dst++;
		}

		src++;
		i++;
	}

	if (p_space) {
		*dst = ' ';
		dst++;
	}

	do {
		*dst = *suffix;
		dst++;
	} while (*suffix++);

	SetText(OverlayTextBuffer, m_desc.m_flags, m_desc.m_speed);
}

// FUNCTION: LEGORACERS2 0x4b3cc0
void cTextString::CatText(const int p_id, int p_space)
{
	cLocalisationStringsManager* localisation;
	wchar_t* string;
	if (p_id != -1 && (localisation = g_overlayManager.m_pLocalisationManager)->GetString(p_id, string)) {
		CatText(string, p_space);
	}
}

// FUNCTION: LEGORACERS2 0x4b3d00
void cTextString::CatText(unsigned char* p_text, int p_space)
{
	wchar_t* dst = CopiedCatText;
	do {
		*dst = (unsigned char) *p_text;
		dst++;
	} while (*p_text++);

	CatText(CopiedCatText, p_space);
}

// FUNCTION: LEGORACERS2 0x4b3d40
void cTextString::SetPosition(const sPoint& p_pos, int p_align)
{
	m_desc.m_pos.m_x = p_pos.m_x;
	m_desc.m_pos.m_y = p_pos.m_y;

	if (p_align != -1) {
		m_desc.m_flags = (m_desc.m_flags & ~3) | p_align;
	}

	float width = CalcStringWidth();
	StringWidth = width;
	if (m_desc.m_flags & 1) {
		m_desc.m_pos.m_x -= width * 0.5f;
	}
	else if (m_desc.m_flags & 2) {
		m_desc.m_pos.m_x -= width;
	}
}

// FUNCTION: LEGORACERS2 0x4b3dc0
void cTextString::MovePosition(const sPoint& p_delta)
{
	// match-only: the position is one sPoint in the original (operator+=); here it is two floats
	sPoint* pos = &m_desc.m_pos;
	*pos += p_delta;
}

// FUNCTION: LEGORACERS2 0x4b3df0
void cTextString::SetColour(const cBGRA& p_color)
{
	m_desc.m_color = p_color;
}

// FUNCTION: LEGORACERS2 0x4b3e00
void cTextString::SetAlpha(unsigned char p_alpha)
{
	m_desc.m_color.m_alpha = p_alpha;
}

// FUNCTION: LEGORACERS2 0x4b3e10
void cTextString::SetLayer(int p_layer)
{
	g_overlayManager.UpdateTextStringLists(this, m_desc.m_layer, p_layer);
	m_desc.m_layer = p_layer;
}

// FUNCTION: LEGORACERS2 0x4b3e40
void cTextString::SetFont(cFont& p_font)
{
	m_desc.m_font = &p_font;
}

// FUNCTION: LEGORACERS2 0x4b3e50
void cTextString::SetScale(float p_scale)
{
	m_desc.m_scale = p_scale;
	if (fabs(1.0f - p_scale) < 0.01f) {
		m_desc.m_flags &= ~8;
	}
	else {
		m_desc.m_flags |= 8;
	}

	StringWidth = CalcStringWidth();
}

// FUNCTION: LEGORACERS2 0x4b3ea0
float cTextString::GetScale() const
{
	if (m_desc.m_flags & 8) {
		return m_desc.m_scale;
	}

	return 1.0f;
}

// FUNCTION: LEGORACERS2 0x4b3ec0
float cTextString::GetStringHeight() const
{
	cFont* font = m_desc.m_font;
	return GetScale() * (font->m_maxHeight * font->m_yScale); // plain product (orig keeps the grouping after the call; the accessor would flatten it)
}

// FUNCTION: LEGORACERS2 0x4b3ee0
void cTextString::SetClipWindow(const sPoint& p_min, const sPoint& p_max)
{
	m_desc.m_clip[0] = p_min;
	m_desc.m_clip[1] = p_max;
}

// FUNCTION: LEGORACERS2 0x4b3f10
int cTextString::GetNumChars() const
{
	int i;
	for (i = 0; i < 0x100; i++) {
		if (!m_text[i]) {
			break;
		}
	}

	return i;
}

// FUNCTION: LEGORACERS2 0x4b3f30
void cTextString::GetStringBounds(sPoint& p_min, sPoint& p_max) const
{
	if (!m_text[0]) {
		p_min = sPoint(1.0f, 1.0f);
		p_max = sPoint(0.0f, 0.0f);
		return;
	}

	p_min.m_x = m_desc.m_pos.m_x;
	p_min.m_y = m_desc.m_pos.m_y;
	p_max.m_x = m_desc.m_pos.m_x;
	p_max.m_y = m_desc.m_pos.m_y;
	p_max.m_x = StringWidth + p_max.m_x;
	p_max.m_y += GetStringHeight();
}

// Draws the text glyph by glyph from the pen position (m_desc.m_x, m_desc.m_y): '\n' moves the pen
// down a line, '\r' back to the left edge, ' ' right by the space width; special glyphs (marker
// positions) come from g_overlayManager.m_pSpecialCharManager. Scaling, the wave (0x20) and pulse (0x40) effects and the
// fixed digit width (4) follow m_desc.m_flags.
// match-only INLINE-PAD: stands in for a missing real inline (op140; see the call site in Render).
static inline void FUN_inline_PadSites() {}

// FUNCTION: LEGORACERS2 0x4b3fd0
void cTextString::Render(cTextureBlends& p_blends)
{
	sOverlayProps quad;
	cFont* font = m_desc.m_font;
	float lineHeight = font->GetHeight();
	float spaceWidth = font->GetSpaceWidth();
	float digitWidth = font->GetNumberWidth();
	int next = -1;
	sPoint pen = m_desc.m_pos;
	wchar_t* text = m_text;
	int index = 0;
	int marker = 0;
	float xScale = 1.0f;
	float yScale = 1.0f;
	cBGRA color = m_desc.m_color;
	cSpecialCharManager* glyphs = g_overlayManager.m_pSpecialCharManager;
	float width;

	int scaled = (m_desc.m_flags >> 3) & 1;
	if (scaled) {
		xScale = yScale = m_desc.m_scale;
	}

	if (m_desc.m_viewport != tOverlayCameraFull) {
		if (g_overlayManager.m_bSplitScreenHorizontal != 0) {
			yScale = yScale + yScale;
			scaled = 1;
		}
		else {
			xScale = xScale + xScale;
			scaled = 1;
		}
	}

	if (scaled) {
		lineHeight = yScale * lineHeight;
		spaceWidth = xScale * spaceWidth;
		digitWidth = xScale * digitWidth;
	}

	if (m_numMarkers) {
		next = m_markers[0];
	}

	quad.m_clip[0] = m_desc.m_clip[0];
	quad.m_clip[1] = m_desc.m_clip[1];
	if (m_desc.m_flags & 0x40) {
		float v = sinf(g_pi * m_time * 3.0f) * 95.0f + 160.0f;
		color.m_alpha = (unsigned char) FloatToInt(v);
	}

	quad.m_transparency = tAdditiveAlphaOptimised;

	wchar_t*& textRef = text; // UNSURE-REF: reference local reproduces original order; author intent unverified (keeps quad.m_transparency = 7 above the first *text load; ng31, op140)
	while (*textRef) {
		wchar_t c = *textRef;
		switch (c) {
		case ' ':
			pen.m_x = pen.m_x + spaceWidth;
			break;
		case '\r':
			pen.m_x = m_desc.m_pos.m_x;
			break;
		case '\n':
			pen.m_y = pen.m_y + lineHeight;
			break;
		default: {
			quad.m_color = color;
			quad.m_rect[0] = pen;
			if (m_desc.m_flags & 0x20) {
				float wave = sinf(m_time * m_desc.m_speed + (float) (index << 2)) * 0.01f;
				if (scaled) {
					wave = wave * yScale;
				}
				quad.m_rect[0].m_y = wave + pen.m_y;
			}

			int drawn;
			int special = 0; // original: one font call site (PS2 cTextString::Render calls cFont::GetCharacter once; tools/ps2/shape.py 0x4b3fd0)
			if (index == next) {
				marker++;
				if (marker < m_numMarkers) {
					next = m_markers[marker];
				}
				else {
					next = -1;
				}

				if (glyphs) {
					special = 1;
				}
			}

			if (special) {
				glyphs->SetSpecialCharOverlayInfo(c - 0xd903, this, quad, width);
				drawn = 1;
			}
			else {
				drawn = m_desc.m_font->GetCharacter(c, quad, width);
			}

			if (drawn == 1) {
				if (scaled) {
					width = width * xScale;
					quad.m_rect[1] -= quad.m_rect[0];
					quad.m_rect[1].m_x *= xScale; // direct field stores: rect[1].x stays resident on the x87 stack (X20)
					quad.m_rect[1].m_y *= yScale;
					quad.m_rect[1] += quad.m_rect[0];
				}

				if ((m_desc.m_flags & 4) && c >= '0' && c <= '9') {
					pen.m_x = pen.m_x + digitWidth;
					float shift = (digitWidth - width) * 0.5f;
					quad.m_rect[0].m_x = quad.m_rect[0].m_x + shift;
					quad.m_rect[1].m_x = shift + quad.m_rect[1].m_x;
				}
				else {
					pen.m_x = width + pen.m_x;
				}

				// The original has two more top-level inline sites after quad than this body: with them the sOverlayProps
				// ctor sees n >= 13 and refuses cTextureRect's ctor (call 0x40b840) as the original does (--inltrace,
				// share -3; n = 11 -> 3 = inlined). Any two sites after quad do (top or here); PS2 body read (ps2dis
				// 0x22f210): no accessor read/call identifiable at any statement.
				FUN_inline_PadSites(); FUN_inline_PadSites(); // match-only INLINE-PAD x2 (window k 2..6 measured, inltrace, op140)
				if (quad.IsInClipWindow()) {
					p_blends.m_blends[0].m_textureIndex = (short) quad.m_texture.m_page;
					cRenderer::Instance()->RenderOverlay(&quad, p_blends);
				}
			}
			break;
		}
		}

		text++;
		index++;
	}
}

// FUNCTION: LEGORACERS2 0x4b43d0
void cTextString::Update(float p_dt)
{
	if (!(m_desc.m_flags & 0x70) || !(m_flags & 2)) {
		return;
	}

	m_time += p_dt;
	if (!(m_desc.m_flags & 0x10) || !m_text[Counter + 1]) {
		return;
	}

	while (m_time > m_desc.m_speed && m_text[Counter + 1]) {
		m_time -= m_desc.m_speed;
		m_text[Counter] = m_text[Counter + 1];
		Counter++;

		for (int i = 0; i < m_numMarkers; i++) {
			if (m_markers[i] == Counter) {
				m_markers[i]--;
			}
		}

		m_text[Counter] = 0;
	}
}

// FUNCTION: LEGORACERS2 0x4b44e0
float cTextString::CalcStringWidth()
{
	wchar_t* text = m_text;
	cSpecialCharManager* glyphs = g_overlayManager.m_pSpecialCharManager;
	int next = -1;
	int marker = 0;

	if (m_numMarkers) {
		next = m_markers[0];
	}

	int pos = 0;

	float width = 0;
	int scaled = 0;
	float scale = 1.0f;
	if (m_desc.m_flags & 8) {
		scaled = 1;
		scale = m_desc.m_scale;
	}

	if (m_desc.m_viewport && !g_overlayManager.m_bSplitScreenHorizontal) {
		scale += scale;
		scaled = 1;
	}

	while (*text) {
		float charWidth;
		int length = 1;

		if (pos == next) {
			marker++;
			next = marker < m_numMarkers ? m_markers[marker] : -1;
			if (glyphs) {
				charWidth = glyphs->GetSpecialCharIconWidth(*text - 0xd903, m_desc.m_font);
			}
		}
		else if (*text == ' ') {
			charWidth = m_desc.m_font->GetSpaceWidth();
		}
		else if ((m_desc.m_flags & 4) && *text >= '0' && *text <= '9') {
			charWidth = m_desc.m_font->GetNumberWidth();
		}
		else {
			m_desc.m_font->GetCharacterWidth(text, length, charWidth);
		}

		if (scaled) {
			charWidth *= scale;
		}

		width = charWidth + width;
		pos++;
		text += length;
	}

	return width;
}

// cTextString::VTable0x08's pulse (alpha = sin(...) * 95 + 160) multiplies and adds float literals
// (fmul/fadd dword at 0x535d04 / 0x535d00): float COMDAT constants that the linker folds with sea.cpp's 95.0f
// (0x4fe700 reads the same 0x535d04), rule G92.
