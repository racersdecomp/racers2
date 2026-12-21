#include "Engine/Core/Speed Conversion.h"
#include "Engine/Core/maths.h"
#include "Engine/Animation/Anim Handler.h"

#include "Engine/Core/Memory.h"

// Compilation unit 0x4f6820 - 0x4f6dd0: one track of the animation master (cAnimPlayer, Anim Handler.h).
// 0x4f6820 (jmp thunk) / 0x4f6830: dynamic initialiser of this unit's copy of TWOPI (0x6e4ea0),
// from maths.h. Not annotated.


// FUNCTION: LEGORACERS2 0x4f6840
cAnimPlayer::cAnimPlayer(int p_numBones)
{
	m_Anim = 0;
	m_numBones = p_numBones;
	m_pEntry = 0;
	m_Speed = 0.0f;
	m_Pose.m_Frame = 0.0f;
	m_Pose.m_Velocity = Vector(0.0f, 0.0f, 0.0f);
	cMemorySystem* mm = cMemorySystem::GetMemorySys();
	m_Pose.m_pRots = (Quaternion*) mm->GetMemory(m_numBones << 4, "Frame Quat space for animplayer");
}

// FUNCTION: LEGORACERS2 0x4f68a0
cAnimPlayer::~cAnimPlayer()
{
	cMemorySystem* mm = cMemorySystem::GetMemorySys();
	mm->FreeMemory(m_Pose.m_pRots);
}

// Starts playing an animation at its first frame.
// FUNCTION: LEGORACERS2 0x4f68c0
void cAnimPlayer::Activate(sAnimLoaderEntry* p_anim, float p_speed, float p_weight)
{
	m_pEntry = p_anim;
	m_Speed = p_speed;
	m_Weight = p_weight;
	m_Pose.m_Frame = 0.0f;
	m_Anim = 1;
}

// Advances the track by p_dt seconds (wrapping around the animation) and computes the pose at the
// new frame: the position, the root motion velocity (when the animation stores velocities rather
// than positions) and, when p_flag is set, the bone rotations, blended between the two frames
// around the current time.
// UNSURE-NAME file-local helper: writing it out at the site does not reproduce the original.
static inline void AnimAccum(Vector& p_io, const float* p_v, float p_s) // HELPER-FIT
{
	p_io.x = p_s * p_v[0] + p_io.x;
	p_io.y = p_s * p_v[1] + p_io.y;
	p_io.z = p_s * p_v[2] + p_io.z;
}

// FUNCTION: LEGORACERS2 0x4f68f0
void cAnimPlayer::UpdateAnim(float p_dt, int p_flag)
{
	float frames = m_pEntry->m_Length;
	float step = m_pEntry->m_FrameRate * m_Speed * p_dt;
	if (step != 0.0f) {
		float pos = m_Pose.m_Frame;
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

		m_Pose.m_Frame = pos;
		if (m_Weight != 0.0f) {
			int frame = FloatToInt(pos);
			if ((float) frame > pos) {
				frame--;
			}

			sAnimLoaderEntry* entry = m_pEntry;
			int next = frame + 1;
			float w = 1.0f - (pos - (float) frame);
			if (next >= entry->m_numFrames) {
				next = 0;
			}

			char* base = (char*) entry->m_pData;
			int stride = entry->m_FrameSize;
			if (next == frame) {
				Vector* a = (Vector*) (base + stride * frame);
				if (entry->m_Flags & 1) {
					m_Pose.m_Pos = Vector(0.0f, 0.0f, 0.0f);
					a++;
					m_Pose.m_Velocity = *a;
					m_Pose.m_Velocity *= m_Speed;
				}
				else {
					m_Pose.m_Pos = *a;
					a++;
					m_Pose.m_Velocity = Vector(0.0f, 0.0f, 0.0f);
				}

				if (p_flag) {
					Quaternion* src = (Quaternion*) (a + 1);
					Quaternion* dst = m_Pose.m_pRots;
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
				if (entry->m_Flags & 1) {
					float end = pos + step;
					m_Pose.m_Pos = Vector(0.0f, 0.0f, 0.0f);
					a++;
					b++;
					Vector sum(0.0f, 0.0f, 0.0f);
					float t = pos;
					if (pos < end) {
						do {
							float span = end - t;
							if (span > 1.0f) {
								span = 1.0f;
							}

							int index = FloatToInt(t);
							float whole = (float) index;
							if (whole > t) {
								whole -= 1.0f;
								index--;
							}

							float left = (whole + 1.0f) - t;
							if (span > left) {
								span = left;
							}

							AnimAccum(sum, (float*) (base + index * stride + 0xc), span);
							t = span + t;
							if (t >= frames) {
								t -= frames;
								end -= frames;
							}
						} while (t < end);
					}

					sum *= m_Speed / step;
					m_Pose.m_Velocity = sum;
				}
				else {
					Vector p;
					p.x = w * a->x;
					p.y = w * a->y;
					p.z = w * a->z;
					float w2 = 1.0f - w;
					p.x = w2 * b->x + p.x;
					p.y = w2 * b->y + p.y;
					p.z = w2 * b->z + p.z;
					a++;
					m_Pose.m_Pos = p;
					m_Pose.m_Velocity = Vector(0.0f, 0.0f, 0.0f);
					b++;
				}

				if (p_flag) {
					Quaternion* qa = (Quaternion*) (a + 1);
					Quaternion* qb = (Quaternion*) (b + 1);
					Quaternion* dst = m_Pose.m_pRots;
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
void cAnimPlayer::ResetAnim()
{
	m_Pose.m_Frame = 0.0f;
}
