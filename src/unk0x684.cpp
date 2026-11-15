#include "unk0x684.h"

#include "maths.h"
#include "random.h"
#include "terrain.h"
#include <math.h>

#define AT(T, p, off) (*(T*) ((char*) (p) + (off)))

// Compiler-generated: the maths.h 2 pi initialiser (0x46fab0/0x46fac0, g_twoPi at 0x571c68).

// 0x46fad0 / 0x46fae0 is the initialiser of the sName24 "noname" at 0x571c70; 0x46faf0 / 0x46fb00
// and 0x46fb20 / 0x46fb30 initialise the floats at 0x571c60 and 0x571c64.
// GLOBAL: LEGORACERS2 0x571c70
sName24 g_unk0x571c70 = sName24("noname");

// GLOBAL: LEGORACERS2 0x571c60
float g_unk0x571c60 = 1.0f / 0.5f;

// GLOBAL: LEGORACERS2 0x571c64
float g_unk0x571c64 = 1.0f / 0.25f;

// FUNCTION: LEGORACERS2 0x46fb50
void cUnk0x684::FUN_0046fb50(float p_time)
{
	int i;

	// Age the entries and drop the expired ones.
	for (i = 0; i < m_count; i++) {
		sUnk0x684Item* item = &m_items[i];
		float remaining = item->m_unk0x14;
		item->m_unk0x14 = remaining - p_time;
		if (remaining - p_time < 0.0f) {
			FUN_004700b0(i);
			i--;
		}
	}

	// Scale and accelerate the velocities.
	for (i = 0; i < m_count; i++) {
		sUnk0x684Item* item = &m_items[i];
		if (item->m_kind == 2 || item->m_kind == 4) {
			item->m_unk0x20 = item->m_unk0x1c;
		}
		else {
			item->m_unk0x20 = (item->m_unk0x14 / item->m_unk0x10) * item->m_unk0x1c;
		}

		float scale = item->m_unk0x20 * 0.01f;
		float r = FUN_004b99b0()->m_float1.FUN_0043bcb0();
		item->m_vel.m_x = ((r * scale + r * scale) - scale) + item->m_vel.m_x;

		float r2 = (FUN_004b99b0()->m_float1.FUN_inline_Next() - 1.0f) * scale;
		item->m_vel.m_y = ((r2 + r2) - scale) + item->m_vel.m_y;

		float r3 = (FUN_004b99b0()->m_float1.FUN_inline_Next() - 1.0f) * scale;
		item->m_vel.m_z = ((r3 + r3) - scale) + item->m_vel.m_z;

		item->m_vel.m_x = item->m_vel.m_x * 0.8f;
		item->m_vel.m_y = item->m_vel.m_y * 0.8f;
		item->m_vel.m_z = item->m_vel.m_z * 0.8f;
	}

	// Sum the push on each car.
	sGameState* state = g_unk0x53e3c0;
	for (int player = 0; player < state->m_count; player++) {
		char* kart = (char*) state->m_players[player];
		if (!kart) {
			continue;
		}

		char* car = AT(char*, kart, 0xa8);
		if (!car) {
			continue;
		}

		float sumX = 0.0f;
		float sumY = 0.0f;
		float sumZ = 0.0f;
		for (int j = 0; j < m_count; j++) {
			sUnk0x684Item* item = &m_items[j];
			float pushX;
			float pushY;
			float pushZ;

			if (item->m_kind < 3 || item->m_kind > 4) {
				float scale = item->m_unk0x20;
				pushX = item->m_vel.m_x * scale;
				pushY = item->m_vel.m_y * scale;
				pushZ = item->m_vel.m_z * scale;
			}
			else {
				sVec3 itemPos = item->m_pos;
				void** posObject = (void**) (car + 0x58);
				float* pos = ((float* (__fastcall*) (void*, int)) ((void**) *posObject)[5])(posObject, 0);
				float dx = itemPos.m_x - pos[0];
				float dy = itemPos.m_y - pos[1];
				float dz = itemPos.m_z - pos[2];
				float dist = sqrt(dx * dx + dy * dy + dz * dz);
				if (!(dist < item->m_unk0x18)) {
					continue;
				}

				float f = (item->m_unk0x18 - dist) / item->m_unk0x18;
				float scale = item->m_unk0x20;
				pushZ = scale * item->m_vel.m_z;
				pushX = scale * item->m_vel.m_x * f;
				pushY = item->m_vel.m_y * scale * f;
				pushZ = pushZ * f;
			}

			sumX = sumX + pushX;
			sumY = sumY + pushY;
			sumZ = sumZ + pushZ;

			// Rumble on the first frame of an entry.
			if (AT(int, kart, 0x68) != 1) {
				continue;
			}

			cControllerRecord* record = g_unk0x54a330->FUN_004b7f60(kart, 0, 0, 1);
			if (!record) {
				continue;
			}

			cControllerInputDevice* device = record->FUN_004b7dd0();
			if (!device || !device->VTable0x24() || !(p_time + item->m_unk0x14 == item->m_unk0x10)) {
				continue;
			}

			void** effect = AT(void**, kart, 0x1f0);
			if (!effect) {
				continue;
			}

			float mag = sqrt(pushX * pushX + pushY * pushY + pushZ * pushZ);
			if (mag < 0.05f) {
				continue;
			}

			float t = (mag - 0.05f) * 1.0526316f;
			if (t < 0.3f) {
				t = 0.3f;
			}
			else if (t > 1.0f) {
				t = 1.0f;
			}

			((void(__stdcall*)(void*, float, float, float)) ((void**) *effect)[0x40 / 4])(
				effect, 80.0f - t * 40.0f, t, item->m_unk0x10);
		}

		AT(float, car, 0x330) = sumX;
		AT(float, car, 0x334) = sumY;
		AT(float, car, 0x338) = sumZ;
	}
}

// FUNCTION: LEGORACERS2 0x46ff90
void cUnk0x684::FUN_0046ff90(float p_a, float p_b, float p_c)
{
	sUnk0x684Item* item = FUN_00470090();
	if (item) {
		item->m_unk0x14 = item->m_unk0x10 = p_a;
		item->m_unk0x20 = item->m_unk0x1c = p_b;
		item->m_kind = 1;
		sVec3 zero;
		zero.m_x = 0;
		zero.m_y = 0;
		zero.m_z = 0;
		item->m_vel = zero;
		item->m_unk0x30 = p_c;
	}
}

// FUNCTION: LEGORACERS2 0x470000
void cUnk0x684::FUN_00470000(int p_kind, const sVec3* p_pos, float p_a, float p_b, float p_c, float p_d)
{
	sUnk0x684Item* item = FUN_00470090();
	if (item) {
		sVec3 zero;
		zero.m_x = 0;
		zero.m_y = 0;
		zero.m_z = 0;
		item->m_kind = p_kind;
		item->m_pos = *p_pos;
		item->m_unk0x10 = p_a;
		item->m_unk0x14 = p_a;
		item->m_unk0x18 = p_b;
		item->m_unk0x1c = p_c;
		item->m_unk0x20 = p_c;
		item->m_vel = zero;
		item->m_unk0x30 = p_d;
	}
}

// FUNCTION: LEGORACERS2 0x470090
sUnk0x684Item* cUnk0x684::FUN_00470090()
{
	if (m_count == 32) {
		return 0;
	}

	return &m_items[m_count++];
}

// FUNCTION: LEGORACERS2 0x4700b0
void cUnk0x684::FUN_004700b0(int p_index)
{
	m_count--;
	m_items[p_index] = m_items[m_count];
}
