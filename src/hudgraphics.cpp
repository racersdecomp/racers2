#include "speedconv.h"
#include "gamestatics.h"
#include "hudgraphics.h"

#include "gamemanager.h"
#include "maths.h"
#include "chardb.h"
#include "terrain.h"
#include "renderer.h"
#include "tipbox.h"

#include <stdio.h>
#include <string.h>

// UNIT-COUNT-PAD: 53 symbols; the file-context tie (G10) of LoadMenuBoxTextures 0x4360d0 (tools/header_pads.tsv).
// op126 (header batch 12-15): with the PS2 dead declarations SetEditorSleepAll / ResetBuffer / CopyOverlay /
// eGetSurfaceIndex (+6 here) the exact sizes are 25 and 31 (g10solve --system; full build 25 = 100.00, was 54).
// son104 (PS2-DECL batch, 65 PS2 method declarations): exact sizes become 22 and 28 (full build 22 = 100.00 on the merged tree).
// son112 (final batch re-solve after HDR-1..4 + D0 + son104): g10solve --system exact at D=0 and D=58 -> sizes 22 and 16; full build pad 16 = 100.00, no other row moves vs pad 22 (smallest exact kept).
// The real declarations are not identified.
// resolve-pads (g10solve --resolve-pads): was 16, exact D = 50,56
// resolve-pads (g10solve --resolve-pads): was 2, exact D = 2,60
// resolve-pads (g10solve --resolve-pads): was 4, exact D = 57,63
// resolve-pads (g10solve --resolve-pads): was 3, exact D = 54,60
// resolve-pads (g10solve --resolve-pads): was 57, exact D = 46,52
// resolve-pads (g10solve --resolve-pads): was 39, exact D = 14,20
// resolve-pads (g10solve --resolve-pads): was 53, exact D = 57,63
// resolve-pads (g10solve --resolve-pads): was 46, exact D = 45,51
// resolve-pads (g10solve --resolve-pads): was 27, exact D = 57,63
// resolve-pads (g10solve --resolve-pads): was 20, exact D = 11,17
// resolve-pads (g10solve --resolve-pads): was 31, exact D = 1,7
// resolve-pads (g10solve --resolve-pads): was 32, exact D = 15,21
// resolve-pads (g10solve --resolve-pads): was 47, exact D = 1,7
// resolve-pads (g10solve --resolve-pads): was 48, exact D = 9,15
// resolve-pads (g10solve --resolve-pads): was 57, exact D = 2,60
extern int g_tempHudPad0, g_tempHudPad1, g_tempHudPad2, g_tempHudPad3, g_tempHudPad4, g_tempHudPad5, g_tempHudPad6, g_tempHudPad7, g_tempHudPad8, g_tempHudPad9, g_tempHudPad10, g_tempHudPad11, g_tempHudPad12, g_tempHudPad13, g_tempHudPad14, g_tempHudPad15, g_tempHudPad16, g_tempHudPad17, g_tempHudPad18, g_tempHudPad19, g_tempHudPad20, g_tempHudPad21, g_tempHudPad22, g_tempHudPad23, g_tempHudPad24, g_tempHudPad25, g_tempHudPad26, g_tempHudPad27, g_tempHudPad28, g_tempHudPad29, g_tempHudPad30, g_tempHudPad31, g_tempHudPad32, g_tempHudPad33, g_tempHudPad34, g_tempHudPad35, g_tempHudPad36, g_tempHudPad37, g_tempHudPad38, g_tempHudPad39, g_tempHudPad40, g_tempHudPad41, g_tempHudPad42, g_tempHudPad43, g_tempHudPad44, g_tempHudPad45, g_tempHudPad46, g_tempHudPad47, g_tempHudPad48, g_tempHudPad49, g_tempHudPad50, g_tempHudPad51, g_tempHudPad52;

// Unit 0x4341a0 - 0x4377b0. 0x4341a0/0x4341b0 is maths.h's initialiser pair (not annotated); the
// thunks at 0x4341c0, 0x4341e0 and 0x434210 and the initialisers behind them build the globals
// below, in this order.

// The two divisors are defined after their uses so that the initialisers divide at run time.

// GLOBAL: LEGORACERS2 0x56be90
char EntireName[0x100];
// GLOBAL: LEGORACERS2 0x56bfb0
char MapName[0x20];

// Whole texture of one sprite through an element pointer: these stores are independent of each other (not in the
// alias class above), so the next call's pushes go first - 0x437430's loop and 0x4342a0's weapon icons.
inline void SetFullTexture(cTextureRect* p_sprite)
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
		TextureInfo[i].m_page = -1;
	}

	for (int j = 0; j < 2; j++) {
		m_slot[j] = -1;
	}
}

// FUNCTION: LEGORACERS2 0x4342a0
void cOverlayTextureManager::LoadHUDTextures(int p_owner)
{
	int tex;

	if (!(m_flags & 1)) {
		m_flags |= 1;
		tex = cRenderer::Instance()->LoadTexture("Game Data\\HUD\\HUD Graphics 1.tga", 0, -1, 1, 1);
		TextureInfo[0].m_page = tex;
		SetTextureUVs(0, 0.0019140625f, 0.9980859f, 0.27152345f, 0.7128516f);
		TextureInfo[1].m_page = tex;
		SetTextureUVs(1, 0.27535155f, 0.9980859f, 0.5449609f, 0.7128516f);
		TextureInfo[2].m_page = tex;
		SetTextureUVs(2, 0.0019140625f, 0.69730467f, 0.27933595f, 0.4198828f);
		TextureInfo[3].m_page = tex;
		SetTextureUVs(3, 0.28316405f, 0.7012109f, 0.5605859f, 0.42378905f);
		TextureInfo[4].m_page = tex;
		SetTextureUVs(4, 0.0019140625f, 0.4160547f, 0.2910547f, 0.12300781f);
		TextureInfo[5].m_page = tex;
		SetTextureUVs(5, 0.29878905f, 0.4160547f, 0.58792967f, 0.12691407f);
		TextureInfo[29].m_page = tex;
		SetTextureUVs(29, 0.10738281f, 0.07230469f, 0.14652343f, 0.03316406f);
		TextureInfo[21].m_page = tex;
		SetTextureUVs(21, 0.59175783f, 0.9980859f, 0.7793359f, 0.7987891f);
		TextureInfo[22].m_page = tex;
		SetTextureUVs(22, 0.7987891f, 0.99417967f, 0.98636717f, 0.79488283f);
		TextureInfo[23].m_page = tex;
		SetTextureUVs(23, 0.5800391f, 0.79105467f, 0.76761717f, 0.59175783f);
		TextureInfo[24].m_page = tex;
		SetTextureUVs(24, 0.7909766f, 0.7871484f, 0.97855467f, 0.5878516f);
		TextureInfo[25].m_page = tex;
		SetTextureUVs(25, 0.57613283f, 0.5762109f, 0.7637109f, 0.37691405f);
		TextureInfo[26].m_page = tex;
		SetTextureUVs(26, 0.80269533f, 0.5840234f, 0.9902734f, 0.38472655f);
		TextureInfo[27].m_page = tex;
		SetTextureUVs(27, 0.65425783f, 0.32621095f, 0.9668359f, 0.04097656f);
		tex = cRenderer::Instance()->LoadTexture("Game Data\\Fonts\\numbers1.tga", 0, -1, 1, 1);
		TextureInfo[31].m_page = tex;
		SetTextureUVs(31, 0.017539062f, 0.8985937f, 0.23246093f, 0.13265625f);
		tex = cRenderer::Instance()->LoadTexture("Game Data\\Fonts\\numbers1.tga", 0, -1, 1, 1);
		TextureInfo[32].m_page = tex;
		SetTextureUVs(32, 0.25972655f, 0.8985937f, 0.47464845f, 0.13265625f);
		tex = cRenderer::Instance()->LoadTexture("Game Data\\Fonts\\numbers1.tga", 0, -1, 1, 1);
		TextureInfo[33].m_page = tex;
		SetTextureUVs(33, 0.48628905f, 0.8985937f, 0.7012109f, 0.13265625f);
		tex = cRenderer::Instance()->LoadTexture("Game Data\\Fonts\\numbers1.tga", 0, -1, 1, 1);
		TextureInfo[34].m_page = tex;
		SetTextureUVs(34, 0.7206641f, 0.8985937f, 0.9355859f, 0.13265625f);
		tex = cRenderer::Instance()->LoadTexture("Game Data\\Fonts\\numbers2.tga", 0, -1, 1, 1);
		TextureInfo[35].m_page = tex;
		SetTextureUVs(35, 0.03316406f, 0.8985937f, 0.25589845f, 0.16390625f);
		tex = cRenderer::Instance()->LoadTexture("Game Data\\Fonts\\numbers2.tga", 0, -1, 1, 1);
		TextureInfo[36].m_page = tex;
		SetTextureUVs(36, 0.27535155f, 0.8985937f, 0.49027345f, 0.13265625f);
		tex = cRenderer::Instance()->LoadTexture("Game Data\\Fonts\\numbers2.tga", 0, -1, 1, 1);
		TextureInfo[37].m_page = tex;
		SetTextureUVs(37, 0.50582033f, 0.8985937f, 0.72074217f, 0.13265625f);
		tex = cRenderer::Instance()->LoadTexture("Game Data\\Fonts\\numbers2.tga", 0, -1, 1, 1);
		TextureInfo[38].m_page = tex;
		SetTextureUVs(38, 0.7441016f, 0.8985937f, 0.9590234f, 0.13265625f);
		tex = cRenderer::Instance()->LoadTexture("Game Data\\Fonts\\numbers3.tga", 0, -1, 1, 1);
		TextureInfo[39].m_page = tex;
		SetTextureUVs(39, 0.042890623f, 0.8985937f, 0.47273436f, 0.13265625f);
		tex = cRenderer::Instance()->LoadTexture("Game Data\\Fonts\\numbers3.tga", 0, -1, 1, 1);
		TextureInfo[30].m_page = tex;
		SetTextureUVs(30, 0.5194531f, 0.8985937f, 0.9492969f, 0.13265625f);
		tex = cRenderer::Instance()->LoadTexture("Game Data\\HUD\\Pause menu system\\pa gold brick icon.tga", 0, -1, 1, 1);
		TextureInfo[6].m_page = tex;
		SetFullTexture(&TextureInfo[6]);
		tex = cRenderer::Instance()->LoadTexture("Game Data\\HUD\\Weapon icon targas\\no weapon.tga", 0, -1, 1, 1);
		TextureInfo[7].m_page = tex;
		SetFullTexture(&TextureInfo[7]);
		tex = cRenderer::Instance()->LoadTexture("Game Data\\HUD\\Weapon icon targas\\nemesis.tga", 0, -1, 1, 1);
		TextureInfo[8].m_page = tex;
		SetFullTexture(&TextureInfo[8]);
		tex = cRenderer::Instance()->LoadTexture("Game Data\\HUD\\Weapon icon targas\\shockwave.tga", 0, -1, 1, 1);
		TextureInfo[9].m_page = tex;
		SetFullTexture(&TextureInfo[9]);
		tex = cRenderer::Instance()->LoadTexture("Game Data\\HUD\\Weapon icon targas\\bloodhound.tga", 0, -1, 1, 1);
		TextureInfo[10].m_page = tex;
		SetFullTexture(&TextureInfo[10]);
		tex = cRenderer::Instance()->LoadTexture("Game Data\\HUD\\Weapon icon targas\\corkscrew.tga", 0, -1, 1, 1);
		TextureInfo[11].m_page = tex;
		SetFullTexture(&TextureInfo[11]);
		tex = cRenderer::Instance()->LoadTexture("Game Data\\HUD\\Weapon icon targas\\slizer disc.tga", 0, -1, 1, 1);
		TextureInfo[12].m_page = tex;
		SetFullTexture(&TextureInfo[12]);
		tex = cRenderer::Instance()->LoadTexture("Game Data\\HUD\\Weapon icon targas\\thunderball.tga", 0, -1, 1, 1);
		TextureInfo[13].m_page = tex;
		SetFullTexture(&TextureInfo[13]);
		tex = cRenderer::Instance()->LoadTexture("Game Data\\HUD\\Weapon icon targas\\stealth.tga", 0, -1, 1, 1);
		TextureInfo[14].m_page = tex;
		SetFullTexture(&TextureInfo[14]);
		tex = cRenderer::Instance()->LoadTexture("Game Data\\HUD\\Weapon icon targas\\timer 01.tga", 0, -1, 1, 1);
		TextureInfo[15].m_page = tex;
		SetFullTexture(&TextureInfo[15]);
		tex = cRenderer::Instance()->LoadTexture("Game Data\\HUD\\Weapon icon targas\\timer 02.tga", 0, -1, 1, 1);
		TextureInfo[16].m_page = tex;
		SetFullTexture(&TextureInfo[16]);
		tex = cRenderer::Instance()->LoadTexture("Game Data\\HUD\\Weapon icon targas\\timer 03.tga", 0, -1, 1, 1);
		TextureInfo[17].m_page = tex;
		TextureInfo[17].FUN_00434b00();
		tex = cRenderer::Instance()->LoadTexture("Game Data\\HUD\\Weapon icon targas\\timer 04.tga", 0, -1, 1, 1);
		TextureInfo[18].m_page = tex;
		TextureInfo[18].FUN_00434b00();
		tex = cRenderer::Instance()->LoadTexture("Game Data\\HUD\\Weapon icon targas\\timer 05.tga", 0, -1, 1, 1);
		TextureInfo[19].m_page = tex;
		TextureInfo[19].FUN_00434b00();
		tex = cRenderer::Instance()->LoadTexture("Game Data\\HUD\\Weapon icon targas\\timer 06.tga", 0, -1, 1, 1);
		TextureInfo[20].m_page = tex;
		TextureInfo[20].FUN_00434b00();

		if (gpRaceData->m_raceType != tRaceTypeBattle) {
			const char* name;
			switch (gpRaceData->m_worldID) {
			case tWorldArctic:
				name = "arctic";
				break;
			case tWorldDino:
				name = "adventure";
				break;
			case tWorldMars:
				name = "mars";
				break;
			case tWorldXalax:
				name = "carcraze";
				break;
			default:
				name = "sandy";
			}

			strcpy(MapName, name);
			sprintf(EntireName, "Game Data\\HUD\\Maps\\%s%d.tga", MapName, gpRaceData->m_trackID);
		}
		else {
			sprintf(EntireName, "Game Data\\HUD\\Bonus Games\\Map.tga");
		}

		tex = cRenderer::Instance()->LoadTexture(EntireName, 0, -1, 1, 1);
		TextureInfo[28].m_page = tex;
		TextureInfo[28].FUN_00434b00();
	}
}

// FUNCTION: LEGORACERS2 0x434b00
void cTextureRect::FUN_00434b00()
{
	m_uv[0].m_x = 0.0f;
	m_uv[0].m_y = 1.0f;
	m_uv[1].m_x = 1.0f;
	m_uv[1].m_y = 0.0f;
}

// FUNCTION: LEGORACERS2 0x434b20
void cOverlayTextureManager::RemoveHUDTextures(int p_owner)
{
	if (m_flags & 1) {
		m_flags &= 0xfffffffe;
		cRenderer::Instance()->UnloadTexture(TextureInfo[0].m_page, 1);
		for (int i = 39; i >= 30; i--) {
			cRenderer::Instance()->UnloadTexture(TextureInfo[i].m_page, 1);
		}

		cRenderer::Instance()->UnloadTexture(TextureInfo[6].m_page, 1);
		for (int j = 7; j < 21; j++) {
			cRenderer::Instance()->UnloadTexture(TextureInfo[j].m_page, 1);
		}

		cRenderer::Instance()->UnloadTexture(TextureInfo[28].m_page, 1);
	}
}

// FUNCTION: LEGORACERS2 0x434bc0
void cOverlayTextureManager::LoadTextBoxTextures()
{
	int tex;

	if (!(m_flags & 2)) {
		m_flags |= 2;
		tex = cRenderer::Instance()->LoadTexture("Game Data\\HUD\\Text Box\\text box.tga", 0, -1, 1, 1);
		TextureInfo[40].m_page = tex;
		SetTextureUVs(40, 0.08578125f, 0.9142187f, 0.41421875f, 0.5857813f);
		TextureInfo[41].m_page = tex;
		SetTextureUVs(41, 0.5701563f, 0.9142187f, 0.8985937f, 0.5857813f);
		TextureInfo[42].m_page = tex;
		SetTextureUVs(42, 0.5701563f, 0.42984375f, 0.8985937f, 0.10140625f);
		TextureInfo[43].m_page = tex;
		SetTextureUVs(43, 0.08578125f, 0.42984375f, 0.41421875f, 0.10140625f);
		TextureInfo[44].m_page = tex;
		SetTextureUVs(44, 0.47640625f, 0.9142187f, 0.5079687f, 0.5857813f);
		TextureInfo[45].m_page = tex;
		SetTextureUVs(45, 0.5701563f, 0.5235937f, 0.8985937f, 0.49203125f);
		TextureInfo[46].m_page = tex;
		SetTextureUVs(46, 0.47640625f, 0.42984375f, 0.5079687f, 0.10140625f);
		TextureInfo[47].m_page = tex;
		FUN_00434d90(5,0x1e,0x1b,0x21,0x2f, (1.0f / 64.0f), (1.0f / 64.0f));
		TextureInfo[48].m_page = tex;
		FUN_00434d90(0x15,0x15,0x2a,0x2a,0x30, (1.0f / 64.0f), (1.0f / 64.0f));
		tex = cRenderer::Instance()->LoadTexture("Game Data\\HUD\\Text Box\\text box arrow.tga", 0, -1, 1, 1);
		TextureInfo[49].m_page = tex;
		GetWorldCharacterFaceMask(0x31);
	}
}

// FUNCTION: LEGORACERS2 0x434d90
void cOverlayTextureManager::FUN_00434d90(int p_x0, int p_y0, int p_x1, int p_y1, int p_idx, float p_sx, float p_sy)
{
	TextureInfo[p_idx].m_uv[0].m_x = ((float) p_x0 + 0.49f) * p_sx;
	TextureInfo[p_idx].m_uv[0].m_y = 1.0f - ((float) p_y0 + 0.49f) * p_sy;
	TextureInfo[p_idx].m_uv[1].m_x = ((float) p_x1 - 0.49f) * p_sx;
	TextureInfo[p_idx].m_uv[1].m_y = 1.0f - ((float) p_y1 - 0.49f) * p_sy;
}

// FUNCTION: LEGORACERS2 0x434e00
void cOverlayTextureManager::GetWorldCharacterFaceMask(int p_idx)
{
	TextureInfo[p_idx].m_uv[0].m_x = 0.0f;
	TextureInfo[p_idx].m_uv[0].m_y = 1.0f;
	TextureInfo[p_idx].m_uv[1].m_x = 1.0f;
	TextureInfo[p_idx].m_uv[1].m_y = 0.0f;
}

// FUNCTION: LEGORACERS2 0x434e30
void cOverlayTextureManager::RemoveTextBoxTextures()
{
	if (m_flags & 2) {
		m_flags &= 0xfffffffd;
		cRenderer::Instance()->UnloadTexture(TextureInfo[40].m_page, 1);
		cRenderer::Instance()->UnloadTexture(TextureInfo[49].m_page, 1);
	}
}

// The set of face groups used by a world's characters, one bit each.
// FUNCTION: LEGORACERS2 0x434e70
unsigned int cOverlayTextureManager::LoadPlayerFace(int p_world)
{
	switch (p_world) {
	case tWorldSandyBay:
		return 0xfc;
	case tWorldArctic:
		return 0x380;
	case tWorldDino:
		return 0x1083;
	case tWorldMars:
		return 0x1c00;
	case tWorldXalax:
		return 0xa0a;
	default:
		return 0x90;
	}
}

// The sprite uvs go through SetTextureUVs (one alias class: stores stay in source order, rule Q10).

// FUNCTION: LEGORACERS2 0x434ed0
void cOverlayTextureManager::LoadCharacterFaceTextures(int p_mask)
{
	int tex;
	unsigned int mask;
	cRenderer* r;

	if (!(m_flags & 4)) {
		m_flags |= 4;
		mask = LoadPlayerFace(p_mask);
		if ((mask & 1) != 0) {
			r = cRenderer::Instance();
			tex = r->LoadTexture("Game Data\\HUD\\Text box faces\\face frame 01.tga", 0, -1, 1, 1);
			TextureInfo[50].m_page = tex;
			SetTextureUVs(50, 0.0019140625f, 0.9980859f, 0.4941797f, 0.50582033f);
			TextureInfo[51].m_page = tex;
			SetTextureUVs(51, 0.5019141f, 0.9980859f, 0.99417967f, 0.50582033f);
			TextureInfo[52].m_page = tex;
			SetTextureUVs(52, 0.0019140625f, 0.49808595f, 0.4941797f, 0.0058203125f);
			TextureInfo[53].m_page = tex;
			SetTextureUVs(53, 0.5019141f, 0.49808595f, 0.99417967f, 0.0058203125f);
		}
		if ((mask & 2) != 0) {
			r = cRenderer::Instance();
			tex = r->LoadTexture("Game Data\\HUD\\Text box faces\\face frame 02.tga", 0, -1, 1, 1);
			TextureInfo[54].m_page = tex;
			SetTextureUVs(54, 0.0019140625f, 0.9980859f, 0.4941797f, 0.50582033f);
			TextureInfo[55].m_page = tex;
			SetTextureUVs(55, 0.5019141f, 0.9980859f, 0.99417967f, 0.50582033f);
			TextureInfo[56].m_page = tex;
			SetTextureUVs(56, 0.0019140625f, 0.49808595f, 0.4941797f, 0.0058203125f);
			TextureInfo[57].m_page = tex;
			SetTextureUVs(57, 0.5019141f, 0.49808595f, 0.99417967f, 0.0058203125f);
		}
		if ((mask & 4) != 0) {
			r = cRenderer::Instance();
			tex = r->LoadTexture("Game Data\\HUD\\Text box faces\\face frame 03.tga", 0, -1, 1, 1);
			TextureInfo[58].m_page = tex;
			SetTextureUVs(58, 0.0019140625f, 0.9980859f, 0.4941797f, 0.50582033f);
			TextureInfo[59].m_page = tex;
			SetTextureUVs(59, 0.5019141f, 0.9980859f, 0.99417967f, 0.50582033f);
			TextureInfo[60].m_page = tex;
			SetTextureUVs(60, 0.0019140625f, 0.49808595f, 0.4941797f, 0.0058203125f);
			TextureInfo[61].m_page = tex;
			SetTextureUVs(61, 0.5019141f, 0.49808595f, 0.99417967f, 0.0058203125f);
		}
		if ((mask & 8) != 0) {
			r = cRenderer::Instance();
			tex = r->LoadTexture("Game Data\\HUD\\Text box faces\\face frame 04.tga", 0, -1, 1, 1);
			TextureInfo[62].m_page = tex;
			SetTextureUVs(62, 0.0019140625f, 0.9980859f, 0.4941797f, 0.50582033f);
			TextureInfo[63].m_page = tex;
			SetTextureUVs(63, 0.5019141f, 0.9980859f, 0.99417967f, 0.50582033f);
			TextureInfo[64].m_page = tex;
			SetTextureUVs(64, 0.0019140625f, 0.49808595f, 0.4941797f, 0.0058203125f);
			TextureInfo[65].m_page = tex;
			SetTextureUVs(65, 0.5019141f, 0.49808595f, 0.99417967f, 0.0058203125f);
		}
		if ((mask & 0x10) != 0) {
			r = cRenderer::Instance();
			tex = r->LoadTexture("Game Data\\HUD\\Text box faces\\face frame 05.tga", 0, -1, 1, 1);
			TextureInfo[66].m_page = tex;
			SetTextureUVs(66, 0.0019140625f, 0.9980859f, 0.4941797f, 0.50582033f);
			TextureInfo[67].m_page = tex;
			SetTextureUVs(67, 0.5019141f, 0.9980859f, 0.99417967f, 0.50582033f);
			TextureInfo[68].m_page = tex;
			SetTextureUVs(68, 0.0019140625f, 0.49808595f, 0.4941797f, 0.0058203125f);
			TextureInfo[69].m_page = tex;
			SetTextureUVs(69, 0.5019141f, 0.49808595f, 0.99417967f, 0.0058203125f);
		}
		if ((mask & 0x20) != 0) {
			r = cRenderer::Instance();
			tex = r->LoadTexture("Game Data\\HUD\\Text box faces\\face frame 06.tga", 0, -1, 1, 1);
			TextureInfo[70].m_page = tex;
			SetTextureUVs(70, 0.0019140625f, 0.9980859f, 0.4941797f, 0.50582033f);
			TextureInfo[71].m_page = tex;
			SetTextureUVs(71, 0.5019141f, 0.9980859f, 0.99417967f, 0.50582033f);
			TextureInfo[72].m_page = tex;
			SetTextureUVs(72, 0.0019140625f, 0.49808595f, 0.4941797f, 0.0058203125f);
			TextureInfo[73].m_page = tex;
			SetTextureUVs(73, 0.5019141f, 0.49808595f, 0.99417967f, 0.0058203125f);
		}
		if ((mask & 0x40) != 0) {
			r = cRenderer::Instance();
			tex = r->LoadTexture("Game Data\\HUD\\Text box faces\\face frame 07.tga", 0, -1, 1, 1);
			TextureInfo[74].m_page = tex;
			SetTextureUVs(74, 0.0019140625f, 0.9980859f, 0.4941797f, 0.50582033f);
			TextureInfo[75].m_page = tex;
			SetTextureUVs(75, 0.5019141f, 0.9980859f, 0.99417967f, 0.50582033f);
			TextureInfo[76].m_page = tex;
			SetTextureUVs(76, 0.0019140625f, 0.49808595f, 0.4941797f, 0.0058203125f);
			TextureInfo[77].m_page = tex;
			SetTextureUVs(77, 0.5019141f, 0.49808595f, 0.99417967f, 0.0058203125f);
		}
		if ((mask & 0x80) != 0) {
			r = cRenderer::Instance();
			tex = r->LoadTexture("Game Data\\HUD\\Text box faces\\face frame 08.tga", 0, -1, 1, 1);
			TextureInfo[78].m_page = tex;
			SetTextureUVs(78, 0.0019140625f, 0.9980859f, 0.4941797f, 0.50582033f);
			TextureInfo[79].m_page = tex;
			SetTextureUVs(79, 0.5019141f, 0.9980859f, 0.99417967f, 0.50582033f);
			TextureInfo[80].m_page = tex;
			SetTextureUVs(80, 0.0019140625f, 0.49808595f, 0.4941797f, 0.0058203125f);
			TextureInfo[81].m_page = tex;
			SetTextureUVs(81, 0.5019141f, 0.49808595f, 0.99417967f, 0.0058203125f);
		}
		if ((mask & 0x100) != 0) {
			r = cRenderer::Instance();
			tex = r->LoadTexture("Game Data\\HUD\\Text box faces\\face frame 09.tga", 0, -1, 1, 1);
			TextureInfo[82].m_page = tex;
			SetTextureUVs(82, 0.0019140625f, 0.9980859f, 0.4941797f, 0.50582033f);
			TextureInfo[83].m_page = tex;
			SetTextureUVs(83, 0.5019141f, 0.9980859f, 0.99417967f, 0.50582033f);
			TextureInfo[84].m_page = tex;
			SetTextureUVs(84, 0.0019140625f, 0.49808595f, 0.4941797f, 0.0058203125f);
			TextureInfo[85].m_page = tex;
			SetTextureUVs(85, 0.5019141f, 0.49808595f, 0.99417967f, 0.0058203125f);
		}
		if ((mask & 0x200) != 0) {
			r = cRenderer::Instance();
			tex = r->LoadTexture("Game Data\\HUD\\Text box faces\\face frame 10.tga", 0, -1, 1, 1);
			TextureInfo[86].m_page = tex;
			SetTextureUVs(86, 0.0019140625f, 0.9980859f, 0.4941797f, 0.50582033f);
			TextureInfo[87].m_page = tex;
			SetTextureUVs(87, 0.5019141f, 0.9980859f, 0.99417967f, 0.50582033f);
			TextureInfo[88].m_page = tex;
			FUN_00434d90(0,0x80,0x7f,0xff,0x58, (1.0f / 256.0f), (1.0f / 256.0f));
			TextureInfo[89].m_page = tex;
			FUN_00434d90(0x80,0x80,0xff,0xff,0x59, (1.0f / 256.0f), (1.0f / 256.0f));
		}
		if ((mask & 0x400) != 0) {
			r = cRenderer::Instance();
			tex = r->LoadTexture("Game Data\\HUD\\Text box faces\\face frame 11.tga", 0, -1, 1, 1);
			TextureInfo[90].m_page = tex;
			FUN_00434d90(0,0,0x7f,0x7f,0x5a, (1.0f / 256.0f), (1.0f / 256.0f));
			TextureInfo[91].m_page = tex;
			FUN_00434d90(0x80,0,0xff,0x7f,0x5b, (1.0f / 256.0f), (1.0f / 256.0f));
			TextureInfo[92].m_page = tex;
			FUN_00434d90(0,0x80,0x7f,0xff,0x5c, (1.0f / 256.0f), (1.0f / 256.0f));
			TextureInfo[93].m_page = tex;
			FUN_00434d90(0x80,0x80,0xff,0xff,0x5d, (1.0f / 256.0f), (1.0f / 256.0f));
		}
		if ((mask & 0x800) != 0) {
			r = cRenderer::Instance();
			tex = r->LoadTexture("Game Data\\HUD\\Text box faces\\face frame 12.tga", 0, -1, 1, 1);
			TextureInfo[94].m_page = tex;
			FUN_00434d90(0,0,0x7f,0x7f,0x5e, (1.0f / 256.0f), (1.0f / 256.0f));
			TextureInfo[81].m_page = tex;
			FUN_00434d90(0x80,0,0xff,0x7f,0x51, (1.0f / 256.0f), (1.0f / 256.0f));
			TextureInfo[95].m_page = tex;
			FUN_00434d90(0,0x80,0x7f,0xff,0x5f, (1.0f / 256.0f), (1.0f / 256.0f));
			TextureInfo[96].m_page = tex;
			FUN_00434d90(0x80,0x80,0xff,0xff,0x60, (1.0f / 256.0f), (1.0f / 256.0f));
		}
		if ((mask & 0x1000) != 0) {
			r = cRenderer::Instance();
			tex = r->LoadTexture("Game Data\\HUD\\Text box faces\\face frame 13.tga", 0, -1, 1, 1);
			TextureInfo[97].m_page = tex;
			FUN_00434d90(0,0,0x7f,0x7f,0x61, (1.0f / 256.0f), (1.0f / 256.0f));
			TextureInfo[98].m_page = tex;
			FUN_00434d90(0x80,0,0xff,0x7f,0x62, (1.0f / 256.0f), (1.0f / 256.0f));
			TextureInfo[99].m_page = tex;
			FUN_00434d90(0,0x80,0x7f,0xff,99, (1.0f / 256.0f), (1.0f / 256.0f));
		}
	}
}


// FUNCTION: LEGORACERS2 0x435870
void cOverlayTextureManager::RemoveCharacterFaceTextures(int p_mask)
{
	if (m_flags & 4) {
		m_flags &= 0xfffffffb;
		unsigned int mask = LoadPlayerFace(p_mask);
		int n = 13;
		int i;
		do {
			if (mask & (1 << (n - 1))) {
				i = n - 1;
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

				cRenderer::Instance()->UnloadTexture(TextureInfo[entry].m_page, 1);
			}
		} while (0 < --n);
	}
}

// FUNCTION: LEGORACERS2 0x435970
void cOverlayTextureManager::FUN_00435970(char* p_out, int p_idx)
{
	sprintf(p_out, "Game Data\\HUD\\Text box faces\\Player faces %d.tga", ((p_idx - 100) / 4) + 1);
}

// Which player face (entry 100 + n) goes with a position, from its offset to two fields of the character
// database (gTheGameManager.m_pBodypartManager, chardb.h; the real class, not a local placeholder).
// FUNCTION: LEGORACERS2 0x4359a0
int cOverlayTextureManager::GetPlayerFaceIndex(const sCharacterInfo* p_info)
{
	int table[8];
	table[0] = 7;
	cBodypartManager* db = gTheGameManager.m_pBodypartManager;
	int x = (p_info->m_headID - db->m_headCount) + 8;
	table[1] = 6;
	int y = (p_info->m_faceID - db->m_faceGroupCount) + 8;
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
	int quadrant = p_idx & 3;
	unsigned char x = (quadrant & 1) * 0x80;
	unsigned char y = ((quadrant >> 1) & 1) * 0x80;
	TextureInfo[p_idx].m_page = cRenderer::Instance()->LoadTexture(name.m_name, 0, -1, 1, 1);
	TextureInfo[p_idx].m_uv[0].m_x = ((float) x + 0.49f) * (1.0f / 256.0f);
	TextureInfo[p_idx].m_uv[0].m_y = 1.0f - ((float) y + 0.49f) * (1.0f / 256.0f);
	TextureInfo[p_idx].m_uv[1].m_x = ((float) (unsigned char) (x + 0x7f) - 0.49f) * (1.0f / 256.0f);
	TextureInfo[p_idx].m_uv[1].m_y = 1.0f - ((float) (unsigned char) (y + 0x7f) - 0.49f) * (1.0f / 256.0f);
}

// FUNCTION: LEGORACERS2 0x435b40
void cOverlayTextureManager::FUN_00435b40(const sCharacterInfo* p_info)
{
	if (p_info) {
		if (m_slot[0] != -1 && m_slot[1] != -1) {
			return;
		}
	}
	else {
		if (m_flags & 8) {
			return;
		}
		m_flags |= 8;
	}

	if (p_info) {
		unsigned int idx = GetPlayerFaceIndex(p_info);
		if (m_slot[0] == -1) {
			m_slot[0] = idx;
		}
		else {
			m_slot[1] = idx;
		}
		FUN_00435a30(idx);
	}
	else {
		for (int i = 100; i <= 0xa3; i++) {
			FUN_00435a30(i);
		}
	}
}

// FUNCTION: LEGORACERS2 0x435bc0
void cOverlayTextureManager::RemovePlayerFaceTextures(const sCharacterInfo* p_pos)
{
	if (p_pos) {
		if (m_slot[0] != -1) {
			for (int i = 1; i >= 0; i--) {
				if (m_slot[i] != -1) {
					cRenderer::Instance()->UnloadTexture(TextureInfo[m_slot[i]].m_page, 1);
					m_slot[i] = -1;
				}
			}
		}
	}
	else {
		if (m_flags & 8) {
			m_flags &= 0xfffffff7;
			for (int i = 163; i >= 100; i--) {
				cRenderer::Instance()->UnloadTexture(TextureInfo[i].m_page, 1);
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
		tex = cRenderer::Instance()->LoadTexture("Game Data\\HUD\\Pause menu system\\pa dial.tga", 0, -1, 1, 1);
		TextureInfo[164].m_page = tex;
		SetTextureUVs(164, 0.0f, 1.0f, 1.0f, 0.0f);
		tex = cRenderer::Instance()->LoadTexture("Game Data\\HUD\\Pause menu system\\pa dial pointer.tga", 0, -1, 1, 1);
		TextureInfo[165].m_page = tex;
		SetTextureUVs(165, 0.0f, 1.0f, 1.0f, 0.0f);
		tex = cRenderer::Instance()->LoadTexture("Game Data\\HUD\\Pause menu system\\pa dial low.tga", 0, -1, 1, 1);
		TextureInfo[166].m_page = tex;
		SetTextureUVs(166, 0.0f, 1.0f, 1.0f, 0.0f);
		tex = cRenderer::Instance()->LoadTexture("Game Data\\HUD\\Pause menu system\\pa dial high.tga", 0, -1, 1, 1);
		TextureInfo[167].m_page = tex;
		SetTextureUVs(167, 0.0f, 1.0f, 1.0f, 0.0f);
		tex = cRenderer::Instance()->LoadTexture("Game Data\\HUD\\Pause menu system\\pa adjust arrow left.tga", 0, -1, 1, 1);
		TextureInfo[168].m_page = tex;
		SetTextureUVs(168, 0.25765625f, 0.7892187f, 0.6954687f, 0.22640625f);
		tex = cRenderer::Instance()->LoadTexture("Game Data\\HUD\\Pause menu system\\pa adjust arrow right.tga", 0, -1, 1, 1);
		TextureInfo[169].m_page = tex;
		SetTextureUVs(169, 0.27328125f, 0.7892187f, 0.7110937f, 0.22640625f);
		tex = cRenderer::Instance()->LoadTexture("Game Data\\Frontend\\Frontend bits\\Misc\\sound icon.tga", 0, -1, 1, 1);
		TextureInfo[170].m_page = tex;
		SetTextureUVs(170, 0.0f, 1.0f, 1.0f, 0.0f);
		if (p_a == 0) {
			tex = cRenderer::Instance()->LoadTexture("Game Data\\Frontend\\Frontend bits\\Misc\\Slider Base.tga", 0, -1, 1, 1);
			TextureInfo[171].m_page = tex;
			SetTextureUVs(171, 0.00765625f, 0.9923437f, 0.28921875f, 0.02328125f);
			tex = cRenderer::Instance()->LoadTexture("Game Data\\Frontend\\Frontend bits\\Misc\\Slider Base.tga", 0, -1, 1, 1);
			TextureInfo[172].m_page = tex;
			SetTextureUVs(172, 0.47640625f, 0.9923437f, 0.5079687f, 0.02328125f);
			tex = cRenderer::Instance()->LoadTexture("Game Data\\Frontend\\Frontend bits\\Misc\\Slider Base.tga", 0, -1, 1, 1);
			TextureInfo[173].m_page = tex;
			SetTextureUVs(173, 0.6951563f, 0.9923437f, 0.9767187f, 0.02328125f);
			tex = cRenderer::Instance()->LoadTexture("Game Data\\Frontend\\Frontend bits\\Misc\\Slider Inactive.tga", 0, -1, 1, 1);
			TextureInfo[174].m_page = tex;
			SetTextureUVs(174, 0.0f, 1.0f, 1.0f, 0.0f);
			tex = cRenderer::Instance()->LoadTexture("Game Data\\Frontend\\Frontend bits\\Misc\\space bar.tga", 0, -1, 1, 1);
			TextureInfo[175].m_page = tex;
			SetTextureUVs(175, 0.0f, 1.0f, 1.0f, 0.0f);
			tex = cRenderer::Instance()->LoadTexture("Game Data\\Frontend\\Ch Builder Bits\\backspace.tga", 0, -1, 1, 1);
			TextureInfo[176].m_page = tex;
			SetTextureUVs(176, 0.0f, 1.0f, 1.0f, 0.0f);
			tex = cRenderer::Instance()->LoadTexture("Game Data\\Frontend\\Ch Builder bits\\tick.tga", 0, -1, 1, 1);
			TextureInfo[177].m_page = tex;
			SetTextureUVs(177, 0.0f, 1.0f, 1.0f, 0.0f);
			const char* lang;
			switch (gpGameData->m_language) {
			case tLanguageDanish:
				lang = "Danish";
				break;
			case tLanguageDutch:
				lang = "Dutch";
				break;
			default:
				lang = "English";
				break;
			case tLanguageFrench:
				lang = "French";
				break;
			case tLanguageGerman:
				lang = "German";
				break;
			case tLanguageItalian:
				lang = "Italian";
				break;
			case tLanguageSpanish:
				lang = "Spanish";
				break;
			case tLanguageSwedish:
				lang = "Swedish";
			}
			sFileName name;
			sprintf(name.m_name, "Game Data\\Frontend\\Frontend bits\\Misc\\Loading languages\\Loading word %s.tga", lang);
			tex = cRenderer::Instance()->LoadTexture(name.m_name, 0, -1, 1, 1);
			TextureInfo[178].m_page = tex;
			SetTextureUVs(178, 0.0f, 1.0f, 1.0f, 0.0f);
		}
	}
}


// FUNCTION: LEGORACERS2 0x436070
void cOverlayTextureManager::RemoveMenuTextures(int p_a)
{
	if (m_flags & 0x10) {
		m_flags &= 0xffffffef;
		int i;
		if (p_a == 0) {
			for (i = 178; i > 170; i--) {
				cRenderer::Instance()->UnloadTexture(TextureInfo[i].m_page, 1);
			}
		}

		for (i = 170; i > 163; i--) {
			cRenderer::Instance()->UnloadTexture(TextureInfo[i].m_page, 1);
		}
	}
}

// FUNCTION: LEGORACERS2 0x4360d0
void cOverlayTextureManager::LoadMenuBoxTextures(int p_mode)
{
	int tex;

	if (!(m_flags & 0x20)) {
		m_flags |= 0x20;
		tex = cRenderer::Instance()->LoadTexture("Game Data\\Frontend\\Frontend bits\\Menu Boxes\\Standard\\Menu Box Blue.tga", 0, -1, 1, 1);
		TextureInfo[179].m_page = tex;
		float u00 = 0.003828125f;
		float v00 = 0.9961719f;
		float u01 = 0.48835936f;
		float v01 = 0.5116406f;
		float u10 = 0.5038281f;
		float u11 = 0.9883594f;
		float v10 = 0.49617186f;
		float v11 = 0.011640625f;
		float u20 = 0.48820314f;
		float u21 = 0.5039844f;
		float v20 = 0.5117969f;
		float v21 = 0.49601564f;
		SetTextureUVs(179, u00, v00, u01, v01);
		TextureInfo[180].m_page = tex;
		SetTextureUVs(180, u10, v00, u11, v01);
		TextureInfo[181].m_page = tex;
		SetTextureUVs(181, u10, v10, u11, v11);
		TextureInfo[182].m_page = tex;
		SetTextureUVs(182, u00, v10, u01, v11);
		TextureInfo[183].m_page = tex;
		SetTextureUVs(183, u20, v00, u21, v01);
		TextureInfo[184].m_page = tex;
		SetTextureUVs(184, u10, v20, u11, v21);
		TextureInfo[185].m_page = tex;
		SetTextureUVs(185, u20, v10, u21, v11);
		TextureInfo[186].m_page = tex;
		SetTextureUVs(186, u00, v20, u01, v21);
		TextureInfo[187].m_page = tex;
		SetTextureUVs(187, u20, v20, u21, v21);
		if (p_mode == tMBMModeSecondaries) {
			tex = cRenderer::Instance()->LoadTexture("Game Data\\Frontend\\Frontend bits\\Menu Boxes\\Standard\\Menu Box Red.tga", 0, -1, 1, 1);
			TextureInfo[188].m_page = tex;
			SetTextureUVs(188, u00, v00, u01, v01);
			TextureInfo[189].m_page = tex;
			SetTextureUVs(189, u10, v00, u11, v01);
			TextureInfo[190].m_page = tex;
			SetTextureUVs(190, u10, v10, u11, v11);
			TextureInfo[191].m_page = tex;
			SetTextureUVs(191, u00, v10, u01, v11);
			TextureInfo[192].m_page = tex;
			SetTextureUVs(192, u20, v00, u21, v01);
			TextureInfo[193].m_page = tex;
			SetTextureUVs(193, u10, v20, u11, v21);
			TextureInfo[194].m_page = tex;
			SetTextureUVs(194, u20, v10, u21, v11);
			TextureInfo[195].m_page = tex;
			SetTextureUVs(195, u00, v20, u01, v21);
			TextureInfo[196].m_page = tex;
			SetTextureUVs(196, u20, v20, u21, v21);
			tex = cRenderer::Instance()->LoadTexture("Game Data\\Frontend\\Ch Builder Bits\\ch top left.tga", 0, -1, 1, 1);
			TextureInfo[206].m_page = tex;
			SetTextureUVs(206, 0.0f, 1.0f, 1.0f, 0.0f);
			tex = cRenderer::Instance()->LoadTexture("Game Data\\Frontend\\Ch Builder Bits\\ch top right.tga", 0, -1, 1, 1);
			TextureInfo[207].m_page = tex;
			SetTextureUVs(207, 0.0f, 1.0f, 1.0f, 0.0f);
			tex = cRenderer::Instance()->LoadTexture("Game Data\\Frontend\\Ch Builder Bits\\ch bottom right.tga", 0, -1, 1, 1);
			TextureInfo[208].m_page = tex;
			SetTextureUVs(208, 0.0f, 1.0f, 1.0f, 0.0f);
			tex = cRenderer::Instance()->LoadTexture("Game Data\\Frontend\\Ch Builder Bits\\ch bottom left.tga", 0, -1, 1, 1);
			TextureInfo[209].m_page = tex;
			SetTextureUVs(209, 0.0f, 1.0f, 1.0f, 0.0f);
			tex = cRenderer::Instance()->LoadTexture("Game Data\\Frontend\\Ch Builder Bits\\ch top mid.tga", 0, -1, 1, 1);
			TextureInfo[210].m_page = tex;
			SetTextureUVs(210, 0.0f, 1.0f, 1.0f, 0.0f);
			tex = cRenderer::Instance()->LoadTexture("Game Data\\Frontend\\Ch Builder Bits\\ch right.tga", 0, -1, 1, 1);
			TextureInfo[211].m_page = tex;
			SetTextureUVs(211, 0.0f, 1.0f, 1.0f, 0.0f);
			tex = cRenderer::Instance()->LoadTexture("Game Data\\Frontend\\Ch Builder Bits\\ch bottom mid.tga", 0, -1, 1, 1);
			TextureInfo[212].m_page = tex;
			SetTextureUVs(212, 0.0f, 1.0f, 1.0f, 0.0f);
			tex = cRenderer::Instance()->LoadTexture("Game Data\\Frontend\\Ch Builder Bits\\ch left.tga", 0, -1, 1, 1);
			TextureInfo[213].m_page = tex;
			SetTextureUVs(213, 0.0f, 1.0f, 1.0f, 0.0f);
			tex = cRenderer::Instance()->LoadTexture("Game Data\\Frontend\\Ch Builder Bits\\ch middle.tga", 0, -1, 1, 1);
			TextureInfo[214].m_page = tex;
			SetTextureUVs(214, 0.0f, 1.0f, 1.0f, 0.0f);
			tex = cRenderer::Instance()->LoadTexture("Game Data\\Frontend\\Frontend bits\\Menu Boxes\\Tabs\\Blue Top left.tga", 0, -1, 1, 1);
			TextureInfo[215].m_page = tex;
			SetTextureUVs(215, 0.0f, 1.0f, 1.0f, 0.0f);
			tex = cRenderer::Instance()->LoadTexture("Game Data\\Frontend\\Frontend bits\\Menu Boxes\\Tabs\\Blue Top right.tga", 0, -1, 1, 1);
			TextureInfo[216].m_page = tex;
			SetTextureUVs(216, 0.0f, 1.0f, 1.0f, 0.0f);
			tex = cRenderer::Instance()->LoadTexture("Game Data\\Frontend\\Frontend bits\\Menu Boxes\\Tabs\\Blue Bottom right.tga", 0, -1, 1, 1);
			TextureInfo[217].m_page = tex;
			SetTextureUVs(217, 0.0f, 1.0f, 1.0f, 0.0f);
			tex = cRenderer::Instance()->LoadTexture("Game Data\\Frontend\\Frontend bits\\Menu Boxes\\Tabs\\Blue Bottom left.tga", 0, -1, 1, 1);
			TextureInfo[218].m_page = tex;
			SetTextureUVs(218, 0.0f, 1.0f, 1.0f, 0.0f);
			tex = cRenderer::Instance()->LoadTexture("Game Data\\Frontend\\Frontend bits\\Menu Boxes\\Tabs\\Blue Top.tga", 0, -1, 1, 1);
			TextureInfo[219].m_page = tex;
			SetTextureUVs(219, 0.0f, 1.0f, 1.0f, 0.0f);
			tex = cRenderer::Instance()->LoadTexture("Game Data\\Frontend\\Frontend bits\\Menu Boxes\\Tabs\\Blue Right.tga", 0, -1, 1, 1);
			TextureInfo[220].m_page = tex;
			SetTextureUVs(220, 0.0f, 1.0f, 1.0f, 0.0f);
			tex = cRenderer::Instance()->LoadTexture("Game Data\\Frontend\\Frontend bits\\Menu Boxes\\Tabs\\Blue Bottom.tga", 0, -1, 1, 1);
			TextureInfo[221].m_page = tex;
			SetTextureUVs(221, 0.0f, 1.0f, 1.0f, 0.0f);
			tex = cRenderer::Instance()->LoadTexture("Game Data\\Frontend\\Frontend bits\\Menu Boxes\\Tabs\\Blue Left.tga", 0, -1, 1, 1);
			TextureInfo[222].m_page = tex;
			SetTextureUVs(222, 0.0f, 1.0f, 1.0f, 0.0f);
			tex = cRenderer::Instance()->LoadTexture("Game Data\\Frontend\\Frontend bits\\Menu Boxes\\Tabs\\Blue Middle.tga", 0, -1, 1, 1);
			TextureInfo[223].m_page = tex;
			SetTextureUVs(223, 0.0f, 1.0f, 1.0f, 0.0f);
			tex = cRenderer::Instance()->LoadTexture("Game Data\\Frontend\\Frontend bits\\Menu Boxes\\Tabs\\Red Top left.tga", 0, -1, 1, 1);
			TextureInfo[224].m_page = tex;
			SetTextureUVs(224, 0.0f, 1.0f, 1.0f, 0.0f);
			tex = cRenderer::Instance()->LoadTexture("Game Data\\Frontend\\Frontend bits\\Menu Boxes\\Tabs\\Red Top right.tga", 0, -1, 1, 1);
			TextureInfo[225].m_page = tex;
			SetTextureUVs(225, 0.0f, 1.0f, 1.0f, 0.0f);
			tex = cRenderer::Instance()->LoadTexture("Game Data\\Frontend\\Frontend bits\\Menu Boxes\\Tabs\\Red Bottom right.tga", 0, -1, 1, 1);
			TextureInfo[226].m_page = tex;
			SetTextureUVs(226, 0.0f, 1.0f, 1.0f, 0.0f);
			tex = cRenderer::Instance()->LoadTexture("Game Data\\Frontend\\Frontend bits\\Menu Boxes\\Tabs\\Red Bottom left.tga", 0, -1, 1, 1);
			TextureInfo[227].m_page = tex;
			SetTextureUVs(227, 0.0f, 1.0f, 1.0f, 0.0f);
			tex = cRenderer::Instance()->LoadTexture("Game Data\\Frontend\\Frontend bits\\Menu Boxes\\Tabs\\Red Top.tga", 0, -1, 1, 1);
			TextureInfo[228].m_page = tex;
			GetWorldCharacterFaceMask(0xe4);
			tex = cRenderer::Instance()->LoadTexture("Game Data\\Frontend\\Frontend bits\\Menu Boxes\\Tabs\\Red Right.tga", 0, -1, 1, 1);
			TextureInfo[229].m_page = tex;
			GetWorldCharacterFaceMask(0xe5);
			tex = cRenderer::Instance()->LoadTexture("Game Data\\Frontend\\Frontend bits\\Menu Boxes\\Tabs\\Red Bottom.tga", 0, -1, 1, 1);
			TextureInfo[230].m_page = tex;
			GetWorldCharacterFaceMask(0xe6);
			tex = cRenderer::Instance()->LoadTexture("Game Data\\Frontend\\Frontend bits\\Menu Boxes\\Tabs\\Red Left.tga", 0, -1, 1, 1);
			TextureInfo[231].m_page = tex;
			GetWorldCharacterFaceMask(0xe7);
			tex = cRenderer::Instance()->LoadTexture("Game Data\\Frontend\\Frontend bits\\Menu Boxes\\Tabs\\Red Middle.tga", 0, -1, 1, 1);
			TextureInfo[232].m_page = tex;
			GetWorldCharacterFaceMask(0xe8);
			return;
		}
		if (p_mode == tMBMModeRace) {
			tex = cRenderer::Instance()->LoadTexture("Game Data\\Frontend\\Frontend bits\\Menu Boxes\\Pause\\Top left.tga", 0, -1, 1, 1);
			TextureInfo[197].m_page = tex;
			GetWorldCharacterFaceMask(0xc5);
			tex = cRenderer::Instance()->LoadTexture("Game Data\\Frontend\\Frontend bits\\Menu Boxes\\Pause\\Top right.tga", 0, -1, 1, 1);
			TextureInfo[198].m_page = tex;
			GetWorldCharacterFaceMask(0xc6);
			tex = cRenderer::Instance()->LoadTexture("Game Data\\Frontend\\Frontend bits\\Menu Boxes\\Pause\\Bottom right.tga", 0, -1, 1, 1);
			TextureInfo[199].m_page = tex;
			GetWorldCharacterFaceMask(199);
			tex = cRenderer::Instance()->LoadTexture("Game Data\\Frontend\\Frontend bits\\Menu Boxes\\Pause\\Bottom left.tga", 0, -1, 1, 1);
			TextureInfo[200].m_page = tex;
			GetWorldCharacterFaceMask(200);
			tex = cRenderer::Instance()->LoadTexture("Game Data\\Frontend\\Frontend bits\\Menu Boxes\\Pause\\Top.tga", 0, -1, 1, 1);
			TextureInfo[201].m_page = tex;
			GetWorldCharacterFaceMask(0xc9);
			tex = cRenderer::Instance()->LoadTexture("Game Data\\Frontend\\Frontend bits\\Menu Boxes\\Pause\\Right.tga", 0, -1, 1, 1);
			TextureInfo[202].m_page = tex;
			GetWorldCharacterFaceMask(0xca);
			tex = cRenderer::Instance()->LoadTexture("Game Data\\Frontend\\Frontend bits\\Menu Boxes\\Pause\\Bottom.tga", 0, -1, 1, 1);
			TextureInfo[203].m_page = tex;
			GetWorldCharacterFaceMask(0xcb);
			tex = cRenderer::Instance()->LoadTexture("Game Data\\Frontend\\Frontend bits\\Menu Boxes\\Pause\\Left.tga", 0, -1, 1, 1);
			TextureInfo[204].m_page = tex;
			GetWorldCharacterFaceMask(0xcc);
			tex = cRenderer::Instance()->LoadTexture("Game Data\\Frontend\\Frontend bits\\Menu Boxes\\Pause\\Middle.tga", 0, -1, 1, 1);
			TextureInfo[205].m_page = tex;
			GetWorldCharacterFaceMask(0xcd);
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
	if (p_mode == tMBMModeSecondaries) {
			cRenderer::Instance()->UnloadTexture(TextureInfo[232].m_page, 1);
			cRenderer::Instance()->UnloadTexture(TextureInfo[231].m_page, 1);
			cRenderer::Instance()->UnloadTexture(TextureInfo[230].m_page, 1);
			cRenderer::Instance()->UnloadTexture(TextureInfo[229].m_page, 1);
			cRenderer::Instance()->UnloadTexture(TextureInfo[228].m_page, 1);
			cRenderer::Instance()->UnloadTexture(TextureInfo[227].m_page, 1);
			cRenderer::Instance()->UnloadTexture(TextureInfo[226].m_page, 1);
			cRenderer::Instance()->UnloadTexture(TextureInfo[225].m_page, 1);
			cRenderer::Instance()->UnloadTexture(TextureInfo[224].m_page, 1);
			cRenderer::Instance()->UnloadTexture(TextureInfo[223].m_page, 1);
			cRenderer::Instance()->UnloadTexture(TextureInfo[222].m_page, 1);
			cRenderer::Instance()->UnloadTexture(TextureInfo[221].m_page, 1);
			cRenderer::Instance()->UnloadTexture(TextureInfo[220].m_page, 1);
			cRenderer::Instance()->UnloadTexture(TextureInfo[219].m_page, 1);
			cRenderer::Instance()->UnloadTexture(TextureInfo[218].m_page, 1);
			cRenderer::Instance()->UnloadTexture(TextureInfo[217].m_page, 1);
			cRenderer::Instance()->UnloadTexture(TextureInfo[216].m_page, 1);
			cRenderer::Instance()->UnloadTexture(TextureInfo[215].m_page, 1);
			cRenderer::Instance()->UnloadTexture(TextureInfo[214].m_page, 1);
			cRenderer::Instance()->UnloadTexture(TextureInfo[213].m_page, 1);
			cRenderer::Instance()->UnloadTexture(TextureInfo[212].m_page, 1);
			cRenderer::Instance()->UnloadTexture(TextureInfo[211].m_page, 1);
			cRenderer::Instance()->UnloadTexture(TextureInfo[210].m_page, 1);
			cRenderer::Instance()->UnloadTexture(TextureInfo[209].m_page, 1);
			cRenderer::Instance()->UnloadTexture(TextureInfo[208].m_page, 1);
			cRenderer::Instance()->UnloadTexture(TextureInfo[207].m_page, 1);
			cRenderer::Instance()->UnloadTexture(TextureInfo[206].m_page, 1);
		cRenderer::Instance()->UnloadTexture(TextureInfo[188].m_page, 1);
	}
	else if (p_mode == tMBMModeRace) {
			cRenderer::Instance()->UnloadTexture(TextureInfo[205].m_page, 1);
			cRenderer::Instance()->UnloadTexture(TextureInfo[204].m_page, 1);
			cRenderer::Instance()->UnloadTexture(TextureInfo[203].m_page, 1);
			cRenderer::Instance()->UnloadTexture(TextureInfo[202].m_page, 1);
			cRenderer::Instance()->UnloadTexture(TextureInfo[201].m_page, 1);
			cRenderer::Instance()->UnloadTexture(TextureInfo[200].m_page, 1);
			cRenderer::Instance()->UnloadTexture(TextureInfo[199].m_page, 1);
			cRenderer::Instance()->UnloadTexture(TextureInfo[198].m_page, 1);
		cRenderer::Instance()->UnloadTexture(TextureInfo[197].m_page, 1);
	}

	cRenderer::Instance()->UnloadTexture(TextureInfo[179].m_page, 1);
}


// FUNCTION: LEGORACERS2 0x436e10
void cOverlayTextureManager::LoadSecondaryBackGroundTextures()
{
	if (!(m_flags & 0x40)) {
		m_flags |= 0x40;
		sFileName name;
		const char* colours[4] = {"Blue", "Red", "Yellow", "Orange"};
		int idx = 233;
		for (int c = 0; c < 4; c++) {
			sprintf(name.m_name, "Game Data\\Frontend\\Background\\%s\\Back%s1.tga", "PC", colours[c]);
			int len = strlen(name.m_name);
			for (int i = 0; i < 4; i++) {
				name.m_name[len - 5] = (char) i + '1'; // the '1' before ".tga"
				TextureInfo[idx].m_page = cRenderer::Instance()->LoadTexture(name.m_name, 0, -1, 1, 1);
				TextureInfo[idx].m_uv[0].m_x = 0.0f;
				TextureInfo[idx].m_uv[0].m_y = 1.0f;
				TextureInfo[idx].m_uv[1].m_x = 1.0f;
				TextureInfo[idx].m_uv[1].m_y = 0.0f;
				idx++;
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
			cRenderer::Instance()->UnloadTexture(TextureInfo[i].m_page, 1);
		}
	}
}

// FUNCTION: LEGORACERS2 0x436f50
void cOverlayTextureManager::LoadSecondaryCircularThingTextures()
{
	int tex;

	if (!(m_flags & 0x80)) {
		m_flags |= 0x80;
		tex = cRenderer::Instance()->LoadTexture("Game Data\\Frontend\\Frontend bits\\Circular Thing\\circular thing.tga", 0, -1, 1, 1);
		TextureInfo[249].m_page = tex;
		SetTextureUVs(249, 0.0f, 1.0f, 1.0f, 0.0f);
		tex = cRenderer::Instance()->LoadTexture("Game Data\\Frontend\\Frontend bits\\Circular Thing\\one player icon.tga", 0, -1, 1, 1);
		TextureInfo[250].m_page = tex;
		SetTextureUVs(250, 0.0f, 1.0f, 1.0f, 0.0f);
		tex = cRenderer::Instance()->LoadTexture("Game Data\\Frontend\\Frontend bits\\Circular Thing\\two player icon.tga", 0, -1, 1, 1);
		TextureInfo[251].m_page = tex;
		SetTextureUVs(251, 0.0f, 1.0f, 1.0f, 0.0f);
		tex = cRenderer::Instance()->LoadTexture("Game Data\\Frontend\\Frontend bits\\Circular Thing\\builder icon.tga", 0, -1, 1, 1);
		TextureInfo[252].m_page = tex;
		SetTextureUVs(252, 0.0f, 1.0f, 1.0f, 0.0f);
		tex = cRenderer::Instance()->LoadTexture("Game Data\\Frontend\\Frontend bits\\Circular Thing\\options logo.tga", 0, -1, 1, 1);
		TextureInfo[253].m_page = tex;
		SetTextureUVs(253, 0.0f, 1.0f, 1.0f, 0.0f);
		tex = cRenderer::Instance()->LoadTexture("Game Data\\Frontend\\Frontend bits\\Circular Thing\\load and save icon.tga", 0, -1, 1, 1);
		TextureInfo[254].m_page = tex;
		SetTextureUVs(254, 0.0f, 1.0f, 1.0f, 0.0f);
		tex = cRenderer::Instance()->LoadTexture("Game Data\\Frontend\\Frontend bits\\Circular Thing\\Mode Icon Adventure.tga", 0, -1, 1, 1);
		TextureInfo[255].m_page = tex;
		SetTextureUVs(255, 0.0f, 1.0f, 1.0f, 0.0f);
		tex = cRenderer::Instance()->LoadTexture("Game Data\\Frontend\\Frontend bits\\Circular Thing\\Mode Icon Arcade.tga", 0, -1, 1, 1);
		TextureInfo[256].m_page = tex;
		SetTextureUVs(256, 0.0f, 1.0f, 1.0f, 0.0f);
		tex = cRenderer::Instance()->LoadTexture("Game Data\\Frontend\\Frontend bits\\Circular Thing\\Mode Icon Best Times.tga", 0, -1, 1, 1);
		TextureInfo[257].m_page = tex;
		SetTextureUVs(257, 0.0f, 1.0f, 1.0f, 0.0f);
		tex = cRenderer::Instance()->LoadTexture("Game Data\\Frontend\\Frontend bits\\Circular Thing\\Mode Icon Time Attack.tga", 0, -1, 1, 1);
		TextureInfo[258].m_page = tex;
		SetTextureUVs(258, 0.0f, 1.0f, 1.0f, 0.0f);
		tex = cRenderer::Instance()->LoadTexture("Game Data\\Frontend\\Frontend bits\\Circular Thing\\Mode Icon Bonus Games.tga", 0, -1, 1, 1);
		TextureInfo[259].m_page = tex;
		SetTextureUVs(259, 0.0f, 1.0f, 1.0f, 0.0f);
		tex = cRenderer::Instance()->LoadTexture("Game Data\\Frontend\\Frontend bits\\Circular Thing\\Mode Icon Battle.tga", 0, -1, 1, 1);
		TextureInfo[260].m_page = tex;
		SetTextureUVs(260, 0.0f, 1.0f, 1.0f, 0.0f);
		tex = cRenderer::Instance()->LoadTexture("Game Data\\Frontend\\Frontend bits\\Circular Thing\\Mode Icon League.tga", 0, -1, 1, 1);
		TextureInfo[261].m_page = tex;
		SetTextureUVs(261, 0.0f, 1.0f, 1.0f, 0.0f);
		tex = cRenderer::Instance()->LoadTexture("Game Data\\Frontend\\Frontend bits\\Circular Thing\\World Icon Sandy Bay.tga", 0, -1, 1, 1);
		TextureInfo[262].m_page = tex;
		SetTextureUVs(262, 0.0f, 1.0f, 1.0f, 0.0f);
		tex = cRenderer::Instance()->LoadTexture("Game Data\\Frontend\\Frontend bits\\Circular Thing\\World Icon Arctic.tga", 0, -1, 1, 1);
		TextureInfo[263].m_page = tex;
		SetTextureUVs(263, 0.0f, 1.0f, 1.0f, 0.0f);
		tex = cRenderer::Instance()->LoadTexture("Game Data\\Frontend\\Frontend bits\\Circular Thing\\World Icon Adventurers.tga", 0, -1, 1, 1);
		TextureInfo[264].m_page = tex;
		SetTextureUVs(264, 0.0f, 1.0f, 1.0f, 0.0f);
		tex = cRenderer::Instance()->LoadTexture("Game Data\\Frontend\\Frontend bits\\Circular Thing\\World Icon LOM.tga", 0, -1, 1, 1);
		TextureInfo[265].m_page = tex;
		SetTextureUVs(265, 0.0f, 1.0f, 1.0f, 0.0f);
		tex = cRenderer::Instance()->LoadTexture("Game Data\\Frontend\\Frontend bits\\Circular Thing\\World Icon Xalax.tga", 0, -1, 1, 1);
		TextureInfo[266].m_page = tex;
		GetWorldCharacterFaceMask(0x10a);
		tex = cRenderer::Instance()->LoadTexture("Game Data\\Frontend\\Frontend bits\\Circular Thing\\Exit Icon.tga", 0, -1, 1, 1);
		TextureInfo[267].m_page = tex;
		GetWorldCharacterFaceMask(0x10b);
	}
}


// FUNCTION: LEGORACERS2 0x437350
void cOverlayTextureManager::RemoveSecondaryCircularThingTextures()
{
	if (m_flags & 0x80) {
		m_flags &= 0xffffff7f;
		for (int i = 267; i > 248; i--) {
			cRenderer::Instance()->UnloadTexture(TextureInfo[i].m_page, 1);
		}
	}
}

// FUNCTION: LEGORACERS2 0x437380
void cOverlayTextureManager::LoadMouseCursorTextures()
{
	int tex;

	if (!(m_flags & 0x100)) {
		m_flags |= 0x100;
		tex = cRenderer::Instance()->LoadTexture("Game Data\\Frontend\\Frontend bits\\Misc\\Cursors.tga", 0, -1, 1, 1);
		TextureInfo[268].m_page = tex;
		SetTextureUVs(268, 0.07414062f, 0.9923437f, 0.45710936f, 0.02328125f);
		TextureInfo[269].m_page = tex;
		SetTextureUVs(269, 0.5663281f, 0.9923437f, 0.9492969f, 0.02328125f);
	}
}


// FUNCTION: LEGORACERS2 0x437400
void cOverlayTextureManager::RemoveMouseCursorTextures()
{
	if (m_flags & 0x100) {
		m_flags &= 0xfffffeff;
		cRenderer::Instance()->UnloadTexture(TextureInfo[269].m_page, 1);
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
		case tWorldSandyBay:
			world = "Sandy bay";
			break;
		case tWorldArctic:
			world = "Arctic";
			break;
		case tWorldDino:
			world = "Dino Valley";
			break;
		case tWorldMars:
			world = "Mars";
			break;
		case tWorldXalax:
			world = "xalax";
			break;
		default:
			world = "Frontend";
		}

		sprintf(name.m_name, "Game Data\\Frontend\\Frontend bits\\Loading Screens\\Backgrounds\\%s\\Loading %s 01.tga", "PC", world);
		int len = strlen(name.m_name);
		for (int i = 0; i < 4; i++) {
			name.m_name[len - 5] = (char) i + '1';
			TextureInfo[270 + i].m_page = cRenderer::Instance()->LoadTexture(name.m_name, 0, -1, 1, 1);
			SetFullTexture(&TextureInfo[270 + i]);
		}

		sprintf(name.m_name, "Game Data\\Frontend\\Frontend bits\\Loading Screens\\Loading bar %s.tga", world);
		TextureInfo[274].m_page = cRenderer::Instance()->LoadTexture(name.m_name, 0, -1, 1, 1);
		SetTextureUVs(274, 0.00765625f, 0.9923437f, 0.46109375f, 0.02328125f);
		TextureInfo[275].m_page = cRenderer::Instance()->LoadTexture(name.m_name, 0, -1, 1, 1);
		SetTextureUVs(275, 0.49203125f, 0.9923437f, 0.49234375f, 0.02328125f);
		TextureInfo[276].m_page = cRenderer::Instance()->LoadTexture(name.m_name, 0, -1, 1, 1);
		SetTextureUVs(276, 0.5232813f, 0.9923437f, 0.9767187f, 0.02328125f);

		const char* lang;
		switch (gpGameData->m_language) {
		case tLanguageDanish:
			lang = "Danish";
			break;
		case tLanguageDutch:
			lang = "Dutch";
			break;
		default:
			lang = "English";
			break;
		case tLanguageFrench:
			lang = "French";
			break;
		case tLanguageGerman:
			lang = "German";
			break;
		case tLanguageItalian:
			lang = "Italian";
			break;
		case tLanguageSpanish:
			lang = "Spanish";
			break;
		case tLanguageSwedish:
			lang = "Swedish";
		}
		sprintf(name.m_name, "Game Data\\Frontend\\Frontend bits\\Loading Screens\\Loading languages\\Loading word %s.tga", lang);
		TextureInfo[277].m_page = cRenderer::Instance()->LoadTexture(name.m_name, 0, -1, 1, 1);
		SetTextureUVs(277, 0.0f, 1.0f, 1.0f, 0.0f);

		sprintf(name.m_name, "Game Data\\Frontend\\Frontend bits\\Loading Screens\\equaliser %s.tga", world);
		TextureInfo[278].m_page = cRenderer::Instance()->LoadTexture(name.m_name, 0, -1, 1, 1);
		SetTextureUVs(278, 0.00765625f, 0.8985937f, 0.9767187f, 0.7264063f);
		TextureInfo[279].m_page = cRenderer::Instance()->LoadTexture(name.m_name, 0, -1, 1, 1);
		SetTextureUVs(279, 0.00765625f, 0.7110937f, 0.9767187f, 0.6951563f);
	}
}


// FUNCTION: LEGORACERS2 0x437770
void cOverlayTextureManager::RemoveLoadingScreenTextures(int p_unused)
{
	if (m_flags & 0x200) {
		m_flags &= 0xfffffdff;
		for (int i = 279; i > 269; i--) {
			cRenderer::Instance()->UnloadTexture(TextureInfo[i].m_page, 1);
		}
	}
}

// Empty on PC (PS2 name; the Game Manager calls it, 0x407250 / 0x407f40); shared with the other empty functions.
// FUNCTION: LEGORACERS2 0x479030 FOLDED
cOverlayTextureManager::~cOverlayTextureManager()
{
}
