// One compilation unit (0x5095e0 - 0x509a70): sphere tests. It opens with the maths.h initialiser
// (0x5095e0 jmp -> 0x5095f0, copy at 0x6fdff8, pi at 0x5375f0).
#include "maths.h"
#include "sphere.h"

#include <math.h>

// FUNCTION: LEGORACERS2 0x509a40
void sSphere::FUN_00509a40(const cUnk0x4f50e0* p_placement)
{
	p_placement->FUN_inline_Transform(m_centre);
}

// p_out += p_v * p_s (the original reads p_v through a pointer register)
static inline void FUN_inline_SphereAddScaled(sVec3& p_out, const sVec3& p_v, float p_s)
{
	p_out.m_x += p_s * p_v.m_x;
	p_out.m_y += p_s * p_v.m_y;
	p_out.m_z += p_s * p_v.m_z;
}

// FUNCTION: LEGORACERS2 0x509600
int sSphere::FUN_00509600(const sSphere* p_other)
{
	float d = m_centre.m_x - p_other->m_centre.m_x;
	float dy = m_centre.m_y - p_other->m_centre.m_y;
	float distSq = d * d + dy * dy;
	d = m_centre.m_z - p_other->m_centre.m_z;
	distSq = d * d + distSq;
	float sum = p_other->m_radius + m_radius;

	if (sum * sum < distSq) {
		return 0;
	}

	if (distSq < 0.000001f) {
		return 0;
	}

	float len = (float)sqrt(distSq);
	cContactBuffer* buffer = g_unk0x679e30;
	sContact* contact = &buffer->m_contacts[buffer->m_count];
	contact->m_unk0x4a &= 0xfffd;
	contact->m_unk0x0c = m_centre;
	contact->m_unk0x0c -= p_other->m_centre;
	len = 1.0f / len;
	contact->m_unk0x0c *= len;
	contact->m_unk0x18 = contact->m_unk0x0c;
	contact->m_unk0x24 = sum - (float)sqrt(distSq);
	contact->m_unk0x00 = m_centre;
	FUN_inline_SphereAddScaled(contact->m_unk0x00, contact->m_unk0x18, -m_radius);

	cContactBuffer* b = g_unk0x679e30;
	if (b->m_count < 0xff) {
		b->m_count++;
	}

	return 1;
}

// FUNCTION: LEGORACERS2 0x509760
int sSphere::FUN_00509760(const sVec3* p_origin, const sVec3* p_dir, sContact* p_contact)
{
	sVec3 d = *p_origin;
	float dx = d.m_x - m_centre.m_x;
	float dy = d.m_y - m_centre.m_y;
	float dz = d.m_z - m_centre.m_z;
	float a = ((p_dir->m_x * p_dir->m_x) + (p_dir->m_y * p_dir->m_y)) + (p_dir->m_z * p_dir->m_z);
	float b = ((dz * p_dir->m_z) + (dx * p_dir->m_x)) + (dy * p_dir->m_y);
	b = b + b;
	// the original sums the squares as (dz^2 + dy^2) + dx^2
	float disc = (b * b) - ((((dz * dz) + (dy * dy)) + (dx * dx)) - m_radiusSq) * a * 4.0f;

	if (disc < 0.0f) {
		return 0;
	}

	float t = (-b - (float)sqrt(disc)) / (a + a);

	if (t > p_contact->m_unk0x24 || t < 0.0f) {
		return 0;
	}

	p_contact->m_unk0x4a &= 0xfffd;
	p_contact->m_unk0x24 = t;
	p_contact->m_unk0x00 = *p_origin;
	p_contact->m_unk0x00.m_x = (t * p_dir->m_x) + p_contact->m_unk0x00.m_x;
	p_contact->m_unk0x00.m_y = (t * p_dir->m_y) + p_contact->m_unk0x00.m_y;
	p_contact->m_unk0x00.m_z = (t * p_dir->m_z) + p_contact->m_unk0x00.m_z;
	p_contact->m_unk0x0c = p_contact->m_unk0x00;
	p_contact->m_unk0x0c -= m_centre;
	float r = m_radius; // match-only: m_radius loaded before the 1.0f (fdivr)
	float inv = 1.0f / r;
	p_contact->m_unk0x0c *= inv;
	p_contact->m_unk0x18 = p_contact->m_unk0x0c;
	return 1;
}

// FUNCTION: LEGORACERS2 0x509920
float sSphere::FUN_00509920(const sVec3* p_origin, const sVec3* p_dir)
{
	sVec3 d = m_centre;
	float dx = d.m_x - p_origin->m_x;
	float dy = d.m_y - p_origin->m_y;
	float dz = d.m_z - p_origin->m_z;
	float a = (p_dir->m_z * p_dir->m_z) + (p_dir->m_y * p_dir->m_y) + (p_dir->m_x * p_dir->m_x);
	float b = ((dz * p_dir->m_z) + (dx * p_dir->m_x)) + (dy * p_dir->m_y);
	b = b + b;
	float disc = (b * b) - ((((dz * dz) + (dx * dx)) + (dy * dy)) - m_radiusSq) * a * 4.0f;

	if (disc < 0.0f) {
		return 0.0f;
	}

	float root = (float)sqrt(disc);
	float t0 = (-b - root) / (a + a);
	float t1 = (root - b) / (a + a);

	if (t0 < 0.0f) {
		t0 = 0.0f;
	}

	if (t1 < 0.0f) {
		t1 = 0.0f;
	}

	if (t1 >= t0) {
		t1 = t0;
	}

	return t1;
}
