#include "laser.h"

// Static initialisers: 0x478100 (2 pi, from maths.h), 0x478830 (g_laserUV), 0x478ba0 (the factory).

// Default texture coordinates shared by every quad: (m_a, m_b) top left, (m_c, m_d) bottom right.
struct sLaserUVRect {
	sLaserUVRect(float p_a, float p_b, float p_c, float p_d)
	{
		m_a = p_a;
		m_c = p_b;
		m_d = p_c;
		m_b = p_d;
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

// GLOBAL: LEGORACERS2 0x5726e8
sLaserQuadDefaults g_laserQuadDefaults(sLaserUVRect(0.0f, 1.0f, 1.0f, 0.0f));

// GLOBAL: LEGORACERS2 0x5726c8
cLaserFactory g_laserFactory = cLaserFactory("cLaser");

// GLOBAL: LEGORACERS2 0x5478ec
cObjectFactory* g_unk0x5478ec = &g_laserFactory;

// FUNCTION: LEGORACERS2 0x478110
cLaser::cLaser(sLaserDesc* p_desc)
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

// FUNCTION: LEGORACERS2 0x478290
cLaser::~cLaser()
{
}

// FUNCTION: LEGORACERS2 0x4782a0
void cLaser::FUN_004a2f10()
{
	if (!(m_flags & 0x800000)) {
		m_bolts = new sLaserBolt[m_count];

		sVec3 delta;
		delta.m_x = m_end.m_x - m_start.m_x;
		delta.m_y = m_end.m_y - m_start.m_y;
		delta.m_z = m_end.m_z - m_start.m_z;
		float step = g_twoPi * m_unk0xbc / m_count;

		sVec3 perp;
		FUN_00478a70(&perp, &m_dir);

		float angle = 0.0f;
		for (int i = 0; i < m_count; i++) {
			float f1 = (float) i / (float) m_count;
			float f2 = (float) (i + 1) / (float) m_count;

			sVec3 offsetA = perp;
			sVec3 centreA;
			centreA.m_x = delta.m_x * f1 + m_start.m_x;
			centreA.m_y = delta.m_y * f1 + m_start.m_y;
			centreA.m_z = delta.m_z * f1 + m_start.m_z;
			FUN_004a5d20(&offsetA, &m_dir, angle, 0);
			offsetA.m_x = offsetA.m_x * m_unk0xb8;
			offsetA.m_y = m_unk0xb8 * offsetA.m_y;
			offsetA.m_z = offsetA.m_z * m_unk0xb8;
			centreA.m_x = offsetA.m_x + centreA.m_x;
			centreA.m_y = centreA.m_y + offsetA.m_y;
			centreA.m_z = centreA.m_z + offsetA.m_z;

			sVec3 offsetB = perp;
			sVec3 centreB;
			centreB.m_x = delta.m_x * f2 + m_start.m_x;
			centreB.m_y = delta.m_y * f2 + m_start.m_y;
			centreB.m_z = delta.m_z * f2 + m_start.m_z;
			float nextAngle = angle + step;
			FUN_004a5d20(&offsetB, &m_dir, nextAngle, 0);
			offsetB.m_x = offsetB.m_x * m_unk0xb8;
			offsetB.m_y = offsetB.m_y * m_unk0xb8;
			offsetB.m_z = offsetB.m_z * m_unk0xb8;
			centreB.m_x = offsetB.m_x + centreB.m_x;
			centreB.m_y = centreB.m_y + offsetB.m_y;
			centreB.m_z = centreB.m_z + offsetB.m_z;

			sLaserRing ringA;
			sLaserRing ringB;
			ringA.FUN_004789b0(&centreA, &m_dir, m_unk0xb4);
			ringB.FUN_004789b0(&centreB, &m_dir, m_unk0xb4);
			m_bolts[i].FUN_00478890(ringA.m_pts, ringB.m_pts, &m_color);
			angle = nextAngle;
		}

		if (m_unk0xac) {
			float half = (float) m_count * 0.5f;
			m_curve.m_offset = half;
			m_curve.m_amplitude = half;
		}

		m_curveObj = FUN_0047ad80(&m_curve);
	}

	cObject::FUN_004a2f10();
	m_time = 0.0f;
}

// FUNCTION: LEGORACERS2 0x478620
void cLaser::FUN_004a2fe0()
{
	cObject::FUN_004a2fe0();
	if (m_curveObj) {
		delete m_curveObj; // the virtual deleting destructor (slot 0)
	}
	delete m_bolts;
}

// FUNCTION: LEGORACERS2 0x478650
int cLaser::VTable0x18(float p_time)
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
		sLaserBolt* bolt = m_bolts;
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
		for (int n = m_count - 1; n != 0; n--) {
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
void cLaser::VTable0x30()
{
	sLaserBolt* bolt = m_bolts;
	for (int i = 0; i < m_count; i++, bolt++) {
		bolt->FUN_004787e0();
	}
}

// FUNCTION: LEGORACERS2 0x4787b0
void sLaserBolt::FUN_004787b0(unsigned char p_alpha)
{
	for (int i = 0; i < 8; i++) {
		m_quads[i].m_verts[0].m_color.m_a = p_alpha;
		m_quads[i].m_verts[1].m_color.m_a = p_alpha;
		m_quads[i].m_verts[2].m_color.m_a = p_alpha;
		m_quads[i].m_verts[3].m_color.m_a = p_alpha;
	}
	m_unk0x380 = p_alpha;
}

// FUNCTION: LEGORACERS2 0x4787e0
void sLaserBolt::FUN_004787e0()
{
	sLaserQuad* quad = m_quads;
	for (int i = 0; i < 8; i++, quad++) {
		int h = ((cRendererView*) g_unk0x549dfc)->FUN_004bdf00(&quad->m_verts[0]);
		((cRendererView*) g_unk0x549dfc)->m_drawer->VTable0x00(3, 0, quad, h);
	}
}

// FUNCTION: LEGORACERS2 0x478890
void sLaserBolt::FUN_00478890(const sVec3* p_ringA, const sVec3* p_ringB, const sLaserColor* p_color)
{
	sLaserQuad* q = m_quads;
	for (int i = 0; i < 8; i++, q++) {
		int j = i - 1;
		if (i == 0) {
			j = 7;
		}
		q->m_verts[0].m_pos = p_ringA[i];
		q->m_verts[1].m_pos = p_ringB[i];
		q->m_verts[2].m_pos = p_ringA[j];
		q->m_verts[3].m_pos = p_ringB[j];
		q->m_verts[0].m_color = *p_color;
		q->m_verts[1].m_color = *p_color;
		q->m_verts[2].m_color = *p_color;
		q->m_verts[3].m_color = *p_color;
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
void sLaserRing::FUN_004789b0(const sVec3* p_centre, const sVec3* p_axis, float p_radius)
{
	float step = g_twoPi * 0.125f;
	sVec3 start;
	FUN_00478a70(&start, p_axis);
	sVec3* p = m_pts;
	for (int i = 0; i < 8; i++, p++) {
		float* e = &p->m_z;
		*p = start;
		FUN_004a5d20(p, p_axis, (float) i * step, 0);
		p->m_x = p_radius * p->m_x;
		e[-1] = p_radius * e[-1];
		e[0] = p_radius * e[0];
		p->m_x = p->m_x + p_centre->m_x;
		float ey = e[-1];
		e[-1] = ey + p_centre->m_y;
		e[0] = p_centre->m_z + e[0];
	}
}

// FUNCTION: LEGORACERS2 0x478a70
void FUN_00478a70(sVec3* p_out, const sVec3* p_axis)
{
	float v[4];
	float py;
	float* pick = v;
	v[0] = 0.0f;
	v[1] = 0.0f;
	v[2] = 0.0f;
	float m = p_axis->m_x;
	if (p_axis->m_y < m) {
		m = p_axis->m_y;
		pick = v + 1;
	}
	if (p_axis->m_z < m) {
		pick = v + 2;
	}
	*pick = 1.0f;
	float s = 1.0f / (p_axis->m_x * p_axis->m_x + p_axis->m_y * p_axis->m_y + p_axis->m_z * p_axis->m_z);
	s = (v[0] * p_axis->m_x + v[2] * p_axis->m_z + v[1] * p_axis->m_y) * s * s;
	v[3] = s * p_axis->m_x;
	py = s * p_axis->m_y;
	p_out->m_x = v[0];
	p_out->m_y = v[1];
	p_out->m_z = v[2];
	p_out->m_x = p_out->m_x - v[3];
	p_out->m_y = p_out->m_y - py;
	p_out->m_z = p_out->m_z - s * p_axis->m_z;
	p_out->FUN_004a4c80();
}

// FUNCTION: LEGORACERS2 0x478b60
cObject* cLaserFactory::FUN_004a3e60(int p_unused, sObjectDesc* p_desc)
{
	return new cLaser((sLaserDesc*) p_desc);
}
