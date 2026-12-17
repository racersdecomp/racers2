#include "speedconv.h"
#include "laser.h"
#include "overlay.h"
#include "renderer.h"

// Static initialisers: 0x478100 (2 pi, from maths.h), 0x478830 (g_laserUV), 0x478ba0 (the factory).

// FUNCTION: LEGORACERS2 0x478110
cLaserEffect::cLaserEffect(sInitLaser* p_desc)
	: cObject(tGeneral, p_desc, 0),
	  m_start(p_desc->m_start),
	  m_end(p_desc->m_end),
	  m_unk0x8c(p_desc->m_curveType),
	  m_color(p_desc->m_rgba),
	  m_count(p_desc->m_segmentCount), m_tubeRadius(p_desc->m_tubeRadius), m_spiralRadius(p_desc->m_spiralRadius),
	  m_spiralTurns(p_desc->m_spiralTurns)
{
	m_dir = m_end;
	m_dir -= m_start;
	m_dir.Normalise();
	m_curve.m_type = p_desc->m_curveType;
	m_curve.m_offset = p_desc->m_offset;
	m_curve.m_amplitude = p_desc->m_amplitude;
	m_curve.m_phase = p_desc->m_phase;
	m_curve.m_frequency = p_desc->m_frequency;
	if (p_desc->m_tailFraction != 0.0f) {
		m_tailAlphaStep = FloatToInt(255.0f / ((float) m_count * p_desc->m_tailFraction));
	}
	else {
		m_tailAlphaStep = 0;
	}
}

// SYNTHETIC: LEGORACERS2 0x478270
// cLaserEffect::`scalar deleting destructor'

// FUNCTION: LEGORACERS2 0x478290
cLaserEffect::~cLaserEffect()
{
}

// FUNCTION: LEGORACERS2 0x4782a0
void cLaserEffect::InitialiseObject()
{
	if (!(GetControl().GetMemAlloced())) {
		m_bolts = new cQuadRing[m_count];

		Vector delta = m_end;
		delta -= m_start;
		float step = DOUBLE_PI * m_spiralTurns / m_count;

		Vector perp;
		PerpendicularVector(perp, m_dir);

		int i = 0;
		float angle = 0.0f;
		float nextAngle;
		for (; i < m_count; i++, angle = nextAngle) {
			float startFraction = (float) i / (float) m_count;
			float endFraction = (float) (i + 1) / (float) m_count;

			Vector centreA = delta;
			Vector offsetA = perp;
			centreA *= startFraction;
			centreA += m_start;
			RotVectorAroundAnAxis(offsetA, m_dir, angle, 0);
			offsetA *= m_spiralRadius;
			centreA += offsetA;

			Vector centreB = delta;
			centreB *= endFraction;
			centreB += m_start;
			Vector offsetB = perp;
			nextAngle = angle + step;
			RotVectorAroundAnAxis(offsetB, m_dir, nextAngle, 0);
			offsetB *= m_spiralRadius;
			centreB += offsetB;

			sLaserRing ringA;
			sLaserRing ringB;
			ringA.Build(centreA, m_dir, m_tubeRadius);
			ringB.Build(centreB, m_dir, m_tubeRadius);
			m_bolts[i].Build(*ringA.m_pts, *ringB.m_pts, m_color);
		}

		if (m_tailAlphaStep == 0) {
			m_curveObj = CreateWave(&m_curve);
		}
		else {
			float half = (float) m_count * 0.5f;
			m_curve.m_offset = half;
			m_curve.m_amplitude = half;
			m_curveObj = CreateWave(&m_curve);
		}
	}

	cObject::InitialiseObject();
	m_time = 0.0f;
}

// FUNCTION: LEGORACERS2 0x478620
void cLaserEffect::ShutDownObject()
{
	cObject::ShutDownObject();
	if (m_curveObj) {
		delete m_curveObj; // the virtual deleting destructor (slot 0)
	}
	delete m_bolts;
}

// FUNCTION: LEGORACERS2 0x478650
int cLaserEffect::UpdateObject(float p_time)
{
	p_time = p_time + m_time;
	m_time = p_time;
	int intensity = FloatToInt(m_curveObj->Evaluate(p_time));
	if (m_tailAlphaStep == 0) {
		if (intensity < 0) {
			intensity = 0;
		}
		else if (intensity > 255) {
			intensity = 255;
		}
		cQuadRing* bolt = m_bolts;
		for (int i = 0; i < m_count; i++, bolt++) {
			bolt->SetAlpha(intensity);
		}
	}
	else {
		if (intensity < 0) {
			intensity = 0;
		}
		else if (intensity > m_count - 1) {
			intensity = m_count - 1;
		}
		int alpha = 255;
		int n = m_count - 1;
		while (n--) {
			intensity--;
			if (intensity < 0) {
				intensity = m_count - 1;
			}
			m_bolts[intensity].SetAlpha(alpha);
			alpha -= m_tailAlphaStep;
			if (alpha < 15) {
				alpha = 15;
			}
		}
	}
	return 1;
}

// FUNCTION: LEGORACERS2 0x478770
void cLaserEffect::Render()
{
	cQuadRing* bolt = m_bolts;
	for (int i = 0; i < m_count; i++, bolt++) {
		bolt->Render();
	}
}

// FUNCTION: LEGORACERS2 0x4787b0
void cQuadRing::SetAlpha(unsigned char p_alpha)
{
	for (int i = 0; i < 8; i++) {
		m_quads[i].m_verts[0].m_color.m_alpha = p_alpha;
		m_quads[i].m_verts[1].m_color.m_alpha = p_alpha;
		m_quads[i].m_verts[2].m_color.m_alpha = p_alpha;
		m_quads[i].m_verts[3].m_color.m_alpha = p_alpha;
	}
	m_alpha = p_alpha;
}

// FUNCTION: LEGORACERS2 0x4787e0
void cQuadRing::Render()
{
	cPolygon* quad = m_quads;
	for (int i = 0; i < 8; i++, quad++) {
		int handle = gpRenderer->GetZOrder(&quad->m_verts[0].m_pos);
		gpRenderer->m_caches[0]->Add(tPolygon, 0, quad, handle);
	}
}

// The texture rectangle every laser quad uses: no texture, the whole image (cTextureRect, overlay.h).
// GLOBAL: LEGORACERS2 0x5726e8
cTextureRect g_laserQuadDefaults = cTextureRect(-1, sPoint(0.0f, 1.0f), sPoint(1.0f, 0.0f));

// FUNCTION: LEGORACERS2 0x478890
void cQuadRing::Build(const Vector& p_ringARef, const Vector& p_ringBRef, const cBGRA& p_color)
{
	const Vector* p_ringA = &p_ringARef;
	const Vector* p_ringB = &p_ringBRef;
	cPolygon* quad = m_quads;
	for (int i = 0; i < 8; i++, quad++) {
		int j = i - 1;
		if (i == 0) {
			j = 7;
		}
		quad->m_verts[0].m_pos = p_ringA[i];
		quad->m_verts[1].m_pos = p_ringB[i];
		quad->m_verts[2].m_pos = p_ringA[j];
		quad->m_verts[3].m_pos = p_ringB[j];
		cBGRA color = p_color;
		quad->m_verts[0].m_color = color;
		quad->m_verts[1].m_color = color;
		quad->m_verts[2].m_color = color;
		quad->m_verts[3].m_color = color;
		quad->m_verts[0].m_color.m_alpha = 0xff;
		quad->m_verts[1].m_color.m_alpha = 0xff;
		quad->m_verts[2].m_color.m_alpha = 0xff;
		quad->m_verts[3].m_color.m_alpha = 0xff;
		quad->m_texture = g_laserQuadDefaults.m_page;
		quad->m_verts[0].m_uv[0].m_x = g_laserQuadDefaults.m_uv[0].m_x;
		quad->m_verts[1].m_uv[0].m_x = g_laserQuadDefaults.m_uv[1].m_x;
		quad->m_verts[2].m_uv[0].m_x = g_laserQuadDefaults.m_uv[0].m_x;
		quad->m_verts[3].m_uv[0].m_x = g_laserQuadDefaults.m_uv[1].m_x;
		quad->m_verts[0].m_uv[0].m_y = g_laserQuadDefaults.m_uv[0].m_y;
		quad->m_verts[1].m_uv[0].m_y = g_laserQuadDefaults.m_uv[0].m_y;
		quad->m_verts[2].m_uv[0].m_y = g_laserQuadDefaults.m_uv[1].m_y;
		quad->m_verts[3].m_uv[0].m_y = g_laserQuadDefaults.m_uv[1].m_y;
		quad->m_blend = 1;
	}
}

// FUNCTION: LEGORACERS2 0x4789b0
void sLaserRing::Build(const Vector& p_centre, const Vector& p_axis, float p_radius)
{
	float step = DOUBLE_PI * 0.125f;
	Vector start;
	PerpendicularVector(start, p_axis);
	Vector* point = m_pts;
	for (int i = 0; i < 8; i++, point++) {
		float* pointZ = &point->m_z;
		*point = start;
		RotVectorAroundAnAxis(*point, p_axis, (float) i * step, 0);
		point->m_x = p_radius * point->m_x;
		pointZ[-1] = p_radius * pointZ[-1];
		pointZ[0] = p_radius * pointZ[0];
		point->m_x = point->m_x + p_centre.m_x;
		float y = pointZ[-1];
		pointZ[-1] = y + p_centre.m_y;
		pointZ[0] = p_centre.m_z + pointZ[0];
	}
}

static inline float LaserLenSq(float p_x, float p_y, float p_z)
{
	float r = p_z * p_z;
	r += p_y * p_y;
	r += p_x * p_x;
	return r;
}

// FUNCTION: LEGORACERS2 0x478a70
void PerpendicularVector(Vector& p_out, const Vector& p_axis)
{
	Vector unit;
	unit.m_x = 0.0f;
	unit.m_y = 0.0f;
	unit.m_z = 0.0f;
	float* pick = &unit.m_x;
	float smallest = p_axis.m_x;
	if (p_axis.m_y < smallest) {
		smallest = p_axis.m_y;
		pick = &unit.m_y;
	}
	if (p_axis.m_z < smallest) {
		pick = &unit.m_z;
	}
	*pick = 1.0f;
	float inv = 1.0f / LaserLenSq(p_axis.m_x, p_axis.m_y, p_axis.m_z);
	float dot = unit.m_y * p_axis.m_y;
	dot += unit.m_z * p_axis.m_z;
	dot += unit.m_x * p_axis.m_x;
	float scale = dot * inv * inv;
	Vector along;
	along.m_x = scale * p_axis.m_x;
	along.m_y = scale * p_axis.m_y;
	along.m_z = scale * p_axis.m_z;
	p_out = unit;
	p_out -= along;
	p_out.Normalise();
}

// FUNCTION: LEGORACERS2 0x478b60
cObject* cRegisterLaser::MakeGameObj(int p_unused, void* p_desc)
{
	return new cLaserEffect((sInitLaser*) p_desc);
}

// GLOBAL: LEGORACERS2 0x5726c8
cRegisterLaser g_laserFactory = cRegisterLaser("cLaser");

// GLOBAL: LEGORACERS2 0x5478ec
cObjectFactory* pRegisterLaser = &g_laserFactory;
