// kpr1 lab (2026-12-02): round-robin steps of FLOAT copies and constant loads (c2 local pass, rr1 probe format).
// Each rrT_ function: P; <construct>; P;  with P = Sink(p->m_a, p->m_b, p->m_c) (3 rr picks each side).
// Measure: python tools/reglog.py tools/ilab/t60_rrfloat.cpp --defs > F; python tools/ilab/rrtab.py F
// Question from 0x4626e0: which float copy / constant-load forms add one rr temp, which add none.
struct sObj {
	int m_a;
	int m_b;
	int m_c;
	float m_f;
	float m_g;
	sObj* m_next;
	float m_arr[8];
};
struct sVec2 {
	float m_x;
	float m_y;
};
const float c_k = 0.08f;          // per-unit const float, loaded (not folded) like the game's c_unk0x5326a4
extern float g_f;
extern int g_flag;
extern sVec2 g_vec;
extern void Sink(int p_a, int p_b, int p_c);
extern void SinkF(float* p_f);
extern void SinkV(const sVec2* p_v);
extern float SrcF();
#define P Sink(p_o->m_a, p_o->m_b, p_o->m_c)

void rrT_00_base(sObj* p_o) { P; P; }
// copies into a member
void rrT_01_member_from_const(sObj* p_o) { P; p_o->m_f = c_k; P; }
void rrT_02_member_from_literal(sObj* p_o) { P; p_o->m_f = 0.08f; P; }
void rrT_03_member_from_global(sObj* p_o) { P; p_o->m_f = g_f; P; }
void rrT_04_member_from_member(sObj* p_o) { P; p_o->m_f = p_o->m_g; P; }
void rrT_05_member_from_param(sObj* p_o, float p_x) { P; p_o->m_f = p_x; P; }
void rrT_06_member_from_sum(sObj* p_o, float p_x) { P; p_o->m_f = p_x + 0.5f; P; }
void rrT_07_member_from_plus0(sObj* p_o) { P; p_o->m_f = g_f + 0.0f; P; }
// address-taken local initialised from various sources (stays in memory: SinkF(&s) after the probe)
void rrT_10_local_const(sObj* p_o) { P; float s = c_k; P; SinkF(&s); }
void rrT_11_local_literal(sObj* p_o) { P; float s = 0.08f; P; SinkF(&s); }
void rrT_12_local_global(sObj* p_o) { P; float s = g_f; P; SinkF(&s); }
void rrT_13_local_param(sObj* p_o, float p_x) { P; float s = p_x; P; SinkF(&s); }
void rrT_14_local_call(sObj* p_o) { P; float s = SrcF(); P; SinkF(&s); }
// the 0x4626e0 shape: a float local set from a constant, conditionally overwritten, read later by memory
void rrT_20_cond_const(sObj* p_o, float p_x)
{
	P;
	float s = c_k;
	if (p_x > 0.5f) s = p_x * 2.0f;
	P;
	p_o->m_f = s;
	p_o->m_g = s * 3.0f;
}
void rrT_21_cond_ifelse(sObj* p_o, float p_x)
{
	P;
	float s;
	if (p_x > 0.5f) s = p_x * 2.0f;
	else s = c_k;
	P;
	p_o->m_f = s;
	p_o->m_g = s * 3.0f;
}
void rrT_22_cond_literal(sObj* p_o, float p_x)
{
	P;
	float s = 0.08f;
	if (p_x > 0.5f) s = p_x * 2.0f;
	P;
	p_o->m_f = s;
	p_o->m_g = s * 3.0f;
}
void rrT_23_cond_ternary(sObj* p_o, float p_x)
{
	P;
	float s = p_x > 0.5f ? p_x * 2.0f : c_k;
	P;
	p_o->m_f = s;
	p_o->m_g = s * 3.0f;
}
void rrT_24_cond_member(sObj* p_o, float p_x)
{
	P;
	float s = p_o->m_g;
	if (p_x > 0.5f) s = p_x * 2.0f;
	P;
	p_o->m_f = s;
	p_o->m_g = s * 3.0f;
}
// the 0x4626e0 savedX shape: copy of a computed float local into a second local (restart value)
void rrT_30_copy_local(sObj* p_o, float p_x)
{
	float x = p_x + 0.5f;
	P;
	float saved = x;
	P;
	while (x < 4.0f) { x = x + p_o->m_f; SinkF(&p_o->m_f); }
	x = saved;
	p_o->m_g = x;
}
void rrT_31_copy_plus0(sObj* p_o, float p_x)
{
	float x = p_x + 0.5f;
	P;
	float saved = x + 0.0f;
	P;
	while (x < 4.0f) { x = x + p_o->m_f; SinkF(&p_o->m_f); }
	x = saved;
	p_o->m_g = x;
}
void rrT_32_copy_struct_field(sObj* p_o, float p_x)
{
	sVec2 pos;
	pos.m_x = p_x + 0.5f;
	P;
	float saved = pos.m_x;
	P;
	while (pos.m_x < 4.0f) { pos.m_x = pos.m_x + p_o->m_f; SinkV(&pos); }
	pos.m_x = saved;
	p_o->m_g = pos.m_x;
}
void rrT_33_copy_to_field(sObj* p_o, float p_x)
{
	float x = p_x + 0.5f;
	sVec2 spos;
	P;
	spos.m_x = x;
	P;
	spos.m_y = 1.0f;
	SinkV(&spos);
}
void rrT_34_copy_param(sObj* p_o, float p_x)
{
	P;
	float saved = p_x;
	P;
	while (p_x < 4.0f) { p_x = p_x + p_o->m_f; SinkF(&p_o->m_f); }
	p_x = saved;
	p_o->m_g = p_x;
}
