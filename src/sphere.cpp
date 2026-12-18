// One compilation unit (0x5095e0 - 0x509a70): sphere tests. It opens with the maths.h initialiser
// (0x5095e0 jmp -> 0x5095f0, copy at 0x6fdff8, pi at 0x5375f0).
#include "maths.h"
#include "sphere.h"

#include <math.h>



// FUNCTION: LEGORACERS2 0x509600
int scSphere::Intersect(scSphere& p_other)
{
	float delta = m_Centre.m_x - p_other.m_Centre.m_x;
	float dy = m_Centre.m_y - p_other.m_Centre.m_y;
	float distSq = delta * delta + dy * dy;
	delta = m_Centre.m_z - p_other.m_Centre.m_z;
	distSq = delta * delta + distSq;
	float sum = p_other.m_Radius + m_Radius;

	if (sum * sum < distSq) {
		return 0;
	}

	if (distSq < 0.000001f) {
		return 0;
	}

	float len = sqrtf(distSq);
	scCollisionManager* buffer = pCollisionManager;
	cCollisionInfo* contact = &buffer->m_Contacts[buffer->m_Count];
	contact->m_FeatureFlags &= 0xfffd;
	contact->m_Normal = m_Centre;
	contact->m_Normal -= p_other.m_Centre;
	float inv = 1.0f / len;
	contact->m_Normal *= inv;
	contact->m_DepthDir = contact->m_Normal;
	contact->m_Depth = sum - len;
	contact->m_PointA = m_Centre;
	contact->m_PointA.AddScaled(contact->m_DepthDir, -m_Radius);

	scCollisionManager* manager = pCollisionManager;
	if (manager->m_Count < 0xff) {
		manager->m_Count++;
	}

	return 1;
}

// FUNCTION: LEGORACERS2 0x509760
int scSphere::RayIntersect(const Vector& p_origin, const Vector& p_dir, cCollisionInfo& p_contact)
{
	Vector d = p_origin;
	float dx = d.m_x - m_Centre.m_x;
	float dy = d.m_y - m_Centre.m_y;
	float dz = d.m_z - m_Centre.m_z;
	float a = p_dir.GetLengthSquared();
	float b = ((dz * p_dir.m_z) + (dx * p_dir.m_x)) + (dy * p_dir.m_y);
	b = b + b;
	// the original sums the squares as (dz^2 + dy^2) + dx^2
	float disc = (b * b) - ((((dz * dz) + (dy * dy)) + (dx * dx)) - m_RadiusSq) * a * 4.0f;

	if (disc < 0.0f) {
		return 0;
	}

	float t = (-b - sqrtf(disc)) / (a + a);

	if (t > p_contact.m_Depth || t < 0.0f) {
		return 0;
	}

	p_contact.m_FeatureFlags &= 0xfffd;
	p_contact.m_Depth = t;
	p_contact.m_PointA = p_origin;
	p_contact.m_PointA.m_x = (t * p_dir.m_x) + p_contact.m_PointA.m_x;
	p_contact.m_PointA.m_y = (t * p_dir.m_y) + p_contact.m_PointA.m_y;
	p_contact.m_PointA.m_z = (t * p_dir.m_z) + p_contact.m_PointA.m_z;
	p_contact.m_Normal = p_contact.m_PointA;
	p_contact.m_Normal -= m_Centre;
	// original: the radius read into a named float first; m_radius is loaded before the 1.0f (X59 named scalar, X87-NAMED-ACCUM)
	float radius = m_Radius;
	float inv = 1.0f / radius;
	p_contact.m_Normal *= inv;
	p_contact.m_DepthDir = p_contact.m_Normal;
	return 1;
}

// FUNCTION: LEGORACERS2 0x509920
float scSphere::FindCollisionDepth(const Vector& p_origin, const Vector& p_dir) const
{
	Vector centre = m_Centre;
	float dx = centre.m_x - p_origin.m_x;
	float dy = centre.m_y - p_origin.m_y;
	float dz = centre.m_z - p_origin.m_z;
	float a = (p_dir.m_z * p_dir.m_z) + (p_dir.m_y * p_dir.m_y) + (p_dir.m_x * p_dir.m_x);
	float b = ((dz * p_dir.m_z) + (dx * p_dir.m_x)) + (dy * p_dir.m_y);
	b = b + b;
	float disc = (b * b) - ((((dz * dz) + (dx * dx)) + (dy * dy)) - m_RadiusSq) * a * 4.0f;

	if (disc < 0.0f) {
		return 0.0f;
	}

	float root = sqrtf(disc);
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
void scSphere::Transform(scPhysics* p_placement)
{
	p_placement->FUN_inline_Transform(m_Centre);
}
