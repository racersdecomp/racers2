@PAD:A@
struct Game { int a; int b; int c; int d; int *spots; };
extern Game *g_game;
@PAD:B@
extern int g_x;
extern int g_y;
extern unsigned g_seed;
void use(int);
int get(int);

int mul_globals(int *p, int i) { return g_x * g_y + p[i] * g_game->a; }
void off_store(int off) { g_game->c = off + g_game->a; g_game->d = off + (int)g_game->spots; }
int rng_step() { g_seed = g_seed * 1103515245 + 12345; return (g_seed >> 16) & 0x7fff; }
int rng_two(int lo, int hi) { g_seed = g_seed * 1103515245 + 12345; return lo + (int)((g_seed >> 16) % (unsigned)(hi - lo)); }
void tie2() { int a = get(1); int b = get(2); use(0); use(a); use(b); use(a); use(b); }
void tie3(int *p) { int a = p[0]; int b = p[1]; int c = p[2]; use(0); use(a + b); use(b + c); use(c + a); }
int sum_fields(Game *q) { return q->a * g_game->b + g_game->a * q->b; }
