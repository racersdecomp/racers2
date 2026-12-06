// This unit's pi (maths.h's g_pi is made an alias of it: one copy in .rdata, rule D3).
// GLOBAL: LEGORACERS2 0x535c94
static const float c_pi = 3.1415927f;
#define LR2_UNIT_PI c_pi

#include "speedconv.h"
#include "overlay.h"
#include "mathmacros.h"
extern char g_unk0x553888[];

#include "localisation.h"
#include "profile.h" // cUnk0x40b840
#include "specialglyphs.h"

#include <math.h>


// 0x4b2d10 (jmp thunk) / 0x4b2d20: compiler-generated dynamic initialiser of this unit's copy of
// DOUBLE_PI (0x655220), from maths.h. Not annotated.

// 0x4b2d30 - 0x4b2db0: compiler-generated dynamic initialiser of g_overlayManager (0x4b2d30
// calls 0x4b2d40, which builds the description and calls the constructor, and 0x4b2da0, which
// registers the destructor thunk 0x4b2db0 with atexit). Not annotated.


// (A macro only so that reccmp's GLOBAL parser sees the variable name last on the line.)
#define OVERLAY_MANAGER_DESC (sObjectDesc*) &sObjectDescHeader(0xb, String24("Global Overlay Manager"), String24(g_unk0x553888))

// GLOBAL: LEGORACERS2 0x655228
cOverlayManager g_overlayManager(OVERLAY_MANAGER_DESC);

// Conversion buffers for the char* variants.
// GLOBAL: LEGORACERS2 0x654c20
wchar_t g_unk0x654c20[0x100];

// GLOBAL: LEGORACERS2 0x654e20
wchar_t g_unk0x654e20[0x100];

// Text rebuilt by cTextString::FUN_004b3bb0.
// GLOBAL: LEGORACERS2 0x655020
wchar_t g_unk0x655020[0x100];

// FUNCTION: LEGORACERS2 0x4b2de0
void cOverlay::ReInitialise(const sOverlaySpriteDesc* p_desc)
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
void cOverlay::SetPosition(const sVec2* p_pos)
{
	sVec2 size = m_desc.m_rect[1];
	size -= m_desc.m_rect[0];
	m_desc.m_rect[0] = *p_pos;
	m_desc.m_rect[1] = *p_pos;

	if (m_desc.m_mode & 1) {
		sVec2 half = size;
		half *= 0.5f;
		m_desc.m_rect[0] -= half;
		m_desc.m_rect[1] += half;
	}
	else {
		m_desc.m_rect[1] += size;
	}
}

// FUNCTION: LEGORACERS2 0x4b2f00
void cOverlay::MovePosition(const sVec2* p_delta)
{
	m_desc.m_rect[0] += *p_delta;
	m_desc.m_rect[1] += *p_delta;
}

// FUNCTION: LEGORACERS2 0x4b2f30
void cOverlay::SetSize(const sVec2* p_size)
{
	if (p_size->m_x >= 0.0f) {
		if (m_desc.m_mode & 1) {
			float half = (p_size->m_x - (m_desc.m_rect[1].m_x - m_desc.m_rect[0].m_x)) * 0.5f;
			m_desc.m_rect[0].m_x -= half;
			m_desc.m_rect[1].m_x += half;
		}
		else {
			m_desc.m_rect[1].m_x = m_desc.m_rect[0].m_x + p_size->m_x;
		}
	}

	if (p_size->m_y >= 0.0f) {
		if (m_desc.m_mode & 1) {
			float half = (p_size->m_y - (m_desc.m_rect[1].m_y - m_desc.m_rect[0].m_y)) * 0.5f;
			m_desc.m_rect[0].m_y -= half;
			m_desc.m_rect[1].m_y += half;
		}
		else {
			m_desc.m_rect[1].m_y = m_desc.m_rect[0].m_y + p_size->m_y;
		}
	}
}

// FUNCTION: LEGORACERS2 0x4b2fb0
void cOverlay::GetSize(sVec2* p_size)
{
	p_size->m_x = m_desc.m_rect[1].m_x - m_desc.m_rect[0].m_x;
	p_size->m_y = m_desc.m_rect[1].m_y - m_desc.m_rect[0].m_y;
}

// FUNCTION: LEGORACERS2 0x4b2fd0
void cOverlay::GetOverlayBounds(sVec2* p_min, sVec2* p_max)
{
	*p_min = m_desc.m_rect[0];
	*p_max = m_desc.m_rect[1];
}

// FUNCTION: LEGORACERS2 0x4b3000
void cOverlay::SetTexture(const sVec2* p_uv0, const sVec2* p_uv1, int p_texture)
{
	if (p_texture != -1) {
		m_desc.m_mat.m_texture = p_texture;
	}

	m_desc.m_uv[0] = *p_uv0;
	m_desc.m_uv[1] = *p_uv1;
}

// FUNCTION: LEGORACERS2 0x4b3030
void cOverlay::SetTexturePage(int p_texture)
{
	m_desc.m_mat.m_texture = p_texture;
}

// FUNCTION: LEGORACERS2 0x4b3040
void cOverlay::SetColour(const unsigned int* p_color)
{
	m_desc.m_mat.m_color = *p_color;
}

// FUNCTION: LEGORACERS2 0x4b3050
void cOverlay::SetAlpha(unsigned char p_alpha)
{
	m_desc.m_mat.SetAlpha(p_alpha);
}

// FUNCTION: LEGORACERS2 0x4b3060
void cOverlay::SetAngle(float p_unk)
{
	m_desc.m_unk0x40 = p_unk;
}

// FUNCTION: LEGORACERS2 0x4b3070
void cOverlay::SetLayer(int p_layer)
{
	g_overlayManager.UpdateOverlayLists(this, m_desc.m_layer, p_layer);
	m_desc.m_layer = p_layer;
}

// FUNCTION: LEGORACERS2 0x4b3090
void cOverlay::SetClipWindow(const sVec2* p_min, const sVec2* p_max)
{
	m_desc.m_clip[0] = *p_min;
	m_desc.m_clip[1] = *p_max;
}

// FUNCTION: LEGORACERS2 0x4b30c0
cOverlayManager::cOverlayManager(sObjectDesc* p_desc)
	: cObject(9, p_desc, 0), m_numFrontLayers(0), m_unk0x24944(1), m_unk0x24948(0), m_unk0x2494c(0)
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
cOverlay* cOverlayManager::GetOverlay(const sOverlaySpriteDesc* p_desc)
{
	sOverlaySpriteNode* node = m_spriteFree;
	if (!node) {
		return 0;
	}

	UpdateOverlayLists(node->m_item, -1, p_desc->m_layer);
	cOverlay* item = node->m_item;
	item->ReInitialise(p_desc);
	return item;
}

// FUNCTION: LEGORACERS2 0x4b33f0
void cOverlayManager::UpdateOverlayLists(cOverlay* p_item, int p_from, int p_to)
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
cTextString* cOverlayManager::GetTextString(const sOverlayTextDesc* p_desc, int p_id)
{
	sOverlayTextNode* node = m_textFree;
	if (!node) {
		return 0;
	}

	UpdateTextStringLists(node->m_item, -1, p_desc->m_layer);
	cTextString* item = node->m_item;
	item->ReInitialise(p_id, p_desc);
	return item;
}

// FUNCTION: LEGORACERS2 0x4b34b0
void cOverlayManager::UpdateTextStringLists(cTextString* p_item, int p_from, int p_to)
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

	int viewport = gpCurrentCamera->m_unk0x1c8;
	if (viewport == -1) {
		return;
	}

	sOverlayRenderState state;
	state.m_unk0x07 = 1;
	state.m_unk0x04 = 1;
	state.m_stages[0].m_unk0x00 = 0;
	state.m_stages[0].m_texture = 0;
	state.m_stages[0].m_unk0x06 = 0;
	state.m_stages[0].m_unk0x07 = 0;
	state.m_unk0x00 = 1;

	FUN_inline_OverlayRenderer()->VTable0x124(9);
	FUN_inline_OverlayRenderer()->VTable0x98(0);

	for (int layer = first; layer <= last; layer++) {
		sOverlaySpriteNode* spriteNode = m_spriteLayers[layer];
		for (int i = 0; i < 300 && spriteNode; i++, spriteNode = spriteNode->m_next) {
			cOverlay* sprite = spriteNode->m_item;

			// viewport 3 = every viewport, when the camera enables it; the original branches here, no 0/1 value
			if (sprite->m_desc.m_viewport == 3) {
				if (!gpCurrentCamera->m_unk0x1cc) {
					continue;
				}
			}
			else if (sprite->m_desc.m_viewport != viewport) {
				continue;
			}

			if ((sprite->m_flags & 2) == 0) {
				continue;
			}

			if (sprite->m_desc.m_rect[1].m_x < sprite->m_desc.m_clip[0].m_x ||
				sprite->m_desc.m_rect[1].m_y < sprite->m_desc.m_clip[0].m_y ||
				!(sprite->m_desc.m_rect[0].m_x <= sprite->m_desc.m_clip[1].m_x) ||
				!(sprite->m_desc.m_rect[0].m_y <= sprite->m_desc.m_clip[1].m_y)) {
				continue;
			}

			state.m_stages[0].m_texture = sprite->m_desc.m_mat.m_texture;

			if (sprite->m_desc.m_mode != 2) {
				FUN_inline_OverlayRenderer()->VTable0xf4(&sprite->m_desc, &state);
				continue;
			}

			sOverlaySpriteDesc quad = sprite->m_desc;
			float tileW = quad.m_tileW; // match-only: named (ilsolve name from the restored form, rsr1)
			float endX = quad.m_rect[1].m_x - tileW * 0.5f;
			float endY = quad.m_rect[1].m_y - quad.m_tileH * 0.5f;

			for (float x = sprite->m_desc.m_rect[0].m_x; x < endX; x += quad.m_tileW) {
				int xi = *(int*) &x; // match-only: hoists x's integer bit-copy into esi before the y loop (orig 0x4b3738)
				for (float y = sprite->m_desc.m_rect[0].m_y; y < endY; y += quad.m_tileH) {
					*(int*) &quad.m_rect[0].m_x = xi;
					quad.m_rect[0].m_y = y;
					quad.m_rect[1] = sVec2(x + quad.m_tileW, y + quad.m_tileH);
					FUN_inline_OverlayRenderer()->VTable0xf4(&quad, &state);
				}
			}
		}

		sOverlayTextNode* textNode = m_textLayers[layer];
		for (int j = 0; j < 200 && textNode; j++, textNode = textNode->m_next) {
			cTextString* text = textNode->m_item;

			if (text->m_desc.m_viewport == 3) {
				if (!gpCurrentCamera->m_unk0x1cc) {
					continue;
				}
			}
			else if (text->m_desc.m_viewport != viewport) {
				continue;
			}

			if ((text->m_flags & 2) && text->m_text[0]) {
				text->Render(&state);
			}
		}
	}

	FUN_inline_OverlayRenderer()->VTable0x124(10);
	FUN_inline_OverlayRenderer()->VTable0x98(1);
}

// FUNCTION: LEGORACERS2 0x4b3880
void cOverlayManager::RegisterLocalisationManager(int p_unk)
{
	m_unk0x24948 = p_unk;
}

// FUNCTION: LEGORACERS2 0x4b3890
void cOverlayManager::UnregisterLocalisationManager(int p_unk)
{
	if (m_unk0x24948 == p_unk) {
		m_unk0x24948 = 0;
	}
}

// FUNCTION: LEGORACERS2 0x4b38b0
void cOverlayManager::RegisterSpecialCharManager(int p_unk)
{
	m_unk0x2494c = p_unk;
}

// FUNCTION: LEGORACERS2 0x4b38c0
void cTextString::ReInitialise(int p_id, const sOverlayTextDesc* p_desc)
{
	m_desc = *p_desc;
	m_flags = 3;
	FUN_004b3b10(p_id, m_desc.m_flags, m_desc.m_speed);
	SetPosition((sVec2*) &m_desc.m_x, m_desc.m_flags);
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
void cTextString::FUN_004b3980(const wchar_t* p_text, unsigned int p_flags, float p_speed)
{
	const wchar_t* src = p_text;
	int done = 0;
	unsigned int oldFlags = m_desc.m_flags;
	wchar_t* dst = m_text;
	m_desc.m_speed = p_speed;
	m_desc.m_flags = p_flags;
	m_time = 0;
	StringWidth = 0;
	m_numMarkers = 0;
	m_flags |= 2;

	if (p_flags & 0x10) {
		*dst = 0;
		dst++;
	}

	if ((m_desc.m_flags & 0x20) && p_speed != 0.0f) {
		m_desc.m_speed = c_pi * 2.0f / p_speed;
	}

	cSpecialCharManager* glyphs = g_unk0x679b74;
	do {
		int length = 1;

		if (glyphs) {
			if (glyphs->IsCharASpecialCharString(src, &length, &dst)) {
				goto next;
			}

			int glyph = glyphs->GetSpecialCharIconIndex(src, &length);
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

	sVec2 pos = *(sVec2*) &m_desc.m_x; // copied as two dwords
	if (oldFlags & 1) {
		pos.m_x += m_width * 0.5f;
	}
	else if (oldFlags & 2) {
		pos.m_x += m_width;
	}

	SetPosition(&pos, p_flags);
}

// FUNCTION: LEGORACERS2 0x4b3b10
void cTextString::FUN_004b3b10(int p_id, unsigned int p_flags, float p_speed)
{
	// The parameter's stack slot doubles as the empty string and as the string pointer.
	if (p_id == -1) {
		p_id = 0;
		FUN_004b3980((const wchar_t*) &p_id, p_flags, p_speed);
		return;
	}

	cLocalisationStringsManager* localisation = g_unk0x679b70;
	if (localisation->GetString(p_id, (wchar_t**) &p_id)) {
		FUN_004b3980((const wchar_t*) p_id, p_flags, p_speed);
	}
}

// FUNCTION: LEGORACERS2 0x4b3b70
void cTextString::FUN_004b3b70(const char* p_text, unsigned int p_flags, float p_speed)
{
	wchar_t* dst = g_unk0x654e20;
	do {
		*dst = (unsigned char) *p_text;
		dst++;
	} while (*p_text++);

	FUN_004b3980(g_unk0x654e20, p_flags, p_speed);
}

// FUNCTION: LEGORACERS2 0x4b3bb0
void cTextString::FUN_004b3bb0(const wchar_t* p_text, int p_space)
{
	wchar_t* src = m_text;
	wchar_t* dst = g_unk0x655020;
	const wchar_t* suffix = p_text;
	int marker = 0;
	int next = -1;
	int i = 0;

	if (m_numMarkers) {
		next = m_markers[0];
	}

	cSpecialCharManager* glyphs = g_unk0x679b74;
	while (*src) {
		if (i == next) {
			marker++;
			next = marker < m_numMarkers ? m_markers[marker] : -1;

			const wchar_t* name = glyphs->GetSpecialCharIconCode(*src - 0xd903)->m_name;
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

	FUN_004b3980(g_unk0x655020, m_desc.m_flags, m_desc.m_speed);
}

// FUNCTION: LEGORACERS2 0x4b3cc0
void cTextString::FUN_004b3cc0(int p_id, int p_space)
{
	cLocalisationStringsManager* localisation;
	if (p_id != -1 && (localisation = g_unk0x679b70)->GetString(p_id, (wchar_t**) &p_id)) {
		FUN_004b3bb0((const wchar_t*) p_id, p_space);
	}
}

// FUNCTION: LEGORACERS2 0x4b3d00
void cTextString::FUN_004b3d00(const char* p_text, int p_space)
{
	wchar_t* dst = g_unk0x654c20;
	do {
		*dst = (unsigned char) *p_text;
		dst++;
	} while (*p_text++);

	FUN_004b3bb0(g_unk0x654c20, p_space);
}

// FUNCTION: LEGORACERS2 0x4b3d40
void cTextString::SetPosition(const sVec2* p_pos, int p_align)
{
	m_desc.m_x = p_pos->m_x;
	m_desc.m_y = p_pos->m_y;

	if (p_align != -1) {
		m_desc.m_flags = (m_desc.m_flags & ~3) | p_align;
	}

	float width = CalcStringWidth();
	m_width = width;
	if (m_desc.m_flags & 1) {
		m_desc.m_x -= width * 0.5f;
	}
	else if (m_desc.m_flags & 2) {
		m_desc.m_x -= width;
	}
}

// FUNCTION: LEGORACERS2 0x4b3dc0
void cTextString::MovePosition(const sVec2* p_delta)
{
	// match-only: the position is one sVec2 in the original (operator+=); here it is two floats
	sVec2* pos = (sVec2*) &m_desc.m_x;
	*pos += *p_delta;
}

// FUNCTION: LEGORACERS2 0x4b3df0
void cTextString::SetColour(const unsigned int* p_color)
{
	m_desc.m_color = *p_color;
}

// FUNCTION: LEGORACERS2 0x4b3e00
void cTextString::FUN_004b3e00(unsigned char p_alpha)
{
	((unsigned char*) &m_desc.m_color)[3] = p_alpha;
}

// FUNCTION: LEGORACERS2 0x4b3e10
void cTextString::SetLayer(int p_layer)
{
	g_overlayManager.UpdateTextStringLists(this, m_desc.m_layer, p_layer);
	m_desc.m_layer = p_layer;
}

// FUNCTION: LEGORACERS2 0x4b3e40
void cTextString::SetFont(cFont* p_font)
{
	m_desc.m_font = p_font;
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

	m_width = CalcStringWidth();
}

// FUNCTION: LEGORACERS2 0x4b3ea0
float cTextString::GetScale()
{
	if (m_desc.m_flags & 8) {
		return m_desc.m_scale;
	}

	return 1.0f;
}

// FUNCTION: LEGORACERS2 0x4b3ec0
float cTextString::GetStringHeight()
{
	cFont* font = m_desc.m_font;
	return GetScale() * (font->m_unk0x20 * font->m_unk0x18);
}

// FUNCTION: LEGORACERS2 0x4b3ee0
void cTextString::SetClipWindow(const sVec2* p_min, const sVec2* p_max)
{
	m_desc.m_clip[0] = *p_min;
	m_desc.m_clip[1] = *p_max;
}

// FUNCTION: LEGORACERS2 0x4b3f10
int cTextString::GetNumChars()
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
void cTextString::GetStringBounds(sVec2* p_min, sVec2* p_max)
{
	if (!m_text[0]) {
		*p_min = sVec2(1.0f, 1.0f);
		*p_max = sVec2(0.0f, 0.0f);
		return;
	}

	p_min->m_x = m_desc.m_x;
	p_min->m_y = m_desc.m_y;
	p_max->m_x = m_desc.m_x;
	p_max->m_y = m_desc.m_y;
	p_max->m_x = m_width + p_max->m_x;
	p_max->m_y += GetStringHeight();
}

// The glyph quad: sOverlaySpriteDesc with the texture as the out-of-line-constructed handle
// (cUnk0x40b840, 0x40b840), as the original builds it here (as displayrender.cpp's sClipSpriteDesc).
struct sTextGlyphQuad {
	sTextGlyphQuad() : m_color(0xffffffff)
	{
		m_unk0x40 = 0;
		m_unk0x44 = 0;
		m_mode = 0;
		m_viewport = 0;
		m_layer = 0;
		m_rect[0] = m_rect[1] = sVec2(0.0f, 0.0f);
		m_clip[0] = sVec2(0.0f, 0.0f);
		m_clip[1] = sVec2(1.0f, 1.0f);
	}

	sVec2 m_rect[2];        // 0x00
	sVec2 m_clip[2];        // 0x10
	float m_tileW;          // 0x20
	float m_tileH;          // 0x24
	unsigned int m_color;   // 0x28
	cUnk0x40b840 m_texture; // 0x2c
	sVec2 m_uv[2];          // 0x30
	float m_unk0x40;        // 0x40
	int m_unk0x44;          // 0x44
	int m_mode;             // 0x48
	int m_viewport;         // 0x4c
	int m_layer;            // 0x50
};

// Draws the text glyph by glyph from the pen position (m_desc.m_x, m_desc.m_y): '\n' moves the pen
// down a line, '\r' back to the left edge, ' ' right by the space width; special glyphs (marker
// positions) come from g_unk0x679b74. Scaling, the wave (0x20) and pulse (0x40) effects and the
// fixed digit width (4) follow m_desc.m_flags.
// FUNCTION: LEGORACERS2 0x4b3fd0
void cTextString::Render(sOverlayRenderState* p_state)
{
	sTextGlyphQuad quad;
	cFont* font = m_desc.m_font;
	// match-only DOUBLE-PAREN: macro guess (pe2 PAREN-KEEP: kept layer on both products is one fp-pseudo each)
	float lineHeight = FMUL(font->m_unk0x20, font->m_unk0x18);
	float spaceWidth = FMUL(font->m_unk0x28, font->m_unk0x14);
	float digitWidth = (font->m_unk0x2c + font->m_unk0x24) * font->m_unk0x14;
	int next = -1;
	sVec2 pen;
	pen.m_x = m_desc.m_x;
	pen.m_y = m_desc.m_y;
	const wchar_t* text = m_text;
	int index = 0;
	int marker = 0;
	float scale2 = 1.0f;
	float scale = 1.0f;
	unsigned int color = m_desc.m_color;
	cSpecialCharManager* glyphs = g_unk0x679b74;
	float width;

	int scaled = (m_desc.m_flags >> 3) & 1;
	if (scaled) {
		scale2 = scale = m_desc.m_scale;
	}

	if (m_desc.m_viewport != 0) {
		if (g_unk0x679b6c != 0) {
			scale = scale + scale;
			scaled = 1;
		}
		else {
			scale2 = scale2 + scale2;
			scaled = 1;
		}
	}

	if (scaled) {
		lineHeight = scale * lineHeight;
		spaceWidth = scale2 * spaceWidth;
		digitWidth = scale2 * digitWidth;
	}

	if (m_numMarkers) {
		next = m_markers[0];
	}

	quad.m_clip[0] = m_desc.m_clip[0];
	quad.m_clip[1] = m_desc.m_clip[1];
	if (m_desc.m_flags & 0x40) {
		float v = (float) sin(c_pi * m_time * 3.0f) * 95.0f + 160.0f;
		((unsigned char*) &color)[3] = (unsigned char) FUN_inline_FloatToInt(v);
	}

	quad.m_unk0x44 = 7;

	// match-only (Q6): reference local moves *text from entry alias index #3 to catch-all #4 so quad.m_unk0x44 = 7 stays above *text
	const wchar_t*& textRef = text;
	while (*textRef) {
		wchar_t c = *text;
		switch (c) {
		case ' ':
			pen.m_x = pen.m_x + spaceWidth;
			break;
		case '\r':
			pen.m_x = m_desc.m_x;
			break;
		case '\n':
			pen.m_y = pen.m_y + lineHeight;
			break;
		default: {
			quad.m_color = color;
			quad.m_rect[0] = pen;
			if (m_desc.m_flags & 0x20) {
				float wave = (float) sin(m_time * m_desc.m_speed + (float) (index << 2)) * 0.01f;
				if (scaled) {
					wave = wave * scale;
				}
				quad.m_rect[0].m_y = wave + pen.m_y;
			}

			int drawn;
			int special = 0; // match-only: one font call site (two identical calls are not merged); a goto compiles the same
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
				glyphs->SetSpecialCharOverlayInfo(c - 0xd903, this, (sOverlaySpriteDesc*) &quad, &width);
				drawn = 1;
			}
			else {
				drawn = m_desc.m_font->GetCharacter(c, (sOverlaySpriteDesc*) &quad, &width);
			}

			if (drawn == 1) {
				if (scaled) {
					width = width * scale2;
					quad.m_rect[1] -= quad.m_rect[0];
					quad.m_rect[1].m_x *= scale2;
					quad.m_rect[1].m_y *= scale;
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

				if (quad.m_rect[1].m_x >= quad.m_clip[0].m_x && quad.m_rect[1].m_y >= quad.m_clip[0].m_y &&
					quad.m_rect[0].m_x <= quad.m_clip[1].m_x && quad.m_rect[0].m_y <= quad.m_clip[1].m_y) {
					p_state->m_stages[0].m_texture = (short) quad.m_texture.m_unk0x00;
					FUN_inline_OverlayRenderer()->VTable0xf4((sOverlaySpriteDesc*) &quad, p_state);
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
	if (!(m_desc.m_flags & 0x10) || !m_text[StringWidth + 1]) {
		return;
	}

	while (m_time > m_desc.m_speed && m_text[StringWidth + 1]) {
		m_time -= m_desc.m_speed;
		m_text[StringWidth] = m_text[StringWidth + 1];
		StringWidth++;

		for (int i = 0; i < m_numMarkers; i++) {
			if (m_markers[i] == StringWidth) {
				m_markers[i]--;
			}
		}

		m_text[StringWidth] = 0;
	}
}

// FUNCTION: LEGORACERS2 0x4b44e0
float cTextString::CalcStringWidth()
{
	const wchar_t* text = m_text;
	cSpecialCharManager* glyphs = g_unk0x679b74;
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

	if (m_desc.m_viewport && !g_unk0x679b6c) {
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
				charWidth = glyphs->FUN_004c5090(*text - 0xd903, m_desc.m_font);
			}
		}
		else if (*text == ' ') {
			charWidth = m_desc.m_font->m_unk0x28 * m_desc.m_font->m_unk0x14;
		}
		else if ((m_desc.m_flags & 4) && *text >= '0' && *text <= '9') {
			charWidth = (m_desc.m_font->m_unk0x2c + m_desc.m_font->m_unk0x24) * m_desc.m_font->m_unk0x14;
		}
		else {
			m_desc.m_font->GetCharacterWidth(text, &length, &charWidth);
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
