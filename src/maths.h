#ifndef MATHS_H
#define MATHS_H

// Engine vector / matrix / quaternion maths (0x4a4c60 - 0x4a5e10). The game does not use D3DX.

// Every unit that includes this header gets its own copy of these: the pi constant is emitted in
// each unit's .rdata (0x535360 here, 0x535370 in the unit at 0x4a5e60) and the 2 pi value has a
// dynamic initialiser in each unit (0x4a4c70 here, 0x4a5e70 in the next unit).
const float g_pi = 3.1415927f;
const float g_twoPi = g_pi * 2.0f;

struct sMatrix33;
struct sPackedQuat;

// SIZE 0x0c
struct sVec3 {
	float FUN_00431ef0(const sVec3& p_other) const;                         // dot product, not in this unit
	float FUN_004a4c80();                                                   // normalise, returns the old length
	float FUN_004af2b0() const;                                             // length, in the sound manager unit
	void FUN_004a4ce0(const sVec3& p_a, const sVec3& p_b, float p_t);       // this = a * t + b * (1 - t)
	sVec3& FUN_004a4e00(const sMatrix33& p_m);                                // this = m * this
	sVec3& FUN_004a4e50(const sMatrix33& p_m);                                // this = transpose(m) * this

	float m_x; // 0x00
	float m_y; // 0x04
	float m_z; // 0x08
};

// The vector part is an sVec3: FUN_004a5780 calls sVec3::FUN_004a4ce0 on this and on its
// arguments, and FUN_004a5500 copies the xyz parts as a unit.
// SIZE 0x10
struct sQuat : public sVec3 {
	float FUN_004a5310();                                                   // normalise, returns the old length
	sQuat& FUN_004a5440(const sPackedQuat& p_packed);                       // unpack
	sQuat& FUN_004a5500(const sQuat& p_other);                                // multiply
	sQuat& FUN_004a55f0(const sMatrix33& p_m);                              // from rotation matrix
	void FUN_004a5780(const sQuat& p_a, const sQuat& p_b, float p_t);       // normalised lerp
	void FUN_004a5850(const sVec3& p_from, const sVec3& p_to, const sVec3& p_up, int p_flag);
	void FUN_004a5910(const sVec3& p_dir, sVec3& p_up, int p_flag);
	void FUN_004a5b90(const sVec3& p_a, const sVec3& p_b);                  // rotation from a to b

	float m_w; // 0x0c
};

// Quaternion packed into 32 bits: x, y, z as signed 10-bit fractions of 511, sign of w.
// SIZE 0x04
struct sPackedQuat {
	sPackedQuat& FUN_004a5380(const sQuat& p_quat); // pack

	int m_x : 10;
	int m_y : 10;
	int m_z : 10;
	int m_negW : 2;
};

// Row-major 3x3 matrix; vectors are columns (v' = M v, see FUN_004a4e00).
// SIZE 0x24
struct sMatrix33 {
	sMatrix33& FUN_004a4d30(const sQuat* p_rot);                                  // from quaternion
	sMatrix33& FUN_004a4ea0(const sMatrix33& p_a, const sMatrix33& p_b);    // this = a * b
	sMatrix33& FUN_004a4f00(const sMatrix33& p_a, const sMatrix33& p_b);    // this = transpose(a) * b
	sMatrix33& FUN_004a4f60(const sVec3& p_angles);                               // from Euler angles
	sMatrix33& FUN_004a5040(const sMatrix33& p_m);                                // this = transpose(m)
	sMatrix33& FUN_004a5080(const sVec3& p_v);
	sMatrix33& FUN_004a5110(const sMatrix33& p_m);                                // this += m
	sMatrix33& FUN_004a5150(const sMatrix33& p_m);                          // this = inverse(m)
	float FUN_004a5250() const;                                             // determinant
	void FUN_004a5290(const sVec3& p_a, const sVec3& p_b);                  // rotation from a to b
	sMatrix33& FUN_004a52c0(const sVec3& p_v, const sMatrix33& p_m);

	float m_m[3][3]; // 0x00
};

void FUN_004a5d20(sVec3* p_v, const sVec3* p_axis, float p_angle, int p_normalise);
int FUN_004a5dc0(int p_n);
int FUN_004a5df0(int p_n);
void FUN_004a5e10(float* p_table, int p_count);

#endif // MATHS_H
