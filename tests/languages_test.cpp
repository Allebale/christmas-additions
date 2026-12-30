// The mod's words in the languages with letters of their own, against a made-up game: what the HUD draws written to
// /tmp/ca-<code>.txt (tools/lang/preview.py makes pictures of them), and what goes into the talk balloon.
// g++ -std=c++11 -Isdk/include tests/languages_test.cpp src/vorbis.cpp && ./a.out
#define private public
#define CA_EXPORT_EDITOR_MODELS
#define main export_main
#include "../src/christmas_additions.cpp"
#undef main
#include <assert.h>
static std::string code;
static FILE* shot;
static int texts, regions, said;
static bool noPicture;
static const char* f_lang() { return code.c_str(); }
static void f_log(SmsMod*, int, const char*, ...) {}
static double f_time() { return 1; }
static int f_int(SmsMod*, const char*, int d) { return d; }
static void f_canvas(float* w, float* h) { *w = 853, *h = 480; }
static float f_text(float x, float y, float s, SmsColor c, int f, const char* t)
{
	for (const char* q = t; *q; q++)
		assert((unsigned char)*q < (lang::now() == lang::IS ? 0x80 : 0xE0) || !lang::ownLetters(lang::now())); // the game's font has none of these
	texts++;
	if (shot) fprintf(shot, "T %f %f %f %u %d %s\n", x, y, s, (unsigned)c, f, t);
	return 0;
}
static void f_rect(float x, float y, float w, float h, SmsColor c) { if (shot) fprintf(shot, "R %f %f %f %f %u\n", x, y, w, h, (unsigned)c); }
static void f_region(SmsImage, float x, float y, float w, float h, float u0, float v0, float u1, float v1, SmsColor c)
{
	regions++;
	assert(x > -2 && x + w < 855 && y > 0 && y + h < 480);
	if (shot) fprintf(shot, "G %f %f %f %f %f %f %f %f %u\n", x, y, w, h, u0, v0, u1, v1, (unsigned)c);
}
static SmsImage f_load(SmsMod*, const char* p) { assert(strstr(p, "letters/")); return noPicture ? 0 : 7; }
static bool packOn; // a game whose balloons show the language pack's letters
static FILE* balloons;
static int f_says(const char* t, float)
{
	if (!t) return packOn;
	said++;
	if (balloons) fprintf(balloons, "F %s\x01", t);
	return 1;
}
int main()
{
	static uint64_t mem[4][512];
	static SmsApi api;
	api.size = sizeof api;
	SmsCoreApi* c = (SmsCoreApi*)mem[0]; SmsGameApi* g = (SmsGameApi*)mem[1]; SmsDrawApi* d = (SmsDrawApi*)mem[2]; SmsConfigApi* cf = (SmsConfigApi*)mem[3];
	c->size = sizeof *c, g->size = sizeof *g, d->size = sizeof *d, cf->size = sizeof *cf;
	c->log = (decltype(c->log))f_log, c->time = f_time, g->language = f_lang, g->fludd_says = f_says, cf->get_int = (decltype(cf->get_int))f_int;
	d->canvas = f_canvas, d->text = f_text, d->rect = f_rect, d->image_region = f_region, d->image_load = f_load;
	api.core = c, api.game = g, api.draw = d, api.config = cf;
	for (int fail = 0; fail < 3; fail++) // 0 the mod draws its letters, 1 its picture missing, 2 the game's balloons show them
		for (const char* one : {"en", "sv", "fi", "uk", "ru", "ko", "hi", "ar", "ja", "zh", "el", "fa", "tr", "cs", "vi", "th", "id", "is"}) {
			code = std::string(one) + "-eclipse", noPicture = fail == 1, packOn = fail == 2;
			ChristmasAdditions* mod = new ChristmasAdditions(nullptr, &api);
			const bool own = strstr("uk ru ko hi ar ja zh el fa tr cs vi th", one) && fail != 1;
			balloons = fail == 2 && own ? fopen(("/tmp/cb-" + std::string(one) + ".txt").c_str(), "w") : 0;
			auto start = [&]() { mod->pickLanguage(); if (letterSet()) mod->lettersFor(letterSet()); };
			// every line the mod has, as FLUDD's and as an NPC's
			for (size_t i = 0; i < sizeof kTranslations / sizeof *kTranslations; i++) {
				start();
				const char* en = kTranslations[i].en;
				if (strchr(en, '%'))
					continue;
				const char* t = mod->wrap20(en);
				if (own && packOn) {
					assert(t != mod->kTalkDots);
					fprintf(balloons, "N %s\x01", t);
					float last = 0;
					assert(mod->viaFludd(en, 1, last)); // FLUDD's
					while (mod->fluddWaiting) mod->fluddNextAt = -1, mod->fluddTick();
				} else if (own && letters::own(*letterSet(), T(en)))
					assert(t == mod->kTalkDots && mod->talkNext == T(en));
				else
					assert(t != mod->kTalkDots);
				if (own) {
					mod->talkLine = T(en), mod->talkHud();
					mod->say(d, 427, 144, 28, 0xFFFFFFFF, SMS_TEXT_CENTER | SMS_TEXT_OUTLINE, T(en));
				}
			}
			shot = fail == 1 ? 0 : fopen(((fail ? "/tmp/cp-" : "/tmp/ca-") + std::string(one) + ".txt").c_str(), "w");
			texts = regions = said = 0;
			start();
			mod->hockeyHere = true, mod->hkState = 1, mod->hkPeriod = 2, mod->hkClock = 42, mod->hkScore[0] = 3, mod->hkScore[1] = 1, mod->hkByGoalie = false;
			mod->hkMsg = N_("It thinks it was you! Put the fire out with FLUDD. When it screams, it charges: dodge it!"), mod->hkMsgT = 3;
			mod->hockeyHud();
			SmsEvTalk e = SmsEvTalk();
			mod->talkLine.clear();
			e.text = mod->wrap20(mod->btnLine(2, N_("Hockey! Elves vs soldiers, 3 periods. %s shoots. Win it!")));
			if (e.text == mod->kTalkDots) mod->talkLine = mod->talkNext;
			mod->talkHud();
			mod->fluddTick();
			if (shot) fclose(shot), shot = 0;
			printf("%s%s: %d texts, %d letters, FLUDD's balloon %d, NPC \"%s\"\n", one, fail == 1 ? " (no picture)" : fail ? " (in the balloons)" : "", texts, regions, said, e.text);
			assert(own && !packOn ? regions > 100 && !said : own ? said : said && (!strcmp(one, "is") && fail != 1 ? regions > 20 : !regions)); // (Icelandic: the HUD in its own letters, talk in the game's)
			if (balloons) fclose(balloons), balloons = 0;
			delete mod;
		}
	puts("ok");
}
