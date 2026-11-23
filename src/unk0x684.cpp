#include "speedconv.h"
#include "unk0x684.h"

#include "maths.h"
#include "random.h"
#include "terrain.h"
#include <math.h>

#define AT(T, p, off) (*(T*) ((char*) (p) + (off)))

// Compiler-generated: the maths.h 2 pi initialiser (0x46fab0/0x46fac0, g_twoPi at 0x571c68).

// 0x46fad0 / 0x46fae0 is the initialiser of the String24 "noname" at 0x571c70; 0x46faf0 / 0x46fb00
// and 0x46fb20 / 0x46fb30 initialise the floats at 0x571c60 and 0x571c64.
// GLOBAL: LEGORACERS2 0x571c70
String24 g_unk0x571c70 = String24("noname");

// Divided at start-up from this unit's half (.data) / quarter (.rdata), so the inverse lives in .bss
// (the gamestatics.h pattern, D15).
// GLOBAL: LEGORACERS2 0x5473a4
float g_unk0x5473a4 = 0.5f;

// GLOBAL: LEGORACERS2 0x571c60
float g_unk0x571c60 = 1.0f / g_unk0x5473a4;

// Divided at start-up from this unit's half (.data) / quarter (.rdata), so the inverse lives in .bss
// (the gamestatics.h pattern, D15).
// GLOBAL: LEGORACERS2 0x532c3c
extern const float g_unk0x532c3c = 0.25f;

// GLOBAL: LEGORACERS2 0x571c64
float g_unk0x571c64 = 1.0f / g_unk0x532c3c;

// FUNCTION: LEGORACERS2 0x46fb50
void cEffectCameraShaker::Update(float p_time)
{
	int i;

	// Age the entries and drop the expired ones.
	for (i = 0; i < m_count; i++) {
		m_items[i].m_unk0x14 -= p_time;
		if (m_items[i].m_unk0x14 < 0.0f) {
			FUN_004700b0(i);
			i--;
		}
	}

	// Scale and accelerate the velocities.
	for (i = 0; i < m_count; i++) {
		sUnk0x684Item* item = &m_items[i];
		switch (item->m_kind) {
		case 2:
		case 4:
			item->m_unk0x20 = item->m_unk0x1c;
			break;
		default:
			item->m_unk0x20 = (item->m_unk0x14 / item->m_unk0x10) * item->m_unk0x1c;
			break;
		}

		float scale = item->m_unk0x20 * 0.01f;
		cRandom* rnd = GetRandomWrapper();
		float r = rnd->m_float1.rand();
		item->m_vel.m_x = ((r * scale + r * scale) - scale) + item->m_vel.m_x;

		float r2 = (GetRandomWrapper()->m_float1.FUN_inline_Next() - 1.0f) * scale;
		item->m_vel.m_y = ((r2 + r2) - scale) + item->m_vel.m_y;

		float r3 = (GetRandomWrapper()->m_float1.FUN_inline_Next() - 1.0f) * scale;
		item->m_vel.m_z = ((r3 + r3) - scale) + item->m_vel.m_z;

		item->m_vel *= 0.8f;
	}

	// Sum the push on each car.
	for (int player = 0; player < gpRaceData->m_count; player++) {
		sUnk0x684Kart* kart = (sUnk0x684Kart*) gpRaceData->m_players[player];
		if (kart) {
			sUnk0x684Car* car = kart->m_unk0xa8;
			if (car) {
				Vector sum;
				sum.m_x = 0.0f;
				sum.m_y = 0.0f;
				sum.m_z = 0.0f;
				for (int j = 0; j < m_count; j++) {
					sUnk0x684Item* item = &m_items[j];
					Vector push;
					if (item->m_kind >= 3 && item->m_kind <= 4) {
						Vector d = item->m_pos;
						Vector* pos = car->m_unk0x58.VTable0x14();
						d.m_x = d.m_x - pos->m_x;
						d.m_y = d.m_y - pos->m_y;
						d.m_z = d.m_z - pos->m_z;
						float dist = sqrt(d.m_x * d.m_x + d.m_y * d.m_y + d.m_z * d.m_z);
						if (!(dist < item->m_unk0x18)) {
							continue;
						}

						float f = (item->m_unk0x18 - dist) / item->m_unk0x18;
						push = item->m_vel;
						push *= item->m_unk0x20;
						push *= f;
					}
					else {
						float s = item->m_unk0x20;
						push = item->m_vel;
						push *= s;
					}

					sum.m_x = sum.m_x + push.m_x;
					sum.m_y = sum.m_y + push.m_y;
					sum.m_z = sum.m_z + push.m_z;

					// Rumble on the first frame of an entry.
					if (kart->m_unk0x68 == 1) {
						cController* record = gpControlInterface->GetController(kart, 0, 0, 1);
						if (record) {
							cControllerInputDevice* device = record->GetRealDevice();
							if (device && device->VTable0x24()) {
								if (p_time + item->m_unk0x14 == item->m_unk0x10) {
									cUnk0x684Rumble* rumble = kart->m_unk0x1f0;
									float life = item->m_unk0x10;
									if (rumble) {
										float mag = sqrt(push.m_x * push.m_x + push.m_y * push.m_y + push.m_z * push.m_z);
										if (mag >= 0.05f) {
											float t = (mag - 0.05f) * 1.0526316f;
											if (t < 0.3f) {
												t = 0.3f;
											}
											else if (t > 1.0f) {
												t = 1.0f;
											}

											rumble->VTable0x40(80.0f - t * 40.0f, t, life);
										}
									}
								}
							}
						}
					}
				}

				car->m_unk0x330 = sum;
			}
		}
	}
}

// FUNCTION: LEGORACERS2 0x46ff90
void cEffectCameraShaker::StartGlobalShake(float p_a, float p_b, float p_c)
{
	sUnk0x684Item* item = GetNextShake();
	if (item) {
		item->m_unk0x14 = item->m_unk0x10 = p_a;
		item->m_unk0x20 = item->m_unk0x1c = p_b;
		item->m_kind = 1;
		Vector zero;
		zero.m_x = 0;
		zero.m_y = 0;
		zero.m_z = 0;
		item->m_vel = zero;
		item->m_unk0x30 = p_c;
	}
}

// FUNCTION: LEGORACERS2 0x470000
void cEffectCameraShaker::MakeAShake(int p_kind, const Vector* p_pos, float p_a, float p_b, float p_c, float p_d)
{
	sUnk0x684Item* item = GetNextShake();
	if (item) {
		Vector zero;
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
sUnk0x684Item* cEffectCameraShaker::GetNextShake()
{
	if (m_count == 32) {
		return 0;
	}

	return &m_items[m_count++];
}

// FUNCTION: LEGORACERS2 0x4700b0
void cEffectCameraShaker::FUN_004700b0(int p_index)
{
	m_count--;
	m_items[p_index] = m_items[m_count];
}
