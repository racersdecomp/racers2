#include "maths.h"
#include "anmcache.h"

#include "memmanager.h"

// Compilation unit 0x4f6820 - 0x4f6dd0: one track of the animation master (cAnimTrack, anmcache.h).
// 0x4f6820 (jmp thunk) / 0x4f6830: dynamic initialiser of this unit's copy of g_twoPi (0x6e4ea0),
// from maths.h. Not annotated.

// A vector built by an inline constructor (the original keeps the temporary's stores).
struct sAnimVec3 : public sVec3 {
	sAnimVec3(float p_x, float p_y, float p_z)
	{
		m_x = p_x;
		m_y = p_y;
		m_z = p_z;
	}
};

// FUNCTION: LEGORACERS2 0x4f6840
cAnimTrack::cAnimTrack(int p_numBones)
{
	m_anim = 0;
	m_numBones = p_numBones;
	m_entry = 0;
	m_speed = 0.0f;
	m_pose.m_frame = 0.0f;
	m_pose.m_unk0x10 = sAnimVec3(0.0f, 0.0f, 0.0f);
	cMemManager* mm = cMemManager::GetInstance();
	m_pose.m_rots = (sQuat*) mm->Alloc(m_numBones << 4, "Frame Quat space for animplayer");
}

// FUNCTION: LEGORACERS2 0x4f68a0
cAnimTrack::~cAnimTrack()
{
	cMemManager* mm = cMemManager::GetInstance();
	mm->Free(m_pose.m_rots);
}

// Starts playing an animation at its first frame.
// FUNCTION: LEGORACERS2 0x4f68c0
void cAnimTrack::FUN_004f68c0(sAnmEntry* p_anim, float p_speed, float p_weight)
{
	m_entry = p_anim;
	m_speed = p_speed;
	m_weight = p_weight;
	m_pose.m_frame = 0.0f;
	m_anim = 1;
}

// Advances the track by p_dt seconds (wrapping around the animation) and computes the pose at the
// new frame: the position, the root motion velocity (when the animation stores velocities rather
// than positions) and, when p_flag is set, the bone rotations, blended between the two frames
// around the current time.
// FUNCTION: LEGORACERS2 0x4f68f0
void cAnimTrack::FUN_004f68f0(float p_dt, int p_flag)
{
	float frames = m_entry->m_unk0x130;
	float step = m_entry->m_unk0x138 * m_speed * p_dt;
	if (step != 0.0f) {
		float pos = step + m_pose.m_frame;
		if (pos < 0.0f) {
			do {
				pos += frames;
			} while (pos < 0.0f);
		}

		if (pos >= frames) {
			do {
				pos -= frames;
			} while (pos >= frames);
		}

		m_pose.m_frame = pos;
		if (m_weight != 0.0f) {
			int frame = FUN_inline_FloatToInt(pos);
			if ((float) frame > pos) {
				frame--;
			}

			sAnmEntry* entry = m_entry;
			int next = frame + 1;
			float w = 1.0f - (pos - (float) frame);
			if (next >= entry->m_unk0x12c) {
				next = 0;
			}

			char* base = (char*) entry->m_data;
			int stride = entry->m_unk0x134;
			if (next == frame) {
				float* a = (float*) (base + stride * frame);
				if (entry->m_unk0x124 & 1) {
					m_pose.m_pos = FUN_inline_Vec3(0.0f, 0.0f, 0.0f);
					m_pose.m_unk0x10 = *(sVec3*) (a + 3);
					m_pose.m_unk0x10 *= m_speed;
				}
				else {
					m_pose.m_pos = *(sVec3*) a;
					m_pose.m_unk0x10 = FUN_inline_Vec3(0.0f, 0.0f, 0.0f);
				}

				if (p_flag) {
					sQuat* src = (sQuat*) (a + 6);
					sQuat* dst = m_pose.m_rots;
					for (int n = m_numBones; n > 0; n--) {
						*dst = *src;
						dst++;
						src++;
					}
				}
			}
			else {
				float* a = (float*) (base + stride * frame);
				float* b = (float*) (base + stride * next);
				if (entry->m_unk0x124 & 1) {
					float end = pos + step;
					m_pose.m_pos = FUN_inline_Vec3(0.0f, 0.0f, 0.0f);
					sVec3 sum = FUN_inline_Vec3(0.0f, 0.0f, 0.0f);
					p_dt = pos;
					if (pos < end) {
						do {
							float span = end - p_dt;
							if (span > 1.0f) {
								span = 1.0f;
							}

							int index = FUN_inline_FloatToInt(p_dt);
							float whole = (float) index;
							if (whole > p_dt) {
								whole -= 1.0f;
								index--;
							}

							float left = (whole + 1.0f) - p_dt;
							if (span > left) {
								span = left;
							}

							float* v = (float*) (base + index * stride + 0xc);
							sum.m_x = span * v[0] + sum.m_x;
							sum.m_y = span * v[1] + sum.m_y;
							sum.m_z = span * v[2] + sum.m_z;
							p_dt = span + p_dt;
							if (p_dt >= frames) {
								p_dt -= frames;
								end -= frames;
							}
						} while (p_dt < end);
					}

					sum *= m_speed / step;
					m_pose.m_unk0x10 = sum;
				}
				else {
					sVec3 p;
					p.m_x = w * a[0];
					p.m_y = w * a[1];
					p.m_z = w * a[2];
					float w2 = 1.0f - w;
					p.m_x = w2 * b[0] + p.m_x;
					p.m_y = w2 * b[1] + p.m_y;
					p.m_z = w2 * b[2] + p.m_z;
					m_pose.m_pos = p;
					m_pose.m_unk0x10 = FUN_inline_Vec3(0.0f, 0.0f, 0.0f);
				}

				if (p_flag) {
					sQuat* qa = (sQuat*) (a + 6);
					sQuat* qb = (sQuat*) (b + 6);
					sQuat* dst = m_pose.m_rots;
					if (w == 1.0f) {
						for (int n = m_numBones; n > 0; n--) {
							*dst = *qa;
							dst++;
							qa++;
						}
					}
					else if (w == 0.0f) {
						for (int n = m_numBones; n > 0; n--) {
							*dst = *qb;
							dst++;
							qb++;
						}
					}
					else {
						for (int n = m_numBones; n > 0; n--) {
							dst->FUN_004a5780(*qa, *qb, w);
							dst++;
							qa++;
							qb++;
						}
					}
				}
			}
		}
	}
}


// FUNCTION: LEGORACERS2 0x4f6dc0
void cAnimTrack::FUN_004f6dc0()
{
	m_pose.m_frame = 0.0f;
}
