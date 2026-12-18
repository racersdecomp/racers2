#include "speedconv.h"
#include "collisionbody.h"
#include "collisiongrid.h"
#include "sphere.h"
// LIB-PULL-PAD (op203, track LIB-LINK; temporary scaffolding): the original pulls physglobals.obj from the engine library at
// this point of the undefined-symbol walk (original order gridtrace, physglobals, hullgeom), so one of this unit's ORIGINAL references (discarded by /OPT:REF) named a
// symbol of it. Which one is not recoverable yet; this directive stands in for it. Delete it when the real reference lands.
#pragma comment(linker, "/include:?g_unitCube@@3UsUnk0x4f8f30@@A")

#include "carbuilderwheel.h"
#include "unk679e34.h"

// The unit starts with the maths.h initialiser (0x4d7890 thunk, 0x4d78a0).

// FUNCTION: LEGORACERS2 0x4d78b0
cCollisionShell::cCollisionShell(const scOBox& p_box)
	: m_type(0x82), m_unk0x4c(0)
{
	m_shape.Reset();
	m_shape.Allocate(0, 1, 0, 0);
	ResetBoundingBox(p_box);
}

// FUNCTION: LEGORACERS2 0x4d7910
void cCollisionShell::ResetBoundingBox(const scOBox& p_box)
{
	m_shape.m_numBoxes = 1;
	*m_shape.m_boxes = p_box;
	Vector tmp1;
	Vector tmp2;
	m_bounds = scBoundingVolume(m_shape.GetPmin(), m_shape.GetPmax());
}

// FUNCTION: LEGORACERS2 0x4d7bc0
cCollisionShell::~cCollisionShell()
{
}

// FUNCTION: LEGORACERS2 0x4d7be0
cCollisionShell::cCollisionShell(cTerrain2* p_source)
	: m_type(0x82), m_shape(p_source), m_unk0x4c(0)
{
	Vector tmp1;
	Vector tmp2;
	m_bounds = scBoundingVolume(m_shape.GetPmin(), m_shape.GetPmax());
	// match-only DEAD-DEBUG-PAD (RECONSTRUCTION, B16 son319): the PS2 constructor (scShell.cpp, 260 B) has no such
	// block and nothing in the PS2 build reads these hooks, so the statements are NOT evidenced; they model
	// compiled-out collision debug code (it points the debug physics hooks at the matching part of this shell).
	// It emits nothing but counts toward the inline budget of the bounds constructor, so it must contain no calls.
	if (0) {
		for (int i = 0; i < m_childs.m_numChildren; i++) {
			cCollisionShell* child = m_childs.m_shells[m_childs.m_shellIndices[i]];
			if (pDebugStaticObject && pDebugStaticObject->m_model == child) {
				pDebugStaticPhysics = &m_childs.m_physics[i];
			}
			if (pDebugMobileObject && pDebugMobileObject->m_model == child) {
				pDebugMobilePhysics = &m_childs.m_physics[i];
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

// FUNCTION: LEGORACERS2 0x4d7eb0
cCollisionObject::cCollisionObject(cCollisionShell* p_model, cAtomPhysics* p_owner)
	: m_model(p_model), m_unk0x38(0), m_partitionerInfo(this)
{
	m_owner = p_owner;
	if (m_model) {
		m_children = m_model->m_childs.AddCollisionObjects(this, m_numChildren);
		m_parent = 0;
		m_index = 0;
		m_fixed = 0;
		FUN_inline_UpdatePriority();
	}
}

// FUNCTION: LEGORACERS2 0x4d7fa0
cCollisionObject::~cCollisionObject()
{
	if (m_children) {
		for (int i = m_numChildren - 1; i >= 0; i--) {
			cCollisionSystem::Delete(m_children[i]);
		}

		delete m_children;
		m_numChildren = 0;
	}
}

// FUNCTION: LEGORACERS2 0x4d7ff0
void cCollisionObject::Update(const Vector& p_pos, const Matrix& p_rot, const int& p_c)
{
	m_placement.FUN_inline_Set(p_pos, p_rot);
	m_partitionerInfo.SetGroup(&p_c);
	m_partitionerInfo.Update();
	if (m_numChildren) {
		for (int i = 0; i < m_numChildren; i++) {
			m_children[i]->Update(
				m_placement,
				*m_model->m_childs.GetPhysics(m_children[i]->m_indexAndFlags & 0x7fffffff),
				p_c
			);
		}
	}
}

// FUNCTION: LEGORACERS2 0x4d8090
void cCollisionObject::Update(const scPhysics& p_parent, const scPhysics& p_local, const int& p_c)
{
	m_placement.FUN_inline_Combine(p_parent, p_local);
	m_partitionerInfo.SetGroup(&p_c);
	m_partitionerInfo.Update();
}

// FUNCTION: LEGORACERS2 0x4d8110
void cCollisionObject::Disable()
{
	m_partitionerInfo.Disable();
	if (m_numChildren) {
		for (int i = 0; i < m_numChildren; i++) {
			m_children[i]->Disable();
		}
	}
}

// FUNCTION: LEGORACERS2 0x4d8150
void cCollisionObject::Enable()
{
	m_partitionerInfo.Enable();
	if (m_numChildren) {
		for (int i = 0; i < m_numChildren; i++) {
			m_children[i]->Enable();
		}
	}
}

// FUNCTION: LEGORACERS2 0x4d8190
int cCollisionShell::RayIntersect(Vector* p_start, Vector* p_dir, cCollisionInfo* p_out)
{
	return m_shape.RayIntersect(*p_start, *p_dir, *p_out);
}

// FUNCTION: LEGORACERS2 0x4d81b0
int cCollisionObject::RayIntersect(const Vector& p_start, const Vector& p_dir, cCollisionInfo& p_out)
{
	scPhysics inv;
	inv.FUN_inline_Invert(m_placement);

	Vector start = p_start;
	Vector dir = p_dir;
	inv.FUN_inline_Transform(start);
	dir *= inv.m_rot;

	int result;

	if (!m_model->RayIntersect(&start, &dir, &p_out)) {
		result = 0;
	}
	else {
		m_placement.FUN_inline_Transform(p_out.m_pointA);
		p_out.m_normal *= m_placement.m_rot;
		p_out.m_objects[0] = m_owner;
		p_out.m_objects[1] = m_owner;
		result = 1;
	}
	return result;
}

// FUNCTION: LEGORACERS2 0x4d8300
void cCollisionObject::UpdateBox(int p_index, const Vector& p_pos, const Quaternion& p_rot)
{
	if (p_index >= 0 && p_index <= m_model->m_shape.m_numSpheres) {
		m_model->m_shape.m_spheres[p_index].m_centre = p_pos;
	}
}

// FUNCTION: LEGORACERS2 0x4d8330
void cCollisionObject::GetOBox(scOBox& p_box) const
{
	cCollisionShell* model = m_model;
	if (!model) {
		return;
	}
	p_box.m_centre = model->m_bounds.m_max;
	p_box.m_centre.m_x += model->m_bounds.m_min.m_x;
	p_box.m_centre.m_y += model->m_bounds.m_min.m_y;
	p_box.m_centre.m_z += model->m_bounds.m_min.m_z;
	p_box.m_centre *= 0.5f;

	Vector* half = &p_box.m_half;
	*half = model->m_bounds.m_max;
	*half -= model->m_bounds.m_min;
	*half *= 0.5f;

	Matrix* axes = (Matrix*) p_box.m_axis;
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

	p_box.m_centre *= m_placement.m_rot;
	p_box.m_centre += m_placement.m_pos;
	p_box.m_axis[0] *= m_placement.m_rot;
	p_box.m_axis[1] *= m_placement.m_rot;
	p_box.m_axis[2] *= m_placement.m_rot;
}


// Place the body: the box gets the rotation that takes the x axis to p_axis, the centre p_pos and
// half extents (p_scale, 0, 0); the model bounds are recomputed and the body re-inserted.
// FUNCTION: LEGORACERS2 0x4d8460
void cCollisionObject::SetupAsRay(const Vector& p_pos, const Vector& p_axis, float p_scale)
{
	scOBox* box = m_model->m_shape.m_boxes;
	Matrix rot;
	rot.CreateReorientationMatrix(Vector(1.0f, 0.0f, 0.0f), p_axis);

	box->m_axis[0].m_x = rot.Get(0);
	box->m_axis[0].m_y = rot.Get(3);
	box->m_axis[0].m_z = rot.Get(6);
	box->m_axis[1].m_x = rot.Get(1);
	box->m_axis[1].m_y = rot.Get(4);
	box->m_axis[1].m_z = rot.Get(7);
	box->m_axis[2].m_x = rot.Get(2);
	box->m_axis[2].m_y = rot.Get(5);
	box->m_axis[2].m_z = rot.Get(8);
	box->m_centre = p_pos;
	box->m_half = Vector(p_scale, 0.0f, 0.0f);

	FUN_inline_UpdatePriority();
	Vector tmp1;
	Vector tmp2;
	m_model->m_bounds = scBoundingVolume(m_model->m_shape.GetPmin(), m_model->m_shape.GetPmax());

	if (IsLinked()) {
		Disable();
		Enable();
	}

	SetFixed();
}

