// This unit's pi (maths.h's g_pi is made an alias of it: one copy in .rdata, rule D3).
// GLOBAL: LEGORACERS2 0x535360
static const float c_pi = 3.1415927f;
#define LR2_UNIT_PI c_pi

#include "maths.h"

// match-only (x16b): operator/= as a member, local to this unit (a Vector member renumbers every unit's symbols).
struct VectorDiv : public Vector {
	Vector& operator/=(float p_d) { return *this *= 1.0f / p_d; }
};

#include <math.h>


// 0x4a4c60 (jmp thunk) / 0x4a4c70: compiler-generated dynamic initialiser of this unit's copy of
// DOUBLE_PI (0x578cbc), from maths.h. Not annotated.

// GLOBAL: LEGORACERS2 0x578cc0
float g_sineTable[256];

// GLOBAL: LEGORACERS2 0x5790c0
int g_sineTableReady;

// FUNCTION: LEGORACERS2 0x4a4c80
float Vector::Normalise()
{
	float len = sqrt(m_x * m_x + m_y * m_y + m_z * m_z);
	if (len == 0.0f) {
		return 0.0f;
	}

	float inv = 1.0f / len;
	m_x = inv * m_x;
	m_y = inv * m_y;
	m_z = inv * m_z;
	return len;
}

// FUNCTION: LEGORACERS2 0x4a4ce0
void Vector::LinearInterpolation(const Vector& p_a, const Vector& p_b, float p_t)
{
	m_x = p_t * p_a.m_x;
	m_y = p_t * p_a.m_y;
	m_z = p_t * p_a.m_z;
	p_t = 1.0f - p_t;
	m_x = p_t * p_b.m_x + m_x;
	m_y = p_t * p_b.m_y + m_y;
	m_z = p_t * p_b.m_z + m_z;
}

// FUNCTION: LEGORACERS2 0x4a4d30
Matrix& Matrix::FUN_004a4d30(const Quaternion* p_rot)
{
	float xx = (p_rot->m_x * p_rot->m_x) * 2.0f;
	float yy = (p_rot->m_y * p_rot->m_y) * 2.0f;
	float zz = (p_rot->m_z * p_rot->m_z) * 2.0f;
	float w2 = p_rot->m_w * 2.0f;
	float wx = w2 * p_rot->m_x;
	float wy = w2 * p_rot->m_y;
	float wz = w2 * p_rot->m_z;
	float xy = (p_rot->m_x * p_rot->m_y) * 2.0f;
	float xz = (p_rot->m_x * p_rot->m_z) * 2.0f;
	float yz = (p_rot->m_y * p_rot->m_z) * 2.0f;

	m_m[0][0] = 1.0f - yy - zz;
	m_m[0][1] = xy - wz;
	m_m[0][2] = xz + wy;
	m_m[1][0] = xy + wz;
	m_m[1][1] = 1.0f - xx - zz;
	m_m[1][2] = yz - wx;
	m_m[2][0] = xz - wy;
	m_m[2][1] = yz + wx;
	m_m[2][2] = 1.0f - xx - yy;
	return *this;
}

// FUNCTION: LEGORACERS2 0x4a4e00
Vector& Vector::FUN_004a4e00(const Matrix& p_m)
{
	float x = (p_m.m_m[0][0] * m_x) + (p_m.m_m[0][1] * m_y) + (p_m.m_m[0][2] * m_z);
	float y = (p_m.m_m[1][0] * m_x) + (p_m.m_m[1][1] * m_y) + (p_m.m_m[1][2] * m_z);
	float z = (p_m.m_m[2][0] * m_x) + (p_m.m_m[2][1] * m_y) + (p_m.m_m[2][2] * m_z);
	m_z = z;
	m_y = y;
	m_x = x;
	return *this;
}

// FUNCTION: LEGORACERS2 0x4a4e50
Vector& Vector::TransposedMatMul(const Matrix& p_m)
{
	float x = (p_m.m_m[0][0] * m_x) + (p_m.m_m[1][0] * m_y) + (p_m.m_m[2][0] * m_z);
	float y = (p_m.m_m[0][1] * m_x) + (p_m.m_m[1][1] * m_y) + (p_m.m_m[2][1] * m_z);
	float z = (p_m.m_m[0][2] * m_x) + (p_m.m_m[1][2] * m_y) + (p_m.m_m[2][2] * m_z);
	m_z = z;
	m_y = y;
	m_x = x;
	return *this;
}

// FUNCTION: LEGORACERS2 0x4a4ea0
Matrix& Matrix::GetMatMul(const Matrix& p_a, const Matrix& p_b)
{
	for (int i = 0; i < 3; i++) {
		float a0 = p_a.m_m[i][0];
		float a1 = p_a.m_m[i][1];
		float a2 = p_a.m_m[i][2];
		for (int j = 0; j < 3; j++) {
			float sum = a0 * p_b.m_m[0][j];
			sum += a1 * p_b.m_m[1][j];
			sum += a2 * p_b.m_m[2][j];
			m_m[i][j] = sum;
		}
	}
	return *this;
}

// FUNCTION: LEGORACERS2 0x4a4f00
Matrix& Matrix::GetMatMulTransposedFirst(const Matrix& p_a, const Matrix& p_b)
{
	for (int i = 0; i < 3; i++) {
		float a0 = p_a.m_m[0][i];
		float a1 = p_a.m_m[1][i];
		float a2 = p_a.m_m[2][i];
		for (int j = 0; j < 3; j++) {
			float sum = a0 * p_b.m_m[0][j];
			sum += a1 * p_b.m_m[1][j];
			sum += a2 * p_b.m_m[2][j];
			m_m[i][j] = sum;
		}
	}
	return *this;
}

// FUNCTION: LEGORACERS2 0x4a4f60
Matrix& Matrix::RotAnglesToMatrix(const Vector& p_angles)
{
	float sx = sin(p_angles.m_x);
	float cx = cos(p_angles.m_x);
	float sy = sin(p_angles.m_y);
	float cy = cos(p_angles.m_y);
	float sz = sin(p_angles.m_z);
	float cz = cos(p_angles.m_z);
	float sysx = sy * sx;
	float sycx = sy * cx;

	m_m[0][0] = cz * cy;
	m_m[0][1] = -(sz * cy);
	m_m[0][2] = sy;
	m_m[1][0] = (sysx * cz) + (sz * cx);
	m_m[1][1] = (-sysx * sz) + (cz * cx);
	m_m[1][2] = -(cy * sx);
	m_m[2][0] = (-sycx * cz) + (sz * sx);
	m_m[2][1] = (sycx * sz) + (cz * sx);
	m_m[2][2] = cy * cx;
	return *this;
}

// FUNCTION: LEGORACERS2 0x4a5040
Matrix& Matrix::Transpose(const Matrix& p_m)
{
	for (int i = 0; i < 3; i++) {
		for (int j = 0; j < 3; j++) {
			m_m[i][j] = p_m.m_m[j][i];
		}
	}
	return *this;
}

// FUNCTION: LEGORACERS2 0x4a5080
Matrix& Matrix::CreateSkewSymTransSquared(const Vector& p_v)
{
	float xx = p_v.m_x * p_v.m_x;
	float yy = p_v.m_y * p_v.m_y;
	float zz = p_v.m_z * p_v.m_z;
	float xy = -(p_v.m_y * p_v.m_x);
	float xz = -(p_v.m_z * p_v.m_x);
	float yz = -(p_v.m_z * p_v.m_y);

	m_m[0][0] = yy + zz;
	m_m[1][1] = xx + zz;
	m_m[2][2] = xx + yy;
	m_m[0][1] = m_m[1][0] = xy;
	m_m[0][2] = m_m[2][0] = xz;
	m_m[2][1] = m_m[1][2] = yz;
	return *this;
}

// FUNCTION: LEGORACERS2 0x4a5110
Matrix& Matrix::FUN_004a5110(const Matrix& p_m)
{
	for (int i = 0; i < 3; i++) {
		m_m[i][0] += p_m.m_m[i][0];
		m_m[i][1] += p_m.m_m[i][1];
		m_m[i][2] += p_m.m_m[i][2];
	}
	return *this;
}

// FUNCTION: LEGORACERS2 0x4a5150
Matrix& Matrix::Invert(const Matrix& p_m)
{
	float det = p_m.Determinant();
	float inv = 0.0f;
	if (det != 0.0f) {
		inv = 1.0f / det;
	}

	int idx[5] = {0, 1, 2, 0, 1};
	for (int i = 0; i < 3; i++) {
		int a = idx[i + 1];
		int b = idx[i + 2];
		for (int j = 0; j < 3; j++) {
			int c = idx[j + 1];
			int d = idx[j + 2];
			m_m[j][i] = ((p_m.m_m[a][c] * p_m.m_m[b][d]) - (p_m.m_m[a][d] * p_m.m_m[b][c])) * inv;
		}
	}
	return *this;
}

// FUNCTION: LEGORACERS2 0x4a5250
float Matrix::Determinant() const
{
	float det = ((m_m[1][1] * m_m[2][2]) - (m_m[1][2] * m_m[2][1])) * m_m[0][0];
	det += ((m_m[1][2] * m_m[2][0]) - (m_m[1][0] * m_m[2][2])) * m_m[0][1];
	det += ((m_m[1][0] * m_m[2][1]) - (m_m[1][1] * m_m[2][0])) * m_m[0][2];
	return det;
}

// FUNCTION: LEGORACERS2 0x4a5290
void Matrix::CreateReorientationMatrix(const Vector& p_a, const Vector& p_b)
{
	Quaternion q;
	q.CreateReorientationQuat(p_a, p_b);
	FUN_004a4d30(&q);
}

// FUNCTION: LEGORACERS2 0x4a52c0
Matrix& Matrix::TransposedDiagMatMul(const Vector& p_v, const Matrix& p_m)
{
	const float* v = &p_v.m_x;
	for (int i = 0; i < 3; i++) {
		float s = v[i];
		m_m[i][0] = s * p_m.m_m[0][i];
		m_m[i][1] = s * p_m.m_m[1][i];
		m_m[i][2] = s * p_m.m_m[2][i];
	}
	return *this;
}

// FUNCTION: LEGORACERS2 0x4a5310
float Quaternion::Normalise()
{
	float len = sqrt(((m_x * m_x) + (m_y * m_y) + (m_z * m_z)) + (m_w * m_w));
	if (len == 0.0f) {
		return 0.0f;
	}

	float inv = 1.0f / len;
	m_x = inv * m_x;
	m_y = inv * m_y;
	m_z = inv * m_z;
	m_w = inv * m_w;
	return len;
}

// FUN_inline_FloatToInt: maths.h.

// FUNCTION: LEGORACERS2 0x4a5380
sPackedQuat& sPackedQuat::FUN_004a5380(const Quaternion& p_quat)
{
	m_x = FUN_inline_FloatToInt(p_quat.m_x * 511.0f);
	m_y = FUN_inline_FloatToInt(p_quat.m_y * 511.0f);
	m_z = FUN_inline_FloatToInt(p_quat.m_z * 511.0f);
	m_negW = p_quat.m_w < 0.0f;
	return *this;
}

// FUNCTION: LEGORACERS2 0x4a5440
Quaternion& Quaternion::FUN_004a5440(const sPackedQuat& p_packed)
{
	m_x = p_packed.m_x * (1.0f / 511.0f);
	m_y = p_packed.m_y * (1.0f / 511.0f);
	m_z = p_packed.m_z * (1.0f / 511.0f);

	float w = 1.0f - (m_x * m_x + m_y * m_y + m_z * m_z);
	if (w <= 0.0f) {
		w = 0.0f;
	}
	else {
		w = sqrt(w);
		if (p_packed.m_negW) {
			w = -w;
		}
	}
	m_w = w;
	Normalise();
	return *this;
}

// FUNCTION: LEGORACERS2 0x4a5500
Quaternion& Quaternion::FUN_004a5500(const Quaternion& p_other)
{
	Vector a = p_other;
	Vector b = *this;
	a *= m_w;
	b *= p_other.m_w;
	m_w = (p_other.m_w * m_w) - ((m_x * p_other.m_x) + (m_y * p_other.m_y) + (m_z * p_other.m_z));
	FUN_inline_Cross(*this, p_other);
	*this += a;
	*this += b;
	return *this;
}

// FUNCTION: LEGORACERS2 0x4a55f0
Quaternion& Quaternion::operator=(const Matrix& p_m)
{
	const float(*m)[3] = p_m.m_m;
	float trace = p_m.m_m[0][0]; // match-only: first term read through p_m (IL dupread, il_targets)
	trace += m[1][1] + m[2][2]; // accumulator holds the first term: fld [m00]; fadd [cse] (rsch1 X59)
	if (trace >= 0.0f) {
		float s = sqrt(trace + 1.0f);
		m_w = s * 0.5f;
		s = 0.5f / s;
		m_x = (m[2][1] - m[1][2]) * s;
		m_y = (m[0][2] - m[2][0]) * s;
		m_z = (m[1][0] - m[0][1]) * s;
	}
	else {
		int i = 0;
		if (m[1][1] > (double) m[0][0]) {
			i = 1;
		}
		if (m[2][2] > (double) m[i][i]) {
			i = 2;
		}

		switch (i) {
		case 0: {
			float s = sqrt((m[0][0]) - (m[1][1] + m[2][2]) + 1.0f);
			m_x = s * 0.5f;
			s = 0.5f / s;
			m_y = (m[1][0] + m[0][1]) * s;
			m_z = (m[2][0] + m[0][2]) * s;
			m_w = (m[2][1] - m[1][2]) * s;
			break;
		}
		case 1: {
			float s = sqrt((m[1][1]) - (m[0][0] + m[2][2]) + 1.0f);
			m_y = s * 0.5f;
			s = 0.5f / s;
			m_z = (m[2][1] + m[1][2]) * s;
			m_x = (m[1][0] + m[0][1]) * s;
			m_w = (m[0][2] - m[2][0]) * s;
			break;
		}
		case 2: {
			float s = sqrt((p_m.m_m[2][2]) - (p_m.m_m[0][0] + p_m.m_m[1][1]) + 1.0f);
			m_z = s * 0.5f;
			s = 0.5f / s;
			m_x = (p_m.m_m[2][0] + p_m.m_m[0][2]) * s;
			m_y = (p_m.m_m[2][1] + p_m.m_m[1][2]) * s;
			m_w = (p_m.m_m[1][0] - p_m.m_m[0][1]) * s;
			break;
		}
		}
	}
	return *this;
}

// FUNCTION: LEGORACERS2 0x4a5780
void Quaternion::LinearInterpolatation(const Quaternion& p_a, const Quaternion& p_b, float p_t)
{
	Quaternion b = p_b;
	if (((b.m_x * p_a.m_x) + (b.m_y * p_a.m_y) + (b.m_z * p_a.m_z)) + (b.m_w * p_a.m_w) < 0.0f) {
		b.m_x *= -1.0f;
		b.m_y *= -1.0f;
		b.m_z *= -1.0f;
		b.m_w *= -1.0f;
	}

	LinearInterpolation(p_a, b, p_t);
	m_w = p_t * p_a.m_w + (1.0f - p_t) * b.m_w;
	Normalise();
}

// FUNCTION: LEGORACERS2 0x4a5850
void Quaternion::CreateLineOfSightOri(const Vector& p_from, const Vector& p_to, const Vector& p_up, int p_flag)
{
	Vector dir = p_from;
	dir -= p_to;
	float len = dir.FUN_inline_LengthSq();
	len = sqrt(len);
	if (len == 0.0f) {
		return;
	}

	Vector up = p_up;
	static_cast<VectorDiv&>(dir) /= len;
	CreateDirectionOri(dir, up, p_flag);
}

// FUNCTION: LEGORACERS2 0x4a5910
void Quaternion::CreateDirectionOri(const Vector& p_dir, Vector& p_up, int p_flag)
{
	Vector side;
	float len;

	if (p_flag) {
		Vector up = p_up;
		p_up.FUN_inline_Cross(p_dir, up);
		len = sqrt(p_up.FUN_00431ef0(p_up));
		if (len == 0.0f) {
			return;
		}
		p_up.m_x = p_up.m_x * (len = 1.0f / len);
		p_up.m_y = p_up.m_y * len;
		p_up.m_z = p_up.m_z * len;

		side.FUN_inline_Cross(p_up, p_dir);
		len = sqrt(side.FUN_00431ef0(side));
		if (len == 0.0f) {
			return;
		}
		side.m_x = side.m_x * (len = 1.0f / len);
		side.m_y = side.m_y * len;
		side.m_z = side.m_z * len;
	}
	else {
		side.FUN_inline_Cross(p_up, p_dir);
		len = sqrt(side.FUN_00431ef0(side));
		if (len == 0.0f) {
			return;
		}
		side.m_x = side.m_x * (len = 1.0f / len);
		side.m_y = side.m_y * len;
		side.m_z = side.m_z * len;

		p_up.FUN_inline_Cross(p_dir, side);
		len = sqrt(p_up.FUN_00431ef0(p_up));
		if (len == 0.0f) {
			return;
		}
		p_up.m_x = p_up.m_x * (len = 1.0f / len);
		p_up.m_y = p_up.m_y * len;
		p_up.m_z = p_up.m_z * len;
	}

	Matrix m;
	m.FUN_inline_SetColumn(0, side.m_x, side.m_y, side.m_z);
	m.FUN_inline_SetColumn(1, p_up.m_x, p_up.m_y, p_up.m_z);
	m.FUN_inline_SetColumn(2, p_dir.m_x, p_dir.m_y, p_dir.m_z);
	*this = m;
}

// FUNCTION: LEGORACERS2 0x4a5b90
void Quaternion::CreateReorientationQuat(const Vector& p_a, const Vector& p_b)
{
	Vector axis;
	float d = (p_a.m_x * p_b.m_x) + (p_a.m_y * p_b.m_y) + (p_a.m_z * p_b.m_z);
	float c2 = (d + 1.0f) * 0.5f;
	float c = sqrt(c2);
	float s = sqrt(1.0f - c2);

	if (d < -0.999f) {
		// a and b are opposite: any axis perpendicular to a will do
		axis.FUN_inline_Cross(FUN_inline_Vec3(0.0f, 1.0f, 0.0f), p_a);
		if (axis.FUN_inline_LengthSq() < 0.001f) {
			axis.FUN_inline_Cross(FUN_inline_Vec3(1.0f, 0.0f, 0.0f), p_a);
		}
	}
	else {
		axis.FUN_inline_Cross(p_a, p_b);
	}

	if (s < 0.00001f) {
		axis = FUN_inline_Vec3(0.0f, 0.0f, 0.0f);
	}
	else {
		axis.Normalise();
	}

	m_w = c;
	m_x = axis.m_x * s;
	m_y = axis.m_y * s;
	m_z = axis.m_z * s;
}

// FUNCTION: LEGORACERS2 0x4a5d20
void RotVectorAroundAnAxis(Vector* p_v, const Vector* p_axis, float p_angle, int p_normalise)
{
	Vector axis = *p_axis;
	if (p_normalise) {
		axis.Normalise();
	}

	float half = p_angle * 0.5f;
	float s = sin(half);
	axis.m_x *= s;
	axis.m_y *= s;
	axis.m_z *= s;
	Quaternion q;
	(Vector&) q = axis;
	q.m_w = cos(half);
	Matrix m;
	m.FUN_004a4d30(&q);
	p_v->FUN_004a4e00(m);
}

// FUNCTION: LEGORACERS2 0x4a5dc0
int Power2(int p_n)
{
	for (int i = 0; i < 32; i++) {
		if (p_n <= 1 << i) {
			return 1 << i;
		}
	}
	return 0;
}

// FUNCTION: LEGORACERS2 0x4a5df0
int Power2Shift(int p_n)
{
	int i = 0;
	if (p_n) {
		while (!(p_n & 1)) {
			p_n >>= 1;
			i++;
		}
	}
	return i;
}

// FUNCTION: LEGORACERS2 0x4a5e10
void InitSineTable(float* p_table, int p_count)
{
	float inv = 1.0f / p_count;
	for (int i = 0; i < p_count; i++) {
		p_table[i] = sin(i * c_pi * inv * 2.0f);
	}
}
