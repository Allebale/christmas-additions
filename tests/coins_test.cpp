// The stage's coins and Shines, kept by stage: some made while playing are this stage's, and gone with it
// (g++ -std=c++11 -Isdk/include tests/coins_test.cpp src/vorbis.cpp && ./a.out)
#define private public
#define protected public
#include "../src/christmas_additions.cpp"
#include <assert.h>
struct Sub { uint32_t type; SmsEventFn fn; void* user; };
static std::vector<Sub> subs;
static int ready;
static long stub() { return 0; }
static int f_sub(SmsMod*, uint32_t t, SmsEventFn fn, void* u, int) { subs.push_back(Sub{t, fn, u}); return (int)subs.size(); }
static void f_state(SmsGameState* s) { s->stage_ready = ready, s->mode = SMS_MODE_STAGE; }
static const char* f_text() { return ""; }
static void send(uint32_t type, void* d, uint32_t size) { for (size_t i = 0; i < subs.size(); i++) if (subs[i].type == type) { SmsEvent e; memset(&e, 0, sizeof e); e.type = type, e.data = d, e.size = size; subs[i].fn(nullptr, &e, subs[i].user); } }
static void coin(long id) { SmsEvItemSetup e; memset(&e, 0, sizeof e); e.object = (SmsObject)id, e.kind = SMS_ITEM_COIN; send(SMS_EV_ITEM_SETUP, &e, sizeof e); }
static void shine(long id) { SmsEvShineSetup e; memset(&e, 0, sizeof e); e.object = (SmsObject)id; send(SMS_EV_SHINE_SETUP, &e, sizeof e); }
static void loaded() { ready = 1; SmsEvStage e; memset(&e, 0, sizeof e); send(SMS_EV_STAGE_LOADED, &e, sizeof e); }
int main()
{
	setvbuf(stdout, 0, _IONBF, 0);
	static uint64_t mem[24][256];
	static SmsApi api;
	for (auto& t : mem) for (auto& f : t) f = (uint64_t)(void*)stub;
	uint64_t* at = (uint64_t*)&api;
	for (size_t i = 0; i < sizeof api / 8; i++) at[i] = (uint64_t)mem[i % 24];
	api.size = sizeof api;
	#define TABLE(name) *(uint32_t*)api.name = sizeof *api.name
	TABLE(core), TABLE(game), TABLE(config), TABLE(player), TABLE(actor), TABLE(models);
	auto* c = (SmsCoreApi*)api.core; auto* g = (SmsGameApi*)api.game;
	c->subscribe = f_sub, c->mod_dir = (decltype(c->mod_dir))f_text, c->mod_id = (decltype(c->mod_id))f_text;
	g->state = (decltype(g->state))f_state, g->object_name = (decltype(g->object_name))f_text;
	auto* parts = (SmsPartsApi*)*(uint64_t**)((char*)&api + offsetof(SmsApi, models) + sizeof(void*));
	parts->magic = SMS_PARTS_MAGIC, parts->size = sizeof *parts;
	auto* mod = new ChristmasAdditions(nullptr, &api);
	mod->load();
	coin(1), coin(2), shine(10), loaded();
	assert(mod->coinsSeen.size() == 2 && mod->shinesSeen.size() == 1);
	coin(3), shine(11); // made while playing
	assert(mod->coinsSeen.size() == 3 && mod->shinesSeen.size() == 2);
	ready = 0;
	coin(4), shine(12), loaded(); // the next stage: only its own
	assert(mod->coinsSeen.size() == 1 && mod->coinsSeen[0].o == (SmsObject)4 && mod->shinesSeen.size() == 1);
	coin(5), ready = 0, loaded(); // then one with none
	assert(mod->coinsSeen.empty() && mod->shinesSeen.empty());
	puts("ok");
	_Exit(0);
}
