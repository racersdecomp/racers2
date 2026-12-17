#include "speedconv.h"
#include "gamestatics.h"
#include "unk0x684.h"

#include "maths.h"
#include "mathmacros.h"
#include "random.h"
#include "terrain.h"
#include "mobilebody.h"
#include "controller.h"
#include "inputdevice.h"
#include "aisupervisor.h"
#include "camera.h"
#include <math.h>

#define AT(T, p, off) (*(T*) ((char*) (p) + (off)))

// Compiler-generated: the maths.h 2 pi initialiser (0x46fab0/0x46fac0, DOUBLE_PI at 0x571c68).

// Member inline for squared length in z,y,x order (rule X62/X63: keeps fst [d.m_z] and late pieces).
struct sShakerVec : Vector {
	float LengthSqZyx() const { return (m_z * m_z + m_y * m_y) + m_x * m_x; }
};

// FUNCTION: LEGORACERS2 0x46fb50
void cEffectCameraShaker::Update(float p_time)
{
	int i;

	// Age the entries and drop the expired ones.
	sUnk0x684Item* item = m_items;
	for (i = 0; i < m_count; i++, item++) {
		item->m_unk0x14 -= p_time;
		if (item->m_unk0x14 < 0.0f) {
			StopAShake(i);
			item--;
			i--;
		}
	}

	// Scale and accelerate the velocities.
	for (i = 0; i < m_count; i++) {
		item = &m_items[i];
		switch (item->m_kind) {
		case tShakeGlobalConstant:
		case tShakeLocalConstant:
			item->m_unk0x20 = item->m_unk0x1c;
			break;
		default:
			item->m_unk0x20 = (item->m_unk0x14 / item->m_unk0x10) * item->m_unk0x1c;
			break;
		}

		float scale = item->m_unk0x20 * 0.01f;
		cRandom* rnd = cRandom::GetRandomWrapper();
		float r = rnd->m_float1.rand();
		item->m_vel.m_x = ((r * scale + r * scale) - scale) + item->m_vel.m_x;

		cRandqfloat& f1 = cRandom::GetRandomWrapper()->m_float1; // named: orders the seed multiply as the original (X16) // UNSURE-REF: reference local reproduces original order; author intent unverified
		float r2 = (f1.FUN_inline_Next() - 1.0f) * scale;
		item->m_vel.m_y = ((r2 + r2) - scale) + item->m_vel.m_y;

		float r3 = (cRandom::GetRandomWrapper()->m_float1.FUN_inline_Next() - 1.0f) * scale;
		item->m_vel.m_z = ((r3 + r3) - scale) + item->m_vel.m_z;

		item->m_vel *= 0.8f;
	}

	// Sum the push on each car.
	for (i = 0; i < gpRaceData->m_numberOfRacers; i++) {
		cLegoRacer* kart = gpRaceData->m_pRacer[i];
		if (kart) {
			cCamera* car = kart->m_camera;
			if (car) {
				// zeroed by the constructor: sum's pieces are numbered at the add below, after push's (X16)
				Vector sum(0.0f, 0.0f, 0.0f);
				for (int j = 0; j < m_count; j++) {
					sUnk0x684Item* item = &m_items[j];
					sShakerVec push;
					if (item->m_kind >= tShakeLocalFading && item->m_kind <= tShakeLocalConstant) {
						sShakerVec d;
						d.Vector::operator=(item->m_pos);
						Vector* pos = car->GetPos();
						d -= *pos;
						float dist = d.LengthSqZyx();
						dist = (float) sqrt(dist);
						if (!(dist < item->m_unk0x18)) {
							continue;
						}

						float f = (item->m_unk0x18 - dist) / item->m_unk0x18;
						push.Vector::operator=(item->m_vel);
						push *= item->m_unk0x20;
						push *= f;
					}
					else {
						float s = item->m_unk0x20;
						push.Vector::operator=(item->m_vel);
						push *= s;
					}

					sum += push;

					// Rumble on the first frame of an entry.
					if (kart->m_racerControl == 1) {
						cController* record = gpControlInterface->GetController(kart, 0, 0, 1);
						if (record) {
							cInputDevice* device = record->GetRealDevice();
							if (device && device->IsAForceFeedbackDevice()) {
								if (p_time + item->m_unk0x14 == item->m_unk0x10) {
									cInputDevice* rumble = kart->m_forceFeedback.m_device;
									float life = item->m_unk0x10;
									if (rumble) {
										float mag = (float) sqrt(push.LengthSqZyx());
										if (mag >= 0.05f) {
											float t = (mag - 0.05f) * 1.0526316f;
											if (t < 0.3f) {
												t = 0.3f;
											}
											else if (t > 1.0f) {
												t = 1.0f;
											}

											rumble->ApplyRumble(FSUB(80.0f, t * 40.0f), t, life);
										}
									}
								}
							}
						}
					}
				}

				car->m_shakeDelta = sum;
			}
		}
	}
}

// FUNCTION: LEGORACERS2 0x46ff90
void cEffectCameraShaker::StartGlobalShake(float p_a, float p_b, cLegoRacer* p_c)
{
	sUnk0x684Item* item = GetNextShake();
	if (item) {
		item->m_unk0x14 = item->m_unk0x10 = p_a;
		item->m_unk0x20 = item->m_unk0x1c = p_b;
		item->m_kind = tShakeGlobalFading;
		Vector zero;
		zero.m_x = 0;
		zero.m_y = 0;
		zero.m_z = 0;
		item->m_vel = zero;
		item->m_unk0x30 = p_c;
	}
}

// FUNCTION: LEGORACERS2 0x470000
void cEffectCameraShaker::MakeAShake(int p_kind, Vector& p_pos, float p_a, float p_b, float p_c, cLegoRacer* p_d)
{
	sUnk0x684Item* item = GetNextShake();
	if (item) {
		Vector zero;
		zero.m_x = 0;
		zero.m_y = 0;
		zero.m_z = 0;
		item->m_kind = p_kind;
		item->m_pos = p_pos;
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
void cEffectCameraShaker::StopAShake(int p_index)
{
	m_count--;
	m_items[p_index] = m_items[m_count];
}
