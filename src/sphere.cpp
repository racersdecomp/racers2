// One compilation unit (0x5095e0 - 0x509a70): sphere tests. It opens with the maths.h initialiser
// (0x5095e0 jmp -> 0x5095f0, copy at 0x6fdff8, pi at 0x5375f0).
#include "maths.h"
#include "sphere.h"

#include <math.h>


// p_out += p_v * p_s (the original reads p_v through a pointer register)
static inline void FUN_inline_SphereAddScaled(Vector& p_out, const Vector& p_v, float p_s)
{
	p_out.m_x += p_s * p_v.m_x;
	p_out.m_y += p_s * p_v.m_y;
	p_out.m_z += p_s * p_v.m_z;
}

// FUNCTION: LEGORACERS2 0x509600
int scSphere::Intersect(const scSphere* p_other)
{
	float delta = m_centre.m_x - p_other->m_centre.m_x;
	float dy = m_centre.m_y - p_other->m_centre.m_y;
	float distSq = delta * delta + dy * dy;
	delta = m_centre.m_z - p_other->m_centre.m_z;
	distSq = delta * delta + distSq;
	float sum = p_other->m_radius + m_radius;

	if (sum * sum < distSq) {
		return 0;
	}

	if (distSq < 0.000001f) {
		return 0;
	}

	float len = (float)sqrt(distSq);
	scCollisionManager* buffer = pCollisionManager;
	sContact* contact = &buffer->m_contacts[buffer->m_count];
	contact->m_unk0x4a &= 0xfffd;
	contact->m_unk0x0c = m_centre;
	contact->m_unk0x0c -= p_other->m_centre;
	float inv = 1.0f / len;
	contact->m_unk0x0c *= inv;
	contact->m_unk0x18 = contact->m_unk0x0c;
	contact->m_unk0x24 = sum - len;
	contact->m_unk0x00 = m_centre;
	FUN_inline_SphereAddScaled(contact->m_unk0x00, contact->m_unk0x18, -m_radius);

	scCollisionManager* manager = pCollisionManager;
	if (manager->m_count < 0xff) {
		manager->m_count++;
	}

	return 1;
}

// FUNCTION: LEGORACERS2 0x509760
int scSphere::RayIntersect(const Vector* p_origin, const Vector* p_dir, sContact* p_contact)
{
	Vector d = *p_origin;
	float dx = d.m_x - m_centre.m_x;
	float dy = d.m_y - m_centre.m_y;
	float dz = d.m_z - m_centre.m_z;
	float a = p_dir->GetLengthSquared();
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
	// original: the radius read into a named float first; m_radius is loaded before the 1.0f (X59 named scalar, X87-NAMED-ACCUM)
	float radius = m_radius;
	float inv = 1.0f / radius;
	p_contact->m_unk0x0c *= inv;
	p_contact->m_unk0x18 = p_contact->m_unk0x0c;
	return 1;
}

// FUNCTION: LEGORACERS2 0x509920
float scSphere::FindCollisionDepth(const Vector* p_origin, const Vector* p_dir) const
{
	Vector centre = m_centre;
	float dx = centre.m_x - p_origin->m_x;
	float dy = centre.m_y - p_origin->m_y;
	float dz = centre.m_z - p_origin->m_z;
	float a = (p_dir->m_z * p_dir->m_z) + (p_dir->m_y * p_dir->m_y) + (p_dir->m_x * p_dir->m_x);
	float b = ((dz * p_dir->m_z) + (dx * p_dir->m_x)) + (dy * p_dir->m_y);
	b = b + b;
	float disc = (b * b) - ((((dz * dz) + (dx * dx)) + (dy * dy)) - m_radiusSq) * a * 4.0f;

	if (disc < 0.0f) {
		return 0.0f;
	}

	float root = (float)sqrt(disc);
	float nearHit = (-b - root) / (a + a);
	float farHit = (root - b) / (a + a);

	if (nearHit < 0.0f) {
		nearHit = 0.0f;
	}

	if (farHit < 0.0f) {
		farHit = 0.0f;
	}

	if (farHit >= nearHit) {
		farHit = nearHit;
	}

	return farHit;
}
// FUNCTION: LEGORACERS2 0x509a40
void scSphere::Transform(const cUnk0x4f50e0* p_placement)
{
	p_placement->FUN_inline_Transform(m_centre);
}
