#include "mapmarker.h"
#include "gamestatics.h"
#include "aisupervisor.h" // cAIObject
#include "racemanager.h"
#include "checkpoint.h"

#include <math.h>
#include <stdio.h>
#include "engineconsts.h"

// Static initialisers: 0x42d0b0/0x42d0c0 (2 pi, from maths.h), 0x42d0d0/0x42d0e0, 0x42d0f0/0x42d100,
// 0x42d120/0x42d130 (gamestatics.h), 0x42d150/0x42d160, 0x42d180/0x42d190 (the two values
// below), 0x42d1b0/0x42d1c0 (the factory).

// GLOBAL: LEGORACERS2 0x5306ac
static const float g_unkEight = 0.8f;
static float g_unkBlend = g_unkEight * 3.0f - g_unkEight;
// GLOBAL: LEGORACERS2 0x5306b0
static const float g_unkQuarter2 = 0.25f;
static float g_unkInvQuarter2 = 1.0f / g_unkQuarter2;

// GLOBAL: LEGORACERS2 0x56bb08
cMapMarkerFactory g_mapMarkerFactory = cMapMarkerFactory("cMapMarker");

// GLOBAL: LEGORACERS2 0x53fb90
cObjectFactory* g_unk0x53fb90 = &g_mapMarkerFactory;

// FUNCTION: LEGORACERS2 0x42d1e0
cObject* cMapMarkerFactory::FUN_004a3e60(int p_unused, sObjectDesc* p_desc)
{
	if ((p_desc->m_flags & 4) != 4) {
		p_desc->m_flags |= 4;
	}

	return new cMapMarker(p_desc);
}

// Builds the map projection of the HUD from the world bounds and the markers "cMapMarker1" ..
// "cMapMarker19" of the current map: marker 1 is the origin corner, marker 2 the corner along the
// first edge, marker 3 the opposite corner.
// FUNCTION: LEGORACERS2 0x42d270
void cHudManager::FUN_0042d270()
{
	cMapMarker* markers[4];
	markers[0] = 0;
	markers[1] = 0;
	markers[2] = 0;
	markers[3] = 0;
	int n = 0;
	while (1) {
		char name[36] = "cMapMarker";
		n++;
		sprintf(name, "cMapMarker%d", n);
		cMapMarker* marker = (cMapMarker*) FUN_004a37f0(&sName24(name), 0, 0);
		if (marker && marker->m_unk0x64 == g_unk0x53e3c0->m_unk0x10) {
			markers[marker->m_index - 1] = marker;
		}

		if (n >= 20) {
			break;
		}

		int j = 0;
		while (markers[j] != 0) {
			j++;
			if (j >= 4) {
				goto done;
			}
		}
	}

done:
	float ax = 0.0f;
	float az = 0.0f;
	float bz = 1.0f;
	float cx = 2.0f;
	float cz = 2.0f;
	float bx = g_unk0x52f2d0;
	if (g_unk0x53e3c0->m_unk0x48) {
		sVec3 extent;
		sUnk0x4faef0Owner* bounds = (sUnk0x4faef0Owner*) g_unk0x53e3c0->m_unk0x48;
		ax = bounds->FUN_004c4140(&extent)->m_x;
		az = bounds->FUN_004c4140(&extent)->m_z;
		cx = bounds->FUN_004c41a0(&extent)->m_x;
		cz = bounds->FUN_004c41a0(&extent)->m_z;
		bz = cz;
		bx = ax;
	}

	if (markers[0]) {
		ax = markers[0]->m_pos.m_x;
		az = markers[0]->m_pos.m_z;
	}

	if (markers[1]) {
		bx = markers[1]->m_pos.m_x;
		bz = markers[1]->m_pos.m_z;
	}

	if (markers[2]) {
		cx = markers[2]->m_pos.m_x;
		cz = markers[2]->m_pos.m_z;
	}

	m_originX = ax;
	m_originY = az;
	float lenBC = sqrtf((cx - bx) * (cx - bx) + (cz - bz) * (cz - bz) + 0.0f);
	float dz = az - bz;
	float lenAB = sqrtf((ax - bx) * (ax - bx) + dz * dz + 0.0f);
	float dx = cx - ax;
	float dy = cz - az;
	float inv = g_unk0x52f2d0 / (dx * dx + dy * dy);
	m_unk0x3d4 = (dx * lenBC - dy * lenAB) * inv;
	m_unk0x3d8 = (dy * lenBC + dx * lenAB) * inv;
	float ratio = lenAB / lenBC;

	float* size = (float*) m_positions.FUN_0042dd40(g_unk0x554450 == 5 ? 0x42 : 0xf);
	m_width = size[0];
	m_height = size[1];

	float aspect = 0.75f;
	if (g_unk0x53e3c0->m_splitMode == 1) {
		aspect = 0.375f;
	}
	else if (g_unk0x53e3c0->m_splitMode == 2) {
		aspect = 1.5f;
	}

	if (ratio <= aspect * (m_height / m_width)) {
		m_height = (ratio * m_width) / aspect;
	}
	else {
		m_width = (aspect * m_height) / ratio;
	}

	m_scaleX = m_width / lenBC;
	m_scaleY = m_height / lenAB;
}

// FUNCTION: LEGORACERS2 0x42d5f0
void cHudManager::FUN_0042d5f0(const sVec3* p_pos, float* p_out)
{
	FUN_inline_Rotate(p_pos->m_x, p_pos->m_y, p_pos->m_z, p_out);
	p_out[0] = m_scaleX * p_out[0];
	p_out[1] = m_scaleY * p_out[1];

	if (p_out[0] < 0.0f) {
		p_out[0] = 0.0f;
	}
	else if (p_out[0] > m_width) {
		p_out[0] = m_width;
	}

	if (p_out[1] < 0.0f) {
		p_out[1] = 0.0f;
	}
	else if (p_out[1] > m_height) {
		p_out[1] = m_height;
	}

	p_out[0] = p_out[0] - m_width * 0.5f;
	p_out[1] = p_out[1] - m_height * 0.5f;
}

// The map dots of the players: one overlay sprite per player (m_sprites[18 + i]), placed at the
// player's map position and coloured by whether it is this HUD's player.
// FUNCTION: LEGORACERS2 0x42d6e0
void cHud::FUN_0042d6e0()
{
	if (g_unk0x554450 != 5) {
		int i = 0;
		cCheckPointSupervisor* supervisor = g_unk0x554474->m_unk0x64;
		if (g_unk0x53e3c0->m_numPlayers > 0) {
			sOverlaySprite** sprite = &m_sprites[0x12];
			sRacerProgress* racer = supervisor->m_racers;
			int offset = 0x28;
			do {
				cAIObject* player = (cAIObject*) g_unk0x53e3c0->m_players[i];
				cAIReplay* replay = player->m_unk0x11c;
				sOverlaySprite* dot = *sprite;
				if (replay && replay->m_unk0x46530 == 2 && replay->m_unk0x00 == 0) {
					dot->FUN_004b2e20(0);
				}
				else {
					dot->FUN_004b2e20(1);
					if (offset >= 0x28 && i < supervisor->m_racerCount && racer) {
						sVec3 pos = *racer->m_racer->GetPos();
						float screen[2];
						m_manager->FUN_0042d5f0(&pos, screen);
						float* spot = (float*) m_manager->m_positions.FUN_0042dd40(0xe);
						screen[0] = screen[0] + spot[0];
						screen[1] = screen[1] + spot[1];
						dot->FUN_004b2e40((sVec2*) screen);
						unsigned char* color;
						unsigned char red[4];
						unsigned char white[4];
						if (racer == m_unk0x68) {
							red[0] = 0xff;
							red[1] = 0;
							red[2] = 0;
							red[3] = 0xff;
							color = red;
						}
						else {
							white[0] = 0xff;
							white[1] = 0xff;
							white[2] = 0xff;
							white[3] = 0xff;
							color = white;
						}

						dot->FUN_004b3040((unsigned int*) color);
					}
				}

				sprite++;
				i++;
				offset += 4;
				racer++;
			} while (i < g_unk0x53e3c0->m_numPlayers);
		}
	}
	else {
		int i = 0;
		if (g_unk0x53e3c0->m_numPlayers > 0) {
			int offset = 0x28;
			sOverlaySprite** sprite = &m_sprites[0x12];
			do {
				sVec3 pos = *((cAIObject*) g_unk0x53e3c0->m_players[i])->VTable0x54();
				float screen[2];
				m_manager->FUN_0042d5f0(&pos, screen);
				float* spot = (float*) m_manager->m_positions.FUN_0042dd40(0x3a);
				screen[0] = screen[0] + spot[0];
				screen[1] = screen[1] + spot[1];
				(*sprite)->FUN_004b2e40((sVec2*) screen);
				unsigned char* color;
				unsigned char blue[4];
				unsigned char white[4];
				if (m_unk0x64 == (cHudCar*) g_unk0x53e3c0->m_players[i]) {
					blue[0] = 0;
					blue[1] = 0;
					blue[2] = 0xff;
					blue[3] = 0xff;
					color = blue;
				}
				else {
					white[0] = 0xff;
					white[1] = 0xff;
					white[2] = 0xff;
					white[3] = 0xff;
					color = white;
				}

				(*sprite)->FUN_004b3040((unsigned int*) color);
				i++;
				offset += 4;
				sprite++;
			} while (i < g_unk0x53e3c0->m_numPlayers);
		}
	}
}
