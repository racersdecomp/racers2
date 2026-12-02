#include "speedconv.h"
#include "modelinstance.h"

#include "stubs.h"

// The unit's maths.h 2 pi initialiser is at 0x4a9850 / 0x4a9860 (compiler-generated).

// Vector operators (inline in the original; not in maths.h yet).
inline void FUN_inline_Add(Vector* p_out, const Vector* p_a, const Vector* p_b)
{
	p_out->m_x = p_a->m_x + p_b->m_x;
	p_out->m_y = p_a->m_y + p_b->m_y;
	p_out->m_z = p_a->m_z + p_b->m_z;
}

inline void FUN_inline_AddTo(Vector* p_this, const Vector* p_other)
{
	p_this->m_x += p_other->m_x;
	p_this->m_y += p_other->m_y;
	p_this->m_z += p_other->m_z;
}

static inline void FUN_inline_AddToBounds(Vector* p_this, const Vector* p_other)
{
	float x = p_this->m_x;
	p_this->m_x = x + p_other->m_x;
	p_this->m_y += p_other->m_y;
	float z = p_this->m_z;
	p_this->m_z = z + p_other->m_z;
}

inline void FUN_inline_Sub(Vector* p_this, const Vector* p_other)
{
	p_this->m_x -= p_other->m_x;
	p_this->m_y -= p_other->m_y;
	p_this->m_z -= p_other->m_z;
}

inline void FUN_inline_Scale(Vector* p_this, float p_scale)
{
	p_this->m_x *= p_scale;
	p_this->m_y *= p_scale;
	p_this->m_z *= p_scale;
}

float cRenderObject::g_unk0x549c74 = 150.0f;
float cRenderObject::g_unk0x549c78 = 200.0f;
float cRenderObject::g_unk0x549c7c = 1.0f;

// SYNTHETIC: LEGORACERS2 0x43b8a0
// cRenderObject::`scalar deleting destructor'

// FUNCTION: LEGORACERS2 0x4a9870
cRenderObject::~cRenderObject()
{
}

static inline void VecMin(Vector* p_this, const Vector& p_other)
{
	if (p_this->m_x > p_other.m_x) {
		p_this->m_x = p_other.m_x;
	}
	if (p_this->m_y > p_other.m_y) {
		p_this->m_y = p_other.m_y;
	}
	if (p_this->m_z > p_other.m_z) {
		p_this->m_z = p_other.m_z;
	}
}

// The PS2 build calls cBoundingBox::CalculateCircular() here; on PC it is expanded inline (CO-6: the inline's own
// locals min / max get their init stores hoisted into the centre copy, which the same statements written in
// Initialise itself do not: max is address-taken by the 0x43f200 call). The componentwise minimum expands, the
// maximum stays a call to its out-of-line copy (inline budget), as in 0x43e* (legobrick).
static inline void CalcCircular(sModelBounds* p_b)
{
	p_b->m_unk0x60 = 1;

	Vector min;
	Vector max;
	min.m_x = 2147483648.0f;
	min.m_y = 2147483648.0f;
	min.m_z = 2147483648.0f;
	max.m_x = -2147483648.0f;
	max.m_y = -2147483648.0f;
	max.m_z = -2147483648.0f;

	for (int j = 0; j < 8; j++) {
		VecMin(&min, p_b->m_corners[j]);
		((sVec3Ext*) &max)->FUN_0043f200(p_b->m_corners[j]);
	}

	float dx = max.m_x - min.m_x;
	float dz = max.m_z - min.m_z;

	if (dx < dz) {
		if (dz > 0.0f && dx / dz > 0.5f) {
			p_b->m_unk0x60 = 0;
		}
	}
	else if (dx > 0.0f && dz / dx > 0.5f) {
		p_b->m_unk0x60 = 0;
	}
}

// Corner += position in Initialise: the original loads m_pos.z before the corner's z (X59 accumulator form).
static inline void AddPos(Vector* p_this, const Vector* p_other)
{
	p_this->m_x += p_other->m_x;
	p_this->m_y += p_other->m_y;
	float z = p_other->m_z;
	z += p_this->m_z;
	p_this->m_z = z;
}

// FUNCTION: LEGORACERS2 0x4a9880
void cRenderObject::Initialise()
{
	Matrix matrix;

	if (m_unk0x08 == 0 && m_name.m_name[0]) {
		cModel* model = cModel::FUN_004a7d40(m_name.m_name, 1, m_flags & 1, 0);
		m_unk0x08 = model;

		if (model->m_shadow) {
			m_flags |= 6;
			model->SetShadowable(1, 0, 1);
		}

		if (!model->m_unk0x24 || GetApp()->VTable0x14()) {
			m_unk0xc4 = 0;
			m_near = 8192.0f;
			m_far = 8192.0f;
		}

		if (model->m_bounds) {
			sModelBounds* bounds = new sModelBounds;
			m_bounds = bounds;
			sModelBounds* src = model->m_bounds;
			Vector* corner = bounds->m_corners;
			const Vector* from = src->m_corners;
			matrix.FUN_004a4d30(&m_rot);

			for (int i = 0; i < 8; i++, corner++, from++) {
				*corner = *from;
				corner->FUN_004a4e00(matrix);
				AddPos(corner, &m_pos);
			}

			bounds->m_centre = bounds->m_corners[6];
			FUN_inline_Sub(&bounds->m_centre, &bounds->m_corners[1]);
			FUN_inline_Scale(&bounds->m_centre, 0.5f);
			FUN_inline_Add(&bounds->m_centre, &bounds->m_corners[1], &bounds->m_centre);
			float dx = src->m_radius; bounds->m_radius = dx;
			CalcCircular(bounds);
		}
	}
}

// FUNCTION: LEGORACERS2 0x4a9b40
void cRenderObject::ShutDown()
{
	if (m_bounds) {
		delete m_bounds;
		m_bounds = 0;
	}

	if ((m_flags & 4) == 4) {
		m_flags &= ~6;
		m_unk0x08->SetShadowable(0, 0, 1);
	}

	if (m_flags & 1) {
		if (m_unk0x08) {
			delete m_unk0x08;
			m_unk0x08 = 0;
		}
	}
	else if (m_unk0x08) {
		ModelTracker.DeleteModel(m_unk0x08);
		m_unk0x08 = 0;
	}
}

static inline float FUN_inline_ModelRadius(cModel* p_model)
{
	return p_model->m_radius;
}

// FUNCTION: LEGORACERS2 0x4a9bd0
void cRenderObject::Render()
{
	if (m_unk0x08) {
		float distance = m_dist;
		m_unk0xbc = g_renderer->FUN_inline_Size(distance, m_unk0x08->m_radius);
		cModel* model = m_unk0x08;
		m_unk0xd4 = -1;

		if (m_bounds) {
			float radius = m_bounds->m_radius;
			int modelValue = model->m_unk0x04;
			g_renderer->VTable0x3c(GetCentreOffset(), radius, modelValue, &m_unk0xd4);
		}
		else {
			g_renderer->VTable0x3c(&m_pos, FUN_inline_ModelRadius(model), model->m_unk0x04, &m_unk0xd4);
		}

		if (m_bits.m_bit1 == 1 && m_unk0xbc > 0.026666667f) {
			m_unk0x08->RenderShadowVolume(this);
		}

		m_unk0x08->Render(this);
	}
}

// FUNCTION: LEGORACERS2 0x4a9cb0
void cRenderObject::RenderShadow()
{
	if (m_unk0x08) {
		float dist = m_dist;
		m_unk0xbc = g_renderer->FUN_inline_Size(dist, m_unk0x08->m_radius);
		if (m_bits.m_bit1 == 1 && m_unk0xbc > 0.026666667f) {
			m_unk0x08->RenderShadowVolume(this);
		}
	}
}

// Zero vector with a constructor; only used for the static below.
struct sZeroVec3 {
	sZeroVec3() : m_x(0), m_y(0), m_z(0) {}
	~sZeroVec3() {}

	float m_x; // 0x00
	float m_y; // 0x04
	float m_z; // 0x08
};

// FUNCTION: LEGORACERS2 0x4a9d20
Vector* cRenderObject::GetCentreOffset()
{
	static sZeroVec3 Centre;

	if (m_bounds) {
		return &m_bounds->m_centre;
	}

	return (Vector*) &Centre;
}

// Atexit destructor of the static above, 0x4a9d80 (compiler-generated).

// Rebuilds m_bounds from the model's box after a position or rotation change.
inline void cRenderObject::FUN_inline_UpdateBounds(sModelBounds* p_bounds, const sModelBounds* p_src)
{
	Vector* corner = p_bounds->m_corners;
	Matrix matrix;
	matrix.FUN_004a4d30(&m_rot);
	const Vector* from = p_src->m_corners;
	for (int i = 0; i < 8; i++, corner++, from++) {
		*corner = *from;
		corner->FUN_004a4e00(matrix);
		FUN_inline_AddToBounds(corner, &m_pos);
	}

	p_bounds->m_centre = p_bounds->m_corners[6];
	FUN_inline_Sub(&p_bounds->m_centre, &p_bounds->m_corners[1]);
	FUN_inline_Scale(&p_bounds->m_centre, 0.5f);
	FUN_inline_Add(&p_bounds->m_centre, &p_bounds->m_corners[1], &p_bounds->m_centre);
	float radius = p_src->m_radius; // match-only: the original copies the radius through the FPU
	p_bounds->m_radius = radius;

	p_bounds->m_unk0x60 = 1;

	Vector min;
	Vector max;
	min.m_x = 2147483648.0f;
	min.m_y = 2147483648.0f;
	min.m_z = 2147483648.0f;
	max.m_x = -2147483648.0f;
	max.m_y = -2147483648.0f;
	max.m_z = -2147483648.0f;

	for (int j = 0; j < 8; j++) {
		if (min.m_x > p_bounds->m_corners[j].m_x) {
			min.m_x = p_bounds->m_corners[j].m_x;
		}
		if (min.m_y > p_bounds->m_corners[j].m_y) {
			min.m_y = p_bounds->m_corners[j].m_y;
		}
		if (min.m_z > p_bounds->m_corners[j].m_z) {
			min.m_z = p_bounds->m_corners[j].m_z;
		}
		if (max.m_x < p_bounds->m_corners[j].m_x) {
			max.m_x = p_bounds->m_corners[j].m_x;
		}
		if (max.m_y < p_bounds->m_corners[j].m_y) {
			max.m_y = p_bounds->m_corners[j].m_y;
		}
		if (max.m_z < p_bounds->m_corners[j].m_z) {
			max.m_z = p_bounds->m_corners[j].m_z;
		}
	}

	float dx = max.m_x - min.m_x;
	float dz = max.m_z - min.m_z;

	if (dx < dz) {
		if (dz > 0.0f && dx / dz > 0.5f) {
			p_bounds->m_unk0x60 = 0;
		}
	}
	else if (dx > 0.0f && dz / dx > 0.5f) {
		p_bounds->m_unk0x60 = 0;
	}
}

// FUNCTION: LEGORACERS2 0x4a9d90
void cRenderObject::SetPosition(const Vector& p_pos)
{
	m_pos = p_pos;
	sModelBounds* bounds = m_bounds;

	if (bounds) {
		sModelBounds* src = m_unk0x08->m_bounds;
		FUN_inline_UpdateBounds(bounds, src);
	}
}

// FUNCTION: LEGORACERS2 0x4a9ff0
void cRenderObject::SetOrientation(const Quaternion& p_rot)
{
	m_rot = p_rot;
	sModelBounds* bounds = m_bounds;

	if (bounds) {
		sModelBounds* src = m_unk0x08->m_bounds;
		FUN_inline_UpdateBounds(bounds, src);
	}
}

// FUNCTION: LEGORACERS2 0x4aa260
void cRenderObject::SetShadowable(int p_a, int p_b, int p_c)
{
	m_flags = (m_flags & ~2) | ((p_a & 1) << 1);

	if (m_unk0x08) {
		m_unk0x08->SetShadowable(p_a, p_b, p_c);
	}
}

// FUNCTION: LEGORACERS2 0x4aa2a0
void cRenderObject::SetForcedTexture(const sUnk0x08* p_state)
{
	m_unk0xac = *p_state;
	g_renderer->VTable0x120(&m_unk0xac, 0);

	if (m_unk0xa8 == -1 && m_unk0xac.m_unk0x00 == -1) {
		m_flags &= ~0x10;
	}
	else {
		m_flags |= 0x10;
	}
}

// FUNCTION: LEGORACERS2 0x4aa300
void cRenderObject::FUN_004aa300(int p_level)
{
	if (p_level < 8) {
		g_unk0x549c74 = p_level * 14 + 38;
	}
	else {
		g_unk0x549c74 = p_level * 300 - 2250;
	}

	g_unk0x549c78 = g_unk0x549c74 + 50.0f;
}

// FUNCTION: LEGORACERS2 0x4aa360
void cRenderObject::SetFading(int p_fading)
{
	if (p_fading == 1) {
		m_far = g_unk0x549c78;
		m_near = g_unk0x549c74;
		m_unk0xc4 = 1.0f / (g_unk0x549c78 - g_unk0x549c74);
	}
	else {
		m_unk0xc4 = 0;
		m_near = 8192.0f;
		m_far = 8192.0f;
	}
}

// FUNCTION: LEGORACERS2 0x4aa3c0
void cRenderObject::FUN_004aa3c0(float p_a, float p_b)
{
	if (p_a < p_b) {
		float ratio = p_b / p_a;
		g_unk0x549c7c = ratio * ratio;
	}
	else {
		g_unk0x549c7c = 1.0f;
	}
}
