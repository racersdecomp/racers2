#include "speedconv.h"
#include "maths.h"
#include "anmcache.h"

#include "memmanager.h"

// Compilation unit 0x4f6820 - 0x4f6dd0: one track of the animation master (cAnimPlayer, anmcache.h).
// 0x4f6820 (jmp thunk) / 0x4f6830: dynamic initialiser of this unit's copy of DOUBLE_PI (0x6e4ea0),
// from maths.h. Not annotated.

// A vector built by an inline constructor (the original keeps the temporary's stores).
struct sAnimVec3 : public Vector {
	sAnimVec3(float p_x, float p_y, float p_z)
	{
		m_x = p_x;
		m_y = p_y;
		m_z = p_z;
	}
};

// FUNCTION: LEGORACERS2 0x4f6840
cAnimPlayer::cAnimPlayer(int p_numBones)
{
	m_anim = 0;
	m_numBones = p_numBones;
	m_entry = 0;
	m_speed = 0.0f;
	m_pose.m_frame = 0.0f;
	m_pose.m_unk0x10 = sAnimVec3(0.0f, 0.0f, 0.0f);
	cMemorySystem* mm = cMemorySystem::GetMemorySys();
	m_pose.m_rots = (Quaternion*) mm->GetMemory(m_numBones << 4, "Frame Quat space for animplayer");
}

// FUNCTION: LEGORACERS2 0x4f68a0
cAnimPlayer::~cAnimPlayer()
{
	cMemorySystem* mm = cMemorySystem::GetMemorySys();
	mm->Free(m_pose.m_rots);
}

// Starts playing an animation at its first frame.
// FUNCTION: LEGORACERS2 0x4f68c0
void cAnimPlayer::Activate(sAnmEntry* p_anim, float p_speed, float p_weight)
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
static inline void FUN_inline_AnimAccum(Vector& p_io, const float* p_v, float p_s)
{
	p_io.m_x = p_s * p_v[0] + p_io.m_x;
	p_io.m_y = p_s * p_v[1] + p_io.m_y;
	p_io.m_z = p_s * p_v[2] + p_io.m_z;
}

// FUNCTION: LEGORACERS2 0x4f68f0
void cAnimPlayer::UpdateAnim(float p_dt, int p_flag)
{
	float frames = m_entry->m_unk0x130;
	float step = m_entry->m_unk0x138 * m_speed * p_dt;
	if (step != 0.0f) {
		float pos = m_pose.m_frame;
		pos += step;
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
				Vector* a = (Vector*) (base + stride * frame);
				if (entry->m_unk0x124 & 1) {
					m_pose.m_pos = FUN_inline_Vec3(0.0f, 0.0f, 0.0f);
					a++;
					m_pose.m_unk0x10 = *a;
					m_pose.m_unk0x10 *= m_speed;
				}
				else {
					m_pose.m_pos = *a;
					a++;
					m_pose.m_unk0x10 = FUN_inline_Vec3(0.0f, 0.0f, 0.0f);
				}

				if (p_flag) {
					Quaternion* src = (Quaternion*) (a + 1);
					Quaternion* dst = m_pose.m_rots;
					for (int n = m_numBones; n > 0; n--) {
						*dst = *src;
						dst++;
						src++;
					}
				}
			}
			else {
				Vector* a = (Vector*) (base + stride * frame);
				Vector* b = (Vector*) (base + stride * next);
				if (entry->m_unk0x124 & 1) {
					float end = pos + step;
					m_pose.m_pos = FUN_inline_Vec3(0.0f, 0.0f, 0.0f);
					a++;
					b++;
					sAnimVec3 sum(0.0f, 0.0f, 0.0f);
					float t = pos;
					if (pos < end) {
						do {
							float span = end - t;
							if (span > 1.0f) {
								span = 1.0f;
							}

							int index = FUN_inline_FloatToInt(t);
							float whole = (float) index;
							if (whole > t) {
								whole -= 1.0f;
								index--;
							}

							float left = (whole + 1.0f) - t;
							if (span > left) {
								span = left;
							}

							FUN_inline_AnimAccum(sum, (float*) (base + index * stride + 0xc), span);
							t = span + t;
							if (t >= frames) {
								t -= frames;
								end -= frames;
							}
						} while (t < end);
					}

					sum *= m_speed / step;
					m_pose.m_unk0x10 = sum;
				}
				else {
					Vector p;
					p.m_x = w * a->m_x;
					p.m_y = w * a->m_y;
					p.m_z = w * a->m_z;
					float w2 = 1.0f - w;
					p.m_x = w2 * b->m_x + p.m_x;
					p.m_y = w2 * b->m_y + p.m_y;
					p.m_z = w2 * b->m_z + p.m_z;
					a++;
					m_pose.m_pos = p;
					m_pose.m_unk0x10 = FUN_inline_Vec3(0.0f, 0.0f, 0.0f);
					b++;
				}

				if (p_flag) {
					Quaternion* qa = (Quaternion*) (a + 1);
					Quaternion* qb = (Quaternion*) (b + 1);
					Quaternion* dst = m_pose.m_rots;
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
							dst->LinearInterpolatation(*qa, *qb, w);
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
void cAnimPlayer::FUN_004f6dc0()
{
	m_pose.m_frame = 0.0f;
}
