// t61 (x16r1): t60_x16 redone with LIVE probes (results stored to a global); see matching_rules X64.
// run: python tools/tiepredict.py tools/ilab/t61_x16live.cpp --fn c_base, then python tools/ilab/fldpairs.py <its u.asm> c_
struct V { float x, y, z; };
float g_s;
float g_t;
static inline void Cross(const V& a, const V& b, V& r)
{
	r.x = a.y * b.z - a.z * b.y;
	r.y = a.z * b.x - a.x * b.z;
	r.z = a.x * b.y - a.y * b.x;
}
void c_base(const V* p_a, const V* p_b, V* p_out)
{
	Cross(*p_a, *p_b, *p_out);
}
// +3 values (load a.x, load b.x, mul) that are re-used by the cross (later hits)
void c_d1(const V* p_a, const V* p_b, V* p_out)
{
	g_s = p_a->x * p_b->x;
	Cross(*p_a, *p_b, *p_out);
}
// one new distinct value: g_t + 1
void c_v1(const V* p_a, const V* p_b, V* p_out)
{
	g_s = g_t + 1.0f;
	Cross(*p_a, *p_b, *p_out);
}
// two: load g_t... (g_t*2)+1
void c_v2(const V* p_a, const V* p_b, V* p_out)
{
	g_s = g_t * 2.0f + 1.0f;
	Cross(*p_a, *p_b, *p_out);
}
void c_v3(const V* p_a, const V* p_b, V* p_out)
{
	g_s = (g_t * 2.0f + 1.0f) * 3.0f;
	Cross(*p_a, *p_b, *p_out);
}
void c_v4(const V* p_a, const V* p_b, V* p_out)
{
	g_s = ((g_t * 2.0f + 1.0f) * 3.0f) + 4.0f;
	Cross(*p_a, *p_b, *p_out);
}
// named local used after (not dead)
void c_loc(const V* p_a, const V* p_b, V* p_out)
{
	float d = p_a->y * p_b->y;
	Cross(*p_a, *p_b, *p_out);
	g_s = d;
}
// a dot product computed first and stored
void c_dot(const V* p_a, const V* p_b, V* p_out)
{
	g_s = p_a->x * p_b->x + p_a->y * p_b->y + p_a->z * p_b->z;
	Cross(*p_a, *p_b, *p_out);
}
