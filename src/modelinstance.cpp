#include "speedconv.h"
#include "modelinstance.h"
#include "app.h"

// The unit's maths.h 2 pi initialiser is at 0x4a9850 / 0x4a9860 (compiler-generated).

float cRenderObject::DefaultFadeFront = 150.0f;
float cRenderObject::DefaultFadeBack = 200.0f;
float cRenderObject::DistanceScalar = 1.0f;

// cRenderObject::`scalar deleting destructor' (0x43b8a0) is an ICF fold group: paired through the fold pin in
// third_party/strmbase/library_folds.txt (tools/foldsyms.py), whichever copy the linker keeps.

// FUNCTION: LEGORACERS2 0x4a9870
cRenderObject::~cRenderObject()
{
}

// UNSURE-NAME file-local helper (R2, restored from history: writing it out at the site does not reproduce it).
static inline void AddVectors(Vector* p_out, const Vector* p_a, const Vector* p_b) // HELPER-FIT
{
	p_out->m_x = p_a->m_x + p_b->m_x;
	p_out->m_y = p_a->m_y + p_b->m_y;
	p_out->m_z = p_a->m_z + p_b->m_z;
}
static inline void AddToBounds(Vector* p_this, const Vector* p_other) // HELPER-FIT
{
	float x = p_this->m_x;
	p_this->m_x = x + p_other->m_x;
	p_this->m_y += p_other->m_y;
	float z = p_this->m_z;
	p_this->m_z = z + p_other->m_z;
}

// Rebuilds m_bounds from the model's box: in Initialise and after a position or rotation change. Initialise calls it
// too (op92): its charged IL is what leaves CalculateCircular too little budget for Vector::Max (call 0x43f200).
inline void cRenderObject::UpdateBounds(cBoundingBox* p_bounds, const cBoundingBox* p_src)
{
	Vector* corner = p_bounds->m_corners;
	Matrix matrix;
	matrix = m_rot;
	const Vector* from = p_src->m_corners;
	for (int i = 0; i < 8; i++, corner++, from++) {
		*corner = *from;
		*corner *= matrix;
		AddToBounds(corner, &m_pos);
	}

	p_bounds->m_centre = p_bounds->m_corners[6];
	p_bounds->m_centre -= p_bounds->m_corners[1];
	p_bounds->m_centre *= 0.5f;
	AddVectors(&p_bounds->m_centre, &p_bounds->m_corners[1], &p_bounds->m_centre);
	p_bounds->m_radius = p_src->GetRadius();

	p_bounds->CalculateCircular();
}

// FUNCTION: LEGORACERS2 0x4a9880
void cRenderObject::Initialise()
{
	if (m_pModel == 0 && m_name.m_name[0]) {
		cModel* model = cModel::Read(m_name.m_name, 1, m_flags & 1, 0);
		m_pModel = model;

		if (model->m_shadow) {
			m_flags |= 6;
			model->SetShadowable(1, 0, 1);
		}

		if (!model->m_allowFading || cApplication::GetApp()->IsEditor()) {
			m_fadeScalar = 0;
			m_near = 8192.0f;
			m_far = 8192.0f;
		}

		if (model->m_bounds) {
			cBoundingBox* bounds = new cBoundingBox;
			m_bounds = bounds;
			UpdateBounds(bounds, model->m_bounds);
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
		m_pModel->SetShadowable(0, 0, 1);
	}

	if (m_flags & 1) {
		if (m_pModel) {
			delete m_pModel;
			m_pModel = 0;
		}
	}
	else if (m_pModel) {
		ModelTracker.DeleteModel(m_pModel);
		m_pModel = 0;
	}
}

// FUNCTION: LEGORACERS2 0x4a9bd0
void cRenderObject::Render()
{
	if (m_pModel) {
		float distance = m_dist;
		m_projectedRadius = gpRenderer->FUN_inline_Size(distance, m_pModel->m_radius);
		cModel* model = m_pModel;
		m_lights.m_lightMask = -1;

		if (m_bounds) {
			float radius = m_bounds->m_radius;
			int modelValue = model->m_globalLight;
			gpRenderer->SetupLights(GetCentreOffset(), radius, modelValue, m_lights);
		}
		else {
			gpRenderer->SetupLights(&m_pos, model->GetRadius(), model->m_globalLight, m_lights);
		}

		if (m_bit1 == 1 && m_projectedRadius > 0.026666667f) {
			m_pModel->RenderShadowVolume(*this);
		}

		m_pModel->Render(*this);
	}
}

// FUNCTION: LEGORACERS2 0x4a9cb0
void cRenderObject::RenderShadow()
{
	if (m_pModel) {
		float dist = m_dist;
		m_projectedRadius = gpRenderer->FUN_inline_Size(dist, m_pModel->m_radius);
		if (m_bit1 == 1 && m_projectedRadius > 0.026666667f) {
			m_pModel->RenderShadowVolume(*this);
		}
	}
}

// Zero vector with a constructor; only used for the static below.
struct sZeroVec3 : Vector {
	sZeroVec3() : Vector(0.0f, 0.0f, 0.0f) {}
	~sZeroVec3() {}
};

// FUNCTION: LEGORACERS2 0x4a9d20
Vector* cRenderObject::GetCentreOffset() const
{
	static sZeroVec3 Centre;

	if (m_bounds) {
		return &m_bounds->m_centre;
	}

	return &Centre;
}

// Atexit destructor of the static above, 0x4a9d80 (compiler-generated).

// FUNCTION: LEGORACERS2 0x4a9d90
void cRenderObject::SetPosition(const Vector& p_pos)
{
	m_pos = p_pos;
	cBoundingBox* bounds = m_bounds;

	if (bounds) {
		cBoundingBox* src = m_pModel->m_bounds;
		UpdateBounds(bounds, src);
	}
}

// FUNCTION: LEGORACERS2 0x4a9ff0
void cRenderObject::SetOrientation(const Quaternion& p_rot)
{
	m_rot = p_rot;
	cBoundingBox* bounds = m_bounds;

	if (bounds) {
		cBoundingBox* src = m_pModel->m_bounds;
		UpdateBounds(bounds, src);
	}
}

// FUNCTION: LEGORACERS2 0x4aa260
void cRenderObject::SetShadowable(int p_a, char* p_b, int p_c)
{
	m_flags = (m_flags & ~2) | ((p_a & 1) << 1);

	if (m_pModel) {
		m_pModel->SetShadowable(p_a, p_b, p_c);
	}
}

// FUNCTION: LEGORACERS2 0x4aa2a0
void cRenderObject::SetForcedTexture(cTextureBlend& p_texture)
{
	m_textureBlend = p_texture;
	gpRenderer->SetTextureCoordModifier(&m_textureBlend, 0);

	if (m_materialIndex == -1 && m_textureBlend.m_effect == -1) {
		m_flags &= ~0x10;
	}
	else {
		m_flags |= 0x10;
	}
}

// FUNCTION: LEGORACERS2 0x4aa300
void cRenderObject::ChangeDetailLevel(int p_level)
{
	if (p_level < 8) {
		DefaultFadeFront = p_level * 14 + 38;
	}
	else {
		DefaultFadeFront = p_level * 300 - 2250;
	}

	DefaultFadeBack = DefaultFadeFront + 50.0f;
}

// FUNCTION: LEGORACERS2 0x4aa360
void cRenderObject::SetFading(int p_fading)
{
	if (p_fading == 1) {
		m_far = DefaultFadeBack;
		m_near = DefaultFadeFront;
		m_fadeScalar = 1.0f / (DefaultFadeBack - DefaultFadeFront);
	}
	else {
		m_fadeScalar = 0;
		m_near = 8192.0f;
		m_far = 8192.0f;
	}
}

// FUNCTION: LEGORACERS2 0x4aa3c0
void cRenderObject::SetDistanceScalar(float p_a, float p_b)
{
	if (p_a < p_b) {
		float ratio = p_b / p_a;
		DistanceScalar = ratio * ratio;
	}
	else {
		DistanceScalar = 1.0f;
	}
}
