void get(int *);
void use(int);
int geti(int);
struct V { float x; float y; float z; };
extern float g_f;

// P7: plain two-term float sum, operands in both orders (@S@ = 0 or 1)
float fsum(V *rear, V *front)
{
#if @S@
	return (front->x + rear->x) * 0.5f;
#else
	return (rear->x + front->x) * 0.5f;
#endif
}
float fsum_locals(float a, float b)
{
#if @S@
	return (b + a) * g_f;
#else
	return (a + b) * g_f;
#endif
}

// P6: address of one local passed at 1..3 call sites; which register holds each lea
void lea_sites()
{
	int buf;
	get(&buf);
#if @N@ >= 2
	get(&buf);
#endif
#if @N@ >= 3
	get(&buf);
#endif
	use(buf);
}

// P5: exact two-value tie (b defined second); @D@ adds a test that the optimizer deletes after counting
void deleted_test()
{
	int a = geti(1);
	int b = geti(2);
#if @D@ == 1
	if (b != 7 && (b != 7 || b == -1)) use(9);
#elif @D@ == 2
	if (b != 7) use(9);
#elif @D@ == 3
	if (b <= 0) return;
	if (b <= 0) return;
#elif @D@ == 4
	if (b <= 0) return;
#elif @D@ == 5
	if (geti(3)) { use(a); b++; } else { use(5); b++; }
#elif @D@ == 6
	if (geti(3)) use(a); else use(5);
	b++;
#endif
	use(0); use(a); use(b); use(a); use(b);
#if @X@ >= 1
	use(a);
#endif
#if @X@ >= 2
	use(a);
#endif
#if @X@ >= 3
	use(a);
#endif
}
