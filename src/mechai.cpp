#include "speedconv.h"
#include "gamestatics.h"
#include "startlights.h"
#include "mechai.h"
#include "mathmacros.h"

#include "aitrack.h" // (u12's aisupervisor.h)
#include "terrain.h"

#include <math.h>
#include <stdlib.h>

// Unit 0x4597b0 - 0x45b1d0 (see mechai.h). Static initialisers in order: 2 pi (0x4597c0, thunk
// 0x4597b0, from maths.h), NoName (0x4597e0), MF_IntoRunBlend (0x459800), MF_BuilderAnimBlend
// (0x459830), RS_PowerBias (0x459860), RS_PowerRate (0x459890) and the factory (0x4598c0). The
// thunks are not annotated.

#include "gamemanager.h" // gTheGameManager.m_gameState (game mode), gTheGameManager.m_pRaceManager (+0x64 the checkpoint supervisor)
#include "checkpoint.h"
#include "racemanager.h"


// The unit's constants, in the order of the original's data (0x53220c is the pi of maths.h, 0x532210 / 0x532214 the speedconv.h pair).

// GLOBAL: LEGORACERS2 0x532224
const float g_aiSteerDamping = 0.5f; // fraction of the lateral correction taken off the steering. UNSURE-NAME

// GLOBAL: LEGORACERS2 0x532228
const float g_unk0x9000 = 9.0f;

// GLOBAL: LEGORACERS2 0x53222c
const float g_unk0x0700 = 0.7f;

// GLOBAL: LEGORACERS2 0x532230
const float g_unk50 = 50.0f;

// GLOBAL: LEGORACERS2 0x532234
const float g_unk1p5 = 1.5f;

// GLOBAL: LEGORACERS2 0x532238
const float g_aiAvoidTime = 0.21f; // time spent in the avoiding state. UNSURE-NAME

// GLOBAL: LEGORACERS2 0x53223c
const float g_unk2p5 = 2.5f;

// GLOBAL: LEGORACERS2 0x532240
const float g_aiLowSpeed = 15.0f; // lower speed limit when cornering / in slow-down quads. UNSURE-NAME

// GLOBAL: LEGORACERS2 0x532244
const float g_aiHighSpeed = 30.0f; // upper speed limit in slow-down quads and when avoiding. UNSURE-NAME

// GLOBAL: LEGORACERS2 0x532248
const float g_aiTopSpeed = 45.0f; // top speed before the difficulty bonus. UNSURE-NAME

// GLOBAL: LEGORACERS2 0x53224c
const float g_unk20 = 20.0f;

// GLOBAL: LEGORACERS2 0x532250
const float g_unk5 = 5.0f;

// Object classes (cObject flags >> 13) that ExaminePerception tries to avoid, in order of preference:
// checkpoints (bonus objects), then obstacles (cars).
// GLOBAL: LEGORACERS2 0x532254
const int PerceptPriority[2] = {tAIDataCheckpoint, tAIDataObstacle};

// GLOBAL: LEGORACERS2 0x56f828
cRegisterMechAIObject g_mechAIObjectFactory = cRegisterMechAIObject("cMechAIObject");

// GLOBAL: LEGORACERS2 0x5435a8
cObjectFactory* pMechAIObj = &g_mechAIObjectFactory;

// FUNCTION: LEGORACERS2 0x4598e0
cObject* cRegisterMechAIObject::MakeGameObj(int p_unused, void* p_desc)
{
	return new cMechAIObject((sObjectDesc*) p_desc);
}

// FUNCTION: LEGORACERS2 0x459910
cMechAIObject::cMechAIObject(sObjectDesc* p_desc) : cLegoAIObject(p_desc)
{
}

// Sets the difficulty-scaled tuning and resets. cAIController's identical copy is folded into this one.
// FUNCTION: LEGORACERS2 0x459950 FOLDED
void cMechAIObject::InitialiseObject()
{
	cObject::InitialiseObject();
	m_skill = gpRaceData->m_currentDifficulty;
	m_powerSkill = gpRaceData->m_currentDifficulty;
	m_unk0x244 = 0.3f;
	m_unk0x250 = 1.0f;
	m_unk0x248 = 1.0f;
	ResetObject();
}

// FUNCTION: LEGORACERS2 0x4599a0
void cMechAIObject::ResetObject()
{
	m_radiusSq = 1400.0f;
	if (m_supervisor->m_count > 0) {
		m_section = m_supervisor->m_sections[0];
		m_quad = 0;
	}

	float f = g_aiTopSpeed * 0.5f;
	float scaled = f * gpRaceData->m_currentDifficulty;
	m_maxSpeed = scaled + f;
	m_state = tAIStateWaiting;
	m_stateTimer = 10000.0f;
	m_dir = Vector(0.0f, 0.0f, 1.0f);
	m_forward = 1;
	m_locked = 1;
	m_aiReachedTarget = 1;
	m_tick = 1;
	m_speed = 0.0f;
	m_sameQuadTime = 0.0f;
	m_unk0x2ac = 0;
	m_unk0x2c4 = 0;
	m_wrongWayTime = 0.0f;
	m_unk0x2d8 = 0.0f;
	m_checkpointTestTime = 0.0f;
	m_saveTimer = 0.0f;
	m_target = 0;
	sAINear* entry = m_near;
	for (; entry != &m_near[32]; entry++) {
		entry->m_dist = 0.0f;
		entry->m_dot = 0.0f;
		entry->m_body = 0;
	}

	m_nearCount = 0;
	m_input.SetBit0(0);
	m_input.SetBit1(0);
	m_input.SetBit2(0);
	m_input.m_d[0] = 0;
	m_input.m_d[1] = 0;
}

// FUNCTION: LEGORACERS2 0x459ab0
void cMechAIObject::StartSequenceInitiated()
{
	m_stateTimer = RS_PowerWindowTime * 4.0f;
}

// The per-frame update: cAIController::UpdateObject without the weapon timer.
// FUNCTION: LEGORACERS2 0x459ad0
int cMechAIObject::UpdateObject(float p_time)
{
	if (gTheGameManager.m_gameState == tGSFoyer) {
		return 0;
	}

	m_checkpointTestTime += p_time;
	m_saveTimer -= p_time;
	if (m_saveTimer < 0.0f) {
		m_savedPos = *m_car->GetPos();
		m_savedRot = *m_car->GetRot();
		m_saveTimer = 2.0f;
	}

	m_tick++;
	if (m_tick & 1) {
		Matrix* matrix = m_car->GetMatrix();
		Vector dir;
		dir.m_x = matrix->Get(2);
		dir.m_y = matrix->Get(5);
		dir.m_z = matrix->Get(8);
		m_vel = m_car->GetVel();
		if (m_supervisor->m_count > 0 && m_section != 0) {
			m_lastSection = m_section;
			m_lastQuad = m_quad;
			m_supervisor->FindNextPoint(&m_section, &m_quad, *m_car->GetPos(), dir, m_forward, 0, 0);
		}

		if (m_vel.GetLengthSquared() < 0.001f) {
			m_speed = 0.0f;
		}
		else {
			m_speed = m_vel.Normalise();
		}
	}

	if (m_tick == 0x19) {
		m_tick = 0;
	}

	if (m_supervisor->m_count > 0 && m_section != 0) {
		float limit = m_section->m_speedLimit;
		if (m_car->GetPos()->m_y < limit) {
			m_lastSection = m_section;
			m_lastQuad = m_quad;
			m_supervisor->FindWhereIAm(&m_section, &m_quad, *m_car->GetPos());
			float limit2 = m_section->m_speedLimit;
			if (m_car->GetPos()->m_y < limit2 - 100.0f) {
				PinkMe();
			}
		}
	}

	if (m_tick == 1) {
		PerceiveEnvironment();
	}

	if (m_tick == 9) {
		if (gTheGameManager.m_gameState == tGSRace) {
			CheckpointTest(m_checkpointTestTime);
		}

		m_checkpointTestTime = 0.0f;
	}

	if (m_tick == 0x11 && m_locked == 0) {
		ExaminePerception();
	}

	switch (m_state) {
	case tAIStateRecovering:
		Recovering();
		break;
	case tAIStateAvoiding:
	case 5:
	case 6:
		m_stateTimer -= p_time;
		if (m_stateTimer < 0.0f) {
			m_state = tAIStateDriving;
			m_locked = 0;
		}
		break;
	}

	if (m_state != tAIStateWaiting && m_state != tAIStateRecovering && m_supervisor->m_count > 0 && m_section != 0) {
		if (m_lastSection == m_section && m_lastQuad == m_quad) {
			m_sameQuadTime += p_time;
		}
		else {
			m_sameQuadTime = 0.0f;
		}
	}
	if (m_state == tAIStateWaiting) {
		m_stateTimer -= p_time;
		if (m_stateTimer < 0.0f) {
			m_state = tAIStateDriving;
			m_locked = 0;
		}
	}
	else if (m_sameQuadTime > g_unk2p5) {
		m_input.m_d[0] = 0x7f;
		m_input.SetBit0(0);
		m_input.SetBit2(1);
		PinkMe();
		m_sameQuadTime = 0.0f;
	}
	else {
		DecideWhereToGo(p_time);
	}

	if (m_unk0x2d8 > 0.0f) {
		m_unk0x2d8 -= p_time;
	}
	else {
		m_input.SetBit3(0);
	}
	return 1;
}

// Steering decision, as cAIController::DecideWhereToGo with this unit's constants.
// FUNCTION: LEGORACERS2 0x459ed0
void cMechAIObject::DecideWhereToGo(float p_time)
{
	sAIQuadRec* quad = 0;
	if (m_supervisor->m_count > 0 && m_section != 0) {
		quad = &m_section->m_quads[m_quad];
	}

	Vector target;
	if (m_state == tAIStateDriving) {
		Matrix* matrix = m_car->GetMatrix();
		Vector forward = Vector(matrix->m_m[0][2], matrix->m_m[1][2], matrix->m_m[2][2]);
		if (m_supervisor->m_count > 0 && m_section != 0) {
			m_supervisor->GetAverageCurve(&m_section, &m_quad, *m_car->GetPos(), m_forward, target, 0, forward);
		}
		else {
			target = m_dir;
		}
	}
	else {
		target = m_dir;
	}

	Matrix* matrix = m_car->GetMatrix();
	Vector fwd;
	fwd.m_x = matrix->Get(2);
	fwd.m_y = matrix->Get(5);
	fwd.m_z = matrix->Get(8);
	fwd.m_y = 0.0f;
	target.m_y = 0.0f;
	if (FUN_inline_LenXZ(target) < 0.001f) {
		target = Vector(0.0f, 0.0f, 1.0f);
	}

	if (FUN_inline_LenXZ(fwd) < 0.001f) {
		fwd = Vector(0.0f, 0.0f, 1.0f);
	}

	fwd.Normalise();
	target.Normalise();
	float dot = FUN_inline_Dot(target, fwd);
	if (dot > 1.0f) {
		dot = 1.0f;
	}
	else if (dot < -1.0f) {
		dot = -1.0f;
	}

	float steer = (float) sqrt(1.0f - dot);
	matrix = m_car->GetMatrix();
	fwd.m_x = matrix->Get(0);
	fwd.m_y = matrix->Get(3);
	fwd.m_z = matrix->Get(6);
	fwd.m_y = 0.0f;
	if (FUN_inline_LenXZ(fwd) < 0.001f) {
		fwd = Vector(1.0f, 0.0f, 0.0f);
	}

	fwd.Normalise();
	float side = FUN_inline_Dot(target, fwd);
	if (side < 0.0f) {
		steer = -steer;
	}

	if (m_state == tAIStateDriving && quad != 0) {
		fwd = quad->m_pos;
		fwd -= *m_car->GetPos();
		fwd.m_y = 0.0f;
		Vector qdir = quad->m_dir;
		if (m_forward == 0) {
			qdir.m_x = -qdir.m_x;
			qdir.m_z = -qdir.m_z;
		}

		Vector perp;
		FUN_inline_Perp(perp, qdir);
		perp.Normalise();
		float lat = FUN_inline_Dot(perp, fwd);
		float dist;
		float w0 = quad->m_width0;
		float w1 = quad->m_width1;
		if (lat >= 0.0f) {
			dist = lat;
			if (m_forward != 0) {
				dot = dist / w0;
			}
			else {
				dot = dist / w1;
			}

			steer = steer + (dot - g_aiSteerDamping * dot);
		}
		else {
			dist = -lat;
			if (m_forward != 0) {
				dot = dist / w1;
			}
			else {
				dot = dist / w0;
			}

			steer = steer - (dot - g_aiSteerDamping * dot);
		}

		if (dist < g_unk0x9000 && dot > g_unk0x0700 && m_speed > g_aiLowSpeed) {
			m_input.SetBit1(1);
			steer = (m_unk0x244 + 1.0f) * steer;
			m_stateTimer = p_time + m_stateTimer;
		}
		else if (dot > 1.0f) {
			m_input.SetBit0(0);
			steer = (m_unk0x244 + 1.0f) * steer;
			m_stateTimer = p_time + m_stateTimer;
		}
		else {
			m_input.SetBit1(0);
			m_input.SetBit0(1);
			m_input.SetBit2(0);
			m_stateTimer = 0.0f;
		}

		unsigned short extra = quad->m_slowDown;
		if (extra > 0) {
			float f = 1.0f - (float) extra * 0.00125f;
			float lo = (g_aiTopSpeed - g_aiLowSpeed) * f + g_aiLowSpeed;
			float hi = (g_aiTopSpeed - g_aiHighSpeed) * f + g_aiHighSpeed;
			if (m_speed > hi) {
				m_input.SetBit1(1);
			}
			else if (m_speed > lo) {
				m_input.SetBit0(0);
			}
		}

		if (m_speed > m_maxSpeed) {
			m_input.SetBit0(0);
		}

		if (m_stateTimer > g_unk1p5) {
			m_lastSection = m_section;
			m_lastQuad = m_quad;
			m_supervisor->FindWhereIAm(&m_section, &m_quad, *m_car->GetPos());
			m_state = tAIStateRecovering;
		}
	}

	float out = steer;
	if (out < -1.0f) {
		out = -1.0f;
	}
	else if (out > 1.0f) {
		out = 1.0f;
	}

	m_input.m_d[0] = (signed char) (out * 127.0f);
}

// State 7 (recovering): steer towards the centre of the current quad until the car is within the
// quad's width again, then go back to state 1. Called from the update of both classes.
// FUNCTION: LEGORACERS2 0x45a4e0 FOLDED
void cMechAIObject::Recovering()
{
	if (m_supervisor->m_count > 0 && m_section != 0) {
		sAIQuadRec* quad = &m_section->m_quads[m_quad];
		m_sameQuadTime += (FMUL(cMobilePhysics::DeltaTime, 0.2f));
		m_dir = quad->m_pos;
		Vector carPos = *m_car->GetPos();
		carPos.m_y -= 4.0f;
		m_dir -= carPos;
		if (m_dir.GetLengthSquared() < 0.001f) {
			m_dir = Vector(0.0f, 0.0f, 1.0f);
		}

		float dist = m_dir.Normalise();
		float width = __min(quad->m_width0, quad->m_width1);
		if (dist < width) {
			m_state = tAIStateDriving;
			m_sameQuadTime = 0.0f;
		}
		else if (width * 4.0f > dist) {
			dist = (dist - width) / (width * 3.0f);
			Matrix* matrix = m_car->GetMatrix();
			Vector fwd;
			fwd.Set(matrix->m_m[0][2], matrix->m_m[1][2], matrix->m_m[2][2]);
			Vector track;
			m_supervisor->GetAverageCurve(&m_section, &m_quad, *m_car->GetPos(), m_forward, track, 0, fwd);
			track.m_x = (1.0f - dist) * track.m_x;
			track.m_y = (1.0f - dist) * track.m_y;
			track.m_z = (1.0f - dist) * track.m_z;
			m_dir.m_x = dist * m_dir.m_x;
			m_dir.m_y = dist * m_dir.m_y;
			m_dir.m_z = dist * m_dir.m_z;
			m_dir += track;
		}
	}

	m_input.SetBit0(1);
	m_input.SetBit1(0);
	m_input.SetBit2(0);
}

// Choose which nearby object to avoid, see cAIController::ExaminePerception.
// FUNCTION: LEGORACERS2 0x45a740
void cMechAIObject::ExaminePerception()
{
	if ((unsigned char) m_car->GetControl().GetAIData() == tAIDataRacerCar && m_nearCount != 0) {
		if (m_nearCount > 1) {
			int swapped;
			do {
				swapped = 0;
				for (int i = 0; i < m_nearCount - 1; i++) {
					if (m_near[i].m_dot < m_near[i + 1].m_dot) {
						swapped = 1;
						sAINear tmp = m_near[i + 1];
						m_near[i + 1] = m_near[i];
						m_near[i] = tmp;
					}
				}
			} while (swapped);
		}

		cAtomPhysics* oldTarget = m_target;
		for (int k = 0; k < 2; k++) {
			int found = 0;
			int i = 0;
			while (i < m_nearCount) {
				cAtomPhysics* body = m_near[i].m_body;
				char cls = (char) body->m_owner->GetControl().GetAIData();
				m_target = body;
				if (cls == PerceptPriority[k]) {
					switch (cls) {
					case tAIDataCheckpoint:
						if (m_near[i].m_dist < m_radiusSq * 0.5f) {
							found = DoCheckpointInteraction();
						}
						break;
					case tAIDataObstacle:
						if (m_near[i].m_dist < m_radiusSq * 0.5f) {
							found = DoObstacleAvoid();
						}
						break;
					default:
						found = 0;
						break;
					}
				}

				if (found != 0) {
					i = m_nearCount;
				}
				else {
					i++;
				}
			}

			if (found != 0) {
				return;
			}
		}

		m_target = oldTarget;
	}
}

// Start an avoidance manoeuvre around the car m_target. Returns 1 if one was started.
// FUNCTION: LEGORACERS2 0x45a8c0
int cMechAIObject::DoObstacleAvoid()
{
	if (m_speed < g_unk5) {
		return 0;
	}

	Vector tp = *m_target->GetPos();
	float radius = m_target->m_owner->m_radius;
	float d = ApproxCollisionPredict(tp, radius);
	if (d > 1.0f) {
		return 0;
	}

	float gap = 1.0f - d;
	tp = *m_target->GetPos();
	Vector* carPos = m_car->GetPos();
	tp.m_x = tp.m_x - carPos->m_x;
	tp.m_y = tp.m_y - carPos->m_y;
	tp.m_z = tp.m_z - carPos->m_z;
	Matrix* matrix = m_car->GetMatrix();
	Vector fwd;
	fwd.Set(matrix->m_m[0][2], matrix->m_m[1][2], matrix->m_m[2][2]);
	Vector dir;
	if (m_state == tAIStateDriving && m_supervisor->m_count > 0 && m_section != 0) {
		m_supervisor->GetAverageCurve(&m_section, &m_quad, *m_car->GetPos(), m_forward, dir, 0, fwd);
	}
	else {
		dir = fwd;
	}

	Vector perp;
	Vector up;
	up.m_x = 0.0f;
	up.m_y = 1.0f;
	up.m_z = 0.0f;
	perp.Cross(up, tp);
	perp.Normalise();
	float angle = (perp.Dot(dir) < 0.0f) ? -((g_pi * (1.0f / 180.0f)) * g_unk50) : (g_pi * (1.0f / 180.0f)) * g_unk50;

	float scale = gap * 0.5f;
	scale = scale + 0.5f;
	RotVectorAroundAnAxis(dir, up, scale * angle, 0);
	m_dir = dir;
	m_state = tAIStateAvoiding;
	m_stateTimer = g_aiAvoidTime;
	m_input.SetBit0(1);
	m_input.SetBit1(0);
	m_input.SetBit2(0);
	if (m_speed > g_aiHighSpeed) {
		if (gap > 0.5f) {
			m_input.SetBit0(0);
		}

		if (gap > 0.8f) {
			m_input.SetBit1(1);
		}
	}

	return 1;
}

// Same for a bonus object. Returns 1 if a manoeuvre was started.
// FUNCTION: LEGORACERS2 0x45ab70
int cMechAIObject::DoCheckpointInteraction()
{
	int result = 0;
	Matrix* matrix = m_car->GetMatrix();
	Vector fwd;
	fwd.m_x = FUN_inline_MGet(matrix, 0, 2);
	fwd.m_y = FUN_inline_MGet(matrix, 1, 2);
	fwd.m_z = FUN_inline_MGet(matrix, 2, 2);
	Vector diff = *m_target->GetPos();
	diff -= *m_car->GetPos();
	if (FindQuadrant(fwd, diff, Vector(0.0f, 1.0f, 0.0f)) == tAIQuadrantAhead) {
		Matrix* targetMatrix = m_target->GetMatrix();
		Vector tf;
		tf.m_x = FUN_inline_MGet(targetMatrix, 0, 2);
		tf.m_y = FUN_inline_MGet(targetMatrix, 1, 2);
		tf.m_z = FUN_inline_MGet(targetMatrix, 2, 2);
		if (m_forward != 0) {
			tf.m_x = -tf.m_x;
			tf.m_y = -tf.m_y;
			tf.m_z = -tf.m_z;
		}

		Vector negDiff;
		negDiff.m_x = -diff.m_x;
		negDiff.m_y = -diff.m_y;
		negDiff.m_z = -diff.m_z;
		if (FindQuadrant(tf, negDiff, Vector(0.0f, 1.0f, 0.0f)) == tAIQuadrantAhead) {
			Vector tp = *m_target->GetPos();
			float radius = m_target->m_owner->m_radius;
			float d = ApproxCollisionPredict(tp, radius);
			if (d > 1.0f) {
				d = 1.0f;
			}
			else if (d < 0.8f) {
				return 0;
			}

			Vector axis;
			axis.m_x = 0.0f;
			axis.m_y = 1.0f;
			axis.m_z = 0.0f;
			Vector perp;
			perp.Cross(axis, diff);
			perp.Normalise();
			float angle = (perp.Dot(fwd) >= 0.0f) ? (g_pi * (1.0f / 180.0f)) * -90.0f : (g_pi * (1.0f / 180.0f)) * 90.0f;

			RotVectorAroundAnAxis(fwd, axis, (d * 0.5f) * angle, 0);
			m_state = tAIStateAvoiding;
			m_dir = fwd;
			m_stateTimer = g_aiAvoidTime;
			m_input.SetBit0(1);
			m_input.SetBit1(0);
			m_input.SetBit2(0);
			if (d > 0.9f && m_speed > g_unk20) {
				m_input.SetBit0(0);
			}

			result = 1;
		}
	}

	return result;
}

// Put the car back on the track, as cAIController::PinkMe but with the track position raised by 10.
// FUNCTION: LEGORACERS2 0x45ae60
void cMechAIObject::PinkMe()
{
	Vector pos;
	Vector up(0.0f, 1.0f, 0.0f);
	Quaternion rot(Vector(0.0f, 0.0f, 0.0f), 1.0f);
	Vector dir;

	if (m_hasSaved2 != 0) {
		pos = m_savedPos2;
		rot = m_savedRot2;
	}
	else {
		if (gTheGameManager.m_gameState == tGSRace && m_supervisor->m_count > 0 && m_section != 0) {
			sAIQuadRec* quad = &m_section->m_quads[m_quad];
			pos = quad->m_pos;
			pos.m_y = pos.m_y + 10.0f;
			dir = quad->m_dir;
			if (m_forward == 0) {
				dir.m_x = -dir.m_x;
				dir.m_y = -dir.m_y;
				dir.m_z = -dir.m_z;
			}

			rot.CreateLineOfSightOri(dir, Vector(0.0f, 0.0f, 0.0f), up, 0);
		}
		else {
			pos = m_savedPos;
			pos.m_y = pos.m_y + 2.0f;
			rot = m_savedRot;
		}
	}

	m_car->FUN_inline_MobileBody()->SetPos(pos);
	m_car->FUN_inline_MobileBody()->SetRot(rot);
	m_car->FUN_inline_MobileBody()->ZeroKineticEnergy();
	m_state = tAIStateDriving;
	m_locked = 0;
	m_input.SetBit0(0);
	m_input.SetBit1(0);
	m_input.SetBit2(0);
}

// Choose the direction of travel (m_forward) in a race, see cAIController::CheckpointTest.
// FUNCTION: LEGORACERS2 0x45b060
void cMechAIObject::CheckpointTest(float p_time)
{
	if (m_supervisor->m_count <= 0) {
		return;
	}

	cAISection* section = m_section;
	if (section == 0) {
		return;
	}

	cCheckPointSupervisor* race = gTheGameManager.m_pRaceManager->m_checkPointSupervisor;
	if (race == 0) {
		return;
	}

	cCheckPointObjectInfo* progress = race->FUN_inline_Find(m_car);
	if (progress == 0) {
		return;
	}

	if (progress->GetLap() > progress->GetNumLaps()) {
		m_forward = 1;
		return;
	}

	int next = progress->NearestCPIndex;
	if (next == 0) {
		return;
	}

	int quad = m_quad;
	cAISection* sec = section;
	cCheckPoint* cp = race->m_checkPoints[next - 1];
	Vector pos = *cp->GetPos();
	m_supervisor->FindWhereIAm(&sec, &quad, pos);
	int r = m_supervisor->IsPointInFront(m_section, m_quad, sec, quad, m_forward, 0);
	if ((m_forward != 0 && r == 0) || (m_forward == 0 && r != 0)) {
		m_wrongWayTime = p_time + m_wrongWayTime;
	}
	else {
		m_wrongWayTime = 0.0f;
	}

	if (m_wrongWayTime > g_unk1p5) {
		m_forward = (m_forward == 0);
		m_wrongWayTime = 0.0f;
	}
}
