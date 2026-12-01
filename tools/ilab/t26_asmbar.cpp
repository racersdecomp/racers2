// scb1 lab: statement order after an inline-asm barrier (0x46c360 worldrain / 0x46dcd0 worldsnow).
// Original: fld; fistp [i]; mov eax,[i]; add eax,2; mov [esi+4],eax; mov [esi-4],0   (zero store LAST)
// Ours:     fld; fistp [i]; mov eax,[i]; mov [esi-4],0; add eax,2; mov [esi+4],eax   (zero store paired with the load)
// Which source forms keep the zero store after the m_target store?
inline int F2I(float p_f)
{
	int i;
	__asm fld p_f
	__asm fistp i
	return i;
}
inline int F2Ib(float p_f)
{
	int i;
	__asm {
		fld p_f
		fistp i
	}
	return i;
}
float Rnd();
struct S {
	int m_age;
	int m_active;
	int m_target;
	int m_cur;
	void Reset() { m_age = 0; }
	void SetTarget(int t) { m_target = t; }
};
struct W {
	int m_pad;
	S m_splash[32];
	void v0();
	void v1();
	void v2();
	void v3();
	void v4();
	void v5();
	void v6();
	void v7();
	void v8();
	void v9();
};
#define LOOP_HEAD for (int i = 0; i < 32; i++) { S* s = &m_splash[i]; if (s->m_active == 1) { if (s->m_age++ >= 30) {
#define LOOP_TAIL } if (s->m_cur < s->m_target) s->m_cur++; } }
// v0 = ours
void W::v0() { LOOP_HEAD s->m_target = F2I((Rnd() - 1.0f) * 8.0f) + 2; s->m_age = 0; LOOP_TAIL }
// v1: named int result
void W::v1() { LOOP_HEAD int t = F2I((Rnd() - 1.0f) * 8.0f); s->m_target = t + 2; s->m_age = 0; LOOP_TAIL }
// v2: one asm block
void W::v2() { LOOP_HEAD s->m_target = F2Ib((Rnd() - 1.0f) * 8.0f) + 2; s->m_age = 0; LOOP_TAIL }
// v3: zero via an inline member
void W::v3() { LOOP_HEAD s->m_target = F2I((Rnd() - 1.0f) * 8.0f) + 2; s->Reset(); LOOP_TAIL }
// v4: target via an inline member
void W::v4() { LOOP_HEAD s->SetTarget(F2I((Rnd() - 1.0f) * 8.0f) + 2); s->m_age = 0; LOOP_TAIL }
// v5: 2 + F
void W::v5() { LOOP_HEAD s->m_target = 2 + F2I((Rnd() - 1.0f) * 8.0f); s->m_age = 0; LOOP_TAIL }
// v6: compound add after the assignment
void W::v6() { LOOP_HEAD s->m_target = F2I((Rnd() - 1.0f) * 8.0f); s->m_target += 2; s->m_age = 0; LOOP_TAIL }
// v7: zero through the array
void W::v7() { LOOP_HEAD s->m_target = F2I((Rnd() - 1.0f) * 8.0f) + 2; m_splash[i].m_age = 0; LOOP_TAIL }
// v8: the reset as `m_age -= 30`-free form: age = 0 written with a reference
void W::v8() { LOOP_HEAD int& age = s->m_age; s->m_target = F2I((Rnd() - 1.0f) * 8.0f) + 2; age = 0; LOOP_TAIL }
// v9: int temp declared before
void W::v9() { LOOP_HEAD int r; r = F2I((Rnd() - 1.0f) * 8.0f) + 2; s->m_target = r; s->m_age = 0; LOOP_TAIL }
