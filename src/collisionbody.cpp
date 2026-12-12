#include "speedconv.h"
#include "collisionbody.h"

#include "carbuilderwheel.h"

#include "stubs.h"

// The unit starts with the maths.h initialiser (0x4d7890 thunk, 0x4d78a0).

// FUNCTION: LEGORACERS2 0x4d78b0
cCollisionShell::cCollisionShell(scOBox* p_box)
	: m_unk0x00(0x82), m_unk0x4c(0)
{
	m_unk0x04.Reset();
	m_unk0x04.Allocate(0, 1, 0, 0);
	ResetBoundingBox(p_box);
}

// FUNCTION: LEGORACERS2 0x4d7910
void cCollisionShell::ResetBoundingBox(scOBox* p_box)
{
	m_unk0x04.m_unk0x14 = 1;
	*m_unk0x04.m_unk0x0c = *p_box;
	Vector tmp1;
	Vector tmp2;
	m_bounds = sUnk0x4d7bc0Bounds(*m_unk0x04.FUN_004f91f0(&tmp2), *m_unk0x04.FUN_004f9340(&tmp1));
}

// FUNCTION: LEGORACERS2 0x4d7bc0
cCollisionShell::~cCollisionShell()
{
}

// FUNCTION: LEGORACERS2 0x4d7be0
cCollisionShell::cCollisionShell(cTerrain2* p_source)
	: m_unk0x00(0x82), m_unk0x04(p_source), m_unk0x4c(0)
{
	Vector tmp1;
	Vector tmp2;
	m_bounds = sUnk0x4d7bc0Bounds(*m_unk0x04.FUN_004f91f0(&tmp2), *m_unk0x04.FUN_004f9340(&tmp1));
	// match-only DEAD-DEBUG-PAD (cfs1, cfs2, rep11; accepted by the user 2026-12-08): the original's compiled-out collision
	// debug code. It is written with the real debug hooks (PS2 scDebug Output.cpp pDebugStaticObject / pDebugMobileObject /
	// pDebugStaticPhysics / pDebugMobilePhysics, set by scCollisionManager::Intersect): point the physics hooks at the part
	// of this shell (body, parent, sub-body, child placement) the debug objects use. The exact statements are a
	// reconstruction; what the bytes fix (rep11, measured): dead code emits nothing but counts toward the ctor's F.size
	// (inline budget 2 * F.size, CTOR-FSIZE-IMPLICIT), so the original carried ~560-620 IL of it for all 8 corner
	// Vector(x,y,z) of the bounds ctor to inline with Dot still a call; and it was CALL-FREE: every call in a dead block
	// (even an empty inline Draw or an out-of-line one) is one more inline-candidate site and needs ~+300 IL more
	// (1 call: ~860-960 IL, 2 calls: ~1200), so no scDebug Draw calls here (RULE DEAD-CALL-SITES).
	if (0) {
		for (int i = 0; i < m_unk0x38.m_unk0x08; i++) {
			cCollisionShell* child = m_unk0x38.m_unk0x0c[m_unk0x38.m_unk0x04[i]];
			if (pDebugStaticObject && pDebugStaticObject->m_model == child) {
				pDebugStaticPhysics = &m_unk0x38.m_unk0x00[i];
			}
			if (pDebugMobileObject && pDebugMobileObject->m_model == child) {
				pDebugMobilePhysics = &m_unk0x38.m_unk0x00[i];
			}
		}
		if (pDebugStaticObject) {
			if (pDebugStaticObject->m_model == this) {
				pDebugStaticPhysics = &pDebugStaticObject->m_placement;
			}
			else if (pDebugStaticObject->m_parent && pDebugStaticObject->m_parent->m_model == this) {
				pDebugStaticPhysics = &pDebugStaticObject->m_parent->m_placement;
			}
			for (int j = 0; j < pDebugStaticObject->m_numChildren; j++) {
				if (pDebugStaticObject->m_children[j]->m_model == this) {
					pDebugStaticPhysics = &pDebugStaticObject->m_children[j]->m_placement;
				}
			}
		}
		if (pDebugMobileObject) {
			if (pDebugMobileObject->m_model == this) {
				pDebugMobilePhysics = &pDebugMobileObject->m_placement;
			}
			else if (pDebugMobileObject->m_parent && pDebugMobileObject->m_parent->m_model == this) {
				pDebugMobilePhysics = &pDebugMobileObject->m_parent->m_placement;
			}
			for (int j = 0; j < pDebugMobileObject->m_numChildren; j++) {
				if (pDebugMobileObject->m_children[j]->m_model == this) {
					pDebugMobilePhysics = &pDebugMobileObject->m_children[j]->m_placement;
				}
			}
		}
	}
}

// m_unk0x88 seen as the two bitfields the original writes separately in the constructor (the cleared
// `fixed` bit is still tested in the inlined priority update). Lead: make the member itself this pair.
struct sBodyBits {
	unsigned int m_index : 31;
	unsigned int m_fixed : 1;
};

// FUNCTION: LEGORACERS2 0x4d7eb0
cCollisionObject::cCollisionObject(cCollisionShell* p_model, cAtomPhysics* p_owner)
	: m_model(p_model), m_unk0x38(0), m_unk0x3c(this)
{
	m_owner = p_owner;
	if (m_model) {
		m_children = m_model->m_unk0x38.AddCollisionObjects(this, &m_numChildren);
		m_parent = 0;
		((sBodyBits*) &m_unk0x88)->m_index = 0;
		((sBodyBits*) &m_unk0x88)->m_fixed = 0;
		FUN_inline_UpdatePriority();
	}
}

// FUNCTION: LEGORACERS2 0x4d7fa0
cCollisionObject::~cCollisionObject()
{
	if (m_children) {
		for (int i = m_numChildren - 1; i >= 0; i--) {
			FUN_004b9870((int*) &m_children[i]);
		}

		delete m_children;
		m_numChildren = 0;
	}
}

// FUNCTION: LEGORACERS2 0x4d7ff0
void cCollisionObject::Update(const Vector& p_pos, const Matrix& p_rot, const int& p_c)
{
	m_placement.FUN_inline_Set(p_pos, p_rot);
	m_unk0x3c.FUN_004fb740((int*) &p_c);
	m_unk0x3c.FUN_004fb7a0();
	if (m_numChildren) {
		for (int i = 0; i < m_numChildren; i++) {
			m_children[i]->Update(
				&m_placement,
				m_model->m_unk0x38.GetPhysics(m_children[i]->m_unk0x88 & 0x7fffffff),
				p_c
			);
		}
	}
}

// FUNCTION: LEGORACERS2 0x4d8090
void cCollisionObject::Update(const cUnk0x4f50e0* p_parent, const cUnk0x4f50e0* p_local, const int& p_c)
{
	m_placement.FUN_inline_Combine(*p_parent, *p_local);
	m_unk0x3c.FUN_004fb740((int*) &p_c);
	m_unk0x3c.FUN_004fb7a0();
}

// FUNCTION: LEGORACERS2 0x4d8110
void cCollisionObject::Disable()
{
	m_unk0x3c.FUN_004fb690();
	if (m_numChildren) {
		for (int i = 0; i < m_numChildren; i++) {
			m_children[i]->Disable();
		}
	}
}

// FUNCTION: LEGORACERS2 0x4d8150
void cCollisionObject::Enable()
{
	m_unk0x3c.FUN_004fb710();
	if (m_numChildren) {
		for (int i = 0; i < m_numChildren; i++) {
			m_children[i]->Enable();
		}
	}
}

// FUNCTION: LEGORACERS2 0x4d8190
int cCollisionShell::RayIntersect(Vector* p_start, Vector* p_dir, sUnk0x4d81b0* p_out)
{
	return m_unk0x04.RayIntersect(p_start, p_dir, p_out);
}

// FUNCTION: LEGORACERS2 0x4d81b0
int cCollisionObject::RayIntersect(const Vector* p_start, const Vector* p_dir, sUnk0x4d81b0* p_out)
{
	cUnk0x4f50e0 inv;
	inv.FUN_inline_Invert(m_placement);

	Vector start = *p_start;
	Vector dir = *p_dir;
	inv.FUN_inline_Transform(start);
	dir.FUN_004a4e00(inv.m_rot);

	int result;

	if (!m_model->RayIntersect(&start, &dir, p_out)) {
		result = 0;
	}
	else {
		m_placement.FUN_inline_Transform(p_out->m_pos);
		p_out->m_normal.FUN_004a4e00(m_placement.m_rot);
		p_out->m_unk0x28 = m_owner;
		p_out->m_unk0x2c = m_owner;
		result = 1;
	}
	return result;
}

// FUNCTION: LEGORACERS2 0x4d8300
void cCollisionObject::UpdateBox(int p_index, const Vector& p_pos, const Quaternion& p_rot)
{
	if (p_index >= 0 && p_index <= m_model->m_unk0x04.m_unk0x10) {
		m_model->m_unk0x04.m_unk0x08[p_index].m_pos = p_pos;
	}
}

// FUNCTION: LEGORACERS2 0x4d8330
void cCollisionObject::GetOBox(scOBox* p_box)
{
	cCollisionShell* model = m_model;
	if (!model) {
		return;
	}
	p_box->m_centre = model->m_bounds.m_max;
	p_box->m_centre.m_x += model->m_bounds.m_min.m_x;
	p_box->m_centre.m_y += model->m_bounds.m_min.m_y;
	p_box->m_centre.m_z += model->m_bounds.m_min.m_z;
	p_box->m_centre *= 0.5f;

	Vector* half = &p_box->m_half;
	*half = model->m_bounds.m_max;
	*half -= model->m_bounds.m_min;
	*half *= 0.5f;

	Matrix* axes = (Matrix*) p_box->m_axis;
	for (unsigned int i = 0; i < 3; i++) {
		for (unsigned int j = 0; j < 3; j++) {
			if (i == j) {
				axes->m_m[i][j] = 1.0f;
			}
			else {
				axes->m_m[i][j] = 0.0f;
			}
		}
	}

	p_box->m_centre.FUN_004a4e00(m_placement.m_rot);
	p_box->m_centre += m_placement.m_pos;
	p_box->m_axis[0].FUN_004a4e00(m_placement.m_rot);
	p_box->m_axis[1].FUN_004a4e00(m_placement.m_rot);
	p_box->m_axis[2].FUN_004a4e00(m_placement.m_rot);
}


inline int FUN_inline_IsLinked(const cCollisionObject* p_body)
{
	return p_body->m_unk0x3c.m_index != -1;
}

inline void FUN_inline_SetFixed(cCollisionObject* p_body)
{
	p_body->m_unk0x88 |= 0x80000000;
}

inline float FUN_inline_MatAt(const Matrix& p_m, int p_row, int p_col)
{
	return p_m.m_m[p_row][p_col];
}

// Place the body: the box gets the rotation that takes the x axis to p_axis, the centre p_pos and
// half extents (p_scale, 0, 0); the model bounds are recomputed and the body re-inserted.
// FUNCTION: LEGORACERS2 0x4d8460
void cCollisionObject::SetupAsRay(const Vector* p_pos, const Vector* p_axis, float p_scale)
{
	scOBox* box = m_model->m_unk0x04.m_unk0x0c;
	Matrix rot;
	rot.CreateReorientationMatrix(Vector(1.0f, 0.0f, 0.0f), *p_axis);

	box->m_axis[0].m_x = FUN_inline_MatAt(rot, 0, 0);
	box->m_axis[0].m_y = FUN_inline_MatAt(rot, 1, 0);
	box->m_axis[0].m_z = FUN_inline_MatAt(rot, 2, 0);
	box->m_axis[1].m_x = FUN_inline_MatAt(rot, 0, 1);
	box->m_axis[1].m_y = FUN_inline_MatAt(rot, 1, 1);
	box->m_axis[1].m_z = FUN_inline_MatAt(rot, 2, 1);
	box->m_axis[2].m_x = FUN_inline_MatAt(rot, 0, 2);
	box->m_axis[2].m_y = FUN_inline_MatAt(rot, 1, 2);
	box->m_axis[2].m_z = FUN_inline_MatAt(rot, 2, 2);
	box->m_centre = *p_pos;
	box->m_half = Vector(p_scale, 0.0f, 0.0f);

	FUN_inline_UpdatePriority();
	Vector tmp1;
	Vector tmp2;
	m_model->m_bounds = sUnk0x4d7bc0Bounds(*m_model->m_unk0x04.FUN_004f91f0(&tmp2), *m_model->m_unk0x04.FUN_004f9340(&tmp1));

	if (FUN_inline_IsLinked(this)) {
		Disable();
		Enable();
	}

	FUN_inline_SetFixed(this);
}

