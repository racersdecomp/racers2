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
	Vector* corner = p_bounds->Corners;
	Matrix matrix;
	matrix = Rot;
	const Vector* from = p_src->Corners;
	for (int i = 0; i < 8; i++, corner++, from++) {
		*corner = *from;
		*corner *= matrix;
		AddToBounds(corner, &Pos);
	}

	p_bounds->Centre = p_bounds->Corners[6];
	p_bounds->Centre -= p_bounds->Corners[1];
	p_bounds->Centre *= 0.5f;
	AddVectors(&p_bounds->Centre, &p_bounds->Corners[1], &p_bounds->Centre);
	p_bounds->Radius = p_src->GetRadius();

	p_bounds->CalculateCircular();
}

// FUNCTION: LEGORACERS2 0x4a9880
void cRenderObject::Initialise()
{
	if (pModel == 0 && Name.Name[0]) {
		cModel* model = cModel::Read(Name.Name, 1, Flags & 1, 0);
		pModel = model;

		if (model->pShadowFaceInfo) {
			Flags |= 6;
			model->SetShadowable(1, 0, 1);
		}

		if (!model->AllowFading || cApplication::GetApp()->IsEditor()) {
			FadeScalar = 0;
			Near = 8192.0f;
			Far = 8192.0f;
		}

		if (model->pBoundingBox) {
			cBoundingBox* bounds = new cBoundingBox;
			pBounds = bounds;
			UpdateBounds(bounds, model->pBoundingBox);
		}
	}
}

// FUNCTION: LEGORACERS2 0x4a9b40
void cRenderObject::ShutDown()
{
	if (pBounds) {
		delete pBounds;
		pBounds = 0;
	}

	if ((Flags & 4) == 4) {
		Flags &= ~6;
		pModel->SetShadowable(0, 0, 1);
	}

	if (Flags & 1) {
		if (pModel) {
			delete pModel;
			pModel = 0;
		}
	}
	else if (pModel) {
		ModelTracker.DeleteModel(pModel);
		pModel = 0;
	}
}

// FUNCTION: LEGORACERS2 0x4a9bd0
void cRenderObject::Render()
{
	if (pModel) {
		float distance = Dist;
		ProjectedRadius = gpRenderer->FUN_inline_Size(distance, pModel->Radius);
		cModel* model = pModel;
		Lights.LightMask = -1;

		if (pBounds) {
			float radius = pBounds->Radius;
			int modelValue = model->GlobalLight;
			gpRenderer->SetupLights(GetCentreOffset(), radius, modelValue, Lights);
		}
		else {
			gpRenderer->SetupLights(&Pos, model->GetRadius(), model->GlobalLight, Lights);
		}

		if (Bit1 == 1 && ProjectedRadius > 0.026666667f) {
			pModel->RenderShadowVolume(*this);
		}

		pModel->Render(*this);
	}
}

// FUNCTION: LEGORACERS2 0x4a9cb0
void cRenderObject::RenderShadow()
{
	if (pModel) {
		float dist = Dist;
		ProjectedRadius = gpRenderer->FUN_inline_Size(dist, pModel->Radius);
		if (Bit1 == 1 && ProjectedRadius > 0.026666667f) {
			pModel->RenderShadowVolume(*this);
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

	if (pBounds) {
		return &pBounds->Centre;
	}

	return &Centre;
}

// Atexit destructor of the static above, 0x4a9d80 (compiler-generated).

// FUNCTION: LEGORACERS2 0x4a9d90
void cRenderObject::SetPosition(const Vector& p_pos)
{
	Pos = p_pos;
	cBoundingBox* bounds = pBounds;

	if (bounds) {
		cBoundingBox* src = pModel->pBoundingBox;
		UpdateBounds(bounds, src);
	}
}

// FUNCTION: LEGORACERS2 0x4a9ff0
void cRenderObject::SetOrientation(const Quaternion& p_rot)
{
	Rot = p_rot;
	cBoundingBox* bounds = pBounds;

	if (bounds) {
		cBoundingBox* src = pModel->pBoundingBox;
		UpdateBounds(bounds, src);
	}
}

// FUNCTION: LEGORACERS2 0x4aa260
void cRenderObject::SetShadowable(int p_a, char* p_b, int p_c)
{
	Flags = (Flags & ~2) | ((p_a & 1) << 1);

	if (pModel) {
		pModel->SetShadowable(p_a, p_b, p_c);
	}
}

// FUNCTION: LEGORACERS2 0x4aa2a0
void cRenderObject::SetForcedTexture(cTextureBlend& p_texture)
{
	TextureBlend = p_texture;
	gpRenderer->SetTextureCoordModifier(&TextureBlend, 0);

	if (MaterialIndex == -1 && TextureBlend.Effect == -1) {
		Flags &= ~0x10;
	}
	else {
		Flags |= 0x10;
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
		Far = DefaultFadeBack;
		Near = DefaultFadeFront;
		FadeScalar = 1.0f / (DefaultFadeBack - DefaultFadeFront);
	}
	else {
		FadeScalar = 0;
		Near = 8192.0f;
		Far = 8192.0f;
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
