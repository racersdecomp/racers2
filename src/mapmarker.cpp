#include "speedconv.h"
#include "mapmarker.h"
#include "gamestatics.h"
#include "aisupervisor.h" // cLegoRacer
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
// GLOBAL: LEGORACERS2 0x56bb00
static float g_unkInvQuarter2 = 1.0f / g_unkQuarter2;

// GLOBAL: LEGORACERS2 0x56bb08
cRegisterMapMarker g_mapMarkerFactory = cRegisterMapMarker("cMapMarker");

// GLOBAL: LEGORACERS2 0x53fb90
cObjectFactory* g_unk0x53fb90 = &g_mapMarkerFactory;

// FUNCTION: LEGORACERS2 0x42d1e0
cObject* cRegisterMapMarker::MakeGameObj(int p_unused, sObjectDesc* p_desc)
{
	if ((p_desc->m_flags & 4) != 4) {
		p_desc->m_flags |= 4;
	}

	return new cMapMarker(p_desc);
}

// Distance between two points on the ground plane; both points lose their height.
static inline float FUN_inline_FlatDistance(Vector& p_a, Vector& p_b)
{
	p_a.m_y = 0.0f;
	p_b.m_y = 0.0f;
	Vector d = p_a;
	d -= p_b;
	return sqrtf(d.m_x * d.m_x + (d.m_y * d.m_y + d.m_z * d.m_z));
}

// Whether all four marker slots are filled.
static inline int FUN_inline_AllFound(cMapMarker** p_markers)
{
	for (int i = 0; i < 4; i++) {
		if (p_markers[i] == 0) {
			return 0;
		}
	}

	return 1;
}

// Builds the map projection of the HUD from the world bounds and the markers "cMapMarker1" ..
// "cMapMarker19" of the current map: marker 1 is the origin corner, marker 2 the corner along the
// first edge, marker 3 the opposite corner.
// FUNCTION: LEGORACERS2 0x42d270
void cHUDManager::CalcMapParameters()
{
	cMapMarker* markers[4];
	markers[0] = 0;
	markers[1] = 0;
	markers[2] = 0;
	markers[3] = 0;
	int n = 0;
	do {
		char name[24] = "cMapMarker";
		n++;
		sprintf(name, "cMapMarker%d", n);
		cMapMarker* marker = (cMapMarker*) FUN_004a37f0(&String24(name), 0, 0);
		if (marker && marker->m_unk0x64 == gpRaceData->m_unk0x10) {
			markers[marker->m_index - 1] = marker;
		}

	} while (n < 20 && !FUN_inline_AllFound(markers));

	Vector a;
	Vector b;
	Vector c;
	a.m_x = 0.0f;
	b.m_x = 1.0f;
	a.m_z = 0.0f;
	b.m_z = 1.0f;
	c.m_x = 2.0f;
	c.m_z = 2.0f;
	cTerrain2* bounds = (cTerrain2*) gpRaceData->m_unk0x48;
	if (bounds) {
		Vector d;
		a = *bounds->GetPmin(&d);
		c = *bounds->GetPmax(&d);
		b.m_x = a.m_x;
		b.m_z = c.m_z;
	}

	if (markers[0]) {
		a = markers[0]->m_pos;
	}

	if (markers[1]) {
		b = markers[1]->m_pos;
	}

	if (markers[2]) {
		c = markers[2]->m_pos;
	}

	m_origin.m_x = a.m_x;
	m_origin.m_y = a.m_z;
	float lenBC = FUN_inline_FlatDistance(c, b);
	float lenAB = FUN_inline_FlatDistance(a, b);
	float dx = c.m_x - a.m_x;
	float dz = c.m_z - a.m_z;
	float inv = 1.0f / (dz * dz + dx * dx);
	m_unk0x3d4 = (dx * lenBC - dz * lenAB) * inv;
	m_unk0x3d8 = (dx * lenAB + dz * lenBC) * inv;
	float ratio = lenAB / lenBC;

	sVec2* size;
	if (g_unk0x554450 != 5) {
		size = m_positions.GetHUDPosition(0xf);
	}
	else {
		size = m_positions.GetHUDPosition(0x42);
	}

	m_size = *size;

	float shape = m_size.m_y / m_size.m_x;
	float aspect = 0.75f;
	if (gpRaceData->m_splitMode == 1) {
		aspect = 0.375f;
	}
	else if (gpRaceData->m_splitMode == 2) {
		aspect = 1.5f;
	}

	if (aspect * shape < ratio) {
		m_size.m_x = (aspect * m_size.m_y) / ratio;
	}
	else {
		m_size.m_y = (ratio * m_size.m_x) / aspect;
	}

	m_scaleX = m_size.m_x / lenBC;
	m_scaleY = m_size.m_y / lenAB;
}

// FUNCTION: LEGORACERS2 0x42d5f0
void cHUDManager::FUN_0042d5f0(const Vector* p_pos, sVec2* p_out)
{
	FUN_inline_Rotate(p_pos->m_x, p_pos->m_y, p_pos->m_z, p_out);
	p_out->m_x = m_scaleX * p_out->m_x;
	p_out->m_y = m_scaleY * p_out->m_y;

	if (p_out->m_x < 0.0f) {
		p_out->m_x = 0.0f;
	}
	else if (p_out->m_x > m_size.m_x) {
		p_out->m_x = m_size.m_x;
	}

	if (p_out->m_y < 0.0f) {
		p_out->m_y = 0.0f;
	}
	else if (p_out->m_y > m_size.m_y) {
		p_out->m_y = m_size.m_y;
	}

	p_out->m_x = p_out->m_x - m_size.m_x * 0.5f;
	p_out->m_y = p_out->m_y - m_size.m_y * 0.5f;
}

// Four colour bytes built in the argument list of the sprite colour call.
struct sDotColour {
	sDotColour(unsigned char p_r, unsigned char p_g, unsigned char p_b, unsigned char p_a)
		: m_r(p_r), m_g(p_g), m_b(p_b), m_a(p_a)
	{
	}

	unsigned char m_r;
	unsigned char m_g;
	unsigned char m_b;
	unsigned char m_a;
};

// The map dots of the players: one overlay sprite per player (m_sprites[18 + i]), placed at the
// player's map position and coloured by whether it is this HUD's player.
// FUNCTION: LEGORACERS2 0x42d6e0
void cHUD::UpdateMap()
{
	if (g_unk0x554450 != 5) {
		cCheckPointSupervisor* supervisor = g_unk0x554474->m_unk0x64;
		for (int i = 0; i < gpRaceData->m_numPlayers; i++) {
			cOverlay* dot = m_sprites[0x12 + i];
			cRacerGhostCar* replay = ((cLegoRacer*) gpRaceData->m_players[i])->m_unk0x11c;
			if (replay && replay->m_unk0x46530 == 2 && replay->m_unk0x00 == 0) {
				dot->SetVisibility(0);
			}
			else {
				dot->SetVisibility(1);
				if (i >= 0 && i < supervisor->m_racerCount && &supervisor->m_racers[i] != 0) {
					cCheckPointObjectInfo* racer = &supervisor->m_racers[i];
					Vector pos = *racer->m_racer->GetPos();
					sVec2 screen;
					m_manager->FUN_0042d5f0(&pos, &screen);
					cHUDManager* mgr = m_manager; // match-only: G9 (an inline accessor in the original?)
					screen += *mgr->m_positions.GetHUDPosition(0xe);
					dot->SetPosition(&screen);
					if (racer == m_unk0x68) {
						dot->SetColour((unsigned int*) &sDotColour(0xff, 0, 0, 0xff));
					}
					else {
						dot->SetColour((unsigned int*) &sDotColour(0xff, 0xff, 0xff, 0xff));
					}
				}
			}
		}
	}
	else {
		for (int i = 0; i < gpRaceData->m_numPlayers; i++) {
			Vector pos = *((cLegoRacer*) gpRaceData->m_players[i])->VTable0x54();
			sVec2 screen;
			m_manager->FUN_0042d5f0(&pos, &screen);
			cHUDManager* mgr = m_manager; // match-only: G9
			screen += *mgr->m_positions.GetHUDPosition(0x3a);
			m_sprites[0x12 + i]->SetPosition(&screen);
			if (m_unk0x64 == (cHudCar*) gpRaceData->m_players[i]) {
				m_sprites[0x12 + i]->SetColour((unsigned int*) &sDotColour(0, 0, 0xff, 0xff));
			}
			else {
				m_sprites[0x12 + i]->SetColour((unsigned int*) &sDotColour(0xff, 0xff, 0xff, 0xff));
			}
		}
	}
}
