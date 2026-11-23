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
	m_unk0x04.FUN_004f9490(0, 1, 0, 0);
	ResetBoundingBox(p_box);
}

// FUNCTION: LEGORACERS2 0x4d7910
void cCollisionShell::ResetBoundingBox(scOBox* p_box)
{
	m_unk0x04.m_unk0x14 = 1;
	*m_unk0x04.m_unk0x0c = *p_box;
	FUN_inline_UpdateBounds();
}

// FUNCTION: LEGORACERS2 0x4d7bc0
cCollisionShell::~cCollisionShell()
{
}

// FUNCTION: LEGORACERS2 0x4d7be0
cCollisionShell::cCollisionShell(int p_source)
	: m_unk0x00(0x82), m_unk0x04(p_source), m_unk0x4c(0)
{
	FUN_inline_UpdateBounds();
}

// m_unk0x88 seen as the two bitfields the original writes separately in the constructor (the cleared
// `fixed` bit is still tested in the inlined priority update). Lead: make the member itself this pair.
struct sBodyBits {
	unsigned int m_index : 31;
	unsigned int m_fixed : 1;
};

// FUNCTION: LEGORACERS2 0x4d7eb0
cCollisionObject::cCollisionObject(cCollisionShell* p_model, cUnk0x54* p_owner)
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
void cCollisionObject::FUN_004d7ff0(const Vector* p_pos, const Matrix* p_rot, int* p_c)
{
	m_placement.FUN_inline_Set(*p_pos, *p_rot);
	m_unk0x3c.FUN_004fb740(p_c);
	m_unk0x3c.FUN_004fb7a0();
	if (m_numChildren) {
		for (int i = 0; i < m_numChildren; i++) {
			m_children[i]->FUN_004d8090(
				&m_placement,
				m_model->m_unk0x38.FUN_004fa8b0(m_children[i]->m_unk0x88 & 0x7fffffff),
				p_c
			);
		}
	}
}

// FUNCTION: LEGORACERS2 0x4d8090
void cCollisionObject::FUN_004d8090(const cUnk0x4f50e0* p_parent, const cUnk0x4f50e0* p_local, int* p_c)
{
	m_placement.FUN_inline_Combine(*p_parent, *p_local);
	m_unk0x3c.FUN_004fb740(p_c);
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
void cCollisionObject::FUN_004d8150()
{
	m_unk0x3c.FUN_004fb710();
	if (m_numChildren) {
		for (int i = 0; i < m_numChildren; i++) {
			m_children[i]->FUN_004d8150();
		}
	}
}

// FUNCTION: LEGORACERS2 0x4d8190
int cCollisionShell::FUN_004d8190(Vector* p_start, Vector* p_dir, sUnk0x4d81b0* p_out)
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

	if (!m_model->FUN_004d8190(&start, &dir, p_out)) {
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
void cCollisionObject::FUN_004d8300(int p_index, const Vector* p_pos, int p_unused)
{
	if (p_index >= 0 && p_index <= m_model->m_unk0x04.m_unk0x10) {
		m_model->m_unk0x04.m_unk0x08[p_index].m_pos = *p_pos;
	}
}

// FUNCTION: LEGORACERS2 0x4d8330
void cCollisionObject::GetOBox(scOBox* p_box)
{
	cCollisionShell* model = m_model;
	if (!model) {
		return;
	}
	Vector& bmin = model->m_bounds.m_min; // match-only: reference locals decide the fadd operand order (X16)

	p_box->m_centre = model->m_bounds.m_max;
	p_box->m_centre += bmin;
	p_box->m_centre *= 0.5f;

	Vector& half = p_box->m_half; // match-only
	half = model->m_bounds.m_max;
	half -= model->m_bounds.m_min;
	half *= 0.5f;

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

// match-only: one more inline call site after the bounds update makes the inliner's nested share small enough that
// the vector operators inside it stay calls, as in the original (rule I2). What the original had there is unknown.
inline void FUN_inline_Empty()
{
}

// Vector with the inline (x, y, z) constructor.
struct sBodyVec : public Vector {
	sBodyVec(float p_x, float p_y, float p_z)
	{
		m_x = p_x;
		m_y = p_y;
		m_z = p_z;
	}
};

inline int FUN_inline_IsLinked(const cCollisionObject* p_body)
{
	return p_body->m_unk0x3c.m_index != -1;
}

inline void FUN_inline_SetFixed(cCollisionObject* p_body)
{
	p_body->m_unk0x88 |= 0x80000000;
}

// The model's bounds again (cCollisionShell::FUN_inline_UpdateBounds), as the original has them in 0x4d8460: the
// model pointer is read from the body at each use, the corner vectors are built by calls of 0x404100 and the
// vector operators after the first are calls.
inline void FUN_inline_UpdateModelBounds(cCollisionObject* p_body)
{
	Vector tmp1;
	Vector tmp2;
	const Vector& max = *p_body->m_model->m_unk0x04.FUN_004f9340(&tmp1);
	const Vector& min = *p_body->m_model->m_unk0x04.FUN_004f91f0(&tmp2);
	sUnk0x1c b;
	b.m_max = max;
	b.m_min = min;

	Vector centre = b.m_max;
	centre += b.m_min;
	centre *= 0.5f;

	Vector half = b.m_max;
	half -= b.m_min;
	half *= 0.5f;

	float maxSq = -1e6f;
	sVec3InitCB corners[8] = {
		sVec3InitCB(-1.0f, -1.0f, -1.0f),
		sVec3InitCB(1.0f, -1.0f, -1.0f),
		sVec3InitCB(-1.0f, 1.0f, -1.0f),
		sVec3InitCB(1.0f, 1.0f, -1.0f),
		sVec3InitCB(-1.0f, -1.0f, 1.0f),
		sVec3InitCB(1.0f, -1.0f, 1.0f),
		sVec3InitCB(-1.0f, 1.0f, 1.0f),
		sVec3InitCB(1.0f, 1.0f, 1.0f),
	};
	for (int i = 0; i < 8; i++) {
		Vector c = centre;
		c.m_x += half.m_x * corners[i].m_x;
		c.m_y += half.m_y * corners[i].m_y;
		c.m_z += half.m_z * corners[i].m_z;
		float d = c.FUN_00431ef0(c);
		if (d > maxSq) {
			maxSq = d;
		}
	}

	b.m_radius = sqrt(maxSq);
	(sUnk0x1c&) p_body->m_model->m_bounds = b;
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
	rot.CreateReorientationMatrix(sBodyVec(1.0f, 0.0f, 0.0f), *p_axis);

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
	box->m_half = sBodyVec(p_scale, 0.0f, 0.0f);

	FUN_inline_UpdatePriority();
	FUN_inline_UpdateModelBounds(this);
	FUN_inline_Empty(); // match-only

	if (FUN_inline_IsLinked(this)) {
		Disable();
		FUN_004d8150();
	}

	FUN_inline_SetFixed(this);
}

