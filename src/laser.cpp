#include "speedconv.h"
#include "laser.h"

// Static initialisers: 0x478100 (2 pi, from maths.h), 0x478830 (g_laserUV), 0x478ba0 (the factory).

// Default texture coordinates shared by every quad: (m_a, m_b) top left, (m_c, m_d) bottom right.
struct sLaserUVRect {
	sLaserUVRect(float p_a, float p_b, float p_c, float p_d)
	{
		m_a = p_a;
		m_c = p_c;
		m_d = p_d;
		m_b = p_b;
	}

	float m_a;
	float m_b;
	float m_c;
	float m_d;
};

struct sLaserQuadDefaults {
	sLaserQuadDefaults(const sLaserUVRect& p_rect) : m_unk0x00(-1), m_rect(p_rect) {}

	int m_unk0x00;
	sLaserUVRect m_rect;
};

// FUNCTION: LEGORACERS2 0x478110
cLaserEffect::cLaserEffect(sLaserDesc* p_desc)
	: cObject(9, p_desc, 0),
	  m_start(p_desc->m_placement.m_pos),
	  m_end(p_desc->m_placement.m_rot),
	  m_unk0x8c(p_desc->m_placement.m_rot.m_w),
	  m_color(((unsigned char*) p_desc) + 0x50),
	  m_count(p_desc->m_unk0x68), m_unk0xb4(p_desc->m_unk0x6c), m_unk0xb8(p_desc->m_unk0x70),
	  m_unk0xbc(p_desc->m_unk0x74)
{
	m_dir = m_end;
	m_dir -= m_start;
	m_dir.FUN_004a4c80();
	m_curve.m_type = *(int*) &p_desc->m_placement.m_rot.m_w;
	m_curve.m_offset = p_desc->m_placement.m_unk0x20;
	m_curve.m_amplitude = p_desc->m_placement.m_unk0x24;
	m_curve.m_phase = *(float*) p_desc->m_unk0x5c;
	m_curve.m_frequency = p_desc->m_unk0x60;
	if (p_desc->m_unk0x64 != 0.0f) {
		m_unk0xac = FUN_inline_FloatToInt(255.0f / ((float) m_count * p_desc->m_unk0x64));
	}
	else {
		m_unk0xac = 0;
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
	if (!(m_flags & 0x800000)) {
		m_bolts = new cQuadRing[m_count];

		Vector delta = m_end;
		delta -= m_start;
		float step = DOUBLE_PI * m_unk0xbc / m_count;

		Vector perp;
		PerpendicularVector(&perp, &m_dir);

		int i = 0;
		float angle = 0.0f;
		float nextAngle;
		for (; i < m_count; i++, angle = nextAngle) {
			float f1 = (float) i / (float) m_count;
			float f2 = (float) (i + 1) / (float) m_count;

			Vector centreA = delta;
			Vector offsetA = perp;
			centreA *= f1;
			centreA += m_start;
			RotVectorAroundAnAxis(&offsetA, &m_dir, angle, 0);
			offsetA *= m_unk0xb8;
			centreA += offsetA;

			Vector centreB = delta;
			centreB *= f2;
			centreB += m_start;
			Vector offsetB = perp;
			nextAngle = angle + step;
			RotVectorAroundAnAxis(&offsetB, &m_dir, nextAngle, 0);
			offsetB *= m_unk0xb8;
			centreB += offsetB;

			sLaserRing ringA;
			sLaserRing ringB;
			ringA.Build(&centreA, &m_dir, m_unk0xb4);
			ringB.Build(&centreB, &m_dir, m_unk0xb4);
			m_bolts[i].FUN_00478890(ringA.m_pts, ringB.m_pts, &m_color);
		}

		if (m_unk0xac == 0) {
			m_curveObj = FUN_0047ad80(&m_curve);
		}
		else {
			float half = (float) m_count * 0.5f;
			m_curve.m_offset = half;
			m_curve.m_amplitude = half;
			m_curveObj = FUN_0047ad80(&m_curve);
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
int cLaserEffect::VTable0x18(float p_time)
{
	p_time = p_time + m_time;
	m_time = p_time;
	int v = FUN_inline_FloatToInt(m_curveObj->VTable0x04(p_time));
	if (m_unk0xac == 0) {
		if (v < 0) {
			v = 0;
		}
		else if (v > 255) {
			v = 255;
		}
		cQuadRing* bolt = m_bolts;
		for (int i = 0; i < m_count; i++, bolt++) {
			bolt->FUN_004787b0(v);
		}
	}
	else {
		if (v < 0) {
			v = 0;
		}
		else if (v > m_count - 1) {
			v = m_count - 1;
		}
		int alpha = 255;
		int n = m_count - 1;
		while (n--) {
			v--;
			if (v < 0) {
				v = m_count - 1;
			}
			m_bolts[v].FUN_004787b0(alpha);
			alpha -= m_unk0xac;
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
void cQuadRing::FUN_004787b0(unsigned char p_alpha)
{
	for (int i = 0; i < 8; i++) {
		Quad(i)->m_verts[0].m_color.m_a = p_alpha;
		Quad(i)->m_verts[1].m_color.m_a = p_alpha;
		Quad(i)->m_verts[2].m_color.m_a = p_alpha;
		Quad(i)->m_verts[3].m_color.m_a = p_alpha;
	}
	m_unk0x380 = p_alpha;
}

// FUNCTION: LEGORACERS2 0x4787e0
void cQuadRing::Render()
{
	sLaserQuad* quad = Quad(0);
	for (int i = 0; i < 8; i++, quad++) {
		int h = ((cRendererView*) gpRenderer)->FUN_004bdf00(&quad->m_verts[0]);
		((cRendererView*) gpRenderer)->m_drawer->VTable0x00(3, 0, quad, h);
	}
}

// GLOBAL: LEGORACERS2 0x5726e8
sLaserQuadDefaults g_laserQuadDefaults = sLaserQuadDefaults(sLaserUVRect(0.0f, 1.0f, 1.0f, 0.0f));

// FUNCTION: LEGORACERS2 0x478890
void cQuadRing::FUN_00478890(const Vector* p_ringA, const Vector* p_ringB, const sLaserColor* p_color)
{
	sLaserQuad* q = Quad(0);
	for (int i = 0; i < 8; i++, q++) {
		int j = i - 1;
		if (i == 0) {
			j = 7;
		}
		q->m_verts[0].m_pos = p_ringA[i];
		q->m_verts[1].m_pos = p_ringB[i];
		q->m_verts[2].m_pos = p_ringA[j];
		q->m_verts[3].m_pos = p_ringB[j];
		sLaserColor color = *p_color;
		q->m_verts[0].m_color = color;
		q->m_verts[1].m_color = color;
		q->m_verts[2].m_color = color;
		q->m_verts[3].m_color = color;
		q->m_verts[0].m_color.m_a = 0xff;
		q->m_verts[1].m_color.m_a = 0xff;
		q->m_verts[2].m_color.m_a = 0xff;
		q->m_verts[3].m_color.m_a = 0xff;
		q->m_unk0x0c = g_laserQuadDefaults.m_unk0x00;
		q->m_verts[0].m_uv.m_u = g_laserQuadDefaults.m_rect.m_a;
		q->m_verts[1].m_uv.m_u = g_laserQuadDefaults.m_rect.m_c;
		q->m_verts[2].m_uv.m_u = g_laserQuadDefaults.m_rect.m_a;
		q->m_verts[3].m_uv.m_u = g_laserQuadDefaults.m_rect.m_c;
		q->m_verts[0].m_uv.m_v = g_laserQuadDefaults.m_rect.m_b;
		q->m_verts[1].m_uv.m_v = g_laserQuadDefaults.m_rect.m_b;
		q->m_verts[2].m_uv.m_v = g_laserQuadDefaults.m_rect.m_d;
		q->m_verts[3].m_uv.m_v = g_laserQuadDefaults.m_rect.m_d;
		q->m_unk0x04 = 1;
	}
}

// FUNCTION: LEGORACERS2 0x4789b0
void sLaserRing::Build(const Vector* p_centre, const Vector* p_axis, float p_radius)
{
	float step = DOUBLE_PI * 0.125f;
	Vector start;
	PerpendicularVector(&start, p_axis);
	Vector* p = m_pts;
	for (int i = 0; i < 8; i++, p++) {
		float* e = &p->m_z;
		*p = start;
		RotVectorAroundAnAxis(p, p_axis, (float) i * step, 0);
		p->m_x = p_radius * p->m_x;
		e[-1] = p_radius * e[-1];
		e[0] = p_radius * e[0];
		p->m_x = p->m_x + p_centre->m_x;
		float ey = e[-1];
		e[-1] = ey + p_centre->m_y;
		e[0] = p_centre->m_z + e[0];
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
void PerpendicularVector(Vector* p_out, const Vector* p_axis)
{
	float e[3];
	e[0] = 0.0f;
	e[1] = 0.0f;
	e[2] = 0.0f;
	float* pick = e;
	float m = p_axis->m_x;
	if (p_axis->m_y < m) {
		m = p_axis->m_y;
		pick = e + 1;
	}
	if (p_axis->m_z < m) {
		pick = e + 2;
	}
	*pick = 1.0f;
	float inv = 1.0f / LaserLenSq(p_axis->m_x, p_axis->m_y, p_axis->m_z);
	float d = e[1] * p_axis->m_y;
	d += e[2] * p_axis->m_z;
	d += e[0] * p_axis->m_x;
	float s = d * inv * inv;
	Vector t;
	t.m_x = s * p_axis->m_x;
	t.m_y = s * p_axis->m_y;
	t.m_z = s * p_axis->m_z;
	*p_out = *(Vector*) e;
	*p_out -= t;
	p_out->FUN_004a4c80();
}

// FUNCTION: LEGORACERS2 0x478b60
cObject* cRegisterLaser::MakeGameObj(int p_unused, sObjectDesc* p_desc)
{
	return new cLaserEffect((sLaserDesc*) p_desc);
}

// GLOBAL: LEGORACERS2 0x5726c8
cRegisterLaser g_laserFactory = cRegisterLaser("cLaser");

// GLOBAL: LEGORACERS2 0x5478ec
cObjectFactory* g_unk0x5478ec = &g_laserFactory;
