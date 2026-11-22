#include "hudgraphics.h"

#include "gamemanager.h"
#include "maths.h"
#include "minifigfactory.h"
#include "terrain.h"

#include <stdio.h>
#include <string.h>

// Unit 0x4341a0 - 0x4377b0. 0x4341a0/0x4341b0 is maths.h's initialiser pair (not annotated); the
// thunks at 0x4341c0, 0x4341e0 and 0x434210 and the initialisers behind them build the globals
// below, in this order.

// The two divisors are defined after their uses so that the initialisers divide at run time.
extern float g_unk0x540108;
extern const float g_unk0x5309e8;

// GLOBAL: LEGORACERS2 0x56bf98
sName24 g_unk0x56bf98 = sName24("noname");
// GLOBAL: LEGORACERS2 0x56be88
const float g_unk0x56be88 = 1.0f / g_unk0x540108;
// GLOBAL: LEGORACERS2 0x56be8c
const float g_unk0x56be8c = 1.0f / g_unk0x5309e8;

// GLOBAL: LEGORACERS2 0x56be90
char g_unk0x56be90[0x100];
// GLOBAL: LEGORACERS2 0x56bfb0
char g_unk0x56bfb0[0x20];

// GLOBAL: LEGORACERS2 0x540108
float g_unk0x540108 = 0.5f;
// GLOBAL: LEGORACERS2 0x5309e8
const float g_unk0x5309e8 = 0.25f;

// Texture coordinates of sprite p_idx. Written through the array and an index (inlined with a constant index), all
// sprite stores share one alias class, so the scheduler keeps them in source order and lets the pushes of the next
// load interleave as in the original (rule Q10; 0x437430 90.6 -> 100). File-local: a header member would move G10 ties.
inline void FUN_inline_SpriteUv(sHudSprite* p_s, int p_idx, float p_u0, float p_v0, float p_u1, float p_v1)
{
	p_s[p_idx].m_uv[0].m_x = p_u0;
	p_s[p_idx].m_uv[0].m_y = p_v0;
	p_s[p_idx].m_uv[1].m_x = p_u1;
	p_s[p_idx].m_uv[1].m_y = p_v1;
}

// Whole texture of one sprite through an element pointer: these stores are independent of each other (not in the
// alias class above), so the next call's pushes go first - 0x437430's loop and 0x4342a0's weapon icons.
inline void FUN_inline_SpriteFull(sHudSprite* p_sprite)
{
	p_sprite->m_uv[0].m_x = 0.0f;
	p_sprite->m_uv[0].m_y = 1.0f;
	p_sprite->m_uv[1].m_x = 1.0f;
	p_sprite->m_uv[1].m_y = 0.0f;
}

// FUNCTION: LEGORACERS2 0x434240
cOverlayTextureManager::cOverlayTextureManager() : m_flags(0)
{
	for (int i = 0; i < 280; i++) {
		m_s[i].m_tex = -1;
	}

	for (int j = 0; j < 2; j++) {
		m_slot[j] = -1;
	}
}

// FUNCTION: LEGORACERS2 0x4342a0
void cOverlayTextureManager::LoadHUDTextures(void* p_owner)
{
	int tex;

	if (!(m_flags & 1)) {
		m_flags |= 1;
		tex = g_renderer->LoadTexture("Game Data\\HUD\\HUD Graphics 1.tga", 0, -1, 1, 1);
		m_s[0].m_tex = tex;
		FUN_inline_SpriteUv(m_s, 0, 0.0019140625f, 0.9980859f, 0.27152345f, 0.7128516f);
		m_s[1].m_tex = tex;
		FUN_inline_SpriteUv(m_s, 1, 0.27535155f, 0.9980859f, 0.5449609f, 0.7128516f);
		m_s[2].m_tex = tex;
		FUN_inline_SpriteUv(m_s, 2, 0.0019140625f, 0.69730467f, 0.27933595f, 0.4198828f);
		m_s[3].m_tex = tex;
		FUN_inline_SpriteUv(m_s, 3, 0.28316405f, 0.7012109f, 0.5605859f, 0.42378905f);
		m_s[4].m_tex = tex;
		FUN_inline_SpriteUv(m_s, 4, 0.0019140625f, 0.4160547f, 0.2910547f, 0.12300781f);
		m_s[5].m_tex = tex;
		FUN_inline_SpriteUv(m_s, 5, 0.29878905f, 0.4160547f, 0.58792967f, 0.12691407f);
		m_s[29].m_tex = tex;
		FUN_inline_SpriteUv(m_s, 29, 0.10738281f, 0.07230469f, 0.14652343f, 0.03316406f);
		m_s[21].m_tex = tex;
		FUN_inline_SpriteUv(m_s, 21, 0.59175783f, 0.9980859f, 0.7793359f, 0.7987891f);
		m_s[22].m_tex = tex;
		FUN_inline_SpriteUv(m_s, 22, 0.7987891f, 0.99417967f, 0.98636717f, 0.79488283f);
		m_s[23].m_tex = tex;
		FUN_inline_SpriteUv(m_s, 23, 0.5800391f, 0.79105467f, 0.76761717f, 0.59175783f);
		m_s[24].m_tex = tex;
		FUN_inline_SpriteUv(m_s, 24, 0.7909766f, 0.7871484f, 0.97855467f, 0.5878516f);
		m_s[25].m_tex = tex;
		FUN_inline_SpriteUv(m_s, 25, 0.57613283f, 0.5762109f, 0.7637109f, 0.37691405f);
		m_s[26].m_tex = tex;
		FUN_inline_SpriteUv(m_s, 26, 0.80269533f, 0.5840234f, 0.9902734f, 0.38472655f);
		m_s[27].m_tex = tex;
		FUN_inline_SpriteUv(m_s, 27, 0.65425783f, 0.32621095f, 0.9668359f, 0.04097656f);
		tex = g_renderer->LoadTexture("Game Data\\Fonts\\numbers1.tga", 0, -1, 1, 1);
		m_s[31].m_tex = tex;
		FUN_inline_SpriteUv(m_s, 31, 0.017539062f, 0.8985937f, 0.23246093f, 0.13265625f);
		tex = g_renderer->LoadTexture("Game Data\\Fonts\\numbers1.tga", 0, -1, 1, 1);
		m_s[32].m_tex = tex;
		FUN_inline_SpriteUv(m_s, 32, 0.25972655f, 0.8985937f, 0.47464845f, 0.13265625f);
		tex = g_renderer->LoadTexture("Game Data\\Fonts\\numbers1.tga", 0, -1, 1, 1);
		m_s[33].m_tex = tex;
		FUN_inline_SpriteUv(m_s, 33, 0.48628905f, 0.8985937f, 0.7012109f, 0.13265625f);
		tex = g_renderer->LoadTexture("Game Data\\Fonts\\numbers1.tga", 0, -1, 1, 1);
		m_s[34].m_tex = tex;
		FUN_inline_SpriteUv(m_s, 34, 0.7206641f, 0.8985937f, 0.9355859f, 0.13265625f);
		tex = g_renderer->LoadTexture("Game Data\\Fonts\\numbers2.tga", 0, -1, 1, 1);
		m_s[35].m_tex = tex;
		FUN_inline_SpriteUv(m_s, 35, 0.03316406f, 0.8985937f, 0.25589845f, 0.16390625f);
		tex = g_renderer->LoadTexture("Game Data\\Fonts\\numbers2.tga", 0, -1, 1, 1);
		m_s[36].m_tex = tex;
		FUN_inline_SpriteUv(m_s, 36, 0.27535155f, 0.8985937f, 0.49027345f, 0.13265625f);
		tex = g_renderer->LoadTexture("Game Data\\Fonts\\numbers2.tga", 0, -1, 1, 1);
		m_s[37].m_tex = tex;
		FUN_inline_SpriteUv(m_s, 37, 0.50582033f, 0.8985937f, 0.72074217f, 0.13265625f);
		tex = g_renderer->LoadTexture("Game Data\\Fonts\\numbers2.tga", 0, -1, 1, 1);
		m_s[38].m_tex = tex;
		FUN_inline_SpriteUv(m_s, 38, 0.7441016f, 0.8985937f, 0.9590234f, 0.13265625f);
		tex = g_renderer->LoadTexture("Game Data\\Fonts\\numbers3.tga", 0, -1, 1, 1);
		m_s[39].m_tex = tex;
		FUN_inline_SpriteUv(m_s, 39, 0.042890623f, 0.8985937f, 0.47273436f, 0.13265625f);
		tex = g_renderer->LoadTexture("Game Data\\Fonts\\numbers3.tga", 0, -1, 1, 1);
		m_s[30].m_tex = tex;
		FUN_inline_SpriteUv(m_s, 30, 0.5194531f, 0.8985937f, 0.9492969f, 0.13265625f);
		tex = g_renderer->LoadTexture("Game Data\\HUD\\Pause menu system\\pa gold brick icon.tga", 0, -1, 1, 1);
		m_s[6].m_tex = tex;
		FUN_inline_SpriteFull(&m_s[6]);
		tex = g_renderer->LoadTexture("Game Data\\HUD\\Weapon icon targas\\no weapon.tga", 0, -1, 1, 1);
		m_s[7].m_tex = tex;
		FUN_inline_SpriteFull(&m_s[7]);
		tex = g_renderer->LoadTexture("Game Data\\HUD\\Weapon icon targas\\nemesis.tga", 0, -1, 1, 1);
		m_s[8].m_tex = tex;
		FUN_inline_SpriteFull(&m_s[8]);
		tex = g_renderer->LoadTexture("Game Data\\HUD\\Weapon icon targas\\shockwave.tga", 0, -1, 1, 1);
		m_s[9].m_tex = tex;
		FUN_inline_SpriteFull(&m_s[9]);
		tex = g_renderer->LoadTexture("Game Data\\HUD\\Weapon icon targas\\bloodhound.tga", 0, -1, 1, 1);
		m_s[10].m_tex = tex;
		FUN_inline_SpriteFull(&m_s[10]);
		tex = g_renderer->LoadTexture("Game Data\\HUD\\Weapon icon targas\\corkscrew.tga", 0, -1, 1, 1);
		m_s[11].m_tex = tex;
		FUN_inline_SpriteFull(&m_s[11]);
		tex = g_renderer->LoadTexture("Game Data\\HUD\\Weapon icon targas\\slizer disc.tga", 0, -1, 1, 1);
		m_s[12].m_tex = tex;
		FUN_inline_SpriteFull(&m_s[12]);
		tex = g_renderer->LoadTexture("Game Data\\HUD\\Weapon icon targas\\thunderball.tga", 0, -1, 1, 1);
		m_s[13].m_tex = tex;
		FUN_inline_SpriteFull(&m_s[13]);
		tex = g_renderer->LoadTexture("Game Data\\HUD\\Weapon icon targas\\stealth.tga", 0, -1, 1, 1);
		m_s[14].m_tex = tex;
		FUN_inline_SpriteFull(&m_s[14]);
		tex = g_renderer->LoadTexture("Game Data\\HUD\\Weapon icon targas\\timer 01.tga", 0, -1, 1, 1);
		m_s[15].m_tex = tex;
		FUN_inline_SpriteFull(&m_s[15]);
		tex = g_renderer->LoadTexture("Game Data\\HUD\\Weapon icon targas\\timer 02.tga", 0, -1, 1, 1);
		m_s[16].m_tex = tex;
		FUN_inline_SpriteFull(&m_s[16]);
		tex = g_renderer->LoadTexture("Game Data\\HUD\\Weapon icon targas\\timer 03.tga", 0, -1, 1, 1);
		m_s[17].m_tex = tex;
		m_s[17].FUN_00434b00();
		tex = g_renderer->LoadTexture("Game Data\\HUD\\Weapon icon targas\\timer 04.tga", 0, -1, 1, 1);
		m_s[18].m_tex = tex;
		m_s[18].FUN_00434b00();
		tex = g_renderer->LoadTexture("Game Data\\HUD\\Weapon icon targas\\timer 05.tga", 0, -1, 1, 1);
		m_s[19].m_tex = tex;
		m_s[19].FUN_00434b00();
		tex = g_renderer->LoadTexture("Game Data\\HUD\\Weapon icon targas\\timer 06.tga", 0, -1, 1, 1);
		m_s[20].m_tex = tex;
		m_s[20].FUN_00434b00();

		if (gpRaceData->m_unk0x08 != 3) {
			const char* name;
			switch (gpRaceData->m_unk0x0c) {
			case 1:
				name = "arctic";
				break;
			case 2:
				name = "adventure";
				break;
			case 3:
				name = "mars";
				break;
			case 4:
				name = "carcraze";
				break;
			default:
				name = "sandy";
			}

			strcpy(g_unk0x56bfb0, name);
			sprintf(g_unk0x56be90, "Game Data\\HUD\\Maps\\%s%d.tga", g_unk0x56bfb0, gpRaceData->m_unk0x10);
		}
		else {
			sprintf(g_unk0x56be90, "Game Data\\HUD\\Bonus Games\\Map.tga");
		}

		tex = g_renderer->LoadTexture(g_unk0x56be90, 0, -1, 1, 1);
		m_s[28].m_tex = tex;
		m_s[28].FUN_00434b00();
	}
}

// FUNCTION: LEGORACERS2 0x434b00
void sHudSprite::FUN_00434b00()
{
	m_uv[0].m_x = 0.0f;
	m_uv[0].m_y = 1.0f;
	m_uv[1].m_x = 1.0f;
	m_uv[1].m_y = 0.0f;
}

// FUNCTION: LEGORACERS2 0x434b20
void cOverlayTextureManager::FUN_00434b20(void* p_owner)
{
	if (m_flags & 1) {
		m_flags &= 0xfffffffe;
		g_renderer->UnloadTexture(m_s[0].m_tex, 1);
		for (int i = 39; i >= 30; i--) {
			g_renderer->UnloadTexture(m_s[i].m_tex, 1);
		}

		g_renderer->UnloadTexture(m_s[6].m_tex, 1);
		for (int j = 7; j < 21; j++) {
			g_renderer->UnloadTexture(m_s[j].m_tex, 1);
		}

		g_renderer->UnloadTexture(m_s[28].m_tex, 1);
	}
}

// FUNCTION: LEGORACERS2 0x434bc0
void cOverlayTextureManager::LoadTextBoxTextures()
{
	int tex;

	if (!(m_flags & 2)) {
		m_flags |= 2;
		tex = g_renderer->LoadTexture("Game Data\\HUD\\Text Box\\text box.tga", 0, -1, 1, 1);
		m_s[40].m_tex = tex;
		FUN_inline_SpriteUv(m_s, 40, 0.08578125f, 0.9142187f, 0.41421875f, 0.5857813f);
		m_s[41].m_tex = tex;
		FUN_inline_SpriteUv(m_s, 41, 0.5701563f, 0.9142187f, 0.8985937f, 0.5857813f);
		m_s[42].m_tex = tex;
		FUN_inline_SpriteUv(m_s, 42, 0.5701563f, 0.42984375f, 0.8985937f, 0.10140625f);
		m_s[43].m_tex = tex;
		FUN_inline_SpriteUv(m_s, 43, 0.08578125f, 0.42984375f, 0.41421875f, 0.10140625f);
		m_s[44].m_tex = tex;
		FUN_inline_SpriteUv(m_s, 44, 0.47640625f, 0.9142187f, 0.5079687f, 0.5857813f);
		m_s[45].m_tex = tex;
		FUN_inline_SpriteUv(m_s, 45, 0.5701563f, 0.5235937f, 0.8985937f, 0.49203125f);
		m_s[46].m_tex = tex;
		FUN_inline_SpriteUv(m_s, 46, 0.47640625f, 0.42984375f, 0.5079687f, 0.10140625f);
		m_s[47].m_tex = tex;
		FUN_00434d90(5,0x1e,0x1b,0x21,0x2f, (1.0f / 64.0f), (1.0f / 64.0f));
		m_s[48].m_tex = tex;
		FUN_00434d90(0x15,0x15,0x2a,0x2a,0x30, (1.0f / 64.0f), (1.0f / 64.0f));
		tex = g_renderer->LoadTexture("Game Data\\HUD\\Text Box\\text box arrow.tga", 0, -1, 1, 1);
		m_s[49].m_tex = tex;
		FUN_00434e00(0x31);
	}
}

// FUNCTION: LEGORACERS2 0x434d90
void cOverlayTextureManager::FUN_00434d90(int p_x0, int p_y0, int p_x1, int p_y1, int p_idx, float p_sx, float p_sy)
{
	m_s[p_idx].m_uv[0].m_x = ((float) p_x0 + 0.49f) * p_sx;
	m_s[p_idx].m_uv[0].m_y = 1.0f - ((float) p_y0 + 0.49f) * p_sy;
	m_s[p_idx].m_uv[1].m_x = ((float) p_x1 - 0.49f) * p_sx;
	m_s[p_idx].m_uv[1].m_y = 1.0f - ((float) p_y1 - 0.49f) * p_sy;
}

// FUNCTION: LEGORACERS2 0x434e00
void cOverlayTextureManager::FUN_00434e00(int p_idx)
{
	m_s[p_idx].m_uv[0].m_x = 0.0f;
	m_s[p_idx].m_uv[0].m_y = 1.0f;
	m_s[p_idx].m_uv[1].m_x = 1.0f;
	m_s[p_idx].m_uv[1].m_y = 0.0f;
}

// FUNCTION: LEGORACERS2 0x434e30
void cOverlayTextureManager::FUN_00434e30()
{
	if (m_flags & 2) {
		m_flags &= 0xfffffffd;
		g_renderer->UnloadTexture(m_s[40].m_tex, 1);
		g_renderer->UnloadTexture(m_s[49].m_tex, 1);
	}
}

// The set of face groups used by a character set, one bit each.
// FUNCTION: LEGORACERS2 0x434e70
unsigned int cOverlayTextureManager::FUN_00434e70(int p_set)
{
	switch (p_set) {
	case 0:
		return 0xfc;
	case 1:
		return 0x380;
	case 2:
		return 0x1083;
	case 3:
		return 0x1c00;
	case 4:
		return 0xa0a;
	default:
		return 0x90;
	}
}

// FUNCTION: LEGORACERS2 0x434ed0
void cOverlayTextureManager::LoadCharacterFaceTextures(int p_mask)
{
	int tex;
	unsigned int mask;

	if (!(m_flags & 4)) {
		m_flags |= 4;
		mask = FUN_00434e70(p_mask);
		if ((mask & 1) != 0) {
			tex = g_renderer->LoadTexture("Game Data\\HUD\\Text box faces\\face frame 01.tga", 0, -1, 1, 1);
			m_s[50].m_tex = tex;
			m_s[50].m_uv[0].m_x = 0.0019140625f;
			m_s[50].m_uv[0].m_y = 0.9980859f;
			m_s[50].m_uv[1].m_x = 0.4941797f;
			m_s[50].m_uv[1].m_y = 0.50582033f;
			m_s[51].m_tex = tex;
			m_s[51].m_uv[0].m_x = 0.5019141f;
			m_s[51].m_uv[0].m_y = 0.9980859f;
			m_s[51].m_uv[1].m_x = 0.99417967f;
			m_s[51].m_uv[1].m_y = 0.50582033f;
			m_s[52].m_tex = tex;
			m_s[52].m_uv[0].m_x = 0.0019140625f;
			m_s[52].m_uv[0].m_y = 0.49808595f;
			m_s[52].m_uv[1].m_x = 0.4941797f;
			m_s[52].m_uv[1].m_y = 0.0058203125f;
			m_s[53].m_tex = tex;
			m_s[53].m_uv[0].m_x = 0.5019141f;
			m_s[53].m_uv[0].m_y = 0.49808595f;
			m_s[53].m_uv[1].m_x = 0.99417967f;
			m_s[53].m_uv[1].m_y = 0.0058203125f;
		}
		if ((mask & 2) != 0) {
			tex = g_renderer->LoadTexture("Game Data\\HUD\\Text box faces\\face frame 02.tga", 0, -1, 1, 1);
			m_s[54].m_tex = tex;
			m_s[54].m_uv[0].m_x = 0.0019140625f;
			m_s[54].m_uv[0].m_y = 0.9980859f;
			m_s[54].m_uv[1].m_x = 0.4941797f;
			m_s[54].m_uv[1].m_y = 0.50582033f;
			m_s[55].m_tex = tex;
			m_s[55].m_uv[0].m_x = 0.5019141f;
			m_s[55].m_uv[0].m_y = 0.9980859f;
			m_s[55].m_uv[1].m_x = 0.99417967f;
			m_s[55].m_uv[1].m_y = 0.50582033f;
			m_s[56].m_tex = tex;
			m_s[56].m_uv[0].m_x = 0.0019140625f;
			m_s[56].m_uv[0].m_y = 0.49808595f;
			m_s[56].m_uv[1].m_x = 0.4941797f;
			m_s[56].m_uv[1].m_y = 0.0058203125f;
			m_s[57].m_tex = tex;
			m_s[57].m_uv[0].m_x = 0.5019141f;
			m_s[57].m_uv[0].m_y = 0.49808595f;
			m_s[57].m_uv[1].m_x = 0.99417967f;
			m_s[57].m_uv[1].m_y = 0.0058203125f;
		}
		if ((mask & 4) != 0) {
			tex = g_renderer->LoadTexture("Game Data\\HUD\\Text box faces\\face frame 03.tga", 0, -1, 1, 1);
			m_s[58].m_tex = tex;
			m_s[58].m_uv[0].m_x = 0.0019140625f;
			m_s[58].m_uv[0].m_y = 0.9980859f;
			m_s[58].m_uv[1].m_x = 0.4941797f;
			m_s[58].m_uv[1].m_y = 0.50582033f;
			m_s[59].m_tex = tex;
			m_s[59].m_uv[0].m_x = 0.5019141f;
			m_s[59].m_uv[0].m_y = 0.9980859f;
			m_s[59].m_uv[1].m_x = 0.99417967f;
			m_s[59].m_uv[1].m_y = 0.50582033f;
			m_s[60].m_tex = tex;
			m_s[60].m_uv[0].m_x = 0.0019140625f;
			m_s[60].m_uv[0].m_y = 0.49808595f;
			m_s[60].m_uv[1].m_x = 0.4941797f;
			m_s[60].m_uv[1].m_y = 0.0058203125f;
			m_s[61].m_tex = tex;
			m_s[61].m_uv[0].m_x = 0.5019141f;
			m_s[61].m_uv[0].m_y = 0.49808595f;
			m_s[61].m_uv[1].m_x = 0.99417967f;
			m_s[61].m_uv[1].m_y = 0.0058203125f;
		}
		if ((mask & 8) != 0) {
			tex = g_renderer->LoadTexture("Game Data\\HUD\\Text box faces\\face frame 04.tga", 0, -1, 1, 1);
			m_s[62].m_tex = tex;
			m_s[62].m_uv[0].m_x = 0.0019140625f;
			m_s[62].m_uv[0].m_y = 0.9980859f;
			m_s[62].m_uv[1].m_x = 0.4941797f;
			m_s[62].m_uv[1].m_y = 0.50582033f;
			m_s[63].m_tex = tex;
			m_s[63].m_uv[0].m_x = 0.5019141f;
			m_s[63].m_uv[0].m_y = 0.9980859f;
			m_s[63].m_uv[1].m_x = 0.99417967f;
			m_s[63].m_uv[1].m_y = 0.50582033f;
			m_s[64].m_tex = tex;
			m_s[64].m_uv[0].m_x = 0.0019140625f;
			m_s[64].m_uv[0].m_y = 0.49808595f;
			m_s[64].m_uv[1].m_x = 0.4941797f;
			m_s[64].m_uv[1].m_y = 0.0058203125f;
			m_s[65].m_tex = tex;
			m_s[65].m_uv[0].m_x = 0.5019141f;
			m_s[65].m_uv[0].m_y = 0.49808595f;
			m_s[65].m_uv[1].m_x = 0.99417967f;
			m_s[65].m_uv[1].m_y = 0.0058203125f;
		}
		if ((mask & 0x10) != 0) {
			tex = g_renderer->LoadTexture("Game Data\\HUD\\Text box faces\\face frame 05.tga", 0, -1, 1, 1);
			m_s[66].m_tex = tex;
			m_s[66].m_uv[0].m_x = 0.0019140625f;
			m_s[66].m_uv[0].m_y = 0.9980859f;
			m_s[66].m_uv[1].m_x = 0.4941797f;
			m_s[66].m_uv[1].m_y = 0.50582033f;
			m_s[67].m_tex = tex;
			m_s[67].m_uv[0].m_x = 0.5019141f;
			m_s[67].m_uv[0].m_y = 0.9980859f;
			m_s[67].m_uv[1].m_x = 0.99417967f;
			m_s[67].m_uv[1].m_y = 0.50582033f;
			m_s[68].m_tex = tex;
			m_s[68].m_uv[0].m_x = 0.0019140625f;
			m_s[68].m_uv[0].m_y = 0.49808595f;
			m_s[68].m_uv[1].m_x = 0.4941797f;
			m_s[68].m_uv[1].m_y = 0.0058203125f;
			m_s[69].m_tex = tex;
			m_s[69].m_uv[0].m_x = 0.5019141f;
			m_s[69].m_uv[0].m_y = 0.49808595f;
			m_s[69].m_uv[1].m_x = 0.99417967f;
			m_s[69].m_uv[1].m_y = 0.0058203125f;
		}
		if ((mask & 0x20) != 0) {
			tex = g_renderer->LoadTexture("Game Data\\HUD\\Text box faces\\face frame 06.tga", 0, -1, 1, 1);
			m_s[70].m_tex = tex;
			m_s[70].m_uv[0].m_x = 0.0019140625f;
			m_s[70].m_uv[0].m_y = 0.9980859f;
			m_s[70].m_uv[1].m_x = 0.4941797f;
			m_s[70].m_uv[1].m_y = 0.50582033f;
			m_s[71].m_tex = tex;
			m_s[71].m_uv[0].m_x = 0.5019141f;
			m_s[71].m_uv[0].m_y = 0.9980859f;
			m_s[71].m_uv[1].m_x = 0.99417967f;
			m_s[71].m_uv[1].m_y = 0.50582033f;
			m_s[72].m_tex = tex;
			m_s[72].m_uv[0].m_x = 0.0019140625f;
			m_s[72].m_uv[0].m_y = 0.49808595f;
			m_s[72].m_uv[1].m_x = 0.4941797f;
			m_s[72].m_uv[1].m_y = 0.0058203125f;
			m_s[73].m_tex = tex;
			m_s[73].m_uv[0].m_x = 0.5019141f;
			m_s[73].m_uv[0].m_y = 0.49808595f;
			m_s[73].m_uv[1].m_x = 0.99417967f;
			m_s[73].m_uv[1].m_y = 0.0058203125f;
		}
		if ((mask & 0x40) != 0) {
			tex = g_renderer->LoadTexture("Game Data\\HUD\\Text box faces\\face frame 07.tga", 0, -1, 1, 1);
			m_s[74].m_tex = tex;
			m_s[74].m_uv[0].m_x = 0.0019140625f;
			m_s[74].m_uv[0].m_y = 0.9980859f;
			m_s[74].m_uv[1].m_x = 0.4941797f;
			m_s[74].m_uv[1].m_y = 0.50582033f;
			m_s[75].m_tex = tex;
			m_s[75].m_uv[0].m_x = 0.5019141f;
			m_s[75].m_uv[0].m_y = 0.9980859f;
			m_s[75].m_uv[1].m_x = 0.99417967f;
			m_s[75].m_uv[1].m_y = 0.50582033f;
			m_s[76].m_tex = tex;
			m_s[76].m_uv[0].m_x = 0.0019140625f;
			m_s[76].m_uv[0].m_y = 0.49808595f;
			m_s[76].m_uv[1].m_x = 0.4941797f;
			m_s[76].m_uv[1].m_y = 0.0058203125f;
			m_s[77].m_tex = tex;
			m_s[77].m_uv[0].m_x = 0.5019141f;
			m_s[77].m_uv[0].m_y = 0.49808595f;
			m_s[77].m_uv[1].m_x = 0.99417967f;
			m_s[77].m_uv[1].m_y = 0.0058203125f;
		}
		if ((mask & 0x80) != 0) {
			tex = g_renderer->LoadTexture("Game Data\\HUD\\Text box faces\\face frame 08.tga", 0, -1, 1, 1);
			m_s[78].m_tex = tex;
			m_s[78].m_uv[0].m_x = 0.0019140625f;
			m_s[78].m_uv[0].m_y = 0.9980859f;
			m_s[78].m_uv[1].m_x = 0.4941797f;
			m_s[78].m_uv[1].m_y = 0.50582033f;
			m_s[79].m_tex = tex;
			m_s[79].m_uv[0].m_x = 0.5019141f;
			m_s[79].m_uv[0].m_y = 0.9980859f;
			m_s[79].m_uv[1].m_x = 0.99417967f;
			m_s[79].m_uv[1].m_y = 0.50582033f;
			m_s[80].m_tex = tex;
			m_s[80].m_uv[0].m_x = 0.0019140625f;
			m_s[80].m_uv[0].m_y = 0.49808595f;
			m_s[80].m_uv[1].m_x = 0.4941797f;
			m_s[80].m_uv[1].m_y = 0.0058203125f;
			m_s[81].m_tex = tex;
			m_s[81].m_uv[0].m_x = 0.5019141f;
			m_s[81].m_uv[0].m_y = 0.49808595f;
			m_s[81].m_uv[1].m_x = 0.99417967f;
			m_s[81].m_uv[1].m_y = 0.0058203125f;
		}
		if ((mask & 0x100) != 0) {
			tex = g_renderer->LoadTexture("Game Data\\HUD\\Text box faces\\face frame 09.tga", 0, -1, 1, 1);
			m_s[82].m_tex = tex;
			m_s[82].m_uv[0].m_x = 0.0019140625f;
			m_s[82].m_uv[0].m_y = 0.9980859f;
			m_s[82].m_uv[1].m_x = 0.4941797f;
			m_s[82].m_uv[1].m_y = 0.50582033f;
			m_s[83].m_tex = tex;
			m_s[83].m_uv[0].m_x = 0.5019141f;
			m_s[83].m_uv[0].m_y = 0.9980859f;
			m_s[83].m_uv[1].m_x = 0.99417967f;
			m_s[83].m_uv[1].m_y = 0.50582033f;
			m_s[84].m_tex = tex;
			m_s[84].m_uv[0].m_x = 0.0019140625f;
			m_s[84].m_uv[0].m_y = 0.49808595f;
			m_s[84].m_uv[1].m_x = 0.4941797f;
			m_s[84].m_uv[1].m_y = 0.0058203125f;
			m_s[85].m_tex = tex;
			m_s[85].m_uv[0].m_x = 0.5019141f;
			m_s[85].m_uv[0].m_y = 0.49808595f;
			m_s[85].m_uv[1].m_x = 0.99417967f;
			m_s[85].m_uv[1].m_y = 0.0058203125f;
		}
		if ((mask & 0x200) != 0) {
			tex = g_renderer->LoadTexture("Game Data\\HUD\\Text box faces\\face frame 10.tga", 0, -1, 1, 1);
			m_s[86].m_tex = tex;
			m_s[86].m_uv[0].m_x = 0.0019140625f;
			m_s[86].m_uv[0].m_y = 0.9980859f;
			m_s[86].m_uv[1].m_x = 0.4941797f;
			m_s[86].m_uv[1].m_y = 0.50582033f;
			m_s[87].m_tex = tex;
			m_s[87].m_uv[0].m_x = 0.5019141f;
			m_s[87].m_uv[0].m_y = 0.9980859f;
			m_s[87].m_uv[1].m_x = 0.99417967f;
			m_s[87].m_uv[1].m_y = 0.50582033f;
			m_s[88].m_tex = tex;
			FUN_00434d90(0,0x80,0x7f,0xff,0x58, (1.0f / 256.0f), (1.0f / 256.0f));
			m_s[89].m_tex = tex;
			FUN_00434d90(0x80,0x80,0xff,0xff,0x59, (1.0f / 256.0f), (1.0f / 256.0f));
		}
		if ((mask & 0x400) != 0) {
			tex = g_renderer->LoadTexture("Game Data\\HUD\\Text box faces\\face frame 11.tga", 0, -1, 1, 1);
			m_s[90].m_tex = tex;
			FUN_00434d90(0,0,0x7f,0x7f,0x5a, (1.0f / 256.0f), (1.0f / 256.0f));
			m_s[91].m_tex = tex;
			FUN_00434d90(0x80,0,0xff,0x7f,0x5b, (1.0f / 256.0f), (1.0f / 256.0f));
			m_s[92].m_tex = tex;
			FUN_00434d90(0,0x80,0x7f,0xff,0x5c, (1.0f / 256.0f), (1.0f / 256.0f));
			m_s[93].m_tex = tex;
			FUN_00434d90(0x80,0x80,0xff,0xff,0x5d, (1.0f / 256.0f), (1.0f / 256.0f));
		}
		if ((mask & 0x800) != 0) {
			tex = g_renderer->LoadTexture("Game Data\\HUD\\Text box faces\\face frame 12.tga", 0, -1, 1, 1);
			m_s[94].m_tex = tex;
			FUN_00434d90(0,0,0x7f,0x7f,0x5e, (1.0f / 256.0f), (1.0f / 256.0f));
			m_s[81].m_tex = tex;
			FUN_00434d90(0x80,0,0xff,0x7f,0x51, (1.0f / 256.0f), (1.0f / 256.0f));
			m_s[95].m_tex = tex;
			FUN_00434d90(0,0x80,0x7f,0xff,0x5f, (1.0f / 256.0f), (1.0f / 256.0f));
			m_s[96].m_tex = tex;
			FUN_00434d90(0x80,0x80,0xff,0xff,0x60, (1.0f / 256.0f), (1.0f / 256.0f));
		}
		if ((mask & 0x1000) != 0) {
			tex = g_renderer->LoadTexture("Game Data\\HUD\\Text box faces\\face frame 13.tga", 0, -1, 1, 1);
			m_s[97].m_tex = tex;
			FUN_00434d90(0,0,0x7f,0x7f,0x61, (1.0f / 256.0f), (1.0f / 256.0f));
			m_s[98].m_tex = tex;
			FUN_00434d90(0x80,0,0xff,0x7f,0x62, (1.0f / 256.0f), (1.0f / 256.0f));
			m_s[99].m_tex = tex;
			FUN_00434d90(0,0x80,0x7f,0xff,99, (1.0f / 256.0f), (1.0f / 256.0f));
		}
	}
}


// FUNCTION: LEGORACERS2 0x435870
void cOverlayTextureManager::FUN_00435870(int p_mask)
{
	if (m_flags & 4) {
		m_flags &= 0xfffffffb;
		unsigned int mask = FUN_00434e70(p_mask);
		int n = 13;
		int i;
		do {
			i = n - 1;
			if (mask & (1 << i)) {
				int entry;
				switch (i) {
				case 12:
					entry = 0x61;
					break;
				case 11:
					entry = 0x5e;
					break;
				case 10:
					entry = 0x5a;
					break;
				case 9:
					entry = 0x56;
					break;
				case 8:
					entry = 0x52;
					break;
				case 7:
					entry = 0x4e;
					break;
				case 6:
					entry = 0x4a;
					break;
				case 5:
					entry = 0x46;
					break;
				case 4:
					entry = 0x42;
					break;
				case 3:
					entry = 0x3e;
					break;
				case 2:
					entry = 0x3a;
					break;
				case 1:
					entry = 0x36;
					break;
				case 0:
					entry = 0x32;
				}

				g_renderer->UnloadTexture(m_s[entry].m_tex, 1);
			}
		} while (0 < (n = i));
	}
}

// FUNCTION: LEGORACERS2 0x435970
void cOverlayTextureManager::FUN_00435970(char* p_out, int p_idx)
{
	// match-only: the named local is one front-end symbol, which moves 0x4360d0's G10 file-context tie
	// (notes/vc6_g10.md) from class c 91.07 to class d 95.97; same code here.
	int face = ((p_idx - 100) / 4) + 1;
	sprintf(p_out, "Game Data\\HUD\\Text box faces\\Player faces %d.tga", face);
}

// Which player face (entry 100 + n) goes with a position, from its offset to two fields of the character
// database (g_unk0x554494, chardb.h; the real class, not a local placeholder).
// FUNCTION: LEGORACERS2 0x4359a0
int cOverlayTextureManager::FUN_004359a0(int* p_pos)
{
	int table[8];
	table[0] = 7;
	cBodypartManager* db = g_unk0x554494;
	int x = (p_pos[0] - db->m_unk0x458) + 8;
	table[1] = 6;
	int y = (p_pos[1] - db->m_unk0x470) + 8;
	table[2] = 4;
	table[3] = 3;
	table[4] = 2;
	table[5] = 5;
	table[6] = 1;
	table[7] = 8;
	if (x < 0 || x >= 8) {
		x = 0;
	}

	if (y < 0 || y >= 8) {
		y = 0;
	}

	return y + 0x5c + table[x] * 8;
}

// FUNCTION: LEGORACERS2 0x435a30
void cOverlayTextureManager::FUN_00435a30(unsigned int p_idx)
{
	sFileName name;
	FUN_00435970(name.m_name, p_idx);
	int t = p_idx & 3;
	unsigned char x = (t & 1) * 0x80;
	unsigned char y = ((t >> 1) & 1) * 0x80;
	m_s[p_idx].m_tex = g_renderer->LoadTexture(name.m_name, 0, -1, 1, 1);
	m_s[p_idx].m_uv[0].m_x = ((float) x + 0.49f) * (1.0f / 256.0f);
	m_s[p_idx].m_uv[0].m_y = 1.0f - ((float) y + 0.49f) * (1.0f / 256.0f);
	m_s[p_idx].m_uv[1].m_x = ((float) (unsigned char) (x + 0x7f) - 0.49f) * (1.0f / 256.0f);
	m_s[p_idx].m_uv[1].m_y = 1.0f - ((float) (unsigned char) (y + 0x7f) - 0.49f) * (1.0f / 256.0f);
}

// FUNCTION: LEGORACERS2 0x435b40
void cOverlayTextureManager::FUN_00435b40(int* p_pos)
{
	if (p_pos) {
		if (m_slot[0] == -1 || m_slot[1] == -1) {
			unsigned int idx = FUN_004359a0(p_pos);
			if (m_slot[0] == -1) {
				m_slot[0] = idx;
				FUN_00435a30(idx);
			}
			else {
				m_slot[1] = idx;
				FUN_00435a30(idx);
			}
		}
	}
	else {
		if (!(m_flags & 8)) {
			m_flags |= 8;
			for (int i = 100; i <= 0xa3; i++) {
				FUN_00435a30(i);
			}
		}
	}
}

// FUNCTION: LEGORACERS2 0x435bc0
void cOverlayTextureManager::RemovePlayerFaceTextures(int* p_pos)
{
	if (p_pos) {
		if (m_slot[0] != -1) {
			for (int i = 1; i >= 0; i--) {
				if (m_slot[i] != -1) {
					g_renderer->UnloadTexture(m_s[m_slot[i]].m_tex, 1);
					m_slot[i] = -1;
				}
			}
		}
	}
	else {
		if (m_flags & 8) {
			m_flags &= 0xfffffff7;
			for (int i = 163; i >= 100; i--) {
				g_renderer->UnloadTexture(m_s[i].m_tex, 1);
			}
		}
	}
}

// FUNCTION: LEGORACERS2 0x435c40
void cOverlayTextureManager::LoadMenuTextures(int p_a)
{
	int tex;

	if (!(m_flags & 0x10)) {
		m_flags |= 0x10;
		tex = g_renderer->LoadTexture("Game Data\\HUD\\Pause menu system\\pa dial.tga", 0, -1, 1, 1);
		m_s[164].m_tex = tex;
		FUN_inline_SpriteUv(m_s, 164, 0.0f, 1.0f, 1.0f, 0.0f);
		tex = g_renderer->LoadTexture("Game Data\\HUD\\Pause menu system\\pa dial pointer.tga", 0, -1, 1, 1);
		m_s[165].m_tex = tex;
		FUN_inline_SpriteUv(m_s, 165, 0.0f, 1.0f, 1.0f, 0.0f);
		tex = g_renderer->LoadTexture("Game Data\\HUD\\Pause menu system\\pa dial low.tga", 0, -1, 1, 1);
		m_s[166].m_tex = tex;
		FUN_inline_SpriteUv(m_s, 166, 0.0f, 1.0f, 1.0f, 0.0f);
		tex = g_renderer->LoadTexture("Game Data\\HUD\\Pause menu system\\pa dial high.tga", 0, -1, 1, 1);
		m_s[167].m_tex = tex;
		FUN_inline_SpriteUv(m_s, 167, 0.0f, 1.0f, 1.0f, 0.0f);
		tex = g_renderer->LoadTexture("Game Data\\HUD\\Pause menu system\\pa adjust arrow left.tga", 0, -1, 1, 1);
		m_s[168].m_tex = tex;
		FUN_inline_SpriteUv(m_s, 168, 0.25765625f, 0.7892187f, 0.6954687f, 0.22640625f);
		tex = g_renderer->LoadTexture("Game Data\\HUD\\Pause menu system\\pa adjust arrow right.tga", 0, -1, 1, 1);
		m_s[169].m_tex = tex;
		FUN_inline_SpriteUv(m_s, 169, 0.27328125f, 0.7892187f, 0.7110937f, 0.22640625f);
		tex = g_renderer->LoadTexture("Game Data\\Frontend\\Frontend bits\\Misc\\sound icon.tga", 0, -1, 1, 1);
		m_s[170].m_tex = tex;
		FUN_inline_SpriteUv(m_s, 170, 0.0f, 1.0f, 1.0f, 0.0f);
		if (p_a == 0) {
			tex = g_renderer->LoadTexture("Game Data\\Frontend\\Frontend bits\\Misc\\Slider Base.tga", 0, -1, 1, 1);
			m_s[171].m_tex = tex;
			FUN_inline_SpriteUv(m_s, 171, 0.00765625f, 0.9923437f, 0.28921875f, 0.02328125f);
			tex = g_renderer->LoadTexture("Game Data\\Frontend\\Frontend bits\\Misc\\Slider Base.tga", 0, -1, 1, 1);
			m_s[172].m_tex = tex;
			FUN_inline_SpriteUv(m_s, 172, 0.47640625f, 0.9923437f, 0.5079687f, 0.02328125f);
			tex = g_renderer->LoadTexture("Game Data\\Frontend\\Frontend bits\\Misc\\Slider Base.tga", 0, -1, 1, 1);
			m_s[173].m_tex = tex;
			FUN_inline_SpriteUv(m_s, 173, 0.6951563f, 0.9923437f, 0.9767187f, 0.02328125f);
			tex = g_renderer->LoadTexture("Game Data\\Frontend\\Frontend bits\\Misc\\Slider Inactive.tga", 0, -1, 1, 1);
			m_s[174].m_tex = tex;
			FUN_inline_SpriteUv(m_s, 174, 0.0f, 1.0f, 1.0f, 0.0f);
			tex = g_renderer->LoadTexture("Game Data\\Frontend\\Frontend bits\\Misc\\space bar.tga", 0, -1, 1, 1);
			m_s[175].m_tex = tex;
			FUN_inline_SpriteUv(m_s, 175, 0.0f, 1.0f, 1.0f, 0.0f);
			tex = g_renderer->LoadTexture("Game Data\\Frontend\\Ch Builder Bits\\backspace.tga", 0, -1, 1, 1);
			m_s[176].m_tex = tex;
			FUN_inline_SpriteUv(m_s, 176, 0.0f, 1.0f, 1.0f, 0.0f);
			tex = g_renderer->LoadTexture("Game Data\\Frontend\\Ch Builder bits\\tick.tga", 0, -1, 1, 1);
			m_s[177].m_tex = tex;
			FUN_inline_SpriteUv(m_s, 177, 0.0f, 1.0f, 1.0f, 0.0f);
			const char* lang;
			switch (gpGameData->m_language) {
			case 0:
				lang = "Danish";
				break;
			case 1:
				lang = "Dutch";
				break;
			default:
				lang = "English";
				break;
			case 4:
				lang = "French";
				break;
			case 5:
				lang = "German";
				break;
			case 6:
				lang = "Italian";
				break;
			case 7:
				lang = "Spanish";
				break;
			case 8:
				lang = "Swedish";
			}
			sFileName name;
			sprintf(name.m_name, "Game Data\\Frontend\\Frontend bits\\Misc\\Loading languages\\Loading word %s.tga", lang);
			tex = g_renderer->LoadTexture(name.m_name, 0, -1, 1, 1);
			m_s[178].m_tex = tex;
			FUN_inline_SpriteUv(m_s, 178, 0.0f, 1.0f, 1.0f, 0.0f);
		}
	}
}


// FUNCTION: LEGORACERS2 0x436070
void cOverlayTextureManager::FUN_00436070(int p_a)
{
	if (m_flags & 0x10) {
		m_flags &= 0xffffffef;
		if (p_a == 0) {
			for (int i = 178; i > 170; i--) {
				g_renderer->UnloadTexture(m_s[i].m_tex, 1);
			}
		}

		for (int j = 170; j > 163; j--) {
			g_renderer->UnloadTexture(m_s[j].m_tex, 1);
		}
	}
}

// FUNCTION: LEGORACERS2 0x4360d0
void cOverlayTextureManager::LoadMenuBoxTextures(int p_mode)
{
	int tex;

	if (!(m_flags & 0x20)) {
		m_flags |= 0x20;
		tex = g_renderer->LoadTexture("Game Data\\Frontend\\Frontend bits\\Menu Boxes\\Standard\\Menu Box Blue.tga", 0, -1, 1, 1);
		m_s[179].m_tex = tex;
		m_s[179].m_uv[0].m_x = 0.003828125f;
		m_s[179].m_uv[0].m_y = 0.9961719f;
		m_s[179].m_uv[1].m_x = 0.48835936f;
		m_s[180].m_tex = tex;
		m_s[180].m_uv[0].m_x = 0.5038281f;
		m_s[180].m_uv[0].m_y = 0.9961719f;
		m_s[179].m_uv[1].m_y = 0.5116406f;
		m_s[180].m_uv[1].m_x = 0.9883594f;
		m_s[180].m_uv[1].m_y = 0.5116406f;
		m_s[181].m_tex = tex;
		FUN_inline_SpriteUv(m_s, 181, 0.5038281f, 0.49617186f, 0.9883594f, 0.011640625f);
		m_s[182].m_tex = tex;
		FUN_inline_SpriteUv(m_s, 182, 0.003828125f, 0.49617186f, 0.48835936f, 0.011640625f);
		m_s[183].m_tex = tex;
		FUN_inline_SpriteUv(m_s, 183, 0.48820314f, 0.9961719f, 0.5039844f, 0.5116406f);
		m_s[184].m_tex = tex;
		FUN_inline_SpriteUv(m_s, 184, 0.5038281f, 0.5117969f, 0.9883594f, 0.49601564f);
		m_s[185].m_tex = tex;
		FUN_inline_SpriteUv(m_s, 185, 0.48820314f, 0.49617186f, 0.5039844f, 0.011640625f);
		m_s[186].m_tex = tex;
		FUN_inline_SpriteUv(m_s, 186, 0.003828125f, 0.5117969f, 0.48835936f, 0.49601564f);
		m_s[187].m_tex = tex;
		FUN_inline_SpriteUv(m_s, 187, 0.48820314f, 0.5117969f, 0.5039844f, 0.49601564f);
		if (p_mode == 1) {
			tex = g_renderer->LoadTexture("Game Data\\Frontend\\Frontend bits\\Menu Boxes\\Standard\\Menu Box Red.tga", 0, -1, 1, 1);
			m_s[188].m_tex = tex;
			m_s[188].m_uv[0].m_y = 0.9961719f;
			m_s[188].m_uv[1].m_x = 0.48835936f;
			m_s[188].m_uv[0].m_x = 0.003828125f;
			m_s[188].m_uv[1].m_y = 0.5116406f;
			m_s[189].m_tex = tex;
			FUN_inline_SpriteUv(m_s, 189, 0.5038281f, 0.9961719f, 0.9883594f, 0.5116406f);
			m_s[190].m_tex = tex;
			FUN_inline_SpriteUv(m_s, 190, 0.5038281f, 0.49617186f, 0.9883594f, 0.011640625f);
			m_s[191].m_tex = tex;
			FUN_inline_SpriteUv(m_s, 191, 0.003828125f, 0.49617186f, 0.48835936f, 0.011640625f);
			m_s[192].m_tex = tex;
			FUN_inline_SpriteUv(m_s, 192, 0.48820314f, 0.9961719f, 0.5039844f, 0.5116406f);
			m_s[193].m_tex = tex;
			FUN_inline_SpriteUv(m_s, 193, 0.5038281f, 0.5117969f, 0.9883594f, 0.49601564f);
			m_s[194].m_tex = tex;
			FUN_inline_SpriteUv(m_s, 194, 0.48820314f, 0.49617186f, 0.5039844f, 0.011640625f);
			m_s[195].m_tex = tex;
			FUN_inline_SpriteUv(m_s, 195, 0.003828125f, 0.5117969f, 0.48835936f, 0.49601564f);
			m_s[196].m_tex = tex;
			FUN_inline_SpriteUv(m_s, 196, 0.48820314f, 0.5117969f, 0.5039844f, 0.49601564f);
			tex = g_renderer->LoadTexture("Game Data\\Frontend\\Ch Builder Bits\\ch top left.tga", 0, -1, 1, 1);
			m_s[206].m_tex = tex;
			FUN_inline_SpriteUv(m_s, 206, 0.0f, 1.0f, 1.0f, 0.0f);
			tex = g_renderer->LoadTexture("Game Data\\Frontend\\Ch Builder Bits\\ch top right.tga", 0, -1, 1, 1);
			m_s[207].m_tex = tex;
			FUN_inline_SpriteUv(m_s, 207, 0.0f, 1.0f, 1.0f, 0.0f);
			tex = g_renderer->LoadTexture("Game Data\\Frontend\\Ch Builder Bits\\ch bottom right.tga", 0, -1, 1, 1);
			m_s[208].m_tex = tex;
			FUN_inline_SpriteUv(m_s, 208, 0.0f, 1.0f, 1.0f, 0.0f);
			tex = g_renderer->LoadTexture("Game Data\\Frontend\\Ch Builder Bits\\ch bottom left.tga", 0, -1, 1, 1);
			m_s[209].m_tex = tex;
			FUN_inline_SpriteUv(m_s, 209, 0.0f, 1.0f, 1.0f, 0.0f);
			tex = g_renderer->LoadTexture("Game Data\\Frontend\\Ch Builder Bits\\ch top mid.tga", 0, -1, 1, 1);
			m_s[210].m_tex = tex;
			FUN_inline_SpriteUv(m_s, 210, 0.0f, 1.0f, 1.0f, 0.0f);
			tex = g_renderer->LoadTexture("Game Data\\Frontend\\Ch Builder Bits\\ch right.tga", 0, -1, 1, 1);
			m_s[211].m_tex = tex;
			FUN_inline_SpriteUv(m_s, 211, 0.0f, 1.0f, 1.0f, 0.0f);
			tex = g_renderer->LoadTexture("Game Data\\Frontend\\Ch Builder Bits\\ch bottom mid.tga", 0, -1, 1, 1);
			m_s[212].m_tex = tex;
			FUN_inline_SpriteUv(m_s, 212, 0.0f, 1.0f, 1.0f, 0.0f);
			tex = g_renderer->LoadTexture("Game Data\\Frontend\\Ch Builder Bits\\ch left.tga", 0, -1, 1, 1);
			m_s[213].m_tex = tex;
			FUN_inline_SpriteUv(m_s, 213, 0.0f, 1.0f, 1.0f, 0.0f);
			tex = g_renderer->LoadTexture("Game Data\\Frontend\\Ch Builder Bits\\ch middle.tga", 0, -1, 1, 1);
			m_s[214].m_tex = tex;
			FUN_inline_SpriteUv(m_s, 214, 0.0f, 1.0f, 1.0f, 0.0f);
			tex = g_renderer->LoadTexture("Game Data\\Frontend\\Frontend bits\\Menu Boxes\\Tabs\\Blue Top left.tga", 0, -1, 1, 1);
			m_s[215].m_tex = tex;
			FUN_inline_SpriteUv(m_s, 215, 0.0f, 1.0f, 1.0f, 0.0f);
			tex = g_renderer->LoadTexture("Game Data\\Frontend\\Frontend bits\\Menu Boxes\\Tabs\\Blue Top right.tga", 0, -1, 1, 1);
			m_s[216].m_tex = tex;
			FUN_inline_SpriteUv(m_s, 216, 0.0f, 1.0f, 1.0f, 0.0f);
			tex = g_renderer->LoadTexture("Game Data\\Frontend\\Frontend bits\\Menu Boxes\\Tabs\\Blue Bottom right.tga", 0, -1, 1, 1);
			m_s[217].m_tex = tex;
			FUN_inline_SpriteUv(m_s, 217, 0.0f, 1.0f, 1.0f, 0.0f);
			tex = g_renderer->LoadTexture("Game Data\\Frontend\\Frontend bits\\Menu Boxes\\Tabs\\Blue Bottom left.tga", 0, -1, 1, 1);
			m_s[218].m_tex = tex;
			FUN_inline_SpriteUv(m_s, 218, 0.0f, 1.0f, 1.0f, 0.0f);
			tex = g_renderer->LoadTexture("Game Data\\Frontend\\Frontend bits\\Menu Boxes\\Tabs\\Blue Top.tga", 0, -1, 1, 1);
			m_s[219].m_tex = tex;
			FUN_inline_SpriteUv(m_s, 219, 0.0f, 1.0f, 1.0f, 0.0f);
			tex = g_renderer->LoadTexture("Game Data\\Frontend\\Frontend bits\\Menu Boxes\\Tabs\\Blue Right.tga", 0, -1, 1, 1);
			m_s[220].m_tex = tex;
			FUN_inline_SpriteUv(m_s, 220, 0.0f, 1.0f, 1.0f, 0.0f);
			tex = g_renderer->LoadTexture("Game Data\\Frontend\\Frontend bits\\Menu Boxes\\Tabs\\Blue Bottom.tga", 0, -1, 1, 1);
			m_s[221].m_tex = tex;
			FUN_inline_SpriteUv(m_s, 221, 0.0f, 1.0f, 1.0f, 0.0f);
			tex = g_renderer->LoadTexture("Game Data\\Frontend\\Frontend bits\\Menu Boxes\\Tabs\\Blue Left.tga", 0, -1, 1, 1);
			m_s[222].m_tex = tex;
			FUN_inline_SpriteUv(m_s, 222, 0.0f, 1.0f, 1.0f, 0.0f);
			tex = g_renderer->LoadTexture("Game Data\\Frontend\\Frontend bits\\Menu Boxes\\Tabs\\Blue Middle.tga", 0, -1, 1, 1);
			m_s[223].m_tex = tex;
			FUN_inline_SpriteUv(m_s, 223, 0.0f, 1.0f, 1.0f, 0.0f);
			tex = g_renderer->LoadTexture("Game Data\\Frontend\\Frontend bits\\Menu Boxes\\Tabs\\Red Top left.tga", 0, -1, 1, 1);
			m_s[224].m_tex = tex;
			FUN_inline_SpriteUv(m_s, 224, 0.0f, 1.0f, 1.0f, 0.0f);
			tex = g_renderer->LoadTexture("Game Data\\Frontend\\Frontend bits\\Menu Boxes\\Tabs\\Red Top right.tga", 0, -1, 1, 1);
			m_s[225].m_tex = tex;
			FUN_inline_SpriteUv(m_s, 225, 0.0f, 1.0f, 1.0f, 0.0f);
			tex = g_renderer->LoadTexture("Game Data\\Frontend\\Frontend bits\\Menu Boxes\\Tabs\\Red Bottom right.tga", 0, -1, 1, 1);
			m_s[226].m_tex = tex;
			FUN_inline_SpriteUv(m_s, 226, 0.0f, 1.0f, 1.0f, 0.0f);
			tex = g_renderer->LoadTexture("Game Data\\Frontend\\Frontend bits\\Menu Boxes\\Tabs\\Red Bottom left.tga", 0, -1, 1, 1);
			m_s[227].m_tex = tex;
			FUN_inline_SpriteUv(m_s, 227, 0.0f, 1.0f, 1.0f, 0.0f);
			tex = g_renderer->LoadTexture("Game Data\\Frontend\\Frontend bits\\Menu Boxes\\Tabs\\Red Top.tga", 0, -1, 1, 1);
			m_s[228].m_tex = tex;
			FUN_00434e00(0xe4);
			tex = g_renderer->LoadTexture("Game Data\\Frontend\\Frontend bits\\Menu Boxes\\Tabs\\Red Right.tga", 0, -1, 1, 1);
			m_s[229].m_tex = tex;
			FUN_00434e00(0xe5);
			tex = g_renderer->LoadTexture("Game Data\\Frontend\\Frontend bits\\Menu Boxes\\Tabs\\Red Bottom.tga", 0, -1, 1, 1);
			m_s[230].m_tex = tex;
			FUN_00434e00(0xe6);
			tex = g_renderer->LoadTexture("Game Data\\Frontend\\Frontend bits\\Menu Boxes\\Tabs\\Red Left.tga", 0, -1, 1, 1);
			m_s[231].m_tex = tex;
			FUN_00434e00(0xe7);
			tex = g_renderer->LoadTexture("Game Data\\Frontend\\Frontend bits\\Menu Boxes\\Tabs\\Red Middle.tga", 0, -1, 1, 1);
			m_s[232].m_tex = tex;
			FUN_00434e00(0xe8);
			return;
		}
		if (p_mode == 2) {
			tex = g_renderer->LoadTexture("Game Data\\Frontend\\Frontend bits\\Menu Boxes\\Pause\\Top left.tga", 0, -1, 1, 1);
			m_s[197].m_tex = tex;
			FUN_00434e00(0xc5);
			tex = g_renderer->LoadTexture("Game Data\\Frontend\\Frontend bits\\Menu Boxes\\Pause\\Top right.tga", 0, -1, 1, 1);
			m_s[198].m_tex = tex;
			FUN_00434e00(0xc6);
			tex = g_renderer->LoadTexture("Game Data\\Frontend\\Frontend bits\\Menu Boxes\\Pause\\Bottom right.tga", 0, -1, 1, 1);
			m_s[199].m_tex = tex;
			FUN_00434e00(199);
			tex = g_renderer->LoadTexture("Game Data\\Frontend\\Frontend bits\\Menu Boxes\\Pause\\Bottom left.tga", 0, -1, 1, 1);
			m_s[200].m_tex = tex;
			FUN_00434e00(200);
			tex = g_renderer->LoadTexture("Game Data\\Frontend\\Frontend bits\\Menu Boxes\\Pause\\Top.tga", 0, -1, 1, 1);
			m_s[201].m_tex = tex;
			FUN_00434e00(0xc9);
			tex = g_renderer->LoadTexture("Game Data\\Frontend\\Frontend bits\\Menu Boxes\\Pause\\Right.tga", 0, -1, 1, 1);
			m_s[202].m_tex = tex;
			FUN_00434e00(0xca);
			tex = g_renderer->LoadTexture("Game Data\\Frontend\\Frontend bits\\Menu Boxes\\Pause\\Bottom.tga", 0, -1, 1, 1);
			m_s[203].m_tex = tex;
			FUN_00434e00(0xcb);
			tex = g_renderer->LoadTexture("Game Data\\Frontend\\Frontend bits\\Menu Boxes\\Pause\\Left.tga", 0, -1, 1, 1);
			m_s[204].m_tex = tex;
			FUN_00434e00(0xcc);
			tex = g_renderer->LoadTexture("Game Data\\Frontend\\Frontend bits\\Menu Boxes\\Pause\\Middle.tga", 0, -1, 1, 1);
			m_s[205].m_tex = tex;
			FUN_00434e00(0xcd);
		}
	}
}


// FUNCTION: LEGORACERS2 0x436af0
void cOverlayTextureManager::RemoveMenuBoxTextures(int p_mode)
{
	if (!(m_flags & 0x20)) {
		return;
	}

	m_flags &= 0xffffffdf;
	if (p_mode == 1) {
			g_renderer->UnloadTexture(m_s[232].m_tex, 1);
			g_renderer->UnloadTexture(m_s[231].m_tex, 1);
			g_renderer->UnloadTexture(m_s[230].m_tex, 1);
			g_renderer->UnloadTexture(m_s[229].m_tex, 1);
			g_renderer->UnloadTexture(m_s[228].m_tex, 1);
			g_renderer->UnloadTexture(m_s[227].m_tex, 1);
			g_renderer->UnloadTexture(m_s[226].m_tex, 1);
			g_renderer->UnloadTexture(m_s[225].m_tex, 1);
			g_renderer->UnloadTexture(m_s[224].m_tex, 1);
			g_renderer->UnloadTexture(m_s[223].m_tex, 1);
			g_renderer->UnloadTexture(m_s[222].m_tex, 1);
			g_renderer->UnloadTexture(m_s[221].m_tex, 1);
			g_renderer->UnloadTexture(m_s[220].m_tex, 1);
			g_renderer->UnloadTexture(m_s[219].m_tex, 1);
			g_renderer->UnloadTexture(m_s[218].m_tex, 1);
			g_renderer->UnloadTexture(m_s[217].m_tex, 1);
			g_renderer->UnloadTexture(m_s[216].m_tex, 1);
			g_renderer->UnloadTexture(m_s[215].m_tex, 1);
			g_renderer->UnloadTexture(m_s[214].m_tex, 1);
			g_renderer->UnloadTexture(m_s[213].m_tex, 1);
			g_renderer->UnloadTexture(m_s[212].m_tex, 1);
			g_renderer->UnloadTexture(m_s[211].m_tex, 1);
			g_renderer->UnloadTexture(m_s[210].m_tex, 1);
			g_renderer->UnloadTexture(m_s[209].m_tex, 1);
			g_renderer->UnloadTexture(m_s[208].m_tex, 1);
			g_renderer->UnloadTexture(m_s[207].m_tex, 1);
			g_renderer->UnloadTexture(m_s[206].m_tex, 1);
		g_renderer->UnloadTexture(m_s[188].m_tex, 1);
	}
	else if (p_mode == 2) {
			g_renderer->UnloadTexture(m_s[205].m_tex, 1);
			g_renderer->UnloadTexture(m_s[204].m_tex, 1);
			g_renderer->UnloadTexture(m_s[203].m_tex, 1);
			g_renderer->UnloadTexture(m_s[202].m_tex, 1);
			g_renderer->UnloadTexture(m_s[201].m_tex, 1);
			g_renderer->UnloadTexture(m_s[200].m_tex, 1);
			g_renderer->UnloadTexture(m_s[199].m_tex, 1);
			g_renderer->UnloadTexture(m_s[198].m_tex, 1);
		g_renderer->UnloadTexture(m_s[197].m_tex, 1);
	}

	g_renderer->UnloadTexture(m_s[179].m_tex, 1);
}


// FUNCTION: LEGORACERS2 0x436e10
void cOverlayTextureManager::LoadSecondaryBackGroundTextures()
{
	if (!(m_flags & 0x40)) {
		m_flags |= 0x40;
		sFileName name;
		const char* colours[4] = {"Blue", "Red", "Yellow", "Orange"};
		for (int c = 0; c < 4; c++) {
			sprintf(name.m_name, "Game Data\\Frontend\\Background\\%s\\Back%s1.tga", "PC", colours[c]);
			int len = strlen(name.m_name);
			for (int i = 0; i < 4; i++) {
				name.m_name[len - 5] = (char) i + '1';
				m_s[233 + c * 4 + i].m_tex = g_renderer->LoadTexture(name.m_name, 0, -1, 1, 1);
				m_s[233 + c * 4 + i].m_uv[0].m_x = 0.0f;
				m_s[233 + c * 4 + i].m_uv[0].m_y = 1.0f;
				m_s[233 + c * 4 + i].m_uv[1].m_x = 1.0f;
				m_s[233 + c * 4 + i].m_uv[1].m_y = 0.0f;
			}
		}
	}
}

// FUNCTION: LEGORACERS2 0x436f20
void cOverlayTextureManager::RemoveSecondaryBackGroundTextures()
{
	if (m_flags & 0x40) {
		m_flags &= 0xffffffbf;
		for (int i = 233; i < 249; i++) {
			g_renderer->UnloadTexture(m_s[i].m_tex, 1);
		}
	}
}

// FUNCTION: LEGORACERS2 0x436f50
void cOverlayTextureManager::LoadSecondaryCircularThingTextures()
{
	int tex;

	if (!(m_flags & 0x80)) {
		m_flags |= 0x80;
		tex = g_renderer->LoadTexture("Game Data\\Frontend\\Frontend bits\\Circular Thing\\circular thing.tga", 0, -1, 1, 1);
		m_s[249].m_tex = tex;
		FUN_inline_SpriteUv(m_s, 249, 0.0f, 1.0f, 1.0f, 0.0f);
		tex = g_renderer->LoadTexture("Game Data\\Frontend\\Frontend bits\\Circular Thing\\one player icon.tga", 0, -1, 1, 1);
		m_s[250].m_tex = tex;
		FUN_inline_SpriteUv(m_s, 250, 0.0f, 1.0f, 1.0f, 0.0f);
		tex = g_renderer->LoadTexture("Game Data\\Frontend\\Frontend bits\\Circular Thing\\two player icon.tga", 0, -1, 1, 1);
		m_s[251].m_tex = tex;
		FUN_inline_SpriteUv(m_s, 251, 0.0f, 1.0f, 1.0f, 0.0f);
		tex = g_renderer->LoadTexture("Game Data\\Frontend\\Frontend bits\\Circular Thing\\builder icon.tga", 0, -1, 1, 1);
		m_s[252].m_tex = tex;
		FUN_inline_SpriteUv(m_s, 252, 0.0f, 1.0f, 1.0f, 0.0f);
		tex = g_renderer->LoadTexture("Game Data\\Frontend\\Frontend bits\\Circular Thing\\options logo.tga", 0, -1, 1, 1);
		m_s[253].m_tex = tex;
		FUN_inline_SpriteUv(m_s, 253, 0.0f, 1.0f, 1.0f, 0.0f);
		tex = g_renderer->LoadTexture("Game Data\\Frontend\\Frontend bits\\Circular Thing\\load and save icon.tga", 0, -1, 1, 1);
		m_s[254].m_tex = tex;
		FUN_inline_SpriteUv(m_s, 254, 0.0f, 1.0f, 1.0f, 0.0f);
		tex = g_renderer->LoadTexture("Game Data\\Frontend\\Frontend bits\\Circular Thing\\Mode Icon Adventure.tga", 0, -1, 1, 1);
		m_s[255].m_tex = tex;
		FUN_inline_SpriteUv(m_s, 255, 0.0f, 1.0f, 1.0f, 0.0f);
		tex = g_renderer->LoadTexture("Game Data\\Frontend\\Frontend bits\\Circular Thing\\Mode Icon Arcade.tga", 0, -1, 1, 1);
		m_s[256].m_tex = tex;
		FUN_inline_SpriteUv(m_s, 256, 0.0f, 1.0f, 1.0f, 0.0f);
		tex = g_renderer->LoadTexture("Game Data\\Frontend\\Frontend bits\\Circular Thing\\Mode Icon Best Times.tga", 0, -1, 1, 1);
		m_s[257].m_tex = tex;
		FUN_inline_SpriteUv(m_s, 257, 0.0f, 1.0f, 1.0f, 0.0f);
		tex = g_renderer->LoadTexture("Game Data\\Frontend\\Frontend bits\\Circular Thing\\Mode Icon Time Attack.tga", 0, -1, 1, 1);
		m_s[258].m_tex = tex;
		FUN_inline_SpriteUv(m_s, 258, 0.0f, 1.0f, 1.0f, 0.0f);
		tex = g_renderer->LoadTexture("Game Data\\Frontend\\Frontend bits\\Circular Thing\\Mode Icon Bonus Games.tga", 0, -1, 1, 1);
		m_s[259].m_tex = tex;
		FUN_inline_SpriteUv(m_s, 259, 0.0f, 1.0f, 1.0f, 0.0f);
		tex = g_renderer->LoadTexture("Game Data\\Frontend\\Frontend bits\\Circular Thing\\Mode Icon Battle.tga", 0, -1, 1, 1);
		m_s[260].m_tex = tex;
		FUN_inline_SpriteUv(m_s, 260, 0.0f, 1.0f, 1.0f, 0.0f);
		tex = g_renderer->LoadTexture("Game Data\\Frontend\\Frontend bits\\Circular Thing\\Mode Icon League.tga", 0, -1, 1, 1);
		m_s[261].m_tex = tex;
		FUN_inline_SpriteUv(m_s, 261, 0.0f, 1.0f, 1.0f, 0.0f);
		tex = g_renderer->LoadTexture("Game Data\\Frontend\\Frontend bits\\Circular Thing\\World Icon Sandy Bay.tga", 0, -1, 1, 1);
		m_s[262].m_tex = tex;
		FUN_inline_SpriteUv(m_s, 262, 0.0f, 1.0f, 1.0f, 0.0f);
		tex = g_renderer->LoadTexture("Game Data\\Frontend\\Frontend bits\\Circular Thing\\World Icon Arctic.tga", 0, -1, 1, 1);
		m_s[263].m_tex = tex;
		FUN_inline_SpriteUv(m_s, 263, 0.0f, 1.0f, 1.0f, 0.0f);
		tex = g_renderer->LoadTexture("Game Data\\Frontend\\Frontend bits\\Circular Thing\\World Icon Adventurers.tga", 0, -1, 1, 1);
		m_s[264].m_tex = tex;
		FUN_inline_SpriteUv(m_s, 264, 0.0f, 1.0f, 1.0f, 0.0f);
		tex = g_renderer->LoadTexture("Game Data\\Frontend\\Frontend bits\\Circular Thing\\World Icon LOM.tga", 0, -1, 1, 1);
		m_s[265].m_tex = tex;
		FUN_inline_SpriteUv(m_s, 265, 0.0f, 1.0f, 1.0f, 0.0f);
		tex = g_renderer->LoadTexture("Game Data\\Frontend\\Frontend bits\\Circular Thing\\World Icon Xalax.tga", 0, -1, 1, 1);
		m_s[266].m_tex = tex;
		FUN_00434e00(0x10a);
		tex = g_renderer->LoadTexture("Game Data\\Frontend\\Frontend bits\\Circular Thing\\Exit Icon.tga", 0, -1, 1, 1);
		m_s[267].m_tex = tex;
		FUN_00434e00(0x10b);
	}
}


// FUNCTION: LEGORACERS2 0x437350
void cOverlayTextureManager::RemoveSecondaryCircularThingTextures()
{
	if (m_flags & 0x80) {
		m_flags &= 0xffffff7f;
		for (int i = 267; i > 248; i--) {
			g_renderer->UnloadTexture(m_s[i].m_tex, 1);
		}
	}
}

// FUNCTION: LEGORACERS2 0x437380
void cOverlayTextureManager::LoadMouseCursorTextures()
{
	int tex;

	if (!(m_flags & 0x100)) {
		m_flags |= 0x100;
		tex = g_renderer->LoadTexture("Game Data\\Frontend\\Frontend bits\\Misc\\Cursors.tga", 0, -1, 1, 1);
		m_s[268].m_tex = tex;
		FUN_inline_SpriteUv(m_s, 268, 0.07414062f, 0.9923437f, 0.45710936f, 0.02328125f);
		m_s[269].m_tex = tex;
		FUN_inline_SpriteUv(m_s, 269, 0.5663281f, 0.9923437f, 0.9492969f, 0.02328125f);
	}
}


// FUNCTION: LEGORACERS2 0x437400
void cOverlayTextureManager::FUN_00437400()
{
	if (m_flags & 0x100) {
		m_flags &= 0xfffffeff;
		g_renderer->UnloadTexture(m_s[269].m_tex, 1);
	}
}

// FUNCTION: LEGORACERS2 0x437430
void cOverlayTextureManager::LoadLoadingScreenTextures(int p_world)
{
	if (!(m_flags & 0x200)) {
		m_flags |= 0x200;
		sFileName name;

		const char* world;
		switch (p_world) {
		case 0:
			world = "Sandy bay";
			break;
		case 1:
			world = "Arctic";
			break;
		case 2:
			world = "Dino Valley";
			break;
		case 3:
			world = "Mars";
			break;
		case 4:
			world = "xalax";
			break;
		default:
			world = "Frontend";
		}

		sprintf(name.m_name, "Game Data\\Frontend\\Frontend bits\\Loading Screens\\Backgrounds\\%s\\Loading %s 01.tga", "PC", world);
		int len = strlen(name.m_name);
		for (int i = 0; i < 4; i++) {
			name.m_name[len - 5] = (char) i + '1';
			m_s[270 + i].m_tex = g_renderer->LoadTexture(name.m_name, 0, -1, 1, 1);
			FUN_inline_SpriteFull(&m_s[270 + i]);
		}

		sprintf(name.m_name, "Game Data\\Frontend\\Frontend bits\\Loading Screens\\Loading bar %s.tga", world);
		m_s[274].m_tex = g_renderer->LoadTexture(name.m_name, 0, -1, 1, 1);
		FUN_inline_SpriteUv(m_s, 274, 0.00765625f, 0.9923437f, 0.46109375f, 0.02328125f);
		m_s[275].m_tex = g_renderer->LoadTexture(name.m_name, 0, -1, 1, 1);
		FUN_inline_SpriteUv(m_s, 275, 0.49203125f, 0.9923437f, 0.49234375f, 0.02328125f);
		m_s[276].m_tex = g_renderer->LoadTexture(name.m_name, 0, -1, 1, 1);
		FUN_inline_SpriteUv(m_s, 276, 0.5232813f, 0.9923437f, 0.9767187f, 0.02328125f);

		const char* lang;
		switch (gpGameData->m_language) {
		case 0:
			lang = "Danish";
			break;
		case 1:
			lang = "Dutch";
			break;
		default:
			lang = "English";
			break;
		case 4:
			lang = "French";
			break;
		case 5:
			lang = "German";
			break;
		case 6:
			lang = "Italian";
			break;
		case 7:
			lang = "Spanish";
			break;
		case 8:
			lang = "Swedish";
		}
		sprintf(name.m_name, "Game Data\\Frontend\\Frontend bits\\Loading Screens\\Loading languages\\Loading word %s.tga", lang);
		m_s[277].m_tex = g_renderer->LoadTexture(name.m_name, 0, -1, 1, 1);
		FUN_inline_SpriteUv(m_s, 277, 0.0f, 1.0f, 1.0f, 0.0f);

		sprintf(name.m_name, "Game Data\\Frontend\\Frontend bits\\Loading Screens\\equaliser %s.tga", world);
		m_s[278].m_tex = g_renderer->LoadTexture(name.m_name, 0, -1, 1, 1);
		FUN_inline_SpriteUv(m_s, 278, 0.00765625f, 0.8985937f, 0.9767187f, 0.7264063f);
		m_s[279].m_tex = g_renderer->LoadTexture(name.m_name, 0, -1, 1, 1);
		FUN_inline_SpriteUv(m_s, 279, 0.00765625f, 0.7110937f, 0.9767187f, 0.6951563f);
	}
}


// FUNCTION: LEGORACERS2 0x437770
void cOverlayTextureManager::FUN_00437770(int p_unused)
{
	if (m_flags & 0x200) {
		m_flags &= 0xfffffdff;
		for (int i = 279; i > 269; i--) {
			g_renderer->UnloadTexture(m_s[i].m_tex, 1);
		}
	}
}
