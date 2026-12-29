// The cave troll against a made-up game: g++ -std=c++11 -Isdk/include tests/troll_test.cpp src/vorbis.cpp && ./a.out
#define private public
#define CA_EXPORT_EDITOR_MODELS
#define main export_main
#include "../src/christmas_additions.cpp"
#undef main
#include <assert.h>
static SmsPlayer mario;
static int hurts, draws, sounds, edgeX = 2000;
static uint32_t dropsLeft;
static SmsVec3 trollAt = {0, 0, 0};
static SmsObject f_find(const char* n) { return !strcmp(n, "Cave troll 1") ? (SmsObject)1 : 0; }
static int f_pos(SmsObject, SmsVec3* o) { *o = trollAt; return 1; }
static int f_ground(const SmsVec3* a, SmsGround* g) { g->floor = a->x > edgeX ? -3000 : 0; return 1; }
static int f_walls(const SmsVec3* a, float, SmsVec3* o, SmsVec3*) { *o = *a; return 0; }
static SmsMesh f_create(SmsMod*, const SmsCorner*, int) { static uintptr_t n; return (SmsMesh)++n; }
static int f_draw(SmsMesh, uint32_t, SmsObject, const float m[3][4]) { for (int i = 0; i < 12; i++) assert(m[i / 4][i % 4] == m[i / 4][i % 4]); draws++; return 1; }
static int f_hurt(int n) { hurts += n; return 1; }
static int f_vel(const SmsVec3* v) { mario.velocity = *v; return 1; }
static int f_status(uint32_t s, uint32_t) { mario.status = s; return 1; }
static int f_yaw(float) { return 1; }
static int f_count() { return dropsLeft ? 1 : 0; }
static ChristmasAdditions* mod;
static int f_get(int, SmsWaterDrop* d) { d->landed = 0, d->tag = 0, d->alive = 1; d->position = {mod->trolls[0].at.x, 100, mod->trolls[0].at.z}; d->velocity = {20, 0, 0}; return 1; }
static int f_set(int, const SmsWaterDrop*) { return 1; }
static int f_int(SmsMod*, const char*, int d) { return d; }
static void f_log(SmsMod*, int, const char* f, ...) { va_list a; va_start(a, f); printf("  "); vprintf(f, a); puts(""); va_end(a); }
static double clk;
static double f_time() { return clk; }
static void run(float secs, void (*each)() = nullptr) { for (int i = 0; i < (int)(secs * 60); i++) { clk += 1 / 60.0, mod->now = clk; if (each) each(); mod->trollsTick(mario); } }
int main()
{
	static uint64_t mem[10][512];
	static SmsApi api;
	memset(&api, 0, sizeof api), api.size = sizeof api;
	SmsCoreApi* c = (SmsCoreApi*)mem[0]; SmsGameApi* g = (SmsGameApi*)mem[1]; SmsPlayerApi* p = (SmsPlayerApi*)mem[2]; SmsModelApi* md = (SmsModelApi*)mem[3]; SmsConfigApi* cf = (SmsConfigApi*)mem[4]; SmsWaterApi* w = (SmsWaterApi*)mem[5];
	c->size = sizeof *c, g->size = sizeof *g, p->size = sizeof *p, md->size = sizeof *md, cf->size = sizeof *cf, w->size = sizeof *w;
	c->log = (decltype(c->log))f_log, c->time = f_time;
	g->find_object = (decltype(g->find_object))f_find, g->object_position = (decltype(g->object_position))f_pos, g->ground = (decltype(g->ground))f_ground, g->out_of_walls = (decltype(g->out_of_walls))f_walls;
	p->hurt = (decltype(p->hurt))f_hurt, p->set_velocity = (decltype(p->set_velocity))f_vel, p->set_status = (decltype(p->set_status))f_status, p->set_yaw = (decltype(p->set_yaw))f_yaw;
	md->create = (decltype(md->create))f_create, md->draw = (decltype(md->draw))f_draw;
	cf->get_int = (decltype(cf->get_int))f_int;
	w->count = (decltype(w->count))f_count, w->get = (decltype(w->get))f_get, w->set = (decltype(w->set))f_set;
	api.core = c, api.game = g, api.player = p, api.models = md, api.config = cf, api.water = w;
	mod = new ChristmasAdditions(nullptr, &api);
	mario.position = {5000, 0, 5000};
	run(20); // far off: he wanders by his place
	assert(mod->trolls.size() == 1 && draws > 0);
	ChristmasAdditions::Troll& t = mod->trolls[0];
	printf("wandered to %.0f %.0f, hurts %d\n", t.at.x, t.at.z, hurts);
	assert(!hurts && fabsf(t.at.x) < 700 && fabsf(t.at.z) < 700);
	mario.position = {t.at.x, 0, t.at.z + 1200};
	run(9);
	printf("mario standing still: troll %.0f from him, hurts %d\n", sqrtf(powf(t.at.x - mario.position.x, 2) + powf(t.at.z - mario.position.z, 2)), hurts);
	assert(hurts == 1); // knocked down (and the made-up Mario stays down): not hit again
	mario.status = 0;
	// jumped on three times
	for (int k = 0; k < 3; k++) {
		assert(t.gone <= 0);
		mario.position = {t.at.x, 280, t.at.z}, mario.velocity = {0, -20, 0};
		run(1 / 60.0f);
		assert(mario.velocity.y > 0);
		printf("jump %d: hits %d gone %.0f\n", k + 1, t.hits, t.gone);
		mario.position.y = 900;
		run(0.5f);
	}
	assert(t.gone > 0 && mod->bits.size() == 6);
	// another life: water freezes him, one jump
	t.gone = 0.01f, mario.position = {5000, 0, 5000}, hurts = 0;
	run(0.1f);
	assert(t.gone <= 0 && t.hits == 0);
	mario.position = {t.at.x, 0, t.at.z + 700}, dropsLeft = 1;
	run(2.2f);
	printf("soaked %.1f frozen %.1f\n", t.soak, t.frozen);
	assert(t.frozen > 0);
	dropsLeft = 0;
	mario.position = {t.at.x, 280, t.at.z}, mario.velocity = {0, -20, 0};
	run(1 / 60.0f);
	assert(t.gone > 0);
	// not over an edge
	t.gone = 0.01f, edgeX = 300, mario.position = {1200, 0, 0}, mario.velocity = {0, 0, 0}, mario.invincible = 1;
	run(12);
	printf("at the edge: %.0f\n", t.at.x);
	assert(t.at.x < 300);
	puts("ok");
}
