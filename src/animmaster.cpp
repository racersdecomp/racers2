#include "speedconv.h"
#include "animmaster.h"

#include "file.h"
#include "maths.h"
#include "memmanager.h"

#include <string.h>

// 0x4c5190 / 0x4c51a0: maths.h initialiser thunk (not annotated).

// FUNCTION: LEGORACERS2 0x4c51b0
cAnimMaster::cAnimMaster(sAnimOwner* p_owner, void* p_animList) : cObject(7, 0, 0)
{
	m_owner = p_owner;
	p_owner->m_animMaster = this;
	m_animList = p_animList;
}

// FUNCTION: LEGORACERS2 0x4c51f0
int cAnimMaster::VTable0x50()
{
	return sizeof(cAnimMaster);
}

// 0x4c5200: scalar deleting destructor (compiler-generated).

// SYNTHETIC: LEGORACERS2 0x4c5200
// cAnimMaster::`scalar deleting destructor'

// FUNCTION: LEGORACERS2 0x4c5220
cAnimMaster::~cAnimMaster()
{
}

// FUNCTION: LEGORACERS2 0x4c5230
void cAnimMaster::InitialiseObject()
{
	cObject::InitialiseObject();
	m_numBones = m_owner->m_numBones;
	cMemorySystem* mm = cMemorySystem::GetMemorySys();
	m_pose.m_rots = (Quaternion*) mm->GetMemory(m_numBones << 4, "QSpace for anim master");

	for (int i = 0; i < 4; i++) {
		m_tracks[i] = new cAnimPlayer(m_numBones);
	}

	m_cache = cAnimHandler::GetHandler();
	SetupAllAnimsInSkeleton();
	ActivateAllAnims();
	m_mode = 2;
	m_runState = 0;
	m_runSpeed = 1.0f;
}

// FUNCTION: LEGORACERS2 0x4c52e0
void cAnimMaster::ShutDownObject()
{
	FreeAllAnims();
	cAnimHandler::FreeHandler();

	for (int i = 3; i >= 0; i--) {
		delete m_tracks[i];
	}

	cMemorySystem* mm = cMemorySystem::GetMemorySys();
	mm->Free(m_pose.m_rots);
	cObject::ShutDownObject();
}

// Flag bits cleared through the word's address (a method of a flags word, as sMiniFigFlags has): the
// value is then a one-use temporary of the scratch rotation and the owner pointer keeps eax.
static inline void FUN_inline_ClearFlag(unsigned int* p_flags, unsigned int p_mask)
{
	*p_flags &= ~p_mask;
}

// FUNCTION: LEGORACERS2 0x4c5340
int cAnimMaster::VTable0x18(float p_dt)
{
	int snap;

	switch (m_mode) {
	case 2:
		ProcessAutoAnimation(p_dt);
	case 1:
		break;
	default:
		return 0;
	}

	snap = 0;
	if (m_owner->m_flags & 0x4000) {
		FUN_inline_ClearFlag(&m_owner->m_flags, 0x4000);
		snap = 1;
	}

	ProcessActiveAnims(p_dt, snap);
	BlendActiveAnims(snap);
	return 1;
}

// FUNCTION: LEGORACERS2 0x4c53a0
void cAnimMaster::SetupAllAnimsInSkeleton()
{
	char* list;
	if (!m_animList) {
		cFile file(m_owner->m_animFile, 0, 0);
		int size = file.FUN_004a22c0();
		list = (char*) cMemorySystem::GetMemorySys()->GetMemory(size, "ANIMMASTER buffer");
		file.FUN_004a2290(list, size, 1);
	}
	else {
		list = (char*) m_animList;
	}

	m_numAnims = *(int*) (list + 0x18);
	char* name = list + *(int*) (list + 0x1c);
	int length = strlen(m_owner->m_animFile);
	int slash = 0;
	int i;
	for (i = 0; i < length; i++) {
		if (m_owner->m_animFile[i] == '\\') {
			slash = i;
		}
	}

	slash = slash > 0 ? slash + 1 : 0;

	char dir[256];
	strcpy(dir, m_owner->m_animFile);
	dir[slash] = 0;

	for (i = 0; i < m_numAnims; i++) {
		String24 animName(name);
		m_anims[i] = m_cache->SetupAnimation(dir, &animName, 0);
		name += 0x20;
	}

	if (!m_animList) {
		cMemorySystem::GetMemorySys()->Free(list);
	}

	m_animList = 0;
}

// FUNCTION: LEGORACERS2 0x4c54f0
void cAnimMaster::ActivateAllAnims()
{
	for (int i = 0; i < m_numAnims; i++) {
		m_cache->ActivateAnim(m_anims[i]);
	}
}

// FUNCTION: LEGORACERS2 0x4c5530
void cAnimMaster::FreeAllAnims()
{
	for (int i = m_numAnims - 1; i >= 0; i--) {
		m_cache->FreeAnim(m_anims[i]);
	}
}

// FUNCTION: LEGORACERS2 0x4c5560
int cAnimMaster::FindAnimationID(const char* p_name, int p_unused)
{
	String24 name(p_name);

	for (int i = 0; i < m_numAnims; i++) {
		if (name.FUN_inline_Equals(&m_cache->m_entries[m_anims[i]].m_name)) {
			return m_anims[i];
		}
	}

	return -1;
}

// FUNCTION: LEGORACERS2 0x4c55f0
void cAnimMaster::InitAnimIntoSlot(const char* p_name, int p_track)
{
	cAnimPlayer* track = m_tracks[p_track];
	int anim = FindAnimationID(p_name, 1);
	track->Activate(&m_cache->m_entries[anim], 1.0f, 1.0f);
}

// FUNCTION: LEGORACERS2 0x4c5640
void cAnimMaster::InitAnimIDIntoSlot(int p_anim, int p_track)
{
	m_tracks[p_track]->Activate(&m_cache->m_entries[p_anim], 1.0f, 1.0f);
}

// FUNCTION: LEGORACERS2 0x4c5680
void cAnimMaster::StopAnim(int p_track)
{
	m_tracks[p_track]->m_anim = 0;
}

// FUNCTION: LEGORACERS2 0x4c56a0
void cAnimMaster::SetManualParameters(int p_track, float p_speed, float p_weight, int p_unused)
{
	cAnimPlayer* track = m_tracks[p_track];
	track->m_speed = p_speed;
	track->m_weight = p_weight;
}

// FUNCTION: LEGORACERS2 0x4c56c0
void cAnimMaster::SetManualSpeed(int p_track, float p_speed)
{
	m_tracks[p_track]->m_speed = p_speed;
}

// FUNCTION: LEGORACERS2 0x4c56e0
void cAnimMaster::SetAnimBlend(float p_weight, int p_track)
{
	m_tracks[p_track]->m_weight = p_weight;
}

// FUNCTION: LEGORACERS2 0x4c5700
float cAnimMaster::FUN_004c5700(int p_track)
{
	return m_tracks[p_track]->m_weight;
}

// FUNCTION: LEGORACERS2 0x4c5720
void cAnimMaster::SetManualBlend(float p_weight)
{
	m_tracks[0]->m_weight = p_weight;
	m_tracks[1]->m_weight = 1.0f - p_weight;
}

// FUNCTION: LEGORACERS2 0x4c5750
void cAnimMaster::ProcessActiveAnims(float p_dt, int p_flag)
{
	for (int i = 0; i < 4; i++) {
		if (m_tracks[i]->m_anim) {
			m_tracks[i]->UpdateAnim(p_dt, p_flag);
		}
	}
}

// FUNCTION: LEGORACERS2 0x4c5790
void cAnimMaster::ResetAnimations()
{
	for (int i = 0; i < 4; i++) {
		if (m_tracks[i]->m_anim) {
			m_tracks[i]->FUN_004f6dc0();
		}
	}

	if (m_mode == 2) {
		m_runState = 0;
	}
}

// FUNCTION: LEGORACERS2 0x4c57d0
void cAnimMaster::BlendActiveAnims(int p_flag)
{
	cAnimPlayer* active[4];
	float weights[4];
	int count = 0;

	for (int i = 0; i < 4; i++) {
		cAnimPlayer* track = m_tracks[i];
		if (track->m_anim) {
			float weight = track->m_weight;
			if (weight > 0.0f) {
				weights[count] = weight;
				active[count] = track;
				count++;
			}
		}
	}

	if (count == 0) {
		return;
	}

	if (count == 1) {
		FUN_004c58c0(p_flag, active[0]);
		return;
	}

	float total = weights[0];
	for (int j = 1; j < count; j++) {
		total += weights[j];
		float t = 1.0f - (1.0f / total) * weights[j];
		if (j == 1) {
			BlendTwoFrames(&active[0]->m_pose, &active[1]->m_pose, t, p_flag);
		}
		else {
			BlendTwoFrames(&m_pose, &active[j]->m_pose, t, p_flag);
		}
	}

	FUN_004c58c0(p_flag, 0);
}

// FUNCTION: LEGORACERS2 0x4c58c0
void cAnimMaster::FUN_004c58c0(int p_flag, cAnimPlayer* p_track)
{
	m_owner->m_flags |= 1;
	sAnimBone* bones = m_owner->m_bones;

	Vector pos;
	Vector unk;
	Quaternion* rots;
	if (p_track == 0) {
		pos = m_pose.m_pos;
		unk = m_pose.m_unk0x10;
		rots = m_pose.m_rots;
	}
	else {
		pos = p_track->m_pose.m_pos;
		unk = p_track->m_pose.m_unk0x10;
		rots = p_track->m_pose.m_rots;
	}

	m_owner->m_pos = pos;
	m_owner->m_unk0x1f8 = unk;

	if (p_flag) {
		for (int i = m_numBones; i > 0; i--) {
			bones->m_rot = *rots;
			bones++;
			rots++;
		}
	}
}

// FUNCTION: LEGORACERS2 0x4c59b0
void cAnimMaster::BlendTwoFrames(sAnimPose* p_a, sAnimPose* p_b, float p_t, int p_flag)
{
	float u = 1.0f - p_t;

	Vector pos;
	pos.m_x = p_t * p_a->m_pos.m_x;
	pos.m_y = p_t * p_a->m_pos.m_y;
	pos.m_z = p_t * p_a->m_pos.m_z;
	pos.m_x = (u * p_b->m_pos.m_x) + pos.m_x;
	pos.m_y = (u * p_b->m_pos.m_y) + pos.m_y;
	pos.m_z = (u * p_b->m_pos.m_z) + pos.m_z;

	Vector unk;
	unk.m_x = p_t * p_a->m_unk0x10.m_x;
	unk.m_y = p_t * p_a->m_unk0x10.m_y;
	unk.m_z = p_t * p_a->m_unk0x10.m_z;
	unk.m_x = (u * p_b->m_unk0x10.m_x) + unk.m_x;
	unk.m_y = (u * p_b->m_unk0x10.m_y) + unk.m_y;
	unk.m_z = (u * p_b->m_unk0x10.m_z) + unk.m_z;

	m_pose.m_pos = pos;
	m_pose.m_unk0x10 = unk;

	if (p_flag) {
		Quaternion* a = p_a->m_rots;
		int n = m_numBones;
		Quaternion* dst = m_pose.m_rots;
		Quaternion* b = p_b->m_rots;
		if (p_t == 1.0f) {
			for (; n > 0; n--) {
				*dst = *a;
				dst++;
				a++;
			}
		}
		else if (p_t == 0.0f) {
			for (; n > 0; n--) {
				*dst = *b;
				dst++;
				b++;
			}
		}
		else {
			for (; n > 0; n--) {
				dst->LinearInterpolatation(*a, *b, p_t);
				dst++;
				a++;
				b++;
			}
		}
	}
}

// FUNCTION: LEGORACERS2 0x4c5b50
void cAnimMaster::ProcessAutoAnimation(float p_dt)
{
	switch (m_runState) {
	case 1:
		break;
	default:
		InitAnimIntoSlot("RUN_LOOP", 0);
		SetManualSpeed(0, m_runSpeed);
		m_runState = 1;
	}
}
