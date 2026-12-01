// pri2 lab: a call through a sub-object at +0x58 - member object (p->m_body.F()) against a second base class
// (p->F() with the base at +0x58). Question: does the this-adjust of a second base give the load temporary of p
// a different register preference (orig 0x456a00 line 596: mov eax,[esi+0x58] .. lea ecx,[eax+0x58];
// ours: mov ecx,[esi+0x58]; add ecx,0x58)?
// python tools/ilab/ilab.py tools/ilab/t13_mi_this.cpp ; python tools/ilab/asmsum.py build/ilab/t13_mi_this.asm mi_
struct Vec { float x, y, z; };
struct Body {
	virtual void V00();
	virtual void V04();
	virtual void V08();
	virtual void V0c();
	virtual void V10();
	virtual float* V14();
	virtual float* V18();
};
struct Obj {
	virtual void O00();
	char m_pad[0x54];
};
struct CarM : Obj {               // body as a member at +0x58
	Body m_body;
};
struct CarB : Obj, Body {         // body as the second base at +0x58
};
struct Sup {
	void Avg(void** p_sec, int* p_idx, float* p_pos, float p_t, float* p_out, int p_k, Vec p_ref);
};
struct AiM {
	char m_pad[0x58];
	CarM* m_car;      // 0x58
	char m_pad2[4];
	Sup* m_sup;       // 0x60
	char m_pad3[4];
	void* m_sec;      // 0x68
	int m_idx;        // 0x6c
	int m_k;          // 0x70
	float m_t;        // 0x74
	int m_cnt;        // 0x78
	void Go(Vec& ref, float* out);
};
struct AiB {
	char m_pad[0x58];
	CarB* m_car;      // 0x58
	char m_pad2[4];
	Sup* m_sup;       // 0x60
	char m_pad3[4];
	void* m_sec;      // 0x68
	int m_idx;        // 0x6c
	int m_k;          // 0x70
	float m_t;        // 0x74
	int m_cnt;        // 0x78
	void Go(Vec& ref, float* out);
};

void mi_member(AiM* a, float* out, int c)
{
	Vec ref;
	ref.x = out[0]; ref.y = out[1]; ref.z = out[2];
	if (c > 0 && a->m_sec != 0) {
		a->m_sup->Avg(&a->m_sec, &a->m_idx, a->m_car->m_body.V14(), a->m_t, out, a->m_k, ref);
	}
}

void mi_base(AiB* a, float* out, int c)
{
	Vec ref;
	ref.x = out[0]; ref.y = out[1]; ref.z = out[2];
	if (c > 0 && a->m_sec != 0) {
		a->m_sup->Avg(&a->m_sec, &a->m_idx, a->m_car->V14(), a->m_t, out, a->m_k, ref);
	}
}
