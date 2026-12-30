// Christmas Additions: Christmas in Isle Delfino, drawn by the mod, with no game code of its own.
//
// - Santa hats: every Pianta wears one, drawn each tick at its head joint (api->parts' "kubi").
// - Winter clothes: each Pianta's clothes ("fuku" materials) drawn in a winter colour.
// - Snowmen: every Strollin' Stu stack (Dango: TDangoHamuKuri, TBossDangoHamuKuri) is drawn white,
//   and its top ball wears a top hat, a scarf, coal eyes and mouth and a carrot nose; the balls
//   under it have coal buttons, the one under the head twig arms. A ball knocked off the top
//   leaves the next one down as the head.
//
// - Snow: in a level with an object named "Snowy ground", Mario's steps on open ground leave white
//   footprints (pressed snow) that fade, and running and landing kick up puffs of snow; where one is
//   named "Snowfall" (or everywhere, by choice) snow falls round the camera, out of doors. A level
//   gives its snow the Snow ground type (the world editor's), so the game leaves no sand prints.
// - Back through a level's door: leaving a stage by its own way out (a stage exit) and coming back,
//   Mario starts beside the exit that leads where he came from, not at the stage's start. A level
//   names its exits "Exit to <area> <episode>" (the world editor's do), so this works for any.
//
// The hats and snowman parts are models of the mod's own (api->models), placed at a joint of the
// actor's model (api->parts, Super Mario Sunshine Remastered's), so they follow its animations.
// Without api->parts the mod does nothing and says so in the log.
#include <sms_mod.hpp>
#include "teleports.h"
#include "weapon_hits.h"
#include "lang.h"
#include "translations.h"
#include "letter_tables.h"
#include "balloon_letters.h"
#include "lang.h"
#include "translations.h"
#ifdef _MSC_VER
#include <io.h>
#else
#include <dirent.h>
#endif
#include <map>
#include <tuple>
#include "npc_draw_distance.h"
#include "hazard_pictures.h"
#include "photo_picture.h"
#include "retro_coin_pictures.h"
#include "retro_cap_cells.h"
#include "retro_clothes_cells.h"
#include "retro_suit_skin.h"

#include <math.h>
#include <stdio.h>
#include <string.h>

#include <algorithm>
#include <map>
#include <set>
#include <vector>

namespace {

// text in the player's language (lang.h)
const char* T(const char* en) { return lang::tr(kTranslations, sizeof kTranslations / sizeof *kTranslations, en); }
// the same for the Mods menu's settings: in English in a language whose letters the game's font for mods lacks
const char* TM(const char* en) { return lang::ownLetters(lang::now()) ? en : T(en); }
// that language's own letters (letters.h), or null: the game's
const letters::Set* letterSet()
{
	switch (lang::now()) {
	case lang::UK: return &letters::kSet_uk;
	case lang::RU: return &letters::kSet_ru;
	case lang::KO: return &letters::kSet_ko;
	case lang::HI: return &letters::kSet_hi;
	case lang::AR: return &letters::kSet_ar;
	case lang::JA: return &letters::kSet_ja;
	case lang::ZH: return &letters::kSet_zh;
	case lang::EL: return &letters::kSet_el;
	case lang::FA: return &letters::kSet_fa;
	case lang::TR: return &letters::kSet_tr;
	case lang::CS: return &letters::kSet_cs;
	case lang::VI: return &letters::kSet_vi;
	case lang::TH: return &letters::kSet_th;
	case lang::IS: return &letters::kSet_is;
	}
	return nullptr;
}
// the letters of the language's pack, for the game's speech balloons (balloon.h)
// the game's balloons have all its letters (Icelandic: only the font for mods' text on the screen lacks some)
bool balloonHasIt() { return lang::now() == lang::IS; }
const balloon::Set* packSet()
{
	switch (lang::now()) {
	case lang::UK: return &balloon::kSet_uk;
	case lang::RU: return &balloon::kSet_ru;
	case lang::KO: return &balloon::kSet_ko;
	case lang::HI: return &balloon::kSet_hi;
	case lang::AR: return &balloon::kSet_ar;
	case lang::JA: return &balloon::kSet_ja;
	case lang::ZH: return &balloon::kSet_zh;
	case lang::EL: return &balloon::kSet_el;
	case lang::FA: return &balloon::kSet_fa;
	case lang::TR: return &balloon::kSet_tr;
	case lang::CS: return &balloon::kSet_cs;
	case lang::VI: return &balloon::kSet_vi;
	case lang::TH: return &balloon::kSet_th;
	}
	return nullptr;
}

// ---------------------------------------------------------------- meshes with their light baked in

struct V {
	float x, y, z;
};
V v(float x, float y, float z)
{
	V r = {x, y, z};
	return r;
}
V add(V a, V b) { return v(a.x + b.x, a.y + b.y, a.z + b.z); }
V sub(V a, V b) { return v(a.x - b.x, a.y - b.y, a.z - b.z); }
V mul(V a, float s) { return v(a.x * s, a.y * s, a.z * s); }
float dot(V a, V b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
V cross(V a, V b) { return v(a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x); }
V norm(V a)
{
	float l = sqrtf(dot(a, a));
	return l > 1e-6f ? mul(a, 1.0f / l) : v(1, 0, 0);
}

struct Rgb {
	uint8_t r, g, b;
};

// The parts' frame, both a Pianta's head ("kubi") and a Stu's body ("body"): x up, y forward, z to
// the side. The light comes from above, a little in front.
const float kPi = 3.14159265f;

static const Rgb* gMeshPlain = 0; // building a toy unpainted (bare wood): every colour this one, a little shaded by its own
static bool gMeshEvil = false;      // building a toy the gnomes made (Dec 11): its colours turned dark and wicked
static Rgb evilOf(Rgb c)
{
	const int lum = (c.r * 3 + c.g * 6 + c.b) / 10;
	if (c.r > 150 && c.g < 100 && c.b < 100) // reds: blood red
		return Rgb{150, 12, 22};
	if (lum > 200) // whites, skin and cream: a sickly grey-green
		return Rgb{150, 160, 135};
	return Rgb{(uint8_t)(lum * 0.45f + 28), (uint8_t)(lum * 0.12f + 6), (uint8_t)(lum * 0.42f + 30)}; // the rest dark purple
}

// how finely round things are made (spheres, tubes, rings): more for the mod's people and creatures (Allebale, Dec 17:
// they looked blocky), set while they are built (Detailed)
float gMeshDetail = 1;
struct Mesh {
	std::vector<SmsCorner> corners;
	V light;
	const float (*xf)[4]; // a frame every corner goes through first (rows x, y, z; the last column a move), or none
	float detail;
	Mesh() : light(norm(v(0.75f, 0.5f, 0.3f))), xf(0), detail(gMeshDetail) {}
	int more(int n) const { return detail > 1 ? (int)lroundf(n * detail) : n; }
	static V through(const float (*t)[4], V p)
	{
		return v(t[0][0] * p.x + t[0][1] * p.y + t[0][2] * p.z + t[0][3], t[1][0] * p.x + t[1][1] * p.y + t[1][2] * p.z + t[1][3],
		         t[2][0] * p.x + t[2][1] * p.y + t[2][2] * p.z + t[2][3]);
	}

	void tri(V a, V b, V c, Rgb col)
	{
		if (xf)
			a = through(xf, a), b = through(xf, b), c = through(xf, c);
		V n       = norm(cross(sub(b, a), sub(c, a)));
		float lit = dot(n, light);
		float s   = 0.55f + 0.45f * (lit > 0 ? lit : 0.0f);
		SmsCorner k;
		if (gMeshEvil && !gMeshPlain)
			col = evilOf(col);
		if (gMeshPlain) {
			const float lum = 0.8f + 0.2f * (col.r + col.g + col.b) / 765.0f;
			col = Rgb{(uint8_t)(gMeshPlain->r * lum), (uint8_t)(gMeshPlain->g * lum), (uint8_t)(gMeshPlain->b * lum)};
		}
		k.r = (uint8_t)(col.r * s), k.g = (uint8_t)(col.g * s), k.b = (uint8_t)(col.b * s), k.a = 255;
		const V p[3] = {a, b, c};
		const V wn = cross(sub(b, a), sub(c, a)); // (its area in its length, for smooth())
		for (int i = 0; i < 3; i++) {
			k.x = p[i].x, k.y = p[i].y, k.z = p[i].z;
			corners.push_back(k);
			base.push_back(col), faceN.push_back(wn);
		}
	}
	// each corner's colour and its face's normal (area-weighted), as tri() made them, for smooth()
	std::vector<Rgb> base;
	std::vector<V> faceN;
	// Shaded smoothly (Allebale, Dec 17: the mod's people and creatures looked blocky): each corner lit by the normals of
	// the faces meeting there, of its own colour and bent less than `crease` degrees from its own face, so round things
	// (heads, bodies, limbs) are lit round while edges sharper than that (a box's, a hat's brim) stay sharp
	void smooth(float crease = 50)
	{
		const size_t n = corners.size();
		if (n == 0 || base.size() != n || faceN.size() != n)
			return;
		float lo[3] = {1e30f, 1e30f, 1e30f}, hi[3] = {-1e30f, -1e30f, -1e30f};
		for (size_t i = 0; i < n; i++) {
			const float q[3] = {corners[i].x, corners[i].y, corners[i].z};
			for (int j = 0; j < 3; j++)
				lo[j] = fminf(lo[j], q[j]), hi[j] = fmaxf(hi[j], q[j]);
		}
		const float size = fmaxf(fmaxf(hi[0] - lo[0], hi[1] - lo[1]), fmaxf(hi[2] - lo[2], 1e-6f));
		const float step = size * 1e-4f;
		// corners at one place (to a ten-thousandth of the mesh) and of one colour together
		std::map<std::tuple<long, long, long, uint32_t>, std::vector<size_t> > at;
		for (size_t i = 0; i < n; i++) {
			const uint32_t c = (uint32_t)base[i].r << 16 | (uint32_t)base[i].g << 8 | base[i].b;
			at[std::make_tuple(lroundf(corners[i].x / step), lroundf(corners[i].y / step), lroundf(corners[i].z / step), c)].push_back(i);
		}
		const float cosCrease = cosf(crease * kPi / 180);
		for (auto& kv : at) {
			const std::vector<size_t>& g = kv.second;
			for (size_t a : g) {
				if (dot(faceN[a], faceN[a]) < 1e-20f)
					continue; // (no area: as it was)
				const V own = norm(faceN[a]);
				V sum = v(0, 0, 0);
				for (size_t b : g)
					if (dot(faceN[b], faceN[b]) >= 1e-20f && dot(norm(faceN[b]), own) >= cosCrease)
						sum = add(sum, faceN[b]);
				const V nn = dot(sum, sum) > 1e-12f ? norm(sum) : own;
				const float lit = dot(nn, light), sh = 0.55f + 0.45f * (lit > 0 ? lit : 0.0f);
				const Rgb col = base[a];
				corners[a].r = (uint8_t)(col.r * sh), corners[a].g = (uint8_t)(col.g * sh), corners[a].b = (uint8_t)(col.b * sh);
			}
		}
	}
	void quad(V a, V b, V c, V d, Rgb col) { tri(a, b, c, col), tri(a, c, d, col); }

	// a ring of `seg` points round `axis` at `c`
	static V sideOf(V axis)
	{
		V a = norm(axis);
		return norm(cross(a, fabsf(a.x) < 0.9f ? v(1, 0, 0) : v(0, 1, 0)));
	}
	static void ring(V c, V axis, float r, int seg, std::vector<V>& out) { ring(c, axis, sideOf(axis), r, seg, out); }
	// `u`: a direction across the axis where the ring starts
	static void ring(V c, V axis, V u, float r, int seg, std::vector<V>& out)
	{
		V a = norm(axis);
		V w = cross(a, u);
		out.clear();
		for (int i = 0; i < seg; i++) {
			float t = 2 * kPi * i / seg;
			out.push_back(add(c, add(mul(u, r * cosf(t)), mul(w, r * sinf(t)))));
		}
	}
	// a tube along points `c` with radii `r` (a cone, a bent hat), capped at each end
	void tube(const std::vector<V>& c, const std::vector<float>& r, Rgb col, int seg = 16, bool caps = true)
	{
		seg = more(seg);
		// each ring turned on from the one before (not picked afresh), so a bending tube never twists
		std::vector<std::vector<V> > rings(c.size());
		V u = v(1, 0, 0);
		const size_t n = c.size();
		V gap = sub(c[n - 1], c[0]);
		const bool closed = n > 3 && dot(gap, gap) < 1e-4f; // a loop: its last ring is its first, no seam
		for (size_t i = 0; i < n; i++) {
			if (closed && i == n - 1) {
				rings[i] = rings[0];
				break;
			}
			V axis = i + 1 < n ? (i > 0 ? sub(c[i + 1], c[i - 1]) : (closed ? sub(c[1], c[n - 2]) : sub(c[1], c[0])))
			                   : sub(c[i], c[i - 1]);
			V a = norm(axis);
			u = i == 0 ? sideOf(a) : norm(sub(u, mul(a, dot(u, a))));
			ring(c[i], a, u, r[i], seg, rings[i]);
		}
		for (size_t i = 0; i + 1 < c.size(); i++)
			for (int k = 0; k < seg; k++) {
				int k2 = (k + 1) % seg;
				quad(rings[i][k], rings[i][k2], rings[i + 1][k2], rings[i + 1][k], col);
			}
		if (caps) {
			for (int k = 0; k < seg; k++) {
				int k2 = (k + 1) % seg;
				tri(c[0], rings[0][k2], rings[0][k], col);
				tri(c.back(), rings.back()[k], rings.back()[k2], col);
			}
		}
	}
	void cylinder(V a, V b, float ra, float rb, Rgb col, int seg = 16)
	{
		std::vector<V> c(2);
		std::vector<float> r(2);
		c[0] = a, c[1] = b, r[0] = ra, r[1] = rb;
		tube(c, r, col, seg);
	}
	void sphere(V c, float r, Rgb col, int seg = 12, int rings = 8)
	{
		seg = more(seg), rings = more(rings);
		for (int i = 0; i < rings; i++) {
			float a0 = kPi * i / rings - kPi / 2, a1 = kPi * (i + 1) / rings - kPi / 2;
			for (int k = 0; k < seg; k++) {
				float b0 = 2 * kPi * k / seg, b1 = 2 * kPi * (k + 1) / seg;
				V p00 = add(c, mul(v(sinf(a0), cosf(a0) * cosf(b0), cosf(a0) * sinf(b0)), r));
				V p01 = add(c, mul(v(sinf(a0), cosf(a0) * cosf(b1), cosf(a0) * sinf(b1)), r));
				V p10 = add(c, mul(v(sinf(a1), cosf(a1) * cosf(b0), cosf(a1) * sinf(b0)), r));
				V p11 = add(c, mul(v(sinf(a1), cosf(a1) * cosf(b1), cosf(a1) * sinf(b1)), r));
				quad(p00, p01, p11, p10, col);
			}
		}
	}
	// a ring of fur or a scarf: round the x axis at height x, radius R, thickness r
	void torus(float x, float R, float r, Rgb col, int seg = 24, int side = 8)
	{
		seg = more(seg), side = more(side);
		for (int i = 0; i < seg; i++)
			for (int k = 0; k < side; k++) {
				V p[2][2];
				for (int di = 0; di < 2; di++)
					for (int dk = 0; dk < 2; dk++) {
						float a = 2 * kPi * (i + di) / seg, b = 2 * kPi * (k + dk) / side;
						float rr = R + r * cosf(b);
						p[di][dk] = v(x + r * sinf(b), rr * cosf(a), rr * sinf(a));
					}
				quad(p[0][0], p[1][0], p[1][1], p[0][1], col);
			}
	}
};

struct Detailed { // (while it lives, meshes are made finer)
	float was;
	Detailed() : was(gMeshDetail) { gMeshDetail = 1.5f; }
	~Detailed() { gMeshDetail = was; }
};

// A point on a ball (centre c, radius r): `up` and `side` degrees from straight ahead
V onBall(V c, float r, float up, float side)
{
	float e = up * kPi / 180, a = side * kPi / 180;
	return add(c, mul(v(sinf(e), cosf(e) * cosf(a), cosf(e) * sinf(a)), r));
}

const Rgb kWhite = {246, 246, 248}, kRed = {200, 22, 34}, kCoal = {30, 30, 34}, kCarrot = {245, 120, 28},
          kHat = {32, 32, 38}, kBand = {190, 24, 32}, kScarf = {205, 30, 40}, kTwig = {100, 64, 36};

// A Santa hat on a Pianta's head joint ("kubi": the game puts its own hats there, from 14 up)
void santaHat(Mesh& m)
{
	m.torus(20, 44, 10, kWhite);
	std::vector<V> c;
	std::vector<float> r;
	const int n = 10;
	for (int i = 0; i <= n; i++) {
		float t = (float)i / n;
		c.push_back(v(22 + 80 * t, -34 * t * t, 0)); // up, bending back
		r.push_back(42 * (1 - t) + 4 * t);
	}
	m.tube(c, r, kRed, 18);
	m.sphere(add(c.back(), v(0, -6, 0)), 13, kWhite);
}

// Hockey's Pianta goalies (NPCs named "Goalie 1" and "Goalie 2"): an elf's hat on the elves' (green, its point
// bending back, a bell), a toy soldier's bearskin on the soldiers' (black, a red plume, a gold strap); "kubi"'s frame
void piantaElfHat(Mesh& m)
{
	m.torus(20, 45, 10, Rgb{200, 30, 40});
	std::vector<V> c;
	std::vector<float> r;
	for (int i = 0; i <= 12; i++) {
		const float t = i / 12.0f;
		c.push_back(v(22 + 120 * t, -60 * t * t, 0)), r.push_back(42 * (1 - t) + 3 * t);
	}
	m.tube(c, r, Rgb{40, 150, 60}, 18);
	m.sphere(add(c.back(), v(-4, -8, 0)), 14, Rgb{240, 200, 60});
}
void piantaBearskin(Mesh& m)
{
	std::vector<V> c;
	std::vector<float> r;
	const float xs[] = {14, 40, 80, 120, 145, 158}, rs[] = {46, 49, 50, 47, 38, 18};
	for (int i = 0; i < 6; i++)
		c.push_back(v(xs[i], -4, 0)), r.push_back(rs[i]);
	m.tube(c, r, Rgb{24, 24, 28}, 18);
	m.cylinder(v(70, 0, -48), v(130, -4, -54), 10, 8, Rgb{200, 28, 36}, 8);
	m.sphere(v(134, -4, -55), 13, Rgb{200, 28, 36}, 8, 5);
	m.torus(18, 46, 4, Rgb{232, 186, 60}, 24, 6);
}

// A Stu's ball in its body joint's frame (the game's model and the snowman level's alike)
const V kBall   = {49, 0, 0};
const float kR  = 63; // a little out from the ball, so nothing sinks into it

void snowmanHead(Mesh& m)
{
	m.sphere(onBall(kBall, kR, 24, -22), 7, kCoal);
	m.sphere(onBall(kBall, kR, 24, 22), 7, kCoal);
	for (int i = 0; i < 5; i++) { // a smile of coal
		float side = -24 + 12 * i;
		m.sphere(onBall(kBall, kR - 1, -14 + 5 * fabsf(side) / 24, side), 4, kCoal, 8, 6);
	}
	V base = onBall(kBall, kR - 6, 6, 0);
	m.cylinder(base, add(base, v(-3, 50, 0)), 10, 1, kCarrot, 12);
	// a top hat
	float x0 = kBall.x + kR * 0.8f;
	m.cylinder(v(x0, 0, 0), v(x0 + 5, 0, 0), 48, 48, kHat, 20);
	m.cylinder(v(x0 + 5, 0, 0), v(x0 + 60, 0, 0), 32, 33, kHat, 20);
	m.cylinder(v(x0 + 5, 0, 0), v(x0 + 15, 0, 0), 33.5f, 33.5f, kBand, 20);
	// snow on the hat: a soft cap on its top, a little lip over its edge, and a ring on the brim
	m.cylinder(v(x0 + 59, 0, 0), v(x0 + 65, 0, 0), 35, 31, kWhite, 20);
	m.cylinder(v(x0 + 65, 0, 0), v(x0 + 69, 0, 0), 31, 22, kWhite, 20);
	m.torus(x0 + 60, 33, 3, kWhite, 24, 6);
	m.torus(x0 + 6, 42, 3.5f, kWhite, 24, 6);
	// a scarf where it meets the ball below, its end hanging at the front
	m.torus(kBall.x - kR * 0.72f, 46, 10, kScarf);
	V knot = v(kBall.x - kR * 0.72f, 40, 22);
	m.cylinder(knot, add(knot, v(-46, 10, 6)), 9, 8, kScarf, 8);
}

void snowmanButtons(Mesh& m)
{
	for (int i = 0; i < 3; i++)
		m.sphere(onBall(kBall, kR, 32 - 26 * i, 0), 8, kCoal);
}

void snowmanArms(Mesh& m)
{
	for (int s = -1; s <= 1; s += 2) {
		V a = onBall(kBall, kR - 8, 12, 90 * s);
		V b = add(a, v(42, 0, 64.0f * s));
		m.cylinder(a, b, 4, 3, kTwig, 6);
		V mid = add(a, mul(sub(b, a), 0.7f));
		m.cylinder(mid, add(mid, v(24, 6, 6.0f * s)), 3, 2, kTwig, 6);
	}
}

// Bob-ombs dressed as Christmas baubles (the level names them "Bauble ..."): in a frame round the body's middle,
// x up, the body 1 round. A cap and its loop on top, and one of five patterns, each in its own colour.
const Rgb kSilver = {214, 220, 230}, kBaubleGold = {236, 190, 60};
void baubleCap(Mesh& m)
{
	m.cylinder(v(0.9f, 0, 0), v(1.16f, 0, 0), 0.30f, 0.27f, kBaubleGold, 14);
	m.torus(0.94f, 0.31f, 0.035f, kBaubleGold, 16, 6);
	std::vector<V> loop;
	std::vector<float> r;
	for (int i = 0; i <= 16; i++) {
		float t = kPi * 2 * i / 16;
		loop.push_back(v(1.28f + 0.12f * cosf(t + kPi), 0.12f * sinf(t), 0));
		r.push_back(0.032f);
	}
	m.tube(loop, r, kBaubleGold, 8, false);
}
void baublePattern(Mesh& m, int kind, Rgb a, Rgb b)
{
	switch (kind) {
	case 0: // one wide band round the middle
		m.torus(0, 1.0f, 0.09f, a, 32, 8);
		break;
	case 1: // two thin bands
		for (int s = -1; s <= 1; s += 2)
			m.torus(0.38f * s, sqrtf(1 - 0.38f * 0.38f), 0.05f, a, 32, 6);
		break;
	case 2: { // dots all over
		unsigned h = 7u;
		for (int i = 0; i < 22; i++) {
			h = h * 1103515245u + 12345u;
			float up = -60 + 120.0f * ((h >> 8) & 1023) / 1023.0f;
			h = h * 1103515245u + 12345u;
			float side = 360.0f * ((h >> 8) & 1023) / 1023.0f;
			m.sphere(onBall(v(0, 0, 0), 1.0f, up, side), 0.07f, i % 2 ? a : b, 6, 4);
		}
		break;
	}
	case 3: // a zigzag of little beads round the middle
		for (int i = 0; i < 24; i++)
			m.sphere(onBall(v(0, 0, 0), 1.01f, (i % 2 ? 12.0f : -12.0f), 15.0f * i), 0.06f, a, 6, 4);
		m.torus(0.55f, sqrtf(1 - 0.55f * 0.55f), 0.035f, b, 28, 5);
		m.torus(-0.55f, sqrtf(1 - 0.55f * 0.55f), 0.035f, b, 28, 5);
		break;
	default: // stripes from top to bottom
		for (int k = 0; k < 8; k++) {
			std::vector<V> c;
			std::vector<float> r;
			for (int i = 0; i <= 12; i++) {
				c.push_back(onBall(v(0, 0, 0), 1.005f, -80.0f + 160.0f * i / 12, 45.0f * k));
				r.push_back(0.045f);
			}
			m.tube(c, r, k % 2 ? a : b, 6, false);
		}
	}
}

// The bauble Bob-ombs' own parts (the mod's enemy: the game's Bob-omb is on no stage the launcher can copy from),
// in the body's frame, its radius 1: x up, y forward, z to the side. Eight bauble colours, and white for its flash.
const Rgb kBaubleBody[9] = {{200, 30, 40}, {47, 95, 208}, {35, 150, 75}, {230, 180, 60}, {140, 60, 180}, {210, 215, 225},
                            {230, 90, 160}, {42, 170, 180}, {255, 250, 240}};
const Rgb kBombFoot = {240, 168, 40};
void bombFace(Mesh& m) // two big eyes, looking ahead
{
	for (int s = -1; s <= 1; s += 2) {
		const V eye = onBall(v(0, 0, 0), 0.93f, 14, 21.0f * s);
		m.sphere(eye, 0.2f, kWhite, 10, 8);
		m.sphere(onBall(v(0, 0, 0), 1.08f, 12, 21.0f * s), 0.1f, kCoal, 8, 6);
		m.sphere(onBall(v(0, 0, 0), 1.14f, 16, 19.0f * s), 0.03f, kWhite, 5, 4); // a glint
	}
}
void bombFoot(Mesh& m) // a round shoe, toe forward
{
	std::vector<V> c;
	std::vector<float> r;
	c.push_back(v(0, -0.2f, 0)), r.push_back(0.16f);
	c.push_back(v(0.02f, 0.05f, 0)), r.push_back(0.2f);
	c.push_back(v(0, 0.3f, 0)), r.push_back(0.15f);
	m.tube(c, r, kBombFoot, 10);
}
void bombKey(Mesh& m) // the wind-up key in its back, turning about y
{
	m.cylinder(v(0, -0.9f, 0), v(0, -1.32f, 0), 0.07f, 0.07f, kBaubleGold, 8);
	for (int s = -1; s <= 1; s += 2) {
		std::vector<V> c;
		std::vector<float> r;
		for (int i = 0; i <= 16; i++) {
			float t = 2 * kPi * i / 16;
			c.push_back(v(s * (0.27f + 0.2f * cosf(t)), -1.36f + 0.1f * sinf(t), 0));
			r.push_back(0.05f);
		}
		m.tube(c, r, kBaubleGold, 6, false);
	}
}
// a curved piece of its glass, a sixth of the ball round +x (half-angle 58 degrees, so six of them together, round
// up, down and four ways about, make it whole): coloured outside, silvery inside, its broken edge between
void bombPiece(Mesh& m, Rgb col)
{
	const int rings = 5, seg = 14;
	const float edge = 58.0f * kPi / 180, in = 0.93f;
	const Rgb inside = {205, 212, 224}, rim = {235, 240, 248};
	auto at = [&](int i, int k, float r) {
		const float th = edge * i / rings, ph = 2 * kPi * k / seg;
		// a ragged broken edge: the last ring wobbles
		const float th2 = i == rings ? th * (0.9f + 0.1f * sinf(ph * 3 + 1.3f) + 0.05f * sinf(ph * 7)) : th;
		return mul(v(cosf(th2), sinf(th2) * cosf(ph), sinf(th2) * sinf(ph)), r);
	};
	for (int i = 0; i < rings; i++)
		for (int k = 0; k < seg; k++) {
			const int k2 = (k + 1) % seg;
			m.quad(at(i, k, 1), at(i + 1, k, 1), at(i + 1, k2, 1), at(i, k2, 1), col);           // outside
			m.quad(at(i, k2, in), at(i + 1, k2, in), at(i + 1, k, in), at(i, k, in), inside);  // inside
		}
	for (int k = 0; k < seg; k++) { // the edge
		const int k2 = (k + 1) % seg;
		m.quad(at(rings, k, 1), at(rings, k, in), at(rings, k2, in), at(rings, k2, 1), rim);
	}
}

extern "C" int stb_vorbis_decode_filename(const char* filename, int* channels, int* sample_rate, short** output);

// Christmas presents in place of coins (the game's own coins hidden, these drawn where each is, turning as coins
// do): a box with a lid, a ribbon both ways round it and a bow on top. Its frame y up, its middle at the origin.
// Coins gold with a red ribbon, red coins red with gold, blue coins blue with silver.
struct PresentLook {
	Rgb box, ribbon;
};
const PresentLook kPresentLooks[3] = {{{236, 186, 48}, {204, 26, 38}}, {{206, 28, 40}, {240, 196, 64}}, {{40, 92, 210}, {222, 228, 238}}};
const float kPresentHalf = 24; // half its side
// an axis-lined box (centre c, half sizes h), its faces turned outward
static void presentBox(Mesh& m, V c, V h, Rgb col)
{
	for (int axis = 0; axis < 3; axis++)
		for (int s = -1; s <= 1; s += 2) {
			V n = v(axis == 0 ? (float)s : 0, axis == 1 ? (float)s : 0, axis == 2 ? (float)s : 0);
			V u = axis == 0 ? v(0, 1, 0) : v(1, 0, 0), w = cross(n, u);
			V mid = add(c, v(n.x * h.x, n.y * h.y, n.z * h.z));
			V su = v(u.x * h.x, u.y * h.y, u.z * h.z), sw = v(w.x * h.x, w.y * h.y, w.z * h.z);
			V a = sub(sub(mid, su), sw), b = sub(add(mid, su), sw), cc = add(add(mid, su), sw), d = add(sub(mid, su), sw);
			if (dot(cross(sub(b, a), sub(cc, a)), n) < 0)
				m.quad(a, d, cc, b, col);
			else
				m.quad(a, b, cc, d, col);
		}
}
void present(Mesh& m, int kind)
{
	const PresentLook& k = kPresentLooks[kind < 0 || kind > 2 ? 0 : kind];
	const float H = kPresentHalf, lid = 7, band = 5.5f;
	presentBox(m, v(0, -lid * 0.5f, 0), v(H - 1.5f, H - lid * 0.5f, H - 1.5f), k.box);         // the box
	presentBox(m, v(0, H - lid * 0.5f, 0), v(H + 1.5f, lid * 0.5f, H + 1.5f), k.box);          // its lid
	presentBox(m, v(0, -lid * 0.5f + 0.2f, 0), v(band, H - lid * 0.5f + 0.2f, H - 1.0f), k.ribbon); // ribbon down the sides
	presentBox(m, v(0, -lid * 0.5f + 0.2f, 0), v(H - 1.0f, H - lid * 0.5f + 0.2f, band), k.ribbon);
	presentBox(m, v(0, H - lid * 0.5f, 0), v(band, lid * 0.5f + 0.3f, H + 2.0f), k.ribbon);     // and over the lid
	presentBox(m, v(0, H - lid * 0.5f, 0), v(H + 2.0f, lid * 0.5f + 0.3f, band), k.ribbon);
	// the bow: two loops leaning out (few corners: the game draws only so many of a mod's a moment) and its knot
	for (int s = -1; s <= 1; s += 2) {
		const V o = v(s * 7.5f, H + 8, 0), out = norm(v(s * 1.0f, 0.75f, 0)), side = v(0, 0, 1), up = cross(out, side);
		Mesh loop;
		presentBox(loop, v(0, 0, 0), v(7.5f, 2.2f, 4.5f), k.ribbon);
		for (size_t i = 0; i < loop.corners.size(); i += 3) {
			V p3[3];
			for (int j = 0; j < 3; j++) {
				const SmsCorner& q = loop.corners[i + j];
				p3[j] = add(o, add(add(mul(out, q.x), mul(up, q.y * (s > 0 ? -1.0f : 1.0f))), mul(side, q.z)));
			}
			if (s > 0)
				m.tri(p3[0], p3[2], p3[1], k.ribbon);
			else
				m.tri(p3[0], p3[1], p3[2], k.ribbon);
		}
	}
	presentBox(m, v(0, H + 5, 0), v(4, 4, 4), k.ribbon); // its knot
}

// A Christmas star in place of a Shine (a tree-top star of gold): five points, bevelled (each point a ridge,
// the middle raised front and back), in its own frame x right, y up, z toward the viewer, its middle at the
// origin. Collected (the file has it), it is pale and see-through, as the game's own Shine is then.
const float kStarR = 62, kStarInner = 27, kStarDepth = 17;
void christmasStar(Mesh& m, bool collected)
{
	const Rgb gold = collected ? Rgb{190, 210, 240} : Rgb{240, 192, 60}, light = collected ? Rgb{220, 232, 250} : Rgb{255, 222, 110};
	V rim[10];
	for (int i = 0; i < 10; i++) {
		const float a = kPi / 2 + i * kPi / 5, rr = i % 2 ? kStarInner : kStarR;
		rim[i] = v(cosf(a) * rr, sinf(a) * rr, 0);
	}
	const V front = v(0, 0, kStarDepth), back = v(0, 0, -kStarDepth);
	for (int i = 0; i < 10; i++) {
		const V a = rim[i], b = rim[(i + 1) % 10];
		const Rgb c = i % 2 ? gold : light; // a point's two faces catch the light apart
		m.tri(front, a, b, c);
		m.tri(back, b, a, c);
	}
	if (collected)
		for (size_t i = 0; i < m.corners.size(); i++)
			m.corners[i].a = 130;
}

// The HUD's picture of a Christmas star (the Shine counter's): front on, its points lit on one side, 64 x 64
static void starPicture(std::vector<uint8_t>& px)
{
	const int N = 64;
	px.assign(N * N * 4, 0);
	for (int y = 0; y < N; y++)
		for (int x = 0; x < N; x++) {
			float sr = 0, sg = 0, sb = 0, sa = 0;
			for (int sy = 0; sy < 4; sy++)
				for (int sx = 0; sx < 4; sx++) {
					const float fx = (x + (sx + 0.5f) / 4) / N * 2 - 1, fy = 1 - (y + (sy + 0.5f) / 4) / N * 2 - 0.04f;
					// inside the star (a polygon of its 10 corners), and which half of a point it is in
					float px10[10], py10[10];
					for (int i = 0; i < 10; i++) {
						const float an = kPi / 2 + i * kPi / 5, rr = i % 2 ? 0.40f : 0.94f;
						px10[i] = cosf(an) * rr, py10[i] = sinf(an) * rr - 0.06f;
					}
					bool in = false;
					for (int i = 0, j = 9; i < 10; j = i++)
						if ((py10[i] > fy) != (py10[j] > fy) &&
						    fx < (px10[j] - px10[i]) * (fy - py10[i]) / (py10[j] - py10[i]) + px10[i])
							in = !in;
					if (!in)
						continue;
					float a = atan2f(fy + 0.06f, fx) - kPi / 2;
					while (a < 0)
						a += 2 * kPi;
					const float seg = kPi / 5;
					const bool litSide = fmodf(a, 2 * seg) < seg; // each point: one half lit, one in shade
					const float d = sqrtf(fx * fx + (fy + 0.06f) * (fy + 0.06f));
					float shade = (litSide ? 1.1f : 0.8f) - 0.12f * d;
					sr += fminf(255, 240 * shade), sg += fminf(255, 192 * shade), sb += fminf(255, 60 * shade), sa += 1;
				}
			uint8_t* o = &px[(y * N + x) * 4];
			if (sa > 0)
				o[0] = (uint8_t)(sr / sa), o[1] = (uint8_t)(sg / sa), o[2] = (uint8_t)(sb / sa);
			o[3] = (uint8_t)(255 * sa / 16);
		}
	std::vector<uint8_t> a(N * N);
	for (int i = 0; i < N * N; i++)
		a[i] = px[i * 4 + 3];
	for (int y = 0; y < N; y++) // a dark outline round it, as the HUD's own pictures have
		for (int x = 0; x < N; x++) {
			uint8_t* o = &px[(y * N + x) * 4];
			int most = 0;
			for (int dy = -2; dy <= 2; dy++)
				for (int dx = -2; dx <= 2; dx++) {
					const int xx = x + dx, yy = y + dy;
					if (xx >= 0 && yy >= 0 && xx < N && yy < N && a[yy * N + xx] > most)
						most = a[yy * N + xx];
				}
			if (o[3] < most) {
				const float f = o[3] / 255.0f;
				o[0] = (uint8_t)(o[0] * f + 60 * (1 - f)), o[1] = (uint8_t)(o[1] * f + 36 * (1 - f)), o[2] = (uint8_t)(o[2] * f + 8 * (1 - f));
				o[3] = (uint8_t)most;
			}
		}
}

// The HUD's picture of one (the coin counter's coin, the blue coins' one): a present seen from the front, a little
// from above, 64 x 64, its edges soft
static void presentPicture(std::vector<uint8_t>& px, int kind)
{
	const PresentLook& k = kPresentLooks[kind < 0 || kind > 2 ? 0 : kind];
	const int N = 64;
	px.assign(N * N * 4, 0);
	// cover: each pixel's colour and how much of it is drawn (4 x 4 samples)
	for (int y = 0; y < N; y++)
		for (int x = 0; x < N; x++) {
			float sr = 0, sg = 0, sb = 0, sa = 0;
			for (int sy = 0; sy < 4; sy++)
				for (int sx = 0; sx < 4; sx++) {
					const float fx = (x + (sx + 0.5f) / 4) / N * 2 - 1, fy = (y + (sy + 0.5f) / 4) / N * 2 - 1; // -1..1, y down
					Rgb c;
					float shade = 1;
					bool in = false;
					const float ax = fabsf(fx);
					// the bow's two loops (rings) above the lid, and its knot
					const float lx = ax - 0.27f, ly = fy + 0.62f, ring = sqrtf(lx * lx / 0.07f + ly * ly / 0.03f);
					if (fy < -0.4f && ring > 0.45f && ring < 1.0f)
						in = true, c = k.ribbon, shade = 0.85f + 0.15f * (1 - fabsf(ly) * 4);
					else if (ax < 0.11f && fy > -0.62f && fy < -0.42f)
						in = true, c = k.ribbon, shade = 0.95f;
					else if (ax < 0.86f && fy > -0.42f && fy < -0.12f) { // the lid
						in = true, c = ax < 0.14f ? k.ribbon : k.box, shade = 1.08f - 0.1f * (fy + 0.42f) / 0.3f;
					} else if (ax < 0.76f && fy >= -0.12f && fy < 0.9f) { // the box
						const bool band = ax < 0.14f;
						in = true, c = band ? k.ribbon : k.box;
						shade = 0.95f - 0.35f * (fy + 0.12f) / 1.02f + (fx < -0.5f ? 0.08f : 0);
						if (fy < -0.06f)
							shade *= 0.7f; // under the lid
					}
					if (!in)
						continue;
					const bool edge = (fy > -0.43f && fy < -0.39f && ax < 0.86f) || (fy > -0.15f && fy < -0.11f && ax < 0.86f);
					if (edge)
						shade *= 0.7f;
					shade = shade < 0 ? 0 : shade > 1.25f ? 1.25f : shade;
					sr += fminf(255, c.r * shade), sg += fminf(255, c.g * shade), sb += fminf(255, c.b * shade), sa += 1;
				}
			uint8_t* o = &px[(y * N + x) * 4];
			if (sa > 0)
				o[0] = (uint8_t)(sr / sa), o[1] = (uint8_t)(sg / sa), o[2] = (uint8_t)(sb / sa);
			o[3] = (uint8_t)(255 * sa / 16);
		}
	// a dark outline round it, as the HUD's own pictures have
	std::vector<uint8_t> a(N * N);
	for (int i = 0; i < N * N; i++)
		a[i] = px[i * 4 + 3];
	for (int y = 0; y < N; y++)
		for (int x = 0; x < N; x++) {
			uint8_t* o = &px[(y * N + x) * 4];
			int near1 = 0;
			for (int dy = -2; dy <= 2; dy++)
				for (int dx = -2; dx <= 2; dx++) {
					const int xx = x + dx, yy = y + dy;
					if (xx >= 0 && yy >= 0 && xx < N && yy < N && a[yy * N + xx] > near1)
						near1 = a[yy * N + xx];
				}
			if (o[3] < near1) { // in the outline: dark under the picture
				const float f = o[3] / 255.0f;
				o[0] = (uint8_t)(o[0] * f + 40 * (1 - f)), o[1] = (uint8_t)(o[1] * f + 20 * (1 - f)), o[2] = (uint8_t)(o[2] * f + 16 * (1 - f));
				o[3] = (uint8_t)near1;
			}
		}
}

// Gingerbread men (the mod's own, walking about where a level marks with invisible coins named "Gingerbread N"):
// a cookie figure in pieces that swing as he walks, tall and long-legged as Il Piantissimo. Built round
// (tubes and balls) in his own frame, x to his right, y up, z forward, and drawn squashed to a cookie's
// thickness. Each piece hangs from its joint: the body and head, two arms (from the shoulder), two legs (hip).
const Rgb kCookie = {178, 104, 46}, kIcing = {250, 250, 252}, kGumRed = {214, 36, 48}, kGumGreen = {44, 168, 70}, kChoc = {52, 30, 20};
const Rgb kDough = {150, 86, 38}, kSyrup = {205, 170, 120}; // melted gingerbread; water gone sweet off him
const float kHipY = 86, kShoulderY = 146, kHipX = 19, kShoulderX = 33, kHeadR = 37;
const Rgb kCheek = {236, 120, 120};
// a wavy line of icing across a limb's front, round `at`, `w` wide
static void icingWave(Mesh& m, V at, float w, float frontZ)
{
	std::vector<V> c;
	std::vector<float> r;
	for (int i = 0; i <= 10; i++) {
		float t = i / 10.0f;
		c.push_back(v(at.x - w / 2 + w * t, at.y + 2.5f * sinf(t * kPi * 3), frontZ));
		r.push_back(1.9f);
	}
	m.tube(c, r, kIcing, 6, false);
}
void gingerBody(Mesh& m)
{
	const float headY = kShoulderY + kHeadR + 2;
	m.cylinder(v(0, kHipY - 8, 0), v(0, kShoulderY, 0), 37, 34, kCookie, 18);   // a wide, round body
	m.sphere(v(0, kHipY - 8, 0), 37, kCookie, 16, 8);
	m.sphere(v(0, kShoulderY, 0), 34, kCookie, 16, 8);
	m.sphere(v(0, headY, 0), kHeadR, kCookie, 18, 12);                          // a big round head
	for (int s = -1; s <= 1; s += 2) {
		m.sphere(v(12.0f * s, headY + 7, 34), 6.0f, kChoc, 10, 6);              // round chocolate eyes
		m.sphere(v(12.0f * s + 2, headY + 9.5f, 39), 1.8f, kIcing, 6, 4);        // a glint in each
		m.sphere(v(21.0f * s, headY - 6, 30), 5.5f, kCheek, 10, 6);             // rosy cheeks
	}
	std::vector<V> c;                                                            // a smile: one icing line
	std::vector<float> r;
	for (int i = 0; i <= 12; i++) {
		float t = (i - 6) / 6.0f, x = 13 * t, y = headY - 8 - 6 * (1 - t * t);
		float z = sqrtf(kHeadR * kHeadR - x * x - (y - headY) * (y - headY)) + 0.5f;
		c.push_back(v(x, y, z));
		r.push_back(2.0f);
	}
	m.tube(c, r, kIcing, 6, false);
	for (int i = 0; i < 3; i++)                                                  // gumdrop buttons
		m.sphere(v(0, kHipY + 8 + 21.0f * i, 36), 7, i == 1 ? kGumGreen : kGumRed, 10, 6);
}
// an arm from its shoulder (at the origin), down and out: side -1 left, +1 right
void gingerArm(Mesh& m, int side)
{
	V hand = v(30.0f * side, -46, 0);
	m.cylinder(v(0, 0, 0), hand, 16, 15, kCookie, 12);
	m.sphere(v(0, 0, 0), 16, kCookie, 10, 6);
	m.sphere(hand, 16, kCookie, 12, 8);
	icingWave(m, add(mul(hand, 0.72f), v(0, 0, 0)), 24, 15.5f);
}
// a leg from the hip (at the origin) to a round foot
void gingerLeg(Mesh& m, int side)
{
	V foot = v(9.0f * side, -kHipY + 18, 0);
	m.cylinder(v(0, 0, 0), foot, 18, 17, kCookie, 12);
	m.sphere(foot, 18, kCookie, 12, 8);
	icingWave(m, mul(foot, 0.8f), 26, 17.5f);
}

// ---- Santa's Workshop's toys come to life (the 1932 cartoon's): toy soldiers, rocking horses, jack-in-the-boxes.
// Built in their own frame: x to the right, y up, z forward. Each in pieces, so they move and break apart.
const Rgb kSoldierRed = {200, 28, 36}, kSoldierBlack = {24, 24, 28}, kSoldierWhite = {245, 245, 240}, kSoldierGold = {232, 186, 60},
          kSoldierSkin = {246, 206, 172}, kSoldierCheek = {236, 120, 120}, kRifleWood = {120, 70, 36}, kRifleSteel = {170, 175, 185};
// the hat: a tall black bearskin, a red plume, a gold chin strap
void soldierHat(Mesh& m)
{
	std::vector<V> c;
	std::vector<float> r;
	const float ys[] = {150, 160, 185, 215, 240, 252};
	const float rs[] = {27, 29, 30, 29, 24, 12};
	for (int i = 0; i < 6; i++)
		c.push_back(v(0, ys[i], -2)), r.push_back(rs[i]);
	m.tube(c, r, kSoldierBlack, 14);
	m.cylinder(v(-27, 200, 4), v(-31, 240, 2), 6, 5, kSoldierRed, 8);
	m.sphere(v(-31, 244, 2), 8, kSoldierRed, 8, 5);
	m.cylinder(v(-24, 150, 10), v(24, 150, 10), 2.5f, 2.5f, kSoldierGold, 6);
}
// the head: round, rosy cheeks, a big black moustache, dots for eyes
void soldierHead(Mesh& m)
{
	m.sphere(v(0, 140, 0), 24, kSoldierSkin, 12, 8);
	m.sphere(v(-13, 134, 17), 7, kSoldierCheek, 6, 4);
	m.sphere(v(13, 134, 17), 7, kSoldierCheek, 6, 4);
	m.sphere(v(-8, 146, 21), 3.5f, kSoldierBlack, 5, 3);
	m.sphere(v(8, 146, 21), 3.5f, kSoldierBlack, 5, 3);
	m.sphere(v(0, 139, 24), 5, kSoldierCheek, 6, 4);
	m.cylinder(v(-16, 134, 21), v(0, 136, 24), 4, 5, kSoldierBlack, 6);
	m.cylinder(v(0, 136, 24), v(16, 134, 21), 5, 4, kSoldierBlack, 6);
}
// the body: the red coat, white cross belts and waist belt, gold buttons and epaulettes
void soldierBody(Mesh& m)
{
	m.cylinder(v(0, 58, 0), v(0, 118, 0), 27, 24, kSoldierRed, 14);
	m.cylinder(v(0, 50, 0), v(0, 60, 0), 25, 27, kSoldierRed, 14);   // the coat's skirt
	m.cylinder(v(0, 70, 0), v(0, 77, 0), 28, 28, kSoldierWhite, 14); // the belt
	m.cylinder(v(0, 116, 0), v(0, 122, 0), 22, 12, kSoldierRed, 12); // the collar
	for (int s = -1; s <= 1; s += 2) {
		m.cylinder(v(-20 * s, 116, 13), v(20 * s, 78, 22), 3, 3, kSoldierWhite, 6); // cross belts
		m.sphere(v(25.0f * s, 116, 0), 9, kSoldierGold, 8, 4);                     // epaulettes
	}
	for (int k = 0; k < 4; k++)
		m.sphere(v(0, 84 + k * 9.0f, 26 - k * 0.6f), 2.6f, kSoldierGold, 6, 3);
}
// a leg (from the hip down, the hip at 0 50 0): black trousers, a black boot; `s` the side
void soldierLeg(Mesh& m, float s)
{
	m.cylinder(v(9 * s, 54, 0), v(9 * s, 12, 0), 9, 8, kSoldierBlack, 10);
	m.cylinder(v(9 * s, 14, 2), v(9 * s, 0, 8), 10, 11, kSoldierBlack, 10);
}
void soldierLegL(Mesh& m) { soldierLeg(m, -1); }
void soldierLegR(Mesh& m) { soldierLeg(m, 1); }
// the left arm (from the shoulder at -27 112 0), hanging
void soldierArmL(Mesh& m)
{
	m.cylinder(v(-28, 114, 0), v(-31, 76, 4), 8, 7, kSoldierRed, 10);
	m.cylinder(v(-31, 78, 4), v(-31, 72, 5), 8, 8, kSoldierWhite, 10);
	m.sphere(v(-31, 66, 6), 8, kSoldierWhite, 8, 5);
}
// the right arm holding the rifle (from the shoulder at 27 112 0): forearm forward, the rifle along z, a bayonet
void soldierArmR(Mesh& m)
{
	m.cylinder(v(28, 114, 0), v(30, 88, 10), 8, 7, kSoldierRed, 10);
	m.cylinder(v(30, 88, 10), v(22, 92, 34), 7, 7, kSoldierRed, 10);
	m.sphere(v(20, 93, 38), 8, kSoldierWhite, 8, 5);
	m.cylinder(v(20, 88, -12), v(20, 92, 40), 6, 4.5f, kRifleWood, 8);     // the stock
	m.cylinder(v(20, 93, 40), v(20, 96, 96), 3, 3, kRifleSteel, 8);       // the barrel
	m.cylinder(v(20, 96, 96), v(20, 97, 134), 2.5f, 0.2f, kRifleSteel, 6); // the bayonet
}
const Rgb kHorseBody = {240, 178, 60}, kHorseSpot = {120, 60, 20}, kHorseRed = {222, 40, 36}, kHorseBlack = {26, 24, 24}, kHorseCream = {250, 236, 200};
// the rocking horse: a round wooden body with spots, stick legs, a big head with a red bridle, black ears and
// mane, a tail tuft, two long red rockers (curved: the middle lowest)
void rockingHorse(Mesh& m)
{
	m.cylinder(v(0, 150, -95), v(0, 150, 95), 46, 46, kHorseBody, 16);
	m.cylinder(v(0, 150, 95), v(0, 150, 101), 46, 40, kHorseCream, 16);
	m.cylinder(v(0, 150, -95), v(0, 150, -101), 46, 40, kHorseCream, 16);
	const float spots[][3] = {{30, 175, 40}, {-34, 160, -30}, {20, 120, -60}, {-26, 185, 60}, {40, 140, -10}, {-40, 130, 20}};
	for (int k = 0; k < 6; k++)
		m.sphere(v(spots[k][0], spots[k][1], spots[k][2]), 12, kHorseSpot, 8, 4);
	for (int sx = -1; sx <= 1; sx += 2)
		for (int sz = -1; sz <= 1; sz += 2)
			m.cylinder(v(26.0f * sx, 130, 70.0f * sz), v(40.0f * sx, 28, 92.0f * sz), 7, 6, kHorseBlack, 8);
	for (int sx = -1; sx <= 1; sx += 2) { // the rockers: an arc each, lowest in the middle
		std::vector<V> c;
		std::vector<float> r;
		for (int k = 0; k <= 10; k++) {
			const float t = k / 10.0f * 2 - 1;
			c.push_back(v(40.0f * sx, 14 + 34 * t * t, 170 * t)), r.push_back(9);
		}
		m.tube(c, r, kHorseRed, 8);
	}
	m.cylinder(v(-40, 24, 0), v(40, 24, 0), 5, 5, kHorseRed, 6);
	m.cylinder(v(0, 175, 90), v(0, 250, 128), 20, 18, kHorseBody, 12); // the neck
	m.cylinder(v(0, 250, 120), v(0, 236, 196), 30, 22, kHorseBody, 14); // the head
	m.sphere(v(0, 236, 196), 22, kHorseCream, 10, 6);                   // the muzzle
	for (int s = -1; s <= 1; s += 2) {
		m.sphere(v(17.0f * s, 262, 160), 9, kHorseCream, 8, 5);
		m.sphere(v(20.0f * s, 264, 166), 5, kHorseBlack, 6, 4); // eyes
		m.cylinder(v(12.0f * s, 276, 130), v(16.0f * s, 318, 124), 7, 2, kHorseBlack, 8); // ears
	}
	m.torus(0, 0, 0, kHorseRed, 4, 4); // (nothing: torus is along x; the bridle below)
	m.cylinder(v(-31, 240, 168), v(31, 240, 168), 4, 4, kHorseRed, 6);
	m.cylinder(v(-28, 250, 140), v(28, 250, 140), 4, 4, kHorseRed, 6);
	for (int k = 0; k < 5; k++) // the mane, black tufts down the neck
		m.cylinder(v(0, 270 - k * 18.0f, 112 - k * 6.0f), v(0, 292 - k * 18.0f, 100 - k * 6.0f), 7, 1, kHorseBlack, 6);
	for (int k = -2; k <= 2; k++) // the tail
		m.cylinder(v(0, 165, -100), v(k * 10.0f, 215, -136), 5, 1, kHorseBlack, 6);
}
const Rgb kJackBox[4] = {{220, 40, 50}, {60, 120, 220}, {250, 200, 50}, {60, 170, 90}}, kJackSpring = {50, 50, 56}, kJackFace = {250, 245, 235},
          kJackNose = {230, 30, 40}, kJackHat = {200, 30, 60}, kJackRuff = {250, 250, 250};
// the box: four coloured sides with a gold rim, the lid open behind it
void jackBox(Mesh& m)
{
	const float s = 70, h = 130;
	const V c[8] = {v(-s, 0, -s), v(s, 0, -s), v(s, 0, s), v(-s, 0, s), v(-s, h, -s), v(s, h, -s), v(s, h, s), v(-s, h, s)};
	m.quad(c[3], c[2], c[6], c[7], kJackBox[0]);
	m.quad(c[1], c[0], c[4], c[5], kJackBox[1]);
	m.quad(c[2], c[1], c[5], c[6], kJackBox[2]);
	m.quad(c[0], c[3], c[7], c[4], kJackBox[3]);
	m.quad(c[0], c[1], c[2], c[3], kJackSpring);
	for (int k = 0; k < 4; k++) // a gold rim round the top, a star on each side
		m.cylinder(c[4 + k], c[4 + (k + 1) % 4], 6, 6, kSoldierGold, 6);
	m.quad(v(-s, h, -s), v(s, h, -s), v(s, h + 120, -s - 50), v(-s, h + 120, -s - 50), kJackBox[0]); // the lid
	m.quad(v(s, h, -s), v(-s, h, -s), v(-s, h + 120, -s - 50), v(s, h + 120, -s - 50), kJackBox[1]);
	for (int k = 0; k < 4; k++) {
		const float a = k * kPi / 2;
		const V n = v(sinf(a), 0, cosf(a)), mid = add(v(0, h * 0.5f, 0), mul(n, s + 1));
		m.sphere(mid, 16, kSoldierGold, 8, 4);
	}
}
// the spring: a coil from 0 up to 100 (drawn stretched or squashed)
void jackSpring(Mesh& m)
{
	std::vector<V> c;
	std::vector<float> r;
	for (int k = 0; k <= 72; k++) {
		const float a = k / 72.0f * 6 * 2 * kPi;
		c.push_back(v(28 * cosf(a), k / 72.0f * 100, 28 * sinf(a))), r.push_back(5);
	}
	m.tube(c, r, kJackSpring, 6, false);
}
// the clown's head: a white face, a red nose, a grin, a ruff round his neck, a pointed hat with a bobble
void jackHead(Mesh& m)
{
	for (int k = 0; k < 10; k++) {
		const float a = k / 10.0f * 2 * kPi;
		m.sphere(v(34 * cosf(a), 6, 34 * sinf(a)), 16, k % 2 ? kJackRuff : kJackBox[2], 8, 4);
	}
	m.sphere(v(0, 50, 0), 40, kJackFace, 12, 8);
	m.sphere(v(0, 50, 40), 10, kJackNose, 8, 5);
	for (int s = -1; s <= 1; s += 2) {
		m.sphere(v(14.0f * s, 64, 33), 6, kSoldierBlack, 6, 4);
		m.sphere(v(26.0f * s, 44, 28), 8, kSoldierCheek, 6, 4);
	}
	m.cylinder(v(-16, 34, 34), v(0, 30, 38), 3, 3, kJackNose, 6);
	m.cylinder(v(0, 30, 38), v(16, 34, 34), 3, 3, kJackNose, 6);
	m.cylinder(v(0, 80, 0), v(6, 150, -8), 34, 2, kJackHat, 12);
	m.sphere(v(6, 152, -8), 10, kJackRuff, 8, 5);
}
// a 3x4 frame: rotate by yaw about y, then `pitch` about the toy's own x, round `pivot` (its own frame), set at `at`
void toyFrame(float out[3][4], V at, float yaw, float pitch = 0, V pivot = v(0, 0, 0), float roll = 0, V scale = v(1, 1, 1))
{
	const float cy = cosf(yaw), sy = sinf(yaw), cp = cosf(pitch), sp = sinf(pitch), cr = cosf(roll), sr = sinf(roll);
	// local: scale, then pitch (about x), then roll (about z), round the pivot; then yaw; then move
	float R[3][3] = {{1, 0, 0}, {0, cp, -sp}, {0, sp, cp}};
	const float Z[3][3] = {{cr, -sr, 0}, {sr, cr, 0}, {0, 0, 1}};
	float T[3][3];
	for (int i = 0; i < 3; i++)
		for (int j = 0; j < 3; j++)
			T[i][j] = Z[i][0] * R[0][j] + Z[i][1] * R[1][j] + Z[i][2] * R[2][j];
	const float Y[3][3] = {{cy, 0, sy}, {0, 1, 0}, {-sy, 0, cy}};
	float M[3][3];
	for (int i = 0; i < 3; i++)
		for (int j = 0; j < 3; j++)
			M[i][j] = Y[i][0] * T[0][j] + Y[i][1] * T[1][j] + Y[i][2] * T[2][j];
	const float sc[3] = {scale.x, scale.y, scale.z};
	const float pv[3] = {pivot.x, pivot.y, pivot.z};
	for (int i = 0; i < 3; i++) {
		float off = 0;
		for (int j = 0; j < 3; j++) {
			out[i][j] = M[i][j] * sc[j];
			off -= M[i][j] * pv[j];
		}
		// the pivot back where it was (yawed): p' = Y*pv + M*(p - pv)
		const float ypv = Y[i][0] * pv[0] + Y[i][1] * pv[1] + Y[i][2] * pv[2];
		out[i][3] = (i == 0 ? at.x : i == 1 ? at.y : at.z) + ypv + off;
	}
}

// ---- the snowmobile (episode 3's race): drawn over the surfing Blooper the level names "Snowmobile", and under
// Mario while he rides it. Its own frame: x right, y up, z forward (the seat at 0, Mario on it).
const Rgb kSledRed = {214, 30, 34}, kSledDark = {120, 14, 18}, kSledSeat = {50, 56, 90}, kSledSilver = {200, 205, 215}, kSledTire = {40, 40, 44},
          kSledRim = {250, 206, 30}, kSledWhite = {250, 250, 250}, kSledBlack = {26, 26, 30};
void sledBox(Mesh& m, V c, V h, Rgb col)
{
	const V p[8] = {v(c.x - h.x, c.y - h.y, c.z - h.z), v(c.x + h.x, c.y - h.y, c.z - h.z), v(c.x + h.x, c.y - h.y, c.z + h.z), v(c.x - h.x, c.y - h.y, c.z + h.z),
	                v(c.x - h.x, c.y + h.y, c.z - h.z), v(c.x + h.x, c.y + h.y, c.z - h.z), v(c.x + h.x, c.y + h.y, c.z + h.z), v(c.x - h.x, c.y + h.y, c.z + h.z)};
	m.quad(p[3], p[2], p[6], p[7], col), m.quad(p[1], p[0], p[4], p[5], col), m.quad(p[2], p[1], p[5], p[6], col);
	m.quad(p[0], p[3], p[7], p[4], col), m.quad(p[7], p[6], p[5], p[4], col), m.quad(p[0], p[1], p[2], p[3], col);
}
void snowmobile(Mesh& m)
{
	// the hull: a wide low tub, its nose rising and narrowing forward, two swept fins at the front and two at the back
	const float zs[] = {-110, -60, 0, 50, 95, 130, 150};
	const float hw[] = {58, 62, 60, 56, 46, 32, 18}, lo[] = {-30, -34, -34, -30, -22, -8, 4}, hi[] = {6, 4, -2, 18, 34, 36, 26};
	for (int i = 0; i + 1 < 7; i++) {
		const V a0 = v(-hw[i], lo[i], zs[i]), a1 = v(hw[i], lo[i], zs[i]), a2 = v(hw[i], hi[i], zs[i]), a3 = v(-hw[i], hi[i], zs[i]);
		const V b0 = v(-hw[i + 1], lo[i + 1], zs[i + 1]), b1 = v(hw[i + 1], lo[i + 1], zs[i + 1]), b2 = v(hw[i + 1], hi[i + 1], zs[i + 1]), b3 = v(-hw[i + 1], hi[i + 1], zs[i + 1]);
		m.quad(a3, a2, b2, b3, kSledRed);                       // top
		m.quad(a1, a0, b0, b1, kSledDark);                      // under
		m.quad(a2, a1, b1, b2, kSledRed), m.quad(a0, a3, b3, b0, kSledRed); // sides
	}
	m.quad(v(-hw[0], lo[0], zs[0]), v(-hw[0], hi[0], zs[0]), v(hw[0], hi[0], zs[0]), v(hw[0], lo[0], zs[0]), kSledDark);
	m.quad(v(hw[6], lo[6], zs[6]), v(hw[6], hi[6], zs[6]), v(-hw[6], hi[6], zs[6]), v(-hw[6], lo[6], zs[6]), kSledRed);
	// the white stripe and the round white badge on the nose, a black slot each side, the headlight
	m.quad(v(-8, 35.5f, 95), v(8, 35.5f, 95), v(6, 36.5f, 130), v(-6, 36.5f, 130), kSledWhite);
	m.sphere(v(0, 22, 146), 12, kSledWhite, 10, 6);
	for (int s = -1; s <= 1; s += 2) {
		m.quad(v(30.0f * s, 24, 96), v(40.0f * s, 20, 98), v(30.0f * s, 22, 120), v(22.0f * s, 26, 118), kSledBlack);
		// front fins: swept up and out
		m.tri(v(42.0f * s, 30, 80), v(54.0f * s, 34, 40), v(70.0f * s, 86, 30), kSledRed);
		m.tri(v(42.0f * s, 30, 80), v(70.0f * s, 86, 30), v(54.0f * s, 34, 40), kSledDark);
		// back fins
		m.tri(v(50.0f * s, 4, -60), v(56.0f * s, 6, -105), v(74.0f * s, 64, -112), kSledRed);
		m.tri(v(50.0f * s, 4, -60), v(74.0f * s, 64, -112), v(56.0f * s, 6, -105), kSledDark);
	}
	m.sphere(v(0, 30, 120), 9, kSledWhite, 8, 5); // the headlight
	// the seat, dark blue, and its back
	sledBox(m, v(0, 10, -40), v(36, 8, 46), kSledSeat);
	sledBox(m, v(0, 30, -86), v(34, 22, 8), kSledSeat);
	// the steering wheel on its column
	m.cylinder(v(0, 18, 46), v(0, 50, 34), 4, 4, kSledBlack, 6);
	{
		std::vector<V> c;
		std::vector<float> r;
		for (int k = 0; k <= 16; k++) {
			const float a = k / 16.0f * 2 * kPi;
			c.push_back(v(20 * cosf(a), 52 + 20 * sinf(a) * 0.5f, 32 - 20 * sinf(a) * 0.86f)), r.push_back(3.2f);
		}
		m.tube(c, r, kSledBlack, 6, false);
	}
	// the front skis on gold sprung legs: long, flat, turned up at the front, a silver plate on each
	for (int s = -1; s <= 1; s += 2) {
		const float x = 66.0f * s;
		m.cylinder(v(40.0f * s, -20, 90), v(x, -50, 104), 5, 5, kSledSilver, 6);
		m.cylinder(v(x, -50, 104), v(x, -66, 104), 7, 7, kSledRim, 8);
		sledBox(m, v(x, -70, 100), v(14, 3, 64), kSledRed);
		m.quad(v(x - 14, -67, 164), v(x + 14, -67, 164), v(x + 14, -52, 182), v(x - 14, -52, 182), kSledRed);
		m.quad(v(x + 14, -73, 164), v(x - 14, -73, 164), v(x - 14, -58, 182), v(x + 14, -58, 182), kSledDark);
		sledBox(m, v(x, -66.5f, 100), v(9, 1, 30), kSledSilver);
	}
	// the track at the back: a dark belt with two big tyres each side, yellow hubs
	sledBox(m, v(0, -50, -70), v(40, 14, 60), kSledTire);
	for (int s = -1; s <= 1; s += 2)
		for (int k = 0; k < 2; k++) {
			const float z = -40 - k * 62.0f, x = 66.0f * s;
			m.cylinder(v(x - 14, -46, z), v(x + 14, -46, z), 28, 28, kSledTire, 14);
			m.cylinder(v(x + 14.5f * s, -46, z), v(x + 15.5f * s, -46, z), 15, 15, kSledRim, 10);
		}
}
// a race gate: two striped poles and a banner across, the next one's banner lit
// The race's gates, Christmassy (Allebale, Dec 17): candy-cane poles with a holly wreath, a red bow and a gold star on
// top; between them (900 wide, drawn unscaled) a fir garland with coloured lights on a red ribbon, or on a glowing
// gold one at the gate to go through next
void ellipsoid(Mesh& m, V c, float rx, float ry, float rz, Rgb col, int seg, int rings);
const Rgb kGateFir = {34, 110, 52}, kGateFirDark = {22, 80, 40}, kGateBerry = {210, 28, 36}, kGateGold = {250, 206, 40};
void raceGatePole(Mesh& m)
{
	for (int k = 0; k < 16; k++) // candy-cane stripes
		m.cylinder(v(0, k * 25.0f, 0), v(0, k * 25.0f + 25, 0), 16, 16, k % 2 ? kSledWhite : kSledRed, 10);
	m.sphere(v(0, 404, 0), 20, kGateGold, 10, 6);
	for (int k = 0; k < 12; k++) { // a holly wreath round it under the top
		const float a = k * kPi / 6;
		m.sphere(v(cosf(a) * 30, 330 + (k % 2) * 6.0f, sinf(a) * 30), 15, k % 3 ? kGateFir : kGateFirDark, 8, 5);
	}
	for (int k = 0; k < 4; k++)
		m.sphere(v(cosf(k * 1.7f) * 40, 336, sinf(k * 1.7f) * 40), 6, kGateBerry, 6, 4);
	for (int s = -1; s <= 1; s += 2) { // a red bow on its front and back, tails hanging
		ellipsoid(m, v(s * 18.0f, 310, 42), 18, 11, 7, kGateBerry, 8, 5);
		ellipsoid(m, v(s * 18.0f, 310, -42), 18, 11, 7, kGateBerry, 8, 5);
		m.cylinder(v(s * 4.0f, 305, 44), v(s * 14.0f, 262, 46), 5, 4, kGateBerry, 5);
	}
	m.sphere(v(0, 310, 44), 7, kGateBerry, 6, 4), m.sphere(v(0, 310, -44), 7, kGateBerry, 6, 4);
	const float t[3][4] = {{0.75f, 0, 0, 0}, {0, 0.75f, 0, 470}, {0, 0, 0.75f, 0}}; // the star, facing along the course
	m.xf = t, christmasStar(m, false), m.xf = 0;
}
static void raceGarland(Mesh& m, bool lit)
{
	const float y0 = 345, y1 = 395;
	const Rgb band = lit ? kGateGold : kGateBerry;
	for (int sd = -1; sd <= 1; sd += 2) // the ribbon behind it, both sides
		m.quad(v(-430, y0, sd * 3.0f), v(430, y0, sd * 3.0f), v(430, y1, sd * 3.0f), v(-430, y1, sd * 3.0f), band),
		    m.quad(v(430, y0, sd * 3.0f), v(-430, y0, sd * 3.0f), v(-430, y1, sd * 3.0f), v(430, y1, sd * 3.0f), band);
	std::vector<V> c;
	std::vector<float> r;
	for (int i = 0; i <= 18; i++) // the fir garland along its top
		c.push_back(v(-440 + i * 880 / 18.0f, 400, 0)), r.push_back(i % 2 ? 22.0f : 26.0f);
	m.tube(c, r, kGateFir, 10);
	for (int i = 0; i < 30; i++) // tufts
		m.sphere(v(-430 + i * 29.6f, 402 + (i % 3) * 5.0f, (i % 2 ? 14.0f : -14.0f)), 13, i % 2 ? kGateFirDark : kGateFir, 6, 4);
	static const Rgb kBulb[4] = {{230, 40, 40}, {250, 200, 40}, {50, 110, 230}, {40, 190, 80}};
	for (int i = 0; i < 15; i++) { // lights hanging under it, front and back (all bright at the next gate)
		const float x = -420 + i * 60.0f;
		const Rgb c2 = lit ? Rgb{255, 250, 200} : kBulb[i % 4];
		for (int sd = -1; sd <= 1; sd += 2)
			ellipsoid(m, v(x, 368, sd * 14.0f), lit ? 10.0f : 8, lit ? 14.0f : 11, lit ? 10.0f : 8, c2, 6, 4);
	}
	for (int k = -1; k <= 1; k++) // three bows on it
		for (int sd = -1; sd <= 1; sd += 2) {
			ellipsoid(m, v(k * 300 + sd * 20.0f, 405, 26), 22, 13, 8, kGateBerry, 8, 5);
			ellipsoid(m, v(k * 300 + sd * 20.0f, 405, -26), 22, 13, 8, kGateBerry, 8, 5);
		}
}
void raceBanner(Mesh& m) { raceGarland(m, false); }
void raceBannerLit(Mesh& m) { raceGarland(m, true); }

// Garden gnomes (the mod's own enemies, walking and chasing as the gingerbread men do, where a level marks with
// invisible coins named "Gnome N"): a round blue tunic, a big white beard, a round nose and a tall red pointed
// hat; brown boots. Built on the gingerbread men's joints (hips, shoulders) so they walk the same, drawn round.
const float kGnomeScale = 0.48f; // drawn this size: about 140 tall with his hat, Mario 160 (Allebale)
const Rgb kGnomeHat = {206, 30, 36}, kGnomeCoat = {52, 96, 186}, kGnomeBelt = {74, 48, 30}, kGnomeSkin = {244, 196, 160},
          kGnomeBeard = {244, 244, 246}, kGnomeBoot = {96, 58, 30}, kGnomeTrousers = {58, 120, 64}, kGnomeNose = {236, 140, 130};
void gnomeBody(Mesh& m)
{
	const float headY = kShoulderY + 30;
	m.cylinder(v(0, kHipY - 12, 0), v(0, kShoulderY + 4, 0), 40, 31, kGnomeCoat, 18); // a round tunic
	m.sphere(v(0, kHipY - 6, 0), 40, kGnomeCoat, 16, 8);
	m.cylinder(v(0, kHipY + 4, 0), v(0, kHipY + 14, 0), 41, 40, kGnomeBelt, 18);    // a belt
	presentBox(m, v(0, kHipY + 9, 41), v(7, 6, 2), Rgb{226, 190, 70});
	m.sphere(v(0, headY, 0), 30, kGnomeSkin, 16, 10);                                // his face
	m.sphere(v(0, headY - 24, 14), 30, kGnomeBeard, 14, 10);                        // a big beard down his front
	m.sphere(v(0, headY - 50, 18), 21, kGnomeBeard, 12, 8);
	m.sphere(v(0, headY - 4, 30), 9, kGnomeNose, 10, 6);                             // a round nose
	for (int s = -1; s <= 1; s += 2) {
		m.sphere(v(10.0f * s, headY + 7, 26), 3.4f, kCoal, 8, 5);                     // small eyes
		m.sphere(v(9.0f * s, headY - 9, 29), 6, kGnomeBeard, 8, 5);                   // moustache
	}
	m.cylinder(v(0, headY + 10, 0), v(0, headY + 18, 0), 32, 32, kGnomeHat, 18);  // the hat's brim
	std::vector<V> c;                                                                // its tall point, leaning back
	std::vector<float> r;
	for (int i = 0; i <= 10; i++) {
		const float t = i / 10.0f;
		c.push_back(v(0, headY + 16 + 95 * t, -18 * t * t));
		r.push_back(31 * (1 - t) + 1.5f);
	}
	m.tube(c, r, kGnomeHat, 16);
}
void gnomeArm(Mesh& m, int side)
{
	V hand = v(26.0f * side, -44, 6);
	m.cylinder(v(0, 0, 0), hand, 13, 11, kGnomeCoat, 12);
	m.sphere(v(0, 0, 0), 13, kGnomeCoat, 10, 6);
	m.sphere(hand, 11, kGnomeSkin, 10, 6);
}
void gnomeLeg(Mesh& m, int side)
{
	V foot = v(6.0f * side, -kHipY + 16, 0);
	m.cylinder(v(0, 0, 0), mul(foot, 0.75f), 14, 13, kGnomeTrousers, 12);
	m.cylinder(mul(foot, 0.7f), foot, 15, 15, kGnomeBoot, 12);
	m.sphere(add(foot, v(0, -2, 8)), 15, kGnomeBoot, 12, 8);
}

// Rudolph's antlers, ears and nose. Made in Yoshi's model's own rest pose (yoshi_model.bmd: x his left,
// y up, z forward; feet at 0, the top of his head at about 168, the tip of his snout at z 63, its nose
// point null_nose at 0 144 56), then put into his head joint's frame ("jnt_head", at 0 101 0 at rest:
// its x forward, y down, z his left), so they move with his head as the game poses it.
const Rgb kAntler = {150, 108, 66}, kAntlerTip = {204, 170, 120}, kNose = {236, 26, 30}, kEar = {122, 78, 46},
          kEarIn = {214, 168, 132};
const V kHeadAt = {-0.0000316f, 101.3156f, -0.0088f};
const V kHeadX = {-0.0000959f, -0.0185984f, 0.9998270f}, kHeadY = {0.0000018f, -0.9998270f, -0.0185984f},
        kHeadZ = {1.0f, 0.0f, 0.0000959f};
const V kNoseAt = {0, 143, 61}; // the red nose's middle, on the tip of his snout
V restToHead(V p)
{
	V rel = sub(p, kHeadAt);
	return v(dot(rel, kHeadX), dot(rel, kHeadY), dot(rel, kHeadZ));
}
void intoHead(Mesh& m)
{
	for (size_t i = 0; i < m.corners.size(); i++) {
		V q = restToHead(v(m.corners[i].x, m.corners[i].y, m.corners[i].z));
		m.corners[i].x = q.x, m.corners[i].y = q.y, m.corners[i].z = q.z;
	}
}
void antler(Mesh& m, float s)
{
	// a beam from the top of his head behind the eyes, up, out and a little back, three tines forward
	std::vector<V> c;
	std::vector<float> r;
	const int n = 8;
	for (int i = 0; i <= n; i++) {
		float t = (float)i / n;
		c.push_back(v(s * (13 + 30 * t), 158 + 58 * t - 6 * t * t, -4 - 16 * t + 8 * t * t));
		r.push_back(4.6f * (1 - t) + 1.8f * t);
	}
	m.tube(c, r, kAntler, 10);
	const float at[3] = {0.3f, 0.58f, 0.85f}, len[3] = {20, 18, 13};
	for (int k = 0; k < 3; k++) {
		int i  = (int)(at[k] * n + 0.5f);
		V root = c[i];
		V tip  = add(root, v(s * len[k] * 0.15f, len[k] * 0.65f, len[k] * 0.75f));
		m.cylinder(root, tip, r[i] * 0.75f, 1.2f, k == 2 ? kAntlerTip : kAntler, 8);
	}
}
void ear(Mesh& m, float s)
{
	// a leaf-shaped ear out from the side of his head, below the antler (the head is about 20 wide there)
	std::vector<V> c;
	std::vector<float> r;
	for (int i = 0; i <= 5; i++) {
		float t = i / 5.0f;
		c.push_back(v(s * (16 + 19 * t), 148 + 5 * t, 1 - 7 * t)); // its root sunk into the side of his head
		r.push_back(6.5f * sinf(kPi * (0.15f + 0.85f * t)) + 0.6f);
	}
	m.tube(c, r, kEar, 10);
}
void rudolphAntlers(Mesh& m)
{
	m.light = norm(v(0.2f, 0.9f, 0.4f));
	antler(m, 1);
	antler(m, -1);
	ear(m, 1);
	ear(m, -1);
	intoHead(m);
}
void rudolphNose(Mesh& m)
{
	m.light = norm(v(0.2f, 0.9f, 0.4f));
	m.sphere(kNoseAt, 13, kNose, 16, 10);
	intoHead(m);
}
// A little snow fallen on top of his nose (the "rudolph_nose_snow" option; Allebale asked for less): a
// small, thin patch on its very top, its edge ragged, a touch blue at the edge, and two small clumps
void rudolphNoseSnow(Mesh& m)
{
	m.light = norm(v(0.2f, 0.9f, 0.4f));
	const int seg = 28, rings = 6;
	const Rgb snow = {246, 248, 255}, shade = {214, 224, 240};
	std::vector<std::vector<V> > ring(rings + 1);
	for (int i = 0; i <= rings; i++)
		for (int k = 0; k < seg; k++) {
			float az   = 2 * kPi * k / seg;
			// the edge comes down further at the back and the sides than at the front, and wavers
			float edge = 0.98f + 0.10f * cosf(az) + 0.06f * sinf(3 * az + 1.3f) + 0.04f * sinf(7 * az);
			float t    = (float)i / rings;                      // 0 the top, 1 the edge
			float el   = kPi / 2 - t * (kPi / 2 - edge);        // elevation over the nose's middle
			float lump = 0.5f + 0.35f * (1 - t) * (0.6f + 0.4f * sinf(5 * az + 2 * i)); // thickest on top
			float r    = 13.4f + lump * (1 - t * 0.8f);
			ring[i].push_back(add(kNoseAt, v(r * cosf(el) * sinf(az), r * sinf(el), r * cosf(el) * cosf(az))));
		}
	for (int i = 0; i < rings; i++)
		for (int k = 0; k < seg; k++) {
			int k2 = (k + 1) % seg;
			m.quad(ring[i][k], ring[i + 1][k], ring[i + 1][k2], ring[i][k2], i == rings - 1 ? shade : snow);
		}
	for (int k = 0; k < 2; k++) { // clumps
		float az = 0.8f + 2.6f * k, el = 1.3f + 0.1f * k;
		V at = add(kNoseAt, v(13.9f * cosf(el) * sinf(az), 13.9f * sinf(el), 13.9f * cosf(el) * cosf(az)));
		m.sphere(at, 1.2f + 0.4f * k, snow, 8, 5);
	}
	intoHead(m);
}

// ---------------------------------------------------------------- Santa Mario and Christmas FLUDD
// Made in the models' own rest poses (mario.szs: bmd/ma_mdl1.bmd, Mario standing with his arms out, feet at
// 0, x his left, y up, z forward; watergun2/body/wg_mdl1.bmd, FLUDD), then carried into the frame of the
// joint each hangs on, as the game poses it. A joint's rest frame: where it is, and its x, y, z axes.
struct RestFrame {
	V at, x, y, z;
};
// His face, cap and moustache hang on "M_head" (a child of jnt_head, at rest in the same place), which the game
// turns on its own as he looks about: what goes on his face goes there too
const char kFaceJoint[] = "M_head";
const RestFrame kMarioHead  = {{0, 97, -3.004f}, {-0.0001f, 0.0002f, 1}, {0, -1, 0.0002f}, {1, 0, 0.0001f}};
const RestFrame kMarioWaist = {{0, 58, 0}, {0.0001f, -1, 0}, {0.0001f, 0, -1}, {1, 0.0001f, 0.0001f}};
const RestFrame kMarioArmR  = {{-29.425f, 80.107f, -5.553f}, {-0.9675f, 0, 0.253f}, {-0.253f, 0.0002f, -0.9675f}, {0, -1, -0.0002f}};
const RestFrame kMarioArmL  = {{29.426f, 80.107f, -5.548f}, {0.9675f, 0.0001f, 0.253f}, {0.253f, 0.0001f, -0.9675f}, {-0.0001f, 1, 0.0001f}};
const RestFrame kMarioLegR  = {{-11.277f, 29.19f, -1.52f}, {0.0001f, -0.9973f, -0.0733f}, {0.0001f, 0.0733f, -0.9973f}, {1, 0.0001f, 0.0001f}};
const RestFrame kMarioLegL  = {{11.283f, 29.192f, -1.518f}, {0.0001f, -0.9973f, -0.0733f}, {0.0001f, 0.0733f, -0.9973f}, {1, 0.0001f, 0.0001f}};
const RestFrame kFluddMain  = {{0, 0, 0}, {0.0002f, -1, 0}, {1, 0.0002f, -0.0001f}, {0.0001f, 0, 1}};
void intoFrame(Mesh& m, const RestFrame& f)
{
	for (size_t i = 0; i < m.corners.size(); i++) {
		V rel = sub(v(m.corners[i].x, m.corners[i].y, m.corners[i].z), f.at);
		m.corners[i].x = dot(rel, f.x), m.corners[i].y = dot(rel, f.y), m.corners[i].z = dot(rel, f.z);
	}
}
const Rgb kSanta = {196, 22, 32}, kFur = {248, 248, 250}, kBelt = {26, 24, 28}, kGold = {232, 184, 60},
          kHolly = {30, 120, 52};
// Santa (the mod's own friendly NPC, standing where a level puts an invisible coin named "Santa"): a round red coat
// trimmed in white fur, a belt, boots, a white beard and a hat. Built in his own frame, x to his right, y up, z
// forward, his feet at the origin; his arms apart, each hanging from its shoulder, so he can wave.
static void presentBox(Mesh& m, V c, V h, Rgb col);
const Rgb kSantaSkin = {242, 200, 168}, kSantaBoot = {34, 28, 30}, kSantaCheek = {236, 128, 124};
const float kSantaShoulderX = 40, kSantaShoulderY = 140, kSantaHeadY = 178;
void santaBody(Mesh& m)
{
	for (int s = -1; s <= 1; s += 2) { // boots
		m.cylinder(v(17.0f * s, 0, 0), v(17.0f * s, 36, 0), 13, 13, kSantaBoot, 12);
		m.sphere(v(17.0f * s, 8, 8), 13, kSantaBoot, 12, 8);
	}
	m.cylinder(v(0, 30, 0), v(0, 44, 0), 44, 44, kFur, 20);    // the coat's furry hem
	m.cylinder(v(0, 44, 0), v(0, 150, 0), 42, 34, kSanta, 20); // the coat
	m.sphere(v(0, 92, 4), 46, kSanta, 20, 12);                 // a round belly
	m.cylinder(v(0, 86, 4), v(0, 99, 4), 50, 50, kBelt, 24);   // the belt and its buckle
	presentBox(m, v(0, 92.5f, 54), v(10, 8, 2), kGold);
	presentBox(m, v(0, 92.5f, 55), v(5, 4, 2), kBelt);
	for (int i = 0; i < 2; i++)                                // fur down his front, under and over the belt
		m.cylinder(v(0, i ? 100.0f : 46.0f, i ? 48.0f : 44.0f), v(0, i ? 146.0f : 86.0f, i ? 36.0f : 49.0f), 6, 6, kFur, 8);
	m.cylinder(v(0, 146, 0), v(0, 156, 0), 36, 30, kFur, 20); // fur round his collar
	const float hy = kSantaHeadY;
	m.sphere(v(0, hy, 0), 27, kSantaSkin, 18, 12);            // his head
	m.sphere(v(0, hy - 18, 9), 25, kFur, 16, 10);             // a big white beard
	m.sphere(v(0, hy - 34, 7), 18, kFur, 12, 8);
	for (int s = -1; s <= 1; s += 2) {
		m.sphere(v(8.0f * s, hy - 5, 24), 8, kFur, 10, 6);      // a moustache
		m.sphere(v(9.0f * s, hy + 6, 23), 3.2f, kCoal, 8, 5);   // eyes
		m.sphere(v(15.0f * s, hy - 1, 20), 5, kSantaCheek, 8, 5); // rosy cheeks
		m.cylinder(v(14.0f * s, hy + 13, 22), v(4.0f * s, hy + 14, 25), 2, 2, kFur, 6); // white eyebrows
	}
	m.sphere(v(0, hy + 1, 27), 5.5f, kSantaCheek, 10, 6);     // his nose
	m.cylinder(v(0, hy + 14, 0), v(0, hy + 24, 0), 30, 30, kFur, 18); // the hat's fur band
	std::vector<V> c;                                         // the hat, drooping back
	std::vector<float> r;
	for (int i = 0; i <= 8; i++) {
		const float t = i / 8.0f;
		c.push_back(v(0, hy + 23 + 46 * t - 14 * t * t, -26 * t * t));
		r.push_back(27 * (1 - t) + 3);
	}
	m.tube(c, r, kSanta, 16);
	m.sphere(c.back(), 9, kFur, 10, 6);                       // its bobble
}
// an arm from its shoulder (at the origin), down to a white-gloved hand: side -1 left, +1 right
// The reindeer by Santa's stable (the mod's own friendly NPCs, standing where a level puts NPCs named
// "Reindeer <name>"): a deer's barrel of a body on slim legs with dark hooves, a pale ruff under the neck and a
// white rump, and a head of its own (it turns, looks about and grazes) with branching antlers; a short white
// tail that flicks. Their own frame: x right, y up, z the way they look; the ground at y 0.
const Rgb kDeerFur = {128, 92, 62}, kDeerLeg = {78, 58, 42}, kDeerHoof = {40, 32, 28},
          kDeerPale = {226, 212, 188}, kDeerMuzzle = {150, 116, 86}, kDeerNose = {38, 30, 28}, kDeerEye = {18, 14, 12},
          kDeerAntler = {196, 170, 128}, kDeerRuff = {206, 186, 156}, kDeerEar = {110, 80, 56};
// a ball stretched to radii (rx, ry, rz)
void ellipsoid(Mesh& m, V c, float rx, float ry, float rz, Rgb col, int seg = 14, int rings = 9)
{
	seg = m.more(seg), rings = m.more(rings);
	for (int i = 0; i < rings; i++) {
		float a0 = kPi * i / rings - kPi / 2, a1 = kPi * (i + 1) / rings - kPi / 2;
		for (int k = 0; k < seg; k++) {
			float b0 = 2 * kPi * k / seg, b1 = 2 * kPi * (k + 1) / seg;
			V p00 = add(c, v(cosf(a0) * cosf(b0) * rx, sinf(a0) * ry, cosf(a0) * sinf(b0) * rz));
			V p01 = add(c, v(cosf(a0) * cosf(b1) * rx, sinf(a0) * ry, cosf(a0) * sinf(b1) * rz));
			V p10 = add(c, v(cosf(a1) * cosf(b0) * rx, sinf(a1) * ry, cosf(a1) * sinf(b0) * rz));
			V p11 = add(c, v(cosf(a1) * cosf(b1) * rx, sinf(a1) * ry, cosf(a1) * sinf(b1) * rz));
			m.quad(p00, p10, p11, p01, col);
		}
	}
}
const float kDeerShoulderY = 340, kDeerShoulderZ = 150, kDeerNeckY = 130, kDeerNeckZ = 105, kDeerTailY = 335, kDeerTailZ = -232;
// a leg on its own about its hip (0 0 0), for the reindeer pulling the sled (their legs run): front or hind
const float kDeerFrontHipY = 290, kDeerHindHipY = 300, kDeerHipZ = 150, kDeerHipX = 48;
void deerLeg(Mesh& m, bool front);
void deerLegFront(Mesh& m) { deerLeg(m, true); }
void deerLegHind(Mesh& m) { deerLeg(m, false); }
void deerBodyLegs(Mesh& m, bool legs);
void deerBody(Mesh& m) { deerBodyLegs(m, true); }
void deerBodyBare(Mesh& m) { deerBodyLegs(m, false); }
void deerBodyLegs(Mesh& m, bool legs)
{
	ellipsoid(m, v(0, 305, 0), 92, 100, 205, kDeerFur, 18, 11);      // the barrel
	ellipsoid(m, v(0, 318, 130), 90, 112, 105, kDeerFur, 16, 10);    // the chest, deep
	ellipsoid(m, v(0, 312, -140), 88, 102, 95, kDeerFur, 16, 10);    // the haunches
	ellipsoid(m, v(0, 268, 20), 70, 52, 170, kDeerPale, 14, 8);      // a paler belly
	ellipsoid(m, v(0, 318, -205), 62, 78, 38, kDeerPale, 12, 8);     // the white rump
	std::vector<V> c;
	std::vector<float> r;
	// legs: a thick upper leg, a slim shank, a knobbly joint, a hoof split in two
	for (int k = 0; k < 4 && legs; k++) {
		const float sx = (k & 1) ? 1.0f : -1.0f, front = k < 2 ? 1.0f : 0.0f;
		const float x = 48 * sx, z = front ? 150.0f : -150.0f;
		c.clear(), r.clear();
		if (front) {
			c.push_back(v(x, 290, z - 5)), r.push_back(38);
			c.push_back(v(x, 200, z + 5)), r.push_back(26);
			c.push_back(v(x * 0.95f, 140, z + 8)), r.push_back(17);
			c.push_back(v(x * 0.95f, 125, z + 8)), r.push_back(19);  // the knee
			c.push_back(v(x * 0.92f, 60, z + 6)), r.push_back(12);
			c.push_back(v(x * 0.92f, 26, z + 12)), r.push_back(13);
		}
		else {
			c.push_back(v(x, 300, z + 10)), r.push_back(48);
			c.push_back(v(x, 220, z - 20)), r.push_back(32);
			c.push_back(v(x * 0.95f, 160, z - 45)), r.push_back(17);
			c.push_back(v(x * 0.95f, 145, z - 48)), r.push_back(18);  // the hock
			c.push_back(v(x * 0.92f, 70, z - 22)), r.push_back(12);
			c.push_back(v(x * 0.92f, 26, z - 10)), r.push_back(13);
		}
		std::vector<V> up(c.begin(), c.begin() + 3), low(c.begin() + 2, c.end());
		std::vector<float> ru(r.begin(), r.begin() + 3), rl(r.begin() + 2, r.end());
		m.tube(up, ru, kDeerFur, 12);
		m.tube(low, rl, kDeerLeg, 10);
		const V foot = c.back();
		for (int h = -1; h <= 1; h += 2) { // the cloven hoof
			const V at = add(foot, v(h * 6.0f, 0, 6));
			m.cylinder(v(at.x, 0, at.z), v(at.x, 26, at.z - 4), 10, 8, kDeerHoof, 8);
			m.sphere(v(at.x, 4, at.z + 6), 9, kDeerHoof, 8, 5);
		}
		ellipsoid(m, add(foot, v(0, 18, -2)), 16, 14, 16, kDeerPale, 10, 6); // a pale band above the hoof
	}
}
void deerLeg(Mesh& m, bool front)
{
	// the body's leg (its right one), moved so its hip is at 0 0 0
	const float hipY = front ? kDeerFrontHipY : kDeerHindHipY, z = front ? kDeerHipZ : -kDeerHipZ;
	const float t[3][4] = {{1, 0, 0, -kDeerHipX}, {0, 1, 0, -hipY}, {0, 0, 1, -z}};
	const float (*was)[4] = m.xf;
	m.xf = t;
	std::vector<V> c;
	std::vector<float> r;
	const float x = kDeerHipX;
	if (front) {
		c.push_back(v(x, 290, z - 5)), r.push_back(38);
		c.push_back(v(x, 200, z + 5)), r.push_back(26);
		c.push_back(v(x * 0.95f, 140, z + 8)), r.push_back(17);
		c.push_back(v(x * 0.95f, 125, z + 8)), r.push_back(19);
		c.push_back(v(x * 0.92f, 60, z + 6)), r.push_back(12);
		c.push_back(v(x * 0.92f, 26, z + 12)), r.push_back(13);
	}
	else {
		c.push_back(v(x, 300, z + 10)), r.push_back(48);
		c.push_back(v(x, 220, z - 20)), r.push_back(32);
		c.push_back(v(x * 0.95f, 160, z - 45)), r.push_back(17);
		c.push_back(v(x * 0.95f, 145, z - 48)), r.push_back(18);
		c.push_back(v(x * 0.92f, 70, z - 22)), r.push_back(12);
		c.push_back(v(x * 0.92f, 26, z - 10)), r.push_back(13);
	}
	std::vector<V> up(c.begin(), c.begin() + 3), low(c.begin() + 2, c.end());
	std::vector<float> ru(r.begin(), r.begin() + 3), rl(r.begin() + 2, r.end());
	m.tube(up, ru, kDeerFur, 12);
	m.tube(low, rl, kDeerLeg, 10);
	const V foot = c.back();
	for (int h = -1; h <= 1; h += 2) {
		const V at = add(foot, v(h * 6.0f, 0, 6));
		m.cylinder(v(at.x, 0, at.z), v(at.x, 26, at.z - 4), 10, 8, kDeerHoof, 8);
		m.sphere(v(at.x, 4, at.z + 6), 9, kDeerHoof, 8, 5);
	}
	ellipsoid(m, add(foot, v(0, 18, -2)), 16, 14, 16, kDeerPale, 10, 6);
	m.xf = was;
}
// a leather strap 1 long along z (scaled where drawn), for the reindeer's harness, with a gold bell on it
void harnessStrap(Mesh& m)
{
	sledBox(m, v(0, 0, 0.5f), v(1, 1, 0.5f), Rgb{110, 30, 24});
}
// Santa's little sled at `at` (its runners' foot), looking `yaw`: a sleigh a fifth of Santa's, two reindeer a
// third of the stable's before it in harness, galloping (`running`) or standing breathing
template <class Put>
void sledPose(V at, float yaw, bool running, float gallop, Put put) // put(which, frame): 0 the sleigh, 1 a deer's body, 2 its front leg, 3 its hind leg, 4 neck, 5 head, 6 tail, 7 a strap
{
	const float kS = 0.2f, kSY = 0.15f, kD = 0.3f; // (the sleigh a little squatter than wide: Mario sits low in it)
	float m[3][4];
	const V fwd = v(sinf(yaw), 0, cosf(yaw)), right = v(cosf(yaw), 0, -sinf(yaw));
	at = add(at, mul(fwd, 560 * kS)); // (its seat under Mario)
	toyFrame(m, at, yaw, 0, v(0, 0, 0), 0, v(kS, kSY, kS)), put(0, m);
	const float t = (float)gallop;
	for (int side = -1; side <= 1; side += 2) {
		const float ph = t + (side > 0 ? 0.6f : 0.0f);
		const float bob = running ? 14 * fabsf(sinf(ph)) : 2 * sinf(ph * 0.25f);
		const V deer = add(add(at, mul(fwd, 1080 * kS + 560 * kD)), mul(right, side * 58.0f));
		const V body = add(deer, v(0, bob, 0));
		const float tilt = running ? 0.06f * sinf(ph) : 0;
		toyFrame(m, body, yaw, tilt, v(0, 300, 0), 0, v(kD, kD, kD)), put(1, m);
		// the legs: a gallop (the front pair together, then the hind), or standing still
		for (int leg = 0; leg < 4; leg++) {
			const bool front = leg < 2;
			const float sx = (leg & 1) ? 1.0f : -1.0f;
			const float swing = running ? (front ? 0.55f : 0.6f) * sinf(ph + (front ? 0.0f : kPi) + (sx > 0 ? 0.35f : 0.0f)) : 0;
			const V hip = add(add(body, mul(right, sx * kDeerHipX * kD)), add(mul(fwd, (front ? kDeerHipZ : -kDeerHipZ) * kD), v(0, (front ? kDeerFrontHipY : kDeerHindHipY) * kD, 0)));
			toyFrame(m, hip, yaw, -swing, v(0, 0, 0), 0, v(sx * kD, kD, kD));
			put(front ? 2 : 3, m);
		}
		// the neck and head up and forward, nodding with the stride; the tail
		const V shoulder = add(body, add(v(0, kDeerShoulderY * kD, 0), mul(fwd, kDeerShoulderZ * kD)));
		const float nod = running ? 0.12f * sinf(ph * 2) : 0.04f * sinf(t * 0.3f);
		toyFrame(m, shoulder, yaw, -0.25f + nod, v(0, 0, 0), 0, v(kD, kD, kD)), put(4, m);
		const float cn = cosf(-0.25f + nod), sn = sinf(-0.25f + nod);
		const V head = add(shoulder, add(v(0, (kDeerNeckY * cn + kDeerNeckZ * -sn) * kD, 0), mul(fwd, (kDeerNeckZ * cn + kDeerNeckY * sn) * kD)));
		toyFrame(m, head, yaw, -0.1f + nod, v(0, 0, 0), 0, v(kD, kD, kD)), put(5, m);
		toyFrame(m, add(body, add(v(0, kDeerTailY * kD, 0), mul(fwd, kDeerTailZ * kD))), yaw, running ? 0.4f : 0, v(0, 0, 0), 0, v(kD, kD, kD)), put(6, m);
		// the traces: from the sleigh's front to the deer's chest
		const V from = add(add(at, mul(fwd, 900 * kS)), add(mul(right, side * 60.0f), v(0, 80, 0)));
		const V to = add(shoulder, v(0, -20, 0));
		const V d = sub(to, from);
		const float len = sqrtf(dot(d, d));
		const float ty = atan2f(d.x, d.z), tp = asinf(fmaxf(-1.0f, fminf(1.0f, d.y / fmaxf(len, 1))));
		toyFrame(m, from, ty, -tp, v(0, 0, 0), 0, v(4, 4, len)), put(7, m);
	}
	// the yoke across them
	const V yoke = add(add(at, mul(fwd, 1080 * kS + 560 * kD + kDeerShoulderZ * kD)), v(0, kDeerShoulderY * kD - 30, 0));
	toyFrame(m, add(yoke, mul(right, -60.0f)), yaw + kPi / 2, 0, v(0, 0, 0), 0, v(5, 5, 120)), put(7, m);
}
// The neck, about the shoulder (0 0 0), up and forward to the head's joint (kDeerNeckY, kDeerNeckZ); the pale
// ruff hanging under it
void deerNeck(Mesh& m)
{
	std::vector<V> c;
	std::vector<float> r;
	c.push_back(v(0, -10, -12)), r.push_back(80);
	c.push_back(v(0, 55, 55)), r.push_back(66);
	c.push_back(v(0, 105, 90)), r.push_back(54);
	c.push_back(v(0, kDeerNeckY + 15, kDeerNeckZ + 8)), r.push_back(46);
	m.tube(c, r, kDeerFur, 14);
	ellipsoid(m, v(0, 5, 72), 60, 84, 56, kDeerRuff, 14, 9);
	ellipsoid(m, v(0, -40, 60), 42, 46, 36, kDeerRuff, 10, 6);
}
// The head, about its neck joint (0 0 0): it looks along +z
void deerHead(Mesh& m, bool redNose)
{
	ellipsoid(m, v(0, 22, 20), 46, 46, 56, kDeerFur, 16, 10);        // the skull
	std::vector<V> c;
	std::vector<float> r;
	c.push_back(v(0, 18, 45)), r.push_back(40);
	c.push_back(v(0, 6, 105)), r.push_back(32);
	c.push_back(v(0, -4, 148)), r.push_back(27);
	m.tube(c, r, kDeerMuzzle, 14, false);                              // the long face
	ellipsoid(m, v(0, -4, 148), 28, 26, 24, kDeerMuzzle, 12, 8);
	ellipsoid(m, v(0, -18, 138), 22, 12, 22, kDeerPale, 10, 6);      // the chin, pale
	ellipsoid(m, v(0, 0, 166), redNose ? 20.0f : 18.0f, redNose ? 18.0f : 13, redNose ? 16.0f : 10,
	          redNose ? Rgb{220, 24, 28} : kDeerNose, 10, 7);          // the nose
	for (int s = -1; s <= 1; s += 2) {
		m.sphere(v(s * 36.0f, 34, 58), 8, kDeerEye, 8, 6);            // dark eyes
		m.sphere(v(s * 38.0f, 37, 60), 2.5f, kWhite, 5, 3);           // a gleam
		// ears: long leaves out to the side, a little back
		ellipsoid(m, v(s * 62.0f, 48, 8), 30, 9, 14, kDeerEar, 10, 6);
		ellipsoid(m, v(s * 64.0f, 49, 10), 22, 5, 8, kDeerPale, 8, 4);
		// antlers: a beam up, back and out, curving forward at the top, with tines
		const float x = (float)s;
		c.clear(), r.clear();
		c.push_back(v(x * 22, 58, 18)), r.push_back(10);
		c.push_back(v(x * 40, 140, 0)), r.push_back(8.5f);
		c.push_back(v(x * 75, 230, -30)), r.push_back(7.5f);
		c.push_back(v(x * 95, 310, -10)), r.push_back(6.5f);
		c.push_back(v(x * 90, 375, 40)), r.push_back(5);
		c.push_back(v(x * 72, 410, 85)), r.push_back(3);
		m.tube(c, r, kDeerAntler, 8);
		m.cylinder(v(x * 32, 105, 8), v(x * 26, 128, 85), 6, 2.5f, kDeerAntler, 6);    // the brow tine, forward
		m.cylinder(v(x * 30, 115, 30), v(x * 12, 120, 82), 4, 2, kDeerAntler, 6);       // a little shovel by it
		m.cylinder(v(x * 70, 220, -26), v(x * 72, 262, 50), 5.5f, 2.5f, kDeerAntler, 6); // the bez tine
		m.cylinder(v(x * 93, 300, -12), v(x * 132, 350, 22), 5, 2, kDeerAntler, 6);      // out the back of the top
		m.cylinder(v(x * 92, 360, 25), v(x * 120, 405, 55), 4.5f, 2, kDeerAntler, 6);
		m.cylinder(v(x * 88, 385, 52), v(x * 98, 440, 70), 4, 1.8f, kDeerAntler, 6);
	}
}
void deerTail(Mesh& m)
{
	ellipsoid(m, v(0, -18, -10), 18, 30, 12, kDeerPale, 10, 7);
	ellipsoid(m, v(0, -4, -6), 14, 14, 9, kDeerFur, 8, 5);
}
// Bowser (the mod's own enemy, "Bowser N"): his own frame x right, y up, z the way he looks, the ground at y 0; the
// head a mesh of its own about its neck joint (kBowserNeck in the body's frame)
const Rgb kBwSkin = {232, 168, 48}, kBwBelly = {250, 224, 146}, kBwShell = {38, 142, 58}, kBwRim = {246, 240, 222},
          kBwSpike = {250, 248, 240}, kBwHair = {222, 70, 30}, kBwBand = {44, 40, 44}, kBwSnout = {244, 196, 96};
const V kBowserNeck = {0, 238, 42};
static V bwShellPoint(float up, float side, float out) // a point out from the shell's middle, `up` and `side` degrees
{
	const float e = up * kPi / 180, a = side * kPi / 180;
	const V d = v(sinf(a) * cosf(e), sinf(e), -cosf(a) * cosf(e));
	return v(d.x * (92 + out), 165 + d.y * (98 + out), -40 + d.z * (72 + out));
}
void bowserBody(Mesh& m)
{
	std::vector<V> c;
	std::vector<float> r;
	for (int s = -1; s <= 1; s += 2) {
		m.cylinder(v(s * 52.0f, 105, 0), v(s * 60.0f, 22, 8), 36, 30, kBwSkin, 12);   // legs
		ellipsoid(m, v(s * 62.0f, 15, 24), 34, 17, 44, kBwSkin, 12, 7);              // feet
		for (int o = -1; o <= 1; o++)
			m.cylinder(v(s * 62.0f + o * 16, 12, 58), v(s * 62.0f + o * 16, 6, 78), 7, 1, kBwSpike, 6); // toe claws
		c.clear(), r.clear();                                                         // arms
		c.push_back(v(s * 76.0f, 198, 18)), r.push_back(26);
		c.push_back(v(s * 102.0f, 162, 44)), r.push_back(21);
		c.push_back(v(s * 94.0f, 136, 78)), r.push_back(18);
		m.tube(c, r, kBwSkin, 12);
		m.sphere(v(s * 94.0f, 134, 86), 22, kBwSkin, 10, 7);                         // hands
		for (int o = -1; o <= 1; o++)
			m.cylinder(v(s * 94.0f + o * 11, 128, 100), v(s * 94.0f + o * 12, 120, 116), 6, 1, kBwSpike, 6);
		m.cylinder(v(s * 98.0f, 150, 58), v(s * 96.0f, 142, 70), 27, 27, kBwBand, 12); // spiked cuffs
		for (int k = 0; k < 3; k++) {
			const float a = (k * 120.0f + 30) * kPi / 180;
			const V b = v(s * 97.0f + 26 * cosf(a), 146 + 26 * sinf(a), 64);
			m.cylinder(b, v(s * 97.0f + 42 * cosf(a), 146 + 42 * sinf(a), 64), 6, 1, kBwSpike, 6);
		}
	}
	ellipsoid(m, v(0, 150, 2), 82, 92, 68, kBwSkin, 16, 10);                          // the body
	ellipsoid(m, v(0, 142, 40), 64, 82, 38, kBwBelly, 14, 9);                         // the belly
	for (int k = 0; k < 4; k++)                                                        // its ridges
		ellipsoid(m, v(0, 92 + k * 32.0f, 70 - fabsf(k - 1.5f) * 5), 54 - fabsf(k - 1.5f) * 8, 5, 10, Rgb{226, 196, 118}, 10, 4);
	ellipsoid(m, v(0, 165, -40), 92, 98, 72, kBwShell, 18, 11);                       // the shell
	c.clear(), r.clear();                                                              // its white rim
	for (int i = 0; i <= 28; i++) {
		const float a = 2 * kPi * i / 28;
		c.push_back(v(96 * cosf(a), 165 + 102 * sinf(a), -8 + 10 * sinf(a))), r.push_back(13);
	}
	c.back() = c[0];
	m.tube(c, r, kBwRim, 8, false);
	static const float spikes[][2] = {{48, 0}, {15, 0}, {-20, 0}, {30, -52}, {30, 52}, {-4, -48}, {-4, 48}, {62, -40}, {62, 40}};
	for (size_t k = 0; k < sizeof spikes / sizeof spikes[0]; k++) {
		const V b = bwShellPoint(spikes[k][0], spikes[k][1], -6), t = bwShellPoint(spikes[k][0], spikes[k][1], 58);
		m.cylinder(b, t, 19, 1.5f, kBwSpike, 10);
		const V rim = bwShellPoint(spikes[k][0], spikes[k][1], 2);
		m.sphere(rim, 21, kBwRim, 10, 4);
	}
	c.clear(), r.clear();                                                              // the tail
	c.push_back(v(0, 100, -70)), r.push_back(30);
	c.push_back(v(0, 72, -140)), r.push_back(20);
	c.push_back(v(0, 48, -196)), r.push_back(6);
	m.tube(c, r, kBwSkin, 10);
	m.cylinder(v(0, 96, -120), v(0, 120, -132), 9, 1, kBwSpike, 6);
	m.cylinder(v(0, 72, -165), v(0, 92, -176), 7, 1, kBwSpike, 6);
	m.cylinder(v(0, 214, 10), add(kBowserNeck, v(0, 8, 6)), 42, 38, kBwSkin, 12);       // the neck
}
void bowserHead(Mesh& m)
{
	ellipsoid(m, v(0, 30, 8), 58, 52, 58, kBwSkin, 16, 10);                           // the skull
	ellipsoid(m, v(0, 18, 60), 48, 32, 46, kBwSnout, 14, 9);                          // the snout
	ellipsoid(m, v(0, 30, 100), 27, 17, 15, Rgb{232, 160, 56}, 10, 6);                 // the nose
	ellipsoid(m, v(0, -12, 56), 44, 15, 40, kBwBelly, 12, 7);                         // the jaw
	for (int s = -1; s <= 1; s += 2) {
		m.sphere(v(s * 12.0f, 36, 112), 5, Rgb{60, 30, 20}, 6, 4);                   // nostrils
		m.cylinder(v(s * 30.0f, 4, 82), v(s * 30.0f, -12, 86), 7, 1, kBwSpike, 6);    // fangs
		m.cylinder(v(s * 15.0f, 6, 92), v(s * 15.0f, -6, 95), 5, 1, kBwSpike, 6);
		ellipsoid(m, v(s * 25.0f, 56, 50), 13, 16, 9, kWhite, 10, 6);                // eyes
		m.sphere(v(s * 24.0f, 54, 57), 7, Rgb{150, 28, 20}, 8, 5);
		m.sphere(v(s * 24.0f, 54, 61), 3.5f, kCoal, 6, 4);
		ellipsoid(m, v(s * 27.0f, 73, 50), 19, 6, 9, kBwHair, 10, 5);                // brows
		std::vector<V> c;
		std::vector<float> r;
		c.push_back(v(s * 34.0f, 66, 2)), r.push_back(15);                          // horns
		c.push_back(v(s * 62.0f, 96, -10)), r.push_back(10);
		c.push_back(v(s * 72.0f, 132, -32)), r.push_back(2);
		m.tube(c, r, kBwSpike, 10);
		ellipsoid(m, v(s * 30.0f, 66, -32), 22, 24, 28, kBwHair, 10, 6);             // hair
	}
	ellipsoid(m, v(0, 80, -12), 36, 22, 42, kBwHair, 12, 7);
	ellipsoid(m, v(0, 62, -46), 32, 32, 26, kBwHair, 12, 7);
	for (int k = 0; k < 5; k++) // spiky locks up and back
		m.cylinder(v((k - 2) * 14.0f, 86, -18 - k % 2 * 12.0f), v((k - 2) * 20.0f, 128 - abs(k - 2) * 10.0f, -60 - k % 2 * 10.0f), 13, 1, kBwHair, 7);
}
// A door (switch doors, "Door N"): a unit box (x and z -0.5 to 0.5, y 0 to 1), stretched to the door's box when drawn:
// wooden planks, iron bands, a keyhole plate. And its switch ("Switch N"): a blue P switch on a dark base, 1 across
// and 1 high, its top squashed when pressed.
static void unitBox(Mesh& m, V lo, V hi, Rgb col)
{
	const V c[8] = {v(lo.x, lo.y, lo.z), v(hi.x, lo.y, lo.z), v(hi.x, lo.y, hi.z), v(lo.x, lo.y, hi.z),
	                v(lo.x, hi.y, lo.z), v(hi.x, hi.y, lo.z), v(hi.x, hi.y, hi.z), v(lo.x, hi.y, hi.z)};
	m.quad(c[4], c[7], c[6], c[5], col), m.quad(c[0], c[1], c[2], c[3], col);
	m.quad(c[0], c[4], c[5], c[1], col), m.quad(c[1], c[5], c[6], c[2], col);
	m.quad(c[2], c[6], c[7], c[3], col), m.quad(c[3], c[7], c[4], c[0], col);
}

// Lakitu (the mod's own boss, "Lakitu Racer"): on his cloud, his own frame x right, y up, z the way he looks, the cloud's
// middle at the origin; a Spiny (what he drops): the ground at y 0
const Rgb kLkCloud = {250, 252, 255}, kLkCloudShade = {214, 226, 240}, kLkSkin = {250, 206, 70}, kLkShell = {52, 170, 70},
          kLkRim = {246, 244, 230}, kLkGlass = {40, 44, 52}, kLkEye = {30, 30, 36}, kSpShell = {214, 44, 36}, kSpSpike = {250, 248, 236},
          kSpSkin = {250, 196, 80};
void lakituCloud(Mesh& m)
{
	ellipsoid(m, v(0, 0, 0), 120, 46, 100, kLkCloud, 16, 9);
	for (int i = 0; i < 7; i++) {
		const float a = i * 2 * kPi / 7;
		m.sphere(v(cosf(a) * 92, -4 + (i & 1) * 8, sinf(a) * 76), 44, i & 1 ? kLkCloudShade : kLkCloud, 10, 7);
	}
	for (int s = -1; s <= 1; s += 2) { // the cloud's own face
		ellipsoid(m, v(s * 26.0f, 8, 104), 9, 15, 5, kLkEye, 8, 5);
	}
	m.cylinder(v(-18, -14, 108), v(18, -14, 108), 3, 3, kLkEye, 6); // its smile
}
void lakituBody(Mesh& m)
{
	ellipsoid(m, v(0, 62, -6), 40, 44, 34, kLkSkin, 12, 8);              // body (in the cloud to its middle)
	ellipsoid(m, v(0, 62, -26), 46, 46, 30, kLkShell, 12, 8);            // the shell on its back
	ellipsoid(m, v(0, 30, -18), 50, 10, 40, kLkRim, 12, 4);              // its rim
	m.sphere(v(0, 128, 6), 40, kLkSkin, 12, 8);                           // head
	ellipsoid(m, v(0, 150, -4), 44, 26, 40, kLkShell, 12, 6);            // its helmet
	for (int s = -1; s <= 1; s += 2) {
		ellipsoid(m, v(s * 16.0f, 132, 40), 15, 13, 6, kLkGlass, 10, 6);   // goggles
		ellipsoid(m, v(s * 16.0f, 132, 44), 5, 7, 3, kLkRim, 6, 4);        // a glint
		m.cylinder(v(s * 38.0f, 80, 10), v(s * 58.0f, 58, 30), 11, 9, kLkSkin, 8); // arms
		m.sphere(v(s * 60.0f, 56, 32), 13, kLkRim, 8, 6);                  // gloves
	}
	m.cylinder(v(0, 122, 40), v(0, 116, 54), 10, 6, kLkSkin, 8);          // beak
}
void spinyMesh(Mesh& m)
{
	ellipsoid(m, v(0, 40, 0), 44, 34, 48, kSpShell, 12, 8);
	for (int i = 0; i < 9; i++) {
		const float a = i * 2 * kPi / 9, e = (i % 3) * 0.4f + 0.3f;
		const V d = v(cosf(a) * cosf(e), sinf(e), sinf(a) * cosf(e));
		m.cylinder(add(v(0, 40, 0), mul(v(d.x * 42, d.y * 32, d.z * 46), 1)), add(v(0, 40, 0), mul(v(d.x * 70, d.y * 62, d.z * 74), 1)), 9, 1, kSpSpike, 6);
	}
	m.sphere(v(0, 34, 46), 20, kSpSkin, 10, 7);                            // face
	for (int s = -1; s <= 1; s += 2) {
		ellipsoid(m, v(s * 8.0f, 40, 62), 4, 7, 3, kLkEye, 6, 4);
		ellipsoid(m, v(s * 26.0f, 8, 8), 14, 8, 18, kSpSkin, 8, 5);        // feet
	}
}
void switchDoor(Mesh& m)
{
	const Rgb wood = {150, 92, 44}, dark = {96, 56, 26}, iron = {58, 58, 64}, gold = {236, 190, 60};
	for (int i = 0; i < 6; i++) { // planks across x, gaps between
		const float a = -0.5f + i / 6.0f, b = a + 1 / 6.0f - 0.01f;
		unitBox(m, v(a, 0, -0.5f), v(b, 1, 0.5f), i % 2 ? wood : Rgb{138, 84, 40});
		unitBox(m, v(b, 0.01f, -0.48f), v(b + 0.01f, 0.99f, 0.48f), dark);
	}
	for (int k = 0; k < 3; k++) { // iron bands, each side
		const float y = 0.15f + k * 0.35f;
		unitBox(m, v(-0.5f, y, -0.53f), v(0.5f, y + 0.06f, 0.53f), iron);
	}
	for (int sd = -1; sd <= 1; sd += 2) { // a lock plate with a keyhole, each side
		const float z = sd * 0.54f;
		unitBox(m, v(-0.07f, 0.42f, fminf(z, z * 0.98f) - 0.01f), v(0.07f, 0.58f, fmaxf(z, z * 0.98f) + 0.01f), gold);
		unitBox(m, v(-0.02f, 0.45f, z - 0.02f), v(0.02f, 0.53f, z + 0.02f), Rgb{20, 20, 20});
	}
}
void pSwitch(Mesh& m)
{
	const Rgb blue = {40, 90, 220}, light = {120, 170, 255}, white = {250, 250, 250}, base = {50, 50, 56};
	unitBox(m, v(-0.55f, 0, -0.55f), v(0.55f, 0.12f, 0.55f), base);
	unitBox(m, v(-0.45f, 0.12f, -0.45f), v(0.45f, 0.9f, 0.45f), blue);
	unitBox(m, v(-0.5f, 0.9f, -0.5f), v(0.5f, 1.0f, 0.5f), light);
	// a P on each side
	for (int f = 0; f < 4; f++) {
		const float a = f * kPi / 2, cs = cosf(a), sn = sinf(a);
		auto R = [&](float x, float y, float z) { return v(x * cs + z * sn, y, -x * sn + z * cs); };
		auto bar = [&](float x0, float y0, float x1, float y1) {
			const V p0 = R(x0, y0, 0.455f), p1 = R(x1, y0, 0.455f), p2 = R(x1, y1, 0.455f), p3 = R(x0, y1, 0.455f);
			m.quad(p0, p1, p2, p3, white);
		};
		bar(-0.2f, 0.25f, -0.1f, 0.75f);  // the stem
		bar(-0.1f, 0.65f, 0.15f, 0.75f);  // the bowl: top
		bar(0.1f, 0.48f, 0.2f, 0.7f);     // its side
		bar(-0.1f, 0.45f, 0.15f, 0.55f);  // its bottom
	}
}
// Santa's elves (the mod's own friendly NPCs, where a level puts NPCs named "Elf N", or "Sitting elf N" on a
// seat): Mario's size, a tunic with a zigzag hem, a black belt with a gold buckle, red and white striped
// stockings, curly-toed shoes with bells, a zigzag collar; a head of its own (it turns and nods) with pointed
// ears, rosy cheeks and a long floppy hat with a pompom. Their own frame: x right, y up, z the way they look,
// the ground at y 0 (a sitting one's seat at kElfSeat).
const Rgb kElfSkin = {244, 204, 170}, kElfCheek = {236, 140, 130}, kElfHair = {150, 92, 42}, kElfShoe = {112, 62, 34},
          kElfBell = {240, 196, 64}, kElfStripe = {206, 30, 42}, kElfBelt = {30, 28, 30}, kElfWhite = {248, 248, 250};
const Rgb kElfCoat[2] = {{34, 140, 66}, {200, 32, 44}}, kElfTrim[2] = {{206, 32, 44}, {34, 140, 66}};
const float kElfSeat = 46, kElfNeckY = 104, kElfSitNeckY = 100; // the head a little down over the neck (it floated over it, Allebale)
#include "cave_troll.h"
// the six pieces' frames in a pose (body, head, legs, arms): leaning by `bend` about the hips' middle, the pieces above them
// carried with it, each turned about its own joint
void trollPose(float f[6][3][4], V at, float lift, float yaw, float bend, float roll, float sway, float walk, float armL, float armR, float headYaw, V up)
{
	const V hips = v(0, 100, 0), fwd = v(sinf(yaw), 0, cosf(yaw)), base = add(at, v(0, lift, 0));
	auto carried = [&](V joint) { // how far a joint on the leaning body has moved, in the world
		const float y = joint.y - hips.y, z = joint.z - hips.z, cb = cosf(bend), sb = sinf(bend);
		return add(mul(fwd, y * sb + z * cb - z), v(0, y * cb - z * sb - y, 0));
	};
	toyFrame(f[0], base, yaw, bend, hips, roll + sway, up);
	toyFrame(f[1], add(base, carried(kTrollNeck)), yaw + headYaw * 0.6f, bend * 0.5f, kTrollNeck, roll + sway, up);
	toyFrame(f[2], at, yaw, -0.55f * walk, kTrollHipL, 0, up), toyFrame(f[3], at, yaw, 0.55f * walk, kTrollHipR, 0, up);
	toyFrame(f[4], add(base, carried(kTrollArmL)), yaw, armL + 0.4f * walk + bend * 0.5f, kTrollArmL, roll + sway, up);
	toyFrame(f[5], add(base, carried(kTrollArmR)), yaw, armR - 0.25f * walk + bend * 0.5f, kTrollArmR, roll + sway, up);
}
// a leg along points (hip to ankle): green thigh-high tights, then a striped stocking, then a curly shoe
static void elfLeg(Mesh& m, V hip, V knee, V ankle, V toe, Rgb coat)
{
	m.cylinder(hip, knee, 9.5f, 8, coat, 10);
	m.sphere(knee, 8, coat, 8, 5);
	for (int i = 0; i < 4; i++) { // the stocking in bands
		const float t0 = i / 4.0f, t1 = (i + 1) / 4.0f;
		m.cylinder(add(knee, mul(sub(ankle, knee), t0)), add(knee, mul(sub(ankle, knee), t1)), 7.5f - i * 0.4f, 7.2f - i * 0.4f,
		           i % 2 ? kElfWhite : kElfStripe, 10);
	}
	// the shoe: from the heel to a toe that curls up, a bell on its tip
	const V fwd = norm(v(toe.x - ankle.x, 0, toe.z - ankle.z));
	std::vector<V> c;
	std::vector<float> r;
	c.push_back(add(ankle, mul(fwd, -6))), r.push_back(8);
	c.push_back(add(ankle, mul(fwd, 6))), r.push_back(9);
	c.push_back(add(mul(add(ankle, toe), 0.5f), v(0, -1, 0))), r.push_back(7);
	c.push_back(toe), r.push_back(4.5f);
	c.push_back(add(toe, add(mul(fwd, 5), v(0, 7, 0)))), r.push_back(3);
	c.push_back(add(toe, add(mul(fwd, 2), v(0, 12, 0)))), r.push_back(1.8f);
	m.tube(c, r, kElfShoe, 9);
	m.sphere(add(toe, add(mul(fwd, 1), v(0, 15, 0))), 3.2f, kElfBell, 6, 4);
}
// the body from the hips up (hips at y), its hem, belt, collar and arms reaching to `handL`, `handR`
static void elfTorso(Mesh& m, float y, V handL, V handR, int look)
{
	const Rgb coat = kElfCoat[look & 1], trim = kElfTrim[look & 1];
	m.cylinder(v(0, y - 6, 0), v(0, y + 50, 0), 19, 15, coat, 14);   // the tunic
	m.sphere(v(0, y + 6, 1), 19, coat, 14, 8);                       // round at the hips
	for (int k = 0; k < 12; k++) {                                   // the zigzag hem
		const float a = 2 * kPi * k / 12, a1 = 2 * kPi * (k + 0.5f) / 12, a2 = 2 * kPi * (k + 1) / 12;
		const V p0 = v(sinf(a) * 21, y - 2, cosf(a) * 21), p2 = v(sinf(a2) * 21, y - 2, cosf(a2) * 21);
		const V tip = v(sinf(a1) * 23, y - 13, cosf(a1) * 23);
		m.tri(p0, tip, p2, trim), m.tri(p0, p2, tip, trim);
	}
	m.cylinder(v(0, y + 16, 0), v(0, y + 23, 0), 18.5f, 18, kElfBelt, 14); // the belt
	presentBox(m, v(0, y + 19.5f, 18.5f), v(5, 4.5f, 1.2f), kElfBell);       // its buckle
	for (int k = 0; k < 10; k++) {                                         // the collar, points down
		const float a = 2 * kPi * k / 10, a1 = 2 * kPi * (k + 0.5f) / 10, a2 = 2 * kPi * (k + 1) / 10;
		const V p0 = v(sinf(a) * 15, y + 52, cosf(a) * 15), p2 = v(sinf(a2) * 15, y + 52, cosf(a2) * 15);
		const V tip = v(sinf(a1) * 19, y + 42, cosf(a1) * 19);
		m.tri(p0, tip, p2, k % 2 ? kElfWhite : trim), m.tri(p0, p2, tip, k % 2 ? kElfWhite : trim);
	}
	m.cylinder(v(0, y + 50, 0), v(0, y + 58, 0), 6.5f, 6, kElfSkin, 8); // the neck
	for (int s = -1; s <= 1; s += 2) {
		const V shoulder = v(s * 16.0f, y + 45, 0), hand = s < 0 ? handL : handR;
		const V elbow = add(mul(add(shoulder, hand), 0.5f), v(s * 5.0f, 0, -3));
		m.sphere(shoulder, 6.5f, coat, 8, 5);
		m.cylinder(shoulder, elbow, 6, 5.5f, coat, 9);
		m.sphere(elbow, 5.5f, coat, 7, 4);
		m.cylinder(elbow, add(elbow, mul(sub(hand, elbow), 0.8f)), 5.5f, 5, coat, 9);
		m.cylinder(add(elbow, mul(sub(hand, elbow), 0.72f)), add(elbow, mul(sub(hand, elbow), 0.86f)), 6.5f, 6.5f, kElfWhite, 9);
		m.sphere(hand, 5.2f, kElfSkin, 8, 5);
	}
}
void elfStanding(Mesh& m, int look)
{
	const Rgb coat = kElfCoat[look & 1];
	for (int s = -1; s <= 1; s += 2)
		elfLeg(m, v(s * 8.0f, 58, 0), v(s * 8.5f, 32, 1), v(s * 8.5f, 7, 0), v(s * 9.5f, 4, 20), coat);
	elfTorso(m, 54, v(-21, 60, 5), v(21, 60, 5), look);
}
void elfSitting(Mesh& m, int look)
{
	const Rgb coat = kElfCoat[look & 1];
	const float y = kElfSeat + 4;
	for (int s = -1; s <= 1; s += 2) // thighs along the seat, shins down, feet a little apart
		elfLeg(m, v(s * 8.0f, y, 2), v(s * 9.0f, y + 1, 30), v(s * 10.0f, 7, 36), v(s * 11.0f, 4, 55), coat);
	elfTorso(m, y, v(-11, y + 9, 28), v(11, y + 9, 28), look); // hands on the knees
}
// The head about its neck (0 0 0), looking along +z
void elfHead(Mesh& m, int look)
{
	const Rgb coat = kElfCoat[look & 1], trim = kElfTrim[look & 1];
	m.sphere(v(0, 20, 1), 18, kElfSkin, 16, 10);                     // the head
	ellipsoid(m, v(0, 15, 6), 15, 13, 14, kElfSkin, 12, 7);          // round cheeks and chin
	m.sphere(v(0, 18, 19.5f), 3.6f, kElfCheek, 8, 5);                // the nose
	for (int s = -1; s <= 1; s += 2) {
		m.sphere(v(s * 6.5f, 23, 15.5f), 2.6f, kElfBelt, 7, 4);      // eyes
		m.sphere(v(s * 7.0f, 24, 17.5f), 0.9f, kWhite, 4, 3);
		m.cylinder(v(s * 9.0f, 28.5f, 15), v(s * 4.0f, 29.5f, 16.5f), 1.0f, 0.8f, kElfHair, 4); // brows
		m.sphere(v(s * 10.5f, 15, 13.5f), 3.6f, kElfCheek, 7, 4);    // rosy cheeks
		std::vector<V> c;                                            // pointed ears out to the side
		std::vector<float> r;
		c.push_back(v(s * 16.0f, 20, 0)), r.push_back(4.5f);
		c.push_back(v(s * 23.0f, 25, -2)), r.push_back(3);
		c.push_back(v(s * 30.0f, 32, -5)), r.push_back(0.8f);
		m.tube(c, r, kElfSkin, 7);
		ellipsoid(m, v(s * 13.0f, 30, -4), 6, 6, 8, kElfHair, 8, 5); // hair over the ears
	}
	m.cylinder(v(0, 31, 4), v(0, 36, 2), 19.5f, 19.5f, kElfWhite, 16); // the hat's brim, white fur
	std::vector<V> c;                                                // the hat: long, flopping back and over
	std::vector<float> r;
	c.push_back(v(0, 35, 2)), r.push_back(18.5f);
	c.push_back(v(0, 48, -1)), r.push_back(14);
	c.push_back(v(0, 60, -7)), r.push_back(9.5f);
	c.push_back(v(2, 68, -16)), r.push_back(6);
	c.push_back(v(5, 70, -27)), r.push_back(3.5f);
	c.push_back(v(8, 64, -36)), r.push_back(1.5f);
	m.tube(c, r, coat, 12);
	m.cylinder(v(0, 52, -3), v(0, 55, -4), 12.5f, 12, trim, 12);     // a band round it
	m.sphere(v(8.5f, 61, -38), 6, kElfWhite, 9, 6);                  // the pompom
}

// ---- Santa's Workshop's factory (Dec 3): machines over the belts, the magic grove's trees and pools of plastic, the
// elves putting the toys together. Each built in its own frame: x across the belt, y up from its top, z along it.
const Rgb kSteel = {150, 155, 165}, kSteelDark = {80, 84, 92}, kHazard = {240, 200, 40}, kFactoryRed = {190, 40, 40}, kBark = {110, 70, 40},
          kWoodPale = {222, 184, 135}, kLeaf = {40, 140, 70}, kLeafDark = {28, 104, 52}, kMagicGold = {255, 214, 90};
const Rgb kPlastic[4] = {{230, 50, 60}, {60, 120, 235}, {250, 205, 50}, {70, 190, 90}};
// posts each side of the belt (hazard stripes at their feet) and a beam across at `h`
static void gantry(Mesh& m, float h, float x)
{
	for (int s = -1; s <= 1; s += 2) {
		presentBox(m, v(s * x, h * 0.5f, 0), v(24, h * 0.5f, 24), kSteelDark);
		for (int k = 0; k < 4; k++)
			presentBox(m, v(s * x, 50 + k * 100.0f, 0), v(26, 25, 26), k % 2 ? kSoldierBlack : kHazard);
	}
	presentBox(m, v(0, h, 0), v(x + 30, 28, 36), kSteel);
}
// the saw: its gantry, a red motor on the beam
void sawHousing(Mesh& m)
{
	gantry(m, 900, 700);
	presentBox(m, v(0, 980, 0), v(90, 55, 110), kFactoryRed);
	m.cylinder(v(0, 925, 0), v(0, 900, 0), 50, 50, kSteelDark, 12);
}
// the blade: a toothed disc square to the belt (turning about z), its hub
void sawBlade(Mesh& m)
{
	m.cylinder(v(0, 0, -5), v(0, 0, 5), 150, 150, kSteel, 32);
	for (int k = 0; k < 24; k++) {
		const float a0 = k / 24.0f * 2 * kPi, a1 = (k + 0.6f) / 24.0f * 2 * kPi;
		const V p0 = v(150 * cosf(a0), 150 * sinf(a0), 0), p1 = v(150 * cosf(a1), 150 * sinf(a1), 0), tip = v(175 * cosf(a0), 175 * sinf(a0), 0);
		m.tri(add(p0, v(0, 0, 4)), add(tip, v(0, 0, 4)), add(p1, v(0, 0, 4)), kSteel), m.tri(add(p0, v(0, 0, -4)), add(p1, v(0, 0, -4)), add(tip, v(0, 0, -4)), kSteel);
	}
	m.cylinder(v(0, 0, -14), v(0, 0, 14), 32, 32, kSteelDark, 12);
	for (int k = 0; k < 3; k++) // spokes painted on it, to see it turn
		presentBox(m, v(0, 0, 0), v(k == 0 ? 120.0f : 8, k == 0 ? 8 : 120.0f, 6.5f), kHazard);
}
// a rod from 0 down to -1 (drawn stretched to its length)
void factoryRodDown(Mesh& m) { m.cylinder(v(0, 0, 0), v(0, -1, 0), 18, 18, kSteelDark, 10); }
// a rod from 0 up to 1
void factoryRodUp(Mesh& m) { m.cylinder(v(0, 0, 0), v(0, 1, 0), 42, 42, kSteel, 14); }
// the stamping press: its frame, the head that slams down (its bottom at 0)
void pressFrame(Mesh& m)
{
	gantry(m, 1000, 700);
	m.cylinder(v(0, 860, 0), v(0, 1060, 0), 95, 95, kFactoryRed, 16);
}
void pressHead(Mesh& m)
{
	presentBox(m, v(0, 75, 0), v(600, 75, 250), kSteel);
	presentBox(m, v(0, 132, 0), v(604, 14, 254), kHazard);
	for (int k = -4; k <= 4; k++) // black stripes on the yellow band
		presentBox(m, v(k * 130.0f, 132, 0), v(25, 15, 256), kSoldierBlack);
	presentBox(m, v(0, 4, 0), v(590, 4, 240), kSteelDark);
}
// the swinging hammer: its gantry (the pivot at 0 1050 0), and the hammer hanging from the pivot (0 0 0): an arm down
// to a mallet head across the belt at -900
void hammerGantry(Mesh& m)
{
	gantry(m, 1050, 700);
	m.cylinder(v(-60, 1050, 0), v(60, 1050, 0), 45, 45, kFactoryRed, 12);
}
void hammerSwing(Mesh& m)
{
	m.cylinder(v(0, 0, 0), v(0, -840, 0), 22, 22, kSteelDark, 10);
	m.cylinder(v(-580, -900, 0), v(580, -900, 0), 70, 70, kFactoryRed, 16);
	m.cylinder(v(-592, -900, 0), v(-580, -900, 0), 74, 74, kSteel, 16);
	m.cylinder(v(580, -900, 0), v(592, -900, 0), 74, 74, kSteel, 16);
	presentBox(m, v(0, -900, 0), v(40, 78, 78), kSteelDark);
}
// the paint sprayer: a post at the belt's side, a tank on it, a nozzle aimed across at 140 up
void sprayerPost(Mesh& m)
{
	m.cylinder(v(740, 0, 0), v(740, 330, 0), 28, 28, kSteelDark, 10);
	m.sphere(v(740, 400, 0), 75, kFactoryRed, 12, 8);
	for (int k = 0; k < 4; k++)
		m.sphere(v(740 + 50 * cosf(k * 1.57f), 440, 50 * sinf(k * 1.57f)), 22, kPlastic[k], 8, 5);
	m.cylinder(v(740, 140, 0), v(660, 140, 0), 24, 12, kSteel, 10);
	m.cylinder(v(740, 330, 0), v(740, 140, 0), 9, 9, kSoldierBlack, 6);
}
template <int K> void sprayDrop(Mesh& m) { m.sphere(v(0, 0, 0), 15, kPlastic[K], 6, 4); }
// a magic tree: its trunk (its foot at 0) and its crown of three green cones with golden fruit
void magicTrunk(Mesh& m)
{
	m.cylinder(v(0, -10, 0), v(0, 320, 0), 60, 40, kBark, 12);
	for (int k = 0; k < 4; k++)
		m.cylinder(v(0, 30, 0), v(90 * cosf(k * 1.57f + 0.4f), -5, 90 * sinf(k * 1.57f + 0.4f)), 26, 8, kBark, 6);
}
void magicCrown(Mesh& m)
{
	m.cylinder(v(0, 250, 0), v(0, 660, 0), 310, 12, kLeaf, 14);
	m.cylinder(v(0, 470, 0), v(0, 860, 0), 245, 10, kLeafDark, 14);
	m.cylinder(v(0, 690, 0), v(0, 1060, 0), 180, 6, kLeaf, 14);
	const float fruit[][3] = {{220, 320, 60}, {-160, 340, 170}, {40, 300, -230}, {150, 540, -90}, {-140, 560, -70}, {60, 760, 120}, {-70, 780, -80}};
	for (int k = 0; k < 7; k++)
		m.sphere(v(fruit[k][0], fruit[k][1], fruit[k][2]), 24, k % 2 ? kMagicGold : Rgb{240, 120, 200}, 8, 5);
	m.sphere(v(0, 1075, 0), 40, kMagicGold, 10, 6);
}
// a log, lying along z
void logMesh(Mesh& m)
{
	m.cylinder(v(0, 58, -250), v(0, 58, 250), 58, 58, kBark, 12);
	m.cylinder(v(0, 58, 250), v(0, 58, 254), 54, 54, kWoodPale, 12);
	m.cylinder(v(0, 58, -254), v(0, 58, -250), 54, 54, kWoodPale, 12);
	m.cylinder(v(0, 58, 254), v(0, 58, 256), 22, 22, kBark, 8);
}
// the log sawn into blocks
void cutWood(Mesh& m)
{
	for (int k = -1; k <= 1; k++) {
		presentBox(m, v(0, 45, k * 170.0f), v(70, 45, 70), kWoodPale);
		presentBox(m, v(0, 92, k * 170.0f), v(66, 3, 66), kBark);
	}
}
// the enchanted axe that fells the trees: the handle up from its grip (0), the head at its top
void magicAxe(Mesh& m)
{
	m.cylinder(v(0, 0, 0), v(0, 480, 0), 13, 11, kRifleWood, 8);
	presentBox(m, v(0, 440, 45), v(10, 55, 50), kSteel);
	m.tri(v(-10, 380, 95), v(-10, 500, 95), v(-10, 440, 120), kSteel), m.tri(v(10, 380, 95), v(10, 440, 120), v(10, 500, 95), kSteel);
}
// a pool of melted plastic: its rim (a ring at 100 up, radius 400) and its surface (a disc at 0, drawn at the level)
void poolRim(Mesh& m)
{
	std::vector<V> c;
	std::vector<float> r;
	for (int k = 0; k <= 32; k++) {
		const float a = k / 32.0f * 2 * kPi;
		c.push_back(v(410 * cosf(a), 100, 410 * sinf(a))), r.push_back(34);
	}
	c.back() = c[0];
	m.tube(c, r, kSteel, 8, false);
}
template <int K> void poolSurface(Mesh& m)
{
	const Rgb c = kPlastic[K], hi = {(uint8_t)(c.r / 2 + 127), (uint8_t)(c.g / 2 + 127), (uint8_t)(c.b / 2 + 127)};
	for (int k = 0; k < 24; k++) {
		const float a0 = k / 24.0f * 2 * kPi, a1 = (k + 1) / 24.0f * 2 * kPi;
		m.tri(v(0, 0, 0), v(400 * cosf(a1), 0, 400 * sinf(a1)), v(400 * cosf(a0), 0, 400 * sinf(a0)), k % 3 ? c : hi);
	}
}
template <int K> void plasticBlob(Mesh& m)
{
	m.sphere(v(0, 55, 0), 70, kPlastic[K], 12, 8);
	m.sphere(v(25, 85, 30), 20, Rgb{255, 255, 255}, 6, 4);
}
// stamped plastic parts: a plate and two wheels
template <int K> void plasticParts(Mesh& m)
{
	presentBox(m, v(0, 16, 0), v(100, 16, 70), kPlastic[K]);
	for (int s = -1; s <= 1; s += 2)
		m.cylinder(v(-30, 50, s * 140.0f), v(30, 50, s * 140.0f), 50, 50, kPlastic[(K + 1) & 3], 14);
}
// a bottle of julmust (Allebale: the Swedish Christmas soda; no brand on it): dark brown through clear plastic, a red
// cap, a red label with a white band and a little green tree; its foot at 0, as tall as Mario

// A toy train (Santa's Workshop): an engine and its wagons, built along +z (forward), standing on the rails at y 0
static void trainBox(Mesh& m, V lo, V hi, Rgb col)
{
	const V a = v(lo.x, lo.y, lo.z), b = v(hi.x, lo.y, lo.z), c = v(hi.x, lo.y, hi.z), d = v(lo.x, lo.y, hi.z);
	const V e = v(lo.x, hi.y, lo.z), f = v(hi.x, hi.y, lo.z), g = v(hi.x, hi.y, hi.z), h = v(lo.x, hi.y, hi.z);
	m.quad(e, h, g, f, col), m.quad(a, b, c, d, col), m.quad(a, e, f, b, col), m.quad(c, g, h, d, col), m.quad(b, f, g, c, col), m.quad(d, h, e, a, col);
}
static void trainWheels(Mesh& m, float z0, float z1)
{
	const Rgb black = {30, 30, 34}, gold = {232, 186, 60};
	for (int k = 0; k < 2; k++)
		for (int sgn = -1; sgn <= 1; sgn += 2) {
			const float z = k ? z1 : z0;
			m.cylinder(v(sgn * 52.0f, 26, z), v(sgn * 64.0f, 26, z), 26, 26, black, 12);
			m.cylinder(v(sgn * 64.0f, 26, z), v(sgn * 66.0f, 26, z), 10, 10, gold, 8);
		}
}
void trainEngine(Mesh& m)
{
	const Rgb red = {200, 30, 36}, black = {34, 34, 40}, gold = {232, 186, 60}, green = {30, 120, 60};
	trainWheels(m, -60, 70);
	trainBox(m, v(-55, 30, -110), v(55, 50, 130), black);                    // the frame
	m.cylinder(v(0, 100, -10), v(0, 100, 125), 48, 48, red, 16);            // the boiler
	m.cylinder(v(0, 100, 125), v(0, 100, 132), 50, 50, gold, 16);           // its front ring
	m.cylinder(v(0, 140, 95), v(0, 210, 95), 16, 24, black, 10);            // the chimney
	m.cylinder(v(0, 210, 95), v(0, 220, 95), 26, 26, gold, 10);
	m.sphere(v(0, 150, 40), 18, gold, 8, 5);                                // the dome
	trainBox(m, v(-58, 50, -110), v(58, 190, -20), green);                  // the cab
	trainBox(m, v(-64, 190, -118), v(64, 202, -12), red);                   // its roof
	trainBox(m, v(-59, 120, -100), v(59, 160, -30), Rgb{255, 236, 170});    // its windows, lit
	m.sphere(v(0, 100, 136), 12, Rgb{255, 250, 210}, 8, 5);                 // the lamp
	trainBox(m, v(-50, 30, 130), v(50, 44, 160), red);                      // the cowcatcher's plate
}
template <int K> void trainWagon(Mesh& m)
{
	const Rgb body[] = {{40, 110, 190}, {230, 180, 40}, {40, 150, 80}};
	const Rgb trim = {200, 30, 36}, gold = {232, 186, 60};
	trainWheels(m, -60, 60);
	trainBox(m, v(-55, 30, -95), v(55, 50, 95), Rgb{34, 34, 40});
	trainBox(m, v(-58, 50, -95), v(58, 120, -85), body[K]);  // its sides, open on top
	trainBox(m, v(-58, 50, 85), v(58, 120, 95), body[K]);
	trainBox(m, v(-58, 50, -85), v(-48, 120, 85), body[K]);
	trainBox(m, v(48, 50, -85), v(58, 120, 85), body[K]);
	trainBox(m, v(-60, 118, -97), v(60, 126, 97), trim);
	// presents in it
	const Rgb paper[] = {{220, 40, 50}, {60, 160, 90}, {250, 250, 245}};
	for (int i = 0; i < 2; i++) {
		const float z = i ? 35.0f : -40.0f, s = i ? 36.0f : 42.0f;
		trainBox(m, v(-s, 50, z - s), v(s, 50 + 2 * s, z + s), paper[(K + i) % 3]);
		trainBox(m, v(-s - 1, 50, z - 5), v(s + 1, 51 + 2 * s, z + 5), gold);
	}
}
void julmustBottle(Mesh& m)
{
	const Rgb drink = {58, 26, 16}, label = {200, 30, 36}, band = {245, 238, 220}, cap = {214, 34, 40};
	std::vector<V> c;
	std::vector<float> r;
	const float ys[] = {0, 8, 30, 60, 175, 205, 235, 262, 285, 300};
	const float rs[] = {34, 44, 46, 44, 44, 40, 28, 18, 15, 15};
	for (int k = 0; k < 10; k++)
		c.push_back(v(0, ys[k], 0)), r.push_back(rs[k]);
	m.tube(c, r, drink, 16);
	for (int k = 0; k < 5; k++) // the foot's lobes
		m.sphere(v(30 * cosf(k * 1.2566f), 12, 30 * sinf(k * 1.2566f)), 18, drink, 8, 4);
	m.cylinder(v(0, 70, 0), v(0, 168, 0), 46.5f, 46.5f, label, 18);  // the label
	m.cylinder(v(0, 140, 0), v(0, 158, 0), 47.2f, 47.2f, band, 18); // its white band (the name's)
	m.cylinder(v(0, 76, 0), v(0, 82, 0), 47.2f, 47.2f, kSoldierGold, 18);
	m.cylinder(v(0, 100, 46), v(0, 132, 47), 1, 1, kLeaf, 3);
	m.tri(v(-14, 96, 47.5f), v(14, 96, 47.5f), v(0, 134, 47.5f), kLeaf); // a little tree on it
	m.tri(v(-10, 112, 47.6f), v(10, 112, 47.6f), v(0, 138, 47.6f), kLeafDark);
	m.cylinder(v(0, 298, 0), v(0, 322, 0), 18, 18, cap, 12); // the cap
	m.cylinder(v(0, 296, 0), v(0, 300, 0), 21, 21, cap, 12);
	m.sphere(v(14, 230, 24), 9, Rgb{255, 255, 255}, 6, 4); // a shine on the plastic
}
// an icicle hanging from its top (0) down to its tip (-340), ridged
void icicleMesh(Mesh& m)
{
	m.cylinder(v(0, 0, 0), v(0, -200, 0), 48, 30, Rgb{205, 235, 255}, 8);
	m.cylinder(v(0, -200, 0), v(0, -340, 0), 30, 1, Rgb{230, 248, 255}, 8);
	m.cylinder(v(14, -20, 10), v(14, -150, 10), 18, 1, Rgb{190, 225, 250}, 6);
	m.cylinder(v(-16, -20, -6), v(-16, -120, -6), 16, 1, Rgb{190, 225, 250}, 6);
	m.cylinder(v(0, 4, 0), v(0, 0, 0), 60, 50, Rgb{240, 250, 255}, 8);
}
// the magic ladle that scoops the plastic: its bowl at 0, its handle up and back
void magicLadle(Mesh& m)
{
	m.sphere(v(0, 0, 0), 95, kSteel, 12, 6);
	m.cylinder(v(0, 60, -40), v(0, 720, -260), 14, 14, kSteel, 8);
	m.sphere(v(0, 725, -262), 22, kFactoryRed, 8, 5);
}
// ---- the magic trees growing and felled (Dec 11): a stump left after the felling, the crown in three tiers (each
// popping out as the tree grows) and the star on top, a chip of wood flying off the axe
void treeStump(Mesh& m)
{
	m.cylinder(v(0, -10, 0), v(0, 80, 0), 66, 62, kBark, 12);
	m.cylinder(v(0, 80, 0), v(0, 82, 0), 60, 60, kWoodPale, 12);
	m.cylinder(v(0, 82, 0), v(0, 83, 0), 36, 36, Rgb{196, 156, 110}, 12); // its rings
	m.cylinder(v(0, 83, 0), v(0, 84, 0), 14, 14, kWoodPale, 8);
	for (int k = 0; k < 4; k++)
		m.cylinder(v(0, 30, 0), v(95 * cosf(k * 1.57f + 0.4f), -5, 95 * sinf(k * 1.57f + 0.4f)), 28, 9, kBark, 6);
}
template <int K> void crownTier(Mesh& m)
{
	static const float y0[3] = {250, 470, 690}, y1[3] = {660, 860, 1060}, r[3] = {310, 245, 180};
	m.cylinder(v(0, y0[K], 0), v(0, y1[K], 0), r[K], 10 - K * 2.0f, K == 1 ? kLeafDark : kLeaf, 14);
	const float fruit[][3] = {{220, 320, 60}, {-160, 340, 170}, {40, 300, -230}, {150, 540, -90}, {-140, 560, -70}, {60, 760, 120}, {-70, 780, -80}};
	for (int k = 0; k < 7; k++)
		if ((K == 0 && k < 3) || (K == 1 && k >= 3 && k < 5) || (K == 2 && k >= 5))
			m.sphere(v(fruit[k][0], fruit[k][1], fruit[k][2]), 24, k % 2 ? kMagicGold : Rgb{240, 120, 200}, 8, 5);
}
void crownStar(Mesh& m) { m.sphere(v(0, 1075, 0), 40, kMagicGold, 10, 6); }
void woodChip(Mesh& m) { presentBox(m, v(0, 0, 0), v(16, 5, 10), kWoodPale), presentBox(m, v(0, 5.5f, 0), v(14, 1, 8), kBark); }

// ---- the candy machine (Dec 11, "Candy machine N" on Santa's Workshop's magic floor): a striped pink cabinet (the
// level's own solid box under it, 720 x 1000 x 620, for Mario to stand on), a glass dome of tumbling sweets, a crank
// wheel on its right, a chimney behind; a chute from its spout carries each sweet up onto the belt. Its front +z.
const Rgb kCandyPink = {240, 130, 180}, kCandyWhite = {252, 250, 248}, kCandyRed = {220, 32, 44}, kCandyWrap = {255, 236, 170};
const Rgb kCandy[4] = {{230, 40, 60}, {250, 200, 60}, {80, 200, 110}, {150, 110, 235}};
void candyCabinet(Mesh& m)
{
	presentBox(m, v(0, 500, 0), v(372, 500, 322), kCandyPink);
	for (int k = 0; k < 3; k++)
		presentBox(m, v(0, 140.0f + k * 360, 0), v(376, 24, 326), kCandyRed);
	for (int sx = -1; sx <= 1; sx += 2)
		for (int sz = -1; sz <= 1; sz += 2)
			for (int k = 0; k < 10; k++) // candy-cane corners
				m.cylinder(v(sx * 372.0f, k * 100.0f, sz * 322.0f), v(sx * 372.0f, k * 100.0f + 100, sz * 322.0f), 42, 42, k % 2 ? kCandyWhite : kCandyRed, 10);
	presentBox(m, v(0, 680, 326), v(170, 130, 6), kCandyWhite); // the hatch, a heart of sweets on it
	m.sphere(v(-40, 700, 334), 46, kCandyRed, 10, 6), m.sphere(v(40, 700, 334), 46, kCandyRed, 10, 6);
	m.tri(v(-86, 690, 336), v(86, 690, 336), v(0, 600, 336), kCandyRed);
	m.cylinder(v(0, 900, 300), v(0, 960, 430), 80, 70, kMagicGold, 14); // the spout
	m.cylinder(v(0, 1000, 0), v(0, 1070, 0), 330, 330, kMagicGold, 24);  // the dome's foot
	for (int k = 0; k < 8; k++) { // the glass dome: thin golden ribs
		const float a = k * kPi / 4;
		std::vector<V> c;
		std::vector<float> r;
		for (int j = 0; j <= 8; j++) {
			const float b = j / 8.0f * kPi / 2;
			c.push_back(v(cosf(a) * cosf(b) * 310, 1070 + sinf(b) * 300, sinf(a) * cosf(b) * 310)), r.push_back(9);
		}
		m.tube(c, r, kMagicGold, 6);
	}
	m.cylinder(v(0, 1365, 0), v(0, 1395, 0), 90, 60, kCandyRed, 14);
	m.sphere(v(0, 1430, 0), 50, kCandyWhite, 10, 6);
	for (int k = 0; k < 6; k++) { // a striped pipe up from the dome to the chute's spout, the sweets carried up it
		const float f0 = k / 6.0f, f1 = (k + 1) / 6.0f;
		m.cylinder(v(0, 1400 + 240 * f0, 120 * f0 * f0), v(0, 1400 + 240 * f1, 120 * f1 * f1), 42, 42, k % 2 ? kCandyWhite : kCandyRed, 10);
	}
	m.cylinder(v(0, 1640, 120), v(0, 1680, 130), 60, 50, kMagicGold, 12);
	m.cylinder(v(-220, 1000, -230), v(-220, 1650, -230), 60, 60, kSteel, 12); // the chimney
	m.cylinder(v(-220, 1650, -230), v(-220, 1700, -230), 85, 85, kSteelDark, 12);
	m.cylinder(v(372, 600, 0), v(430, 600, 0), 34, 34, kSteel, 10); // the wheel's axle
	for (int sx = -1; sx <= 1; sx += 2)
		for (int sz = -1; sz <= 1; sz += 2)
			m.sphere(v(sx * 340.0f, 20, sz * 290.0f), 50, kMagicGold, 8, 5);
}
void candyWheel(Mesh& m) // turning about its own x
{
	std::vector<V> c;
	std::vector<float> r;
	for (int k = 0; k <= 24; k++)
		c.push_back(v(0, 230 * cosf(k / 24.0f * 2 * kPi), 230 * sinf(k / 24.0f * 2 * kPi))), r.push_back(22);
	c.back() = c[0];
	m.tube(c, r, kCandyRed, 8, false);
	for (int k = 0; k < 6; k++)
		m.cylinder(v(0, 0, 0), v(0, 220 * cosf(k * kPi / 3), 220 * sinf(k * kPi / 3)), 12, 12, kCandyWhite, 6);
	m.sphere(v(0, 0, 0), 45, kMagicGold, 8, 5);
	m.cylinder(v(0, 230, 0), v(90, 230, 0), 14, 14, kSteel, 6);
	m.sphere(v(95, 230, 0), 30, kCandyWhite, 8, 5);
}
template <int K> void candyBall(Mesh& m) { m.sphere(v(0, 0, 0), 48, kCandy[K], 8, 5), m.sphere(v(15, 18, 22), 12, kCandyWhite, 6, 3); }
// the chute from the spout to over the belt: along +y from 0 to 1 (drawn stretched), its floor on +z (downward as it lies)
void candyChute(Mesh& m)
{
	presentBox(m, v(0, 0.5f, 48), v(80, 0.5f, 8), kCandyWhite);
	for (int sx = -1; sx <= 1; sx += 2)
		presentBox(m, v(sx * 84.0f, 0.5f, 20), v(8, 0.5f, 36), kCandyRed);
}
// what the machine makes, riding the belt (along z): a candy cane, a lollipop, a wrapped sweet, gumdrops
template <int K> void candyItem(Mesh& m)
{
	if (K == 0) {
		std::vector<V> c;
		for (int k = 0; k <= 8; k++)
			c.push_back(v(0, 32, -180 + k * 40.0f));
		for (int k = 1; k <= 6; k++) {
			const float a = k / 6.0f * kPi;
			c.push_back(v(0, 32 + 80 - 80 * cosf(a), 140 + 80 * sinf(a)));
		}
		for (size_t k = 0; k + 1 < c.size(); k++)
			m.cylinder(c[k], c[k + 1], 30, 30, k % 2 ? kCandyWhite : kCandyRed, 10), m.sphere(c[k + 1], 30, k % 2 ? kCandyRed : kCandyWhite, 8, 4);
	} else if (K == 1) {
		for (int k = 0; k < 5; k++)
			m.cylinder(v(0, 20 + k * 1.5f, 0), v(0, 42 + k * 1.5f, 0), 130 - k * 25.0f, 130 - k * 25.0f, k % 2 ? kCandyWhite : kCandy[(k / 2) % 4], 20);
		m.cylinder(v(0, 30, 120), v(0, 30, 360), 11, 11, kCandyWhite, 6);
	} else if (K == 2) {
		std::vector<V> c;
		std::vector<float> r;
		const float zs[] = {-95, -70, -30, 0, 30, 70, 95}, rs[] = {18, 52, 66, 68, 66, 52, 18};
		for (int k = 0; k < 7; k++)
			c.push_back(v(0, 70, zs[k])), r.push_back(rs[k]);
		m.tube(c, r, kCandy[2], 12);
		for (int s = -1; s <= 1; s += 2) {
			m.cylinder(v(0, 70, s * 95.0f), v(0, 70, s * 115.0f), 16, 12, kCandyWrap, 8);
			m.cylinder(v(0, 70, s * 115.0f), v(0, 70, s * 185.0f), 12, 60, kCandyWrap, 10);
		}
		m.cylinder(v(0, 70, -20), v(0, 70, 20), 69, 69, kCandyWhite, 12);
	} else
		for (int k = 0; k < 3; k++) {
			const V at = v(k == 1 ? 70.0f : -60.0f, 0, (k - 1) * 110.0f);
			m.cylinder(at, add(at, v(0, 70, 0)), 62, 46, kCandy[(k + 1) & 3], 12);
			m.sphere(add(at, v(0, 70, 0)), 46, kCandy[(k + 1) & 3], 12, 6);
		}
}
// an elf at work: standing, his hands out in front over the belt; and his bench (a bin of parts on it) behind him
template <int L> void elfWorker(Mesh& m)
{
	const Rgb coat = kElfCoat[L & 1];
	for (int s = -1; s <= 1; s += 2)
		elfLeg(m, v(s * 8.0f, 58, 0), v(s * 8.5f, 32, 1), v(s * 8.5f, 7, 0), v(s * 9.5f, 4, 20), coat);
	elfTorso(m, 54, v(-12, 84, 30), v(12, 84, 30), L);
}
template <int L> void elfWorkerHead(Mesh& m) { elfHead(m, L); }
// the gnomes' wicked toys (Dec 11): glowing red eyes and scowls (a soldier), red eyes and horns (a horse), red eyes and
// sharp teeth (a jack-in-the-box), on the toys' own heads
const Rgb kEvilEye = {255, 40, 30}, kEvilTooth = {240, 240, 225}, kEvilHorn = {40, 30, 36};
void evilSoldierFace(Mesh& m)
{
	for (int s = -1; s <= 1; s += 2) {
		m.sphere(v(8.0f * s, 146, 22), 4.5f, kEvilEye, 6, 4);
		m.cylinder(v(3.0f * s, 151, 23), v(14.0f * s, 156, 20), 2, 2, kSoldierBlack, 5); // brows, down in the middle
	}
}
void evilHorseFace(Mesh& m)
{
	for (int s = -1; s <= 1; s += 2) {
		m.sphere(v(21.0f * s, 264, 166), 7, kEvilEye, 6, 4);
		m.cylinder(v(9.0f * s, 278, 150), v(14.0f * s, 330, 158), 9, 1, kEvilHorn, 8);
	}
}
void evilJackFace(Mesh& m)
{
	for (int s = -1; s <= 1; s += 2) {
		m.sphere(v(14.0f * s, 64, 35), 8, kEvilEye, 6, 4);
		m.cylinder(v(4.0f * s, 72, 38), v(22.0f * s, 78, 30), 2.5f, 2.5f, kSoldierBlack, 5);
	}
	for (int k = -3; k <= 3; k++) // a grin of sharp teeth
		m.tri(v(k * 5.0f - 2.5f, 34 - k * k * 0.3f, 39), v(k * 5.0f + 2.5f, 34 - k * k * 0.3f, 39), v(k * 5.0f, 27 - k * k * 0.3f, 40), kEvilTooth);
}
// a gnome at a workbench (not one to fight: building the gnomes' toys), as the enemies look, his arms out in front
static void gnomeArmsOut(Mesh& m, float up)
{
	float t[3][4];
	const float S = kGnomeScale;
	const float id[3][4] = {{S, 0, 0, 0}, {0, S, 0, up}, {0, 0, S, 0}};
	m.xf = id, gnomeBody(m);
	for (int s = -1; s <= 1; s += 2) {
		const float leg[3][4] = {{S, 0, 0, kHipX * s * S}, {0, S, 0, kHipY * S + up}, {0, 0, S, 0}};
		m.xf = leg, gnomeLeg(m, s);
		// the arm raised forward: its own y (down) turned to point ahead (z)
		const float c = cosf(1.25f), sn = sinf(1.25f);
		t[0][0] = S, t[0][1] = 0, t[0][2] = 0, t[0][3] = kShoulderX * s * S;
		t[1][0] = 0, t[1][1] = c * S, t[1][2] = -sn * S, t[1][3] = kShoulderY * S + up;
		t[2][0] = 0, t[2][1] = -sn * S, t[2][2] = c * S, t[2][3] = 0;
		const float (*arm)[4] = t;
		m.xf = arm, gnomeArm(m, s);
	}
	m.xf = 0;
}
void gnomeWorker(Mesh& m)
{
	const float up = 70; // on a crate, to reach over the belt's rail
	presentBox(m, v(0, up / 2, 0), v(52, up / 2, 46), kWoodPale);
	presentBox(m, v(0, up - 2, 0), v(54, 3, 48), kBark);
	gnomeArmsOut(m, up);
}
void gnomeLumberjack(Mesh& m) { gnomeArmsOut(m, 0); } // (felling the magic trees in episode 2)
void workBench(Mesh& m)
{
	presentBox(m, v(0, 76, 0), v(150, 8, 230), kWoodPale);
	for (int sx = -1; sx <= 1; sx += 2)
		for (int sz = -1; sz <= 1; sz += 2)
			presentBox(m, v(sx * 130.0f, 34, sz * 210.0f), v(9, 34, 9), kRifleWood);
	presentBox(m, v(0, 106, -100), v(100, 22, 80), kFactoryRed); // a bin
	for (int k = 0; k < 5; k++)
		m.sphere(v(-60 + k * 30.0f, 130, -100 + (k % 2) * 30.0f), 18, kPlastic[k & 3], 6, 4);
	presentBox(m, v(0, 96, 120), v(36, 12, 50), kSoldierRed);  // a toy waiting
	m.cylinder(v(60, 87, 100), v(60, 87, 170), 7, 7, kRifleWood, 6); // a little hammer
	presentBox(m, v(60, 89, 176), v(12, 12, 20), kSteel);
}
// Santa's sleigh (the "Sleigh" marker; "Tipped sleigh": knocked over on its side, the sack and the presents
// spilled out on the snow): its frame x right, y up, z forward, the runners on the ground at y 0, as big as
// Christmas Mountain's (two thousand units long).
const Rgb kSleighRed = {200, 26, 40}, kSleighDark = {150, 18, 30}, kSleighGold = {236, 190, 64}, kSack = {176, 132, 86},
          kSackDark = {130, 94, 60}, kSeat = {120, 22, 40};
// (mini: the little race sled's: its runners curling up into the body's front rail, and its seat down on the floor, as
// Mario sits low)
static void sleighBody(Mesh& m, bool mini = false)
{
	presentBox(m, v(0, 300, -50), v(420, 140, 800), kSleighRed);       // the body, its floor inside
	for (int sd = -1; sd <= 1; sd += 2) { // and its sides up to the rails
		presentBox(m, v(sd * 405.0f, 470, -50), v(15, 40, 800), kSleighRed);
		presentBox(m, v(0, 470, -50 + sd * 785.0f), v(420, 40, 15), kSleighRed);
	}
	for (int sd = -1; sd <= 1; sd += 2) { // gold rails round the top (open: the floor inside, red, lower)
		presentBox(m, v(sd * 420.0f, 528, -50), v(26, 18, 820), kSleighGold);
		presentBox(m, v(0, 528, -50 + sd * 800.0f), v(440, 18, 26), kSleighGold);
	}
	for (int sd = -1; sd <= 1; sd += 2) // and round the foot
		presentBox(m, v(sd * 425.0f, 170, -50), v(12, 14, 810), kSleighGold), presentBox(m, v(0, 170, -50 + sd * 805.0f), v(432, 14, 12), kSleighGold);
	presentBox(m, v(0, 760, -780), v(420, 260, 90), kSleighRed);       // the seat's back, high
	presentBox(m, v(0, 1030, -780), v(440, 20, 110), kSleighGold);
	if (mini)
		presentBox(m, v(0, 470, -560), v(380, 30, 160), kSeat);        // the seat, velvet, on the floor
	else
		presentBox(m, v(0, 560, -560), v(380, 40, 160), kSeat);        // the seat, velvet
	// the front: rising and curling back over
	std::vector<V> c;
	std::vector<float> r;
	for (int s = -1; s <= 1; s += 2) {
		c.clear(), r.clear();
		c.push_back(v(s * 380.0f, 30, -950)), r.push_back(32);           // a runner, curling up at the front
		c.push_back(v(s * 380.0f, 25, 200)), r.push_back(32);
		if (mini) { // up and back into the front rail
			c.push_back(v(s * 380.0f, 35, 600)), r.push_back(32);
			c.push_back(v(s * 380.0f, 120, 820)), r.push_back(31);
			c.push_back(v(s * 380.0f, 300, 930)), r.push_back(30);
			c.push_back(v(s * 380.0f, 470, 900)), r.push_back(29);
			c.push_back(v(s * 380.0f, 530, 805)), r.push_back(28);
		} else {
			c.push_back(v(s * 380.0f, 40, 700)), r.push_back(32);
			c.push_back(v(s * 380.0f, 140, 1000)), r.push_back(30);
			c.push_back(v(s * 380.0f, 340, 1080)), r.push_back(28);
			c.push_back(v(s * 380.0f, 520, 1000)), r.push_back(26);
			c.push_back(v(s * 380.0f, 560, 860)), r.push_back(24);
			c.push_back(v(s * 380.0f, 470, 790)), r.push_back(22);
		}
		m.tube(c, r, kSleighGold, 10);
		for (int k = 0; k < 3; k++) // struts up to the body
			m.cylinder(v(s * 380.0f, 30, -650 + k * 520.0f), v(s * 380.0f, 170, -650 + k * 520.0f), 22, 22, kSleighGold, 8);
		c.clear(), r.clear();                                           // the body's front curl
		c.push_back(v(s * 300.0f, 520, 650)), r.push_back(60);
		c.push_back(v(s * 300.0f, 700, 860)), r.push_back(55);
		c.push_back(v(s * 300.0f, 880, 840)), r.push_back(48);
		c.push_back(v(s * 300.0f, 930, 700)), r.push_back(38);
		c.push_back(v(s * 300.0f, 860, 610)), r.push_back(30);
		m.tube(c, r, kSleighRed, 12);
		m.sphere(v(s * 300.0f, 850, 600), 34, kSleighGold, 10, 6);
	}
	presentBox(m, v(0, 560, 700), v(310, 120, 60), kSleighRed);         // between the curls
	for (int s = -1; s <= 1; s += 2) // gold swirls on the sides
		for (int k = 0; k < 3; k++)
			m.sphere(v(s * 424.0f, 360, -520 + k * 420.0f), 46, kSleighGold, 10, 6), m.sphere(v(s * 430.0f, 360, -520 + k * 420.0f), 26, kSleighDark, 8, 5);
}
// the sack of presents (its bottom at the origin), and a present of `size` (one of the coins' three looks)
static void sack(Mesh& m, float open)
{
	ellipsoid(m, v(0, 300, 0), 330, 300, 300, kSack, 16, 11);
	m.cylinder(v(0, 560, 0), v(0, 640 + open * 60, 0), 120, 150 + open * 60, kSack, 14); // its neck, tied (or open)
	m.cylinder(v(0, 560, 0), v(0, 600, 0), 130, 130, kSackDark, 14);
	for (int k = 0; k < 5; k++) // gathered folds
		m.cylinder(v(cosf(k * 1.26f) * 200, 120, sinf(k * 1.26f) * 200), v(cosf(k * 1.26f) * 120, 560, sinf(k * 1.26f) * 120), 30, 20, kSackDark, 6);
}
static void bigPresent(Mesh& m, V at, float size, float yaw, float tilt, int kind)
{
	// turned `yaw` about y, then tipped `tilt` about its own x; its middle `size` above `at` (half its side `size`)
	const float k = size / kPresentHalf, c = cosf(yaw) * k, s = sinf(yaw) * k, ct = cosf(tilt), st = sinf(tilt);
	const float t[3][4] = {{c, s * st, s * ct, at.x}, {0, k * ct, -k * st, at.y + size}, {-s, c * st, c * ct, at.z}};
	const float (*was)[4] = m.xf;
	if (was) { // through the mesh's frame as well
		float both[3][4];
		for (int i = 0; i < 3; i++)
			for (int j = 0; j < 4; j++)
				both[i][j] = was[i][0] * t[0][j] + was[i][1] * t[1][j] + was[i][2] * t[2][j] + (j == 3 ? was[i][3] : 0);
		m.xf = both;
		present(m, kind);
	}
	else {
		m.xf = t;
		present(m, kind);
	}
	m.xf = was;
}
// A nozzle box wrapped as a present: two gold ribbons round it (following its bevelled sides: faces at +-102.8,
// bevels to 77 at the bottom (0) and top (205), from nozzlebox.bmd), a bow and a sprig of holly on top.
const Rgb kRibbon = {236, 190, 60}, kRibbonDark = {200, 150, 40};
void nozzleWrap(Mesh& m)
{
	static const float kProfile[8][2] = {{-77, -1}, {77, -1}, {104, 25}, {104, 180}, {77, 207}, {-77, 207}, {-104, 180}, {-104, 25}};
	for (int turn = 0; turn < 2; turn++) {
		const float t[3][4] = {{turn ? 0.0f : 1.0f, 0, turn ? 1.0f : 0.0f, 0}, {0, 1, 0, 0}, {turn ? -1.0f : 0.0f, 0, turn ? 0.0f : 1.0f, 0}};
		m.xf = t;
		for (int i = 0; i < 8; i++) {
			const float* a = kProfile[i];
			const float* b = kProfile[(i + 1) % 8];
			const float w = turn ? 17.0f : 19.0f, o = turn ? 1.5f : 0.0f; // the second one just outside the first
			const float ax = a[0] * (1 + o / 100), ay = a[1] + (a[1] > 100 ? o : -o), bx = b[0] * (1 + o / 100), by = b[1] + (b[1] > 100 ? o : -o);
			m.quad(v(ax, ay, w), v(bx, by, w), v(bx, by, -w), v(ax, ay, -w), kRibbon);
			m.quad(v(ax, ay, -w), v(bx, by, -w), v(bx, by, w), v(ax, ay, w), kRibbon);
		}
	}
	m.xf = 0;
	// the bow: two loops, a knot, two tails
	for (int s = -1; s <= 1; s += 2) {
		ellipsoid(m, v(s * 34.0f, 226, s * 6.0f), 32, 18, 13, kRibbon, 10, 6);
		ellipsoid(m, v(s * 30.0f, 224, s * 18.0f), 18, 22, 12, kRibbonDark, 8, 5);
		m.cylinder(v(s * 6.0f, 210, 6), v(s * 40.0f, 209, 46), 7, 5, kRibbon, 6);
	}
	m.sphere(v(0, 222, 0), 13, kRibbonDark, 10, 6);
	// holly by it: three leaves and berries
	for (int k = 0; k < 3; k++) {
		const float a = 2.3f + k * 0.8f;
		ellipsoid(m, v(cosf(a) * 46, 211, sinf(a) * 46), 26, 4, 12, Rgb{30, 120, 55}, 8, 3);
	}
	for (int k = 0; k < 3; k++)
		m.sphere(v(-30.0f + k * 9, 216, -30.0f + (k % 2) * 8), 6, Rgb{210, 30, 40}, 6, 4);
}
// the little sleigh Mario rides in the race: Santa's, empty for him to sit in, two presents up at its front
void sleighMini(Mesh& m)
{
	sleighBody(m, true);
	bigPresent(m, v(-180, 440, 450), 120, 0.3f, 0, 0);
	bigPresent(m, v(190, 440, 480), 100, -0.5f, 0, 1);
}
void sleighUpright(Mesh& m)
{
	sleighBody(m);
	const float t[3][4] = {{1, 0, 0, 0}, {0, 1, 0, 440}, {0, 0, 1, -330}};
	m.xf = t, sack(m, 0), m.xf = 0;
	bigPresent(m, v(-220, 440, 250), 150, 0.3f, 0, 0);
	bigPresent(m, v(230, 440, 330), 120, -0.5f, 0, 1);
	bigPresent(m, v(40, 740, 260), 100, 0.9f, 0.2f, 2);
}
void sleighTipped(Mesh& m)
{
	// on its right side: turned about its length so its top faces -x, lying on the snow
	const float a = 1.62f, ca = cosf(a), sa = sinf(a);
	const float t[3][4] = {{ca, -sa, 0, -40}, {sa, ca, 0, 430}, {0, 0, 1, 0}};
	m.xf = t, sleighBody(m), m.xf = 0;
	// the sack thrown out, lying open on its side, presents tumbling out of it and all about
	const float s1[3][4] = {{0, -1, 0, -1250}, {1, 0, 0, 300}, {0, 0, 1, -350}};
	m.xf = s1, sack(m, 1), m.xf = 0;
	static const float kSpill[][6] = {{-1950, 0, -200, 120, 0.4f, 0},   {-2250, 0, 150, 90, 1.2f, 0.4f},  {-1750, 0, 420, 100, 2.0f, 0},
	                                  {-2500, 0, -500, 80, 0.7f, 0.9f}, {-1500, 0, -900, 110, 2.6f, 0},   {-2050, 0, -1000, 70, 0.2f, 1.2f},
	                                  {-900, 0, 900, 95, 1.0f, 0.3f},   {-2700, 0, 600, 75, 2.9f, 0},     {-1300, 0, 1300, 85, 0.5f, 0.6f},
	                                  {-600, 0, -1350, 100, 1.9f, 0},   {-2900, 0, -150, 65, 0.1f, 1.57f}, {-1600, 210, -150, 70, 0.8f, 0.5f}};
	for (size_t i = 0; i < sizeof kSpill / sizeof kSpill[0]; i++)
		bigPresent(m, v(kSpill[i][0], kSpill[i][1], kSpill[i][2]), kSpill[i][3] * 1.5f, kSpill[i][4], kSpill[i][5], (int)(i % 3));
}
void santaArm(Mesh& m, int side)
{
	V hand = v(14.0f * side, -58, 8);
	m.sphere(v(0, 0, 0), 15, kSanta, 10, 6);
	m.cylinder(v(0, 0, 0), mul(hand, 0.8f), 15, 13, kSanta, 12);
	m.cylinder(mul(hand, 0.78f), mul(hand, 0.9f), 15, 15, kFur, 12); // a furry cuff
	m.sphere(hand, 11, kFur, 10, 6);
}

// a closed ring of points (an ellipse round y): side half-width a, front z0 + b, back z0 - b2, at height y,
// the front `lift` higher than the back
void ringTube(Mesh& m, float y, float a, float z0, float b, float b2, float lift, float r, Rgb col, int seg = 32)
{
	std::vector<V> c;
	std::vector<float> rr;
	for (int i = 0; i <= seg; i++) {
		float t = 2 * kPi * i / seg, co = cosf(t);
		c.push_back(v(a * sinf(t), y + lift * co, z0 + (co > 0 ? b : b2) * co));
		rr.push_back(r);
	}
	m.tube(c, rr, col, 10, false);
}
// Santa's hat over Mario's cap: a fur brim round it (the cap's peak still shows under it in front), a soft
// red cone flopping back, a fur pom-pom at its end
void costumeHat(Mesh& m, Rgb body, bool bell)
{
	m.light = norm(v(0.2f, 0.9f, 0.4f));
	ringTube(m, 119, 30.5f, -5.5f, 30, 30, 8, 5.5f, kFur, 40);
	std::vector<V> c;
	std::vector<float> r;
	const int n = 14;
	for (int i = 0; i <= n; i++) {
		float t = (float)i / n;
		c.push_back(v(6 * t * t, 121 + 46 * t - 20 * t * t, -5 - 8 * t - 36 * t * t));
		r.push_back(31 * (1 - t) * (1 - 0.25f * t) + 4 * t);
	}
	m.tube(c, r, body, 22);
	if (bell) { // a little gold bell at its end, its mouth down
		V tip = c.back();
		m.cylinder(add(tip, v(0, 1, 0)), add(tip, v(0, -7, 0)), 3, 6.5f, kGold, 12);
		m.sphere(add(tip, v(0, -7.5f, 0)), 1.6f, Rgb{150, 110, 30}, 8, 6);
	} else
		m.sphere(c.back(), 8.5f, kFur, 14, 9);
	intoFrame(m, kMarioHead);
}
void santaHatMario(Mesh& m) { costumeHat(m, kSanta, false); }
// The retro suit (Super Mario Bros' Mario, where a level has an object named "Retro Mario"): made of blocks like
// pixels, in the 1985 game's colours (a red cap and overalls, a brown shirt). `inside` says which cells of a grid
// `step` wide over the box lo..hi are filled; only a block's faces with no block beside them are made.
const Rgb kRetroRed = {222, 38, 22}, kRetroBrown = {124, 64, 22}, kRetroRedDark = {178, 28, 18}, kRetroBadge = {240, 176, 112}; // (redder than the NES's: Allebale, "too brown")
template <class Inside>
void voxels(Mesh& m, V lo, V hi, float step, Inside inside)
{
	const int nx = (int)ceilf((hi.x - lo.x) / step), ny = (int)ceilf((hi.y - lo.y) / step), nz = (int)ceilf((hi.z - lo.z) / step);
	auto cellAt = [&](int i, int j, int k) { return v(lo.x + (i + 0.5f) * step, lo.y + (j + 0.5f) * step, lo.z + (k + 0.5f) * step); };
	Rgb col;
	auto filled = [&](int i, int j, int k) {
		Rgb c;
		return i >= 0 && j >= 0 && k >= 0 && i < nx && j < ny && k < nz && inside(cellAt(i, j, k), c);
	};
	for (int i = 0; i < nx; i++)
		for (int j = 0; j < ny; j++)
			for (int k = 0; k < nz; k++) {
				if (!inside(cellAt(i, j, k), col))
					continue;
				const float x0 = lo.x + i * step, x1 = x0 + step, y0 = lo.y + j * step, y1 = y0 + step, z0 = lo.z + k * step, z1 = z0 + step;
				if (!filled(i + 1, j, k)) m.quad(v(x1, y0, z0), v(x1, y1, z0), v(x1, y1, z1), v(x1, y0, z1), col);
				if (!filled(i - 1, j, k)) m.quad(v(x0, y0, z1), v(x0, y1, z1), v(x0, y1, z0), v(x0, y0, z0), col);
				if (!filled(i, j + 1, k)) m.quad(v(x0, y1, z0), v(x0, y1, z1), v(x1, y1, z1), v(x1, y1, z0), col);
				if (!filled(i, j - 1, k)) m.quad(v(x0, y0, z0), v(x1, y0, z0), v(x1, y0, z1), v(x0, y0, z1), col);
				if (!filled(i, j, k + 1)) m.quad(v(x0, y0, z1), v(x1, y0, z1), v(x1, y1, z1), v(x0, y1, z1), col);
				if (!filled(i, j, k - 1)) m.quad(v(x1, y0, z0), v(x0, y0, z0), v(x0, y1, z0), v(x1, y1, z0), col);
			}
}
// his cap: his own cap made of blocks (retro_cap_cells.h, from the game's model of it), with a pale badge on its
// front (Allebale, Dec 17: "take the original cap and make it blockier"); his own is left out under it
void retroCap(Mesh& m)
{
	m.light = norm(v(0.2f, 0.9f, 0.4f));
	const V lo = v(kCapLo[0], kCapLo[1], kCapLo[2]);
	const V hi = v(kCapLo[0] + kCapN[0] * kCapStep, kCapLo[1] + kCapN[1] * kCapStep, kCapLo[2] + kCapN[2] * kCapStep);
	voxels(m, lo, hi, kCapStep, [](V p, Rgb& c) {
		const int i = (int)floorf((p.x - kCapLo[0]) / kCapStep), j = (int)floorf((p.y - kCapLo[1]) / kCapStep),
		          k = (int)floorf((p.z - kCapLo[2]) / kCapStep);
		if (i < 0 || j < 0 || k < 0 || i >= kCapN[0] || j >= kCapN[1] || k >= kCapN[2])
			return false;
		const char cell = kCapCells[(i * kCapN[1] + j) * kCapN[2] + k];
		if (cell == '0')
			return false;
		c = cell == '2' ? kRetroBadge : kRetroRed;
		return true;
	});
	intoFrame(m, kMarioHead);
}
// the rest of his clothes made of blocks too (Allebale, Dec 17): his own shirt and trousers, overalls' bib and shoes
// (retro_clothes_cells.h, made from the game's model at rest), one piece a joint, so each moves as that part of him
void retroPiece(Mesh& m, const RetroPiece& r)
{
	m.light = norm(v(0.2f, 0.9f, 0.4f));
	const V lo = v(r.lo[0], r.lo[1], r.lo[2]);
	const V hi = v(r.lo[0] + r.n[0] * kRetroStep, r.lo[1] + r.n[1] * kRetroStep, r.lo[2] + r.n[2] * kRetroStep);
	voxels(m, lo, hi, kRetroStep, [&r](V p, Rgb& c) {
		const int i = (int)floorf((p.x - r.lo[0]) / kRetroStep), j = (int)floorf((p.y - r.lo[1]) / kRetroStep),
		          k = (int)floorf((p.z - r.lo[2]) / kRetroStep);
		if (i < 0 || j < 0 || k < 0 || i >= r.n[0] || j >= r.n[1] || k >= r.n[2])
			return false;
		static const Rgb kCol[5] = {{0, 0, 0}, kRetroRed, kRetroBrown, {84, 56, 18}, {240, 200, 160}};
		const char cell = r.cells[(i * r.n[1] + j) * r.n[2] + k];
		if (cell < '1' || cell > '4')
			return false;
		c = kCol[cell - '0'];
		return true;
	});
	const RestFrame f = {v(r.at[0], r.at[1], r.at[2]), v(r.x[0], r.x[1], r.x[2]), v(r.y[0], r.y[1], r.y[2]), v(r.z[0], r.z[1], r.z[2])};
	intoFrame(m, f);
}
// The elf's: the same hat in green, a bell at its end
const Rgb kElf = {30, 130, 56};
void elfHatMario(Mesh& m) { costumeHat(m, kElf, true); }
// Pointed elf ears over his own (his ears stand out from 22 to 31 at 98 to 117 high, round x 28, z -7): each a
// flat leaf of skin, rounded at its foot and long to a point up, out and back past the hat's brim, cupped on
// its front with a rim round its edge, thin, and the hollow a little darker
void elfEar(Mesh& m, float side)
{
	const V base = v(side * 24.5f, 106, -5.5f);
	const V L = norm(v(side * 0.62f, 0.7f, -0.36f));   // along it, to its point
	V N = norm(v(side * 0.45f, 0.05f, 1));              // the way its front faces: forward and out
	N = norm(sub(N, mul(L, dot(N, L))));
	const V W = cross(N, L);                            // across it
	const float len = 25, wide = 7.5f, thick = 1.6f, cup = 2.2f;
	const Rgb skin = {248, 172, 134}, hollow = {228, 140, 116};
	const int nt = 14, ns = 10;
	auto point = [&](float t, float s, int face) {
		// its outline: a rounded foot, widest a quarter along, then a long curve in to the point
		float w = wide * (t < 0.25f ? 0.7f + 0.3f * sinf(t / 0.25f * kPi / 2) : powf(1 - (t - 0.25f) / 0.75f, 1.25f));
		float edge = 1 - s * s;                          // 0 at its edge, 1 down its middle
		float depth = face ? thick * 0.5f * sqrtf(edge) : -thick * 0.5f * sqrtf(edge);
		float dish  = face ? -cup * edge * sinf(kPi * (0.08f + 0.84f * t)) : 0.0f; // the front cupped in
		float bend  = 2.5f * t * t;                      // its point curling back a little
		return add(add(add(base, mul(L, len * t)), mul(W, w * s)), mul(N, depth + dish - bend));
	};
	for (int face = 0; face < 2; face++)
		for (int i = 0; i < nt; i++)
			for (int k = 0; k < ns; k++) {
				float t0 = (float)i / nt, t1 = (float)(i + 1) / nt, s0 = -1 + 2.0f * k / ns, s1 = -1 + 2.0f * (k + 1) / ns;
				V a = point(t0, s0, face), b = point(t0, s1, face), c = point(t1, s1, face), d = point(t1, s0, face);
				bool inHollow = face == 1 && fabsf((s0 + s1) / 2) < 0.55f && t0 > 0.1f && t1 < 0.85f;
				Rgb col = inHollow ? hollow : skin;
				// both faces outward: the front toward N, the back away from it
				bool flip = face == 0;
				if (flip)
					m.quad(a, b, c, d, col);
				else
					m.quad(a, d, c, b, col);
			}
}
void elfEars(Mesh& m)
{
	m.light = norm(v(0.2f, 0.9f, 0.4f));
	elfEar(m, 1);
	elfEar(m, -1);
	intoFrame(m, kMarioHead);
}

// a black belt with a gold buckle round his waist
void santaBelt(Mesh& m)
{
	m.light = norm(v(0.2f, 0.9f, 0.4f));
	const int seg = 36;
	std::vector<V> lo, hi;
	for (int i = 0; i <= seg; i++) {
		float t = 2 * kPi * i / seg, co = cosf(t);
		float a = 30.0f, z = 2 + (co > 0 ? 24 : 26.5f) * co; // a little outside the shirt all round
		lo.push_back(v(a * sinf(t), 54.5f, z));
		hi.push_back(v(a * sinf(t) * 1.01f, 61.5f, 2 + (z - 2) * 1.01f));
	}
	for (int i = 0; i < seg; i++)
		m.quad(lo[i], lo[i + 1], hi[i + 1], hi[i], kBelt);
	m.cylinder(v(0, 58, 25.2f), v(0, 58, 27.6f), 6, 6, kGold, 4);  // the buckle, square
	m.cylinder(v(0, 58, 27.5f), v(0, 58, 27.9f), 3.2f, 3.2f, kBelt, 4);
	intoFrame(m, kMarioWaist);
}
// white fur round each sleeve's end (the glove starts at 40 out) and each trouser leg's, over the shoe
void santaCuffR(Mesh& m)
{
	m.light = norm(v(0.2f, 0.9f, 0.4f));
	std::vector<V> c;
	std::vector<float> r;
	for (int i = 0; i <= 28; i++) {
		float t = 2 * kPi * i / 28;
		c.push_back(v(-37.5f, 80 + 9.6f * sinf(t), -3.3f + 9.6f * cosf(t)));
		r.push_back(3.4f);
	}
	m.tube(c, r, kFur, 10, false);
	intoFrame(m, kMarioArmR);
}
void santaCuffL(Mesh& m)
{
	m.light = norm(v(0.2f, 0.9f, 0.4f));
	std::vector<V> c;
	std::vector<float> r;
	for (int i = 0; i <= 28; i++) {
		float t = 2 * kPi * i / 28;
		c.push_back(v(37.5f, 80 + 9.6f * sinf(t), -3.3f + 9.6f * cosf(t)));
		r.push_back(3.4f);
	}
	m.tube(c, r, kFur, 10, false);
	intoFrame(m, kMarioArmL);
}
void santaLegCuff(Mesh& m, float side, const RestFrame& f)
{
	m.light = norm(v(0.2f, 0.9f, 0.4f));
	std::vector<V> c;
	std::vector<float> r;
	for (int i = 0; i <= 28; i++) {
		float t = 2 * kPi * i / 28;
		c.push_back(v(side * 11.2f + 12.2f * sinf(t), 20.5f, 0.6f + 12.6f * cosf(t)));
		r.push_back(3.8f);
	}
	m.tube(c, r, kFur, 10, false);
	intoFrame(m, f);
}
void santaLegCuffR(Mesh& m) { santaLegCuff(m, -1, kMarioLegR); }
void santaLegCuffL(Mesh& m) { santaLegCuff(m, 1, kMarioLegL); }
// hockey skates on Mario's feet (made in his rest pose under each shoe, carried into his lower leg's frame), and a
// pair for the mod's own players (their feet 9 either side, the blades under them)
static void skateBlade(Mesh& m, float x, float y0, float z0, float z1)
{
	const Rgb boot = {28, 28, 32}, steel = {200, 205, 215};
	presentBox(m, v(x, y0 - 4, (z0 + z1) / 2), v(9, 4, (z1 - z0) / 2 - 4), boot);        // the sole's plate
	for (int k = 0; k < 2; k++)                                                          // the holder's posts
		presentBox(m, v(x, y0 - 10, k ? z1 - 10 : z0 + 10), v(3, 4, 4), boot);
	presentBox(m, v(x, y0 - 17, (z0 + z1) / 2), v(1.6f, 3.5f, (z1 - z0) / 2 + 4), steel); // the blade
}
void marioSkate(Mesh& m, float side, const RestFrame& f)
{
	m.light = norm(v(0.2f, 0.9f, 0.4f));
	skateBlade(m, side * 11.2f, 0, -10, 24);
	intoFrame(m, f);
}
void marioSkateR(Mesh& m) { marioSkate(m, -1, kMarioLegR); }
void marioSkateL(Mesh& m) { marioSkate(m, 1, kMarioLegL); }
void skatesPair(Mesh& m)
{
	for (int s = -1; s <= 1; s += 2)
		skateBlade(m, s * 9.0f, 0, -8, 26);
}
// Mario's hockey stick: his right hand at his hip, the blade on the ice ahead and a little to his left
void marioStick(Mesh& m)
{
	m.cylinder(v(-22, 78, 10), v(10, 6, 108), 3.5f, 3.5f, Rgb{120, 70, 36}, 6);
	m.cylinder(v(10, 6, 108), v(46, 4, 116), 6, 6, Rgb{30, 30, 34}, 6);
	m.cylinder(v(-19, 70, 20), v(-14, 60, 35), 4.2f, 4.2f, Rgb{30, 30, 34}, 6);
}
// Santa's beard (the "santa_beard" option, Off): one soft, full mass from his sideburns close round his jaw,
// over his mouth and down to a rounded point, its locks waving, off-white and a little grey-blue in the hollows
// between them. A grid round his face (u from one ear to the other) and down (v from where it meets his face
// to its end), made twice, the inside on his face, so it is solid from every side.
// How far his face, neck and chest reach out from his middle line (x 0, z 3), all round (every 10 degrees from
// 100 on his right through his front to 100 on his left) at heights 60 to 100, every 4: found by casting rays
// at ma_mdl1 (his nose and ears left out)
const float kFaceR[21][11] = {
	{26.7f, 26.6f, 26.9f, 21.3f, 21.3f, 21.3f, 21.3f, 21.0f, 17.8f, 20.9f, 21.6f},
	{25.7f, 25.6f, 25.8f, 24.6f, 21.3f, 21.3f, 14.3f, 15.9f, 17.8f, 20.3f, 21.5f},
	{25.1f, 25.0f, 25.2f, 23.5f, 14.0f, 14.0f, 15.7f, 15.7f, 18.4f, 20.3f, 21.6f},
	{25.2f, 25.2f, 24.6f, 23.6f, 21.8f, 19.9f, 17.4f, 17.1f, 18.1f, 20.2f, 21.2f},
	{25.0f, 24.9f, 24.0f, 23.1f, 19.2f, 19.2f, 15.9f, 16.2f, 17.6f, 20.4f, 21.0f},
	{24.0f, 23.8f, 23.2f, 22.3f, 20.8f, 18.2f, 18.2f, 14.3f, 17.4f, 19.3f, 19.6f},
	{23.7f, 23.5f, 23.1f, 21.6f, 20.1f, 17.8f, 15.4f, 14.2f, 17.0f, 18.5f, 18.9f},
	{23.1f, 22.9f, 22.5f, 21.2f, 19.9f, 17.7f, 6.9f, 14.0f, 17.2f, 18.3f, 18.7f},
	{22.3f, 22.2f, 21.9f, 20.5f, 18.9f, 9.7f, 8.2f, 14.1f, 17.2f, 17.7f, 18.2f},
	{18.4f, 17.7f, 16.8f, 15.0f, 12.3f, 9.1f, 8.8f, 14.8f, 17.5f, 17.7f, 17.7f},
	{19.0f, 18.3f, 17.2f, 14.7f, 12.0f, 8.9f, 8.7f, 15.5f, 18.2f, 18.2f, 18.2f},
	{18.4f, 17.7f, 16.8f, 15.0f, 12.3f, 9.1f, 8.9f, 14.8f, 17.5f, 17.7f, 17.7f},
	{22.3f, 22.2f, 21.9f, 20.5f, 18.9f, 9.7f, 8.2f, 14.1f, 17.2f, 17.7f, 18.2f},
	{23.1f, 22.9f, 22.5f, 21.2f, 19.9f, 17.7f, 6.9f, 14.0f, 17.2f, 18.3f, 18.7f},
	{23.7f, 23.5f, 23.1f, 21.6f, 20.1f, 17.8f, 15.4f, 14.2f, 17.0f, 18.5f, 18.9f},
	{24.0f, 23.8f, 23.2f, 22.3f, 20.8f, 18.2f, 18.2f, 14.3f, 17.4f, 19.3f, 19.6f},
	{25.0f, 24.9f, 24.0f, 23.1f, 19.2f, 19.2f, 15.9f, 16.2f, 17.6f, 20.4f, 21.0f},
	{25.2f, 25.2f, 24.6f, 23.6f, 21.8f, 19.9f, 17.4f, 17.1f, 18.1f, 20.2f, 21.2f},
	{25.1f, 25.0f, 25.2f, 23.5f, 14.0f, 14.0f, 15.6f, 15.6f, 18.4f, 20.3f, 21.6f},
	{25.7f, 25.6f, 25.8f, 24.6f, 21.3f, 21.3f, 14.3f, 15.9f, 17.8f, 20.3f, 21.5f},
	{26.7f, 26.6f, 26.9f, 21.3f, 21.3f, 21.3f, 21.3f, 21.0f, 17.8f, 20.9f, 21.6f}
};
float faceRadius(float th, float y)
{
	float a = (th * 180 / kPi + 100) / 10, h = (y - 60) / 4;
	a = a < 0 ? 0 : (a > 20 ? 20 : a);
	h = h < 0 ? 0 : (h > 10 ? 10 : h);
	int a0 = (int)a, h0 = (int)h;
	int a1 = a0 < 20 ? a0 + 1 : 20, h1 = h0 < 10 ? h0 + 1 : 10;
	float fa = a - a0, fh = h - h0;
	float lo = kFaceR[a0][h0] * (1 - fa) + kFaceR[a1][h0] * fa, hi = kFaceR[a0][h1] * (1 - fa) + kFaceR[a1][h1] * fa;
	return lo * (1 - fh) + hi * fh;
}
// A mouth for him without his moustache (it hid where his mouth would be): closed in a gentle smile,
// lying on his face under his nose (a grid over the crescent, each point
// carried out to his face's surface)
V onFace(float x, float y, float out)
{
	float r = faceRadius(0, y) + out;
	float zz = r * r - x * x;
	return v(x, y, 3 + sqrtf(zz > 1 ? zz : 1.0f));
}
void crescent(Mesh& m, float w, float yTop, float sag, float lift, float yBottom, float out, Rgb col)
{
	// top edge: a smile, its corners `lift` up; bottom edge: `yBottom` deep in the middle
	const int nx = 14, ny = 4;
	for (int i = 0; i < nx; i++)
		for (int k = 0; k < ny; k++) {
			V q[4];
			const int di[4] = {0, 1, 1, 0}, dk[4] = {0, 0, 1, 1};
			for (int c = 0; c < 4; c++) {
				float sx = -1 + 2.0f * (i + di[c]) / nx, t = (float)(k + dk[c]) / ny;
				float x = sx * w, top = yTop - sag * (1 - sx * sx) + lift * sx * sx * sx * sx;
				float bot = top - yBottom * (1 - sx * sx);
				q[c] = onFace(x, top + (bot - top) * t, out);
			}
			m.quad(q[0], q[3], q[2], q[1], col);
		}
}
void marioMouth(Mesh& m)
{
	m.light = norm(v(0, 0.3f, 1));
	// closed, a soft smile: a thin line of the lips meeting, its corners a little up, and the lower lip's
	// pink just under it, higher on his face (under his nose, not at his chin)
	crescent(m, 6.8f, 93.4f, 0.7f, 0.9f, 1.0f, 0.45f, Rgb{132, 52, 50});
	crescent(m, 4.6f, 92.3f, 0.45f, 0.2f, 1.2f, 0.42f, Rgb{232, 140, 126});
	intoFrame(m, kMarioHead);
}

// a point of the beard: its inside (outer 0) on his face, a hair out; its outside thicker in the middle of
// its length and waving in locks
V beardPoint(float u, float vv, float outer)
{
	float th   = u * 1.72f, co = cosf(th), front = co > 0 ? co : 0.0f;
	float top  = 94.0f + 7.0f * (1 - co);              // from the skin under his nose, up to his sideburns
	float len  = 10 + 22 * powf(front, 1.4f);          // longer in front, short by his ears
	float y    = top - vv * len;
	float lock = 1.0f * sinf(u * 26) * (0.35f + vv) + 0.7f * sinf(u * 11 + vv * 7) + 0.5f * sinf(vv * 13 + u * 5);
	float thick = outer * (3.0f + 6.5f * sinf(kPi * (0.1f + 0.8f * vv)) + lock * 0.6f); // fullest below his chin
	thick *= 1 - 0.3f * vv * vv * vv * front;          // rounding off at its point
	// its inside on his skin, and below his chin hanging straight down from it (not in under it to his neck)
	float skin = faceRadius(th, y);
	if (y < 86) {
		float hang = faceRadius(th, 86) - (86 - y) * 0.12f;
		skin = skin > hang ? skin : hang;
	}
	float r    = skin - 0.3f + (thick > 0 ? thick : 0.0f);
	return v(r * sinf(th), y, 3 + r * co + 1.5f * vv * vv * front); // the point a hair forward, on his chest
}
void santaBeard(Mesh& m)
{
	m.light = norm(v(0.2f, 0.7f, 0.7f));
	const int nu = 44, nv = 14;
	for (int layer = 0; layer < 2; layer++) {
		float depth = layer ? 0.0f : 1.0f; // the outside, then the inside against his face
		for (int i = 0; i < nu; i++)
			for (int k = 0; k < nv; k++) {
				float u0 = -1 + 2.0f * i / nu, u1 = -1 + 2.0f * (i + 1) / nu;
				float v0 = (float)k / nv, v1 = (float)(k + 1) / nv;
				V a = beardPoint(u0, v0, depth), b = beardPoint(u1, v0, depth), c = beardPoint(u1, v1, depth),
				  d = beardPoint(u0, v1, depth);
				float groove = 0.5f + 0.5f * sinf((u0 + u1) * 13);   // between locks: a touch darker, bluer
				Rgb col = {(uint8_t)(248 - 26 * groove), (uint8_t)(248 - 22 * groove), (uint8_t)(250 - 12 * groove)};
				if (layer == 0)
					m.quad(a, d, c, b, col);
				else
					m.quad(a, b, c, d, Rgb{214, 218, 228});
			}
	}
	intoFrame(m, kMarioHead);
}
// a white moustache with the beard: two soft locks lying on the skin under his nose (from the middle of it,
// at 95 high, out along his face to the corners of his mouth, curling down there), so it sits under his nose
// and not out in front of it
void santaMoustache(Mesh& m)
{
	m.light = norm(v(0.2f, 0.7f, 0.7f));
	for (int s = -1; s <= 1; s += 2) {
		std::vector<V> c;
		std::vector<float> r;
		for (int i = 0; i <= 12; i++) {
			float t = i / 12.0f, rad = 4.2f * (1 - t) + 1.4f * t;
			float x = s * (1 + 15 * t), y = 95 - 1.0f * t - 6 * t * t * t;
			c.push_back(onFace(x, y, rad * 0.75f));
			r.push_back(rad);
		}
		m.tube(c, r, kFur, 10);
	}
	intoFrame(m, kMarioHead);
}

// His own moustache, gone with the "no_moustache" option or under the beard: it is a piece of its own in his face (ma_mdl1's position
// array, these 31 vertices, on his head joint, as the file has them), folded into one point inside his head,
// and put back after. They are checked first, so a changed model (another character) is left alone.
struct MoustacheVertex {
	int index;
	float at[3];
};
const MoustacheVertex kMoustache[] = {
	{40, {20.1406f, -3.8789f, 16.7422f}},
	{41, {23.2852f, -4.6367f, 13.6523f}},
	{42, {21.3984f, -3.1406f, 14.3281f}},
	{43, {22.3984f, -7.8672f, 12.6328f}},
	{45, {18.9531f, -6.4609f, 17.5117f}},
	{97, {24.6484f, -6.0742f, -7.8008f}},
	{98, {25.6094f, -5.5273f, -4.5781f}},
	{99, {23.9219f, 1.5391f, -7.4609f}},
	{100, {23.4336f, 1.4570f, -9.8945f}},
	{101, {24.2852f, 3.1328f, -5.1953f}},
	{102, {27.0703f, -0.9453f, -5.9688f}},
	{103, {20.1406f, -3.8789f, -16.7422f}},
	{104, {23.2852f, -4.6367f, -13.6523f}},
	{105, {18.9531f, -6.4609f, -17.5117f}},
	{106, {22.3984f, -7.8672f, -12.6328f}},
	{108, {21.3984f, -3.1406f, -14.3281f}},
	{109, {23.6797f, -6.9023f, -10.4688f}},
	{110, {21.9805f, 0.5430f, -12.4492f}},
	{125, {24.2852f, 3.1328f, 5.1953f}},
	{126, {24.7422f, 3.8320f, 2.1875f}},
	{127, {25.6094f, -5.5273f, 4.5781f}},
	{128, {24.7422f, 3.8320f, -2.1875f}},
	{129, {27.0703f, -0.9453f, 5.9688f}},
	{132, {23.9219f, 1.5391f, 7.4609f}},
	{133, {23.4336f, 1.4570f, 9.8945f}},
	{134, {21.9805f, 0.5430f, 12.4492f}},
	{135, {24.6484f, -6.0742f, 7.8008f}},
	{158, {23.6797f, -6.9023f, 10.4688f}},
	{173, {28.3789f, -0.9844f, 0.0000f}},
	{175, {26.7109f, -5.3477f, 0.0000f}},
	{186, {25.1953f, 2.9727f, 0.0000f}},
};
const int kMoustacheCount = (int)(sizeof kMoustache / sizeof kMoustache[0]);
const float kInsideHead[3] = {15, 0, 0}; // (0, 97, 12) in the model: behind his upper lip

// FLUDD wrapped as a present: a gold ribbon round its tank and along its back, a bow where they cross, and a
// sprig of holly beside it. The tank is a drum along FLUDD's x (from -3 to 33), round y -40, z 0, 19 across;
// its back faces -y (away from Mario)
void fluddRibbon(Mesh& m)
{
	m.light = norm(v(0.3f, -0.8f, 0.4f));
	std::vector<V> c;
	std::vector<float> r;
	for (int i = 0; i <= 32; i++) { // round the tank
		float t = 2 * kPi * i / 32;
		c.push_back(v(15, -40 + 20.3f * cosf(t), 20.3f * sinf(t)));
		r.push_back(1.9f);
	}
	m.tube(c, r, kGold, 8, false);
	{ // along its back, following the tank's shape (its radius along x, measured on the model)
		const float px[] = {-2.5f, 3, 8, 12, 15, 18, 22, 25, 27, 29.5f, 32.5f};
		const float pr[] = {10.5f, 16.4f, 18.2f, 18.9f, 18.9f, 18.6f, 17.3f, 15, 13.3f, 15.8f, 15.4f};
		std::vector<V> line;
		std::vector<float> lr;
		for (int i = 0; i < 11; i++) {
			line.push_back(v(px[i], -40 - pr[i] - 1.3f, 0));
			lr.push_back(1.9f);
		}
		m.tube(line, lr, kGold, 8);
	}
	// the bow: two loops and two tails, from the crossing
	V knot = v(15, -61.2f, 0);
	for (int s = -1; s <= 1; s += 2) {
		std::vector<V> loop;
		std::vector<float> lr;
		for (int i = 0; i <= 12; i++) {
			float t = 2 * kPi * i / 12;
			loop.push_back(add(knot, v(4.5f * sinf(t), -3.5f - 3.5f * (1 - cosf(t)) * 0.5f, s * (6 + 6 * (1 - cosf(t)) * 0.5f))));
			lr.push_back(2.3f);
		}
		m.tube(loop, lr, kSanta, 8, false);
		m.cylinder(knot, add(knot, v(-11, -1.5f, s * 5)), 2.2f, 1.4f, kSanta, 6);
	}
	m.sphere(knot, 3.4f, kSanta, 10, 7);
	// holly: two leaves and three berries, beside the bow
	V h = v(23, -58.5f, 5);
	for (int s = -1; s <= 1; s += 2)
		m.cylinder(h, add(h, v(5, -1.5f, s * 6)), 2.6f, 0.4f, kHolly, 6);
	for (int k = 0; k < 3; k++)
		m.sphere(add(h, v(-1 + 1.8f * k, -1.8f, (k - 1) * 1.6f)), 1.5f, Rgb{214, 20, 30}, 8, 6);
	intoFrame(m, kFluddMain);
}

// A snowball, 10 across at size 1 (scaled to each one's drop): lumpy, white, a little blue underneath
void snowball(Mesh& m)
{
	m.light = norm(v(0.3f, 0.9f, 0.3f));
	const int seg = 12, rings = 8;
	for (int i = 0; i < rings; i++)
		for (int k = 0; k < seg; k++) {
			V p[4];
			for (int c = 0; c < 4; c++) {
				int ii = i + (c >= 2), kk = k + (c == 1 || c == 2);
				float a = kPi * ii / rings - kPi / 2, b = 2 * kPi * kk / seg;
				float r = 5 + 0.45f * sinf(a * 5 + b * 3) + 0.3f * cosf(b * 5 - a * 2); // lumps
				if (ii == 0 || ii == rings) r = 5;
				p[c] = v(r * cosf(a) * cosf(b), r * sinf(a), r * cosf(a) * sinf(b));
			}
			Rgb col = i < 2 ? Rgb{214, 224, 240} : Rgb{248, 249, 252};
			m.quad(p[0], p[1], p[2], p[3], col);
		}
}

// Names as the game keeps them (Shift JIS)
const char kDango[] = "\x82\xbe\x82\xf1\x82\xb2\x83\x6e\x83\x80\x83\x4e\x83\x8a"; // だんごハムクリ
const char kMonte[] = "\x83\x82\x83\x93\x83\x65";                                 // モンテ (a Pianta)

// Winter colours for Piantas' clothes, picked by each one's place in the stage
const SmsColor kWinter[] = {0xB81E2AE0u, 0x1E7840E0u, 0x23408CE0u, 0xE8E8EEE0u, 0x7A1830E0u, 0x2F5A2AE0u};

struct Ball {
	SmsObject obj;
	float m[3][4];
	V centre;
	float radius;
};

// ---------------------------------------------------------------- snow: prints, puffs and flakes

// Pictures: a boot pressed into snow, and soft round dots.
// The print is one boot shape (wide toe, narrower arch, round heel), seen as a dip: its floor
// a little shaded, its walls darker, the toe pressed deepest, a faint lip of snow pushed up
// round it, and some grain so it is not a clean sticker.
const int kPrintW = 64, kPrintH = 128;
float smooth01(float a, float b, float x)
{
	float t = (x - a) / (b - a);
	t = t < 0 ? 0 : (t > 1 ? 1 : t);
	return t * t * (3 - 2 * t);
}
float grain(int x, int y)
{
	unsigned h = (unsigned)x * 374761393u + (unsigned)y * 668265263u;
	h = (h ^ (h >> 13)) * 1274126177u;
	return ((h ^ (h >> 16)) & 1023) / 1023.0f; // 0..1
}
std::vector<uint8_t> printPicture()
{
	const int w = kPrintW, h = kPrintH;
	std::vector<uint8_t> px(w * h * 4);
	for (int y = 0; y < h; y++)
		for (int x = 0; x < w; x++) {
			float u = (x + 0.5f) / w * 2 - 1, vv = (y + 0.5f) / h * 2 - 1; // -1..1, the toe at the top
			// half the boot's width along it: toe 0.78, arch 0.52, heel 0.62
			float hw = 0.78f - 0.26f * expf(-((vv - 0.30f) * (vv - 0.30f)) / 0.05f) - 0.16f * smooth01(0.45f, 0.95f, vv);
			float au = fabsf(u) / (hw * 0.80f), av = fabsf(vv) / 0.80f;
			float d = powf(powf(au, 2.6f) + powf(av, 2.6f), 1 / 2.6f); // under 1 inside the boot
			d += (grain(x / 5, y / 5) - 0.5f) * 0.06f;                  // a ragged edge
			float g = grain(x, y) - 0.5f;
			float r, gr, b, a;
			if (d < 1) {
				float wall = smooth01(0.62f, 1.0f, d);                 // 0 on the floor, 1 at the wall
				float toe  = smooth01(0.2f, -0.7f, vv);                // the toe pressed deeper
				float dark = 0.30f + 0.45f * wall + 0.15f * toe;       // how dark: shade of the dip
				r = 150 - 60 * dark, gr = 164 - 58 * dark, b = 205 - 40 * dark;
				a = (0.42f + 0.33f * wall + 0.12f * toe) * (1 + g * 0.35f);
			} else {
				float lip = 1 - smooth01(1.0f, 1.28f, d);              // pushed-up snow round it
				r = 255, gr = 255, b = 255;
				a = 0.30f * lip * (1 + g * 0.5f);
			}
			a = a < 0 ? 0 : (a > 1 ? 1 : a);
			uint8_t* p = &px[(y * w + x) * 4];
			p[0] = (uint8_t)r, p[1] = (uint8_t)gr, p[2] = (uint8_t)b, p[3] = (uint8_t)(a * 255);
		}
	return px;
}

// a puddle seen from above: a ragged round edge, a little darker rim, a soft shine off centre;
// grey, so its corners give it its colour (water, or melted dough)
std::vector<uint8_t> puddlePicture(int w)
{
	std::vector<uint8_t> px(w * w * 4);
	for (int y = 0; y < w; y++)
		for (int x = 0; x < w; x++) {
			float u = (x + 0.5f) / w * 2 - 1, vv = (y + 0.5f) / w * 2 - 1;
			float ang = atan2f(vv, u), r = sqrtf(u * u + vv * vv);
			float edge = 0.78f + 0.08f * sinf(ang * 3 + 0.7f) + 0.05f * sinf(ang * 5 + 2.1f) + 0.03f * sinf(ang * 9);
			float d = r / edge; // under 1 inside
			float a = 1 - smooth01(0.9f, 1.0f, d);
			float rim = smooth01(0.7f, 0.97f, d);
			float sx = u + 0.3f, sy = vv + 0.3f;
			float shine = expf(-(sx * sx + sy * sy) / 0.03f) * 0.5f;
			float c = 205 - 55 * rim + 50 * shine;
			c = c > 255 ? 255 : c;
			uint8_t* p = &px[(y * w + x) * 4];
			p[0] = p[1] = p[2] = (uint8_t)c, p[3] = (uint8_t)(a * (0.8f + 0.2f * rim) * 255);
		}
	return px;
}

std::vector<uint8_t> softDot(int w, float hard)
{
	std::vector<uint8_t> px(w * w * 4);
	for (int y = 0; y < w; y++)
		for (int x = 0; x < w; x++) {
			float u = (x + 0.5f) / w * 2 - 1, vv = (y + 0.5f) / w * 2 - 1;
			float r = sqrtf(u * u + vv * vv), a = r < hard ? 1.0f : (r < 1 ? (1 - r) / (1 - hard) : 0.0f);
			uint8_t* p = &px[(y * w + x) * 4];
			p[0] = 255, p[1] = 255, p[2] = 255, p[3] = (uint8_t)(a * a * 255);
		}
	return px;
}

struct Print {
	V p;
	float yaw, born, size;
};
struct Puff {
	V p;
	float born, size;
};
struct Bomb { // a bauble Bob-omb
	V home, at, target;
	float yaw = 0, phase = 0, wait = 0, speed = 0, turn = 0; // turn: its key
	float fuse = 0;     // lit: seconds left (0 not lit)
	float wet = 0;      // put out by water: sitting it out
	float boom = 0;     // exploding: seconds into it
	float shatter = 0;  // jumped on (or pushed into a wall): seconds into its glass flying apart
	V push = {0, 0, 0}; // pushed by the water: how fast, which way (units a second)
	float vy = 0;       // falling (walked off a roof, Allebale): how fast, units a second
	float gone = 0;     // till it is back home
	int look = 0;       // colour and pattern
	unsigned seed = 1;
};
struct Puddle { // left by a gingerbread man: spreading out, staying a while, then drying away
	V p;
	float born, size, life, yaw, grow;
	uint8_t r, g, b, a;
	V n; // which way it faces: up on the ground, out of a wall he was splatted on
};
struct Flake {
	V at; // where it starts in the box round the camera
	float fall, sway, size, phase;
};

// a quad, corners a b c d (the picture's 0,0 1,0 1,1 0,1), one colour
void quad(std::vector<SmsTexCorner>& out, V a, V b, V c, V d, uint8_t r, uint8_t g, uint8_t bl, uint8_t al)
{
	const V p[6]         = {a, b, c, a, c, d};
	const float uv[6][2] = {{0, 0}, {1, 0}, {1, 1}, {0, 0}, {1, 1}, {0, 1}};
	for (int i = 0; i < 6; i++) {
		SmsTexCorner k;
		k.x = p[i].x, k.y = p[i].y, k.z = p[i].z, k.u = uv[i][0], k.v = uv[i][1];
		k.r = r, k.g = g, k.b = bl, k.a = al;
		out.push_back(k);
	}
}

// ---------------------------------------------------------------- the mod

// ---- Episode 8, Krampus (Allebale, Dec 17): Shadow Mario dressed as Krampus sets the Yule goat alight; it rages at Mario,
// who puts the fire out with FLUDD while dodging it; then the goat knows who did it, and the two of them beat Krampus. ----
#include "shadow_mario_skin.h"
static unsigned gStrawSeed = 7;
static float strawRand()
{
	gStrawSeed = gStrawSeed * 1103515245u + 12345u;
	return ((gStrawSeed >> 8) & 0xFFFF) / 65535.0f;
}
// straw: each face its own shade of a straw yellow, so the goat looks bound of straw (it is not smoothed)
static void strawShade(Mesh& m, size_t from)
{
	for (size_t i = from; i + 2 < m.corners.size(); i += 3) {
		const float f = 0.8f + 0.32f * strawRand();
		for (int k = 0; k < 3; k++) {
			SmsCorner& c = m.corners[i + k];
			c.r = (uint8_t)fminf(255, c.r * f), c.g = (uint8_t)fminf(255, c.g * f), c.b = (uint8_t)fminf(255, c.b * f);
		}
	}
}
const Rgb kStraw = {226, 180, 82}, kStrawDark = {176, 128, 46}, kGoatRed = {200, 22, 32};
// The Yule goat (a giant straw goat, as Gävle's), in its own frame: +z its front, y up, its feet on the ground at 0. Its
// body here; its neck and head (goatHead) and legs (goatLeg) are models of their own, so it can lower its head and run.
void goatBody(Mesh& m)
{
	gStrawSeed = 11;
	m.light = norm(v(0.3f, 0.9f, 0.3f));
	ellipsoid(m, v(0, 600, 0), 220, 230, 470, kStraw, 18, 12);
	ellipsoid(m, v(0, 620, 300), 205, 230, 210, kStraw, 16, 10);   // its chest
	ellipsoid(m, v(0, 610, -320), 215, 220, 200, kStraw, 16, 10);  // its rump
	m.cylinder(v(0, 700, -500), v(0, 610, -640), 46, 12, kStrawDark, 10); // its tail
	strawShade(m, 0);
	const size_t r0 = m.corners.size();
	// red ribbons: round its chest and its rump, and along its back
	for (int s = -1; s <= 1; s += 2) {
		std::vector<V> c;
		std::vector<float> r;
		for (int i = 0; i <= 24; i++) {
			const float a = 2 * kPi * i / 24;
			c.push_back(v(232 * sinf(a), 600 + 242 * cosf(a), s * 250.0f));
			r.push_back(14);
		}
		m.tube(c, r, kGoatRed, 8, false);
	}
	m.cylinder(v(0, 836, -420), v(0, 836, 420), 13, 13, kGoatRed, 8);
	(void)r0;
}
// its neck and head, from where its neck meets its chest (0, 700, 400 in its frame), lowered by turning about x there
void goatHead(Mesh& m)
{
	gStrawSeed = 23;
	m.light = norm(v(0.3f, 0.9f, 0.3f));
	std::vector<V> c;
	std::vector<float> r;
	c.push_back(v(0, -40, -60)), r.push_back(140);
	c.push_back(v(0, 120, 60)), r.push_back(120);
	c.push_back(v(0, 260, 170)), r.push_back(98);
	c.push_back(v(0, 330, 230)), r.push_back(90);
	m.tube(c, r, kStraw, 16);
	ellipsoid(m, v(0, 340, 280), 88, 96, 150, kStraw, 16, 10);   // its head
	m.cylinder(v(0, 320, 380), v(0, 260, 500), 74, 56, kStraw, 14); // its snout
	m.cylinder(v(0, 250, 420), v(0, 150, 440), 30, 4, kStrawDark, 8); // its beard
	for (int s = -1; s <= 1; s += 2) // its ears
		m.cylinder(v(s * 70.0f, 380, 230), v(s * 175.0f, 350, 200), 34, 6, kStraw, 8);
	strawShade(m, 0);
	// its horns: from its brow, up and back, curling out and down behind its ears
	for (int s = -1; s <= 1; s += 2) {
		std::vector<V> hc;
		std::vector<float> hr;
		const V pts[] = {v(40, 410, 270), v(62, 500, 240), v(96, 560, 160), v(140, 560, 50), v(178, 500, -20), v(190, 420, -10), v(170, 370, 40)};
		const int n = sizeof(pts) / sizeof(pts[0]);
		for (int i = 0; i < n; i++)
			hc.push_back(v(s * pts[i].x, pts[i].y, pts[i].z)), hr.push_back(34 - 26.0f * i / (n - 1));
		const size_t h0 = m.corners.size();
		m.tube(hc, hr, kStrawDark, 12);
		strawShade(m, h0);
	}
	// red ribbons round its neck
	for (int k = 0; k < 2; k++) {
		const V at = k ? v(0, 210, 130) : v(0, 40, 0);
		const float rad = k ? 108 : 138;
		std::vector<V> rc;
		std::vector<float> rr;
		const V ax = norm(v(0, 0.8f, 0.6f)), u = v(1, 0, 0), w = cross(ax, u);
		for (int i = 0; i <= 24; i++) {
			const float a = 2 * kPi * i / 24;
			rc.push_back(add(at, add(mul(u, rad * cosf(a)), mul(w, rad * sinf(a))))), rr.push_back(15);
		}
		m.tube(rc, rr, kGoatRed, 8, false);
	}
	// its eyes
	for (int s = -1; s <= 1; s += 2)
		m.sphere(v(s * 66.0f, 372, 352), 15, kCoal, 8, 6);
}
// a leg, from its hip (the origin) down 440 to its hoof, a red ribbon round it
void goatLeg(Mesh& m)
{
	gStrawSeed = 37;
	m.light = norm(v(0.3f, 0.9f, 0.3f));
	std::vector<V> c;
	std::vector<float> r;
	c.push_back(v(0, 40, 0)), r.push_back(92);
	c.push_back(v(0, -220, 10)), r.push_back(70);
	c.push_back(v(0, -400, 0)), r.push_back(62);
	m.tube(c, r, kStraw, 12);
	strawShade(m, 0);
	m.cylinder(v(0, -400, 0), v(0, -440, 6), 66, 70, kStrawDark, 12); // its hoof
	std::vector<V> rc;
	std::vector<float> rr;
	for (int i = 0; i <= 18; i++) {
		const float a = 2 * kPi * i / 18;
		rc.push_back(v(78 * cosf(a), -170, 78 * sinf(a))), rr.push_back(12);
	}
	m.tube(rc, rr, kGoatRed, 8, false);
}
// Krampus's things, on Shadow Mario: each made where it goes on Mario standing at rest (his feet at 0, +z his front),
// drawn on the joint it moves with (by that joint's frame times its inverse bind matrix)
const Rgb kKrFur = {48, 34, 28}, kKrFurTip = {92, 70, 54}, kKrHorn = {62, 54, 48}, kKrHornRing = {96, 86, 74};
// a tuft of shaggy fur: a thin cone from `at` along `dir`
static void furTuft(Mesh& m, V at, V dir, float len, float wide)
{
	const V tip = add(at, mul(dir, len));
	const V u = Mesh::sideOf(dir), w = cross(norm(dir), u);
	for (int k = 0; k < 5; k++) {
		const float a0 = 2 * kPi * k / 5, a1 = 2 * kPi * (k + 1) / 5;
		const V p0 = add(at, add(mul(u, wide * cosf(a0)), mul(w, wide * sinf(a0)))), p1 = add(at, add(mul(u, wide * cosf(a1)), mul(w, wide * sinf(a1))));
		m.tri(p0, p1, tip, k & 1 ? kKrFurTip : kKrFur);
	}
}
// shaggy fur round an upright oval (rx across, rz front to back) from y0 to y1, its tufts hanging out and down
static void furRing(Mesh& m, float cx, float cz, float rx, float rz, float y0, float y1, int around, int rows, float len, float flare)
{
	for (int j = 0; j < rows; j++) {
		const float y = y0 + (y1 - y0) * (j + 0.5f) / rows, t = (float)j / fmaxf(1, rows - 1);
		for (int i = 0; i < around; i++) {
			const float a = 2 * kPi * (i + 0.5f * (j & 1)) / around;
			const float grow = 1 + flare * (1 - t);
			const V at = v(cx + rx * grow * sinf(a), y, cz + rz * grow * cosf(a));
			const V out = norm(v(sinf(a), -1.4f, cosf(a)));
			furTuft(m, at, out, len * (0.8f + 0.4f * strawRand()), len * 0.32f);
		}
	}
}
// his horns: big curled goat's horns out of the sides of his cap, ringed
void krampusHorns(Mesh& m)
{
	m.light = norm(v(0.2f, 0.9f, 0.4f));
	for (int s = -1; s <= 1; s += 2) {
		const V pts[] = {v(16, 140, -2), v(26, 156, -4), v(38, 170, -10), v(52, 178, -22), v(64, 172, -36), v(68, 158, -44), v(62, 146, -40), v(55, 142, -30)};
		const int n = sizeof(pts) / sizeof(pts[0]);
		for (int i = 0; i + 1 < n; i++) {
			std::vector<V> c(2);
			std::vector<float> r(2);
			c[0] = v(s * pts[i].x, pts[i].y, pts[i].z), c[1] = v(s * pts[i + 1].x, pts[i + 1].y, pts[i + 1].z);
			r[0] = 8.5f - 7.0f * i / (n - 1), r[1] = 8.5f - 7.0f * (i + 1) / (n - 1);
			m.tube(c, r, i & 1 ? kKrHornRing : kKrHorn, 10);
		}
	}
}
// his coat: shaggy black fur round his chest and shoulders
void krampusCoat(Mesh& m)
{
	gStrawSeed = 51;
	m.light = norm(v(0.2f, 0.9f, 0.4f));
	ellipsoid(m, v(0, 80, -2), 31, 28, 27, kKrFur, 14, 10);
	furRing(m, 0, -2, 30, 27, 58, 104, 16, 5, 15, 0.15f);
	for (int s = -1; s <= 1; s += 2) // over his shoulders
		furRing(m, s * 30.0f, -2, 9, 12, 96, 108, 7, 2, 12, 0);
}
// his waist and hips: a shaggy skirt of fur, chains round it and down his side with a bell on them
void krampusSkirt(Mesh& m)
{
	gStrawSeed = 57;
	m.light = norm(v(0.2f, 0.9f, 0.4f));
	furRing(m, 0, -2, 31, 27, 34, 62, 18, 4, 17, 0.25f);
	const Rgb steel = {150, 150, 158}, dark = {96, 96, 104}, brass = {210, 170, 60};
	auto link = [&](V c, V along, V up, Rgb col) {
		std::vector<V> lc;
		std::vector<float> lr;
		for (int i = 0; i <= 8; i++) {
			const float a = 2 * kPi * i / 8;
			lc.push_back(add(c, add(mul(along, 4.5f * cosf(a)), mul(up, 2.8f * sinf(a))))), lr.push_back(1.1f);
		}
		m.tube(lc, lr, col, 6, false);
	};
	for (int i = 0; i < 26; i++) { // round his waist
		const float a = 2 * kPi * i / 26;
		const V c = v(38 * sinf(a), 56, -2 + 34 * cosf(a)), along = v(cosf(a), 0, -sinf(a));
		link(c, along, i & 1 ? v(0, 1, 0) : v(sinf(a), 0, cosf(a)), i & 1 ? steel : dark);
	}
	for (int i = 0; i < 7; i++) // down his left side
		link(v(37, 52 - i * 6.0f, 6), v(0, -1, 0), i & 1 ? v(1, 0, 0) : v(0, 0, 1), i & 1 ? steel : dark);
	m.cylinder(v(37, 10, 6), v(37, 2, 6), 3, 7, brass, 10); // the bell
	m.sphere(v(37, 1, 6), 2, dark, 6, 4);
}
// fur on his legs (goat's legs): on his thigh (`lower` 0) or his shin (1), his right (`side` -1) or left (1)
template <int side, int lower>
void krampusLegFur(Mesh& m)
{
	gStrawSeed = 61 + side * 3 + lower;
	m.light = norm(v(0.2f, 0.9f, 0.4f));
	const float x = side * 11.5f;
	if (lower)
		furRing(m, x, -3, 9, 9, 11, 27, 9, 3, 10, 0.1f);
	else
		furRing(m, x, -3, 10, 10, 26, 42, 9, 3, 11, 0.1f);
}
template void krampusLegFur<-1, 0>(Mesh&);
template void krampusLegFur<1, 0>(Mesh&);
template void krampusLegFur<-1, 1>(Mesh&);
template void krampusLegFur<1, 1>(Mesh&);
// his long red tongue, hanging out of his mouth
void krampusTongue(Mesh& m)
{
	m.light = norm(v(0.2f, 0.9f, 0.4f));
	std::vector<V> c;
	std::vector<float> r;
	const V pts[] = {v(0, 104, 24), v(0, 100, 33), v(1, 92, 39), v(2, 82, 40), v(0, 72, 37), v(-2, 65, 33)};
	const float rr[] = {4.5f, 4.8f, 4.6f, 4.2f, 3.6f, 2.4f};
	for (int i = 0; i < 6; i++)
		c.push_back(pts[i]), r.push_back(rr[i]);
	m.tube(c, r, Rgb{204, 40, 56}, 10);
}
// a birch rod in his right hand (at rest his hand is out at x -41, 80 high): a bundle of twigs tied with red
void krampusSwitch(Mesh& m)
{
	gStrawSeed = 71;
	m.light = norm(v(0.2f, 0.9f, 0.4f));
	const V hand = v(-44, 80, -2);
	for (int i = 0; i < 8; i++) {
		const float a = 2 * kPi * i / 8, spread = 1.5f + 5.5f * strawRand();
		const V end = add(hand, v(-70 - 10 * strawRand(), spread * sinf(a), spread * cosf(a)));
		m.cylinder(add(hand, v(10, 1.6f * sinf(a), 1.6f * cosf(a))), end, 1.3f, 0.5f, i & 1 ? Rgb{110, 72, 40} : Rgb{86, 56, 32}, 5);
	}
	m.cylinder(v(-50, 80, -2), v(-55, 80, -2), 4.2f, 4.2f, kGoatRed, 10);
}
// a torch in his left hand (at rest out at x 41): a stick, its head wrapped in rags (the fire is drawn on its tip)
void krampusTorch(Mesh& m)
{
	m.light = norm(v(0.2f, 0.9f, 0.4f));
	m.cylinder(v(36, 80, -2), v(96, 80, -2), 2.4f, 2.8f, Rgb{96, 62, 34}, 8);
	ellipsoid(m, v(98, 80, -2), 7, 6, 6, Rgb{70, 50, 40}, 10, 6);
}
const V kTorchTip = {104, 80, -2}; // (where its fire burns, at rest)
// Shadow Mario's skeleton posed: each joint turned by its rest turn (Rz Ry Rx) and then by the pose's own (x outermost,
// then y, then z: an arm let down by y swings forward and back by x), placed by `root`; his lower foot set on root's
// ground. W: each joint's frame in the world; S: each joint's skin frame (W times its inverse bind matrix), which takes
// a point of him at rest to where it is now.
struct ShPose {
	float a[kShJointCount][3];
	ShPose() { memset(a, 0, sizeof a); }
};
static int shJoint(const char* name)
{
	for (int j = 0; j < kShJointCount; j++)
		if (!strcmp(kShJoints[j].name, name))
			return j;
	return 0;
}
static void mul34(const float A[3][4], const float B[3][4], float out[3][4])
{
	float o[3][4];
	for (int r = 0; r < 3; r++)
		for (int c = 0; c < 4; c++)
			o[r][c] = A[r][0] * B[0][c] + A[r][1] * B[1][c] + A[r][2] * B[2][c] + (c == 3 ? A[r][3] : 0.0f);
	memcpy(out, o, sizeof o);
}
static void rot3(float x, float y, float z, bool restOrder, float R[3][3])
{
	const float cx = cosf(x), sx = sinf(x), cy = cosf(y), sy = sinf(y), cz = cosf(z), sz = sinf(z);
	const float X[3][3] = {{1, 0, 0}, {0, cx, -sx}, {0, sx, cx}}, Y[3][3] = {{cy, 0, sy}, {0, 1, 0}, {-sy, 0, cy}}, Z[3][3] = {{cz, -sz, 0}, {sz, cz, 0}, {0, 0, 1}};
	const float (*a)[3] = restOrder ? Z : X, (*b)[3] = Y, (*c)[3] = restOrder ? X : Z;
	float T[3][3];
	for (int i = 0; i < 3; i++)
		for (int j = 0; j < 3; j++)
			T[i][j] = b[i][0] * c[0][j] + b[i][1] * c[1][j] + b[i][2] * c[2][j];
	for (int i = 0; i < 3; i++)
		for (int j = 0; j < 3; j++)
			R[i][j] = a[i][0] * T[0][j] + a[i][1] * T[1][j] + a[i][2] * T[2][j];
}
void shadowFrames(const float root[3][4], const ShPose& pose, float W[kShJointCount][3][4], float S[kShJointCount][3][4])
{
	for (int j = 0; j < kShJointCount; j++) {
		const ShJoint& J = kShJoints[j];
		float A[3][3], B[3][3], L[3][4];
		rot3(J.r[0], J.r[1], J.r[2], true, A);
		rot3(pose.a[j][0], pose.a[j][1], pose.a[j][2], false, B);
		for (int r = 0; r < 3; r++) {
			for (int c = 0; c < 3; c++)
				L[r][c] = A[r][0] * B[0][c] + A[r][1] * B[1][c] + A[r][2] * B[2][c];
			L[r][3] = J.t[r];
		}
		if (J.parent >= 0)
			mul34(W[J.parent], L, W[j]);
		else
			memcpy(W[j], L, sizeof L);
	}
	// his lower foot on the ground (at rest his feet's joints are 9 up)
	static const int fl = shJoint("jnt_foot_L"), fr = shJoint("jnt_foot_R");
	const float lift = 9.0f - fminf(W[fl][1][3], W[fr][1][3]);
	for (int j = 0; j < kShJointCount; j++) {
		W[j][1][3] += lift;
		mul34(root, W[j], W[j]);
		mul34(W[j], kShJoints[j].inv, S[j]);
	}
}
static V through34(const float M[3][4], V p)
{
	return v(M[0][0] * p.x + M[0][1] * p.y + M[0][2] * p.z + M[0][3], M[1][0] * p.x + M[1][1] * p.y + M[1][2] * p.z + M[1][3],
	         M[2][0] * p.x + M[2][1] * p.y + M[2][2] * p.z + M[2][3]);
}
// his body's triangles where the pose puts them: Shadow Mario's dark blue, a slow sheen running up him as over his goo,
// his eyes glowing; `melt` 0..1 sinks him into a puddle (beaten)
void shadowSkin(const float S[kShJointCount][3][4], std::vector<SmsCorner>& out, float t, float melt, V base)
{
	const int nc = (int)(sizeof(kShCorners) / sizeof(kShCorners[0])), nt = (int)(sizeof(kShTris) / sizeof(kShTris[0]));
	static std::vector<V> P, N;
	P.resize(nc), N.resize(nc);
	for (int i = 0; i < nc; i++) {
		const ShCorner& k = kShCorners[i];
		V p = v(0, 0, 0), n = v(0, 0, 0);
		for (int b = 0; b < 3; b++) {
			const float w = k.w[b];
			if (w <= 0)
				continue;
			const float (&m)[3][4] = S[k.j[b]];
			p = add(p, mul(through34(m, v(k.p[0], k.p[1], k.p[2])), w));
			n = add(n, mul(v(m[0][0] * k.n[0] + m[0][1] * k.n[1] + m[0][2] * k.n[2], m[1][0] * k.n[0] + m[1][1] * k.n[1] + m[1][2] * k.n[2],
			                 m[2][0] * k.n[0] + m[2][1] * k.n[1] + m[2][2] * k.n[2]), w));
		}
		if (melt > 0) { // sinking and spreading into a puddle
			const float h = p.y - base.y, keep = 1 - melt;
			p = v(base.x + (p.x - base.x) * (1 + 1.6f * melt), base.y + h * keep * keep, base.z + (p.z - base.z) * (1 + 1.6f * melt));
		}
		P[i] = p, N[i] = norm(n);
	}
	static const V light = norm(v(0.3f, 0.9f, 0.35f));
	static const Rgb kPart[5] = {{34, 46, 124}, {54, 72, 164}, {42, 56, 142}, {14, 12, 42}, {255, 200, 90}};
	const size_t at = out.size();
	out.resize(at + nt * 3);
	for (int tr = 0; tr < nt; tr++)
		for (int c = 0; c < 3; c++) {
			const int i = kShTris[tr][c];
			const int part = kShCorners[i].part;
			const Rgb col = kPart[part];
			float sh = 1;
			if (part != 4) {
				const float lit = dot(N[i], light);
				sh = 0.5f + 0.5f * (lit > 0 ? lit : 0.0f);
				sh *= 0.9f + 0.18f * sinf((P[i].y - base.y) * 0.09f - t * 3.2f); // (his goo's sheen, running up him)
			}
			SmsCorner& o = out[at + tr * 3 + c];
			o.x = P[i].x, o.y = P[i].y, o.z = P[i].z;
			o.r = (uint8_t)fminf(255, col.r * sh), o.g = (uint8_t)fminf(255, col.g * sh), o.b = (uint8_t)fminf(255, col.b * sh), o.a = 255;
		}
}
// Krampus's poses: 0 lurking (crouched, swaying), 1 sneaking (crouched, creeping), 2 running, 3 laughing (arms up, head
// back), 4 holding his torch out to the goat, 5 lying limp (beaten down: his root turned over), 6 staggering, dizzy;
// `ph` his gait's phase
void krampusPose(int anim, float t, float ph, ShPose& p)
{
	static const int armR1 = shJoint("jnt_arm_R1"), armL1 = shJoint("jnt_arm_L1"), armR2 = shJoint("jnt_arm_R2"), armL2 = shJoint("jnt_arm_L2"),
	                 legR1 = shJoint("jnt_leg_R1"), legL1 = shJoint("jnt_leg_L1"), legR2 = shJoint("jnt_leg_R2"), legL2 = shJoint("jnt_leg_L2"),
	                 chest = shJoint("jnt_chest"), head = shJoint("jnt_head");
	p = ShPose();
	p.a[armR1][1] = -1.25f, p.a[armL1][1] = 1.25f; // arms down by his sides
	p.a[armR2][2] = -0.35f, p.a[armL2][2] = 0.35f;
	const float s = sinf(ph), c = cosf(ph);
	switch (anim) {
	case 0: // lurking: crouched, swaying, the rod twitching
		p.a[legR1][2] = p.a[legL1][2] = -0.55f, p.a[legR2][2] = p.a[legL2][2] = 1.0f;
		p.a[chest][2] = 0.45f + 0.05f * sinf(t * 1.7f), p.a[chest][1] = 0.12f * sinf(t * 0.9f);
		p.a[armR1][0] = 0.5f + 0.15f * sinf(t * 3.1f);
		p.a[head][1] = 0.4f * sinf(t * 0.6f);
		break;
	case 1: // sneaking: crouched, long slow steps
		p.a[legR1][2] = -0.5f + 0.45f * s, p.a[legL1][2] = -0.5f - 0.45f * s;
		p.a[legR2][2] = 1.0f + 0.3f * fmaxf(0, c), p.a[legL2][2] = 1.0f + 0.3f * fmaxf(0, -c);
		p.a[chest][2] = 0.5f, p.a[armR1][0] = 0.3f - 0.3f * s, p.a[armL1][0] = 0.3f - 0.3f * s;
		break;
	case 2: // running
		p.a[legR1][2] = 0.8f * s, p.a[legL1][2] = -0.8f * s;
		p.a[legR2][2] = 0.4f + 0.8f * fmaxf(0, -c), p.a[legL2][2] = 0.4f + 0.8f * fmaxf(0, c);
		p.a[chest][2] = 0.3f, p.a[armR1][0] = -0.7f * s, p.a[armL1][0] = -0.7f * s;
		p.a[armR2][2] = -0.9f, p.a[armL2][2] = 0.9f;
		break;
	case 3: // laughing: arms up, shaking, his head thrown back
		p.a[armR1][1] = 0.7f + 0.15f * sinf(t * 14), p.a[armL1][1] = -0.7f - 0.15f * sinf(t * 14 + 1);
		p.a[armR2][2] = -0.6f, p.a[armL2][2] = 0.6f;
		p.a[chest][2] = -0.25f + 0.06f * sinf(t * 12), p.a[head][2] = -0.35f;
		p.a[legR1][2] = p.a[legL1][2] = -0.15f, p.a[legR2][2] = p.a[legL2][2] = 0.3f;
		break;
	case 4: // his torch held out in front of him
		p.a[armL1][1] = 0, p.a[armL1][2] = -1.35f, p.a[armL2][2] = 0;
		p.a[chest][2] = 0.2f, p.a[legR1][2] = -0.35f, p.a[legL1][2] = 0.2f, p.a[legR2][2] = 0.5f;
		break;
	case 5: // lying limp
		p.a[armR1][1] = -0.6f, p.a[armL1][1] = 0.6f, p.a[legR1][2] = -0.25f, p.a[legL1][2] = 0.15f, p.a[head][1] = 0.6f;
		break;
	case 6: // staggering about, dizzy
		p.a[legR1][2] = 0.4f * s, p.a[legL1][2] = -0.4f * s, p.a[legR2][2] = 0.3f, p.a[legL2][2] = 0.3f;
		p.a[chest][1] = 0.3f * sinf(t * 2.3f), p.a[chest][2] = 0.15f, p.a[head][1] = 0.5f * sinf(t * 3.1f), p.a[head][2] = 0.2f * sinf(t * 2.2f);
		p.a[armR1][1] = -0.6f + 0.3f * s, p.a[armL1][1] = 0.6f + 0.3f * s;
		break;
	}
}
// fire on the goat: a clump of flame tongues rising from `at`, `size` high, flickering
void flameClump(std::vector<SmsCorner>& out, V at, float size, float t, float seed)
{
	auto tri = [&](V a, V b, V c, Rgb ca, Rgb cb, Rgb cc) {
		const V p[3] = {a, b, c};
		const Rgb q[3] = {ca, cb, cc};
		for (int i = 0; i < 3; i++) {
			SmsCorner k;
			k.x = p[i].x, k.y = p[i].y, k.z = p[i].z, k.r = q[i].r, k.g = q[i].g, k.b = q[i].b, k.a = 255;
			out.push_back(k);
		}
	};
	for (int layer = 0; layer < 2; layer++) {
		const float sc = layer ? 0.55f : 1.0f;
		const Rgb base = layer ? Rgb{255, 240, 140} : Rgb{255, 150, 30}, tip = layer ? Rgb{255, 200, 60} : Rgb{220, 40, 10};
		for (int k = 0; k < 6; k++) {
			const float ph = k * 2.39f + layer * 0.7f + seed * 5.1f, a = ph * 1.7f;
			const float r = size * 0.28f * (0.3f + 0.7f * fmodf(ph * 0.618f, 1.0f));
			const V c0 = add(at, v(r * cosf(a), 0, r * sinf(a)));
			const float hgt = sc * size * (0.75f + 0.25f * sinf(t * 7.1f + ph) * sinf(t * 3.3f + ph * 1.7f) + 0.15f * sinf(t * 11 + ph * 2.3f));
			const float wid = sc * size * 0.16f;
			const V tp = add(c0, v(size * 0.1f * sinf(t * 4 + ph), hgt, size * 0.06f * sinf(t * 3 + ph * 0.5f)));
			const V q[4] = {add(c0, v(-wid, 0, 0)), add(c0, v(0, 0, wid)), add(c0, v(wid, 0, 0)), add(c0, v(0, 0, -wid))};
			for (int e = 0; e < 4; e++) {
				tri(q[e], q[(e + 1) % 4], tp, base, base, tip);
				tri(q[(e + 1) % 4], q[e], tp, base, base, tip);
			}
		}
	}
	for (int k = 0; k < 4; k++) { // sparks
		const float life = fmodf(t * 0.8f + k * 0.29f + seed, 1.0f);
		const V s0 = add(at, v(size * 0.3f * sinf(k * 2.1f + t), size * (0.3f + 1.6f * life), size * 0.3f * cosf(k * 1.3f + t)));
		const Rgb sp = {255, (uint8_t)(220 - 120 * life), (uint8_t)(80 - 60 * life)};
		const float z = size * 0.03f;
		tri(add(s0, v(-z, 0, 0)), add(s0, v(z, 0, 0)), add(s0, v(0, z * 2, 0)), sp, sp, sp);
		tri(add(s0, v(z, 0, 0)), add(s0, v(-z, 0, 0)), add(s0, v(0, z * 2, 0)), sp, sp, sp);
	}
}

// ---- The wardrobe (Allebale, Dec 17): where a level has an invisible coin "Wardrobe" ("Wardrobe ice": blue and frosted,
// "Wardrobe retro": blocks in the 1985 game's colours), a wardrobe stands there, turned as the coin is (its doors that way);
// B in front of it changes Mario's suit. Made in its own frame: +z its front, y up, its feet on the ground at 0; 170 wide,
// 90 deep, 330 high.
static void wbox(Mesh& m, V lo, V hi, Rgb col)
{
	const V c[8] = {v(lo.x, lo.y, lo.z), v(hi.x, lo.y, lo.z), v(hi.x, lo.y, hi.z), v(lo.x, lo.y, hi.z), v(lo.x, hi.y, lo.z), v(hi.x, hi.y, lo.z), v(hi.x, hi.y, hi.z), v(lo.x, hi.y, hi.z)};
	m.quad(c[4], c[7], c[6], c[5], col), m.quad(c[0], c[1], c[2], c[3], col);
	m.quad(c[3], c[2], c[6], c[7], col), m.quad(c[1], c[0], c[4], c[5], col);
	m.quad(c[0], c[3], c[7], c[4], col), m.quad(c[2], c[1], c[5], c[6], col);
}
static void wardrobeShape(Mesh& m, Rgb body, Rgb dark, Rgb trim, Rgb knob, bool frost)
{
	m.light = norm(v(0.3f, 0.8f, 0.5f));
	for (int sx = -1; sx <= 1; sx += 2) // its feet
		for (int sz = -1; sz <= 1; sz += 2)
			wbox(m, v(sx * 72.0f - 9, 0, sz * 34.0f - 9), v(sx * 72.0f + 9, 18, sz * 34.0f + 9), dark);
	wbox(m, v(-85, 18, -45), v(85, 300, 45), body);               // the cabinet
	wbox(m, v(-90, 18, -48), v(90, 30, 48), trim);                // its foot rail
	wbox(m, v(-92, 296, -50), v(92, 312, 50), trim);              // the cornice
	wbox(m, v(-98, 312, -55), v(98, 324, 55), body);
	// its two doors: panels proud of the front, each with a raised inset, a gap down the middle, brass knobs
	for (int s = -1; s <= 1; s += 2) {
		const float x0 = s < 0 ? -80.0f : 2.0f, x1 = s < 0 ? -2.0f : 80.0f;
		wbox(m, v(x0, 36, 45), v(x1, 290, 49), body);
		wbox(m, v(x0 + 10, 60, 49), v(x1 - 10, 160, 52), dark);
		wbox(m, v(x0 + 10, 180, 49), v(x1 - 10, 275, 52), dark);
		wbox(m, v(x0 + 14, 64, 52), v(x1 - 14, 156, 53), body);
		wbox(m, v(x0 + 14, 184, 52), v(x1 - 14, 271, 53), body);
		m.sphere(v(s * 10.0f, 170, 56), 5, knob, 8, 6);
	}
	if (frost) { // snow on its top and icicles off its cornice
		wbox(m, v(-96, 324, -53), v(96, 332, 53), Rgb{244, 248, 255});
		for (int i = 0; i < 9; i++) {
			const float x = -84 + i * 21.0f, len = 14 + 10 * (float)((i * 7) % 3);
			m.cylinder(v(x, 296, 51), v(x, 296 - len, 51), 3.2f, 0.4f, Rgb{214, 236, 252}, 6);
		}
	} else { // a wreath on its right door, a sprig of holly on top
		std::vector<V> c;
		std::vector<float> r;
		for (int i = 0; i <= 20; i++) {
			const float a = 2 * kPi * i / 20;
			c.push_back(v(41 + 17 * cosf(a), 228 + 17 * sinf(a), 55)), r.push_back(5);
		}
		m.tube(c, r, Rgb{30, 110, 50}, 8, false);
		for (int i = 0; i < 6; i++) {
			const float a = 2 * kPi * i / 6 + 0.3f;
			m.sphere(v(41 + 17 * cosf(a), 228 + 17 * sinf(a), 59), 2.6f, Rgb{200, 24, 34}, 6, 4);
		}
		m.sphere(v(41, 208, 58), 4, Rgb{200, 24, 34}, 6, 4); // its bow
		for (int i = 0; i < 3; i++)
			ellipsoid(m, v(-8 + i * 8.0f, 330, 0), 9, 3, 5, Rgb{30, 110, 50}, 8, 5);
		for (int i = 0; i < 3; i++)
			m.sphere(v(-3 + i * 3.0f, 334, 2), 2.6f, Rgb{200, 24, 34}, 6, 4);
	}
}
void wardrobeWood(Mesh& m) { wardrobeShape(m, Rgb{120, 58, 34}, Rgb{78, 36, 22}, Rgb{150, 82, 44}, Rgb{226, 180, 70}, false); }
void wardrobeIce(Mesh& m) { wardrobeShape(m, Rgb{150, 205, 240}, Rgb{96, 160, 214}, Rgb{196, 230, 250}, Rgb{240, 250, 255}, true); }
// the retro one: blocks 15 wide, as bricks in the 1985 game's colours, black seams, the doors' gap and edges dark, knobs gold
void wardrobeRetro(Mesh& m)
{
	m.light = norm(v(0.3f, 0.8f, 0.5f));
	const float s = 15;
	voxels(m, v(-90, 0, -45), v(90, 330, 45), s, [&](V p, Rgb& c) {
		const int i = (int)floorf((p.x + 90) / s), j = (int)floorf(p.y / s), k = (int)floorf((p.z + 45) / s);
		const int ni = 12, nj = 22, nk = 6;
		if (j == 0 && !((i == 0 || i == ni - 1) && (k == 0 || k == nk - 1)))
			return false; // (its feet at the corners)
		const bool front = k == nk - 1;
		if (j >= nj - 2) c = Rgb{252, 152, 56};                                           // its top, lighter
		else if (front && (i == ni / 2 - 1 || i == ni / 2) && (j == 11)) c = Rgb{248, 216, 64}; // the knobs
		else if (front && (i == ni / 2 - 1 || i == ni / 2)) c = Rgb{40, 22, 10};            // the doors' gap
		else if (j % 4 == 0 || (front && (i == 0 || i == ni - 1))) c = Rgb{40, 22, 10};     // the seams
		else c = ((i + (j / 4)) % 2) ? Rgb{200, 76, 12} : Rgb{182, 64, 10};                   // the bricks
		return true;
	});
}

struct ChristmasAdditions : sms::Mod {
	using sms::Mod::Mod;

	const SmsPartsApi* parts = nullptr;
	SmsMesh hat = 0, head = 0, buttons = 0, arms = 0;
	SmsMesh antlers = 0, nose = 0, noseSnow = 0;
	SmsMesh sHat = 0, sBelt = 0, sCuffR = 0, sCuffL = 0, sLegR = 0, sLegL = 0, sBeard = 0, sTache = 0, fluddDeco = 0;
	SmsMesh rCap = 0; // the retro suit's (made when first worn)
	SmsMesh rPiece[sizeof(kRetroPieces) / sizeof(kRetroPieces[0])] = {};
	bool clothesHidden = false; // his own shirt, trousers, bib and shoes left out (the retro suit's blocks in their place)
	int retroMarioLooks = 0;
	bool retroMario = false; // this stage has an object named "Retro Mario"
	SmsMesh sMouth = 0, ball = 0, eHat = 0, eEars = 0;
	int suitWorn = 0; // the costume whose colours are on him: 0 none, 1 Santa, 2 elf
	float lastSnowball[2] = {-9, -9}; // when each player last threw one
	bool tacheGone = false, tacheLeft = false; // his own moustache folded away; or never touched (not the game's model)
	bool capOff = false; // his own cap left out
	bool santaOn = false, fluddOn = false; // tints put on
	bool rudolphOn = false; // Yoshi's colour set
	std::set<SmsObject> dressed, snowy; // Piantas' clothes and snowmen tinted, this stage
	std::set<SmsObject> bare;           // Piantas whose own hat and leaf hair are off under the Santa hat, this stage
	// gingerbread men: where each started (the level's marker), where he is, which way he faces, where he goes
	struct Ginger {
		V home, at, target;
		float yaw = 0, phase = 0, wait = 0, wave = 0, speed = 0;
		float cool = 0, swing = 0, gone = 0; // till he can swing again; his swing; crumbled, back in so long
		float wet = 0, hurt = 0, dying = 0;  // seconds of water on him (5 melt him); trembling; his end so far
		float hiss = 0, dry = 0, drip = 0;   // till the next splash sound; till he starts drying off; next drip
		V push = {0, 0, 0};                  // pushed by the water: how fast, which way (units a second)
		V wallN = {0, 0, 1};                 // splatted on a wall: the way out of it
		int dieKind = 0;                     // 0 jumped on (falls apart), 1 melted
		bool chasing = false;
		unsigned seed = 1;
		int kind = 0; // 0 a gingerbread man, 1 a gnome
		float hold = 0;   // a gnome holding Mario up over his head, about to throw him
		float thrown = 0; // just threw him: not to be jumped on meanwhile (Mario may still come down near him)
		float snowCool = 1.5f; // a gnome: till his next snowball
		bool cornered = false; // a gnome soaked half through: he fights now, chasing Mario till one of them is done
		float vy = 0;          // falling (walked off a roof, Allebale): how fast, units a second
		// a gnome's pose, eased (Allebale, Dec 11: smoother): how much he walks (0 standing .. 1 running), his arms
		float gait = 0, armX[2] = {0, 0}, armZ[2] = {0, 0}, lean = 0, life = 0;
	};
	std::vector<Ginger> gingers;
	std::vector<SmsObject> gingerCoins; // the level's "Gingerbread coin N", out of reach till one is dropped
	size_t nextCoin = 0;
	int gingerLooks = 0;
	float gingerRest = 0; // after any of them hits Mario: none swings again till this runs out
	double gingerClock = -1;
	SmsMesh gBody = 0, gArm[2] = {}, gLeg[2] = {};
	SmsMesh nBody = 0, nArm[2] = {}, nLeg[2] = {}; // the gnomes'
	// (their snowballs: the mod's own snowball model, `ball`)
	std::vector<int16_t> gnomedPcm; // the gnomes' cry (sounds/gnomed.raw: 16-bit mono at 32000 a second)
	float gnomedRest = 0;
	void gnomed(V at)
	{
		if (gnomedRest > 0 || !SMS_API_HAS(&api(), audio) || api().audio->size < offsetof(SmsAudioApi, play_clip) + sizeof(void*) ||
		    !api().audio->play_clip)
			return;
		if (gnomedPcm.empty()) {
			if (FILE* f = fopen((std::string(api().core->mod_dir(handle())) + "/sounds/gnomed.raw").c_str(), "rb")) {
				int16_t buf[4096];
				size_t got;
				while ((got = fread(buf, 2, 4096, f)) > 0)
					gnomedPcm.insert(gnomedPcm.end(), buf, buf + got);
				fclose(f);
			}
			if (gnomedPcm.empty())
				gnomedPcm.push_back(0);
		}
		if (gnomedPcm.size() < 2)
			return;
		const V eye = lastEye;
		const float d = sqrtf((at.x - eye.x) * (at.x - eye.x) + (at.y - eye.y) * (at.y - eye.y) + (at.z - eye.z) * (at.z - eye.z));
		const float vol = d < 600 ? 1.0f : d > 3600 ? 0.0f : 1.0f - (d - 600) / 3000;
		if (vol > 0.05f)
			api().audio->play_clip(&gnomedPcm[0], (int)gnomedPcm.size(), 32000, vol), gnomedRest = gnomedPcm.size() / 32000.0f + 0.3f;
	}
	V lastEye = {0, 0, 0};
	// gnomes' snowballs, flying: thrown in an arc at where Mario is, a point of health if one hits him, a puff of
	// snow where it lands
	struct GnomeSnow {
		V at, vel;
		float life;
	};
	std::vector<GnomeSnow> gnomeSnow;
	void gnomeSnowTick(const SmsPlayer& p, float dt, bool canHurt)
	{
		for (size_t i = 0; i < gnomeSnow.size();) {
			GnomeSnow& b = gnomeSnow[i];
			b.vel.y -= 1800.0f * dt;
			b.at = add(b.at, mul(b.vel, dt));
			b.life -= dt;
			bool done = b.life <= 0;
			const float mx = p.position.x - b.at.x, my = p.position.y + 80 - b.at.y, mz = p.position.z - b.at.z;
			if (!done && mx * mx + mz * mz < 55.0f * 55.0f && fabsf(my) < 90) { // it hit him
				done = true;
				if (canHurt && !p.invincible)
					player().hurt(1);
				sound(0x2802, b.at); // a soft splat
			}
			SmsGround gr;
			memset(&gr, 0, sizeof gr);
			gr.size = sizeof gr;
			SmsVec3 probe = {b.at.x, b.at.y + 40, b.at.z};
			if (!done && game().ground && game().ground(&probe, &gr) && b.at.y <= gr.floor + 8)
				done = true; // on the ground
			if (done) {
				addPuff(b.at, 40);
				gnomeSnow.erase(gnomeSnow.begin() + i);
				continue;
			}
			const float sc = 2.6f;
			const float m[3][4] = {{sc, 0, 0, b.at.x}, {0, sc, 0, b.at.y}, {0, 0, sc, b.at.z}};
			draw(ball, m);
			i++;
		}
	}
	std::vector<Bomb> bombs;              // the level's bauble Bob-ombs, this stage
	double bombClock = -1;
	int baubleLooks = 0;
	SmsMesh bombLook[8] = {}, bombPieces[8] = {}, bombFlash = 0, bombFootMesh = 0, bombKeyMesh = 0;

	std::set<SmsObject> wasUnder;       // Stu balls that have had another on top of them, this stage: never a head
	int leftArea = -1, leftEpisode = -1; // the stage Mario left by its way out, till he starts in the next

	// ---------------------------------------------------------------- snow
	SmsTexture printTex = 0, puffTex = 0, flakeTex = 0, puddleTex = 0;
	std::vector<Puddle> puddles;
	bool snowyGround = false, snowfall = false, icyGround = false; // this stage's markers
	int markerLooks = 0;                         // looked for them this many times this stage
	float now = 0;
	std::vector<Print> prints;
	std::vector<Puff> puffs;
	std::vector<Flake> flakes;
	V last;
	bool lastValid = false, wasOnGround = true;
	float stride = 0, lastVy = 0, snowLevel = 0;
	int side = 1;
	unsigned printSeed = 777;

	// chimney smoke: where a level puts invisible coins named "Chimney smoke N", soft grey puffs rise from it all the
	// time, growing, drifting with the wind and thinning away (no setting: the level asks for it)
	std::vector<V> chimneys;
	int chimneyLooks = 0;
	void lookForChimneys()
	{
		if (chimneyLooks > 8 || !game().find_object || !game().object_position)
			return;
		chimneyLooks++;
		for (int i = 1; i <= 32; i++) {
			char name[24];
			snprintf(name, sizeof name, "Chimney smoke %d", i);
			SmsObject o = game().find_object(name);
			SmsVec3 at;
			if (o && game().object_position(o, &at))
				chimneys.push_back(v(at.x, at.y, at.z));
		}
		if (!chimneys.empty())
			chimneyLooks = 99, info("%d chimneys smoke here", (int)chimneys.size());
	}
	void drawChimneySmoke(const SmsCamera& cam)
	{
		if (chimneys.empty() || !puffTex)
			return;
		V right = norm(v(cam.view[0][0], cam.view[0][1], cam.view[0][2]));
		V up    = norm(v(cam.view[1][0], cam.view[1][1], cam.view[1][2]));
		static std::vector<SmsTexCorner> c;
		c.clear();
		const int kPuffs = 30; // (a factory's smoke: thick, big and tall; Allebale, Dec 17: "way bigger and more intense")
		const float life = 9.0f, rise = 4200;
		for (size_t i = 0; i < chimneys.size(); i++) {
			const V& b = chimneys[i]; // (drawn however far: the castle's are 8,000 to 15,000 from in front of it, past the
			                         // draw distance, and its smoke was never seen; Allebale, Dec 17. A few quads each.)
			for (int k = 0; k < kPuffs; k++) { // each puff on its own clock, spread evenly round its life
				float t = fmodf(now / life + (float)k / kPuffs + i * 0.37f, 1.0f);
				const float wob = sinf(now * 0.7f + k * 1.9f + i) * 40 * t;
				const float wob2 = wob * 3;
				V m = add(b, v(0.22f * rise * t * t + wob2, rise * t, -0.36f * rise * t * t + wob2 * 0.5f)); // (bending over in the wind as it rises)
				float size = 180 + 1100 * t;
				float a = (t < 0.08f ? t / 0.08f : 1.0f) * (1 - t);
				const uint8_t g = (uint8_t)(95 + 110 * t); // dark by the chimney, paler as it thins
				V hr = mul(right, size), hu = mul(up, size);
				quad(c, add(sub(m, hr), hu), add(add(m, hr), hu), sub(add(m, hr), hu), sub(sub(m, hr), hu), g, g, (uint8_t)(g + 6 > 255 ? 255 : g + 6),
				     (uint8_t)(245 * a));
			}
		}
		if (!c.empty())
			api().models->draw_textured(&c[0], (int)c.size(), puffTex, SMS_BLEND_ALPHA);
	}

	void addPuff(V p, float size)
	{
		if (puffs.size() >= 96)
			puffs.erase(puffs.begin());
		Puff f = {p, now, size};
		puffs.push_back(f);
	}

	// open ground under a point: ordinary floor (not ice, water and the like) with no roof over it
	bool openGround(const SmsVec3& at, float* floorY)
	{
		SmsVec3 probe = at;
		probe.y += 60;
		SmsGround g;
		memset(&g, 0, sizeof g);
		g.size = sizeof g;
		if (!game().ground || !game().ground(&probe, &g))
			return false;
		if (floorY)
			*floorY = g.floor;
		return (g.floor_type & 0x0FFF) == 0 && !g.water && g.roof > at.y + 2500;
	}
	bool outdoors(const SmsVec3& at)
	{
		SmsVec3 probe = at;
		probe.y += 60;
		SmsGround g;
		memset(&g, 0, sizeof g);
		g.size = sizeof g;
		return !game().ground || !game().ground(&probe, &g) || g.roof > at.y + 2500;
	}

	// Mario's steps on snowy open ground: a print each stride, puffs as he runs and lands
	void steps(const SmsPlayer& p, float dt)
	{
		V at        = v(p.position.x, p.position.y, p.position.z);
		float moved = lastValid ? sqrtf((at.x - last.x) * (at.x - last.x) + (at.z - last.z) * (at.z - last.z)) : 0;
		if (moved > 300)
			moved = 0; // a warp, not a step
		last = at, lastValid = true;
		bool landed = p.on_ground && !wasOnGround && lastVy < -8;
		wasOnGround = p.on_ground != 0;
		lastVy      = p.velocity.y;
		float floorY;
		if (!p.on_ground || p.in_water || p.on_yoshi || !openGround(p.position, &floorY))
			return;
		const float yaw = p.yaw * kPi / 180;
		const V fwd = v(sinf(yaw), 0, cosf(yaw)), right = v(cosf(yaw), 0, -sinf(yaw));
		const V ground = v(at.x, floorY + 1.5f, at.z);
		if (landed)
			for (int i = 0; i < 6; i++) {
				float a = 2 * kPi * i / 6;
				addPuff(add(ground, v(cosf(a) * 30, 4, sinf(a) * 30)), 34);
			}
		stride += moved;
		const float speed = dt > 0 ? moved / dt : 0; // units a second
		// a print a step: longer steps the faster he goes
		float step = 70 + speed * 0.06f;
		step = step > 125 ? 125 : step;
		if (stride > step) {
			stride = 0;
			side   = -side;
			printSeed = printSeed * 1103515245u + 12345u;
			float jitter = ((printSeed >> 8) % 1000) / 1000.0f - 0.5f; // -0.5..0.5
			V foot   = add(ground, mul(right, 14.0f * side));
			Print pr = {foot, yaw + jitter * 0.16f + side * 0.06f, now, 1 + jitter * 0.12f};
			if (prints.size() >= 160)
				prints.erase(prints.begin());
			prints.push_back(pr);
			if (speed > 500)
				addPuff(add(foot, mul(fwd, -12)), 26);
		}
	}

	void drawSnow(const SmsCamera& cam)
	{
		std::vector<SmsTexCorner> c;
		// prints: fading out over their last two seconds of fourteen
		const float life = 14;
		while (!prints.empty() && now - prints[0].born > life)
			prints.erase(prints.begin());
		for (size_t i = 0; i < prints.size(); i++) {
			const Print& pr = prints[i];
			float age = (now - pr.born) / life, a = age < 0.85f ? 1.0f : (1 - age) / 0.15f;
			V f = v(sinf(pr.yaw), 0, cosf(pr.yaw)), r = v(cosf(pr.yaw), 0, -sinf(pr.yaw));
			V hf = mul(f, 30 * pr.size), hr = mul(r, 15 * pr.size); // a boot about 60 long, Mario's size
			quad(c, add(sub(pr.p, hr), hf), add(add(pr.p, hr), hf), sub(add(pr.p, hr), hf), sub(sub(pr.p, hr), hf), 255, 255, 255,
			     (uint8_t)(255 * a));
		}
		if (!c.empty())
			api().models->draw_textured(&c[0], (int)c.size(), printTex, SMS_BLEND_ALPHA);
		// puffs and flakes face the camera
		V right = norm(v(cam.view[0][0], cam.view[0][1], cam.view[0][2]));
		V up    = norm(v(cam.view[1][0], cam.view[1][1], cam.view[1][2]));
		c.clear();
		while (!puffs.empty() && now - puffs[0].born > 0.8f)
			puffs.erase(puffs.begin());
		for (size_t i = 0; i < puffs.size(); i++) {
			const Puff& pf = puffs[i];
			float t = (now - pf.born) / 0.8f, size = pf.size * (0.6f + 1.4f * t);
			V m = add(pf.p, v(0, 40 * t, 0)), hr = mul(right, size), hu = mul(up, size);
			quad(c, add(sub(m, hr), hu), add(add(m, hr), hu), sub(add(m, hr), hu), sub(sub(m, hr), hu), 255, 255, 255,
			     (uint8_t)(200 * (1 - t)));
		}
		if (!c.empty())
			api().models->draw_textured(&c[0], (int)c.size(), puffTex, SMS_BLEND_ALPHA);
		// flakes: a box of them round the camera, falling and swaying, each wrapping round inside it
		if (snowLevel <= 0.01f || flakes.empty())
			return;
		c.clear();
		const float W = 3600, H = 2200;
		V cp = v(cam.position.x, cam.position.y, cam.position.z);
		for (size_t i = 0; i < flakes.size(); i++) {
			const Flake& fl = flakes[i];
			V p = v(fl.at.x + 40 * now + sinf(now * 0.9f + fl.phase) * fl.sway, fl.at.y - fl.fall * now, fl.at.z + 18 * now);
			p.x  = cp.x + fmodf(fmodf(p.x - cp.x, W) + W * 1.5f, W) - W / 2;
			p.y  = cp.y + fmodf(fmodf(p.y - cp.y, H) + H * 1.5f, H) - H / 2;
			p.z  = cp.z + fmodf(fmodf(p.z - cp.z, W) + W * 1.5f, W) - W / 2;
			V hr = mul(right, fl.size), hu = mul(up, fl.size);
			quad(c, add(sub(p, hr), hu), add(add(p, hr), hu), sub(add(p, hr), hu), sub(sub(p, hr), hu), 255, 255, 255,
			     (uint8_t)(235 * snowLevel));
		}
		api().models->draw_textured(&c[0], (int)c.size(), flakeTex, SMS_BLEND_ALPHA);
	}

	void lookForMarkers()
	{
		if (markerLooks > 8 || !game().find_object)
			return;
		markerLooks++;
		snowyGround = game().find_object("Snowy ground") != nullptr;
		snowfall    = game().find_object("Snowfall") != nullptr;
		icyGround   = game().find_object("Icy ground") != nullptr;
		if (snowyGround || snowfall || icyGround) {
			markerLooks = 99; // found: done for this stage
			info("this stage's markers:%s%s%s", snowyGround ? " Snowy ground" : "", snowfall ? " Snowfall" : "",
			     icyGround ? " Icy ground" : "");
		}
	}

	// Ice ("ice", Off): in a level marked "Icy ground", its ground of the World editor's Ice type (the game's
	// "never slips", 0x0003) is slippery. Mario keeps going the way he was, turning to where he runs only
	// slowly, and glides on after he lets go, as on FLUDD Weapons' black goop but at his own speed.
	struct Skate {
		bool have = false, gliding = false;
		float px = 0, pz = 0, gx = 0, gz = 0;
	} skate;
	static const uint32_t kIceType = 0x0003;
	uint32_t lastFloorType = 0xFFFFFFFFu; // the ground type under Mario last logged
	bool onIce(const SmsPlayer& m)
	{
		if (m.on_yoshi || m.in_water || m.position.y > m.floor.y + 12.0f || !game().ground)
			return false;
		SmsGround g = SmsGround();
		g.size      = sizeof g;
		const SmsVec3 at = {m.position.x, m.position.y + 30.0f, m.position.z};
		if (!game().ground(&at, &g) || g.water)
			return false;
		if (g.floor_type != lastFloorType) { // (what he walks on, for a level's maker)
			lastFloorType = g.floor_type;
			info("ice: ground type 0x%04X under Mario%s", (unsigned)g.floor_type,
			     (g.floor_type & 0xFF0F) == kIceType ? " (ice)" : "");
		}
		return (g.floor_type & 0xFF0F) == kIceType;
	}
	// Mario carried on from where he was to (tx, tz) a little at a time, kept out of walls; a wall takes the
	// way into it out of the glide
	void skateTo(const SmsPlayer& m, float tx, float tz)
	{
		const bool walls = game().size >= offsetof(SmsGameApi, out_of_walls) + sizeof(void*) && game().out_of_walls;
		float x = m.position.x, z = m.position.z;
		const float ax = tx - x, az = tz - z, along = sqrtf(ax * ax + az * az);
		const int steps = along > 18.0f ? (int)(along / 18.0f) + 1 : 1;
		for (int k = 0; k < steps; k++) {
			float nx = x + ax / steps, nz = z + az / steps;
			bool hit = false;
			static const float kHeights[2] = {30.0f, 80.0f};
			for (int h = 0; walls && h < 2; h++) {
				const SmsVec3 at = {nx, m.position.y + kHeights[h], nz};
				SmsVec3 out, n;
				if (!game().out_of_walls(&at, 50.0f, &out, &n))
					continue;
				nx = out.x, nz = out.z;
				const float into = skate.gx * n.x + skate.gz * n.z;
				if (into < 0.0f)
					skate.gx -= n.x * into, skate.gz -= n.z * into;
				hit = true;
			}
			x = nx, z = nz;
			if (hit)
				break;
		}
		const SmsVec3 to = {x, m.position.y, z};
		player().set_position(&to);
	}
	void ice(float dt)
	{
		SmsPlayer m;
		memset(&m, 0, sizeof m);
		m.size = sizeof m;
		if (!icyGround || (config().get_int(handle(), "ice", 1) == 0 && !hockeyHere) || !player().get || !player().get(&m) || !m.valid ||
		    !player().set_position) {
			skate.have = skate.gliding = false;
			return;
		}
		const float dx = m.position.x - skate.px, dz = m.position.z - skate.pz;
		const bool sane = skate.have && fabsf(dx) < 300.0f && fabsf(dz) < 300.0f;
		const bool air  = m.position.y > m.floor.y + 12.0f && !m.in_water;
		if (sane && !air && onIce(m)) {
			if (!skate.gliding)
				skate.gx = dx, skate.gz = dz, skate.gliding = true;
			// his own steps change the glide only slowly: half way in 0.6 s
			const float k = 1.0f - powf(0.5f, dt / 0.6f);
			skate.gx += (dx - skate.gx) * k;
			skate.gz += (dz - skate.gz) * k;
		} else if (sane && skate.gliding && air) {
			// off the ice in a jump: on as the game moves him
			skate.gliding = false;
		} else
			skate.gliding = false;
		if (skate.gliding && (fabsf(skate.gx) > 0.05f || fabsf(skate.gz) > 0.05f)) {
			skateTo(m, skate.px + skate.gx, skate.pz + skate.gz);
			player().get(&m);
		}
		skate.px = m.position.x, skate.pz = m.position.z;
		skate.have = true;
	}

	// Sliding on snow (Allebale, Dec 11: "you cant slide at all"): in a level marked Snowy ground or Snowfall, Mario's belly slide
	// after a dive (CATCH) goes on over open snow as on wet ground, slowing gently, faster down a slope, steered a
	// little with the stick. The game stops it at once (its snowy slopes' friction); while it goes on here, the game
	// asking to end it (CATCH to CATCH_LOST) is turned down (SMS_EV_PLAYER_STATUS) and he is moved by the mod.
	static const uint32_t kCatch = 0x800456, kCatchLost = 0x386, kSlipFore = 0x840452, kSlipBack = 0x840453;
	double gameEmitAt = -10, slideEmitAt = -10; // when FLUDD's own water last came out (SMS_EV_WATER_EMIT), and the slide's
	struct SnowSlide { bool on = false, started = false; float vx = 0, vz = 0, dir = 0, still = 0; V was = {0, 0, 0}, last = {0, 0, 0}; } slide;
	bool snowUnder(const SmsVec3& at, float* floorY, float over = 60)
	{
		SmsVec3 probe = at;
		probe.y += over;
		SmsGround g;
		memset(&g, 0, sizeof g);
		g.size = sizeof g;
		if (!game().ground || !game().ground(&probe, &g))
			return false;
		if (floorY)
			*floorY = g.floor;
		const uint32_t t = g.floor_type & 0x0FFF;
		return (t == 0 || t == 2) && !g.water && g.roof > at.y + 2500;
	}
	// the snow's fall (height lost a unit along x and along z) round a point, from its height 50 each side
	// (looked for from well over it, so up a steep slope too); false where it is not all snow
	bool snowFall(const V& at, float& gx, float& gz)
	{
		float h[4];
		static const float kOff[4][2] = {{50, 0}, {-50, 0}, {0, 50}, {0, -50}};
		for (int k = 0; k < 4; k++) {
			const SmsVec3 q = {at.x + kOff[k][0], at.y, at.z + kOff[k][1]};
			if (!snowUnder(q, &h[k], 220) || fabsf(h[k] - at.y) > 200)
				return false;
		}
		gx = (h[1] - h[0]) / 100.0f, gz = (h[3] - h[2]) / 100.0f;
		return true;
	}
	void snowSlide(float dt)
	{
		SmsPlayer m;
		memset(&m, 0, sizeof m);
		m.size = sizeof m;
		if (!(snowyGround || snowfall) || !player().get || !player().get(&m) || !m.valid || !player().set_position || dt <= 0)
			return;
		// the game's own slips down a steep snowy slope (head first, or sitting) made this belly slide (Allebale, Dec 17: he
		// tipped over with his head in the snow, and sitting he was stuck against a wall): it slides him down the hill
		// itself, gets him up when he stops, and FLUDD works in it
		if ((m.status == kSlipFore || m.status == kSlipBack) && player().set_status && snowUnder(m.position, nullptr)) {
			player().set_status(kCatch, 0);
			player().get(&m);
		}
		if (m.status != kCatch || !snowUnder(m.position, nullptr)) {
			slide.on = slide.started = false;
			return;
		}
		const V at = v(m.position.x, m.position.y, m.position.z);
		if (!slide.started) { // just down on his belly: off at the speed he came down at, the way he faces
			slide.started = true, slide.on = true, slide.was = slide.last = at, slide.still = 0;
			float sp = sqrtf(m.velocity.x * m.velocity.x + m.velocity.z * m.velocity.z) * 30.0f;
			if (sp < fabsf(m.forward_speed) * 30.0f)
				sp = fabsf(m.forward_speed) * 30.0f;
			slide.dir = m.yaw / 57.29578f;
			const float vs = sqrtf(m.velocity.x * m.velocity.x + m.velocity.z * m.velocity.z);
			if (vs > 2) // (going the way he moves: a slip down a hill goes backwards when he sits)
				slide.dir = atan2f(m.velocity.x, m.velocity.z);
			slide.vx = sinf(slide.dir) * sp, slide.vz = cosf(slide.dir) * sp;
			if (player().set_yaw)
				player().set_yaw(slide.dir * 57.29578f);
			return;
		}
		// downhill pulls (the way the snow falls, Allebale, Dec 12: "stuck sliding" on a hill: only the slope along
		// the way he went counted, none on a steep one), friction slows it gently
		float gx = 0, gz = 0;
		const bool hasFall = snowFall(at, gx, gz);
		// (a game without set_slide_velocity: on flat ground the game's slide can't be kept going without him tipping
		// over, so there he gets up as the game has him)
		if (!(player().size >= offsetof(SmsPlayerApi, set_slide_velocity) + sizeof(void*) && player().set_slide_velocity)
		    && (!hasFall || gx * gx + gz * gz < 0.05f * 0.05f)) {
			slide.on = false, slide.was = at;
			return;
		}
		if (hasFall) {
			const float g = sqrtf(gx * gx + gz * gz);
			const float sine = g / sqrtf(1 + g * g); // the slope's sine
			if (g > 0.001f)
				slide.vx += 2600.0f * sine * gx / g * dt, slide.vz += 2600.0f * sine * gz / g * dt;
		}
		float sp = sqrtf(slide.vx * slide.vx + slide.vz * slide.vz);
		// FLUDD while sliding (a water slide; Allebale, Dec 17): R sprays ahead (the game's own spray, or the mod's where the
		// game gives none on his belly) and it pushes him on, faster, with nothing slowing him
		bool spraying = false;
		if (SMS_API_HAS(&api(), input) && api().input->pad && m.has_fludd && m.water > 0) {
			SmsPad pad;
			memset(&pad, 0, sizeof pad);
			pad.size = sizeof pad;
			spraying = api().input->pad(0, &pad) && pad.connected && (pad.trigger_r > 0.25f || (pad.held & SMS_PAD_R));
		}
		if (spraying) {
			const double tn = api().core->time();
			if (tn - gameEmitAt > 0.2 && tn - slideEmitAt > 0.05 && SMS_API_HAS(&api(), water)) {
				SmsWaterDrop d;
				memset(&d, 0, sizeof d);
				d.size = sizeof d;
				if (api().water->nozzle_drop(0, &d) && api().water->emit(&d) >= 0)
					api().water->use(0, 1);
				slideEmitAt = tn;
			}
			const float fx = sp > 1 ? slide.vx / sp : sinf(slide.dir), fz = sp > 1 ? slide.vz / sp : cosf(slide.dir);
			slide.vx += fx * 1700 * dt, slide.vz += fz * 1700 * dt;
			sp = sqrtf(slide.vx * slide.vx + slide.vz * slide.vz);
		} else {
			const float slow = fmaxf(0.0f, 1.0f - 0.55f * dt);
			slide.vx *= slow, slide.vz *= slow, sp *= slow;
		}
		const float top = spraying ? 3000.0f : 2400.0f;
		if (sp > top)
			slide.vx *= top / sp, slide.vz *= top / sp, sp = top;
		// the stick turns it a little
		if (sp > 1 && m.intended_speed > 0.2f && m.size >= offsetof(SmsPlayer, intended_speed) + sizeof(float)) {
			const float dir = atan2f(slide.vx, slide.vz);
			float d = m.intended_yaw / 57.29578f - dir;
			while (d > kPi) d -= 2 * kPi;
			while (d < -kPi) d += 2 * kPi;
			if (fabsf(d) < 2.0f) {
				const float nd = dir + d * fminf(1.0f, dt * 1.6f * m.intended_speed);
				slide.vx = sinf(nd) * sp, slide.vz = cosf(nd) * sp;
			}
		}
		if (sp > 1)
			slide.dir = atan2f(slide.vx, slide.vz);
		// stopped (or held in place a while): he gets up (the game's own, let through now)
		const float movedSq = (at.x - slide.last.x) * (at.x - slide.last.x) + (at.y - slide.last.y) * (at.y - slide.last.y) + (at.z - slide.last.z) * (at.z - slide.last.z);
		slide.still = movedSq < 4.0f ? slide.still + dt : 0;
		slide.last = at;
		if (sp < 140 || slide.still > 0.6f) {
			slide.on = false, slide.was = at;
			return;
		}
		slide.on = true;
		// the game's own slide kept going at this speed (player->set_slide_velocity, the game from Dec 17): on flat ground
		// its slide died away, it started him getting up (cancelled) and the slide's animation ran on past its end: he
		// tipped over with his head in the snow (Allebale, Dec 17)
		if (player().size >= offsetof(SmsPlayerApi, set_slide_velocity) + sizeof(void*) && player().set_slide_velocity) {
			const SmsVec3 sv = {slide.vx / 30.0f, 0, slide.vz / 30.0f};
			player().set_slide_velocity(&sv);
		}
		// where he should be now, kept out of walls (a wall stops it)
		float x = at.x, z = at.z;
		const float ux = slide.vx / sp, uz = slide.vz / sp;
		// (less what the game moved him itself this time, while its own slide still goes)
		const float gameMoved = (at.x - slide.was.x) * ux + (at.z - slide.was.z) * uz;
		const float step = fmaxf(0.0f, sp * dt - fmaxf(0.0f, gameMoved));
		const int n = step > 18 ? (int)(step / 18) + 1 : 1;
		for (int k = 0; k < n; k++) {
			float nx = x + ux * step / n, nz = z + uz * step / n;
			if (game().size >= offsetof(SmsGameApi, out_of_walls) + sizeof(void*) && game().out_of_walls) {
				const SmsVec3 w = {nx, at.y + 60, nz};
				SmsVec3 out, nrm;
				if (game().out_of_walls(&w, 50.0f, &out, &nrm)) {
					// along the wall: what goes into it lost
					const float l = sqrtf(nrm.x * nrm.x + nrm.z * nrm.z);
					if (l > 0.01f) {
						const float wx = nrm.x / l, wz = nrm.z / l, into = slide.vx * wx + slide.vz * wz;
						if (into < 0)
							slide.vx -= into * wx, slide.vz -= into * wz;
					}
					slide.vx *= 0.7f, slide.vz *= 0.7f;
					x = out.x, z = out.z;
					break;
				}
			}
			x = nx, z = nz;
		}
		float fy = at.y;
		const SmsVec3 there = {x, at.y, z};
		if (!snowUnder(there, &fy, 220) || fy > at.y + 160 || fy < at.y - 120 - step * 2.0f) { // an edge (or a step up): off it, as the game would
			slide.on = false;
			return;
		}
		const SmsVec3 to = {x, fy, z};
		player().set_position(&to);
		if (player().set_yaw)
			player().set_yaw(slide.dir * 57.29578f);
		if (stepsOnFor(m) && frand(slideSeed) < 12 * dt) // snow sprayed up behind him
			addPuff(v(at.x - ux * 60, fy + 10, at.z - uz * 60), 18);
		slide.was = v(x, fy, z);
	}
	unsigned slideSeed = 5;
	// Mario drawn laid along the snow while he slides on it (player->set_ground_tilt, the game's API 1.8 from Dec 17;
	// Allebale: his head was in the snow on a hill): the game drew him level in the belly slide
	bool slideTilted = false;
	void slideTilt(bool on)
	{
		if (on == slideTilted || player().size < offsetof(SmsPlayerApi, set_ground_tilt) + sizeof(void*) || !player().set_ground_tilt)
			return;
		player().set_ground_tilt(on ? 1 : 0);
		slideTilted = on;
	}
	bool stepsOnFor(const SmsPlayer&) { return config().get_int(handle(), "snow_steps", 1) != 0; }
	void snow(float dt)
	{
		now += dt;
		lookForMarkers();
		ice(dt);
		snowSlide(dt);
		slideTilt(slide.on && slide.started); // (drawn along the slope, not level and half in it)
		const bool stepsOn = config().get_int(handle(), "snow_steps", 1) != 0;
		const int fall     = config().get_int(handle(), "snowfall", 1); // 0 off, 1 snowy levels, 2 everywhere
		SmsPlayer p;
		memset(&p, 0, sizeof p);
		p.size = sizeof p;
		if (!player().get || !player().get(&p) || !p.valid)
			return;
		if (stepsOn && snowyGround)
			steps(p, dt);
		// snow falls out of doors: thinning away under a roof, over a second
		bool want = (fall == 2 || (fall == 1 && snowfall)) && outdoors(p.position);
		snowLevel += want ? dt : -dt;
		snowLevel = snowLevel < 0 ? 0 : (snowLevel > 1 ? 1 : snowLevel);
		lookForChimneys();
		if (prints.empty() && puffs.empty() && snowLevel <= 0 && chimneys.empty())
			return;
		SmsCamera cam;
		memset(&cam, 0, sizeof cam);
		cam.size = sizeof cam;
		if (!SMS_API_HAS(&api(), camera) || !api().camera->get(&cam) || !cam.valid)
			return;
		drawChimneySmoke(cam);
		drawSnow(cam);
	}

	void makeSnow()
	{
		std::vector<uint8_t> px = printPicture();
		printTex                = api().models->texture_create(handle(), &px[0], kPrintW, kPrintH);
		px                      = softDot(32, 0.15f);
		puffTex                 = api().models->texture_create(handle(), &px[0], 32, 32);
		px                      = softDot(16, 0.45f);
		flakeTex                = api().models->texture_create(handle(), &px[0], 16, 16);
		unsigned seed           = 12345;
		for (int i = 0; i < 1100; i++) {
			Flake f;
			seed = seed * 1103515245u + 12345u, f.at.x = (seed >> 8) % 3600;
			seed = seed * 1103515245u + 12345u, f.at.y = (seed >> 8) % 2200;
			seed = seed * 1103515245u + 12345u, f.at.z = (seed >> 8) % 3600;
			seed = seed * 1103515245u + 12345u, f.fall = 110 + (seed >> 8) % 70;
			seed = seed * 1103515245u + 12345u, f.sway = 10 + (seed >> 8) % 30;
			seed = seed * 1103515245u + 12345u, f.size = 3.5f + ((seed >> 8) % 40) / 10.0f;
			seed = seed * 1103515245u + 12345u, f.phase = ((seed >> 8) % 628) / 100.0f;
			flakes.push_back(f);
		}
	}

	// Mario starting where he came back to: beside the exit that leads to the stage he left, facing
	// the way it faces, a little in front of it (so he isn't sent straight back)
	void spawnBesideExit(SmsEvPlayerSpawn& sp)
	{
		if (leftArea < 0)
			return;
		char name[48];
		snprintf(name, sizeof name, "Exit to %d %d", leftArea, leftEpisode);
		leftArea = leftEpisode = -1;
		SmsObject exit = game().find_object ? game().find_object(name) : nullptr;
		SmsVec3 at;
		if (!exit || !game().object_position(exit, &at))
			return;
		// its turn and size: the stage's exit object at that place
		float yaw = 0, size = 1;
		SmsObjectInfo oi;
		for (int i = 0;; i++) {
			memset(&oi, 0, sizeof oi);
			oi.size = sizeof oi;
			if (!game().object_info || !game().object_info(0, 0xFFFFFFFFu, "", i, &oi))
				break;
			float dx = oi.position.x - at.x, dy = oi.position.y - at.y, dz = oi.position.z - at.z;
			if (dx * dx + dy * dy + dz * dz < 1.0f) {
				yaw = oi.rotation.y, size = oi.scale.x > 0 ? oi.scale.x : 1;
				break;
			}
		}
		const float out = 100.0f * size + 180.0f, a = yaw * kPi / 180.0f;
		sp.position.x = at.x + sinf(a) * out;
		sp.position.z = at.z + cosf(a) * out;
		// on the floor there (an exit down a hole sits below it): the floor under a point well above
		sp.position.y = at.y;
		SmsVec3 probe = sp.position;
		probe.y      = at.y + 800.0f;
		SmsGround g;
		memset(&g, 0, sizeof g);
		g.size = sizeof g;
		if (game().ground && game().ground(&probe, &g) && g.floor > at.y - 200.0f)
			sp.position.y = g.floor;
		sp.yaw          = yaw;
		sp.has_position = 1;
		info("back beside %s", name);
	}

	SmsMesh make(void (*build)(Mesh&))
	{
		const bool look = smoothLook(build);
		const float was = gMeshDetail;
		if (look)
			gMeshDetail = 1.5f;
		Mesh m;
		gMeshDetail = was;
		build(m);
		if (look)
			m.smooth();
		const SmsMesh made = api().models->create(handle(), &m.corners[0], (int)m.corners.size());
		static bool told = false;
		if (!made && !told)
			told = true, warn("the game has no room for more models: some things are left out (a newer game has room for more)");
		return made;
	}
	// the mod's people and creatures (enemies and NPCs), shaded smoothly (Mesh::smooth)
	static bool smoothLook(void (*b)(Mesh&))
	{
		static void (*const kLooks[])(Mesh&) = {snowmanHead, gingerBody, gnomeBody, gnomeWorker, gnomeLumberjack, elfWorker<0>, elfWorker<1>,
		                                         elfWorkerHead<0>, elfWorkerHead<1>, soldierHat, soldierHead, soldierBody, soldierLegL, soldierLegR,
		                                         soldierArmL, soldierArmR, rockingHorse, jackBox, jackSpring, jackHead, piantaElfHat, piantaBearskin,
		                                         deerBodyBare, deerLegFront, deerLegHind, lakituCloud, lakituBody, spinyMesh};
		for (auto k : kLooks)
			if (k == b)
				return true;
		return false;
	}
	SmsMesh makeSmooth(Mesh& m)
	{
		m.smooth();
		return api().models->create(handle(), &m.corners[0], (int)m.corners.size());
	}

	bool named(SmsObject o, const char* part)
	{
		const char* n = game().object_name ? game().object_name(o) : nullptr;
		return n && strstr(n, part);
	}

	// how far the mod's Christmas things are drawn (the "draw_distance" setting, thousands of units; 0 no limit):
	// a level full of them was slow, each drawn every frame however far (Allebale)
	SmsVec3 viewAt = {0, 0, 0};
	float viewFar2 = 0;
	bool viewOk = false;
	void viewUpdate(const SmsCamera* cam)
	{
		const int k = setting("draw_distance", 6);
		viewFar2 = k > 0 && cam ? (k * 1000.0f) * (k * 1000.0f) : 0;
		viewOk = cam != 0;
		if (cam)
			viewAt = cam->position;
	}
	bool tooFar(float x, float z) const
	{
		return viewFar2 > 0 && (x - viewAt.x) * (x - viewAt.x) + (z - viewAt.z) * (z - viewAt.z) > viewFar2;
	}

	// what the stage's own walls, floors and roofs hide from the camera is not drawn (the "hidden_unseen" setting;
	// Allebale: Santa's Workshop slow, its floors' things all drawn at once): a ray from the camera to the thing (and
	// to a little over it), each place asked again every half second, a few rays a frame
	struct Sight {
		double at;
		bool seen;
	};
	std::map<uint64_t, Sight> sight;
	double sightFrame = -1;
	int sightRays = 0;
	bool unseen(float x, float y, float z)
	{
		if (!viewOk || game().size < offsetof(SmsGameApi, ray) + sizeof(void*) || !game().ray || !setting("hidden_unseen", 1))
			return false;
		const uint64_t key = ((uint64_t)(uint16_t)(int16_t)floorf(x / 250) << 32) | ((uint64_t)(uint16_t)(int16_t)floorf(y / 250) << 16) | (uint16_t)(int16_t)floorf(z / 250);
		std::map<uint64_t, Sight>::iterator it = sight.find(key);
		if (it != sight.end() && now - it->second.at < 0.5)
			return !it->second.seen;
		if (sightFrame != now)
			sightFrame = now, sightRays = 0;
		if (sightRays >= 32) // asked enough this frame: as it was (or seen)
			return it != sight.end() && !it->second.seen;
		sightRays++;
		bool seen = false;
		for (int k = 0; k < 2 && !seen; k++) {
			const SmsVec3 b = {x, y + (k ? 380.0f : 110.0f), z};
			SmsVec3 hit;
			if (!game().ray(&viewAt, &b, &hit))
				seen = true;
			else {
				const float dx = hit.x - b.x, dy = hit.y - b.y, dz = hit.z - b.z, cx = hit.x - viewAt.x, cy = hit.y - viewAt.y, cz = hit.z - viewAt.z;
				seen = dx * dx + dy * dy + dz * dz < 150.0f * 150.0f || cx * cx + cy * cy + cz * cz < 60.0f * 60.0f; // (at it, or the camera in a wall)
			}
		}
		if (sight.size() > 6000)
			sight.clear();
		Sight sg = {now, seen};
		sight[key] = sg;
		return !seen;
	}
	void draw(SmsMesh mesh, const float m[3][4])
	{
		if (mesh && !tooFar(m[0][3], m[2][3]) && !unseen(m[0][3], m[1][3], m[2][3]))
			api().models->draw(mesh, SMS_FRAME_WORLD, 0, m);
	}

	void untint(std::set<SmsObject>& set, bool parts_)
	{
		for (std::set<SmsObject>::iterator i = set.begin(); i != set.end(); ++i) {
			if (parts_)
				parts->tint(*i, nullptr, 0);
			else if (game().object_set_tint)
				game().object_set_tint(*i, 0);
		}
		set.clear();
	}

	bool partsHave(size_t end) { return parts && parts->size >= end; }

	// A Pianta's own hat (a straw hat, a woman's flowered one: worn models "hat..." and "hw...") left off
	// and its palm-leaf hair hidden, so the Santa hat sits alone; or both back
	static bool ownHat(const char* name) { return name && (!strncmp(name, "hat", 3) || !strncmp(name, "hw", 2)); }
	void bareHead(SmsObject o, int off)
	{
		static const char* const kHair[] = {"yashi_jnt", "leafL_jnt", "leafR_jnt"};
		for (int k = 0; k < 3; k++)
			parts->hide_joint(o, kHair[k], off);
		for (int i = 0; i < 12; i++)
			if (ownHat(parts->worn_name(o, i)))
				parts->hide_worn(o, i, off);
	}
	void unbare()
	{
		for (std::set<SmsObject>::iterator i = bare.begin(); i != bare.end(); ++i)
			bareHead(*i, 0); // Piantas stay all stage long
		bare.clear();
	}

	// Yoshi as Rudolph: reindeer brown whatever fruit he ate, antlers, and a glowing red nose
	void rudolph(const SmsCamera* cam)
	{
		if (!partsHave(offsetof(SmsPartsApi, yoshi_color) + sizeof(void*)))
			return;
		const bool want = config().get_int(handle(), "rudolph", 1) != 0;
		if (want != rudolphOn) {
			parts->yoshi_color(want ? 0x7A4E2EFFu : 0u);
			rudolphOn = want;
		}
		SmsObject y = want ? parts->player_part(SMS_PARTS_YOSHI) : nullptr;
		float hm[3][4];
		if (!y || !parts->joint(y, "jnt_head", hm))
			return;
		draw(antlers, hm);
		draw(nose, hm);
		if (config().get_int(handle(), "rudolph_nose_snow", 1))
			draw(noseSnow, hm);
		// the nose's glow, facing the camera, pulsing a little
		if (cam && puffTex) {
			V l = restToHead(kNoseAt), at;
			at.x = hm[0][0] * l.x + hm[0][1] * l.y + hm[0][2] * l.z + hm[0][3];
			at.y = hm[1][0] * l.x + hm[1][1] * l.y + hm[1][2] * l.z + hm[1][3];
			at.z = hm[2][0] * l.x + hm[2][1] * l.y + hm[2][2] * l.z + hm[2][3];
			float scale = sqrtf(hm[0][0] * hm[0][0] + hm[1][0] * hm[1][0] + hm[2][0] * hm[2][0]);
			V right = norm(v(cam->view[0][0], cam->view[0][1], cam->view[0][2]));
			V camUp = norm(v(cam->view[1][0], cam->view[1][1], cam->view[1][2]));
			float g = (34 + 4 * sinf(now * 3.0f)) * scale;
			V hr = mul(right, g), hu = mul(camUp, g);
			std::vector<SmsTexCorner> c;
			quad(c, add(sub(at, hr), hu), add(add(at, hr), hu), sub(add(at, hr), hu), sub(sub(at, hr), hu), 255, 40, 30, 140);
			api().models->draw_textured(&c[0], (int)c.size(), puffTex, SMS_BLEND_ADD);
		}
	}

	// a first-person mod's camera is on: Mario's head is left out, so his hat and beard are too
	bool firstPerson()
	{
		if (!SMS_API_HAS(&api(), held_fludd) || api().held_fludd->magic != SMS_HELD_FLUDD_MAGIC
		    || !SMS_API_HAS(api().held_fludd, get_state))
			return false;
		SmsHeldFluddState st;
		memset(&st, 0, sizeof st);
		st.size = sizeof st;
		return api().held_fludd->get_state(&st) && st.first_person;
	}
	void drawOn(SmsObject who, const char* joint, SmsMesh mesh)
	{
		float m[3][4];
		if (mesh && parts->joint(who, joint, m))
			draw(mesh, m);
	}

	// The classic retro suit (Allebale, Dec 17: the default): his own shirt, trousers, bib, shoes and cap as the
	// game's model has them (retro_suit_skin.h), posed each frame as his own are (each corner moved with the joints
	// it hangs on, by their weights), drawn in the 1985 colours: red cap and overalls, a brown shirt and shoes.
	// False when one of his joints is not there (his own clothes are shown then).
	bool skinOk = true;
	bool classicSuit(SmsObject mario)
	{
		if (!SMS_API_HAS(&api(), models) || !api().models->draw_triangles)
			return skinOk = false;
		float S[kSkinJoints][3][4];
		for (int j = 0; j < kSkinJoints; j++) {
			float M[3][4];
			if (!parts->joint(mario, kSkinJointName[j], M))
				return false;
			const float (&I)[3][4] = kSkinRest[j];
			for (int r = 0; r < 3; r++)
				for (int c = 0; c < 4; c++)
					S[j][r][c] = M[r][0] * I[0][c] + M[r][1] * I[1][c] + M[r][2] * I[2][c] + (c == 3 ? M[r][3] : 0.0f);
		}
		const int nc = (int)(sizeof(kSkinCorners) / sizeof(kSkinCorners[0])), nt = (int)(sizeof(kSkinTris) / sizeof(kSkinTris[0]));
		static std::vector<V> P, N;
		static std::vector<SmsCorner> out;
		P.resize(nc), N.resize(nc), out.resize(nt * 3);
		for (int i = 0; i < nc; i++) {
			const SkinCorner& k = kSkinCorners[i];
			V p = v(0, 0, 0), n = v(0, 0, 0);
			for (int b = 0; b < 3; b++) {
				const float w = k.w[b];
				if (w <= 0)
					continue;
				const float (&m)[3][4] = S[k.j[b]];
				p = add(p, mul(v(m[0][0] * k.p[0] + m[0][1] * k.p[1] + m[0][2] * k.p[2] + m[0][3],
				                 m[1][0] * k.p[0] + m[1][1] * k.p[1] + m[1][2] * k.p[2] + m[1][3],
				                 m[2][0] * k.p[0] + m[2][1] * k.p[1] + m[2][2] * k.p[2] + m[2][3]), w));
				n = add(n, mul(v(m[0][0] * k.n[0] + m[0][1] * k.n[1] + m[0][2] * k.n[2],
				                 m[1][0] * k.n[0] + m[1][1] * k.n[1] + m[1][2] * k.n[2],
				                 m[2][0] * k.n[0] + m[2][1] * k.n[1] + m[2][2] * k.n[2]), w));
			}
			P[i] = p, N[i] = norm(n);
		}
		static const V light = norm(v(0.3f, 0.9f, 0.35f));
		for (int t = 0; t < nt; t++) {
			for (int c = 0; c < 3; c++) {
				const int i = kSkinTris[t][c];
				const unsigned char* col = kSkinCorners[i].c;
				const float lit = dot(N[i], light), sh = 0.55f + 0.45f * (lit > 0 ? lit : 0.0f);
				SmsCorner& o = out[t * 3 + c];
				o.x = P[i].x, o.y = P[i].y, o.z = P[i].z;
				o.r = (uint8_t)(col[0] * sh), o.g = (uint8_t)(col[1] * sh), o.b = (uint8_t)(col[2] * sh), o.a = 255;
			}
		}
		if (firstPerson()) // his cap left out: it would be in the way of the eyes
			for (int t = 0; t < nt; t++)
				if (kSkinTris[t][3])
					out[t * 3 + 1] = out[t * 3 + 2] = out[t * 3];
		// the overalls' two yellow buttons (a picture's detail, smaller than the corners' colours: made here), domes on the
		// bib's straps where the model's picture has them (ma_mdl1 at rest, on jnt_chest)
		int chest = -1;
		for (int j = 0; j < kSkinJoints; j++)
			if (!strcmp(kSkinJointName[j], "jnt_chest"))
				chest = j;
		if (chest >= 0) {
			const float (&m)[3][4] = S[chest];
			auto tr = [&](V q) { return v(m[0][0] * q.x + m[0][1] * q.y + m[0][2] * q.z + m[0][3], m[1][0] * q.x + m[1][1] * q.y + m[1][2] * q.z + m[1][3],
			                              m[2][0] * q.x + m[2][1] * q.y + m[2][2] * q.z + m[2][3]); };
			auto rot = [&](V q) { return v(m[0][0] * q.x + m[0][1] * q.y + m[0][2] * q.z, m[1][0] * q.x + m[1][1] * q.y + m[1][2] * q.z,
			                               m[2][0] * q.x + m[2][1] * q.y + m[2][2] * q.z); };
			for (int side = -1; side <= 1; side += 2) {
				const V at = v(14.19f * side, 70.59f, 14.53f), n = norm(v(0.42f * side, 0.33f, 0.85f));
				const V a1 = norm(cross(n, v(0, 1, 0))), a2 = cross(a1, n);
				const int kSeg = 10;
				const float r = 3.4f;
				const V tip = tr(add(at, mul(n, 1.6f)));
				const float litTip = dot(norm(rot(n)), light);
				for (int k = 0; k < kSeg; k++) {
					const float t0 = 2 * kPi * k / kSeg, t1 = 2 * kPi * (k + 1) / kSeg;
					const V e0 = add(at, add(mul(a1, r * cosf(t0)), mul(a2, r * sinf(t0)))), e1 = add(at, add(mul(a1, r * cosf(t1)), mul(a2, r * sinf(t1))));
					const V w0 = tr(add(e0, mul(n, 0.3f))), w1 = tr(add(e1, mul(n, 0.3f)));
					const float sh0 = 0.55f + 0.45f * fmaxf(0.0f, dot(norm(rot(add(n, mul(norm(sub(e0, at)), 0.8f)))), light));
					const float sh1 = 0.55f + 0.45f * fmaxf(0.0f, dot(norm(rot(add(n, mul(norm(sub(e1, at)), 0.8f)))), light));
					const float shT = 0.55f + 0.45f * fmaxf(0.0f, litTip);
					const V pts[6] = {tip, w0, w1, tip, w1, w0}; // (both ways round)
					const float shs[6] = {shT, sh0, sh1, shT, sh1, sh0};
					for (int c = 0; c < 6; c++) {
						SmsCorner o;
						o.x = pts[c].x, o.y = pts[c].y, o.z = pts[c].z;
						o.r = (uint8_t)(252 * shs[c]), o.g = (uint8_t)(206 * shs[c]), o.b = (uint8_t)(32 * shs[c]), o.a = 255;
						out.push_back(o);
					}
				}
			}
		}
		api().models->draw_triangles(&out[0], (int)out.size());
		return true;
	}

	// his own moustache folded away (gone) or put back
	// (Dec 17, Allebale: no moustache without the beard. The folding is in the model's own data, which outlives the mod:
	// the mod switched off or reloaded with it folded left it so, and the next one took the folded corners for a model
	// not the game's own and never put it back. Now: folded corners are taken as folded (and put back), and the mod's
	// end puts it back.)
	SmsObject tacheMario = nullptr;
	void shaveMoustache(SmsObject mario, bool gone)
	{
		if (!partsHave(offsetof(SmsPartsApi, set_vertex) + sizeof(void*)))
			return;
		if (mario != tacheMario) { // (a Mario not looked at yet: is his moustache folded away already?)
			tacheMario = mario, tacheLeft = false;
			int folded = 0, own = 0;
			for (int i = 0; i < kMoustacheCount; i++) {
				float p[3];
				if (!parts->vertex(mario, kMoustache[i].index, p))
					break;
				if (fabsf(p[0] - kInsideHead[0]) < 0.02f && fabsf(p[1] - kInsideHead[1]) < 0.02f && fabsf(p[2] - kInsideHead[2]) < 0.02f)
					folded++;
				else if (fabsf(p[0] - kMoustache[i].at[0]) < 0.02f && fabsf(p[1] - kMoustache[i].at[1]) < 0.02f && fabsf(p[2] - kMoustache[i].at[2]) < 0.02f)
					own++;
			}
			if (folded == kMoustacheCount)
				tacheGone = true, info("Mario's moustache was left folded away: it goes back when wanted");
			else if (own == kMoustacheCount)
				tacheGone = false;
			else {
				warn("Mario's model is not the game's own: his moustache is left as it is");
				tacheLeft = true;
			}
		}
		if (gone == tacheGone || tacheLeft)
			return;
		if (gone) {
			for (int i = 0; i < kMoustacheCount; i++) { // the model as the file has it?
				float p[3];
				if (!parts->vertex(mario, kMoustache[i].index, p) || fabsf(p[0] - kMoustache[i].at[0]) > 0.02f
				    || fabsf(p[1] - kMoustache[i].at[1]) > 0.02f || fabsf(p[2] - kMoustache[i].at[2]) > 0.02f) {
					warn("Mario's model is not the game's own: his moustache is left as it is");
					tacheLeft = true;
					return;
				}
			}
			for (int i = 0; i < kMoustacheCount; i++)
				parts->set_vertex(mario, kMoustache[i].index, kInsideHead);
		} else
			for (int i = 0; i < kMoustacheCount; i++)
				parts->set_vertex(mario, kMoustache[i].index, kMoustache[i].at);
		tacheGone = gone;
	}

	// Santa Mario: his clothes Santa red, his shoes black boots, a Santa hat, a belt, fur cuffs (and a beard)
	// Christmas FLUDD: red and green, with gold handles, wrapped in a gold ribbon with a bow and holly
	void santa()
	{
		if (!partsHave(offsetof(SmsPartsApi, yoshi_color) + sizeof(void*)))
			return;
		// a stage with an object named "Retro Mario" (Super Mario Bros): the retro suit, whatever his costume
		if (retroMarioLooks < 60 && game().find_object) {
			retroMarioLooks++;
			if (game().find_object("Retro Mario"))
				retroMario = true, retroMarioLooks = 99, info("Mario wears the retro suit here");
		}
		// "retro_look": 0 his own suit's shapes in the 1985 colours (classicSuit), 1 the suit of blocks, 2 off
		const int look = config().get_int(handle(), "retro_look", 0), chosen = config().get_int(handle(), "costume", 1);
		const bool stageRetro = retroMario && look != 2 && !wardrobePicked;
		const bool retro = stageRetro || chosen >= 3, blocks = retro && (stageRetro ? look == 1 : chosen == 4);
		if (blocks && !rCap && SMS_API_HAS(&api(), models))
		{
			rCap = make(retroCap);
			for (size_t i = 0; i < sizeof(kRetroPieces) / sizeof(kRetroPieces[0]); i++) {
				Mesh m;
				retroPiece(m, kRetroPieces[i]);
				rPiece[i] = api().models->create(handle(), &m.corners[0], (int)m.corners.size());
			}
		}
		const int costume = retro ? 3 : chosen; // 0 none, 1 Santa, 2 an elf, 3 retro (the setting's 3 and 4: its two looks)
		const bool suit   = costume == 1 || costume == 2 || costume == 3, elf = costume == 2;
		const bool xf   = config().get_int(handle(), "christmas_fludd", 1) != 0;
		SmsObject mario = parts->player_part(SMS_PARTS_MARIO);
		SmsObject fludd = parts->player_part(SMS_PARTS_FLUDD);
		if (mario && (suit || santaOn || suitWorn != costume)) {
			// the body's materials are _mat_head, _mat_head(2)..(8) (one picture for all): (2) the overalls'
			// bib, _mat_head the shirt and trousers, (3) and (4) the shoes, (5) and (6) the gloves, (7) the
			// cap, (8) the face. A tint holds for every name holding the one given, so all first, then back.
			// his own cap off under the Santa hat: the cap model (and the hair shown without it) and the
			// cap in his body's model (_mat_head(7))
			if (suit != capOff && partsHave(offsetof(SmsPartsApi, hide) + sizeof(void*))
			    && SMS_API_HAS(&api(), player) && player().set_hidden_parts) {
				player().set_hidden_parts(suit ? SMS_PLAYER_PART_CAP : 0);
				parts->hide(mario, "_mat_head(7)", suit ? 1 : 0);
				capOff = suit;
			}
			// the retro suit's blocks in place of his own shirt, trousers, bib and shoes: those left out (all "_mat_head"
			// parts, then his gloves and face back; his cap stays out under the retro cap)
			const bool blockClothes = costume == 3 && (blocks ? rPiece[0] != 0 : skinOk);
			if (blockClothes != clothesHidden && partsHave(offsetof(SmsPartsApi, hide) + sizeof(void*))) {
				if (blockClothes) {
					parts->hide(mario, "_mat_head", 1);
					parts->hide(mario, "_mat_head(5)", 0), parts->hide(mario, "_mat_head(6)", 0), parts->hide(mario, "_mat_head(8)", 0);
				} else {
					parts->hide(mario, "_mat_head", 0);
					if (capOff)
						parts->hide(mario, "_mat_head(7)", 1);
				}
				clothesHidden = blockClothes;
			}
			if (costume == 3) { // the retro suit: red overalls (his shirt and trousers are one), brown shoes, bare hands
				parts->tint(mario, "_mat_head", 0xB53120F8u);
				parts->tint(mario, "_mat_head(", 0);
				parts->tint(mario, "_mat_head(2)", 0xB53120F8u);
				parts->tint(mario, "_mat_head(3)", 0x6B4C12F0u);
				parts->tint(mario, "_mat_head(4)", 0x6B4C12F0u);
				parts->tint(mario, "_mat_head(5)", 0xEA9E5AE0u);
				parts->tint(mario, "_mat_head(6)", 0xEA9E5AE0u);
			} else if (suit) {
				const SmsColor cloth = elf ? 0x1E8238F0u : 0xB8121CF0u; // an elf's green, Santa's red
				parts->tint(mario, "_mat_head", cloth);
				parts->tint(mario, "_mat_head(", 0);
				parts->tint(mario, "_mat_head(2)", cloth);
				parts->tint(mario, "_mat_head(3)", 0x1C1A1EE6u);
				parts->tint(mario, "_mat_head(4)", 0x1C1A1EE6u);
			} else
				parts->tint(mario, "", 0);
			santaOn  = suit;
			suitWorn = costume;
		}
		if (fludd && (xf || fluddOn)) {
			if (xf) {
				parts->tint(fludd, "_mat_G_main", 0xC0182AE8u);
				parts->tint(fludd, "_mat_G_main_tank", 0);
				parts->tint(fludd, "_mat_froater(2)", 0x1C8A3CE8u);
				parts->tint(fludd, "_mat_froater(3)", 0xE0B03CA0u);
			} else
				parts->tint(fludd, "", 0);
			fluddOn = xf;
		}
		// his own moustache: gone with "No Mario moustache", and under Santa's beard (a white one over it)
		const bool noTache = config().get_int(handle(), "no_moustache", 0) != 0;
		if (mario)
			shaveMoustache(mario, noTache || (suit && costume != 3 && config().get_int(handle(), "santa_beard", 1) != 0));
		// with his moustache gone (and his model the game's own), a mouth where it was
		if (mario && tacheGone && !tacheLeft && !firstPerson())
			drawOn(mario, kFaceJoint, sMouth);
		if (mario && costume == 3 && !blocks)
			skinOk = classicSuit(mario);
		else if (mario && costume == 3) {
			if (!firstPerson())
				drawOn(mario, kFaceJoint, rCap);
			for (size_t i = 0; i < sizeof(kRetroPieces) / sizeof(kRetroPieces[0]); i++)
				drawOn(mario, kRetroPieces[i].joint, rPiece[i]);
		} else if (mario && suit) {
			if (!firstPerson()) {
				drawOn(mario, kFaceJoint, elf ? eHat : sHat);
				if (elf)
					drawOn(mario, kFaceJoint, eEars);
				if (config().get_int(handle(), "santa_beard", 1)) {
					// his own moustache goes with the beard (shaveMoustache); a white one unless he is clean shaven
					drawOn(mario, kFaceJoint, sBeard);
					if (!noTache)
						drawOn(mario, kFaceJoint, sTache);
				}
			}
			drawOn(mario, "jnt_waist", sBelt);
			drawOn(mario, "jnt_arm_R2", sCuffR);
			drawOn(mario, "jnt_arm_L2", sCuffL);
			drawOn(mario, "jnt_leg_R2", sLegR);
			drawOn(mario, "jnt_leg_L2", sLegL);
		}
		// the ribbon only on a FLUDD Mario wears (none before he finds it, or once a stage takes it away)
		SmsPlayer pl = SmsPlayer();
		pl.size      = sizeof pl;
		if (fludd && xf && player().get && player().get(&pl) && pl.valid && pl.has_fludd)
			drawOn(fludd, "jnt_G_main", fluddDeco);
	}

	// FLUDD throws snowballs ("snowball_fludd", Off): its spray nozzle's stream is turned down, and a fast
	// snowball made in its place every so often, from the same place and the same way but faster and
	// bigger, drawn by the mod (the game's drop unseen under it), bursting into snow where it lands. It
	// still hits as the game's water does, and uses the tank's water.
	static const uint32_t kSnowTag = 0x534E0000u; // "SN"
	bool snowballsOn()
	{
		return config().get_int(handle(), "snowball_fludd", 0) != 0 && SMS_API_HAS(&api(), water)
		       && SMS_API_HAS(&api(), models);
	}
	int onWaterEmit(SmsEvWaterEmit& e)
	{
		if (e.player == 0)
			gameEmitAt = api().core->time();
		if (!snowballsOn() || e.player < 0 || e.player > 1)
			return SMS_CONTINUE;
		SmsPlayer p;
		memset(&p, 0, sizeof p);
		p.size = sizeof p;
		if (!player().get || !player().get(&p) || !p.valid || p.current_nozzle != 0 || p.in_water)
			return SMS_CONTINUE; // the underwater nozzle, or under water: its own water
		if (now - lastSnowball[e.player] < 0.16f)
			return SMS_CANCEL;
		lastSnowball[e.player] = now;
		SmsWaterDrop d = e.drop;
		d.size = sizeof d;
		d.velocity.x *= 1.9f, d.velocity.y *= 1.9f, d.velocity.z *= 1.9f;
		d.velocity.y += 2.0f;            // a little lob, so it carries
		d.drop_size  = d.drop_size * 1.5f + 2;
		d.hit_radius = d.hit_radius * 1.6f + 10;
		d.hit_height = d.hit_height * 1.6f + 10;
		d.alive      = d.alive * 2 + 20;
		d.attack     = d.attack > 0 ? d.attack : 1;
		d.tag        = kSnowTag | (uint32_t)e.player;
		d.unseen     = 1;
		d.player     = e.player;
		if (api().water->emit(&d) >= 0)
			api().water->use(e.player, 6);
		return SMS_CANCEL;
	}
	int onWaterLand(SmsEvWaterLand& e)
	{
		if ((e.tag & 0xFFFF0000u) != kSnowTag)
			return SMS_CONTINUE;
		V at = v(e.position.x, e.position.y, e.position.z);
		for (int i = 0; i < 5; i++) {
			float a = 2 * kPi * i / 5;
			addPuff(add(at, v(cosf(a) * 14, 6 + 4 * (i & 1), sinf(a) * 14)), 24);
		}
		addPuff(add(at, v(0, 10, 0)), 34);
		return SMS_CANCEL; // it bursts: no rolling on as water
	}
	void drawSnowballs()
	{
		if (!ball || !SMS_API_HAS(&api(), water))
			return;
		const int n = api().water->count();
		for (int i = 0; i < n; i++) {
			SmsWaterDrop d;
			memset(&d, 0, sizeof d);
			d.size = sizeof d;
			if (!api().water->get(i, &d) || (d.tag & 0xFFFF0000u) != kSnowTag)
				continue;
			const float sc = (d.drop_size > 1 ? d.drop_size : 8) / 10;
			const float m[3][4] = {{sc, 0, 0, d.position.x}, {0, sc, 0, d.position.y}, {0, 0, sc, d.position.z}};
			draw(ball, m);
		}
	}

	// Gingerbread men: found once a stage (its markers), then each wanders round where he started (a spot
	// picked within 7 m, walked to, a pause, the next). Mario within 12 m: he runs after him, and close enough
	// he swings at him (a point of health and a knock back, then a moment before he can again). Jumped on,
	// he crumbles, and is back where he started half a minute later. Mario far off again: he walks home.
	static float frand(unsigned& s)
	{
		s = s * 1103515245u + 12345u;
		return ((s >> 8) & 0xFFFF) / 65535.0f;
	}
	// a step his way, kept out of walls and on the ground: false when a wall stopped him
	bool gingerStep(Ginger& g, float tx, float tz, float speed, float turn, float dt)
	{
		float dx = tx - g.at.x, dz = tz - g.at.z;
		float want = atan2f(dx, dz), dy = want - g.yaw;
		while (dy > kPi) dy -= 2 * kPi;
		while (dy < -kPi) dy += 2 * kPi;
		g.yaw += dy * (dt * turn < 1 ? dt * turn : 1);
		if (fabsf(dy) > 1.0f)
			speed *= 0.3f;
		g.speed = speed;
		SmsVec3 want3 = {g.at.x + sinf(g.yaw) * speed * dt, g.at.y + 60, g.at.z + cosf(g.yaw) * speed * dt}, out = want3;
		if (game().out_of_walls)
			game().out_of_walls(&want3, 40.0f, &out, nullptr);
		SmsGround gr;
		memset(&gr, 0, sizeof gr);
		gr.size = sizeof gr;
		{ // not over an edge (a roof's): a step a little ahead must have ground near his feet, or he stays
			const float ahead = 70;
			SmsVec3 edge = {out.x + sinf(g.yaw) * ahead, g.at.y + 120, out.z + cosf(g.yaw) * ahead};
			if (game().ground && (!game().ground(&edge, &gr) || gr.floor < g.at.y - 150)) {
				g.speed = 0;
				return false;
			}
		}
		const float moved = (out.x - g.at.x) * (out.x - g.at.x) + (out.z - g.at.z) * (out.z - g.at.z);
		g.at.x = out.x, g.at.z = out.z;
		SmsVec3 probe = {g.at.x, g.at.y + 120, g.at.z};
		if (game().ground && game().ground(&probe, &gr) && gr.floor > g.at.y - 8 && gr.floor < g.at.y + 200)
			g.at.y = gr.floor;
		return moved >= (speed * dt * 0.3f) * (speed * dt * 0.3f);
	}
	void addPuddle(V at, float size, float life, float grow, Rgb col, uint8_t a, unsigned& seed, V n = v(0, 1, 0))
	{
		if (puddles.size() >= 64)
			puddles.erase(puddles.begin());
		Puddle pd = {at, now, size, life, frand(seed) * 2 * kPi, grow, col.r, col.g, col.b, a, n};
		puddles.push_back(pd);
	}
	// the puddles, lying flat on the ground where they were left
	void drawPuddles()
	{
		while (!puddles.empty() && now - puddles[0].born > puddles[0].life)
			puddles.erase(puddles.begin());
		if (puddles.empty() || !SMS_API_HAS(&api(), models) || !api().models->draw_textured)
			return;
		if (!puddleTex && api().models->texture_create) {
			std::vector<uint8_t> px = puddlePicture(64);
			puddleTex = api().models->texture_create(handle(), &px[0], 64, 64);
		}
		if (!puddleTex)
			return;
		std::vector<SmsTexCorner> c;
		for (size_t i = 0; i < puddles.size(); i++) {
			const Puddle& pd = puddles[i];
			const float age = now - pd.born;
			float s = pd.size * (age < pd.grow ? 0.25f + 0.75f * age / pd.grow : 1.0f);
			float fade = pd.life - age < 3 ? (pd.life - age) / 3 : 1.0f; // drying away over its last 3 s
			s *= 0.85f + 0.15f * fade;
			V f = mul(v(sinf(pd.yaw), 0, cosf(pd.yaw)), s), r = mul(v(cosf(pd.yaw), 0, -sinf(pd.yaw)), s);
			V p = add(pd.p, v(0, 1.5f + 0.01f * (float)i, 0));
			if (pd.n.y < 0.5f) { // on a wall: flat against it, a little taller than wide (running down it)
				const V across = norm(cross(v(0, 1, 0), pd.n)), tilt = v(0, 1, 0);
				const float c = cosf(pd.yaw * 0.15f), sn = sinf(pd.yaw * 0.15f); // turned only a little
				r = mul(add(mul(across, c), mul(tilt, sn)), s), f = mul(sub(mul(tilt, c), mul(across, sn)), s * 1.25f);
				p = add(pd.p, mul(pd.n, 1.5f + 0.01f * (float)i));
			}
			quad(c, add(sub(p, r), f), add(add(p, r), f), sub(add(p, r), f), sub(sub(p, r), f), pd.r, pd.g, pd.b,
			     (uint8_t)(pd.a * fade));
		}
		api().models->draw_textured(&c[0], (int)c.size(), puddleTex, SMS_BLEND_ALPHA);
	}
	// one of the level's spare coins brought to where a gingerbread man ended, a little up off the ground
	void dropCoin(V at)
	{
		if (nextCoin >= gingerCoins.size() || !game().object_set_position)
			return;
		SmsVec3 p = {at.x, at.y + 60, at.z};
		game().object_set_position(gingerCoins[nextCoin++], &p);
	}
	// Which of these to draw: the `most` nearest `from` within `within`. The game draws at most 96 of the mods'
	// models a moment (all mods together), so the far ones are left out, and the snowmen keep theirs.
	static std::vector<char> nearest(const std::vector<V>& at, V from, int most, float within)
	{
		std::vector<std::pair<float, size_t> > d;
		for (size_t i = 0; i < at.size(); i++) {
			const float dx = at[i].x - from.x, dy = at[i].y - from.y, dz = at[i].z - from.z, d2 = dx * dx + dy * dy + dz * dz;
			if (d2 < within * within)
				d.push_back(std::make_pair(d2, i));
		}
		std::sort(d.begin(), d.end());
		std::vector<char> show(at.size(), 0);
		for (size_t k = 0; k < d.size() && (int)k < most; k++)
			show[d[k].second] = 1;
		return show;
	}
	V viewPoint(const SmsPlayer& p)
	{
		SmsCamera cam;
		memset(&cam, 0, sizeof cam);
		cam.size = sizeof cam;
		if (SMS_API_HAS(&api(), camera) && api().camera->get(&cam) && cam.valid)
			return v(cam.position.x, cam.position.y, cam.position.z);
		return v(p.position.x, p.position.y, p.position.z);
	}
	// FLUDD's flying water passing through a round space at `at` (its drops used up on it): any this tick
	bool sprayHit(V at, float rad, float lo, float hi, float* wayX = nullptr, float* wayZ = nullptr)
	{
		const SmsWaterApi* wa = SMS_API_HAS(&api(), water) ? api().water : nullptr;
		if (!wa || !wa->count || !wa->get)
			return false;
		bool hit = false;
		const int nd = wa->count();
		for (int k = 0; k < nd; k++) {
			SmsWaterDrop wd;
			memset(&wd, 0, sizeof wd);
			wd.size = sizeof wd;
			if (!wa->get(k, &wd) || wd.landed || wd.tag != 0)
				continue;
			const float sp2 = wd.velocity.x * wd.velocity.x + wd.velocity.y * wd.velocity.y + wd.velocity.z * wd.velocity.z;
			const float dx = wd.position.x - at.x, dz = wd.position.z - at.z, dy = wd.position.y - at.y;
			if (sp2 > 8.0f * 8.0f && dx * dx + dz * dz < rad * rad && dy > lo && dy < hi) {
				hit = true;
				const float hv = sqrtf(wd.velocity.x * wd.velocity.x + wd.velocity.z * wd.velocity.z);
				if (wayX && wayZ && hv > 0.01f) // the way the water flies, added up
					*wayX += wd.velocity.x / hv, *wayZ += wd.velocity.z / hv;
				wd.alive = 0;
				if (wa->set)
					wa->set(k, &wd);
			}
		}
		return hit;
	}
	// FLUDD Weapons' shots, bursts and goop on one of this mod's enemies (weapon_hits.h): `kind` and `i` tell it
	// from the others
	WeaponHits weapons;
	WeaponHits::Taken shotAt(int kind, size_t i, V at, float rad, float lo, float hi, float dt, float tough = 1)
	{
		return weapons.take((uint32_t)kind << 16 | (uint32_t)(i & 0xFFFF), at.x, at.y, at.z, rad, lo, hi, dt, api().core->time(), tough);
	}
	// Mario hit from `from`: a point of health, knocked off his feet away from it, facing it
	void knockMario(const SmsPlayer& p, V from, float push, float up)
	{
		const bool canHurt = SMS_API_HAS(&api(), player) && player().size >= offsetof(SmsPlayerApi, hurt) + sizeof(void*) && player().hurt;
		if (!canHurt || p.invincible)
			return;
		const float dx = p.position.x - from.x, dz = p.position.z - from.z;
		player().hurt(1);
		if (player().set_yaw)
			player().set_yaw(atan2f(-dx, -dz) * 57.29578f);
		if (player().set_status)
			player().set_status(0x208B3, 0);
		if (player().set_forward_speed)
			player().set_forward_speed(-push);
		SmsVec3 kb = p.velocity;
		kb.y = up;
		if (player().set_velocity)
			player().set_velocity(&kb);
	}
	// a bauble's step, as a gingerbread man's (kept out of walls, on the ground): false when a wall stopped it
	// Off the edge of something (a roof): falling till it lands on what is below; nothing below at all (out of
	// the level): back home at once
	template <class T> void fall(T& e, float dt)
	{
		SmsGround gr;
		memset(&gr, 0, sizeof gr);
		gr.size = sizeof gr;
		SmsVec3 probe = {e.at.x, e.at.y + 40, e.at.z};
		if (!game().ground || !game().ground(&probe, &gr) || gr.floor < e.at.y - 20000) {
			e.at = e.home, e.vy = 0;
			return;
		}
		if (gr.floor >= e.at.y - 8) { // on the ground
			e.vy = 0;
			return;
		}
		e.vy = fmaxf(e.vy - 2600.0f * dt, -3000.0f);
		e.at.y += e.vy * dt;
		if (e.at.y <= gr.floor)
			e.at.y = gr.floor, e.vy = 0;
	}
	bool bombStep(Bomb& b, float tx, float tz, float speed, float turn, float dt)
	{
		Ginger g;
		g.at = b.at, g.yaw = b.yaw, g.home = b.home;
		const bool ok = gingerStep(g, tx, tz, speed, turn, dt);
		b.at = g.at, b.yaw = g.yaw, b.speed = g.speed;
		return ok;
	}

	// Bauble Bob-ombs (the mod's own enemy): found once a stage by their markers, invisible coins named "Bauble N".
	// Each waddles round where it starts, its key turning. Mario near: its fuse lights (sparks at its loop, its
	// glass flashing white, faster as it burns down) and it runs after him; the fuse out or him reached, it
	// explodes (a point of health and a knock back within 3 m). Water puts the fuse out for a while. Jumped on,
	// it shatters like a glass bauble and leaves a coin. Back where it started 25 s after either.
	static constexpr float kBombR = 46, kBombFootY = 14; // its radius; how high its feet hold it
	// Coins as Christmas presents: every coin the stage makes (SMS_EV_ITEM_SETUP) drawn as one, turning, while
	// it is out (not taken, not waiting in a box); the game's coin models (shared by all coins of a kind) hidden.
	// The level's markers for this mod's enemies ("Gingerbread N", "Bauble N") are left out.
	struct CoinSeen {
		SmsObject o;
		int kind;   // 0 coin, 1 red, 2 blue
		bool taken;
		int marker; // -1 not looked at yet, 0 a coin, 1 a marker
		bool hid;   // its model hidden for retro coins (each: coins from different scenes have models of their own)
	};
	std::vector<CoinSeen> coinsSeen;
	SmsMesh presentMesh[3] = {0, 0, 0};
	bool presentsTried = false;
	bool coinModelHidden[3] = {false, false, false};
	static constexpr float kCoinMiddle = 50; // a coin's middle above its place
	bool hudPresents = false; // the HUD's coin pictures asked for
	bool coinsStageLive = false; // the stage's coins all made (its next coin made is a new stage's)
	static bool markerName(const char* n)
	{
		if (!n)
			return false;
		if (!strncmp(n, "Bauble ", 7))
			return true;
		if (!strncmp(n, "Gnome ", 6))
			return true;
		return !strncmp(n, "Gingerbread ", 12) && strncmp(n, "Gingerbread coin", 16) != 0;
	}
	~ChristmasAdditions() // the coins' own models back, the HUD's own coins again from the next stage
	{
		if (tacheGone && !tacheLeft && parts && partsHave(offsetof(SmsPartsApi, set_vertex) + sizeof(void*)))
			if (SmsObject mario = parts->player_part(SMS_PARTS_MARIO)) // (his moustache back: it lives in the model, not the mod)
				for (int i = 0; i < kMoustacheCount; i++)
					parts->set_vertex(mario, kMoustache[i].index, kMoustache[i].at);
		musicStop();
		showCoinModels(true);
		presentsHud(false);
		starsHud(false);
		for (size_t i = 0; i < shinesSeen.size(); i++)
			if (shinesSeen[i].hidden)
				parts->hide(shinesSeen[i].o, "", 0);
	}
	void presentsHud(bool on)
	{
		if (!parts || parts->size < offsetof(SmsPartsApi, hud_picture) + sizeof(void*) || !parts->hud_picture || on == hudPresents)
			return;
		hudPresents = on;
		if (!on) {
			parts->hud_picture("c_ic", nullptr, 0, 0), parts->hud_picture("d_ic", nullptr, 0, 0);
			return;
		}
		std::vector<uint8_t> px;
		presentPicture(px, 0);
		parts->hud_picture("c_ic", &px[0], 64, 64);
		presentPicture(px, 2);
		parts->hud_picture("d_ic", &px[0], 64, 64);
	}
	// the coins' own models (one shared by every coin of a kind) hidden or shown again
	void showCoinModels(bool shown)
	{
		for (size_t i = 0; i < coinsSeen.size(); i++) {
			CoinSeen& c = coinsSeen[i];
			if (coinModelHidden[c.kind] == !shown || c.taken || c.marker == 1)
				continue;
			if (parts->hide(c.o, "", shown ? 0 : 1) > 0)
				coinModelHidden[c.kind] = !shown;
		}
	}
	// a level that wants its coins as coins: an object named "No presents" there (Super Mario Bros)
	int plainCoinLooks = 0;
	bool plainCoins = false;
	bool plainCoinsHere()
	{
		if (plainCoinLooks < 60 && game().find_object && !plainCoins)
			plainCoinLooks++, plainCoins = game().find_object("No presents") != nullptr;
		return plainCoins;
	}
	// a level whose coins are Super Mario Bros' own: an object named "Retro coins" there (Super Mario Bros). Its coins
	// (not red or blue ones) drawn as the level's coin pictures, turning: the underground's where a music box plays
	// smb-underground, the castle's in smb-castle or smb-arena, the overworld's elsewhere; the game's coin model hidden
	static constexpr int kRetroLayers = 9;
	static constexpr float kRetroThick = 18;
	int retroLooks = 0;
	bool retroHere = false;
	SmsTexture retroTex[3] = {0, 0, 0};
	bool retroCoinsHere()
	{
		if (retroLooks < 60 && game().find_object && !retroHere)
			retroLooks++, retroHere = game().find_object("Retro coins") != nullptr;
		return retroHere;
	}
	void showCoinKind(int kind, bool shown)
	{
		for (size_t i = 0; i < coinsSeen.size() && coinModelHidden[kind] == shown; i++) {
			CoinSeen& c = coinsSeen[i];
			if (c.kind != kind || c.taken || c.marker == 1)
				continue;
			if (parts->hide(c.o, "", shown ? 0 : 1) > 0)
				coinModelHidden[kind] = !shown;
		}
	}
	int retroLook(V at)
	{
		for (size_t i = 0; i < zones.size(); i++) {
			const MusicZone& z = zones[i];
			if (at.x < z.lo.x || at.x > z.hi.x || at.y < z.lo.y || at.y > z.hi.y || at.z < z.lo.z || at.z > z.hi.z)
				continue;
			if (z.track.find("underground") != std::string::npos)
				return 1;
			if (z.track.find("castle") != std::string::npos || z.track.find("arena") != std::string::npos)
				return 2;
		}
		return 0;
	}
	void retroCoins(const SmsPlayer& p)
	{
		const SmsModelApi* md = api().models;
		if (!retroTex[0] && md->texture_create) {
			retroTex[0] = md->texture_create(handle(), kCoinOverPic, kCoinOverPicW, kCoinOverPicH);
			retroTex[1] = md->texture_create(handle(), kCoinUnderPic, kCoinUnderPicW, kCoinUnderPicH);
			retroTex[2] = md->texture_create(handle(), kCoinCastlePic, kCoinCastlePicW, kCoinCastlePicH);
		}
		const bool drawn = retroTex[2] && md->draw_textured;
		showCoinKind(1, true), showCoinKind(2, true);
		for (size_t i = 0; i < coinsSeen.size(); i++) { // (every coin: one call hid only the coins sharing its model)
			CoinSeen& cs = coinsSeen[i];
			if (cs.kind == 0 && !cs.taken && cs.marker != 1 && cs.hid != drawn && parts->hide(cs.o, "", drawn ? 1 : 0) > 0)
				cs.hid = drawn;
		}
		if (!drawn)
			return;
		const V eye = viewPoint(p);
		const float spin = (float)fmod(api().core->time() * 2.2, 2 * kPi);
		static std::vector<SmsTexCorner> c[3];
		for (int k = 0; k < 3; k++)
			c[k].clear();
		const float hw = 40, hh = 56; // the picture's own pixels, one a unit
		for (size_t i = 0; i < coinsSeen.size(); i++) {
			CoinSeen& cs = coinsSeen[i];
			if (cs.taken || cs.kind != 0)
				continue;
			if (cs.marker < 0)
				cs.marker = game().object_name && markerName(game().object_name(cs.o)) ? 1 : 0;
			if (cs.marker || (api().actor->flags(cs.o) & (SMS_ACTOR_FLAG_DEAD | SMS_ACTOR_FLAG_HIDDEN)))
				continue;
			SmsVec3 at;
			if (!game().object_position(cs.o, &at))
				continue;
			const float dx = at.x - eye.x, dy = at.y - eye.y, dz = at.z - eye.z;
			if (dx * dx + dy * dy + dz * dz > 12000.0f * 12000.0f || tooFar(at.x, at.z))
				continue;
			const V mid = v(at.x, at.y + kCoinMiddle, at.z);
			if (unseen(mid.x, mid.y, mid.z))
				continue;
			const float a = spin + (float)(i % 7) * 0.9f;
			const V side = v(cosf(a) * hw, 0, -sinf(a) * hw), thick = v(sinf(a), 0, cosf(a));
			std::vector<SmsTexCorner>& o = c[retroLook(mid)];
			// 3D: the picture in layers through the coin's thickness (its pixels' edges make its rim), the inner
			// ones darker; the coin in the middle of its 128 by 128 picture, 80 by 112 of it
			for (int l = 0; l < kRetroLayers; l++) {
				const float d = ((float)l / (kRetroLayers - 1) - 0.5f) * kRetroThick;
				const V m = add(mid, mul(thick, d));
				const V A = v(m.x - side.x, m.y + hh, m.z - side.z), B = v(m.x + side.x, m.y + hh, m.z + side.z);
				const V C = v(m.x + side.x, m.y - hh, m.z + side.z), D = v(m.x - side.x, m.y - hh, m.z - side.z);
				const uint8_t lit = (l == 0 || l == kRetroLayers - 1) ? 255 : 150;
				texQuad(o, A, B, C, D, 0.1875f, 0.0625f, 0.8125f, 0.9375f, lit); // (both faces: it turns)
				texQuad(o, B, A, D, C, 0.8125f, 0.0625f, 0.1875f, 0.9375f, lit);
			}
		}
		for (int k = 0; k < 3; k++)
			if (!c[k].empty())
				md->draw_textured(&c[k][0], (int)c[k].size(), retroTex[k], SMS_BLEND_ALPHA);
	}
	void presentsTick(const SmsPlayer& p)
	{
		if (retroCoinsHere()) {
			presentsHud(false);
			retroCoins(p);
			return;
		}
		const bool on = setting("presents", 1) != 0 && !plainCoinsHere();
		presentsHud(on);
		if (on && !presentMesh[0] && !presentsTried) {
			presentsTried = true;
			for (int k = 0; k < 3; k++) {
				Mesh m;
				present(m, k);
				presentMesh[k] = api().models->create(handle(), &m.corners[0], (int)m.corners.size());
			}
			if (!presentMesh[2])
				warn("too few models left for the presents (the game keeps so many for all mods): coins stay coins");
		}
		const bool drawn = on && presentMesh[2];
		showCoinModels(!drawn);
		if (!drawn)
			return;
		const V eye = viewPoint(p);
		const float spin = (float)fmod(api().core->time() * 2.2, 2 * kPi);
		for (size_t i = 0; i < coinsSeen.size(); i++) {
			CoinSeen& c = coinsSeen[i];
			if (c.taken)
				continue;
			if (c.marker < 0)
				c.marker = game().object_name && markerName(game().object_name(c.o)) ? 1 : 0;
			if (c.marker || !presentMesh[c.kind] || (api().actor->flags(c.o) & (SMS_ACTOR_FLAG_DEAD | SMS_ACTOR_FLAG_HIDDEN)))
				continue;
			SmsVec3 at;
			if (!game().object_position(c.o, &at))
				continue;
			const float dx = at.x - eye.x, dy = at.y - eye.y, dz = at.z - eye.z;
			if (dx * dx + dy * dy + dz * dz > 12000.0f * 12000.0f)
				continue;
			// turning about y; its middle where the coin's is (a coin stands on its place)
			const float a = spin + (float)(i % 7) * 0.9f, ca = cosf(a), sa = sinf(a);
			const float m[3][4] = {{ca, 0, sa, at.x}, {0, 1, 0, at.y + kCoinMiddle}, {-sa, 0, ca, at.z}};
			if (!tooFar(m[0][3], m[2][3]) && !unseen(m[0][3], m[1][3], m[2][3]))
				api().models->draw(presentMesh[c.kind], SMS_FRAME_WORLD, 0, m);
		}
	}

	// Santa: found once a stage by his name ("Santa": an NPC, such as a Pianta, whose own model is hidden, or an
	// invisible coin), drawn where it stands. He turns to Mario when he comes near and waves; talked to (an NPC's
	// talk, B), the game's balloon says his lines (SMS_EV_TALK's text), one after another.
	SmsMesh santaMesh = 0, santaArms[2] = {0, 0};
	bool santaHere = false;
	int santaLooks = 0;
	double santaLookedAt = -10;
	V santaAt = v(0, 0, 0), santaHome = v(0, 0, 0); // where he is drawn; where the level put him
	float santaYaw = 0, santaWave = 0, santaTalk = -1, santaClock = -1;
	float santaSize = 1; // the NPC's scale in the level (Allebale, Dec 12: 3 made only his collision bigger)
	int santaLine = -1; // the line said last (the first talk says line 0)
	SmsObject santaObj = 0;
	bool santaSpoke = false;
	int talkLogs = 0;
	bool santaHidden = false; // the NPC's own model drawn tiny, its hat off
	bool santaLying = false;  // the level tipped him over: hurt, on his back
	void santaTick(const SmsPlayer& p)
	{
		// looked for again every second while he isn't found: the first frames of a stage come before its NPCs, and
		// after eight early looks he was given up, his Pianta left standing in the stable with no Santa (Allebale)
		const double lookNow = api().core->time();
		if (!santaHere && lookNow - santaLookedAt > 1.0 && game().find_object && game().object_position) {
			santaLooks++, santaLookedAt = lookNow;
			SmsObject o = game().find_object("Santa");
			SmsVec3 at;
			if (o && game().object_position(o, &at)) {
				santaHere = true, santaObj = o, santaAt = santaHome = v(at.x, at.y, at.z), santaLooks = 99, santaHidden = false;
				santaLying = lyingAt(santaAt), santaYaw = objectYaw(santaAt) * kPi / 180;
				santaSize = objectScale(santaAt);
				info("Santa is here (size %.2f)", santaSize);
			}
		}
		if (!santaHere)
			return;
		SmsVec3 now;
		// a big Santa stays where the level put him: his NPC is moved out to his front (below); a Santa of Mario's size
		// goes where his NPC walks
		const bool bigSanta = santaSize > 1.3f && !santaLying;
		if (bigSanta)
			santaAt = santaHome;
		else if (game().object_position(santaObj, &now))
			santaAt = v(now.x, now.y, now.z); // an NPC may walk
		// every frame: his Pianta came back full size beside him in the stable (Allebale)
		if (api().actor->set_model_scale && api().actor->set_model_scale(santaObj, 0.001f) && !santaHidden) {
			santaHidden = true;
			if (partsHave(offsetof(SmsPartsApi, hide_worn) + sizeof(void*)))
				for (int i = 0; i < 4; i++)
					parts->hide_worn(santaObj, i, 1); // a Pianta's hat
		}
		if (!santaMesh) {
			Detailed fine;
			Mesh b, a0, a1;
			santaBody(b), santaArm(a0, -1), santaArm(a1, 1);
			santaMesh = makeSmooth(b), santaArms[0] = makeSmooth(a0), santaArms[1] = makeSmooth(a1);
		}
		const double t = api().core->time();
		float dt = santaClock < 0 ? 0.0f : (float)(t - santaClock);
		santaClock = (float)t;
		if (dt > 0.1f)
			dt = 0.1f;
		const float dx = p.position.x - santaAt.x, dz = p.position.z - santaAt.z, d = sqrtf(dx * dx + dz * dz);
		const bool level = fabsf(p.position.y - santaAt.y) < 400;
		if (level && d < 1500 && !santaLying) { // turned to Mario
			float dy = atan2f(dx, dz) - santaYaw;
			while (dy > kPi) dy -= 2 * kPi;
			while (dy < -kPi) dy += 2 * kPi;
			santaYaw += dy * fminf(dt * 3, 1);
			// his NPC turned with him: the game lets Mario talk only to an NPC facing him, and a big Santa's NPC,
			// left looking where the level turned it, gave no B (Allebale, Dec 17)
			if (SMS_API_HAS(&api(), actor) && api().actor->size >= offsetof(SmsActorApi, set_yaw) + sizeof(void*) && api().actor->set_yaw)
				api().actor->set_yaw(santaObj, santaYaw * 180 / kPi);
		}
		// a big Santa's NPC out at the front of his coat, the way he faces Mario (Allebale, Dec 17: the spot to talk to him
		// was hard to find, and the B showed inside him): Mario can talk from further, and the B is out in front of him
		if (bigSanta && SMS_API_HAS(&api(), actor) && api().actor->size >= offsetof(SmsActorApi, set_position) + sizeof(void*) &&
		    api().actor->set_position) {
			const float out = 62 * santaSize;
			const SmsVec3 front = {santaHome.x + sinf(santaYaw) * out, santaHome.y, santaHome.z + cosf(santaYaw) * out};
			api().actor->set_position(santaObj, &front);
		}
		santaWave = level && d < 900 && !santaLying ? fminf(santaWave + dt * 3, 1) : fmaxf(santaWave - dt * 2, 0);
		// drawn: a breath in and out, the right arm waving (lying: on his back, rocking, an arm reaching up now and then)
		V right = v(cosf(santaYaw), 0, -sinf(santaYaw)), up = v(0, 1, 0), fwd = v(sinf(santaYaw), 0, cosf(santaYaw));
		V base = santaAt;
		if (santaLying) {
			lyingFrame(santaYaw, 0.25f * sinf((float)t * 1.9f) + 0.06f * sinf((float)t * 6.3f), right, up, fwd);
			base = add(santaAt, v(0, 55 * santaSize, 0));
			santaWave = 0.35f + 0.25f * sinf((float)t * 0.8f);
		}
		const float breath = 1 + (santaLying ? 0.04f : 0.015f) * sinf((float)t * (santaLying ? 4.0f : 2.2f));
		right = mul(right, santaSize), up = mul(up, santaSize), fwd = mul(fwd, santaSize); // (his size in the level)
		const float bm[3][4] = {{right.x, up.x * breath, fwd.x, base.x}, {right.y, up.y * breath, fwd.y, base.y},
		                        {right.z, up.z * breath, fwd.z, base.z}};
		draw(santaMesh, bm);
		for (int side = 0; side < 2; side++) {
			const float sgn = side ? 1.0f : -1.0f;
			// out to the side a little, the right one up and waving
			float a = 0.12f;
			if (side == 1)
				a += santaWave * (2.5f + 0.35f * sinf((float)t * 9));
			const float c = cosf(sgn * a), sn = sinf(sgn * a);
			const V ax = add(mul(right, c), mul(up, sn)), ay = add(mul(right, -sn), mul(up, c)); // (right, up: already his size)
			const V at = add(base, add(mul(right, kSantaShoulderX * sgn), mul(up, kSantaShoulderY * breath)));
			const float am[3][4] = {{ax.x, ay.x, fwd.x, at.x}, {ax.y, ay.y, fwd.y, at.y}, {ax.z, ay.z, fwd.z, at.z}};
			draw(santaArms[side], am);
		}
	}

	// The reindeer: NPCs named "Reindeer <name>" (Piantas, say, whose own models are hidden), each drawn as a
	// reindeer where it stands, facing the way the level turned it. They stay put: they breathe, look about, now
	// and then lower their heads to graze, flick their tails, and turn their heads to Mario when he comes close.
	// Talked to, the balloon says what they do (their names first).
	struct Deer {
		SmsObject o;
		const char* name;
		V at;
		float yaw, headYaw, headPitch, graze, phase, tail;
		bool hidden;
	};
	std::vector<Deer> deer;
	int deerLooks = 0, deerLine = -1;
	SmsMesh deerMesh[4] = {0, 0, 0, 0}; // body, neck, head, tail
	float deerClock = -1;
	static const char* const* deerNames()
	{
		static const char* const k[] = {"Dasher", "Dancer", "Prancer", "Vixen", "Comet", "Cupid", "Donner", "Blitzen", 0};
		return k;
	}
	// Lying down (hurt): an NPC the level tipped over (its rotation about x past 45 degrees), drawn on its back,
	// writhing, and saying it hurts when talked to
	bool lyingAt(const V& at)
	{
		SmsObjectInfo oi;
		for (int i = 0;; i++) {
			memset(&oi, 0, sizeof oi);
			oi.size = sizeof oi;
			if (!game().object_info || !game().object_info(0, 0xFFFFFFFFu, "", i, &oi))
				return false;
			if (fabsf(oi.position.x - at.x) < 30 && fabsf(oi.position.z - at.z) < 30)
				return fabsf(oi.rotation.x) > 45;
		}
	}
	// a frame lying on its back: its up along the ground the way it faced, its front to the sky, rolling `roll`
	static void lyingFrame(float yaw, float roll, V& right, V& up, V& fwd)
	{
		const V r0 = v(cosf(yaw), 0, -sinf(yaw)), along = v(sinf(yaw), 0, cosf(yaw)), sky = v(0, 1, 0);
		right = add(mul(r0, cosf(roll)), mul(sky, sinf(roll)));
		fwd   = add(mul(sky, cosf(roll)), mul(r0, -sinf(roll)));
		up    = along;
	}

	// the way the level turned it (degrees about y), from the stage's objects where it stands; 0 if not found
	// the scale the level gave it (y), from the stage's objects where it stands; 1 if not found
	float objectScale(const V& at)
	{
		SmsObjectInfo oi;
		for (int i = 0;; i++) {
			memset(&oi, 0, sizeof oi);
			oi.size = sizeof oi;
			if (!game().object_info || !game().object_info(0, 0xFFFFFFFFu, "", i, &oi))
				return 1;
			if (fabsf(oi.position.x - at.x) < 30 && fabsf(oi.position.z - at.z) < 30)
				return oi.scale.y > 0.05f && oi.scale.y < 20 ? oi.scale.y : 1;
		}
	}
	float objectYaw(const V& at)
	{
		// (the nearest object there, height too: the first within 30 across was another object over or under it at times,
		// turned its own way; Allebale, Dec 17: Super Mario Bros' wardrobe faced along its wall)
		SmsObjectInfo oi;
		float best = 1e30f, yaw = 0;
		for (int i = 0; game().object_info; i++) {
			memset(&oi, 0, sizeof oi);
			oi.size = sizeof oi;
			if (!game().object_info(0, 0xFFFFFFFFu, "", i, &oi))
				break;
			if (fabsf(oi.position.x - at.x) < 30 && fabsf(oi.position.z - at.z) < 30) {
				const float d = fabsf(oi.position.y - at.y) + fabsf(oi.position.x - at.x) + fabsf(oi.position.z - at.z);
				if (d < best)
					best = d, yaw = oi.rotation.y;
			}
		}
		return yaw;
	}
	bool isDeer(SmsObject o) const
	{
		for (size_t i = 0; i < deer.size(); i++)
			if (deer[i].o == o)
				return true;
		return false;
	}
	void deerTick(const SmsPlayer& p)
	{
		if (deerLooks < 8 && game().find_object && game().object_position) {
			deerLooks++;
			for (const char* const* n = deerNames(); *n; n++) {
				char full[48];
				snprintf(full, sizeof full, "Reindeer %s", *n);
				SmsObject o = game().find_object(full);
				SmsVec3 at;
				if (!o || isDeer(o) || !game().object_position(o, &at))
					continue;
				Deer d;
				d.o = o, d.name = *n, d.at = v(at.x, at.y, at.z), d.hidden = false;
				d.yaw = objectYaw(d.at) * kPi / 180, d.headYaw = 0, d.headPitch = 0, d.graze = 0, d.tail = 0;
				d.phase = (float)(deer.size() * 4.7 + 1.3);
				deer.push_back(d);
			}
			if (!deer.empty())
				deerLooks = 99, info("%d reindeer here", (int)deer.size());
		}
		if (deer.empty())
			return;
		deerMeshes();
		const double t = api().core->time();
		float dt = deerClock < 0 ? 0.0f : (float)(t - deerClock);
		deerClock = (float)t;
		if (dt > 0.1f)
			dt = 0.1f;
		for (size_t i = 0; i < deer.size(); i++) {
			Deer& d = deer[i];
			// hidden every frame: a far NPC's model came back full size once Mario neared it (five Piantas in the
			// cabins, Allebale)
			if (api().actor->set_model_scale && api().actor->set_model_scale(d.o, 0.001f) && !d.hidden) {
				d.hidden = true;
				if (partsHave(offsetof(SmsPartsApi, hide_worn) + sizeof(void*)))
					for (int k = 0; k < 4; k++)
						parts->hide_worn(d.o, k, 1);
			}
			const float ft = (float)t + d.phase;
			// where the head wants to be: Mario when he is close, else looking about, grazing a while every 14 s
			float wantYaw = 0.35f * sinf(ft * 0.31f) + 0.15f * sinf(ft * 0.83f), wantPitch = 0.05f * sinf(ft * 0.5f);
			float wantGraze = 0;
			const float cycle = fmodf(ft, 14.0f);
			if (cycle > 9.0f && cycle < 13.0f)
				wantGraze = 1, wantYaw *= 0.3f;
			const float dx = p.position.x - d.at.x, dz = p.position.z - d.at.z, dist = sqrtf(dx * dx + dz * dz);
			if (dist < 1300 && fabsf(p.position.y - d.at.y) < 600) {
				float a = atan2f(dx, dz) - d.yaw;
				while (a > kPi) a -= 2 * kPi;
				while (a < -kPi) a += 2 * kPi;
				wantYaw = fmaxf(-1.1f, fminf(1.1f, a)), wantPitch = 0.12f, wantGraze = 0;
			}
			d.headYaw += (wantYaw - d.headYaw) * fminf(dt * 2.5f, 1);
			d.headPitch += (wantPitch - d.headPitch) * fminf(dt * 2.0f, 1);
			d.graze += (wantGraze - d.graze) * fminf(dt * 1.5f, 1);
			// the tail flicks a moment every few seconds
			const float tc = fmodf(ft * 1.3f, 5.0f);
			d.tail = tc < 0.6f ? 0.5f * sinf(tc / 0.6f * 3 * kPi) : 0;
			// drawn: the body breathing; the neck from the shoulder (half the turn, all the grazing); the head on it
			const V up = v(0, 1, 0);
			const float breath = 1 + 0.012f * sinf(ft * 1.7f);
			V right, u, fwd;
			deerFrame(d.yaw, 0, right, u, fwd);
			const float bm[3][4] = {{right.x, 0, fwd.x, d.at.x}, {0, breath, 0, d.at.y}, {right.z, 0, fwd.z, d.at.z}};
			draw(deerMesh[0], bm);
			const float neckPitch = -1.3f * d.graze + 0.4f * d.headPitch;
			V nr, nu, nf;
			deerFrame(d.yaw + 0.5f * d.headYaw, neckPitch, nr, nu, nf);
			const V shoulder = add(d.at, add(mul(up, kDeerShoulderY * breath), mul(fwd, kDeerShoulderZ)));
			const float nm[3][4] = {{nr.x, nu.x, nf.x, shoulder.x}, {nr.y, nu.y, nf.y, shoulder.y}, {nr.z, nu.z, nf.z, shoulder.z}};
			draw(deerMesh[1], nm);
			V hr, hu, hf;
			deerFrame(d.yaw + d.headYaw, neckPitch + d.headPitch - 0.35f * d.graze, hr, hu, hf);
			const V head = add(shoulder, add(mul(nu, kDeerNeckY), mul(nf, kDeerNeckZ)));
			const float hm[3][4] = {{hr.x, hu.x, hf.x, head.x}, {hr.y, hu.y, hf.y, head.y}, {hr.z, hu.z, hf.z, head.z}};
			draw(deerMesh[2], hm);
			const float tcos = cosf(d.tail), tsin = sinf(d.tail);
			const V tu = add(mul(up, tcos), mul(right, tsin)), tr = add(mul(right, tcos), mul(up, -tsin));
			const V tail = add(d.at, add(mul(up, kDeerTailY * breath), mul(fwd, kDeerTailZ)));
			const float tm[3][4] = {{tr.x, tu.x, fwd.x, tail.x}, {tr.y, tu.y, fwd.y, tail.y}, {tr.z, tu.z, fwd.z, tail.z}};
			draw(deerMesh[3], tm);
		}
	}
	void deerMeshes() // (the stable's reindeer and the sled's)
	{
		if (deerMesh[0])
			return;
		Detailed fine;
		Mesh m[4];
		deerBody(m[0]), deerNeck(m[1]), deerHead(m[2], false), deerTail(m[3]);
		for (int k = 0; k < 4; k++)
			deerMesh[k] = makeSmooth(m[k]);
		if (!deerMesh[3])
			warn("too few models left for the reindeer (the game keeps 64 for all mods)");
	}
	// a frame turned `yaw` about y (0 looks along +z) and then `pitch` up about its own right
	static void deerFrame(float yaw, float pitch, V& right, V& up, V& fwd)
	{
		const V f0 = v(sinf(yaw), 0, cosf(yaw)), y = v(0, 1, 0);
		const float cp = cosf(pitch), sp = sinf(pitch);
		right = v(cosf(yaw), 0, -sinf(yaw));
		fwd   = add(mul(f0, cp), mul(y, sp));
		up    = add(mul(y, cp), mul(f0, -sp));
	}
	// Santa's elves: NPCs named "Elf N" (standing) or "Sitting elf N" (on a seat at kElfSeat), hidden as Santa
	// is, drawn there as elves of Mario's size facing the way the level turned them. They breathe, look about, and
	// turn their heads to Mario when he comes close; talked to, they say their lines (worried while gnomes
	// trouble the stage, cheerful otherwise). Odd numbers wear green, even ones red.
	struct Elf {
		SmsObject o;
		V at;
		float yaw, headYaw, headPitch, phase;
		bool sitting, hidden, home, lying, door;
		int look;
		float perchWait; // a sitting one's seat looked at once it has settled (perched)
	};
	std::vector<Elf> elves;
	int elfLooks = 0, elfWait = 0, elfLine = -1, grumpyLine = -1;
	SmsMesh elfMesh[2][2] = {{0, 0}, {0, 0}}, elfHeadMesh[2] = {0, 0}; // [sitting][look]; heads by look
	float elfClock = -1;
	// the gnomes of this stage (markers "Gnome N"): while there are some, Santa, the elves and grumpy Piantas
	// talk about them
	int gnomeLooks = 0;
	bool gnomeStage = false;
	// the gnomes as the NPCs talk of them (Allebale, Dec 12: one stage's objects can serve several episodes): an
	// invisible coin "Calm ep N" makes episode N's talk as if no gnomes were about, "Worried ep N" as if they were
	// the episode the NPCs talk as in (1-based). A sublevel is a stage of its own with episode numbers of its own,
	// so in a stage shared by several episodes (one with "Calm ep N" / "Worried ep N" markers) it is the episode
	// of the last stage without them in the same area (the main stage Mario came from; Allebale, Dec 12: the
	// workshop's elves still talked of the gnomes)
	int plainArea = -1, plainEp = -1;
	bool epLooked = false, sharedStage = false;
	void episodeLook()
	{
		if (epLooked || !game().state || !game().find_object)
			return;
		epLooked = true, sharedStage = false;
		for (int n = 1; n <= 10 && !sharedStage; n++) {
			char name[32];
			snprintf(name, sizeof name, "Calm ep %d", n);
			sharedStage = game().find_object(name) != 0;
			snprintf(name, sizeof name, "Worried ep %d", n);
			sharedStage = sharedStage || game().find_object(name) != 0;
		}
		SmsGameState st;
		memset(&st, 0, sizeof st);
		st.size = sizeof st;
		game().state(&st);
		if (!sharedStage && st.episode >= 0)
			plainArea = st.area, plainEp = st.episode;
	}
	int talkEpisode()
	{
		episodeLook();
		SmsGameState st;
		memset(&st, 0, sizeof st);
		st.size = sizeof st;
		if (!game().state)
			return 0;
		game().state(&st);
		if (st.episode < 0)
			return 0;
		if (sharedStage && plainArea == st.area && plainEp >= 0)
			return plainEp + 1;
		return st.episode + 1;
	}
	// a marker named so in this stage, or named so with " ep N" for the episode talked as in
	SmsObject markerNow(const char* name)
	{
		if (!game().find_object)
			return 0;
		if (SmsObject o = game().find_object(name))
			return o;
		const int ep = talkEpisode();
		if (ep <= 0)
			return 0;
		char named[48];
		snprintf(named, sizeof named, "%s ep %d", name, ep);
		return game().find_object(named);
	}
	// the gnomes as the NPCs talk of them (Allebale, Dec 12: one stage's objects can serve several episodes): an
	// invisible coin "Calm ep N" makes episode N's talk as if no gnomes were about, "Worried ep N" as if they were
	bool talkGnomes()
	{
		const int ep = talkEpisode();
		if (ep > 0 && game().find_object) {
			char name[32];
			snprintf(name, sizeof name, "Calm ep %d", ep);
			if (game().find_object(name))
				return false;
			snprintf(name, sizeof name, "Worried ep %d", ep);
			if (game().find_object(name))
				return true;
		}
		return gnomesHere();
	}
	bool gnomesHere()
	{
		if (gnomeLooks < 8 && game().find_object) {
			gnomeLooks++;
			for (int i = 0; i < 32 && !gnomeStage; i++) {
				char name[24];
				snprintf(name, sizeof name, "Gnome %d", i);
				gnomeStage = game().find_object(name) != 0;
			}
			if (gnomeStage)
				gnomeLooks = 99;
		}
		return gnomeStage;
	}
	bool isElf(SmsObject o) const
	{
		for (size_t i = 0; i < elves.size(); i++)
			if (elves[i].o == o)
				return true;
		return false;
	}
	void elfTick(const SmsPlayer& p)
	{
		// looked for at first, then again now and then (a far NPC may come later), till 40 looks
		if ((elfLooks < 8 || (elfLooks < 40 && ++elfWait % 120 == 0)) && game().find_object && game().object_position) {
			elfLooks++;
			const size_t had = elves.size();
			for (int sit = 0; sit < 4; sit++) // standing, sitting, at home (standing), behind a barricaded door (standing)
				for (int i = 0; i < 48; i++) { // (48: the hockey stands' spectators)
					char name[32];
					snprintf(name, sizeof name, sit == 1 ? "Sitting elf %d" : sit == 2 ? "Home elf %d" : sit == 3 ? "Door elf %d" : "Elf %d", i);
					SmsObject o = game().find_object(name);
					SmsVec3 at;
					if (!o || isElf(o) || !game().object_position(o, &at))
						continue;
					Elf e;
					e.o = o, e.at = v(at.x, at.y, at.z), e.sitting = sit == 1, e.home = sit == 2, e.door = sit == 3, e.hidden = false, e.look = (i + 1) & 1;
					e.yaw = objectYaw(e.at) * kPi / 180, e.headYaw = 0, e.headPitch = 0, e.phase = i * 2.3f + sit * 7.1f;
					e.lying = lyingAt(e.at), e.perchWait = sit == 1 ? 1.0f : 0.0f;
					elves.push_back(e);
				}
			if (elves.size() != had)
				info("%d elves here", (int)elves.size());
		}
		if (elves.empty())
			return;
		const double t = api().core->time();
		float dt = elfClock < 0 ? 0.0f : (float)(t - elfClock);
		elfClock = (float)t;
		if (dt > 0.1f)
			dt = 0.1f;
		const bool worried = talkGnomes();
		for (size_t i = 0; i < elves.size(); i++) {
			Elf& e = elves[i];
			const int s = e.sitting && !e.lying ? 1 : 0, k = e.look;
			if (!elfMesh[s][k]) {
				Detailed fine;
				Mesh b, h;
				s ? elfSitting(b, k) : elfStanding(b, k);
				elfMesh[s][k] = makeSmooth(b);
				if (!elfHeadMesh[k]) {
					elfHead(h, k);
					elfHeadMesh[k] = makeSmooth(h);
				}
				if (!elfMesh[s][k] || !elfHeadMesh[k])
					warn("too few models left for the elves (the game keeps 64 for all mods)");
			}
			// hidden every frame: a far NPC's model came back full size once Mario neared it (five Piantas in the
			// cabins, Allebale)
			if (api().actor->set_model_scale && api().actor->set_model_scale(e.o, 0.001f) && !e.hidden) {
				e.hidden = true;
				if (partsHave(offsetof(SmsPartsApi, hide_worn) + sizeof(void*)))
					for (int w = 0; w < 4; w++)
						parts->hide_worn(e.o, w, 1);
			}
			// on a solid seat (a log, a bench) the NPC stands on the seat itself, and the elf sat a seat's height over it
			// (Allebale, Dec 12): the floor round it lower on two sides or more, it sits on what the NPC stands on
			if (e.perchWait > 0 && (e.perchWait -= dt) <= 0) {
				SmsVec3 now;
				if (game().object_position(e.o, &now) && game().ground) {
					int lower = 0;
					for (int k = 0; k < 4; k++) {
						SmsVec3 probe = {now.x + (k == 0 ? 70.0f : k == 1 ? -70.0f : 0.0f), now.y + 5, now.z + (k == 2 ? 70.0f : k == 3 ? -70.0f : 0.0f)};
						SmsGround gr;
						memset(&gr, 0, sizeof gr);
						gr.size = sizeof gr;
						if (game().ground(&probe, &gr) && gr.floor < now.y - 25)
							lower++;
					}
					e.at.y = lower >= 2 ? now.y - kElfSeat : now.y;
					if (lower >= 2)
						info("a sitting elf on a seat at %.0f", now.y);
				}
			}
			const float ft = (float)t + e.phase;
			// looking about (worried ones glance about more and hang their heads now and then), or at Mario
			float wantYaw = 0.45f * sinf(ft * 0.37f) + 0.15f * sinf(ft * 1.1f), wantPitch = 0.06f * sinf(ft * 0.6f);
			if (worried && fmodf(ft, 9.0f) > 6.0f)
				wantPitch = -0.38f, wantYaw *= 0.3f;
			const float dx = p.position.x - e.at.x, dz = p.position.z - e.at.z;
			if (dx * dx + dz * dz < 700.0f * 700.0f && fabsf(p.position.y - e.at.y) < 300) {
				float a = atan2f(dx, dz) - e.yaw;
				while (a > kPi) a -= 2 * kPi;
				while (a < -kPi) a += 2 * kPi;
				wantYaw = fmaxf(-1.2f, fminf(1.2f, a)), wantPitch = 0.15f;
			}
			e.headYaw += (wantYaw - e.headYaw) * fminf(dt * 3, 1);
			e.headPitch += (wantPitch - e.headPitch) * fminf(dt * 3, 1);
			const float breath = 1 + 0.02f * sinf(ft * 2.0f);
			if (e.lying) { // on his back, rolling side to side and clutching himself, his head tossing
				const float roll = 0.35f * sinf(ft * 2.6f) + 0.1f * sinf(ft * 7.0f);
				V r, u, f;
				lyingFrame(e.yaw, roll, r, u, f);
				const V at = add(e.at, v(0, 28, 0));
				const float bm[3][4] = {{r.x, u.x, f.x, at.x}, {r.y, u.y, f.y, at.y}, {r.z, u.z, f.z, at.z}};
				draw(elfMesh[0][k], bm);
				V hr, hu, hf;
				lyingFrame(e.yaw, roll + 0.5f * sinf(ft * 1.7f), hr, hu, hf);
				const V neck = add(at, mul(u, (float)kElfNeckY));
				const float hm[3][4] = {{hr.x, hu.x, hf.x, neck.x}, {hr.y, hu.y, hf.y, neck.y}, {hr.z, hu.z, hf.z, neck.z}};
				draw(elfHeadMesh[k], hm);
				continue;
			}
			V right, u, fwd;
			deerFrame(e.yaw, 0, right, u, fwd);
			const float bm[3][4] = {{right.x, 0, fwd.x, e.at.x}, {0, breath, 0, e.at.y}, {right.z, 0, fwd.z, e.at.z}};
			draw(elfMesh[s][k], bm);
			V hr, hu, hf;
			deerFrame(e.yaw + e.headYaw, e.headPitch, hr, hu, hf);
			const V neck = add(e.at, v(0, (e.sitting ? kElfSitNeckY : kElfNeckY) * breath, 0));
			const float hm[3][4] = {{hr.x, hu.x, hf.x, neck.x}, {hr.y, hu.y, hf.y, neck.y}, {hr.z, hu.z, hf.z, neck.z}};
			draw(elfHeadMesh[k], hm);
		}
	}

	// Nozzle boxes as presents (option "nozzle_presents", Off): every nozzle box in the stage (the stage's own list,
	// looked at twice a second) red, gold ribbons round it and a bow on top, while it is there to break.
	struct WrappedBox {
		V at;
		float yaw;
	};
	std::vector<WrappedBox> wrapped;
	std::vector<SmsObject> tintedBoxes;
	SmsMesh wrapMesh = 0;
	int wrapWait = 0;
	void nozzleBoxesTick()
	{
		if (!game().object_count || !game().object_info)
			return;
		if (wrapWait-- <= 0) {
			wrapWait = 30;
			wrapped.clear();
			const int n = game().object_count(0, 0xFFFFFFFFu, "NozzleBox");
			for (int i = 0; i < n && i < 64; i++) {
				SmsObjectInfo oi;
				memset(&oi, 0, sizeof oi);
				oi.size = sizeof oi;
				if (!game().object_info(0, 0xFFFFFFFFu, "NozzleBox", i, &oi) || !oi.alive || oi.hidden)
					continue;
				WrappedBox w = {v(oi.position.x, oi.position.y, oi.position.z), oi.rotation.y * kPi / 180};
				wrapped.push_back(w);
				// its own model red: the box found by where it is
				SmsVec3 mid = {oi.position.x, oi.position.y + 100, oi.position.z};
				SmsObject around[8];
				const int k = api().actor->near ? api().actor->near(&mid, 160, 0, around, 8) : 0;
				for (int j = 0; j < k && j < 8; j++) {
					if (game().object_type && game().object_type(around[j]) != oi.type)
						continue;
					bool done = false;
					for (size_t q = 0; q < tintedBoxes.size(); q++)
						done |= tintedBoxes[q] == around[j];
					if (!done && parts && parts->tint) {
						const SmsColor red = SMS_RGBA(205, 40, 50, 255);
						parts->tint(around[j], "_mat1", red);
						tintedBoxes.push_back(around[j]);
					}
				}
			}
		}
		if (wrapped.empty())
			return;
		if (!wrapMesh) {
			Mesh m;
			nozzleWrap(m);
			wrapMesh = api().models->create(handle(), &m.corners[0], (int)m.corners.size());
			if (!wrapMesh)
				return;
		}
		for (size_t i = 0; i < wrapped.size(); i++) {
			V r, u, f;
			deerFrame(wrapped[i].yaw, 0, r, u, f);
			const float mt[3][4] = {{r.x, 0, f.x, wrapped[i].at.x}, {0, 1, 0, wrapped[i].at.y}, {r.z, 0, f.z, wrapped[i].at.z}};
			draw(wrapMesh, mt);
		}
	}

	// Santa's sleigh: where a level puts an invisible coin named "Sleigh" (upright, presents in it) or "Tipped
	// sleigh" (knocked over, its sack and presents spilled on the snow), turned as the coin is
	SmsMesh sleighMesh[2] = {0, 0};
	struct SleighAt {
		V at;
		float yaw;
		int kind;
	};
	std::vector<SleighAt> sleighs;
	int sleighLooks = 0;
	void sleighTick(const SmsPlayer& p)
	{
		if (sleighLooks < 8 && game().find_object && game().object_position) {
			sleighLooks++;
			static const char* const kNames[2] = {"Sleigh", "Tipped sleigh"};
			for (int k = 0; k < 2; k++) {
				SmsObject o = game().find_object(kNames[k]);
				SmsVec3 at;
				if (!o || !game().object_position(o, &at))
					continue;
				SleighAt s;
				s.at = v(at.x, at.y, at.z), s.yaw = objectYaw(s.at) * kPi / 180, s.kind = k;
				sleighs.push_back(s);
			}
			if (!sleighs.empty())
				sleighLooks = 99, info("Santa's sleigh is here");
		}
		const V eye = viewPoint(p);
		for (size_t i = 0; i < sleighs.size(); i++) {
			const SleighAt& s = sleighs[i];
			if (!sleighMesh[s.kind]) {
				Mesh m;
				s.kind ? sleighTipped(m) : sleighUpright(m);
				sleighMesh[s.kind] = api().models->create(handle(), &m.corners[0], (int)m.corners.size());
				if (!sleighMesh[s.kind])
					warn("too few models left for Santa's sleigh (the game keeps 64 for all mods)");
			}
			const float dx = s.at.x - eye.x, dz = s.at.z - eye.z;
			if (dx * dx + dz * dz > 30000.0f * 30000.0f)
				continue;
			V right, u, fwd;
			deerFrame(s.yaw, 0, right, u, fwd);
			const float m[3][4] = {{right.x, 0, fwd.x, s.at.x}, {0, 1, 0, s.at.y}, {right.z, 0, fwd.z, s.at.z}};
			// looked for over its own hidden solid shape, which holds the foot (the rays hit it from outside)
			if (sleighMesh[s.kind] && !tooFar(s.at.x, s.at.z) && !unseen(s.at.x, s.at.y + 1150, s.at.z))
				api().models->draw(sleighMesh[s.kind], SMS_FRAME_WORLD, 0, m);
		}
	}

	// what an NPC lying hurt says (Santa, an elf or a Pianta the level tipped over), or 0
	int hurtLine = -1;
	const char* hurtTalk(SmsObject npc, bool start)
	{
		SmsVec3 at;
		if (!game().object_position || !game().object_position(npc, &at) || !lyingAt(v(at.x, at.y, at.z)))
			return 0;
		// Santa and the elves by their handles or names (not where they stand: a Pianta walking by an elf talked as
		// one, Allebale)
		const char* nm = game().object_name ? game().object_name(npc) : nullptr;
		const bool isSanta = santaHere && (npc == santaObj || (nm && !strcmp(nm, "Santa")) ||
		                                   (!(nm && *nm) && (at.x - santaAt.x) * (at.x - santaAt.x) + (at.z - santaAt.z) * (at.z - santaAt.z) < 80 * 80));
		bool elf = isElf(npc) || (nm && (!strncmp(nm, "Elf ", 4) || !strncmp(nm, "Sitting elf ", 12) || !strncmp(nm, "Home elf ", 9) || !strncmp(nm, "Door elf ", 9)));
		for (size_t i = 0; i < elves.size() && !elf && !(nm && *nm); i++)
			elf = (at.x - elves[i].at.x) * (at.x - elves[i].at.x) + (at.z - elves[i].at.z) * (at.z - elves[i].at.z) < 60 * 60;
		static const char* const kSanta[] = {N_("Ooh, my back! Mario? The gnomes came out of nowhere!"),
		                                     N_("They threw all the food at us, then the bowls!"),
		                                     N_("Ho... ho... ow. Chase them off, Mario!")};
		static const char* const kElf[] = {N_("Owww... a gnome hit me right on the nose with a snowball!"),
		                                   N_("I can't get up... my head is spinning like a toy top..."),
		                                   N_("The food is spilled! The cookies were warm!"),
		                                   N_("Ouch, ouch, ouch... Mario, please make them stop!")};
		static const char* const kPianta[] = {N_("Ugh! A gnome hit me with a FULL bowl of porridge!"),
		                                      N_("My poor head... I just wanted some herring..."),
		                                      N_("They came down off the roof at once! Help us, Mario!")};
		const char* const* lines = isSanta ? kSanta : elf ? kElf : kPianta;
		const int count = isSanta ? 3 : elf ? 4 : 3;
		if (start)
			hurtLine = (hurtLine + 1) % count;
		return lines[hurtLine < 0 ? 0 : hurtLine % count];
	}

	// a place with talk of its own: an elf or Pianta within 4500 of a marker named "Talk hotel" or "Talk picnic"
	// talks about what is there, not the gnomes (0 when none is near)
	const char* topicTalk(SmsObject npc, bool start, bool elf)
	{
		SmsVec3 at, m;
		if (!game().find_object || !game().object_position || !game().object_position(npc, &at))
			return 0;
		static const char* const kHotelElf[] = {
		    N_("We built an ice hotel! Every bed is a block of ice."),
		    N_("Mind your step! The hotel floor is as slippery as ice."),
		    N_("The second hotel isn't done. We ran out of ice!"),
		    N_("Our lamps are ice too. At night the hotel glows!")};
		static const char* const kHotelPianta[] = {
		    N_("My room at the ice hotel is lovely. I can't feel my toes."),
		    N_("The elves say ice keeps you warm. Have they ever BEEN warm?"),
		    N_("Breakfast here is ice cream. Lunch too. And dinner."),
		    N_("At home I sleep in a hammock. Here I sleep in a freezer!")};
		static const char* const kPicnicElf[] = {
		    N_("We eat here even when it snows. Cold gingerbread!"),
		    N_("Try the hockey rink! The Pianta goalies fill the whole goal."),
		    N_("The toboggan run is fast! Hold on to your hat!"),
		    N_("After the toboggan we warm up here with hot cocoa.")};
		static const char* const kPicnicPianta[] = {
		    N_("A picnic in the snow! My sandwich froze solid."),
		    N_("I scored at the hockey rink! Well, I fell into the goal."),
		    N_("I rode the toboggan twice. The second time on purpose!"),
		    N_("The best seats on the mountain! You can see the rink.")};
		// by the castle once the gnomes are off the roof (a marker "Talk workshop"): glad of that, cross that they are
		// still in the workshop, glad of the food
		static const char* const kWorkshopElf[] = {
		    N_("The gnomes are off the roof! Now they wreck the workshop."),
		    N_("They tipped out all the toy parts! What a mess!"),
		    N_("At least the Piantas brought a year's worth of food!"),
		    N_("Santa went in. Help him clean out the workshop, Mario!")};
		static const char* const kWorkshopPianta[] = {
		    N_("No more snowballs from the roof! I can eat in peace."),
		    N_("Now the gnomes wreck the workshop. Those pests!"),
		    N_("At least the food is safe. Nobody goes hungry here!"),
		    N_("Pass the shrimp! Gnome chasing is hungry work.")};
		// the big hockey game's day (a marker "Talk hockey", the whole stage: everyone talks of it, Allebale)
		static const char* const kHockeyElf[] = {
		    N_("The big hockey game is today! Go, elves!"),
		    N_("Those toy soldiers play rough. Tackle them back!"),
		    N_("I sharpened every skate. Twice!"),
		    N_("Talk to the referee at the rink to start the game!")};
		static const char* const kHockeyPianta[] = {
		    N_("Hockey today! I brought my loudest whistle."),
		    N_("My cousin is a goalie. He fills the whole goal!"),
		    N_("Elves against toy soldiers? I bet on the elves!"),
		    N_("Hurry to the rink, Mario! The game needs you!")};
		// the hourglass behind the castle (a marker "Talk hourglass")
		static const char* const kHourglassElf[] = {
		    N_("A giant hourglass appeared behind the castle!"),
		    N_("Santa says the hourglass leads to another time."),
		    N_("Its sand runs and runs, but it never empties!"),
		    N_("Where does the hourglass go? Only one way to know!")};
		static const char* const kHourglassPianta[] = {
		    N_("Who put a giant hourglass behind the castle?"),
		    N_("They say the hourglass leads to the past."),
		    N_("That hourglass looks older than my grandpa!"),
		    N_("I won't go near that hourglass. You go, Mario!")};
		const char* const kPlaces[] = {"Talk hotel", "Talk picnic", "Talk workshop", "Talk hockey", "Talk hourglass"};
		const int ep = talkEpisode();
		static const int kOrder[] = {3, 4, 0, 1, 2}; // (the hockey game first: everyone talks of it)
		for (int j = 0; j < 5; j++) {
			const int k = kOrder[j];
			bool by = false; // (the marker, another of the same with a number: "Talk workshop 2" to 4, or one for an episode: "Talk hockey ep 5")
			for (int n = 0; n <= 4 && !by; n++) {
				char name[48];
				if (n == 0) {
					if (ep <= 0)
						continue;
					snprintf(name, sizeof name, "%s ep %d", kPlaces[k], ep);
				} else if (n == 1)
					snprintf(name, sizeof name, "%s", kPlaces[k]);
				else
					snprintf(name, sizeof name, "%s %d", kPlaces[k], n);
				SmsObject o = game().find_object(name);
				by = o && (k == 3 || (game().object_position(o, &m) && (at.x - m.x) * (at.x - m.x) + (at.z - m.z) * (at.z - m.z) <= 4500.0f * 4500.0f));
			}
			if (!by)
				continue;
			const char* const* lines = k == 4 ? (elf ? kHourglassElf : kHourglassPianta)
			                         : k == 3 ? (elf ? kHockeyElf : kHockeyPianta)
			                         : k == 2 ? (elf ? kWorkshopElf : kWorkshopPianta)
			                         : k      ? (elf ? kPicnicElf : kPicnicPianta)
			                                  : (elf ? kHotelElf : kHotelPianta);
			int& line = elf ? elfLine : grumpyLine;
			if (start)
				line = (line + 1) % 4;
			return lines[line < 0 ? 0 : line % 4];
		}
		return 0;
	}

	// what an elf or a grumpy Pianta (an NPC named "Grumpy Pianta N") says, or 0 for other NPCs
	const char* friendTalk(SmsObject npc, bool start)
	{
		const char* n = game().object_name ? game().object_name(npc) : nullptr;
		if (n && !strcmp(n, "Santa")) // his own lines (below)
			return 0;
		{
			const bool elfNamed = isElf(npc) || (n && (!strncmp(n, "Elf ", 4) || !strncmp(n, "Sitting elf ", 12) || !strncmp(n, "Door elf ", 9)));
			bool elfAt = elfNamed;
			SmsVec3 at;
			if (!elfAt && !(n && *n) && game().object_position && game().object_position(npc, &at)) // (a named NPC is what its name says)
				for (size_t i = 0; i < elves.size() && !elfAt; i++)
					if ((at.x - elves[i].at.x) * (at.x - elves[i].at.x) + (at.z - elves[i].at.z) * (at.z - elves[i].at.z) < 60 * 60)
						elfAt = !elves[i].home;
			if (!(n && (!strncmp(n, "Home elf ", 9) || !strncmp(n, "Door elf ", 9))))
				if (const char* t = topicTalk(npc, start, elfAt))
					return t;
		}
		bool elf = isElf(npc) || (n && (!strncmp(n, "Elf ", 4) || !strncmp(n, "Sitting elf ", 12) || !strncmp(n, "Home elf ", 9) || !strncmp(n, "Door elf ", 9)));
		bool home = n && !strncmp(n, "Home elf ", 9), door = n && !strncmp(n, "Door elf ", 9);
		for (size_t i = 0; i < elves.size(); i++)
			if (elves[i].o == npc)
				home = elves[i].home, door = elves[i].door;
		if (!elf && !(n && !strncmp(n, "Grumpy Pianta", 13))) {
			SmsVec3 at; // the same NPC may come as another handle with no name: an elf where it stands
			if ((n && *n) || !game().object_position(npc, &at))
				return 0;
			for (size_t i = 0; i < elves.size() && !elf; i++)
				if ((at.x - elves[i].at.x) * (at.x - elves[i].at.x) + (at.z - elves[i].at.z) * (at.z - elves[i].at.z) < 60 * 60)
					elf = true, home = elves[i].home, door = elves[i].door;
			if (!elf)
				return 0;
		}
		static const char* const kElfWorried[] = {
		    N_("The gnomes won't let us work! How will we make presents?"),
		    N_("No presents? The children will be so sad on Christmas!"),
		    N_("My teddy bear is half sewn, and I can't get to it!"),
		    N_("Every child needs a present. Please help us, Mario!")};
		static const char* const kElfHappy[] = {N_("So many presents to wrap! Christmas is coming!"),
		                                         N_("Merry Christmas, Mario! Want to help us paint toy trains?"),
		                                         N_("The children are going to love this year's presents!")};
		static const char* const kGrumpy[] = {
		    N_("Those gnomes are so mean! They threw snowballs at me all morning!"),
		    N_("I sat down to eat and a gnome threw a snowball into my surstromming!"),
		    N_("They are always causing trouble. Someone should teach them a lesson!"),
		    N_("A gnome stole my shrimp and laughed at me. The nerve!")};
		static const char* const kCalm[] = {N_("Ahh, peace and quiet at last. Pass the surstromming!"),
		                                    N_("Shrimp, herring and lobster. Now THAT is Christmas!")};
		// elves sent home from the castle (NPCs named "Home elf N")
		static const char* const kElfHome[] = {N_("I miss the castle, helping Santa wrap the presents..."),
		                                        N_("The gnomes chased us all out. Please help us, Mario!"),
		                                        N_("My workbench is up there, and my half-painted horse."),
		                                        N_("It's cosy by the fire, but I'd rather be making toys.")};
		// an elf talking through the gap in a barricaded door (an NPC named "Door elf N"): the elves hiding from the gnomes
		static const char* const kElfDoor[] = {
		    N_("Mario? Shh! We nailed the door shut on the gnomes!"),
		    N_("They broke the stairs and tore Santa's sack open!"),
		    N_("All us elves are hiding in here. We're too scared!"),
		    N_("Chase the gnomes out, then we'll take the boards down!")};
		const bool g = talkGnomes();
		if (elf && door) {
			int& at = elfLine;
			if (start)
				at = (at + 1) % 4;
			return kElfDoor[at < 0 ? 0 : at % 4];
		}
		const char* const* lines = elf ? (g ? (home ? kElfHome : kElfWorried) : kElfHappy) : (g ? kGrumpy : kCalm);
		const int count = elf ? (g ? 4 : 3) : (g ? 4 : 2);
		int& at = elf ? elfLine : grumpyLine;
		if (start)
			at = (at + 1) % count;
		return lines[at < 0 ? 0 : at % count];
	}

	// what a reindeer does when Mario talks to it (its name first), or 0 when the NPC is none of them
	const char* deerTalk(SmsObject npc, bool start)
	{
		const Deer* d = 0;
		for (size_t i = 0; i < deer.size() && !d; i++)
			if (deer[i].o == npc)
				d = &deer[i];
		if (!d) { // the same NPC may come as another handle: where it stands
			SmsVec3 at;
			if (!game().object_position(npc, &at))
				return 0;
			for (size_t i = 0; i < deer.size() && !d; i++)
				if ((at.x - deer[i].at.x) * (at.x - deer[i].at.x) + (at.z - deer[i].at.z) * (at.z - deer[i].at.z) < 80 * 80)
					d = &deer[i];
		}
		if (!d)
			return 0;
		static const char* const kDoes[] = {N_("nuzzles your cap and snorts happily."), N_("sniffs your pockets for carrots."),
		                                    N_("stamps a hoof. It rests for Christmas Eve."),
		                                    N_("gives you a friendly lick!"), N_("shakes its antlers and the snow flies off them.")};
		const int kCount = (int)(sizeof kDoes / sizeof kDoes[0]);
		if (start)
			deerLine = (deerLine + 1) % kCount;
		static char line[512];
		snprintf(line, sizeof line, T("%s %s"), d->name, T(kDoes[deerLine < 0 ? 0 : deerLine]));
		return line;
	}

	// a line wrapped to 20 characters a line: the balloon's curved lines show fewer than its 30
	static constexpr const char* kTalkDots = "...";
	std::string talkNext, talkLine; // the line given to the balloon last, and the one shown now
	const char* wrap20(const char* text)
	{
		static char wrapped[1000];
		int at = 0, col = 0;
		text = T(text); // (in the player's language: the lines are the English ones)
		if (const letters::Set* set = letterSet()) // letters the balloon's font lacks: talkHud draws the line
			if (!balloonHasIt() && letters::own(*set, text) && lettersFor(set)) {
				std::vector<std::string> lines; // (in the pack's letters, where the game can show those)
				if (packLines(text, 258, 30, lines)) {
					for (size_t i = 0; i < lines.size() && at + lines[i].size() + 2 < sizeof wrapped; i++)
						at += snprintf(wrapped + at, sizeof wrapped - at, "%s%s", i ? "\n" : "", lines[i].c_str());
					return wrapped;
				}
				talkNext = text;
				return kTalkDots;
			}
		for (const char* w = text; *w && at < (int)sizeof wrapped - 24;) {
			while (*w == ' ')
				w++;
			int len = 0, letters = 0;
			while (w[len] && w[len] != ' ')
				letters += ((unsigned char)w[len] & 0xC0) != 0x80, len++; // (a UTF-8 letter counted once)
			if (!len)
				break;
			if (col > 0 && col + 1 + letters > 20)
				wrapped[at++] = '\n', col = 0;
			else if (col > 0)
				wrapped[at++] = ' ', col++;
			for (int k = 0; k < len && at < (int)sizeof wrapped - 2; k++)
				wrapped[at++] = w[k];
			col += letters;
			w += len;
		}
		wrapped[at] = 0;
		return wrapped;
	}

	// Shines as Christmas stars: every Shine the stage makes (SMS_EV_SHINE_SETUP) drawn as one where it is,
	// turning, while it is out; the Shine's own model hidden; the HUD's Shine picture ("s_ic") a star too.
	struct ShineSeen {
		SmsObject o;
		bool collected, hidden;
	};
	std::vector<ShineSeen> shinesSeen;
	bool shinesStageLive = false, hudStar = false;
	int shineSetups = 0, coinSetups = 0; // made since the last stage loaded
	bool inPlay() // (not while a stage loads)
	{
		SmsGameState st;
		memset(&st, 0, sizeof st);
		st.size = sizeof st;
		game().state(&st);
		return st.stage_ready != 0;
	}
	// a stage loaded with no Shines (or coins) of its own: the last stage's are gone
	void staleAfterLoad()
	{
		if (!shineSetups)
			shinesSeen.clear();
		if (!coinSetups)
			coinsSeen.clear();
		shineSetups = coinSetups = 0;
	}
	SmsMesh starMesh[2] = {0, 0};
	void starsHud(bool on)
	{
		if (!parts || parts->size < offsetof(SmsPartsApi, hud_picture) + sizeof(void*) || !parts->hud_picture || on == hudStar)
			return;
		hudStar = on;
		if (!on) {
			parts->hud_picture("s_ic", nullptr, 0, 0);
			return;
		}
		std::vector<uint8_t> px;
		starPicture(px);
		parts->hud_picture("s_ic", &px[0], 64, 64);
	}
	void starsTick(const SmsPlayer& p)
	{
		const bool on = setting("stars", 1) != 0;
		starsHud(on);
		if (on && !starMesh[0])
			for (int k = 0; k < 2; k++) {
				Mesh m;
				christmasStar(m, k == 1);
				starMesh[k] = api().models->create(handle(), &m.corners[0], (int)m.corners.size());
			}
		const bool drawn = on && starMesh[1];
		const float spin = (float)fmod(api().core->time() * 1.6, 2 * kPi);
		const V eye = viewPoint(p);
		for (size_t i = 0; i < shinesSeen.size(); i++) {
			ShineSeen& sh = shinesSeen[i];
			if (sh.hidden != drawn && parts->hide(sh.o, "", drawn ? 1 : 0) > 0)
				sh.hidden = drawn;
			if (!drawn || (api().actor->flags(sh.o) & (SMS_ACTOR_FLAG_DEAD | SMS_ACTOR_FLAG_HIDDEN)))
				continue;
			SmsVec3 at;
			if (!game().object_position(sh.o, &at))
				continue;
			const float dx = at.x - eye.x, dy = at.y - eye.y, dz = at.z - eye.z;
			if (dx * dx + dy * dy + dz * dz > 20000.0f * 20000.0f)
				continue;
			const float ca = cosf(spin), sa = sinf(spin);
			const float m[3][4] = {{ca, 0, sa, at.x}, {0, 1, 0, at.y + kShineMiddle}, {-sa, 0, ca, at.z}};
			if (!tooFar(m[0][3], m[2][3]))
				api().models->draw(starMesh[sh.collected ? 1 : 0], SMS_FRAME_WORLD, 0, m);
		}
	}
	static constexpr float kShineMiddle = 70; // a Shine's middle above its place (its glow ring, Allebale)

	// Christmas music in a Christmas level (one with this mod's Santa, gingerbread men or baubles, found as it
	// loads): music/christmas.ogg (the mod's own; made with AI), looping, in place of the stage's own music (its
	// first music cancelled), through the game's audio->play_music (Allebale's game; others keep their own).
	std::vector<short> musicPcm;
	int musicRate = 0, musicLoop = 0, musicVolume = 50;
	bool musicTried = false, christmasLevel = false, musicOn = false;
	uint32_t stageMusic = 0; // the stage's own (cancelled while ours plays)
	bool canPlayMusic() const
	{
		return SMS_API_HAS(&api(), audio) && api().audio->size >= offsetof(SmsAudioApi, play_music) + sizeof(void*) &&
		       api().audio->play_music;
	}
	void musicStart()
	{
		if (musicOn || !canPlayMusic() || !setting("music", 1))
			return;
		if (zoneMusic) // (a level's own music was in musicPcm)
			zoneMusic = false, musicTried = false, musicPcm.clear();
		if (!musicTried) {
			musicTried = true;
			const std::string path = std::string(api().core->mod_dir(handle())) + "/music/christmas.ogg";
			int channels = 0;
			short* out   = nullptr;
			const int frames = stb_vorbis_decode_filename(path.c_str(), &channels, &musicRate, &out);
			if (frames > 0 && out && (channels == 1 || channels == 2)) {
				musicPcm.resize((size_t)frames * 2);
				for (int i = 0; i < frames; i++)
					musicPcm[i * 2] = out[i * channels], musicPcm[i * 2 + 1] = out[i * channels + channels - 1];
				info("Christmas music: %d s", frames / (musicRate ? musicRate : 1));
				// where it loops back to (music/christmas.loop: a frame; past its opening bars)
				if (FILE* f = fopen((std::string(api().core->mod_dir(handle())) + "/music/christmas.loop").c_str(), "r")) {
					if (fscanf(f, "%d", &musicLoop) != 1 || musicLoop < 0 || musicLoop >= frames)
						musicLoop = 0;
					fclose(f);
				}
			} else
				warn("no Christmas music (music/christmas.ogg)");
			free(out);
		}
		if (musicPcm.empty())
			return;
		musicVolume = setting("music_volume", 40);
		musicOn     = api().audio->play_music(&musicPcm[0], (int)(musicPcm.size() / 2), musicRate, musicLoop,
		                                      musicVolume / 100.0f) != 0;
	}

	// Music of a level's own by where Mario is: invisible coins "Music <name>" and "Music <name> corner" (two corners
	// of a box; more boxes "Music <name> 2" and "Music <name> 2 corner", to 4) play music/<name>.ogg while he is in it
	// (the mod's own tracks: any .ogg in music/; music/<name>.loop where it loops back to), in place of the stage's music.
	// Super Mario Bros has a track for each of its sections (smb-..., 8-bit, made for it; names: letters, digits, spaces and . , - ( ) ')
	struct MusicZone { std::string track; V lo, hi; };
	struct Track { std::vector<short> pcm; int rate = 0, loop = 0; };
	std::vector<MusicZone> zones;
	std::map<std::string, Track> tracks;
	std::string zoneTrack;
	int zoneLooks = 0;
	bool zoneMusic = false; // musicPcm holds a zone's track (the Christmas music is loaded again when wanted)
	std::vector<std::string> musicFiles()
	{
		std::vector<std::string> out;
		const std::string dir = std::string(api().core->mod_dir(handle())) + "/music";
		const auto take = [&out](const std::string& n) {
			if (n.size() > 4 && n.compare(n.size() - 4, 4, ".ogg") == 0 && n != "christmas.ogg")
				out.push_back(n.substr(0, n.size() - 4));
		};
#ifdef _MSC_VER // (MSVC has no dirent.h)
		_finddata_t fd;
		const intptr_t h = _findfirst((dir + "/*.ogg").c_str(), &fd);
		if (h != -1) {
			do
				take(fd.name);
			while (_findnext(h, &fd) == 0);
			_findclose(h);
		}
#else
		if (DIR* d = opendir(dir.c_str())) {
			while (dirent* e = readdir(d))
				take(e->d_name);
			closedir(d);
		}
#endif
		return out;
	}
	void zonesLook()
	{
		if (zoneLooks >= 60 || !game().find_object)
			return;
		zoneLooks++;
		const std::vector<std::string> names = musicFiles();
		if (zoneLooks == 1)
			info("music: %d tracks of the mod's own in music/", (int)names.size());
		for (size_t i = 0; i < names.size(); i++)
			for (int k = 1; k <= 4; k++) {
				char a[96], b[110];
				if (k == 1)
					snprintf(a, sizeof a, "Music %s", names[i].c_str());
				else
					snprintf(a, sizeof a, "Music %s %d", names[i].c_str(), k);
				snprintf(b, sizeof b, "%s corner", a);
				V p0, p1;
				if (!marker(a, p0) || !marker(b, p1))
					continue;
				MusicZone z = {names[i], v(fminf(p0.x, p1.x), fminf(p0.y, p1.y), fminf(p0.z, p1.z)), v(fmaxf(p0.x, p1.x), fmaxf(p0.y, p1.y), fmaxf(p0.z, p1.z))};
				zones.push_back(z);
			}
		if (!zones.empty())
			zoneLooks = 99, info("music: %d boxes", (int)zones.size());
	}
	const Track* loadTrack(const std::string& name)
	{
		std::map<std::string, Track>::iterator it = tracks.find(name);
		if (it != tracks.end())
			return it->second.pcm.empty() ? nullptr : &it->second;
		Track& t = tracks[name];
		const std::string base = std::string(api().core->mod_dir(handle())) + "/music/" + name;
		int channels = 0;
		short* out = nullptr;
		const int frames = stb_vorbis_decode_filename((base + ".ogg").c_str(), &channels, &t.rate, &out);
		if (frames > 0 && out && channels > 0) {
			t.pcm.resize((size_t)frames * 2);
			for (int i = 0; i < frames; i++)
				t.pcm[i * 2] = out[i * channels], t.pcm[i * 2 + 1] = out[i * channels + channels - 1];
			if (FILE* f = fopen((base + ".loop").c_str(), "r")) {
				if (fscanf(f, "%d", &t.loop) != 1 || t.loop < 0 || t.loop >= frames)
					t.loop = 0;
				fclose(f);
			}
		} else
			warn("music: could not read music/%s.ogg", name.c_str());
		free(out);
		return t.pcm.empty() ? nullptr : &t;
	}
	// a Shine got: the game's own fanfare (MSD_BGM_GET_SHINE) left out where the mod plays the music, and music/shine.ogg
	// (Allebale's AI jingle, six seconds) played instead; then the level's music again if the stage goes on
	float fanfareT = 0;
	double fanfareClock = -1;
	bool shineFanfare()
	{
		if (!canPlayMusic() || !setting("music", 1))
			return false;
		const Track* t = loadTrack("shine");
		if (!t)
			return false;
		zoneTrack = "shine", zoneMusic = true;
		musicPcm = t->pcm, musicRate = t->rate, musicLoop = t->loop, musicTried = true; // (shine.loop: a frame in its silent end)
		musicVolume = setting("music_volume", 40);
		musicOn = api().audio->play_music(&musicPcm[0], (int)(musicPcm.size() / 2), musicRate, musicLoop, musicVolume / 100.0f) != 0;
		fanfareT = 7.5f, fanfareClock = api().core->time();
		return musicOn;
	}
	void fanfareTick()
	{
		if (fanfareT <= 0)
			return;
		const double now = api().core->time();
		fanfareT -= (float)fminf(0.1f, (float)(now - fanfareClock)), fanfareClock = now;
		if (fanfareT > 0 || zoneTrack != "shine")
			return;
		zoneTrack.clear(), musicStop();
		if (christmasLevel && zones.empty())
			musicStart();
	}
	void zonesTick(const SmsPlayer& p)
	{
		zonesLook();
		if (fanfareT > 0)
			return;
		if (zones.empty() || !canPlayMusic())
			return;
		if (!setting("music", 1)) {
			zoneTrack.clear();
			return;
		}
		for (size_t i = 0; i < zones.size(); i++) {
			const MusicZone& z = zones[i];
			if (p.position.x < z.lo.x || p.position.x > z.hi.x || p.position.y < z.lo.y || p.position.y > z.hi.y || p.position.z < z.lo.z ||
			    p.position.z > z.hi.z)
				continue;
			if (z.track == zoneTrack && musicOn)
				return;
			const Track* t = loadTrack(z.track);
			if (!t)
				return;
			zoneTrack = z.track, zoneMusic = true;
			musicPcm = t->pcm, musicRate = t->rate, musicLoop = t->loop, musicTried = true; // (christmas.ogg read again when wanted)
			musicVolume = setting("music_volume", 40);
			musicOn = api().audio->play_music(&musicPcm[0], (int)(musicPcm.size() / 2), musicRate, musicLoop, musicVolume / 100.0f) != 0;
			return;
		}
	}
	void musicStop()
	{
		if (musicOn && canPlayMusic())
			api().audio->play_music(nullptr, 0, 0, 0, 0);
		musicOn = false;
	}
	bool christmasMarkers()
	{
		if (!game().find_object)
			return false;
		return game().find_object("Santa") || game().find_object("Gingerbread 1") || game().find_object("Bauble 1") ||
		       game().find_object("Gnome 1");
	}

	void bombsTick(const SmsPlayer& p)
	{
		const double t = api().core->time();
		float dt = bombClock < 0 ? 0.0f : (float)(t - bombClock);
		bombClock = t;
		if (dt > 0.1f)
			dt = 0.1f;
		if (beltRide > 0)
			dt = 0;
		if (bombs.empty() && baubleLooks < 8 && game().find_object && game().object_position) {
			baubleLooks++;
			for (int i = 0; i < 64; i++) {
				char name[24];
				snprintf(name, sizeof name, "Bauble %d", i);
				SmsObject o = game().find_object(name);
				SmsVec3 at;
				if (!o || !game().object_position(o, &at))
					continue;
				Bomb b;
				b.home = b.at = b.target = v(at.x, at.y, at.z);
				b.look = i;
				b.seed = 7919u * (unsigned)(i + 3);
				b.yaw  = frand(b.seed) * 2 * kPi;
				b.wait = frand(b.seed) * 2;
				bombs.push_back(b);
			}
			if (!bombs.empty()) {
				baubleLooks = 99;
				info("%d bauble Bob-ombs", (int)bombs.size());
			}
		}
		if (bombs.empty())
			return;
		const bool fierce = setting("baubles_chase", 1) != 0;
		SmsCamera cam;
		memset(&cam, 0, sizeof cam);
		cam.size = sizeof cam;
		const bool haveCam = SMS_API_HAS(&api(), camera) && api().camera->get(&cam) && cam.valid;
		std::vector<SmsTexCorner> glow; // fire and sparks, added on top
		std::vector<V> where;
		for (size_t i = 0; i < bombs.size(); i++)
			where.push_back(bombs[i].gone > 0 ? v(1e9f, 1e9f, 1e9f) : bombs[i].at);
		const std::vector<char> show = nearest(where, viewPoint(p), 5, 3500); // (4 models each)
		for (size_t i = 0; i < bombs.size(); i++) {
			Bomb& b = bombs[i];
			const V mid = add(b.at, v(0, kBombFootY + kBombR, 0));
			if (b.gone > 0) {
				if (!setting("enemies_once", 1)) // (or gone for good this visit)
					b.gone -= dt;
				if (b.gone <= 0) { // back home, as new, with a puff
					Bomb n;
					n.home = n.at = n.target = b.home;
					n.look = b.look, n.seed = b.seed + 1, n.yaw = b.yaw, n.wait = 1;
					b = n;
					addPuff(add(b.at, v(0, kBombR, 0)), 40);
				}
				continue;
			}
			if (b.boom > 0) { // exploding: a ball of fire swelling and fading, smoke puffs
				b.boom += dt;
				if (haveCam)
					fireball(glow, cam, mid, b.boom);
				if (b.boom > 0.7f)
					b.boom = 0, b.gone = 25;
				continue;
			}
			if (b.shatter > 0) { // its glass flying apart and falling
				b.shatter += dt;
				if (show[i])
					drawShatter(b);
				if (b.shatter > 1.6f)
					b.shatter = 0, b.gone = 25, dropCoin(b.at);
				continue;
			}
			const float mdx = p.position.x - b.at.x, mdz = p.position.z - b.at.z, mdy = p.position.y - b.at.y;
			const float d2 = mdx * mdx + mdz * mdz;
			// jumped on: Mario coming down onto its top
			if (fierce && d2 < 68.0f * 68.0f && mdy > 70 && mdy < 230 && p.velocity.y < 0) {
				b.shatter = 0.001f, b.fuse = 0;
				sound(0x3857, mid); // MSD_SE_OBJ_GLASS_BREAK
				addPuff(mid, 30);
				SmsVec3 up = p.velocity;
				up.y = 28;
				player().set_velocity(&up);
				continue;
			}
			// FLUDD Weapons on it: its glass breaks (a hit that does not beat it pushes it along)
			{
				const WeaponHits::Taken w = shotAt(1, i, b.at, 55, 0, 2.2f * kBombR + kBombFootY + 30, dt);
				if (w.defeated) {
					b.shatter = 0.001f, b.fuse = 0;
					sound(0x3857, mid); // MSD_SE_OBJ_GLASS_BREAK
					addPuff(mid, 30);
					continue;
				}
				if (w.hit)
					b.push.x += w.wayX * 500, b.push.z += w.wayZ * 500;
			}
			// water on it: its fuse out, and it sits a while, shaking it off
			float wx = 0, wz = 0;
			if (sprayHit(b.at, 60, 0, 2.2f * kBombR + kBombFootY + 30, &wx, &wz)) {
				if (b.fuse > 0)
					sound(0x2880, mid); // MSD_SE_EN_BOMBHEI_SPARK_END
				b.fuse = 0, b.wet = 4.0f;
				const float wl = sqrtf(wx * wx + wz * wz); // and pushed along by it, as the gingerbread men are
				if (wl > 0.01f) {
					b.push.x += wx / wl * 6500.0f * dt, b.push.z += wz / wl * 6500.0f * dt;
					const float sp = sqrtf(b.push.x * b.push.x + b.push.z * b.push.z);
					if (sp > 1050.0f)
						b.push = mul(b.push, 1050.0f / sp);
				}
			}
			if (b.push.x * b.push.x + b.push.z * b.push.z > 1.0f) {
				SmsVec3 want3 = {b.at.x + b.push.x * dt, b.at.y + 50, b.at.z + b.push.z * dt}, out = want3;
				if (game().out_of_walls)
					game().out_of_walls(&want3, 40.0f, &out, nullptr);
				const float sp = sqrtf(b.push.x * b.push.x + b.push.z * b.push.z);
				const float ox = out.x - want3.x, oz = out.z - want3.z, ol = sqrtf(ox * ox + oz * oz);
				if (sp > 180.0f && ol > sp * dt * 0.5f) { // pushed into a wall fast enough: it breaks (Allebale)
					b.at.x = out.x, b.at.z = out.z;
					b.shatter = 0.001f, b.fuse = 0, b.push = v(0, 0, 0);
					sound(0x3857, add(b.at, v(0, kBombFootY + kBombR, 0))); // MSD_SE_OBJ_GLASS_BREAK
					addPuff(add(b.at, v(0, kBombFootY + kBombR, 0)), 30);
					continue;
				}
				b.at.x = out.x, b.at.z = out.z;
				SmsGround gr;
				memset(&gr, 0, sizeof gr);
				gr.size = sizeof gr;
				SmsVec3 probe = {b.at.x, b.at.y + 120, b.at.z};
				if (game().ground && game().ground(&probe, &gr) && gr.floor > b.at.y - 8 && gr.floor < b.at.y + 200)
					b.at.y = gr.floor;
				b.push = mul(b.push, expf(-3.5f * dt));
			}
			fall(b, dt);
			b.wet -= dt;
			b.speed = 0;
			if (b.fuse > 0) { // lit: after Mario, burning down
				b.fuse -= dt;
				sound(0x205E, add(mid, v(0, kBombR * 1.3f, 0))); // MSD_SE_EN_BOMBHEI_SPARK (held while asked)
				if (haveCam)
					sparks(glow, cam, add(mid, v(0, kBombR * 1.32f, 0)), t);
				if (d2 > 60.0f * 60.0f)
					bombStep(b, p.position.x, p.position.z, 300.0f, 5.0f, dt);
				if (b.fuse <= 0 || (d2 < 100.0f * 100.0f && fabsf(mdy) < 140)) {
					b.fuse = 0, b.boom = 0.001f;
					sound(0x2858, mid); // MSD_SE_EN_BOMBHEI_BOMB
					if (game().particle) {
						SmsVec3 m3 = {mid.x, mid.y, mid.z};
						game().particle(0xC5, &m3), game().particle(0xC4, &m3); // EXPLOSION_JPA_MS_BOMB_BOMB, _SMOKE
					}
					for (int k = 0; k < 8; k++) {
						const float a = kPi * 2 * k / 8;
						addPuff(add(mid, v(cosf(a) * 60, -20 + 20 * (k & 1), sinf(a) * 60)), 46);
					}
					const float ex = p.position.x - mid.x, ey = p.position.y + 80 - mid.y, ez = p.position.z - mid.z;
					if (ex * ex + ey * ey + ez * ez < 300.0f * 300.0f)
						knockMario(p, mid, 30.0f, 40.0f);
					continue;
				}
			} else if (b.wet > 0) {
				// sitting it out
			} else if (fierce && d2 < 700.0f * 700.0f && fabsf(mdy) < 300) {
				b.fuse = 4.5f; // Mario seen: lit
				sound(0x2859, mid); // MSD_SE_EN_BOMBHEI_COUNT
			} else if (b.wait > 0) {
				b.wait -= dt;
			} else {
				const float dx = b.target.x - b.at.x, dz = b.target.z - b.at.z;
				if (dx * dx + dz * dz < 25 * 25) { // there: a pause, and somewhere else near home
					b.wait = 1.0f + frand(b.seed) * 2.5f;
					const float a = frand(b.seed) * 2 * kPi, rr = 60 + frand(b.seed) * 260;
					b.target = v(b.home.x + rr * sinf(a), b.home.y, b.home.z + rr * cosf(a));
				} else if (!bombStep(b, b.target.x, b.target.z, 110.0f, 3.0f, dt)) {
					b.target = b.home, b.wait = 0.6f;
				}
			}
			if (b.speed > 1 && d2 < 2500.0f * 2500.0f)
				sound(0x2068, mid); // MSD_SE_EN_BOMBHEI_ZENMAI: its key whirring as it walks (held while asked)
			b.phase += dt * b.speed * 0.06f;
			b.turn += dt * (b.speed > 1 ? 7.0f : 1.5f);
			if (show[i])
				drawBomb(b, t);
		}

		if (!glow.empty() && puffTex && api().models->draw_textured)
			api().models->draw_textured(&glow[0], (int)glow.size(), puffTex, SMS_BLEND_ADD);
	}
	// one bauble Bob-omb: its body (flashing white when lit, faster as the fuse burns down), pattern, cap and loop,
	// eyes, feet stepping and its key turning; shaking while wet
	void drawBomb(const Bomb& b, double t)
	{
		const float R = kBombR;
		const V fwd = v(sinf(b.yaw), 0, cosf(b.yaw)), right = v(cosf(b.yaw), 0, -sinf(b.yaw)), up = v(0, 1, 0);
		const float bob = b.speed > 1 ? 3.0f * fabsf(sinf(b.phase)) : 0.0f;
		const float rock = b.speed > 1 ? 0.08f * sinf(b.phase) : (b.wet > 0 ? 0.06f * sinf((float)t * 40) : 0.0f);
		const V mid = add(b.at, v(0, kBombFootY + R + bob, 0));
		// the body leaning side to side as it waddles (turned about forward)
		const V u2 = add(mul(up, cosf(rock)), mul(right, sinf(rock))), r2 = sub(mul(right, cosf(rock)), mul(up, sinf(rock)));
		const float m[3][4] = {{u2.x * R, fwd.x * R, r2.x * R, mid.x}, {u2.y * R, fwd.y * R, r2.y * R, mid.y}, {u2.z * R, fwd.z * R, r2.z * R, mid.z}};
		bool flash = false;
		if (b.fuse > 0) { // flashing white: slow at first, quick as it burns down
			const float rate = 3.0f + (4.5f - b.fuse) * 3.0f;
			flash = fmodf((float)t * rate, 1.0f) < 0.4f;
		}
		draw(flash ? bombFlash : bombLook[b.look % 8], m);
		// the key, turning about its own forward-back axis
		const float c = cosf(b.turn), sn = sinf(b.turn);
		const V ku = add(mul(u2, c), mul(r2, sn)), kr = sub(mul(r2, c), mul(u2, sn));
		const float km[3][4] = {{ku.x * R, fwd.x * R, kr.x * R, mid.x}, {ku.y * R, fwd.y * R, kr.y * R, mid.y}, {ku.z * R, fwd.z * R, kr.z * R, mid.z}};
		draw(bombKeyMesh, km);
		// the feet: under it, stepping forward and back in turn
		for (int s = -1; s <= 1; s += 2) {
			const float step = b.speed > 1 ? 0.3f * sinf(b.phase + (s > 0 ? kPi : 0)) : 0.0f;
			const float lift = b.speed > 1 ? 0.12f * fmaxf(0.0f, sinf(b.phase + (s > 0 ? kPi : 0) + kPi / 2)) : 0.0f;
			const V at = add(b.at, add(add(mul(right, 0.42f * R * s), mul(fwd, step * R)), v(0, (0.16f + lift) * R, 0)));
			const float fm[3][4] = {{up.x * R, fwd.x * R, right.x * R, at.x}, {up.y * R, fwd.y * R, right.y * R, at.y}, {up.z * R, fwd.z * R, right.z * R, at.z}};
			draw(bombFootMesh, fm);
		}
	}
	// jumped on: the bauble breaking apart, as glass does: six curved pieces of it (whole at first) bursting out
	// from its middle and up, tumbling, falling to the ground and lying there a moment before they go; its key
	// flung off backwards, its feet toppling where it stood
	void drawShatter(const Bomb& b)
	{
		const float k = b.shatter, R = kBombR;
		const V fwd = v(sinf(b.yaw), 0, cosf(b.yaw)), right = v(cosf(b.yaw), 0, -sinf(b.yaw)), up = v(0, 1, 0);
		const V mid = add(b.at, v(0, kBombFootY + R, 0));
		const V dirs[6] = {up, mul(up, -1), fwd, mul(fwd, -1), right, mul(right, -1)};
		const float shrink = k > 1.3f ? (1.6f - k) / 0.3f : 1.0f; // gone over its last 0.3 s
		unsigned h = 31u * (unsigned)(b.look + 1);
		for (int i = 0; i < 6; i++) {
			const float sp = 160 + frand(h) * 140, lift = 220 + frand(h) * 160, spin = (frand(h) - 0.5f) * 22;
			V d = dirs[i];
			V vel = add(mul(d, sp), v(0, i == 1 ? 60 : lift, 0)); // out from the middle, and up
			V at = add(mid, mul(vel, k));
			at.y -= 0.5f * 1600 * k * k;
			const float floor = b.at.y + 4 + (i == 1 ? 0 : 8);
			bool down = false;
			if (at.y < floor)
				at.y = floor, down = true;
			// tumbling about an axis across its way out, till it lands
			V ax = norm(cross(d, fabsf(d.y) > 0.9f ? fwd : up));
			const float ang = spin * (down ? fminf(k, 0.35f) : k);
			const float c = cosf(ang), sn = sinf(ang);
			// d turned about ax (Rodrigues)
			V x = add(add(mul(d, c), mul(cross(ax, d), sn)), mul(ax, dot(ax, d) * (1 - c)));
			if (down) // lying on the ground: curved side up
				x = norm(add(mul(x, 0.3f), up));
			const V y = norm(cross(x, fabsf(x.y) > 0.9f ? fwd : up)), z = cross(x, y);
			const float sc = R * shrink;
			const float m[3][4] = {{x.x * sc, y.x * sc, z.x * sc, at.x}, {x.y * sc, y.y * sc, z.y * sc, at.y}, {x.z * sc, y.z * sc, z.z * sc, at.z}};
			draw(bombPieces[b.look % 8], m);
		}
		// its key: flung off backwards, spinning
		{
			V at = add(mid, add(mul(fwd, -(R + 160 * k)), v(0, 260 * k - 800 * k * k, 0)));
			if (at.y < b.at.y + 6)
				at.y = b.at.y + 6;
			const float ang = 18 * k, c = cosf(ang), sn = sinf(ang), sc = R * shrink;
			const V ku = add(mul(up, c), mul(right, sn)), kr = sub(mul(right, c), mul(up, sn));
			const V o = mul(fwd, R * 1.1f); // (the key sits 1.1 behind the middle in its model: brought back to here)
			const float km[3][4] = {{ku.x * sc, fwd.x * sc, kr.x * sc, at.x + o.x}, {ku.y * sc, fwd.y * sc, kr.y * sc, at.y + o.y}, {ku.z * sc, fwd.z * sc, kr.z * sc, at.z + o.z}};
			draw(bombKeyMesh, km);
		}
		// its feet: left standing, then toppling over outwards
		for (int s = -1; s <= 1; s += 2) {
			const float tip = fminf(k * 3, 1.0f) * 1.3f * s;
			const V fu = add(mul(up, cosf(tip)), mul(right, sinf(tip))), fr = sub(mul(right, cosf(tip)), mul(up, sinf(tip)));
			const V at = add(b.at, add(mul(right, 0.42f * R * s), v(0, 0.16f * R, 0)));
			const float sc = R * shrink;
			const float fm[3][4] = {{fu.x * sc, fwd.x * sc, fr.x * sc, at.x}, {fu.y * sc, fwd.y * sc, fr.y * sc, at.y}, {fu.z * sc, fwd.z * sc, fr.z * sc, at.z}};
			draw(bombFootMesh, fm);
		}
	}
	// a ball of fire (camera-facing soft dots, yellow at its heart, orange to red outside), 0.7 s long
	void fireball(std::vector<SmsTexCorner>& c, const SmsCamera& cam, V mid, float k)
	{
		const V right = norm(v(cam.view[0][0], cam.view[0][1], cam.view[0][2])), up = norm(v(cam.view[1][0], cam.view[1][1], cam.view[1][2]));
		const float f = k / 0.7f, fade = 1 - f;
		for (int i = 0; i < 9; i++) {
			const float a = i * 2.39996f, rr = i ? 70.0f * f + 25.0f : 0.0f;
			const V p = add(mid, add(mul(right, rr * cosf(a)), mul(up, rr * sinf(a) + 40 * f)));
			const float s = (i ? 90.0f : 150.0f) * (0.4f + f);
			const V hr = mul(right, s), hu = mul(up, s);
			quad(c, add(sub(p, hr), hu), add(add(p, hr), hu), sub(add(p, hr), hu), sub(sub(p, hr), hu), 255, (uint8_t)(i ? 120 : 220),
			     (uint8_t)(i ? 30 : 90), (uint8_t)(255 * fade));
		}
	}
	// a lit fuse's sparks, flickering about its loop
	void sparks(std::vector<SmsTexCorner>& c, const SmsCamera& cam, V at, double t)
	{
		const V right = norm(v(cam.view[0][0], cam.view[0][1], cam.view[0][2])), up = norm(v(cam.view[1][0], cam.view[1][1], cam.view[1][2]));
		for (int i = 0; i < 5; i++) {
			const float a = (float)t * 23.0f + i * 1.7f, rr = 6 + 8 * fabsf(sinf((float)t * 31 + i));
			const V p = add(at, add(mul(right, rr * cosf(a)), mul(up, rr * sinf(a) + 4)));
			const float s = i ? 7.0f : 14.0f;
			const V hr = mul(right, s), hu = mul(up, s);
			quad(c, add(sub(p, hr), hu), add(add(p, hr), hu), sub(add(p, hr), hu), sub(sub(p, hr), hu), 255, 220, 120, 255);
		}
	}
	// a sound where he is (the game's own, Mario's ear hearing it from there)
	void sound(uint32_t id, V at)
	{
		if (!SMS_API_HAS(&api(), audio) || !api().audio || !api().audio->play_sound_at)
			return;
		SmsVec3 s3 = {at.x, at.y + 60, at.z};
		api().audio->play_sound_at(id, &s3);
	}
	void gingerbread(const SmsPlayer& p)
	{
		const double t = api().core->time();
		float dt = gingerClock < 0 ? 0.0f : (float)(t - gingerClock);
		gingerClock = t;
		if (dt > 0.1f)
			dt = 0.1f;
		if (gingers.empty() && gingerLooks < 8 && game().find_object && game().object_position) {
			gingerLooks++;
			for (int i = 0; i < 64; i++) {
				char name[24];
				snprintf(name, sizeof name, "Gingerbread %d", i);
				SmsObject o = game().find_object(name);
				SmsVec3 at;
				if (!o || !game().object_position(o, &at))
					continue;
				Ginger g;
				g.home = g.at = g.target = v(at.x, at.y, at.z);
				g.seed = 977u * (unsigned)(i + 1);
				g.yaw  = frand(g.seed) * 2 * kPi;
				g.wait = frand(g.seed) * 2;
				gingers.push_back(g);
			}
			int gnomes = 0;
			for (int i = 0; i < 32; i++) { // the gnomes: the same, "Gnome N"
				char name[24];
				snprintf(name, sizeof name, "Gnome %d", i);
				SmsObject o = game().find_object(name);
				SmsVec3 at;
				if (!o || !game().object_position(o, &at))
					continue;
				Ginger g;
				g.kind = 1;
				g.home = g.at = g.target = v(at.x, at.y, at.z);
				g.seed = 613u * (unsigned)(i + 7);
				g.yaw  = frand(g.seed) * 2 * kPi;
				g.wait = frand(g.seed) * 2;
				gingers.push_back(g), gnomes++;
			}
			if (gnomes)
				info("%d gnomes", gnomes);
			if (!gingers.empty()) {
				gingerCoins.clear(), nextCoin = 0;
				for (int i = 0; i < 64; i++) {
					char name[32];
					snprintf(name, sizeof name, "Gingerbread coin %d", i);
					if (SmsObject c = game().find_object(name))
						gingerCoins.push_back(c);
				}
				info("%d coins for them to drop", (int)gingerCoins.size());
				gingerLooks = 99;
				info("%d gingerbread men", (int)gingers.size());
			}
		}
		const bool fierce  = setting("gingerbread_chase", 1) != 0;
		std::vector<V> where;
		for (size_t i = 0; i < gingers.size(); i++)
			where.push_back(gingers[i].gone > 0 ? v(1e9f, 1e9f, 1e9f) : gingers[i].at);
		const std::vector<char> show = nearest(where, viewPoint(p), 16, 6000); // (5 models each; the game draws 1024 of the mods' a moment)
		gingerRest -= dt, gnomedRest -= dt;
		lastEye = viewPoint(p);
		const bool canHurt = SMS_API_HAS(&api(), player) && player().size >= offsetof(SmsPlayerApi, hurt) + sizeof(void*) && player().hurt;
		for (size_t i = 0; i < gingers.size(); i++) {
			Ginger& g = gingers[i];
			if (g.gone > 0) { // crumbled: back home after a while (or never, this visit, with "enemies_once")
				if (!setting("enemies_once", 1))
					g.gone -= dt;
				if (g.gone <= 0)
					g.at = g.target = g.home, g.chasing = false, g.wait = 1, g.wet = 0, g.push = v(0, 0, 0), g.cornered = false;
				continue;
			}
			if (g.dying > 0) { // his end: drawn as it goes, then gone
				g.dying += dt;
				if (g.dying >= 1.2f)
					g.dying = 0, g.gone = 30, dropCoin(g.at); // however he went, a coin where he was
				else if (show[i])
					drawGinger(g, 0);
				continue;
			}
			// FLUDD Weapons on him: he crumbles (fire goop melts him; a gnome falls apart), thrown back by a hit that
			// does not beat him
			{
				const WeaponHits::Taken w = shotAt(2, i, g.at, 48, 0, 215, dt);
				if (w.defeated) {
					if (w.weapon == 5 && g.kind == 0) { // fire goop
						g.dying = 0.001f, g.dieKind = 1;
						sound(0x283A, g.at); // MSD_SE_EN_MAMEGESO_MELT
						addPuddle(g.at, 95, 25, 1.2f, kDough, 230, g.seed);
					} else {
						g.dying = 0.001f, g.dieKind = 0;
						addPuff(add(g.at, v(0, 90, 0)), 50);
						sound(0x2803, g.at); // MSD_SE_EN_COMMON_DEAD
					}
					if (g.kind == 1)
						gnomed(g.at);
					continue;
				}
				if (w.hit) {
					g.push.x += w.wayX * 600, g.push.z += w.wayZ * 600;
					g.hurt = 0.25f, g.chasing = true;
					if (g.kind == 1)
						g.cornered = true;
				}
			}
			// FLUDD's water on him: the game's flying drops passing through him (each used up on him)
			bool hitNow = false;
			float pushX = 0, pushZ = 0; // the way the water hitting him flies
			const SmsWaterApi* wa = SMS_API_HAS(&api(), water) ? api().water : nullptr;
			if (wa && wa->count && wa->get) {
				const int nd = wa->count();
				for (int k = 0; k < nd; k++) {
					SmsWaterDrop wd;
					memset(&wd, 0, sizeof wd);
					wd.size = sizeof wd;
					if (!wa->get(k, &wd) || wd.landed || wd.tag != 0)
						continue;
					const float ddx = wd.position.x - g.at.x, ddz = wd.position.z - g.at.z, ddy = wd.position.y - g.at.y;
					// only spray still flying fast at him: drops lying or rolling about his feet don't count
					// (they held him still long after the spraying, Allebale)
					const float sp2 = wd.velocity.x * wd.velocity.x + wd.velocity.y * wd.velocity.y + wd.velocity.z * wd.velocity.z;
					if (sp2 > 8.0f * 8.0f && ddx * ddx + ddz * ddz < 55.0f * 55.0f && ddy > 20 && ddy < 230) {
						hitNow = true;
						{
							const float hv = sqrtf(wd.velocity.x * wd.velocity.x + wd.velocity.z * wd.velocity.z);
							if (hv > 0.01f)
								pushX += wd.velocity.x / hv, pushZ += wd.velocity.z / hv;
						}
						wd.alive = 0;
						if (wa->set)
							wa->set(k, &wd);
					}
				}
			}
			if (hitNow) {
				g.wet += dt * 2.0f; // (the stream reaches him a tick in two)
				if (g.hiss <= 0)
					sound(0x291E, g.at), g.hiss = 0.35f; // MSD_SE_EN_TORI_WATER_HIT (a light splash: the Poihana's was a deep bass, Allebale)
				if (g.kind == 1)
					gnomed(g.at); // a gnome sprayed: his cry (Allebale; once at a time, the clip through)
				if (g.drip <= 0 && g.kind == 0) { // dripping: a little puddle of sugary water by his feet now and then
					const float a = frand(g.seed) * 2 * kPi, rr = frand(g.seed) * 30;
					addPuddle(v(g.at.x + rr * sinf(a), g.at.y, g.at.z + rr * cosf(a)), 26 + frand(g.seed) * 16, 9, 0.4f,
					          kSyrup, 150, g.seed);
					g.drip = 0.3f;
				}
				g.hurt = 0.25f;
				g.dry  = 4.0f;
				if (g.kind == 1 && g.wet >= 2.0f)
					g.cornered = true;
				if (g.kind == 0 || g.cornered)
					g.chasing = true; // and he is cross (a gnome: once soaked half through)
				if (g.wet >= 5.0f && g.kind == 1) { // a gnome soaked through: he topples over, falling apart
					g.dying = 0.001f, g.dieKind = 0;
					addPuff(add(g.at, v(0, 90, 0)), 50);
					sound(0x2803, g.at); // MSD_SE_EN_COMMON_DEAD
					continue;
				}
				if (g.wet >= 5.0f) {
					g.dying = 0.001f, g.dieKind = 1;
					sound(0x283A, g.at); // MSD_SE_EN_MAMEGESO_MELT
					addPuddle(g.at, 95, 25, 1.2f, kDough, 230, g.seed); // all of him, spreading as he goes down
					info("a gingerbread man melted");
					continue;
				}
			}
			// the water pushing him back the way it flies (kept out of walls, on the ground), easing off once it stops
			if (hitNow) {
				const float pl = sqrtf(pushX * pushX + pushZ * pushZ);
				if (pl > 0.01f) {
					// (faster: twice as hard and far, Allebale, Dec 2)
					g.push.x += pushX / pl * 13000.0f * dt, g.push.z += pushZ / pl * 13000.0f * dt;
					const float sp = sqrtf(g.push.x * g.push.x + g.push.z * g.push.z);
					if (sp > 2000.0f)
						g.push = mul(g.push, 2000.0f / sp);
				}
			}
			if (g.push.x * g.push.x + g.push.z * g.push.z > 1.0f) {
				SmsVec3 want3 = {g.at.x + g.push.x * dt, g.at.y + 60, g.at.z + g.push.z * dt}, out = want3;
				if (game().out_of_walls)
					game().out_of_walls(&want3, 40.0f, &out, nullptr);
				// pushed into a wall fast enough: splat, flat against it, a puddle of him on it (Allebale)
				const float sp = sqrtf(g.push.x * g.push.x + g.push.z * g.push.z);
				const float wx = out.x - want3.x, wz = out.z - want3.z, wl = sqrtf(wx * wx + wz * wz);
				if (sp > 180.0f && wl > sp * dt * 0.5f) {
					g.wallN = v(wx / wl, 0, wz / wl);
					g.at.x = out.x - g.wallN.x * 30.0f, g.at.z = out.z - g.wallN.z * 30.0f; // pressed up to it
					g.yaw = atan2f(-g.wallN.x, -g.wallN.z);                                 // facing it
					g.dying = 0.001f, g.dieKind = 2, g.push = v(0, 0, 0);
					const V onWall = v(out.x - g.wallN.x * 39.0f, g.at.y + 95.0f, out.z - g.wallN.z * 39.0f);
					addPuddle(onWall, 70, 20, 0.25f, kDough, 230, g.seed, g.wallN);
					sound(0x2802, g.at); // MSD_SE_EN_NAMEKURI_DOWN_WT: a wet splat
					sound(0x2838, g.at); // MSD_SE_EN_HMKRI_VO_DOWN
					info("a gingerbread man hit a wall");
					continue;
				}
				g.at.x = out.x, g.at.z = out.z;
				SmsGround gr;
				memset(&gr, 0, sizeof gr);
				gr.size = sizeof gr;
				SmsVec3 probe = {g.at.x, g.at.y + 120, g.at.z};
				if (game().ground && game().ground(&probe, &gr) && gr.floor > g.at.y - 8 && gr.floor < g.at.y + 200)
					g.at.y = gr.floor;
				g.push = mul(g.push, expf(-3.5f * dt));
			}
			fall(g, dt);
			g.hurt -= dt, g.hiss -= dt, g.dry -= dt, g.drip -= dt;
			if (g.dry <= 0 && g.wet > 0) // left alone a while: he dries off again
				g.wet = std::max(0.0f, g.wet - dt * 0.3f);
			g.cool -= dt, g.swing -= dt;
			const float mdx = p.position.x - g.at.x, mdz = p.position.z - g.at.z, mdy = p.position.y - g.at.y;
			const float d2 = mdx * mdx + mdz * mdz;
			const float hx = g.at.x - g.home.x, hz = g.at.z - g.home.z;
			// jumped on: Mario coming down onto his head
			g.thrown -= dt;
			// (not while a gnome holds Mario up over himself, nor just after his throw: held there, Mario counted as
			// coming down on his head, and the gnome died of picking him up, Allebale)
			const float headLow = g.kind == 1 ? 50.0f : 110.0f, headHigh = g.kind == 1 ? 180.0f : 270.0f; // where his head is
			if (fierce && g.hold <= 0 && g.thrown <= 0 && (p.status & 0xFFFF0u) != 0x208B0u && d2 < 75.0f * 75.0f && mdy > headLow && mdy < headHigh && p.velocity.y < 0) {
				g.dying = 0.001f, g.dieKind = 0;
				addPuff(add(g.at, v(0, 90, 0)), 50);
				sound(0x2803, g.at); // MSD_SE_EN_COMMON_DEAD (the watermelon's crash was too deep)
				addPuddle(g.at, 70, 20, 0.5f, kDough, 220, g.seed); // what is left of him on the ground
				sound(0x2838, g.at); // MSD_SE_EN_HMKRI_VO_DOWN
				SmsVec3 up = p.velocity;
				up.y = 28;
				player().set_velocity(&up);
				continue;
			}
			if (g.hold > 0) { // a gnome holding Mario up: lifting him over his head, then a throw, far
				g.hold -= dt;
				const V fwd = v(sinf(g.yaw), 0, cosf(g.yaw));
				const float k = 1.0f - g.hold / 0.6f;
				// Mario's feet on the gnome's raised hands (about 90 up: his shoulders at 70, arms straight up), lifted a little
				SmsVec3 at = {g.at.x + fwd.x * 8, g.at.y + 82 + 12 * k, g.at.z + fwd.z * 8}, still = {0, 0, 0};
				if (g.hold > 0) {
					// in the air (a jump's status), or the game stands him back on the ground under the gnome's
					// hands each tick: he was never seen held, the gnome inside him (Allebale)
					if (player().set_status && (p.status & 0x800u) == 0)
						player().set_status(0x02000880, 0);
					player().set_position(&at);
					player().set_velocity(&still);
				} else {
					// let go well in front of him first, so Mario can't come down on him (that was a stomp: the
					// gnome died of his own throw, Allebale)
					SmsVec3 off = {g.at.x + fwd.x * 160, g.at.y + 90, g.at.z + fwd.z * 160}, clear = off;
					if (game().out_of_walls)
						game().out_of_walls(&off, 40.0f, &clear, nullptr);
					player().set_position(&clear);
					g.thrown = 3.5f;
					if (player().set_yaw) // thrown the way the gnome faces, Mario facing back at him
						player().set_yaw(atan2f(-fwd.x, -fwd.z) * 57.29578f);
					if (player().set_status)
						player().set_status(0x208B3, 0); // the game's knocked-back fall
					if (player().set_forward_speed)
						player().set_forward_speed(-55.0f);
					SmsVec3 fly = {fwd.x * 55.0f, 20.0f, fwd.z * 55.0f}; // (let go at his hands' height: a small arc)
					player().set_velocity(&fly);
					sound(0x3867, g.at); // MSD_SE_OBJ_SWING1
				}
				if (show[i])
					drawGinger(g, 0);
				continue;
			}
			// (a gnome: only once Mario comes close; farther off he stands and throws snowballs, below)
			// (a cornered gnome: from as far as he sees Mario, and on after him wherever he goes)
			const float chaseFrom = g.kind == 1 ? 3200.0f : 1200.0f, chaseTill = g.kind == 1 ? 4500.0f : 1700.0f;
			const bool weak = g.kind == 1 && g.cornered; // a gnome soaked half through: cornered, he fights
			if (!g.chasing && fierce && (g.kind == 0 || weak) && d2 < chaseFrom * chaseFrom && fabsf(mdy) < 400)
				g.chasing = true, g.kind == 1 ? gnomed(g.at) : sound(0x2826, g.at); // he's seen Mario: MSD_SE_EN_HMKRI_VO_ATTACK (a gnome: his cry)
			if (g.chasing && (!fierce || d2 > chaseTill * chaseTill || (g.kind == 0 && hx * hx + hz * hz > 2500.0f * 2500.0f) || fabsf(mdy) > 700)) {
				g.chasing = false; // too far from Mario, or from home: back
				g.target  = g.home;
				g.wait    = 0;
			}
			g.speed = 0;
			if (g.thrown > 0) {
				// just threw Mario: stands and watches him fly (chasing, he walked in under him as he came down)
			} else if (g.kind == 1 && fierce && !g.chasing && d2 < 650.0f * 650.0f && fabsf(mdy) < 400) {
				// a gnome with Mario close (and still well): runs away from him, back to throwing from afar
				const float dl = sqrtf(d2) + 0.01f;
				if (!gingerStep(g, g.at.x - mdx / dl * 400, g.at.z - mdz / dl * 400, 560.0f, 9.0f, dt))
					gingerStep(g, g.at.x - mdz / dl * 400, g.at.z + mdx / dl * 400, 560.0f, 9.0f, dt); // a wall: aside
			} else if (g.kind == 1 && fierce && !g.chasing && d2 < 3200.0f * 3200.0f && fabsf(mdy) < 900) {
				// a gnome with Mario in sight, far off: stands his ground, turned to him, and throws snowballs at him,
				// a sneaky shot from afar (he only runs at him once he comes close)
				float dy = atan2f(mdx, mdz) - g.yaw;
				while (dy > kPi) dy -= 2 * kPi;
				while (dy < -kPi) dy += 2 * kPi;
				g.yaw += dy * fminf(dt * 6, 1);
				if ((g.snowCool -= dt) <= 0 && gnomeSnow.size() < 24 && fabsf(dy) < 0.4f) {
					g.snowCool = 1.8f + frand(g.seed) * 1.4f;
					g.swing    = 0.35f;
					const V from = add(g.at, v(sinf(g.yaw) * 20, 100, cosf(g.yaw) * 20));
					const float dist = sqrtf(d2), t = fminf(fmaxf(dist / 1500.0f, 0.45f), 2.0f); // time in the air
					const V to = v(p.position.x, p.position.y + 80, p.position.z); // at where he is, in an arc
					GnomeSnow sb;
					sb.at   = from;
					sb.vel  = v((to.x - from.x) / t, (to.y - from.y + 0.5f * 1800.0f * t * t) / t, (to.z - from.z) / t);
					sb.life = t + 1.5f;
					gnomeSnow.push_back(sb);
					sound(0x3867, g.at); // MSD_SE_OBJ_SWING1
				}
			} else if (g.chasing) {
				if (d2 > 75.0f * 75.0f) // the water slows him, but he keeps coming
					gingerStep(g, p.position.x, p.position.z, g.hurt > 0 ? 200.0f : 540.0f, g.hurt > 0 ? 3.0f : 7.0f, dt);
				else
					gingerStep(g, p.position.x, p.position.z, 0.0f, 8.0f, dt);
				// close: a swing at him (his right arm), once in a while
				// Not while he is down, or getting up: a hit gives every gingerbread man a rest longer
				// than Mario takes to get back on his feet (Allebale: they pummelled him to death)
				const bool down = (p.status & 0xFFFF0u) == 0x208B0u; // the knocked-down falls (0x208B0..0x208BF)
				if (d2 < 115.0f * 115.0f && fabsf(mdy) < 120 && g.cool <= 0 && gingerRest <= 0 && !down) {
					g.cool     = 5.0f;
					gingerRest = 4.0f;
					g.swing    = 0.35f;
					sound(0x3867, g.at); // MSD_SE_OBJ_SWING1
					if (g.kind == 1)
						gnomedRest = 0, gnomed(g.at); // gnomed
					if (canHurt && !p.invincible && g.kind == 1 && player().set_position) {
						// a gnome: picks him up over his head, then throws him (below)
						player().hurt(1);
						g.hold = 0.6f, g.cool = 6.0f, gingerRest = 5.0f;
					} else if (canHurt && !p.invincible) {
						// a point of health, then knocked back off his feet, away from him (the game's own
						// knocked-back fall, as a wall hit too hard gives), facing him
						player().hurt(1);
						if (player().set_status && player().set_yaw)
							player().set_yaw(atan2f(-mdx, -mdz) * 57.29578f);
						if (player().set_status)
							player().set_status(0x208B3, 0);
						if (player().set_forward_speed)
							player().set_forward_speed(-24.0f);
						SmsVec3 kb = p.velocity;
						kb.y = 32.0f;
						player().set_velocity(&kb);
						// knocked up and back, he came down on the gingerbread man's head: that counted as a stomp, and
						// every push killed the one who pushed (Allebale)
						g.thrown = 2.5f;
					}
				}
			} else if (g.wait > 0) {
				g.wait -= dt;
			} else {
				float dx = g.target.x - g.at.x, dz = g.target.z - g.at.z;
				if (dx * dx + dz * dz < 30 * 30) { // there: a pause, and somewhere else
					g.wait = 0.8f + frand(g.seed) * 2.5f;
					float a = frand(g.seed) * 2 * kPi, r = 150 + frand(g.seed) * 550;
					g.target = v(g.home.x + r * sinf(a), g.home.y, g.home.z + r * cosf(a));
				} else if (!gingerStep(g, g.target.x, g.target.z, 200.0f, 4.0f, dt)) {
					g.target = g.home; // a wall in the way: somewhere else
					g.wait   = 0.5f;
				}
			}
			const float before = g.phase;
				g.phase += dt * g.speed * 0.045f;
				if (g.speed > 1 && floorf(g.phase / kPi) != floorf(before / kPi)) // a foot down
					sound(0x2839, g.at); // MSD_SE_EN_HMKRI_WALK
				if (g.kind == 1)
					gnomePose(g, dt);
				if (show[i])
					drawGinger(g, g.speed);
			}
			gnomeSnowTick(p, dt, canHurt);
			drawPuddles();
	}
	// ==== the workshop's toys, alive: where a level puts invisible coins named "Toy soldier N", "Rocking horse N",
	// "Jack N" (Santa's Workshop). Soldiers stab Mario up close and shoot corks at him from afar; water makes them
	// dizzy; jumped on, they break into pieces. Rocking horses rock to and fro where they stand and hurt him if he
	// touches one. Jacks hop about on their springs, bending and leaping, and hurt him to touch; jumped on, they break.
	struct Bit { // a broken toy's piece, flying
		SmsMesh mesh;
		V at, vel, pivot;
		float yaw, spin, pitch, pspin, life;
	};
	struct Toy {
		int kind = 0; // 0 a soldier, 1 a rocking horse, 2 a jack
		V home, at, target;
		float yaw = 0, phase = 0, cool = 1, act = 0, dizzy = 0, gone = 0, vy = 0, crouch = 0, hiss = 0;
		int actKind = 0; // a soldier: 1 stabbing, 2 aiming; a jack: 1 crouching, 2 in the air
		unsigned seed = 1;
	};
	struct Cork {
		V at, vel;
		float life;
	};
	std::vector<Toy> toys;
	std::vector<Bit> bits;
	std::vector<Cork> corks;
	int toyLooks = 0;
	double toyClock = -1;
	SmsMesh tsHat = 0, tsHead = 0, tsBody = 0, tsLeg[2] = {}, tsArm[2] = {}, horseMesh = 0, jBox = 0, jSpring = 0, jHead = 0, corkMesh = 0;
	static void corkBuild(Mesh& m) { m.cylinder(v(0, 0, -10), v(0, 0, 10), 6, 7, Rgb{196, 150, 100}, 8); }
	float groundBelow(V at, float up = 150)
	{
		SmsGround gr;
		memset(&gr, 0, sizeof gr);
		gr.size = sizeof gr;
		SmsVec3 probe = {at.x, at.y + up, at.z};
		if (game().ground && game().ground(&probe, &gr) && gr.floor > -1e5f)
			return gr.floor;
		return at.y;
	}
	// hurt and knocked back away from `from` (the game's knocked-back fall), as the gingerbread men do
	double toyHitAt = -100; // (no second blow while he is still down, or getting up: Allebale)
	void toyHit(const SmsPlayer& p, V from)
	{
		if (p.invincible || !player().hurt || (now - toyHitAt >= 0 && now - toyHitAt < 3.0) || (p.status & 0xFFFF0u) == 0x208B0u || (p.status & 0xFFFF0u) == 0x20460u)
			return;
		toyHitAt = now;
		const float dx = p.position.x - from.x, dz = p.position.z - from.z;
		player().hurt(1);
		if (player().set_yaw)
			player().set_yaw(atan2f(-dx, -dz) * 57.29578f);
		if (player().set_status)
			player().set_status(0x208B3, 0);
		if (player().set_forward_speed)
			player().set_forward_speed(-26.0f);
		SmsVec3 kb = p.velocity;
		kb.y = 30.0f;
		if (knockAlong) // (on a belt: none of his own sideways speed kept either)
			kb.x = kb.z = 0;
		player().set_velocity(&kb);
	}
	bool knockAlong = false;
	// hurt by something on a belt: knocked back along the belt (away from it), never sideways over the belt's rail and
	// down to the floor below (Allebale fell off the raised belts so)
	void beltHit(const SmsPlayer& p, V from, V along)
	{
		const float h = sqrtf(along.x * along.x + along.z * along.z);
		if (h < 0.01f)
			return toyHit(p, from);
		const V d = v(along.x / h, 0, along.z / h), me = v(p.position.x, p.position.y, p.position.z);
		const float sg = (me.x - from.x) * d.x + (me.z - from.z) * d.z >= 0 ? 1.0f : -1.0f;
		knockAlong = true, toyHit(p, sub(me, mul(d, sg * 100))), knockAlong = false;
	}
	// FLUDD's flying spray passing through a toy (each drop used up on it)
	bool toySprayed(V at, float r, float y0, float y1)
	{
		const SmsWaterApi* wa = SMS_API_HAS(&api(), water) ? api().water : nullptr;
		bool hit = false;
		if (!wa || !wa->count || !wa->get)
			return false;
		const int nd = wa->count();
		for (int k = 0; k < nd; k++) {
			SmsWaterDrop wd;
			memset(&wd, 0, sizeof wd);
			wd.size = sizeof wd;
			if (!wa->get(k, &wd) || wd.landed || wd.tag != 0)
				continue;
			const float dx = wd.position.x - at.x, dz = wd.position.z - at.z, dy = wd.position.y - at.y;
			const float sp2 = wd.velocity.x * wd.velocity.x + wd.velocity.y * wd.velocity.y + wd.velocity.z * wd.velocity.z;
			if (sp2 > 64.0f && dx * dx + dz * dz < r * r && dy > y0 && dy < y1) {
				hit = true, wd.alive = 0;
				if (wa->set)
					wa->set(k, &wd);
			}
		}
		return hit;
	}
	void breakToy(Toy& t)
	{
		t.gone = setting("enemies_once", 1) ? 1e9f : 30.0f;
		std::vector<std::pair<SmsMesh, V> > parts;
		if (t.kind == 0) {
			parts.push_back(std::make_pair(tsHat, v(0, 200, 0))), parts.push_back(std::make_pair(tsHead, v(0, 140, 0)));
			parts.push_back(std::make_pair(tsBody, v(0, 90, 0)));
			for (int s = 0; s < 2; s++)
				parts.push_back(std::make_pair(tsLeg[s], v(s ? 9 : -9, 30, 0))), parts.push_back(std::make_pair(tsArm[s], v(s ? 28 : -28, 95, 10)));
		} else if (t.kind == 1)
			parts.push_back(std::make_pair(horseMesh, v(0, 120, 0)));
		else {
			parts.push_back(std::make_pair(jHead, v(0, 50, 0))), parts.push_back(std::make_pair(jSpring, v(0, 50, 0))), parts.push_back(std::make_pair(jBox, v(0, 60, 0)));
		}
		const float base = t.kind == 2 ? t.at.y : t.at.y;
		for (size_t i = 0; i < parts.size(); i++) {
			Bit b;
			b.mesh = parts[i].first, b.pivot = parts[i].second;
			const float a = frand(t.seed) * 2 * kPi;
			b.at  = v(t.at.x, base, t.at.z);
			b.vel = v(sinf(a) * (200 + frand(t.seed) * 300), 500 + frand(t.seed) * 500, cosf(a) * (200 + frand(t.seed) * 300));
			b.yaw = t.yaw, b.spin = (frand(t.seed) - 0.5f) * 12, b.pitch = 0, b.pspin = (frand(t.seed) - 0.5f) * 14, b.life = 2.2f;
			bits.push_back(b);
		}
		addPuff(add(t.at, v(0, 100, 0)), 60);
		sound(0x2803, t.at); // MSD_SE_EN_COMMON_DEAD
	}
	void toysTick(const SmsPlayer& p)
	{
		const double now2 = now;
		float dt = toyClock < 0 ? 0.0f : (float)(now2 - toyClock);
		toyClock = now2;
		if (dt > 0.1f)
			dt = 0.1f;
		if (beltRide > 0) // Mario on a conveyor belt: the enemies stand still (Allebale, Dec 19: the fps there)
			dt = 0;
		if (toys.empty() && toyLooks < 8 && game().find_object && game().object_position) {
			toyLooks++;
			const char* const kNames[3] = {"Toy soldier %d", "Rocking horse %d", "Jack %d"};
			for (int kind = 0; kind < 3; kind++)
				for (int i = 1; i <= 40; i++) {
					char name[32];
					snprintf(name, sizeof name, kNames[kind], i);
					SmsObject o = game().find_object(name);
					SmsVec3 at;
					if (!o || !game().object_position(o, &at))
						continue;
					Toy t;
					t.kind = kind, t.home = t.at = t.target = v(at.x, at.y, at.z), t.seed = 7919u * (unsigned)(i + kind * 50);
					t.yaw = 0, t.phase = frand(t.seed) * 6, t.cool = 1 + frand(t.seed) * 2;
					t.yaw = objectYaw(t.home) * kPi / 180;
					toys.push_back(t);
				}
			if (!toys.empty()) {
				toyLooks = 99, info("%d toys alive here", (int)toys.size());
				if (!tsHat) {
					tsHat = make(soldierHat), tsHead = make(soldierHead), tsBody = make(soldierBody), tsLeg[0] = make(soldierLegL), tsLeg[1] = make(soldierLegR);
					tsArm[0] = make(soldierArmL), tsArm[1] = make(soldierArmR), horseMesh = make(rockingHorse), jBox = make(jackBox), jSpring = make(jackSpring);
					jHead = make(jackHead), corkMesh = make(corkBuild);
				}
			}
		}
		if (toys.empty() && bits.empty())
			return;
		const bool canHurt = SMS_API_HAS(&api(), player) && player().size >= offsetof(SmsPlayerApi, hurt) + sizeof(void*) && player().hurt;
		const bool down = (p.status & 0xFFFF0u) == 0x208B0u;
		float m[3][4];
		for (size_t i = 0; i < toys.size(); i++) {
			Toy& t = toys[i];
			if (t.gone > 0) {
				t.gone -= dt;
				if (t.gone <= 0)
					t.at = t.target = t.home, t.dizzy = 0, t.actKind = 0, t.vy = 0;
				continue;
			}
			const float dx = p.position.x - t.at.x, dz = p.position.z - t.at.z, dy = p.position.y - t.at.y, d2 = dx * dx + dz * dz, d = sqrtf(d2);
			t.cool -= dt, t.phase += dt, t.hiss -= dt;
			{ // FLUDD Weapons on it: in pieces
				const WeaponHits::Taken w = t.kind == 0   ? shotAt(3, i, t.at, 45, 10, 240, dt)
				                            : t.kind == 1 ? shotAt(3, i, t.at, 110, 0, 330, dt, 2)
				                                          : shotAt(3, i, t.at, 75, 0, 300, dt);
				if (w.defeated) {
					breakToy(t);
					sound(0x2803, t.at); // MSD_SE_EN_COMMON_DEAD
					addPuff(add(t.at, v(0, 100, 0)), 60);
					continue;
				}
				if (w.hit && t.kind != 1 && t.actKind != 2)
					t.dizzy = 1.5f, t.actKind = 0;
			}
			if (t.kind == 0) { // ---- a toy soldier
				if (toySprayed(t.at, 50, 20, 240)) {
					if (t.dizzy <= 0)
						sound(0x291E, t.at);
					t.dizzy = 3.0f, t.actKind = 0;
				}
				// jumped on: in pieces, Mario bounced up
				if (d2 < 70 * 70 && dy > 150 && dy < 300 && p.velocity.y < 0 && !down) {
					breakToy(t);
					SmsVec3 up = p.velocity;
					up.y = 30;
					player().set_velocity(&up);
					continue;
				}
				float legA = 0, armA = 0, roll = 0, thrust = 0;
				if (t.dizzy > 0) { // dizzy: spinning slowly where he stands, tottering
					t.dizzy -= dt;
					t.yaw += dt * 4.0f;
					roll = 0.25f * sinf(t.phase * 7);
				} else {
					if (d < 2600 && fabsf(dy) < 700) { // turned to Mario
						float want = atan2f(dx, dz) - t.yaw;
						while (want > kPi) want -= 2 * kPi;
						while (want < -kPi) want += 2 * kPi;
						t.yaw += want * fminf(dt * 5, 1);
					}
					legA = 0.45f * sinf(t.phase * 6); // marching on the spot
					if (t.actKind == 1) { // the stab: the rifle thrust forward, then back
						t.act += dt;
						thrust = sinf(fminf(t.act / 0.35f, 1.0f) * kPi) * 60;
						if (t.act > 0.15f && t.act < 0.3f && canHurt && d < 260 && fabsf(dy) < 160 && !down)
							toyHit(p, t.at), t.act = 0.3f;
						if (t.act > 0.5f)
							t.actKind = 0, t.cool = 1.8f;
					} else if (t.actKind == 2) { // aiming, then the shot: a cork at where Mario is
						t.act += dt;
						armA = -0.25f * fminf(t.act / 0.3f, 1.0f);
						if (t.act > 0.7f) {
							const V from = add(t.at, v(sinf(t.yaw) * 130 + cosf(t.yaw) * 20, 100, cosf(t.yaw) * 130 - sinf(t.yaw) * 20));
							const V to = v(p.position.x, p.position.y + 80, p.position.z), dir = norm(sub(to, from));
							Cork c;
							c.at = from, c.vel = mul(dir, 1700), c.life = 2.5f;
							if (corks.size() < 32)
								corks.push_back(c);
							sound(0x3867, t.at); // MSD_SE_OBJ_SWING1 (a pop)
							addPuff(from, 18);
							t.actKind = 0, t.cool = 7.0f + frand(t.seed) * 3; // (seldom: they shot too often, Allebale)
						}
					} else if (t.cool <= 0 && canHurt && fabsf(dy) < 300 && d < 300)
						t.actKind = 1, t.act = 0, sound(0x3867, t.at);
					else if (t.cool <= 0 && canHurt && fabsf(dy) < 700 && d < 2400)
						t.actKind = 2, t.act = 0;
				}
				if (!tooFar(t.at.x, t.at.z)) {
					toyFrame(m, t.at, t.yaw, 0, v(0, 0, 0), roll), draw(tsBody, m), draw(tsHead, m), draw(tsHat, m);
					toyFrame(m, t.at, t.yaw, legA, v(0, 50, 0), roll), draw(tsLeg[0], m);
					toyFrame(m, t.at, t.yaw, -legA, v(0, 50, 0), roll), draw(tsLeg[1], m);
					toyFrame(m, t.at, t.yaw, -legA * 0.6f, v(0, 112, 0), roll), draw(tsArm[0], m);
					toyFrame(m, add(t.at, v(sinf(t.yaw) * thrust, 0, cosf(t.yaw) * thrust)), t.yaw, armA, v(27, 112, 0), roll), draw(tsArm[1], m);
				}
			} else if (t.kind == 1) { // ---- a rocking horse: rocking, sliding a little to and fro, where it stands
				const float rock = 0.32f * sinf(t.phase * 2.6f), slide = 70 * sinf(t.phase * 1.3f);
				t.at = add(t.home, v(sinf(t.yaw) * slide, 0, cosf(t.yaw) * slide));
				// touching it: in its own frame, within its body and rockers
				const float lx = cosf(t.yaw) * (p.position.x - t.at.x) - sinf(t.yaw) * (p.position.z - t.at.z);
				const float lz = sinf(t.yaw) * (p.position.x - t.at.x) + cosf(t.yaw) * (p.position.z - t.at.z);
				if (canHurt && fabsf(lx) < 90 && lz > -200 && lz < 230 && dy > -150 && dy < 320 && !down)
					toyHit(p, t.at);
				if (!tooFar(t.at.x, t.at.z))
					toyFrame(m, t.at, t.yaw, rock, v(0, 14, 0)), draw(horseMesh, m);
			} else { // ---- a jack-in-the-box, hopping about on its spring
				if (toySprayed(t.at, 80, 0, 320) && t.actKind != 2)
					t.dizzy = 2.5f, t.actKind = 0;
				const float headY = 130 + 100 * (1 - t.crouch * 0.6f);
				if (d2 < 85 * 85 && dy > headY - 20 && dy < headY + 160 && p.velocity.y < 0 && !down) {
					breakToy(t);
					SmsVec3 up = p.velocity;
					up.y = 32;
					player().set_velocity(&up);
					continue;
				}
				if (canHurt && d2 < 110 * 110 && dy > -150 && dy < headY + 60 && !down)
					toyHit(p, t.at);
				if (t.dizzy > 0) {
					t.dizzy -= dt, t.crouch = 0.3f + 0.2f * sinf(t.phase * 12);
				} else if (t.actKind == 0) { // a pause, then a crouch
					t.crouch = fmaxf(0, t.crouch - dt * 3);
					if (t.cool <= 0)
						t.actKind = 1, t.act = 0;
				} else if (t.actKind == 1) { // bending down on the spring
					t.act += dt, t.crouch = fminf(1, t.act / 0.45f);
					if (t.act > 0.5f) { // and up: towards Mario when he is near, otherwise somewhere near home
						if (d < 1600 && fabsf(dy) < 500)
							t.target = v(p.position.x, t.home.y, p.position.z);
						else {
							const float a = frand(t.seed) * 2 * kPi, r = 100 + frand(t.seed) * 450;
							t.target = v(t.home.x + r * sinf(a), t.home.y, t.home.z + r * cosf(a));
						}
						t.actKind = 2, t.vy = 1000, t.crouch = 0, sound(0x3867, t.at);
					}
				} else { // in the air
					const float tx = t.target.x - t.at.x, tz = t.target.z - t.at.z, tl = sqrtf(tx * tx + tz * tz);
					if (tl > 10) {
						const float step = fminf(tl, 420 * dt);
						SmsVec3 want = {t.at.x + tx / tl * step, t.at.y + 80, t.at.z + tz / tl * step}, out = want;
						if (game().out_of_walls)
							game().out_of_walls(&want, 80.0f, &out, nullptr);
						t.at.x = out.x, t.at.z = out.z;
						t.yaw = atan2f(tx, tz);
					}
					t.vy -= 2600 * dt, t.at.y += t.vy * dt;
					const float g = groundBelow(t.at, 200);
					if (t.vy < 0 && t.at.y <= g)
						t.at.y = g, t.vy = 0, t.actKind = 0, t.crouch = 0.8f, t.cool = 0.4f + frand(t.seed) * 0.8f, sound(0x2839, t.at);
				}
				if (!tooFar(t.at.x, t.at.z)) {
					const float sq = 1 - 0.55f * t.crouch + (t.actKind == 2 ? 0.25f : 0), tilt = t.dizzy > 0 ? 0.3f * sinf(t.phase * 9) : 0;
					toyFrame(m, t.at, t.yaw), draw(jBox, m);
					toyFrame(m, add(t.at, v(0, 120, 0)), t.yaw, 0, v(0, 0, 0), tilt, v(1, sq, 1)), draw(jSpring, m);
					toyFrame(m, add(t.at, v(0, 120 + 100 * sq, 0)), t.yaw, 0, v(0, 0, 0), tilt * 1.5f), draw(jHead, m);
				}
			}
		}
		// the corks flying: a point of health if one hits him; gone into walls and floors
		for (size_t i = 0; i < corks.size();) {
			Cork& c = corks[i];
			c.life -= dt;
			const V next = add(c.at, mul(c.vel, dt));
			bool gone = c.life <= 0;
			SmsVec3 want = {next.x, next.y, next.z}, out = want;
			if (!gone && game().out_of_walls && game().out_of_walls(&want, 12.0f, &out, nullptr) && (fabsf(out.x - want.x) > 1 || fabsf(out.z - want.z) > 1))
				gone = true;
			if (!gone && groundBelow(next, 20) > next.y)
				gone = true;
			const float hx = p.position.x - next.x, hz = p.position.z - next.z, hy = p.position.y + 80 - next.y;
			if (!gone && hx * hx + hz * hz < 60 * 60 && fabsf(hy) < 90) {
				if (canHurt && !down)
					toyHit(p, c.at);
				gone = true;
			}
			if (gone) {
				addPuff(c.at, 14);
				corks[i] = corks.back(), corks.pop_back();
				continue;
			}
			c.at = next;
			toyFrame(m, c.at, atan2f(c.vel.x, c.vel.z)), draw(corkMesh, m);
			i++;
		}
		// broken pieces: flying, spinning, bouncing, then gone
		for (size_t i = 0; i < bits.size();) {
			Bit& b = bits[i];
			b.life -= dt;
			if (b.life <= 0) {
				bits[i] = bits.back(), bits.pop_back();
				continue;
			}
			b.vel.y -= 2200 * dt;
			b.at = add(b.at, mul(b.vel, dt));
			const float g = groundBelow(b.at, 100);
			if (b.at.y < g)
				b.at.y = g, b.vel = v(b.vel.x * 0.6f, -b.vel.y * 0.35f, b.vel.z * 0.6f), b.spin *= 0.6f, b.pspin *= 0.6f;
			b.yaw += b.spin * dt, b.pitch += b.pspin * dt;
			toyFrame(m, sub(b.at, b.pivot), b.yaw, b.pitch, b.pivot), draw(b.mesh, m);
			i++;
		}
	}

	// ==== the cave trolls: where a level puts invisible coins named "Cave troll N" (Christmas Mountain's Ice Cave). They
	// lumber about their place, come at Mario when they see him and bring the club down on him. Jumped on, one is stunned;
	// the third time he falls to pieces. Water freezes him by and by: frozen through, one jump shatters him.
	struct Troll {
		V home, at, target;
		float yaw = 0, phase = 0, gait = 0, act = 0, cool = 1, wait = 0, stun = 0, soak = 0, frozen = 0, dry = 0, hiss = 0, gone = 0, vy = 0, seen = 0;
		int actKind = 0; // 1 the club going up and down, 2 roaring
		int hits   = 0;
		bool chasing = false, struck = false;
		unsigned seed = 1;
	};
	std::vector<Troll> trolls;
	int trollLooks = 0;
	double trollClock = -1;
	SmsMesh trBody = 0, trHead = 0, trLeg[2] = {}, trArm[2] = {}, trIce = 0;
	static void trollIceBlock(Mesh& m) // the ice round a frozen one: a rough block (drawn see-through as frost: its edges)
	{
		for (int k = 0; k < 9; k++) {
			const float a = 2 * kPi * k / 9, r = 84 + 12 * (k % 2);
			trollSpike(m, v(sinf(a) * r, -4, cosf(a) * r), v(sinf(a) * 14, 120 + 60.0f * ((k * 5) % 3), cosf(a) * 14), 34);
		}
	}
	void breakTroll(Troll& t)
	{
		t.gone = setting("enemies_once", 1) ? 1e9f : 60.0f;
		const SmsMesh parts[6] = {trBody, trHead, trLeg[0], trLeg[1], trArm[0], trArm[1]};
		const V pivots[6]      = {v(0, 160, 0), kTrollNeck, kTrollHipL, kTrollHipR, kTrollArmL, kTrollArmR};
		for (int i = 0; i < 6; i++) {
			Bit b;
			b.mesh = parts[i], b.pivot = pivots[i];
			const float a = frand(t.seed) * 2 * kPi, out = 160 + frand(t.seed) * 260;
			b.at  = add(t.at, v(0, 60, 0));
			b.vel = v(sinf(a) * out, 450 + frand(t.seed) * 400, cosf(a) * out);
			b.yaw = t.yaw, b.spin = (frand(t.seed) - 0.5f) * 8, b.pitch = 0, b.pspin = (frand(t.seed) - 0.5f) * 10, b.life = 2.2f;
			bits.push_back(b);
		}
		for (int i = 0; i < 4; i++)
			addPuff(add(t.at, v((frand(t.seed) - 0.5f) * 140, 60 + i * 60.0f, (frand(t.seed) - 0.5f) * 140)), 90);
		sound(0x2803, t.at), sound(0x280B, t.at); // MSD_SE_EN_COMMON_DEAD, MSD_SE_EN_PAKKUN_DOWN_VO
		dropCoin(t.at);
	}
	// a step to a place, kept out of walls and off edges and steep rises; false when it can't go on
	bool trollStep(Troll& t, V to, float speed, float turn, float dt)
	{
		float dy = atan2f(to.x - t.at.x, to.z - t.at.z) - t.yaw;
		while (dy > kPi) dy -= 2 * kPi;
		while (dy < -kPi) dy += 2 * kPi;
		t.yaw += dy * fminf(dt * turn, 1);
		if (fabsf(dy) > 0.9f)
			speed *= 0.25f;
		SmsVec3 want = {t.at.x + sinf(t.yaw) * speed * dt, t.at.y + 80, t.at.z + cosf(t.yaw) * speed * dt}, out = want;
		if (game().out_of_walls)
			game().out_of_walls(&want, 85.0f, &out, nullptr);
		SmsGround gr;
		memset(&gr, 0, sizeof gr);
		gr.size = sizeof gr;
		SmsVec3 edge = {out.x + sinf(t.yaw) * 130, t.at.y + 120, out.z + cosf(t.yaw) * 130};
		if (game().ground && (!game().ground(&edge, &gr) || fabsf(gr.floor - t.at.y) > 110))
			return false;
		const float mx = out.x - t.at.x, mz = out.z - t.at.z, moved = sqrtf(mx * mx + mz * mz);
		t.at.x = out.x, t.at.z = out.z;
		const float g = groundBelow(t.at, 110);
		if (fabsf(g - t.at.y) < 120)
			t.at.y += (g - t.at.y) * fminf(dt * 14, 1);
		t.gait += dt * 5; // (eased down again in the tick)
		const float before = t.phase;
		t.phase += moved * 0.0135f;
		if (floorf(t.phase / kPi) != floorf(before / kPi)) // a heavy foot down
			sound(0x2839, t.at), addPuff(add(t.at, v(cosf(t.yaw) * 36, 6, -sinf(t.yaw) * 36)), 22);
		return moved > speed * dt * 0.3f;
	}
	void trollsTick(const SmsPlayer& p)
	{
		float dt = trollClock < 0 ? 0.0f : (float)(now - trollClock);
		trollClock = now;
		if (dt > 0.1f)
			dt = 0.1f;
		if (trolls.empty() && trollLooks < 8 && game().find_object && game().object_position) {
			trollLooks++;
			for (int i = 1; i <= 24; i++) {
				char name[24];
				snprintf(name, sizeof name, "Cave troll %d", i);
				SmsObject o = game().find_object(name);
				SmsVec3 at;
				if (!o || !game().object_position(o, &at))
					continue;
				Troll t;
				t.home = v(at.x, at.y, at.z), t.home.y = groundBelow(t.home), t.at = t.target = t.home, t.seed = 5231u * (unsigned)(i + 3);
				t.yaw = objectYaw(v(at.x, at.y, at.z)) * kPi / 180, t.wait = frand(t.seed) * 2, t.phase = frand(t.seed) * 3;
				trolls.push_back(t);
			}
			if (!trolls.empty()) {
				trollLooks = 99, info("%d cave trolls here", (int)trolls.size());
				if (!trBody) {
					void (*const kBuild[7])(Mesh&) = {trollBody, trollHead, trollLegL, trollLegR, trollArmL, trollArmR, trollIceBlock};
					SmsMesh* const kInto[7]         = {&trBody, &trHead, &trLeg[0], &trLeg[1], &trArm[0], &trArm[1], &trIce};
					for (int k = 0; k < 7; k++) {
						Mesh mm;
						kBuild[k](mm);
						*kInto[k] = makeSmooth(mm);
					}
				}
			}
		}
		if (trolls.empty())
			return;
		const bool canHurt = SMS_API_HAS(&api(), player) && player().size >= offsetof(SmsPlayerApi, hurt) + sizeof(void*) && player().hurt;
		const bool down = (p.status & 0xFFFF0u) == 0x208B0u;
		float m[3][4];
		for (size_t i = 0; i < trolls.size(); i++) {
			Troll& t = trolls[i];
			if (t.gone > 0) {
				t.gone -= dt;
				if (t.gone <= 0)
					t.at = t.target = t.home, t.hits = 0, t.stun = t.soak = t.frozen = 0, t.actKind = 0, t.chasing = false;
				continue;
			}
			const float dx = p.position.x - t.at.x, dz = p.position.z - t.at.z, dy = p.position.y - t.at.y, d = sqrtf(dx * dx + dz * dz);
			t.cool -= dt, t.hiss -= dt, t.dry -= dt, t.seen += dt;
			t.gait = fmaxf(0, fminf(1, t.gait) - dt * 2.5f);
			{ // FLUDD Weapons on him: he takes three times a gingerbread man's
				const WeaponHits::Taken w = shotAt(8, i, t.at, 95, 0, 300, dt, 3);
				if (w.defeated) {
					breakTroll(t);
					continue;
				}
				if (w.hit)
					t.chasing = true;
			}
			if (toySprayed(t.at, 100, 10, 300) && t.frozen <= 0) { // water: ice growing on him, slower and slower
				t.soak += dt * 2, t.dry = 3, t.chasing = true;
				if (t.hiss <= 0)
					sound(0x291E, t.at), t.hiss = 0.35f;
				if (t.soak >= 4)
					t.frozen = 6, t.soak = 4, t.actKind = 0, sound(0x3867, t.at), addPuff(add(t.at, v(0, 120, 0)), 110);
			}
			if (t.dry <= 0 && t.frozen <= 0 && t.soak > 0)
				t.soak = fmaxf(0, t.soak - dt * 0.5f);
			// jumped on
			if (d < 105 && dy > 190 && dy < 345 && p.velocity.y < 0 && !down) {
				t.hits += t.frozen > 0 ? 3 : 1;
				SmsVec3 up = p.velocity;
				up.y = 34;
				player().set_velocity(&up);
				if (t.hits >= 3) {
					breakTroll(t);
					continue;
				}
				t.stun = 1.6f, t.actKind = 0, t.chasing = true, t.cool = 1.0f;
				sound(0x280A, t.at), addPuff(add(t.at, v(0, 280, 0)), 60); // MSD_SE_EN_PAKKUN_DAMAGE_VO
			}
			const float slow = 1 - 0.75f * fminf(t.soak / 4, 1);
			float armR = 0, armL = 0, bend = 0, roll = 0, squash = 0, headYaw = 0;
			if (t.frozen > 0) {
				t.frozen -= dt;
				if (t.frozen < 1.2f)
					roll = 0.03f * sinf(t.seen * 60); // shaking loose
				if (t.frozen <= 0)
					t.soak = 0, addPuff(add(t.at, v(0, 120, 0)), 90), sound(0x2808, t.at);
			} else if (t.stun > 0) {
				t.stun -= dt;
				squash = 0.22f * fmaxf(0, (t.stun - 1.2f) / 0.4f), roll = 0.12f * sinf(t.seen * 9), bend = 0.25f;
			} else if (t.actKind == 1) { // the club: up (time to get away), down, and slowly back
				t.act += dt * slow;
				const float a = t.act;
				if (a < 0.75f) {
					const float k = a / 0.75f, e = k * k * (3 - 2 * k);
					armR = -2.5f * e, bend = -0.18f * e, armL = -0.5f * e;
					float w = atan2f(dx, dz) - t.yaw;
					while (w > kPi) w -= 2 * kPi;
					while (w < -kPi) w += 2 * kPi;
					t.yaw += w * fminf(dt * 2.5f, 1);
				} else if (a < 0.90f) {
					const float k = (a - 0.75f) / 0.15f;
					armR = -2.5f + 2.95f * k, bend = -0.18f + 0.58f * k, armL = -0.5f + 0.9f * k;
				} else
					armR = 0.45f * (1 - fminf(1, fmaxf(0, a - 1.4f) / 0.6f)), bend = 0.40f * (1 - fminf(1, fmaxf(0, a - 1.4f) / 0.6f)), armL = 0.4f * (1 - fminf(1, fmaxf(0, a - 1.4f) / 0.6f));
				if (a >= 0.88f && !t.struck) {
					t.struck = true;
					const V hit = add(t.at, v(sinf(t.yaw) * 215 + cosf(t.yaw) * 70, 0, cosf(t.yaw) * 215 - sinf(t.yaw) * 70));
					sound(0x2857, hit); // MSD_SE_EN_BOMBHEI_LAND: a thud
					for (int k = 0; k < 8; k++)
						addPuff(add(hit, v(sinf(k * 0.785f) * 70, 12, cosf(k * 0.785f) * 70)), 46);
					const float hx = p.position.x - hit.x, hz = p.position.z - hit.z;
					if (canHurt && !down && hx * hx + hz * hz < 165 * 165 && fabsf(p.position.y - hit.y) < 130)
						toyHit(p, t.at);
				}
				if (a > 2.0f)
					t.actKind = 0, t.cool = 1.2f + frand(t.seed);
			} else if (t.actKind == 2) { // seen Mario: a roar, arms out
				t.act += dt;
				const float k = sinf(fminf(t.act / 0.9f, 1) * kPi);
				armR = -0.9f * k, armL = -0.9f * k, bend = -0.22f * k, roll = 0.02f * sinf(t.act * 50) * k;
				if (t.act > 0.9f)
					t.actKind = 0;
			} else {
				const float hx = t.at.x - t.home.x, hz = t.at.z - t.home.z, home = sqrtf(hx * hx + hz * hz);
				if (!t.chasing && canHurt && d < 1500 && fabsf(dy) < 350)
					t.chasing = true, t.actKind = 2, t.act = 0, sound(0x2808, t.at); // MSD_SE_EN_PAKKUN_SHOOT_VO
				if (t.chasing && (d > 2400 || fabsf(dy) > 700 || home > 2200))
					t.chasing = false, t.target = t.home, t.wait = 0;
				if (t.chasing) {
					if (d < 290 && fabsf(dy) < 160 && t.cool <= 0 && !down)
						t.actKind = 1, t.act = 0, t.struck = false, sound(0x3867, t.at);
					else if (d > 190)
						trollStep(t, v(p.position.x, p.position.y, p.position.z), 300 * slow, 3.2f, dt);
				} else if (t.wait > 0)
					t.wait -= dt, headYaw = 0.5f * sinf(t.seen * 0.8f);
				else if (fabsf(t.target.x - t.at.x) + fabsf(t.target.z - t.at.z) < 60 || !trollStep(t, t.target, 130 * slow, 2.0f, dt)) {
					const float a = frand(t.seed) * 2 * kPi, r = 120 + frand(t.seed) * 380;
					t.target = v(t.home.x + r * sinf(a), t.home.y, t.home.z + r * cosf(a)), t.wait = 1 + frand(t.seed) * 3;
				}
			}
			if (tooFar(t.at.x, t.at.z) || unseen(t.at.x, t.at.y + 150, t.at.z)) // (one look for all of him)
				continue;
			const bool still = t.frozen > 0;
			const float walk = still ? 0 : t.gait * sinf(t.phase), breath = still ? 0 : 0.012f * sinf(t.seen * 2), sway = still ? 0 : 0.06f * t.gait * cosf(t.phase);
			const V up = v(1 + 0.4f * squash, 1 - squash + breath, 1 + 0.4f * squash);
			float f[6][3][4];
			trollPose(f, t.at, still ? 0 : 6 * t.gait * fabsf(cosf(t.phase)), t.yaw, bend, roll, sway, walk, armL, armR, headYaw, up);
			const SmsMesh parts[6] = {trBody, trHead, trLeg[0], trLeg[1], trArm[0], trArm[1]};
			for (int k = 0; k < 6; k++)
				drawRaw(parts[k], f[k]);
			if (t.soak > 0.4f) { // the ice on him, growing up from his feet
				const float k = fminf(t.soak / 4, 1);
				toyFrame(m, t.at, t.yaw, 0, v(0, 0, 0), roll, v(0.75f + 0.25f * k, k, 0.75f + 0.25f * k)), drawRaw(trIce, m);
			}
		}
	}

	// ==== conveyor belts: where a level puts invisible coins named "Belt N" (its start) and "Belt N end" (its end),
	// the belt's top drawn there, its slats running from the start to the end; Mario standing on it is carried along
	struct Belt {
		V a, b;
	};
	std::vector<Belt> belts;
	int beltLooks = 0;
	double beltClock = -1;
	static const int kPhases = 16;
	std::vector<SmsMesh> slatMesh; // each belt's slats at each of kPhases places (made when first seen)
	float beltRide = 0;              // Mario on a belt (and a moment after): enemies stand still
	void dropSlats()
	{
		for (size_t i = 0; i < slatMesh.size(); i++)
			if (slatMesh[i] && slatMesh[i] != (SmsMesh)-1 && SMS_API_HAS(&api(), models) && api().models->destroy)
				api().models->destroy(handle(), slatMesh[i]);
		slatMesh.clear();
	}
	// a model drawn where the caller has already found it in sight (one look for a machine or an item's many parts)
	void drawRaw(SmsMesh mesh, const float m[3][4])
	{
		if (mesh)
			api().models->draw(mesh, SMS_FRAME_WORLD, 0, m);
	}
	void beltsTick(const SmsPlayer& p)
	{
		float dt = beltClock < 0 ? 0.0f : (float)(now - beltClock);
		beltClock = now;
		if (dt > 0.1f)
			dt = 0.1f;
		if (belts.empty() && beltLooks < 8 && game().find_object && game().object_position) {
			beltLooks++;
			for (int i = 1; i <= 40; i++) {
				char n0[24], n1[28];
				snprintf(n0, sizeof n0, "Belt %d", i), snprintf(n1, sizeof n1, "Belt %d end", i);
				SmsObject o0 = game().find_object(n0), o1 = game().find_object(n1);
				SmsVec3 a, b;
				if (o0 && o1 && game().object_position(o0, &a) && game().object_position(o1, &b)) {
					Belt bt;
					bt.a = v(a.x, a.y, a.z), bt.b = v(b.x, b.y, b.z);
					belts.push_back(bt);
				}
			}
			if (!belts.empty())
				beltLooks = 99, linkBelts(), info("%d conveyor belts here", (int)belts.size());
		}
		if (belts.empty())
			return;
		const float kHalf = 590, kSpeed = 650, kGap = 70; // half its width; how fast it runs; slat to slat
		static std::vector<SmsCorner> c;
		c.clear();
		bool carried = false;
		const V mario = v(p.position.x, p.position.y, p.position.z);
		auto carry = [&](V dir) {
			SmsVec3 to = {p.position.x + dir.x * kSpeed * dt, p.position.y + (dir.y > 0 ? dir.y * kSpeed * dt + 2.0f : 0.0f), p.position.z + dir.z * kSpeed * dt}; // (down a slope: along, the game settling him onto it; pushed down he fell through, Allebale)
			player().set_position(&to);
			carried = true;
		};
		// a slat between two places along the middle (each with the way it runs there), across the belt's width
		auto slat = [&](V a, V da, V b, V db) {
			const V sa = norm(cross(v(0, 1, 0), da)), sb = norm(cross(v(0, 1, 0), db)), up = norm(cross(da, sa));
			a = add(a, mul(up, 3)), b = add(b, mul(up, 3));
			const V q[4] = {sub(a, mul(sa, kHalf)), add(a, mul(sa, kHalf)), add(b, mul(sb, kHalf)), sub(b, mul(sb, kHalf))};
			const uint8_t sh = (uint8_t)(70 + 20 * up.y);
			SmsCorner k;
			k.r = (uint8_t)(sh + 40), k.g = (uint8_t)(sh * 0.55f), k.b = (uint8_t)(sh * 0.45f), k.a = 255;
			const int ord[12] = {0, 2, 1, 0, 3, 2, 0, 1, 2, 0, 2, 3}; // (both sides)
			for (int j = 0; j < 12; j++)
				k.x = q[ord[j]].x, k.y = q[ord[j]].y, k.z = q[ord[j]].z, c.push_back(k);
		};
		const float off = fmodf((float)now * kSpeed, kGap);
		for (size_t i = 0; i < belts.size(); i++) {
			const Belt& bt = belts[i];
			const V ab = sub(bt.b, bt.a);
			const float len = sqrtf(dot(ab, ab)), h = sqrtf(ab.x * ab.x + ab.z * ab.z);
			if (len < 1)
				continue;
			// its straight part (short of a turn at either end), the turn after it its own
			const float s0 = i < beltTurnIn.size() && beltTurnIn[i] ? kTurn * len / h : 0, s1 = i < beltTurnOut.size() && beltTurnOut[i] ? len - kTurn * len / h : len;
			const V dir = mul(ab, 1 / len), side = norm(cross(v(0, 1, 0), dir));
			// carrying him: standing on it, within it
			if (!carried && p.on_ground && player().set_position) {
				const V rel = sub(mario, bt.a);
				const float along = dot(rel, dir), across = dot(rel, side);
				if (along > s0 && along < s1 && fabsf(across) < kHalf) {
					V d;
					const float above = p.position.y - beltPoint((int)i, along, &d).y;
					if (above > -20 && above < 40)
						carry(d);
				}
			}
			const int nx = i < beltNext.size() ? beltNext[i] : -1;
			const bool turning = i < beltTurnOut.size() && beltTurnOut[i] && nx >= 0;
			if (turning && !carried && p.on_ground && player().set_position) // round the turn
				for (float u = 0; u <= 2 * kTurn; u += 40) {
					V at, d;
					if (!turnPoint((int)i, nx, u, at, d))
						break;
					const V rel = sub(mario, at);
					if (fabsf(dot(rel, v(d.x, 0, d.z))) < 25 && fabsf(dot(rel, norm(cross(v(0, 1, 0), d)))) < kHalf && rel.y > -20 && rel.y < 40) {
						carry(d);
						break;
					}
				}
			const V mid = add(bt.a, mul(ab, 0.5f));
			if (tooFar(mid.x, mid.z) && tooFar(bt.a.x, bt.a.z) && tooFar(bt.b.x, bt.b.z))
				continue;
			// the slats: dark rubber, running along; made once as a model for each of kPhases places along a gap
			// (Dec 19: built and drawn as triangles every frame they took the frame rate)
			if (unseen(mid.x, mid.y, mid.z) && unseen(bt.a.x, bt.a.y, bt.a.z) && unseen(bt.b.x, bt.b.y, bt.b.z))
				continue;
			const int phase = (int)(off / kGap * kPhases) % kPhases;
			if (slatMesh.size() < belts.size() * kPhases)
				slatMesh.resize(belts.size() * kPhases, 0);
			SmsMesh& mesh = slatMesh[i * kPhases + phase];
			if (!mesh && SMS_API_HAS(&api(), models) && api().models->create) {
				c.clear();
				const float o = phase * kGap / kPhases;
				for (float s = s0 + o; s + kGap * 0.8f < s1; s += kGap) {
					V da, db;
					const V a = beltPoint((int)i, s, &da), b = beltPoint((int)i, s + kGap * 0.8f, &db);
					slat(a, da, b, db);
				}
				if (turning)
					for (float u = o; u + kGap * 0.8f < 2 * kTurn; u += kGap) {
						V a, da, b, db;
						if (!turnPoint((int)i, nx, u, a, da) || !turnPoint((int)i, nx, u + kGap * 0.8f, b, db))
							break;
						slat(a, da, b, db);
					}
				if (!c.empty())
					mesh = api().models->create(handle(), &c[0], (int)c.size());
				if (!mesh)
					mesh = (SmsMesh)-1; // (none: not tried again)
			}
			if (mesh && mesh != (SmsMesh)-1) {
				const float id[3][4] = {{1, 0, 0, 0}, {0, 1, 0, 0}, {0, 0, 1, 0}};
				api().models->draw(mesh, SMS_FRAME_WORLD, 0, id);
			}
		}
		beltRide = carried ? 0.4f : fmaxf(0, beltRide - dt);
	}

	// ==== Santa's Workshop's factory (Dec 3): where a level puts invisible coins named so, on its belts ("Belt N",
	// the way the goods go): "Saw N" (a blade drops across the belt and lifts again), "Press N" (a head slams down),
	// "Hammer N" (a mallet swings along the belt), "Sprayer N" (paint across it in bursts), each on a loop to time and
	// hurting Mario if it catches him; "Assembly N" (two elves building toys out of what comes past); "Magic tree N"
	// (a tree grows by magic, an enchanted axe fells it and its log rolls onto the nearest belt) and "Plastic pool N"
	// (hot plastic, a magic ladle pouring it onto the belt, the pool filling up again). What rides the belts goes
	// from belt to belt, sawn, stamped, built into toys and painted, and falls off the last one (into Santa's sack).
	struct Machine {
		int kind; // 0 saw, 1 press, 2 hammer, 3 sprayer, 4 assembly, 5 magic tree, 6 plastic pool, 7 candy machine
		V at;
		float yaw, phase, s, last;
		int belt, color;
		bool idle; // a tree or a pool waiting a round (the line full)
		bool gnomes; // an assembly of the gnomes' ("Gnome assembly N"): gnomes at it, building wicked toys
		V drop; // a tree's or a pool's: where on its belt what it makes lands
	};
	struct Item {
		int kind; // 0 a log, 1 sawn wood, 2 a plastic blob, 3 stamped parts, 4 a toy, 5 a bottle of julmust, 6 a sweet (its colour which)
		int belt, color, toy;
		float s, fall, built, spin, lane; // lane: across the belt (one of three)
		bool painted;
		bool evil; // built by the gnomes
		bool row; // one of a row right across the belt: the whole width hurts, to jump over (Allebale)
		float tip; // a finished toy fallen over on the belt (0 standing, 1 on its side)
		float luck; // 0..1, its own: whether the gnomes (inexperienced) let it past unbuilt, or give up on it halfway
		V at, vel;
	};
	std::vector<Machine> machines;
	std::vector<Item> items;
	std::vector<int> beltNext;
	int factoryLooks = 0;
	float julmust = 0; // the julmust's minute of speed left
	unsigned itemSeed = 1;
	double factoryClock = -1, feedClock = -1;
	int feedCount = 0;
	SmsMesh mSawHouse = 0, mSawBlade = 0, mRodDown = 0, mRodUp = 0, mPressFrame = 0, mPressHead = 0, mHammerG = 0, mHammerS = 0, mSprayPost = 0,
	        mDrop[4] = {}, mTrunk = 0, mCrown = 0, mLog = 0, mCut = 0, mAxe = 0, mRim = 0, mSurf[4] = {}, mBlob[4] = {}, mParts[4] = {}, mLadle = 0,
	        mWorker[2] = {}, mWorkerHead[2] = {}, mBench = 0, mJulmust = 0, mPlainSoldier[7] = {}, mHorse[2][5] = {}, mPlainJack[3] = {},
	        mStump = 0, mTier[3] = {}, mStar = 0, mChip = 0, mCandyCab = 0, mCandyWheel = 0, mCandyBall[4] = {}, mCandyChute = 0, mCandyItem[4] = {},
	        mGnomeWorker = 0, mGnomeLumber = 0, mEvilSoldier[2][7] = {}, mEvilHorse[2][5] = {}, mEvilJack[2][3] = {};
	static const int kBeltSpeed = 650; // as beltsTick runs them
	SmsMesh makeRange(const Mesh& m, size_t from, size_t to)
	{
		from -= from % 3, to -= to % 3;
		if (to <= from)
			return 0;
		return api().models->create(handle(), &m.corners[from], (int)(to - from));
	}
	void factoryMeshes()
	{
		mSawHouse = make(sawHousing), mSawBlade = make(sawBlade), mRodDown = make(factoryRodDown), mRodUp = make(factoryRodUp);
		mPressFrame = make(pressFrame), mPressHead = make(pressHead), mHammerG = make(hammerGantry), mHammerS = make(hammerSwing), mSprayPost = make(sprayerPost);
		mDrop[0] = make(sprayDrop<0>), mDrop[1] = make(sprayDrop<1>), mDrop[2] = make(sprayDrop<2>), mDrop[3] = make(sprayDrop<3>);
		mTrunk = make(magicTrunk), mCrown = make(magicCrown), mLog = make(logMesh), mCut = make(cutWood), mAxe = make(magicAxe), mRim = make(poolRim);
		mSurf[0] = make(poolSurface<0>), mSurf[1] = make(poolSurface<1>), mSurf[2] = make(poolSurface<2>), mSurf[3] = make(poolSurface<3>);
		mBlob[0] = make(plasticBlob<0>), mBlob[1] = make(plasticBlob<1>), mBlob[2] = make(plasticBlob<2>), mBlob[3] = make(plasticBlob<3>);
		mParts[0] = make(plasticParts<0>), mParts[1] = make(plasticParts<1>), mParts[2] = make(plasticParts<2>), mParts[3] = make(plasticParts<3>);
		mLadle = make(magicLadle), mWorker[0] = make(elfWorker<0>), mWorker[1] = make(elfWorker<1>), mWorkerHead[0] = make(elfWorkerHead<0>);
		mWorkerHead[1] = make(elfWorkerHead<1>), mBench = make(workBench), mJulmust = make(julmustBottle);
		mStump = make(treeStump), mTier[0] = make(crownTier<0>), mTier[1] = make(crownTier<1>), mTier[2] = make(crownTier<2>), mStar = make(crownStar), mChip = make(woodChip);
		mCandyCab = make(candyCabinet), mCandyWheel = make(candyWheel), mCandyChute = make(candyChute);
		mCandyBall[0] = make(candyBall<0>), mCandyBall[1] = make(candyBall<1>), mCandyBall[2] = make(candyBall<2>), mCandyBall[3] = make(candyBall<3>);
		mCandyItem[0] = make(candyItem<0>), mCandyItem[1] = make(candyItem<1>), mCandyItem[2] = make(candyItem<2>), mCandyItem[3] = make(candyItem<3>);
		// the toys unpainted (bare wood): built as they are, every colour the wood's
		static const Rgb plain = kWoodPale;
		gMeshPlain = &plain;
		void (*const soldier[7])(Mesh&) = {soldierLegL, soldierLegR, soldierBody, soldierArmL, soldierArmR, soldierHead, soldierHat};
		for (int k = 0; k < 7; k++)
			mPlainSoldier[k] = make(soldier[k]);
		mPlainJack[0] = make(jackBox), mPlainJack[1] = make(jackSpring), mPlainJack[2] = make(jackHead);
		for (int painted = 0; painted < 2; painted++) { // the horse in five pieces, as it is built
			gMeshPlain = painted ? 0 : &plain;
			Mesh h;
			rockingHorse(h);
			const size_t n = h.corners.size() / 3;
			for (int k = 0; k < 5; k++)
				mHorse[painted][k] = makeRange(h, n * k / 5 * 3, n * (k + 1) / 5 * 3);
		}
		gMeshPlain = 0;
		if (!tsHat) {
			tsHat = make(soldierHat), tsHead = make(soldierHead), tsBody = make(soldierBody), tsLeg[0] = make(soldierLegL), tsLeg[1] = make(soldierLegR);
			tsArm[0] = make(soldierArmL), tsArm[1] = make(soldierArmR), horseMesh = make(rockingHorse), jBox = make(jackBox), jSpring = make(jackSpring);
			jHead = make(jackHead), corkMesh = make(corkBuild);
		}
		evilMeshes();
	}
	// the gnomes' toys (built at a "Gnome assembly N"): unpainted in dark wood, painted in wicked colours; their red eyes
	// (and horns, teeth, scowls) on either way
	bool evilMade = false;
	void evilMeshes()
	{
		if (evilMade)
			return;
		evilMade = true;
		mGnomeWorker = make(gnomeWorker), mGnomeLumber = make(gnomeLumberjack);
		static const Rgb dark = {96, 62, 44};
		void (*const soldier[7])(Mesh&) = {soldierLegL, soldierLegR, soldierBody, soldierArmL, soldierArmR, soldierHead, soldierHat};
		Detailed fine;
		for (int painted = 0; painted < 2; painted++) {
			gMeshPlain = painted ? 0 : &dark, gMeshEvil = painted != 0;
			for (int k = 0; k < 7; k++) {
				Mesh a;
				soldier[k](a);
				if (k == 5)
					gMeshPlain = 0, gMeshEvil = false, evilSoldierFace(a), gMeshPlain = painted ? 0 : &dark, gMeshEvil = painted != 0;
				mEvilSoldier[painted][k] = makeSmooth(a);
			}
			Mesh h;
			rockingHorse(h);
			gMeshPlain = 0, gMeshEvil = false;
			evilHorseFace(h);
			h.smooth();
			const size_t n = h.corners.size() / 3;
			for (int k = 0; k < 5; k++)
				mEvilHorse[painted][k] = makeRange(h, n * k / 5 * 3, n * (k + 1) / 5 * 3);
			gMeshPlain = painted ? 0 : &dark, gMeshEvil = painted != 0;
			void (*const jack[3])(Mesh&) = {jackBox, jackSpring, jackHead};
			for (int k = 0; k < 3; k++) {
				Mesh a;
				jack[k](a);
				if (k == 2)
					gMeshPlain = 0, gMeshEvil = false, evilJackFace(a);
				mEvilJack[painted][k] = makeSmooth(a);
				gMeshPlain = painted ? 0 : &dark, gMeshEvil = painted != 0;
			}
		}
		gMeshPlain = 0, gMeshEvil = false;
	}
	// the nearest point on a belt (by the ground plan) to `at`: its belt and how far along; the distance
	float onBelt(V at, int& belt, float& s) const
	{
		float best = 1e9f;
		belt = -1, s = 0;
		for (size_t i = 0; i < belts.size(); i++) {
			const V ab = sub(belts[i].b, belts[i].a);
			const float hl2 = ab.x * ab.x + ab.z * ab.z;
			if (hl2 < 1)
				continue;
			float t = ((at.x - belts[i].a.x) * ab.x + (at.z - belts[i].a.z) * ab.z) / hl2;
			t = t < 0 ? 0 : t > 1 ? 1 : t;
			const float dx = belts[i].a.x + ab.x * t - at.x, dz = belts[i].a.z + ab.z * t - at.z, dy = belts[i].a.y + ab.y * t - at.y;
			const float d = sqrtf(dx * dx + dz * dz) + fabsf(dy) * 2; // (a belt on another floor is far)
			if (d < best)
				best = d, belt = (int)i, s = t * sqrtf(dot(ab, ab));
		}
		return best;
	}
	// where along a belt (`s` from its start) its middle is: a straight line, but where it turns into the next belt or
	// out of the one before, level for the turn's kTurn (its slope all between: the turns flat, as the level draws them)
	V beltPoint(int belt, float s, V* dir = 0) const
	{
		const Belt& bt = belts[belt];
		const V ab = sub(bt.b, bt.a);
		const float L = fmaxf(1, sqrtf(dot(ab, ab))), h = sqrtf(ab.x * ab.x + ab.z * ab.z);
		const V d = mul(ab, 1 / L);
		V p = add(bt.a, mul(d, s));
		const bool in = belt < (int)beltTurnIn.size() && beltTurnIn[belt], out = belt < (int)beltTurnOut.size() && beltTurnOut[belt];
		if ((in || out) && h > 2 * kTurn + 10) {
			const float th = s / L * h, x0 = in ? kTurn : 0, x1 = out ? h - kTurn : h;
			p.y = bt.a.y + ab.y * fminf(1, fmaxf(0, (th - x0) / (x1 - x0)));
			if (dir)
				*dir = norm(v(ab.x / h, th > x0 && th < x1 ? ab.y / (x1 - x0) : 0, ab.z / h));
			return p;
		}
		if (dir)
			*dir = d;
		return p;
	}
	// which belt runs on from which, and where they turn (a turn: a curve, flat)
	std::vector<int> beltPrev;
	std::vector<char> beltTurnIn, beltTurnOut;
	bool turns(int b1, int b2) const
	{
		const V e1 = sub(belts[b1].b, belts[b1].a), e2 = sub(belts[b2].b, belts[b2].a);
		const float h1 = sqrtf(e1.x * e1.x + e1.z * e1.z), h2 = sqrtf(e2.x * e2.x + e2.z * e2.z);
		if (h1 < 2 * kTurn + 10 || h2 < 2 * kTurn + 10)
			return false;
		return fabsf(atan2f(e1.x * e2.z - e1.z * e2.x, e1.x * e2.x + e1.z * e2.z)) >= 0.35f;
	}
	void linkBelts()
	{
		const size_t n = belts.size();
		beltNext.assign(n, -1), beltPrev.assign(n, -1), beltTurnIn.assign(n, 0), beltTurnOut.assign(n, 0);
		for (size_t i = 0; i < n; i++)
			for (size_t j = 0; j < n; j++) {
				const V d = sub(belts[j].a, belts[i].b);
				if (j != i && dot(d, d) < 80 * 80)
					beltNext[i] = (int)j, beltPrev[j] = (int)i;
			}
		for (size_t i = 0; i < n; i++)
			if (beltNext[i] >= 0 && turns((int)i, beltNext[i]))
				beltTurnOut[i] = 1, beltTurnIn[beltNext[i]] = 1;
	}
	// a belt's turn into the next (Dec 11): the last kTurn of the one and the first of the other are a curve round the
	// turn's inside (as the level draws its corners), so what rides them turns rather than jumping. `u` 0..2 kTurn along
	// it; false where they go straight on (only the slope changing), or a belt is too short.
	static constexpr float kTurn = 600;
	bool turnPoint(int b1, int b2, float u, V& at, V& d) const
	{
		if (!turns(b1, b2))
			return false;
		const V e1 = sub(belts[b1].b, belts[b1].a), e2 = sub(belts[b2].b, belts[b2].a);
		const float h1 = sqrtf(e1.x * e1.x + e1.z * e1.z), h2 = sqrtf(e2.x * e2.x + e2.z * e2.z);
		const float d1x = e1.x / h1, d1z = e1.z / h1, d2x = e2.x / h2, d2z = e2.z / h2, cr = d1x * d2z - d1z * d2x;
		const float phi = fabsf(atan2f(cr, d1x * d2x + d1z * d2z));
		if (phi < 0.35f)
			return false;
		const float L1 = beltLen(b1), r = kTurn / tanf(phi / 2), sg = cr > 0 ? 1.0f : -1.0f;
		const V A = beltPoint(b1, L1 * (1 - kTurn / h1)), Bp = beltPoint(b2, beltLen(b2) * kTurn / h2);
		const float nx = -d1z * sg, nz = d1x * sg, k = fminf(1, fmaxf(0, u / (2 * kTurn))), ang = phi * k;
		const float cx = A.x + nx * r, cz = A.z + nz * r;
		at = v(cx + (-nx * cosf(ang) + d1x * sinf(ang)) * r, A.y + (Bp.y - A.y) * k, cz + (-nz * cosf(ang) + d1z * sinf(ang)) * r);
		d = norm(v(d1x * cosf(ang) + nx * sinf(ang), (Bp.y - A.y) / fmaxf(1, phi * r), d1z * cosf(ang) + nz * sinf(ang)));
		return true;
	}
	// where on its belt an item rides: along it (round a turn at either end), and out to its lane
	V itemPoint(const Item& it, float s, V* dir = 0) const
	{
		V d;
		V at = beltPoint(it.belt, s, &d);
		{
			const float L = beltLen(it.belt);
			const V e = sub(belts[it.belt].b, belts[it.belt].a);
			const float h = sqrtf(e.x * e.x + e.z * e.z), sT = h > 1 ? kTurn * L / h : kTurn; // (along a sloped belt)
			const int nx = it.belt < (int)beltNext.size() ? beltNext[it.belt] : -1;
			const int pv = it.belt < (int)beltPrev.size() ? beltPrev[it.belt] : -1;
			V ta, td;
			if (nx >= 0 && s > L - sT && turnPoint(it.belt, nx, (s - (L - sT)) / sT * kTurn, ta, td))
				at = ta, d = td;
			else if (pv >= 0 && s < sT && turnPoint(pv, it.belt, kTurn + s / sT * kTurn, ta, td))
				at = ta, d = td;
		}
		if (dir)
			*dir = d;
		const float h = sqrtf(d.x * d.x + d.z * d.z);
		return h > 0.01f ? add(at, v(d.z / h * it.lane, 0, -d.x / h * it.lane)) : at;
	}
	float beltLen(int belt) const
	{
		const V ab = sub(belts[belt].b, belts[belt].a);
		return sqrtf(dot(ab, ab));
	}
	// the machines on its belt that it went past (from `before` to where it is) working on it
	void stations(Item& it, float before, bool puffs)
	{
		for (size_t k = 0; k < machines.size(); k++) {
			const Machine& mc = machines[k];
			if (mc.belt != it.belt || mc.kind > 4 || it.kind >= 5) // (julmust and sweets as they are)
				continue;
			const bool past = before < mc.s && it.s >= mc.s;
			if (mc.kind == 0 && past && it.kind == 0) {
				it.kind = 1;
				if (puffs)
					addPuff(add(beltPoint(it.belt, it.s), v(0, 80, 0)), 26);
			} else if (mc.kind == 1 && past && it.kind == 2)
				it.kind = 3;
			else if (mc.kind == 3 && past && it.kind == 4 && it.built >= 1)
				it.painted = true;
			else if (mc.kind == 4 && it.s > mc.s - 800 && before < mc.s + 700) {
				if (mc.gnomes && it.kind < 4 && it.luck < 0.2f) // (the gnomes are new at it: some go past as they came)
					continue;
				if (it.kind < 4)
					it.kind = 4, it.built = 0, it.painted = false, it.evil = mc.gnomes;
				const float pieces = it.toy == 0 ? 7.0f : it.toy == 1 ? 5.0f : 3.0f; // (or half built: given up at a whole piece)
				const float most = mc.gnomes && it.luck < 0.4f ? fmaxf(1, floorf((0.25f + it.luck) * pieces)) / pieces : 1;
				it.built = fmaxf(it.built, fminf(most, (it.s - (mc.s - 800)) / 1500));
			}
		}
	}
	// along its belts by `ds`, worked on by what it passes; false once off the last one (then falling)
	bool moveItem(Item& it, float ds, bool puffs)
	{
		for (int guard = 0; guard < 64; guard++) {
			const float len = beltLen(it.belt), before = it.s, step = fminf(ds, len - it.s);
			it.s += step, ds -= step;
			stations(it, before, puffs);
			if (it.s < len - 0.01f)
				return true;
			const int nx = it.belt < (int)beltNext.size() ? beltNext[it.belt] : -1;
			if (nx < 0) {
				V dir;
				beltPoint(it.belt, len, &dir), it.at = itemPoint(it, len), it.vel = mul(dir, (float)kBeltSpeed), it.fall = 0.001f;
				return false;
			}
			it.belt = nx, it.s = 0;
			if (ds <= 0)
				return true;
		}
		return true;
	}
	static const int kItemsMax = 112; // (more than at first: unfinished parts fed onto the line too, more of them, Allebale, Dec 11)
	// the line already running when Mario comes: what is on its belts all the way down, spaced out
	void prefillItems()
	{
		int start = -1;
		for (size_t i = 0; i < belts.size() && start < 0; i++) {
			bool fed = false;
			for (size_t j = 0; j < beltNext.size(); j++)
				fed = fed || beltNext[j] == (int)i;
			if (!fed)
				start = (int)i;
		}
		if (start < 0)
			return;
		float total = 0;
		for (int b = start, n = 0; b >= 0 && n < 64; b = beltNext[b], n++)
			total += beltLen(b);
		const int n = (int)fminf(kItemsMax - 24, total / 800);
		for (int k = 0; k < n; k++) // (every sixth a row right across, to jump over)
			for (int l = k % 6 == 3 ? -1 : 0; l <= (k % 6 == 3 ? 1 : 0) && items.size() < (size_t)kItemsMax - 8; l++) {
				Item it;
				it.kind = k % 2 ? 0 : 2, it.belt = start, it.s = 0, it.color = k & 3, it.toy = k % 3, it.fall = 0, it.built = 0, it.spin = 0, it.painted = false, it.evil = false, it.vel = v(0, 0, 0), it.luck = fmodf(k * 0.618f, 1.0f), it.tip = 0, it.row = k % 6 == 3;
				it.lane = k % 6 == 3 ? l * 360.0f : (float)((k * 7) % 3 - 1) * 360;
				if (moveItem(it, total * (k + 0.5f) / n, false))
					it.at = itemPoint(it, it.s), items.push_back(it);
			}
	}
	void spawnItem(int kind, int belt, float s, int color, bool extra = false)
	{
		if (belt < 0 || items.size() >= (size_t)kItemsMax + (extra ? 1 : 0))
			return;
		Item it;
		it.kind = kind, it.belt = belt, it.s = s, it.color = color & 3, it.toy = (int)(frand(itemSeed) * 3) % 3, it.fall = 0, it.built = 0,
		it.spin = 0, it.painted = false, it.evil = false, it.luck = frand(itemSeed), it.tip = 0, it.row = false, it.vel = v(0, 0, 0), it.lane = (float)((int)(frand(itemSeed) * 3) % 3 - 1) * 360, it.at = itemPoint(it, s);
		items.push_back(it);
	}
	// golden sparkles of magic about `at` (within r), twinkling
	void twinkle(std::vector<SmsTexCorner>& c, const SmsCamera& cam, V at, float r, int n, float t, float size = 26)
	{
		const V right = norm(v(cam.view[0][0], cam.view[0][1], cam.view[0][2])), up = norm(v(cam.view[1][0], cam.view[1][1], cam.view[1][2]));
		for (int i = 0; i < n; i++) {
			const float a = i * 2.39996f + t * 0.8f, h = fmodf(i * 0.37f + t * 0.5f, 1.0f), rr = r * (0.3f + 0.7f * fmodf(i * 0.618f, 1.0f));
			const V p = add(at, v(rr * cosf(a), h * r * 1.2f, rr * sinf(a)));
			const float s = size * (0.5f + 0.5f * sinf(t * 9 + i * 1.3f)) + 4;
			const V hr = mul(right, s), hu = mul(up, s);
			quad(c, add(sub(p, hr), hu), add(add(p, hr), hu), sub(add(p, hr), hu), sub(sub(p, hr), hu), 255, (uint8_t)(200 + (i % 3) * 20), (uint8_t)(90 + (i % 4) * 40),
			     (uint8_t)(255 * (1 - h)));
		}
	}
	// Mario in a machine's frame: across, up from it, along
	static V localOf(const Machine& mc, const SmsPlayer& p)
	{
		const float dx = p.position.x - mc.at.x, dz = p.position.z - mc.at.z;
		return v(cosf(mc.yaw) * dx - sinf(mc.yaw) * dz, p.position.y - mc.at.y, sinf(mc.yaw) * dx + cosf(mc.yaw) * dz);
	}
	static float ease(float k) { return k <= 0 ? 0 : k >= 1 ? 1 : k * k * (3 - 2 * k); }
	// a point in a machine's frame, in the world
	static V worldOf(const Machine& mc, V l) { return add(mc.at, v(cosf(mc.yaw) * l.x + sinf(mc.yaw) * l.z, l.y, -sinf(mc.yaw) * l.x + cosf(mc.yaw) * l.z)); }

	// icicles: where a level puts invisible coins named "Icicle N" (where one hangs from), an icicle hanging there; Mario
	// under it, it shakes, drops and shatters on what it hits (hurting him if it hits him), and grows back
	struct Icicle {
		V at;
		int state; // 0 hanging, 1 shaking, 2 falling, 3 growing back
		float t, y, vy;
	};
	std::vector<Icicle> icicles;
	int icicleLooks = 0;
	double icicleClock = -1;
	SmsMesh mIcicle = 0;
	void iciclesTick(const SmsPlayer& p)
	{
		const float dt = icicleClock < 0 ? 0.0f : fminf(0.1f, (float)(now - icicleClock));
		icicleClock = now;
		if (icicles.empty() && icicleLooks < 8 && game().find_object && game().object_position) {
			icicleLooks++;
			for (int i = 1; i <= 40; i++) {
				char name[24];
				snprintf(name, sizeof name, "Icicle %d", i);
				SmsObject o = game().find_object(name);
				SmsVec3 a;
				if (o && game().object_position(o, &a)) {
					Icicle c = {v(a.x, a.y, a.z), 0, 0, a.y, 0};
					icicles.push_back(c);
				}
			}
			if (!icicles.empty()) {
				icicleLooks = 99, info("%d icicles here", (int)icicles.size());
				if (!mIcicle)
					mIcicle = make(icicleMesh);
			}
		}
		const bool canHurt = SMS_API_HAS(&api(), player) && player().size >= offsetof(SmsPlayerApi, hurt) + sizeof(void*) && player().hurt;
		float m[3][4];
		for (size_t i = 0; i < icicles.size(); i++) {
			Icicle& c = icicles[i];
			const float dx = p.position.x - c.at.x, dz = p.position.z - c.at.z, below = c.at.y - p.position.y;
			float sx = 0, scale = 1;
			c.t += dt;
			if (c.state == 0 && dx * dx + dz * dz < 280 * 280 && below > 200 && below < 4000)
				c.state = 1, c.t = 0, sound(0x3857, c.at);
			else if (c.state == 1) {
				sx = 10 * sinf(c.t * 60);
				if (c.t > 0.55f)
					c.state = 2, c.t = 0, c.vy = 0, c.y = c.at.y;
			} else if (c.state == 2) {
				c.vy -= 2600 * dt, c.y += c.vy * dt;
				const float tip = c.y - 340;
				if (canHurt && dx * dx + dz * dz < 95 * 95 && tip < p.position.y + 170 && c.y > p.position.y)
					toyHit(p, v(c.at.x, p.position.y, c.at.z)), c.state = 3, c.t = 0, addPuff(v(c.at.x, tip, c.at.z), 40);
				else if (tip < groundBelow(v(c.at.x, tip, c.at.z), 60) || c.t > 4) {
					c.state = 3, c.t = 0, addPuff(v(c.at.x, tip + 40, c.at.z), 50), sound(0x3857, v(c.at.x, tip, c.at.z));
				}
			} else if (c.state == 3) {
				scale = fminf(1, c.t / 4.0f);
				if (c.t > 4.0f)
					c.state = 0, c.t = 0, c.y = c.at.y;
			}
			const float y = c.state == 2 ? c.y : c.at.y;
			if (c.state == 3 && c.t < 0.3f)
				continue;
			toyFrame(m, v(c.at.x + sx, y, c.at.z), 0, 0, v(0, 0, 0), 0, v(scale, scale, scale)), draw(mIcicle, m);
		}
	}
	// Toy trains (Santa's Workshop, the "toys" option): invisible coins "Toy train 1", "Toy train 2"... are the corners of a
	// track the level lays on the floor (a loop, its corners rounded), and an engine pulling three wagons of presents goes round it
	std::vector<V> trainPath; // the track's middle, every 40 or so
	std::vector<float> trainAt; // how far along each point is
	struct TrainPiece {
		SmsMesh mesh;
		V at;
		float yaw;
	};
	SmsMesh mTrackStraight = 0; // (kept: the same for every track)
	std::vector<TrainPiece> trainTrack;
	int trainLooks = 0;
	double trainClock = -1;
	float trainS = 0;
	SmsMesh mEngine = 0, mWagon[3] = {};
	V trainPoint(float s, V* dir)
	{
		const float total = trainAt.back();
		s = fmodf(s, total);
		if (s < 0)
			s += total;
		size_t i = std::upper_bound(trainAt.begin(), trainAt.end(), s) - trainAt.begin();
		i = i == 0 ? 1 : i >= trainAt.size() ? trainAt.size() - 1 : i;
		const V a = trainPath[i - 1], b = trainPath[i];
		const float t = (s - trainAt[i - 1]) / fmaxf(1e-3f, trainAt[i] - trainAt[i - 1]);
		if (dir)
			*dir = norm(sub(b, a));
		return add(a, mul(sub(b, a), t));
	}
	void trainLook()
	{
		std::vector<V> corners;
		for (int i = 1; i <= 32; i++) {
			char name[24];
			snprintf(name, sizeof name, "Toy train %d", i);
			SmsObject o = game().find_object(name);
			SmsVec3 a;
			if (o && game().object_position(o, &a))
				corners.push_back(v(a.x, a.y, a.z));
		}
		if (corners.size() < 3)
			return;
		// the loop, its corners rounded (a curve from 600 before each to 600 after, or half its sides)
		std::vector<V> path;
		const size_t n = corners.size();
		for (size_t i = 0; i < n; i++) {
			const V c = corners[i], a = corners[(i + n - 1) % n], b = corners[(i + 1) % n];
			const V da = sub(a, c), db = sub(b, c);
			const float la = sqrtf(da.x * da.x + da.z * da.z), lb = sqrtf(db.x * db.x + db.z * db.z);
			const float r = fminf(600.0f, 0.5f * fminf(la, lb));
			const V p0 = add(c, mul(da, r / fmaxf(la, 1))), p1 = add(c, mul(db, r / fmaxf(lb, 1)));
			for (int k = 0; k <= 10; k++) { // (a quadratic curve with the corner as its pull)
				const float t = k / 10.0f, u = 1 - t;
				path.push_back(add(add(mul(p0, u * u), mul(c, 2 * u * t)), mul(p1, t * t)));
			}
		}
		path.push_back(path[0]);
		// evenly, every 40 or so
		trainPath.clear(), trainAt.clear();
		for (size_t i = 0; i + 1 < path.size(); i++) {
			const V d = sub(path[i + 1], path[i]);
			const float l = sqrtf(d.x * d.x + d.z * d.z);
			const int steps = (int)fmaxf(1, ceilf(l / 40));
			for (int k = 0; k < steps; k++)
				trainPath.push_back(add(path[i], mul(d, (float)k / steps)));
		}
		trainPath.push_back(trainPath[0]);
		trainAt.assign(1, 0);
		for (size_t i = 1; i < trainPath.size(); i++) {
			const V d = sub(trainPath[i], trainPath[i - 1]);
			trainAt.push_back(trainAt.back() + sqrtf(d.x * d.x + d.z * d.z));
		}
		// the track itself is the level's (Allebale, Dec 17: drawn here, every frame, it took the frame rate down; level 157
		// has it in Santa's Workshop's decorations, made the same way: tools/level157.py)
		if (!mEngine)
			mEngine = make(trainEngine), mWagon[0] = make(trainWagon<0>), mWagon[1] = make(trainWagon<1>), mWagon[2] = make(trainWagon<2>);
		trainLooks = 99, info("a toy train: a track of %.0f round", trainAt.back());
	}
	void dropTrack()
	{
		for (size_t i = 0; i < trainTrack.size(); i++)
			if (api().models->destroy && trainTrack[i].mesh && trainTrack[i].mesh != mTrackStraight)
				api().models->destroy(handle(), trainTrack[i].mesh);
		trainTrack.clear(), trainPath.clear(), trainAt.clear();
	}
	void trainTick()
	{
		if (!setting("toys", 1) || !api().models->create)
			return;
		if (trainPath.empty() && trainLooks < 8 && game().find_object && game().object_position)
			trainLooks++, trainLook();
		if (trainPath.empty())
			return;
		const float dt = trainClock < 0 ? 0.0f : fminf(0.1f, (float)(now - trainClock));
		trainClock = now;
		trainS += dt * 480;
		float m[3][4];
		for (int k = 0; k < 4; k++) {
			V dir;
			const V at = trainPoint(trainS - k * 235.0f, &dir);
			const float bob = 1.5f * sinf((float)now * 14 + k);
			toyFrame(m, add(at, v(0, 14 + bob, 0)), atan2f(dir.x, dir.z)), draw(k ? mWagon[(k - 1) % 3] : mEngine, m);
		}
	}
	// julmust: where a level puts invisible coins named "Julmust N", a bottle standing there, turning; Mario touching it
	// drinks it and runs faster for a minute (the "julmust_speed" setting: how much, in percent; pushed on along where
	// he runs, kept out of walls), and another stands there a minute later
	struct Julmust {
		V at;
		float gone;
	};
	std::vector<Julmust> julmusts;
	int julmustLooks = 0;
	double julmustClock = -1;
	void julmustTick(const SmsPlayer& p)
	{
		const float dt = julmustClock < 0 ? 0.0f : fminf(0.1f, (float)(now - julmustClock));
		julmustClock = now;
		if (julmusts.empty() && julmustLooks < 8 && game().find_object && game().object_position) {
			julmustLooks++;
			for (int i = 1; i <= 40; i++) {
				char name[24];
				snprintf(name, sizeof name, "Julmust %d", i);
				SmsObject o = game().find_object(name);
				SmsVec3 a;
				if (o && game().object_position(o, &a)) {
					Julmust j = {v(a.x, a.y, a.z), 0};
					julmusts.push_back(j);
				}
			}
			if (!julmusts.empty()) {
				julmustLooks = 99, info("%d bottles of julmust here", (int)julmusts.size());
				if (!mJulmust)
					mJulmust = make(julmustBottle);
			}
		}
		float m[3][4];
		for (size_t i = 0; i < julmusts.size(); i++) {
			Julmust& j = julmusts[i];
			if (j.gone > 0) {
				j.gone -= dt;
				continue;
			}
			const float dx = p.position.x - j.at.x, dz = p.position.z - j.at.z, dy = p.position.y - j.at.y;
			if (dx * dx + dz * dz < 120 * 120 && dy > -150 && dy < 340) {
				julmust = 60, j.gone = 60, sound(0x3867, j.at), addPuff(add(j.at, v(0, 150, 0)), 50);
				continue;
			}
			toyFrame(m, add(j.at, v(0, 15 + 12 * sinf((float)now * 2.5f + i), 0)), (float)now * 1.5f + i), draw(mJulmust, m);
		}
		if (julmust <= 0)
			return;
		julmust -= dt;
		const float more = setting("julmust_speed", 10) / 100.0f;
		if (more > 0 && p.on_ground && p.forward_speed > 1 && p.status != 0x810446 && player().set_position && game().out_of_walls) {
			const float extra = fminf(p.forward_speed, 120.0f) * more; // (its speed is a tick's)
			SmsVec3 want = {p.position.x + sinf(p.yaw / 57.29578f) * extra, p.position.y, p.position.z + cosf(p.yaw / 57.29578f) * extra}, out = want;
			game().out_of_walls(&want, 60.0f, &out, nullptr);
			if (fabsf(out.x - want.x) < 0.5f && fabsf(out.z - want.z) < 0.5f)
				player().set_position(&want);
		}
	}
	// a magic tree's look at `tt` of its round (its stump, the tree growing or falling, the lumberjack elf and his axe, the
	// chips): each piece and its frame given to `put` (the game draws them; tools/editor-models.sh writes them out)
	enum { kTreeStump, kTreeTrunk, kTreeTier0, kTreeTier1, kTreeTier2, kTreeStar, kTreeElf0, kTreeElf1, kTreeHead0, kTreeHead1, kTreeAxe, kTreeChip, kTreeGnome };
	template <class Put> static void treeLook(const Machine& mc, float tt, float t, Put put)
	{
		float m[3][4];
		const V fwd = v(sinf(mc.yaw), 0, cosf(mc.yaw)), rgt = v(cosf(mc.yaw), 0, -sinf(mc.yaw));
		const bool chopping = tt > 7.0f && tt < 9.4f;
		const float sw = chopping ? fmodf(tt - 7.0f, 0.6f) : 0; // a swing: back 0.45 s, in 0.15 s
		const float sinceHit = chopping ? (sw >= 0.45f ? sw - 0.45f : sw + 0.15f) : tt >= 9.4f && tt < 10.2f ? tt - 9.25f : 9;
		toyFrame(m, mc.at, mc.yaw), put(kTreeStump, m);
		// the tree: growing, standing, falling, lying
		float gy = 1, gx = 1, sway = 0, pitch = 0, shrink = 1;
		const float pop[4] = {2.6f, 3.2f, 3.8f, 4.6f}; // the tiers' and the star's moments
		if (tt < 1.0f)
			gy = gx = 0;
		else if (tt < 4.6f) {
			const float k = (tt - 1.0f) / 3.4f;
			gy = 0.06f + 0.94f * ease(fminf(1, k * 1.25f)), gx = 0.06f + 0.94f * ease(k);
			if (tt < 1.5f) // the sprout pops out, a little too far, and settles
				gy *= 1 + 0.8f * sinf((tt - 1.0f) / 0.5f * kPi), gx *= 1 + 0.5f * sinf((tt - 1.0f) / 0.5f * kPi);
			sway = 0.05f * sinf(tt * 4.0f) * (1 - k);
		}
		const float hitShake = sinceHit < 0.5f ? 0.045f * sinf(sinceHit * 48) * expf(-sinceHit * 6) : 0;
		if (tt >= 9.4f && tt < 10.2f)
			pitch = 0.12f * ease((tt - 9.4f) / 0.8f) + 0.02f * sinf(tt * 30); // creaking, tipping
		else if (tt >= 10.2f && tt < 11.0f) {
			const float k = (tt - 10.2f) / 0.8f;
			pitch = 0.12f + (kPi / 2 - 0.12f) * k * k; // falling, faster and faster
		} else if (tt >= 11.0f && tt < 11.4f)
			pitch = kPi / 2 - 0.13f * sinf((tt - 11.0f) / 0.4f * kPi); // a bounce
		else if (tt >= 11.4f && tt < 12.4f)
			pitch = kPi / 2, shrink = 1 - ease((tt - 11.6f) / 0.8f);
		else if (tt >= 12.4f)
			shrink = 0;
		if (shrink > 0.01f && gy > 0.01f) {
			const V piv = v(0, 80, 0);
			toyFrame(m, mc.at, mc.yaw, pitch, piv, sway + hitShake, v(gx * shrink, gy * shrink, gx * shrink)), put(kTreeTrunk, m);
			for (int k = 0; k < 4; k++) { // the tiers and the star, each popping out in turn (about its own middle)
				float pk = tt >= 4.6f ? 1 : tt < pop[k] ? 0 : fminf(1, (tt - pop[k]) / 0.45f);
				if (pk <= 0)
					continue;
				if (pk < 1)
					pk = pk * (1 + 0.6f * sinf(pk * kPi)); // past full size, and back
				const float cy = k == 3 ? 1075 : k == 0 ? 455 : k == 1 ? 665 : 875; // its middle, up the tree
				const float sc = gy * shrink * pk, dy = cy * gy * shrink * (1 - pk); // kept where it grows from
				toyFrame(m, add(mc.at, v(0, 0, 0)), mc.yaw, pitch, piv, sway + hitShake, v(gx * shrink * pk, sc, gx * shrink * pk));
				for (int r = 0; r < 3; r++) // (its middle kept still as it pops: moved up the tree's own up)
					m[r][3] += (r == 0 ? m[0][1] : r == 1 ? m[1][1] : m[2][1]) / fmaxf(0.001f, sc) * dy;
				put(k == 3 ? kTreeStar : kTreeTier0 + k, m);
			}
		}
		// the lumberjack elf beside it (to its left, facing it; the tree falls past him), and his axe
		const float elfYaw = mc.yaw + kPi / 2;
		const int look = (int)(mc.phase * 10) & 1;
		const V E = add(add(mc.at, mul(rgt, -265)), mul(fwd, 42)); // (his axe, 0.42 of the enchanted one's size, just reaches the trunk)
		{
			V r, u, f;
			const float twist = chopping ? (sw < 0.45f ? -0.25f * ease(sw / 0.45f) : -0.25f + 0.35f * ((sw - 0.45f) / 0.15f)) : 0;
			deerFrame(elfYaw + twist, 0, r, u, f);
			const float bob = 1 + 0.02f * sinf(t * 2.2f + mc.phase);
			const float bm[3][4] = {{r.x, 0, f.x, E.x}, {0, bob, 0, E.y}, {r.z, 0, f.z, E.z}};
			if (mc.gnomes) // (a gnome felling them, episode 2)
				put(kTreeGnome, bm);
			else {
				put(kTreeElf0 + look, bm);
				const float look2 = chopping || (tt > 9.4f && tt < 11.4f) ? 0 : tt < 5.0f ? -0.35f : 0.2f * sinf(t * 0.7f + mc.phase);
				toyFrame(m, add(E, v(0, kElfNeckY * bob, 0)), elfYaw + twist + look2 * 0.3f, tt < 5.0f && tt > 1.0f ? -0.3f : 0), put(kTreeHead0 + look, m);
			}
			const V grip = add(add(E, mul(f, 30)), v(0, 84, 0));
			float ay = elfYaw, ap = kPi / 2;
			if (chopping)
				ay = elfYaw + (sw < 0.45f ? -1.5f * ease(sw / 0.45f) : -1.5f + 1.5f * ((sw - 0.45f) / 0.15f) * ((sw - 0.45f) / 0.15f));
			else
				ay = elfYaw - 0.3f, ap = 0.35f; // held up in front of him, resting
			toyFrame(m, grip, ay, ap, v(0, 0, 0), chopping ? kPi / 2 : 0, v(0.42f, 0.42f, 0.42f)), put(kTreeAxe, m);
		}
		// chips flying off at each blow
		if (sinceHit < 0.7f && (chopping || tt < 10.2f) && tt > 7.0f) {
			const V cut = add(add(mc.at, mul(rgt, -60)), v(0, 84, 0));
			for (int k = 0; k < 7; k++) {
				const float a = (k - 3) * 0.35f + 0.2f * sinf(k * 7.3f + floorf(tt / 0.6f));
				const V d = add(mul(rgt, -cosf(a)), mul(fwd, sinf(a)));
				const float sp = 380 + 60 * (k % 3), u = sinceHit;
				toyFrame(m, add(add(cut, mul(d, sp * u)), v(0, (300 + 50 * (k % 2)) * u - 900 * u * u, 0)), a * 3 + u * 9, u * 7 + k), put(kTreeChip, m);
			}
		}
	}
	void factoryTick(const SmsPlayer& p)
	{
		float dt = factoryClock < 0 ? 0.0f : (float)(now - factoryClock);
		factoryClock = now;
		if (dt > 0.1f)
			dt = 0.1f;
		if (machines.empty() && factoryLooks < 8 && !belts.empty() && game().find_object && game().object_position) {
			factoryLooks++;
			const char* const kNames[10] = {"Saw %d", "Press %d", "Hammer %d", "Sprayer %d", "Assembly %d", "Magic tree %d", "Plastic pool %d", "Candy machine %d", "Gnome assembly %d", "Gnome tree %d"};
			for (int named = 0; named < 10; named++)
				for (int i = 1; i <= 24; i++) {
					const int kind = named == 8 ? 4 : named == 9 ? 5 : named;
					char name[32];
					snprintf(name, sizeof name, kNames[named], i);
					SmsObject o = game().find_object(name);
					SmsVec3 a;
					if (!o || !game().object_position(o, &a))
						continue;
					Machine mc;
					mc.kind = kind, mc.at = v(a.x, a.y, a.z), mc.yaw = objectYaw(mc.at) * kPi / 180, mc.phase = i * 0.83f + kind * 0.31f, mc.color = (i - 1) & 3, mc.last = -1, mc.idle = false, mc.gnomes = named >= 8;
					onBelt(kind >= 5 ? add(mc.at, v(sinf(mc.yaw) * 1200, 250, cosf(mc.yaw) * 1200)) : mc.at, mc.belt, mc.s);
					if (mc.belt >= 0) {
						V dir;
						mc.drop = beltPoint(mc.belt, mc.s, &dir);
						if (kind < 5) // a machine turned along its belt, whichever way the marker faced
							mc.yaw = atan2f(dir.x, dir.z);
					}
					machines.push_back(mc);
				}
			linkBelts();
			if (!machines.empty()) {
				factoryLooks = 99, info("a toy factory: %d machines", (int)machines.size());
				if (!mSawHouse)
					factoryMeshes();
				prefillItems();
			}
		}
		if (machines.empty())
			return;
		const bool canHurt = SMS_API_HAS(&api(), player) && player().size >= offsetof(SmsPlayerApi, hurt) + sizeof(void*) && player().hurt;
		const bool down = (p.status & 0xFFFF0u) == 0x208B0u;
		const float t = (float)fmod(now, 100000.0);
		SmsCamera cam;
		memset(&cam, 0, sizeof cam);
		cam.size = sizeof cam;
		const bool haveCam = SMS_API_HAS(&api(), camera) && api().camera->get(&cam) && cam.valid;
		std::vector<SmsTexCorner> glow;
		float m[3][4];
		for (size_t i = 0; i < machines.size(); i++) {
			Machine& mc = machines[i];
			const V l = localOf(mc, p);
			// (one look for the whole machine: each part looked for itself took the frame rate, Dec 19)
			const bool seen = !tooFar(mc.at.x, mc.at.z) && !(unseen(mc.at.x, mc.at.y + 400, mc.at.z) && unseen(mc.at.x, mc.at.y + 1200, mc.at.z));
			const float near2 = (p.position.x - mc.at.x) * (p.position.x - mc.at.x) + (p.position.z - mc.at.z) * (p.position.z - mc.at.z);
			if (mc.kind == 0) { // ---- the saw: up 1.6 s, down fast, 0.6 s cutting, up again; 3 s
				const float tt = fmodf(t + mc.phase, 3.0f);
				const float cy = tt < 1.6f ? 520 : tt < 1.85f ? 520 - 370 * ease((tt - 1.6f) / 0.25f) : tt < 2.45f ? 150 : 150 + 370 * ease((tt - 2.45f) / 0.55f);
				if (mc.last < 1.6f && tt >= 1.6f && near2 < 2500.0f * 2500.0f)
					sound(0x3867, mc.at);
				mc.last = tt;
				if (canHurt && !down && fabsf(l.z) < 45 && fabsf(l.x) < 570 && l.y + 160 > cy - 175 && l.y < cy + 175) // (the blades' own size)
					beltHit(p, add(mc.at, v(0, l.y, 0)), v(sinf(mc.yaw), 0, cosf(mc.yaw)));
				if (seen) {
					toyFrame(m, mc.at, mc.yaw), drawRaw(mSawHouse, m);
					toyFrame(m, add(mc.at, v(0, 900, 0)), mc.yaw, 0, v(0, 0, 0), 0, v(1, 900 - cy, 1)), drawRaw(mRodDown, m);
					for (int b = -1; b <= 1; b++) // three blades on one shaft, across the belt
						toyFrame(m, worldOf(mc, v(b * 390.0f, cy, 0)), mc.yaw, 0, v(0, 0, 0), t * 14 + b), drawRaw(mSawBlade, m);
				}
			} else if (mc.kind == 1) { // ---- the press: up, a slam, held, up slowly; 3.2 s
				const float tt = fmodf(t + mc.phase, 3.2f);
				const float b = tt < 1.4f ? 650 : tt < 1.55f ? 650 - 630 * ((tt - 1.4f) / 0.15f) * ((tt - 1.4f) / 0.15f) : tt < 2.1f ? 20 : 20 + 630 * ease((tt - 2.1f) / 1.1f);
				if (mc.last < 1.55f && tt >= 1.55f && near2 < 2500.0f * 2500.0f)
					sound(0x2839, mc.at), addPuff(add(mc.at, v(0, 40, 0)), 50);
				mc.last = tt;
				if (canHurt && !down && tt > 1.4f && tt < 2.3f && fabsf(l.z) < 270 && fabsf(l.x) < 620 && l.y + 160 > b && l.y < b + 150) // (the head's own size)
					beltHit(p, add(mc.at, v(0, l.y, 0)), v(sinf(mc.yaw), 0, cosf(mc.yaw)));
				if (seen) {
					toyFrame(m, mc.at, mc.yaw), drawRaw(mPressFrame, m);
					toyFrame(m, add(mc.at, v(0, b, 0)), mc.yaw), drawRaw(mPressHead, m);
					toyFrame(m, add(mc.at, v(0, b + 146, 0)), mc.yaw, 0, v(0, 0, 0), 0, v(1, fmaxf(1, 870 - b - 146), 1)), drawRaw(mRodUp, m);
				}
			} else if (mc.kind == 2) { // ---- the hammer: swinging along the belt through its lowest point, 3.6 s a swing to and fro (2.6 till 1.18.0)
				const float a = 1.15f * sinf((t + mc.phase) * 2 * kPi / 3.6f);
				const float hz = -900 * sinf(a), hy = 1050 - 900 * cosf(a);
				if (canHurt && !down && fabsf(l.x) < 600 && fabsf(l.z - hz) < 95 && l.y + 160 > hy - 75 && l.y < hy + 75) // (the mallet's own size)
					beltHit(p, worldOf(mc, v(0, l.y, hz)), v(sinf(mc.yaw), 0, cosf(mc.yaw)));
				if (fabsf(a) < 0.08f && mc.last > 0.3f && near2 < 2000.0f * 2000.0f)
					sound(0x3867, mc.at), mc.last = 0;
				mc.last += dt;
				if (seen) {
					toyFrame(m, mc.at, mc.yaw), drawRaw(mHammerG, m);
					toyFrame(m, add(mc.at, v(0, 1050, 0)), mc.yaw, a), drawRaw(mHammerS, m);
				}
			} else if (mc.kind == 3) { // ---- the sprayer: a burst of paint across the belt, 1.1 s of every 2.8
				const float tt = fmodf(t + mc.phase, 2.8f);
				const bool on = tt < 1.1f;
				const int col = (int)((t + mc.phase) / 2.8f) & 3;
				// (its paint harmless since Dec 17, Allebale: no hurt, no knocking Mario back)
				if (seen) {
					toyFrame(m, mc.at, mc.yaw), drawRaw(mSprayPost, m);
					if (on)
						for (int k = 0; k < 12; k++) {
							const float f = fmodf(tt * 2.2f + k * 0.23f, 1.0f), sp = (k % 5 - 2) * 0.12f;
							toyFrame(m, worldOf(mc, v(660 - f * 1320, 140 + sp * 300 * f - 120 * f * f, (k % 7 - 3) * 30.0f * f)), 0), drawRaw(mDrop[col], m);
						}
				}
			} else if (mc.kind == 4) { // ---- an assembly: an elf each side at a bench, building what comes past
				if (seen)
					for (int s = -1; s <= 1; s += 2) {
						const float bob = 1 + 0.03f * sinf(t * 5 + s), turn = 0.25f * sinf(t * 2.3f + s * 1.7f);
						const float side = mc.yaw + (s < 0 ? kPi / 2 : -kPi / 2); // facing the belt
						const V at = worldOf(mc, v(s * 770.0f, 0, s * 260.0f));
						toyFrame(m, worldOf(mc, v(s * 1000.0f, 0, s * 260.0f)), mc.yaw), drawRaw(mBench, m);
						V r, u, f;
						deerFrame(side + turn, 0, r, u, f);
						const float bm[3][4] = {{r.x, 0, f.x, at.x}, {0, bob, 0, at.y}, {r.z, 0, f.z, at.z}};
						if (mc.gnomes) { // a gnome instead, rocking as he works, cackling over the wicked toys
							const float rock = 0.08f * sinf(t * 6 + s);
							toyFrame(m, at, side + turn, rock, v(0, 0, 0), 0.05f * sinf(t * 4 + s), v(1, bob, 1)), drawRaw(mGnomeWorker, m);
							continue;
						}
						drawRaw(mWorker[s > 0], bm);
						toyFrame(m, add(at, v(0, kElfNeckY * bob, 0)), side + turn * 1.4f, -0.25f + 0.15f * sinf(t * 3 + s)), drawRaw(mWorkerHead[s > 0], m);
					}
			} else if (mc.kind == 5) { // ---- a magic tree, 15 s: sparkles into the stump, a sprout, growing tier by tier, the
				// star; an elf with an axe chops four times (chips flying, the tree shaking), it creaks, tips and falls toward
				// the belt, bounces, and is magicked into a log that floats up onto the belt; the stump left
				const float real = fmodf(t + mc.phase * 1.7f, 15.0f);
				if (real < mc.last - 5) // a new round: only if the line has room for another log
					mc.idle = items.size() >= (size_t)kItemsMax - 2;
				const bool idle = mc.idle;
				const V fwd = v(sinf(mc.yaw), 0, cosf(mc.yaw));
				const float tt = idle ? 6.0f : real; // (waiting, grown)
				const bool chopping = tt > 7.0f && tt < 9.4f;
				const float sw = chopping ? fmodf(tt - 7.0f, 0.6f) : 0; // a swing: back 0.45 s, in 0.15 s
				if (!idle) {
					if (mc.last < 12.6f && tt >= 12.6f && mc.belt >= 0)
						spawnItem(0, mc.belt, mc.s, 0);
					if (mc.last < 11.0f && tt >= 11.0f && near2 < 3000.0f * 3000.0f)
						sound(0x2839, mc.at), addPuff(add(mc.at, mul(fwd, 650)), 80);
					if (chopping && sw >= 0.45f && sw - dt < 0.45f && near2 < 2500.0f * 2500.0f)
						sound(0x3867, mc.at);
				}
				mc.last = real;
				if (!seen)
					continue;
				treeLook(mc, tt, t, [&](int k, const float (*fm)[4]) {
					SmsMesh const mesh[13] = {mStump, mTrunk, mTier[0], mTier[1], mTier[2], mStar, mWorker[0], mWorker[1], mWorkerHead[0], mWorkerHead[1], mAxe, mChip, mGnomeLumber};
					drawRaw(mesh[k], fm);
				});
				// the felled tree magicked into a log, floating up onto the belt
				if (tt >= 11.6f && tt < 12.6f && mc.belt >= 0) {
					const float k = (tt - 11.6f) / 1.0f;
					V dir;
					beltPoint(mc.belt, mc.s, &dir);
					const V from = add(add(mc.at, mul(fwd, 550)), v(0, 60, 0)), to = mc.drop;
					const float arc = fmaxf(150.0f, to.y - from.y) + 250;
					const V at = add(add(from, mul(sub(to, from), ease(k))), v(0, arc * sinf(k * kPi) * 0.6f, 0));
					toyFrame(m, at, atan2f(dir.x, dir.z), 0, v(0, 58, 0), k * 6, v(fminf(1, k * 2), fminf(1, k * 2), 1)), drawRaw(mLog, m);
					if (haveCam && puffTex)
						twinkle(glow, cam, at, 260, 8, t);
				}
				if (haveCam && puffTex) {
					if (tt < 1.4f) // sparkles swirling down into the stump
						twinkle(glow, cam, add(mc.at, v(0, 400 * (1.4f - tt), 0)), 260, 10, t);
					else if (tt < 4.8f)
						twinkle(glow, cam, add(mc.at, v(0, 500 * ease((tt - 1) / 3.4f), 0)), 300 * ease((tt - 1) / 3.4f) + 60, 10, t);
					else if (tt >= 11.2f && tt < 12.4f)
						twinkle(glow, cam, add(mc.at, mul(fwd, 600)), 550, 14, t);
				}
			} else if (mc.kind == 7) { // ---- the candy machine, 5 s: the crank turning, the sweets tumbling in the dome, a puff and
				// a ding, a sweet out of the spout, up the chute and dropped onto the belt
				const float t5 = fmodf(t + mc.phase, 5.0f);
				if (t5 < mc.last - 2) // a new round: a sweet only if the line has room
					mc.idle = items.size() >= (size_t)kItemsMax - 2;
				const V spout = worldOf(mc, v(0, 1640, 120)), over = add(mc.drop, v(0, 230, 0)), d = sub(over, spout); // (from its top: over the belt's rail)
				if (!mc.idle && mc.last < 2.0f && t5 >= 2.0f && near2 < 3000.0f * 3000.0f)
					sound(0x3867, mc.at), addPuff(worldOf(mc, v(-220, 1720, -230)), 45);
				if (!mc.idle && mc.last < 3.6f && t5 >= 3.6f && mc.belt >= 0)
					spawnItem(6, mc.belt, mc.s, mc.color), mc.color = (mc.color + 1) & 3;
				mc.last = t5;
				if (!seen)
					continue;
				const bool shown = !unseen(mc.at.x, mc.at.y + 1250, mc.at.z); // (looked for over its own solid box, which hides its foot)
				if (shown)
					toyFrame(m, mc.at, mc.yaw), api().models->draw(mCandyCab, SMS_FRAME_WORLD, 0, m), toyFrame(m, worldOf(mc, v(450, 600, 0)), mc.yaw, t * 2.4f), api().models->draw(mCandyWheel, SMS_FRAME_WORLD, 0, m);
				for (int k = 0; k < 11; k++) { // sweets tumbling under the dome
					const float a = t * (1.3f + 0.35f * (k % 3)) + k * 0.57f, r = 70 + (k * 53) % 170;
					const float y = 1120 + (k % 4) * 38 + 45 * sinf(t * 3.1f + k * 1.7f);
					toyFrame(m, worldOf(mc, v(r * cosf(a), y, r * sinf(a))), a * 2, t * 2 + k), drawRaw(mCandyBall[k & 3], m);
				}
				const float len = sqrtf(dot(d, d)), hy = atan2f(d.x, d.z), pt = atan2f(sqrtf(d.x * d.x + d.z * d.z), d.y);
				toyFrame(m, spout, hy, pt, v(0, 0, 0), 0, v(1, len, 1)), drawRaw(mCandyChute, m);
				if (!mc.idle && t5 > 2.0f && t5 < 3.6f) { // the sweet out of the spout, up the chute and off its end
					V at;
					if (t5 < 3.4f)
						at = add(add(spout, mul(d, ease((t5 - 2.0f) / 1.4f))), v(0, 30, 0));
					else {
						const float k = (t5 - 3.4f) / 0.2f;
						at = add(over, v(0, 30 - 230 * k * k, 0));
					}
					toyFrame(m, at, hy + t * 2, 0), drawRaw(mCandyItem[mc.color & 3], m);
				}
				if (haveCam && puffTex)
					twinkle(glow, cam, worldOf(mc, v(0, 1200, 0)), 320, 6, t, 20);
			} else { // ---- a plastic pool: bubbling; the ladle scoops, pours on the belt, comes back; filling again; 9 s
				const float t9 = fmodf(t + mc.phase * 1.3f, 9.0f);
				if (t9 < mc.last - 4) // a new round: a scoop only if the line has room
					mc.idle = items.size() >= (size_t)kItemsMax - 2;
				const float tt = mc.idle ? 6.0f : t9; // (resting this round)
				if (!mc.idle && mc.last < 3.5f && tt >= 3.5f && mc.belt >= 0)
					spawnItem(2, mc.belt, mc.s, mc.color);
				mc.last = t9;
				const float level = tt < 0.7f ? 0 : tt < 1.2f ? -40 * (tt - 0.7f) / 0.5f : tt < 3.8f ? -40 : tt < 7.5f ? -40 + 40 * (tt - 3.8f) / 3.7f : 0;
				const float surf = mc.at.y + 96 + level;
				const float dx = p.position.x - mc.at.x, dz = p.position.z - mc.at.z;
				if (canHurt && !down && dx * dx + dz * dz < 380 * 380 && p.position.y < surf + 40 && p.position.y > surf - 120) // hot!
					toyHit(p, mc.at);
				if (!seen)
					continue;
				toyFrame(m, mc.at, 0), drawRaw(mRim, m);
				toyFrame(m, v(mc.at.x, surf, mc.at.z), t * 0.3f), drawRaw(mSurf[mc.color], m);
				for (int k = 0; k < 4; k++) { // bubbles growing and popping
					const float bt = fmodf(t * 0.8f + k * 0.37f + mc.phase, 1.0f), a = k * 1.9f + mc.phase, r = 80 + k * 70.0f;
					toyFrame(m, v(mc.at.x + r * cosf(a), surf - 50, mc.at.z + r * sinf(a)), 0, 0, v(0, 0, 0), 0, v(bt * 0.6f, bt * 0.5f, bt * 0.6f)), drawRaw(mBlob[mc.color], m);
				}
				// the ladle: resting over the pool, dipping in, over to the belt, tipping, and back
				const V home = add(mc.at, v(0, 420 + 30 * sinf(t * 1.5f), 0)), over = add(mc.drop, v(0, 380, 0));
				V at = home;
				float tip = 0;
				bool full = false;
				if (tt < 1.5f)
					at = add(home, v(0, (tt < 0.7f ? -ease(tt / 0.7f) : -1 + ease((tt - 0.7f) / 0.8f)) * (home.y - surf + 40), 0)), full = tt > 0.7f;
				else if (tt < 3.3f) {
					const float k = ease((tt - 1.5f) / 1.8f);
					at = add(add(home, mul(sub(over, home), k)), v(0, 260 * sinf(k * kPi), 0)), full = true;
				} else if (tt < 3.8f)
					at = over, tip = sinf((tt - 3.3f) / 0.5f * kPi) * 1.6f, full = tt < 3.5f;
				else if (tt < 5.3f) {
					const float k = ease((tt - 3.8f) / 1.5f);
					at = add(add(over, mul(sub(home, over), k)), v(0, 200 * sinf(k * kPi), 0));
				}
				const float face = atan2f(mc.drop.x - mc.at.x, mc.drop.z - mc.at.z);
				toyFrame(m, at, face + kPi, tip), drawRaw(mLadle, m);
				if (full)
					toyFrame(m, add(at, v(0, -10, 0)), 0, 0, v(0, 0, 0), 0, v(0.9f, 0.7f, 0.9f)), drawRaw(mBlob[mc.color], m);
				if (haveCam && puffTex) {
					twinkle(glow, cam, add(at, v(0, 40, 0)), 160, 5, t, 18);
					if (tt > 3.8f && tt < 7.5f)
						twinkle(glow, cam, v(mc.at.x, surf, mc.at.z), 380, 9, t);
				}
			}
		}
		// ---- unfinished parts fed onto the line's first belt now and then (logs, sawn wood, plastic, stamped parts),
		// so there is always something to dodge (the trees, pools and candy machine have room kept for them)
		if (feedClock < 0 || feedClock > now)
			feedClock = now;
		if (now - feedClock > 1.4) {
			feedClock = now;
			int start = -1;
			for (size_t i = 0; i < belts.size() && start < 0; i++)
				if (i < beltPrev.size() && beltPrev[i] < 0)
					start = (int)i;
			const int kinds[4] = {0, 2, 1, 3};
			// now and then a row right across the belt (its three lanes): no way round, only over (Allebale)
			if (start >= 0 && ++feedCount % 4 == 0 && items.size() + 3 < (size_t)kItemsMax - 10) {
				const int kind = kinds[(int)(frand(itemSeed) * 4) & 3];
				for (int l = -1; l <= 1; l++) {
					spawnItem(kind, start, 0, (int)(frand(itemSeed) * 4));
					items.back().lane = l * 360.0f, items.back().row = true, items.back().at = itemPoint(items.back(), 0);
				}
			} else if (start >= 0 && items.size() < (size_t)kItemsMax - 10)
				spawnItem(kinds[(int)(frand(itemSeed) * 4) & 3], start, 0, (int)(frand(itemSeed) * 4));
		}
		// ---- what rides the belts
		for (size_t i = 0; i < items.size();) {
			Item& it = items[i];
			V dir = v(0, 0, 1);
			if (it.fall > 0) { // off the last belt: falling (into the sack), gone when it lands
				it.fall += dt, it.vel.y -= 2600 * dt, it.at = add(it.at, mul(it.vel, dt)), it.spin += dt * 3;
				if (it.fall > 2.0f || (it.vel.y < 0 && groundBelow(it.at, 40) > it.at.y)) {
					items[i] = items.back(), items.pop_back();
					continue;
				}
			} else if (moveItem(it, kBeltSpeed * dt, true))
				it.at = itemPoint(it, it.s, &dir);
			else
				dir = norm(it.vel);
			if (it.kind == 5) { // julmust: Mario touching it drinks it (faster for a minute)
				const float dx = p.position.x - it.at.x, dz = p.position.z - it.at.z, dy = p.position.y - it.at.y;
				if (dx * dx + dz * dz < 130 * 130 && dy > -150 && dy < 330) {
					julmust = 60, sound(0x3867, it.at), addPuff(add(it.at, v(0, 150, 0)), 50);
					items[i] = items.back(), items.pop_back();
					continue;
				}
			} else if (it.kind == 6) { // a sweet: harmless
			} else { // touching it hurts Mario (in its own frame: across, along, up)
				const float hy = it.fall > 0 ? 0 : atan2f(dir.x, dir.z), dx = p.position.x - it.at.x, dz = p.position.z - it.at.z;
				const float lx = cosf(hy) * dx - sinf(hy) * dz, lz = sinf(hy) * dx + cosf(hy) * dz, ly = p.position.y - it.at.y;
				// (each its model's own size: the boxes were bigger than the models, Allebale)
				static const float kBox[5][3] = {{58, 256, 116}, {70, 240, 95}, {70, 70, 125}, {100, 190, 100}, {0, 0, 0}}; // half across, half along, high
				float bx = kBox[it.kind][0], bz = kBox[it.kind][1], bh = kBox[it.kind][2], cx = 0;
				if (it.kind == 4) { // a toy: as far as it is built
					const float toy[3][3] = {{38, 75, 252}, {49, 175, 318}, {70, 70, 300}};
					bx = toy[it.toy][0], bz = toy[it.toy][1], bh = toy[it.toy][2] * (it.built >= 1 ? 1 : 0.3f + 0.7f * it.built);
					if (it.tip > 0.5f) { // fallen over: lying across to the side it fell, low
						const float side = it.luck * 100 - floorf(it.luck * 100) < 0.5f ? 1.0f : -1.0f;
						cx = -side * bh * 0.5f, bh = bx * 2 + 10, bx = toy[it.toy][2] * 0.5f;
					}
				}
				if (it.row && it.fall <= 0) // a row: right across the belt (its middle at -lane from this one)
					cx = -it.lane, bx = 600;
				if (canHurt && !down && fabsf(lx - cx) < bx + 30 && fabsf(lz) < bz + 30 && ly > -120 && ly < bh)
					it.fall > 0 ? toyHit(p, it.at) : beltHit(p, it.at, dir);
			}
			const float idx = p.position.x - it.at.x, idz = p.position.z - it.at.z;
			const bool farItem = idx * idx + idz * idz > 3000.0f * 3000.0f; // far off: a toy as its biggest piece only
			if (!tooFar(it.at.x, it.at.z) && !unseen(it.at.x, it.at.y + 80, it.at.z)) {
				const float yaw = it.fall > 0 ? atan2f(it.vel.x, it.vel.z) : atan2f(dir.x, dir.z);
				const float pitch = it.fall > 0 ? it.spin : -atan2f(dir.y, sqrtf(dir.x * dir.x + dir.z * dir.z));
				// a finished toy fallen over now and then (a tenth; of the gnomes' wicked ones, more), toppling onto its side
				if (it.kind == 4 && it.built >= 1 && it.fall <= 0 && (it.evil ? it.luck >= 0.4f && it.luck < 0.58f : it.luck > 0.9f))
					it.tip = fminf(1, it.tip + dt * 2.5f);
				const float tipped = it.kind == 4 ? ease(it.tip) : 0, lie = it.toy == 0 ? 28.0f : it.toy == 1 ? 52.0f : 72.0f;
				const V at = add(it.at, v(0, 3 + lie * tipped, 0));
				toyFrame(m, at, yaw, pitch, v(0, 0, 0), tipped * kPi / 2 * (it.luck * 100 - floorf(it.luck * 100) < 0.5f ? 1 : -1));
				if (it.kind == 5) {
					toyFrame(m, at, yaw + t * 1.5f, 0);
					drawRaw(mJulmust, m);
				} else if (it.kind == 6)
					drawRaw(mCandyItem[it.color & 3], m);
				else if (it.kind == 0)
					drawRaw(mLog, m);
				else if (it.kind == 1)
					drawRaw(mCut, m);
				else if (it.kind == 2)
					drawRaw(mBlob[it.color], m);
				else if (it.kind == 3)
					drawRaw(mParts[it.color], m);
				else {
					const int n = it.toy == 0 ? 7 : it.toy == 1 ? 5 : 3;
					const float bn = it.built * n;
					const int shown = it.built >= 1 ? n : (int)bn;
					for (int k = 0; k <= shown && k < n; k++) {
						if (farItem && k != (it.toy == 0 ? 2 : 0) && it.built >= 1)
							continue;
						float pm[3][4];
						memcpy(pm, m, sizeof pm);
						if (k == shown) { // the next piece, coming from an elf's hands
							const float f = (bn - shown - 0.45f) / 0.55f;
							if (f <= 0)
								break;
							const float sd = (k % 2 ? 770.0f : -770.0f);
							const V from = add(at, v(cosf(yaw) * sd, 90, -sinf(yaw) * sd));
							toyFrame(pm, add(add(from, mul(sub(at, from), f)), v(0, 150 * sinf(f * kPi) - 90 * (1 - f), 0)), yaw, pitch);
						}
						SmsMesh piece = 0;
						if (it.toy == 0) {
							SmsMesh const painted[7] = {tsLeg[0], tsLeg[1], tsBody, tsArm[0], tsArm[1], tsHead, tsHat};
							piece = it.evil ? mEvilSoldier[it.painted][k] : it.painted ? painted[k] : mPlainSoldier[k];
						} else if (it.toy == 1)
							piece = it.evil ? mEvilHorse[it.painted][k] : mHorse[it.painted][k];
						else {
							SmsMesh const painted[3] = {jBox, jSpring, jHead};
							piece = it.evil ? mEvilJack[it.painted][k] : it.painted ? painted[k] : mPlainJack[k];
							if (k > 0) { // the spring and the head on top of the box
								float q[3][4];
								memcpy(q, m, sizeof q);
								for (int r = 0; r < 3; r++) // (up the box's own up: whether it stands or lies)
									q[r][3] += m[r][1] * (120 + (k == 2 ? 100 : 0));
								if (k == shown)
									memcpy(q[0] + 3, pm[0] + 3, sizeof(float)), memcpy(q[1] + 3, pm[1] + 3, sizeof(float)), memcpy(q[2] + 3, pm[2] + 3, sizeof(float));
								memcpy(pm, q, sizeof pm);
							}
						}
						drawRaw(piece, pm);
					}
				}
			}
			i++;
		}
		if (!glow.empty() && api().models->draw_textured)
			api().models->draw_textured(&glow[0], (int)glow.size(), puffTex, SMS_BLEND_ADD);
	}

	// ==== ice hockey: where a level puts invisible coins "Hockey center", "Hockey side" and "Hockey end" (the rink: its
	// middle and the ends of its two half-axes, an oval), "Hockey goal 1" and "Hockey goal 2" (the goals' mouths, 1
	// Mario's own) and "Hockey referee" (where the elf stands who starts the game), and a Shine named "Hockey Shine"
	// (kept out of reach). Mario and two elves and an elf in goal against three toy soldiers and a soldier in goal,
	// three periods of 120 s; B shoots (FLUDD is off in such a stage). Won, the Shine comes to Mario.
	struct HPlayer {
		int team; // 0 the elves (Mario's), 1 the soldiers
		bool goalie;
		V at, vel;
		float yaw, cool, phase;
		int lane;
		float down, wind, windFor, lunge, tackleCool; // knocked down; winding up a shot (and how long); lunging
		float spin = 0; // tackled: spinning round (a soldier), so long still
		int lungeAt = -1; // a soldier's tackle: at whom (-2 Mario)
		float downFor = 1; // knocked down: for how long in all
		V lastMark;
		float markT;
	};
	std::vector<HPlayer> hp;
	bool hockeyHere = false, hkFluddOff = false, hkShoot = false, hkHeldB = false;
	// the buttons in a game (B shoots, held for a harder shot; A held skates a little faster for a while)
	bool hkBtnX = false, hkBtnA = false, hkPressB = false, hkWasX = false, hkByGoalie = false;
	// teleports a level places (teleports.h; the same as the Teleport Markers mod's, which does them when it's loaded)
	Teleports teleports;
	// the game's own characters and small enemies left undrawn far from the camera (npc_draw_distance.h; the same as the NPC Draw
	// Distance mod's, which leaves it to this one when both are loaded: this one draws Santa hats on them)
	NpcDrawDistance npcView;
	void npcViewTick(const SmsCamera* cam)
	{
		if (!cam)
			return;
		const int k = setting("npc_draw_distance", 60);
		if (npcView.tick(&api(), k * 1000.0f, cam->position, api().core->time(), [this](SmsObject o) {
			    return o == santaObj || isDeer(o) || isElf(o) || o == hkGoalieObj[0] || o == hkGoalieObj[1];
		    }))
			for (size_t i = 0; i < npcView.shown.size(); i++)
				bare.erase(npcView.shown[i]); // its own hat back on with the rest: left off again for the Santa hat
	}
	bool teleportMod() const { return api().core && api().core->is_loaded && api().core->is_loaded("teleport-markers"); }
	float hkBoostCool = 0;
	float hkCharge = 0, hkStamina = 2.0f, hkLunge = 0, hkTackleCool = 0, hkMarioDown = 0;
	bool hkPressTackle = false, hkHeldX = false;
	float hkStealCool = 0;
	V hkMarioLast, hkMarioMark;
	float hkMarioSpeed = 0, hkMarioMarkT = 0;
	struct SkateMark {
		V a, b;
		float life;
	};
	std::vector<SkateMark> marks;
	SmsMesh mSkates = 0, mMarioSkate[2] = {}, mStickMario = 0;
	int hockeyLooks = 0, hkState = 0, hkPeriod = 0, hkScore[2] = {0, 0}, hkOwner = -1; // owner: -1 loose, -2 Mario, else a player
	int hkFo = 0, hkFoCount = 0; // the faceoff: 1 waiting for the drop, 2 dropped (X first wins it)
	float hkFoT = 0;
	bool hkFoWasX = false, hkFoSwallow = false;
	float hkClock = 0, hkPause = 0, hkMsgT = 0, hkMarioCool = 0, hkFree = 0, hkShineBring = 0;
	const char* hkMsg = "";
	char hkMsgBuf[256];
	V hkC, hkG[2], hkPuck, hkPuckVel, hkRef;
	float hkRX = 2000, hkRZ = 3400, hkIce = 0;
	int hkLastTouch = -1;
	SmsObject hkShine = 0;
	SmsMesh mHkAim = 0, mHkPassMark = 0;
	float hkMarioYaw = 0;
	SmsMesh mStick = 0, mPuck = 0, mHkElf[2] = {}, mHkElfHead[2] = {}, mGoalieHat[2] = {};
	int hkHatLogs = 0;
	SmsObject hkGoalieObj[2] = {0, 0}; // the goalies: Piantas the level puts ("Goalie 1", the elves'; "Goalie 2")
	double hkClockT = -1;
	static const int kHkW = 350; // a goal's mouth: half its width (narrower, Dec 12: the level's goals made so too)
	// the game's own sounds for hockey (MSound's ids)
	static const uint32_t kSndShot = 0x1818, kSndSlap = 0x181A, kSndBoards = 0x384E, kSndPost = 0x193A, kSndGoal = 0x3809, kSndGo = 0x4851,
	                      kSndTackle = 0x180E, kSndCheck = 0x195A, kSndHurry = 0x4036, kSndWin = 0x484D, kSndLose = 0x484B, kSndPeriod = 0x484A;
	// ---- hockey's own sounds, made here (Allebale, Dec 11: more sound in the match): the referee's whistle, the arena's
	// buzzer and goal horn, an organ's "charge!" as a period starts, skates scraping the ice as Mario stops or turns hard
	// (and hissing as he strides), the goalie's pads stopping a shot
	enum { kHkWhistle, kHkWhistleLong, kHkBuzzer, kHkHorn, kHkOrgan, kHkSlap, kHkPass, kHkPad, kHkClips };
	std::vector<int16_t> hkClip[kHkClips];
	void hkMake(int kind)
	{
		std::vector<float> f;
		const float sr = (float)kSfxRate;
		unsigned seed = 1234u + kind * 77u;
		auto noise = [&]() { seed = seed * 1664525u + 1013904223u; return ((seed >> 9) & 0xFFFF) / 32768.0f - 1.0f; };
		auto env = [](float t, float len, float att, float rel) { return fminf(1.0f, fminf(t / att, (len - t) / rel)); };
		if (kind == kHkWhistle || kind == kHkWhistleLong) { // a pea whistle: a high note trilling, breath through it
			const float len = kind == kHkWhistle ? 0.42f : 1.15f;
			f.resize((size_t)(len * sr));
			double ph = 0;
			float lp = 0;
			for (size_t i = 0; i < f.size(); i++) {
				const float t = i / sr, trill = sinf(2 * kPi * 41 * t);
				ph += (2850 + 90 * trill) / sr;
				const float tone = sinf((float)(2 * kPi * ph)) + 0.25f * sinf((float)(4 * kPi * ph));
				lp += (noise() - lp) * 0.5f;
				f[i] = (tone * (0.72f + 0.28f * trill) + 0.12f * lp) * env(t, len, 0.012f, 0.06f) * 0.55f;
			}
		} else if (kind == kHkBuzzer) { // the arena's buzzer: harsh and long
			const float len = 1.4f;
			f.resize((size_t)(len * sr));
			float lp = 0;
			for (size_t i = 0; i < f.size(); i++) {
				const float t = i / sr;
				const float sq = (fmodf(t * 147, 1) < 0.5f ? 1.0f : -1.0f) + 0.7f * (fmodf(t * 221, 1) < 0.5f ? 1.0f : -1.0f);
				lp += (sq - lp) * 0.35f;
				f[i] = lp * env(t, len, 0.006f, 0.05f) * 0.32f;
			}
		} else if (kind == kHkHorn) { // the goal horn: a deep chord, swelling, ringing round the arena
			const float len = 2.4f;
			f.resize((size_t)(len * sr));
			const float hz[3] = {98, 123.5f, 146.8f};
			float ph[3] = {0, 0, 0}, lp = 0, lp2 = 0;
			for (size_t i = 0; i < f.size(); i++) {
				const float t = i / sr;
				float x = 0;
				for (int k = 0; k < 3; k++)
					ph[k] = fmodf(ph[k] + hz[k] * (1 + 0.004f * sinf(2 * kPi * 5 * t)) / sr, 1.0f), x += 2 * ph[k] - 1;
				lp += (x - lp) * 0.12f, lp2 += (lp - lp2) * 0.2f;
				f[i] = lp2 * env(t, len, 0.09f, 0.45f) * 0.28f;
			}
		} else if (kind == kHkOrgan) { // the organ: G C E G - E G, "charge!"
			const float notes[6][2] = {{392.0f, 0.15f}, {523.3f, 0.15f}, {659.3f, 0.15f}, {784.0f, 0.3f}, {659.3f, 0.15f}, {784.0f, 0.65f}};
			const float bars[5][2] = {{1, 1}, {2, 0.8f}, {3, 0.5f}, {4, 0.4f}, {8, 0.25f}}; // drawbars: harmonic, loudness
			for (int n = 0; n < 6; n++) {
				const size_t start = f.size(), len = (size_t)(notes[n][1] * sr);
				f.resize(start + len);
				for (size_t i = 0; i < len; i++) {
					const float t = i / sr, gt = (start + i) / sr;
					float x = 0;
					for (int b = 0; b < 5; b++)
						x += bars[b][1] * sinf(2 * kPi * notes[n][0] * bars[b][0] * t);
					f[start + i] = x * (0.8f + 0.2f * sinf(2 * kPi * 6.5f * gt)) * env(t, notes[n][1], 0.008f, 0.04f) * 0.16f;
				}
			}
		} else if (kind == kHkSlap || kind == kHkPass) { // the stick on the puck: a sharp crack, a wooden knock under it
			const float len = kind == kHkSlap ? 0.16f : 0.1f;
			f.resize((size_t)(len * sr));
			float y1 = 0, x1 = 0;
			for (size_t i = 0; i < f.size(); i++) {
				const float t = i / sr, n = noise();
				y1 = 0.6f * (y1 + n - x1), x1 = n; // the crack: bright
				const float crack = y1 * expf(-t * (kind == kHkSlap ? 70.0f : 110.0f));
				const float knock = sinf(2 * kPi * 620 * t) * expf(-t * 45) + 0.6f * sinf(2 * kPi * 1750 * t) * expf(-t * 90);
				f[i] = (0.9f * crack + 0.55f * knock) * (kind == kHkSlap ? 0.9f : 0.6f);
			}
		} else if (kind == kHkPad) { // a shot into the goalie's pads: a soft, heavy thump
			const float len = 0.2f;
			f.resize((size_t)(len * sr));
			float lp = 0;
			for (size_t i = 0; i < f.size(); i++) {
				const float t = i / sr;
				lp += (noise() - lp) * 0.08f;
				f[i] = (0.8f * sinf(2 * kPi * (85 - 120 * t) * t) + 1.5f * lp) * expf(-t * 22) * 0.55f;
			}
		}
		toClip(f, hkClip[kind], 20, 200);
	}
	void hkSound(int kind, float volume)
	{
		if (!canClip())
			return;
		if (hkClip[kind].empty())
			hkMake(kind);
		api().audio->play_clip(&hkClip[kind][0], (int)hkClip[kind].size(), kSfxRate, volume);
	}
	float hkHornT = 0, hkOrganT = 0;
	static uint32_t hkCheer(float r) { return r < 0.5f ? 0x8873u : 0x8878u; }                     // Piantas laughing
	static uint32_t hkBoo(float r) { return r < 0.33f ? 0x886Cu : r < 0.66f ? 0x8869u : 0x8868u; } // displeased, cross, disgusted
	float hkSwing = 0, hkSwingPower = 0, hkCrowd = 0; // Mario's stick's follow-through; the crowd's cheering or booing left
	bool hkCrowdCheer = true;
	int hkHurryLast = -1;
	static void hockeyStick(Mesh& m)
	{
		m.cylinder(v(10, 100, 24), v(28, 10, 140), 6, 6, kRifleWood, 6);
		m.cylinder(v(28, 10, 140), v(-30, 6, 165), 9, 9, Rgb{30, 30, 34}, 6);
		m.cylinder(v(14, 86, 45), v(17, 74, 64), 7, 7, Rgb{30, 30, 34}, 6); // tape on the grip
	}
	static void hockeyPuck(Mesh& m) { m.cylinder(v(0, 0, 0), v(0, 16, 0), 30, 30, Rgb{20, 20, 24}, 14); }
	// the shot's mark: a red ring standing on the goal line (with a dot in it); the pass's: a yellow arrow, pointing down
	static void hockeyAim(Mesh& m) { m.torus(0, 46, 7, Rgb{230, 30, 30}, 24, 6), m.sphere(v(0, 0, 0), 10, Rgb{255, 60, 60}, 8, 6); }
	static void hockeyPassMark(Mesh& m) { m.cylinder(v(0, 0, 0), v(0, 45, 0), 0, 32, Rgb{255, 220, 40}, 12), m.cylinder(v(0, 45, 0), v(0, 95, 0), 13, 13, Rgb{255, 220, 40}, 10); }
	bool hkInside(V p, float inset) const
	{
		const float dx = (p.x - hkC.x) / (hkRX - inset), dz = (p.z - hkC.z) / (hkRZ - inset);
		return dx * dx + dz * dz <= 1;
	}
	V hkClamp(V p, float inset) const
	{
		const float dx = (p.x - hkC.x) / (hkRX - inset), dz = (p.z - hkC.z) / (hkRZ - inset), r = sqrtf(dx * dx + dz * dz);
		if (r <= 1)
			return p;
		return v(hkC.x + (p.x - hkC.x) / r, p.y, hkC.z + (p.z - hkC.z) / r);
	}
	// a goal's direction from the middle (into its net): +1 or -1 along z
	float hkSide(int g) const { return hkG[g].z > hkC.z ? 1.0f : -1.0f; }
	void hkFaceoff(bool moveMario = true)
	{
		hkPuck = v(hkC.x, hkIce, hkC.z), hkPuckVel = v(0, 0, 0), hkOwner = -1, hkFree = 0, hkPause = 1.8f, hkLastTouch = -1, hkFo = 0;
		for (size_t i = 0; i < hp.size(); i++) {
			HPlayer& h = hp[i];
			const float s = hkSide(h.team); // its own goal's side
			if (h.goalie)
				h.at = add(hkG[h.team], v(0, 0, -s * 140));
			else
				h.at = v(hkC.x + (h.lane - 1) * 650.0f, hkIce, hkC.z + s * (h.lane == 1 ? 260.0f : 700.0f));
			h.vel = v(0, 0, 0), h.yaw = s > 0 ? kPi : 0, h.cool = 0.5f;
		}
		if (moveMario && player().set_position) { // Mario at the faceoff, his own side
			SmsVec3 at = {hkC.x - 300, hkIce + 5, hkC.z + hkSide(0) * 260};
			player().set_position(&at);
		}
		hkMsg = N_("Ready..."), hkMsgT = 1.8f;
	}
	// a goalie the level made a Pianta: it put where he is, turned his way, a bigger stick in its hands
	bool hkPutGoalie(const HPlayer& h)
	{
		SmsObject o = hkGoalieObj[h.team];
		if (!o || !SMS_API_HAS(&api(), actor) || api().actor->size < offsetof(SmsActorApi, set_yaw) + sizeof(void*) || !api().actor->set_position)
			return false;
		SmsVec3 at = {h.at.x, h.at.y, h.at.z};
		api().actor->set_position(o, &at);
		if (api().actor->set_yaw)
			api().actor->set_yaw(o, h.yaw * 57.29578f);
		float m[3][4];
		if (!bare.count(o) && partsHave(offsetof(SmsPartsApi, hide_worn) + sizeof(void*)))
			bareHead(o, 1), bare.insert(o);
		if (parts->joint(o, "kubi", m)) // its team's hat (the Piantas' Santa hats leave the goalies alone)
			draw(mGoalieHat[h.team], m);
		else { // (its head's joint not to be had: over where its head is, the hat's x up)
			const float sy = sinf(h.yaw), cy = cosf(h.yaw);
			const float hm[3][4] = {{0, -sy, cy, h.at.x}, {1, 0, 0, h.at.y + 210}, {0, -cy, -sy, h.at.z}};
			draw(mGoalieHat[h.team], hm);
			if (hkHatLogs < 2)
				hkHatLogs++, info("hockey: a goalie's head joint not found; its hat over where it stands");
		}
		toyFrame(m, h.at, h.yaw, h.cool > 0.3f ? -0.5f : 0, v(0, 0, 0), 0, v(1.8f, 1.8f, 1.8f)), draw(mStick, m);
		return true;
	}
	void hkFludd(int has)
	{
		if (SMS_API_HAS(&api(), player) && player().size >= offsetof(SmsPlayerApi, set_fludd) + sizeof(void*) && player().set_fludd)
			player().set_fludd(has), hkFluddOff = !has;
	}
	void hkStart()
	{
		hkState = 1, hkPeriod = 1, hkScore[0] = hkScore[1] = 0, hkClock = 60, hkShineBring = 0;
		hkFaceoff();
		hkFludd(0);
		hkSound(kHkOrgan, 0.8f);
	}
	bool hkRefereeAt(SmsObject npc)
	{
		SmsVec3 at;
		if (!hockeyHere || !game().object_position || !game().object_position(npc, &at))
			return false;
		const float dx = at.x - hkRef.x, dz = at.z - hkRef.z;
		return dx * dx + dz * dz < 300 * 300;
	}
	void hkShootPuck(V dir, float speed, int who)
	{
		const float l = sqrtf(dir.x * dir.x + dir.z * dir.z);
		if (l < 0.001f)
			return;
		hkPuckVel = v(dir.x / l * speed, 0, dir.z / l * speed), hkOwner = -1, hkFree = 0.25f, hkLastTouch = who;
		sound(speed > 2800 ? kSndSlap : kSndShot, hkPuck);
		hkSound(speed > 2400 ? kHkSlap : kHkPass, fminf(1.0f, 0.45f + speed / 5000.0f)); // the stick on the puck: a crack (Allebale)
	}
	// Mario knocked down on the ice by a check or a tackle (no harm done: just hockey); the puck off his stick
	void hkKnockMario(const SmsPlayer& p, V from, float shove = 140)
	{
		const float dx = p.position.x - from.x, dz = p.position.z - from.z, l = sqrtf(dx * dx + dz * dz) + 0.01f;
		// a big hit (NHL 94, Allebale, Dec 12): pushed along the way he was hit and knocked off his feet (no harm done)
		if (player().set_position && game().out_of_walls) {
			SmsVec3 want = {p.position.x + dx / l * shove, p.position.y, p.position.z + dz / l * shove}, out = want;
			game().out_of_walls(&want, 60.0f, &out, nullptr);
			player().set_position(&out);
		}
		if (player().set_yaw)
			player().set_yaw(atan2f(-dx, -dz) * 57.29578f);
		if (player().set_status)
			player().set_status(0x208B3, 0); // (knocked back, as when hurt, but no health lost)
		if (player().set_forward_speed)
			player().set_forward_speed(-30.0f);
		if (player().set_velocity) {
			SmsVec3 kb = p.velocity;
			kb.y = 28.0f;
			player().set_velocity(&kb);
		}
		hkMarioDown = 1.2f;
		hkSound(kHkPad, 0.8f);
		if (hkOwner == -2)
			hkOwner = -1, hkPuckVel = v(dx / l * 500, 0, dz / l * 500), hkFree = 0.6f, hkLastTouch = -2;
		sound(kSndCheck, add(from, v(0, 60, 0))), addPuff(add(v(p.position.x, hkIce, p.position.z), v(0, 40, 0)), 25);
	}
	// a player knocked down (a check or a tackle): down a while, the puck off his stick
	// how likely skating into him knocks him over (a check, NHL 94's big hit): as a tackle by where it comes from (never
	// from behind), and the faster the checker the likelier
	float hkCheckChance(V checker, float speed, V at, float yaw) const
	{
		const int way = hkTackleFrom(checker, at, yaw);
		return way == 0 ? 0.0f : fminf(0.9f, hkTackleChance(way) * fminf(1.0f, speed / 1300.0f));
	}
	// knocked flat on the ice (NHL 94's big hit): sliding off the way he was hit, the harder the further and longer, then up
	void hkKnockDown(int i, V from, float strength)
	{
		HPlayer& h = hp[i];
		if (h.down > 0)
			return;
		h.down = h.downFor = 1.1f + 0.5f * fminf(1.5f, strength), h.wind = 0, h.lunge = 0;
		const V away = sub(h.at, from);
		const float l = sqrtf(away.x * away.x + away.z * away.z) + 0.01f;
		h.vel = v(away.x / l * (600 + 450 * strength), 0, away.z / l * (600 + 450 * strength));
		if (hkOwner == i)
			hkOwner = -1, hkPuckVel = v(away.x / l * 600, 0, away.z / l * 600), hkFree = 0.4f, hkLastTouch = i;
		sound(kSndCheck, h.at), addPuff(add(h.at, v(0, 40, 0)), 25);
	}
	// tackled (Allebale, Dec 11: tackles back, the soldiers spinning round): knocked off his line, the puck loose, a soldier
	// spun round twice as he staggers
	// where a tackle comes from, as the one tackled faces (Allebale, Dec 11): 0 from behind (it never works), 1 head on,
	// 2 angled in from the front, 3 alongside, shoulder to shoulder (it pins him or steers him toward the boards)
	static int hkTackleFrom(V tackler, V at, float yaw)
	{
		const float dx = tackler.x - at.x, dz = tackler.z - at.z, l = sqrtf(dx * dx + dz * dz) + 0.01f;
		const float c = (dx * sinf(yaw) + dz * cosf(yaw)) / l; // 1: in front of him
		return c > 0.9f ? 1 : c > 0.26f ? 2 : c > -0.26f ? 3 : 0;
	}
	static float hkTackleChance(int from) { return from == 2 ? 0.85f : from == 3 ? 0.8f : from == 1 ? 0.8f : 0.0f; /* (head on as alongside: Allebale) */ }
	// a tackle that misses (from behind it never works): bounced off him
	void hkTackleMiss(V at) { sound(kSndCheck, at), hkSound(kHkPad, 0.35f); }
	void hkTackle(int i, V from, int way = 2)
	{
		HPlayer& h = hp[i];
		if (h.down > 0)
			return;
		hkKnockDown(i, from, 1.2f);
		h.tackleCool = 1.5f;
		if (way == 3) { // alongside: shoved sideways hard, toward the boards, pinned there a while if they're near
			const V away = sub(h.at, from);
			const float l = sqrtf(away.x * away.x + away.z * away.z) + 0.01f;
			h.vel = v(away.x / l * 1000, 0, away.z / l * 1000);
			if (!hkInside(add(h.at, mul(away, 450 / l)), 90))
				h.down = h.downFor = 2.0f;
		}
		if (h.team == 1)
			h.spin = 0.9f;
		hkSound(kHkPad, 0.7f), sound(kSndTackle, h.at);
	}
	// the best team mate for i to pass to: open (no one of the other side near him or across the puck's way), the further
	// up the ice the better; none worth it: false
	bool hkPassTo(size_t i, V& to)
	{
		const HPlayer& h = hp[i];
		const float s = hkSide(h.team);
		std::vector<V> them;
		for (const HPlayer& o : hp)
			if (o.team != h.team && !o.goalie && o.down <= 0)
				them.push_back(o.at);
		if (h.team == 1)
			them.push_back(hkMarioAt);
		float best = -1e9f;
		bool found = false;
		for (size_t j = 0; j < hp.size(); j++) {
			const HPlayer& t = hp[j];
			if (j == i || t.team != h.team || t.goalie || t.down > 0)
				continue;
			const V d = sub(t.at, h.at);
			const float dl = sqrtf(d.x * d.x + d.z * d.z);
			if (dl < 300 || dl > 2600)
				continue;
			float open = 1e9f;
			bool blocked = false;
			for (const V& o : them) {
				const float ox = o.x - t.at.x, oz = o.z - t.at.z;
				open = fminf(open, sqrtf(ox * ox + oz * oz));
				const float px = o.x - h.at.x, pz = o.z - h.at.z, along = (px * d.x + pz * d.z) / dl;
				if (along > 0 && along < dl && fabsf(px * d.z - pz * d.x) / dl < 150)
					blocked = true;
			}
			if (blocked || open < 280)
				continue;
			const float score = fminf(open, 900.0f) + 0.6f * (h.at.z - t.at.z) * s;
			if (score > best)
				best = score, to = t.at, found = true;
		}
		return found;
	}
	// is the way from `a` to `b` clear of the other side (but their goalie)?
	bool hkClear(const HPlayer& h, V a, V b)
	{
		const V d = sub(b, a);
		const float dl = sqrtf(d.x * d.x + d.z * d.z) + 0.01f;
		for (const HPlayer& o : hp) {
			if (o.team == h.team || o.goalie || o.down > 0)
				continue;
			const float px = o.at.x - a.x, pz = o.at.z - a.z, along = (px * d.x + pz * d.z) / dl;
			if (along > 0 && along < dl && fabsf(px * d.z - pz * d.x) / dl < 110)
				return false;
		}
		return true;
	}
	V hkMarioAt = {0, 0, 0};
	// the elf X passes to: the one most the way Mario faces (nearer a little better); -1 none
	int hkPassPick(V mario, V mfwd) const
	{
		int best = -1;
		float bestScore = -1e9f;
		for (size_t i = 0; i < hp.size(); i++) {
			if (hp[i].team != 0 || hp[i].goalie || hp[i].down > 0)
				continue;
			const V d = sub(hp[i].at, mario);
			const float dd = sqrtf(d.x * d.x + d.z * d.z) + 0.01f, c = (d.x * mfwd.x + d.z * mfwd.z) / dd;
			const float score = c * 1000 - dd * 0.15f;
			if (score > bestScore)
				bestScore = score, best = (int)i;
		}
		return best;
	}
	// where Mario's shot goes (Allebale: aimed, a mark on the goal): the way he faces, across their goal line; near the
	// goal, kept between its posts. False: not at the goal (then it goes the way he faces)
	bool hkAim(V from, V mfwd, V& at) const
	{
		const V g = hkG[1];
		if (fabsf(mfwd.z) < 0.05f)
			return false;
		const float t = (g.z - from.z) / mfwd.z;
		if (t <= 0)
			return false;
		const float x = from.x + mfwd.x * t;
		if (fabsf(x - g.x) > kHkW + 320)
			return false;
		at = v(fmaxf(g.x - kHkW + 55, fminf(g.x + kHkW - 55, x)), hkIce, g.z);
		return true;
	}
	// the hockey difficulty setting: Easy (as the game was, Allebale won 10 - 4), Normal, Hard; a value for each
	// (Dec 12: five now, Very easy to Very hard; Normal what Hard was, Very easy what Easy was; past Hard the same steps on)
	float hkD(float easy, float normal, float hard) const
	{
		const int d = config().get_int(handle(), "hockey_difficulty", 4);
		if (d <= 2)
			return d <= 0 ? easy : d == 1 ? normal : hard;
		const int k = d - 2; // Hard 1 step on, Very hard 2
		if (normal > 0 && hard > 0) // (as much again each step: a ratio)
			return hard * powf(hard / normal, (float)k);
		return hard + (hard - normal) * k;
	}
	// the match over: won (the Shine to Mario) or lost
	void hkEnd(bool won)
	{
		const V mario = hkMarioAt;
		if (won)
			hkState = 3, hkMsg = N_("You won!"), hkMsgT = 4, hkShineBring = 3, sound(kSndWin, mario), hkCrowd = 5, hkCrowdCheer = true, hkSound(kHkBuzzer, 0.75f);
		else
			hkState = 0, hkMsg = N_("You lost! Talk to the referee to play again"), hkMsgT = 4, sound(kSndLose, mario), hkCrowd = 3, hkCrowdCheer = false, hkSound(kHkBuzzer, 0.75f);
	}
	void hkMark(V& last, float& t, V at, float speed, float dt)
	{
		t -= dt;
		if (speed < 250 || !hkInside(at, 20)) {
			last = at;
			return;
		}
		if (t <= 0) {
			t = 0.09f;
			const float dx = at.x - last.x, dz = at.z - last.z;
			if (dx * dx + dz * dz > 20 * 20 && dx * dx + dz * dz < 300 * 300 && marks.size() < 420) {
				SkateMark k = {v(last.x, hkIce + 1.5f, last.z), v(at.x, hkIce + 1.5f, at.z), 9};
				marks.push_back(k);
			}
			last = at;
		}
	}
	void hockeyTick(const SmsPlayer& p)
	{
		const float dt = hkClockT < 0 ? 0.0f : fminf(0.1f, (float)(now - hkClockT));
		hkClockT = now;
		if (!hockeyHere && hockeyLooks < 8 && game().find_object && game().object_position) {
			hockeyLooks++;
			SmsObject c = game().find_object("Hockey center"), sd = game().find_object("Hockey side"), en = game().find_object("Hockey end");
			SmsObject g1 = game().find_object("Hockey goal 1"), g2 = game().find_object("Hockey goal 2"), rf = game().find_object("Hockey referee");
			SmsVec3 a, b2, e2, q1, q2, r;
			if (c && sd && en && g1 && g2 && rf && game().object_position(c, &a) && game().object_position(sd, &b2) && game().object_position(en, &e2) &&
			    game().object_position(g1, &q1) && game().object_position(g2, &q2) && game().object_position(rf, &r)) {
				hockeyHere = true, hockeyLooks = 99;
				hkC = v(a.x, a.y, a.z), hkIce = a.y + 2, hkRX = fabsf(b2.x - a.x), hkRZ = fabsf(e2.z - a.z);
				hkG[0] = v(q1.x, hkIce, q1.z), hkG[1] = v(q2.x, hkIce, q2.z), hkRef = v(r.x, r.y, r.z);
				hkShine = game().find_object("Hockey Shine");
				hkGoalieObj[0] = game().find_object("Goalie 1"), hkGoalieObj[1] = game().find_object("Goalie 2");
				hp.clear(), marks.clear();
				for (int team = 0; team < 2; team++)
					for (int k = 0; k < (team ? 4 : 3); k++) { // the elves: two skaters and a goalie (Mario the third skater)
						HPlayer h = HPlayer();
						h.team = team, h.goalie = k == 0, h.lane = team ? k - 1 : (k == 1 ? 0 : 2), h.phase = k * 1.3f + team, h.cool = 0;
						h.at = hkC, h.vel = v(0, 0, 0), h.yaw = 0, h.lastMark = hkC, h.tackleCool = 2 + k;
						hp.push_back(h);
					}
				{ // (each made if it is not yet: one the game had no room for is asked for again; Allebale, Dec 17: no heads)
					auto mk = [this](SmsMesh& m, void (*build)(Mesh&)) { if (!m) m = make(build); };
					mk(mSkates, skatesPair), mk(mMarioSkate[0], marioSkateR), mk(mMarioSkate[1], marioSkateL), mk(mStickMario, marioStick);
					mk(mStick, hockeyStick), mk(mPuck, hockeyPuck), mk(mHkAim, hockeyAim), mk(mHkPassMark, hockeyPassMark);
					mk(mHkElf[0], elfWorker<0>), mk(mHkElf[1], elfWorker<1>), mk(mHkElfHead[0], elfWorkerHead<0>), mk(mHkElfHead[1], elfWorkerHead<1>);
					mk(mGoalieHat[0], piantaElfHat), mk(mGoalieHat[1], piantaBearskin);
					mk(tsHat, soldierHat), mk(tsHead, soldierHead), mk(tsBody, soldierBody), mk(tsLeg[0], soldierLegL), mk(tsLeg[1], soldierLegR);
					mk(tsArm[0], soldierArmL), mk(tsArm[1], soldierArmR);
				}
				hkFaceoff(false), hkPause = 0, hkMsgT = 0; // (Mario left where he is till a game starts)
				hkFludd(0);
				hkMarioLast = hkMarioMark = v(p.position.x, p.position.y, p.position.z);
				info("an ice hockey rink here");
			}
		}
		if (!hockeyHere)
			return;
		const bool shootNow = hkShoot;
		hkShoot = false;
		hkMsgT -= dt, hkMarioCool -= dt, hkFree -= dt, hkTackleCool -= dt, hkMarioDown -= dt, hkStealCool -= dt;
		float m[3][4];
		const V mario = v(p.position.x, p.position.y, p.position.z), mfwd = v(sinf(p.yaw / 57.29578f), 0, cosf(p.yaw / 57.29578f));
		const bool marioOnIce = hkInside(mario, 0) && fabsf(p.position.y - hkIce) < 120;
		// in a match, Mario just outside the boards (knocked over them, Allebale got stuck there): back onto the ice
		if (hkState == 1 && !marioOnIce && hkInside(mario, -500) && fabsf(p.position.y - hkIce) < 400 && player().set_position) {
			const V in = hkClamp(mario, 140);
			const SmsVec3 to = {in.x, hkIce + 5, in.z};
			player().set_position(&to);
		}
		{ // how fast he goes (for checks), from where he was
			const float dx = mario.x - hkMarioLast.x, dz = mario.z - hkMarioLast.z;
			if (dt > 0)
				hkMarioSpeed += (sqrtf(dx * dx + dz * dz) / dt - hkMarioSpeed) * fminf(1, dt * 10);
			hkMarioLast = mario;
		}
		const bool live = hkState == 1 && hkPause <= 0 && hkFo == 0;
		hkMarioAt = mario, hkMarioYaw = p.yaw / 57.29578f;
		gameMusic("hockey", hkState == 1); // the match's own music (Allebale, Dec 11)
		if (hkHornT > 0 && (hkHornT -= dt) <= 0)
			hkSound(kHkHorn, 0.85f);
		if (hkOrganT > 0 && (hkOrganT -= dt) <= 0 && hkState == 1)
			hkSound(kHkOrgan, 0.8f);
		// ---- Mario's own: skates, the stick (wound back as he charges a shot), the shot, the tackle, the push
		if (SmsObject mo = parts->player_part(SMS_PARTS_MARIO))
			drawOn(mo, "jnt_leg_R2", mMarioSkate[0]), drawOn(mo, "jnt_leg_L2", mMarioSkate[1]);
		if (hkState == 1) {
			// talked to the referee mid match (B by him, facing him): the match ends (Allebale, Dec 18: the elf who starts it)
			hkByGoalie = false;
			{
				const float gx = hkRef.x - mario.x, gz = hkRef.z - mario.z, gd = sqrtf(gx * gx + gz * gz);
				if (gd < 350 && fabsf(hkRef.y - mario.y) < 300 && (gd < 60 || (gx * sinf(hkMarioYaw) + gz * cosf(hkMarioYaw)) / gd > 0.3f))
					hkByGoalie = true;
			}
			if (hkByGoalie && hkPressB) {
				hkState = 0, hkMsg = N_("Match over. Talk to the referee to play again"), hkMsgT = 4, hkSound(kHkBuzzer, 0.75f);
				hkPressB = false, hkByGoalie = false;
			}
			if (hkBtnX && live && !hkFoSwallow)
				hkCharge = fminf(1.0f, hkCharge + dt);
			const bool release = hkWasX && !hkBtnX;
			hkWasX = hkBtnX;
			if (release && hkFoSwallow)
				hkFoSwallow = false, hkCharge = 0;
			else if (release && live) { // the swing (whether or not he has the puck), the puck away if he has
				hkSwing = 0.32f, hkSwingPower = hkCharge, sound(0x3867, mario);
				if (hkOwner == -2) {
					V at, dir = mfwd;
					if (hkAim(hkPuck, mfwd, at))
						dir = sub(at, hkPuck);
					hkShootPuck(dir, 1950 + 2400 * hkCharge, -2), hkMarioCool = 0.4f, addPuff(add(hkPuck, v(0, 30, 0)), 18 + 30 * hkCharge);
				}
			}
			if (!hkBtnX)
				hkCharge = 0;
			(void)shootNow;
			// X with the puck: a pass (as NHL 94's), to the elf most the way he faces, led a little; held B as it reaches him
			// and the elf shoots it first time near their goal (a one-timer)
			if (hkPressTackle && live && hkOwner == -2 && marioOnIce) {
				const int best = hkPassPick(mario, mfwd);
				if (best >= 0) {
					const HPlayer& t = hp[best];
					const V aim = add(t.at, mul(t.vel, 0.3f)), d = sub(aim, hkPuck);
					hkShootPuck(d, fminf(2800, 1500 + 0.5f * sqrtf(d.x * d.x + d.z * d.z)), -2), hkMarioCool = 0.35f;
					hkSwing = 0.2f, hkSwingPower = 0.2f;
				}
				hkPressTackle = false;
			}
			// X: a tackle (back, Allebale, Dec 11): a lunge ahead; a soldier in front of him taken down, spinning round
			if (hkPressTackle && live && hkTackleCool <= 0 && marioOnIce && hkMarioDown <= 0) {
				hkLunge = 0.25f, hkTackleCool = 1.4f, sound(0x3867, mario);
				for (size_t i = 0; i < hp.size(); i++) {
					const V d = sub(hp[i].at, mario);
					const float dd = sqrtf(d.x * d.x + d.z * d.z);
					if (hp[i].team == 1 && !hp[i].goalie && hp[i].down <= 0 && dd < 230 && (d.x * mfwd.x + d.z * mfwd.z) > dd * 0.5f) {
						const int way = hkTackleFrom(mario, hp[i].at, hp[i].yaw);
						if (frand(itemSeed) < hkTackleChance(way))
							hkTackle((int)i, mario, way);
						else
							hkTackleMiss(hp[i].at);
					}
				}
			}
			hkPressTackle = false;
			if (hkLunge > 0) {
				hkLunge -= dt;
				if (hkMarioDown <= 0 && player().set_position && game().out_of_walls) {
					SmsVec3 want = {p.position.x + mfwd.x * 1500 * dt, p.position.y, p.position.z + mfwd.z * 1500 * dt}, out = want;
					game().out_of_walls(&want, 60.0f, &out, nullptr);
					if (fabsf(out.x - want.x) < 0.5f && fabsf(out.z - want.z) < 0.5f)
						player().set_position(&want);
				}
			}
			// A held: 5% faster for up to 2 s, then 4 s to rest
			float push = 0;
			hkPressB = false, hkBoostCool -= dt;
			if (hkBtnA && live && marioOnIce && hkBoostCool <= 0 && hkStamina > 0) {
				hkStamina -= dt, push = 0.25f; // (the game's pace, a fifth more, and the boost's 5%)
				if (hkStamina <= 0)
					hkBoostCool = 4.0f;
			} else if (!hkBtnA && hkStamina < 2.0f && hkBoostCool <= 0) { // let go early: a rest for what was used, then full
				if (hkStamina > 0)
					hkBoostCool = 4.0f * (1 - hkStamina / 2.0f);
				hkStamina = 2.0f;
			}
			if (push <= 0 && live && marioOnIce)
				push = 0.2f; // (Mario a fifth faster too: NHL 94's pace)
			if (push > 0 && hkMarioDown <= 0 && p.forward_speed > 1 && player().set_position && game().out_of_walls) {
				const float extra = fminf(p.forward_speed, 120.0f) * push;
				SmsVec3 want = {p.position.x + mfwd.x * extra, p.position.y, p.position.z + mfwd.z * extra}, out = want;
				game().out_of_walls(&want, 60.0f, &out, nullptr);
				if (fabsf(out.x - want.x) < 0.5f && fabsf(out.z - want.z) < 0.5f)
					player().set_position(&want);
			}
			// running into a soldier fast: a check (him down, the puck loose)
			// skating into a soldier: a check (a big hit, NHL 94's), likelier the faster, never from behind (one try a second)
			(void)push;
			if (live && marioOnIce && hkMarioSpeed > 450 && hkMarioDown <= 0)
				for (size_t i = 0; i < hp.size(); i++) {
					HPlayer& h = hp[i];
					const float dx = h.at.x - mario.x, dz = h.at.z - mario.z;
					if (h.team != 1 || h.goalie || h.down > 0 || h.tackleCool > 0 || dx * dx + dz * dz > 105 * 105)
						continue;
					h.tackleCool = 1.0f;
					if (frand(itemSeed) < hkCheckChance(mario, hkMarioSpeed, h.at, h.yaw))
						hkKnockDown((int)i, mario, hkMarioSpeed / 1000.0f);
					else
						sound(kSndCheck, h.at); // (it bounced off him)
				}
		}
		{
			// held back and up as he charges; let go, it sweeps through (down, across his front and up the other side)
			float pitch = 0, turn = 0;
			if (hkCharge > 0)
				pitch = -0.4f - 1.1f * hkCharge, turn = -0.5f * hkCharge;
			else if (hkSwing > 0) {
				hkSwing -= dt;
				const float k = 1 - fmaxf(0, hkSwing) / 0.32f, from = -0.4f - 1.1f * hkSwingPower;
				pitch = from + (0.9f - from) * k, turn = -0.5f * hkSwingPower + (0.9f + 0.5f * hkSwingPower) * k;
			}
			toyFrame(m, v(p.position.x, p.position.y + 4, p.position.z), p.yaw / 57.29578f + turn, pitch, v(-20, 76, 10)), draw(mStickMario, m);
		}
		if (marioOnIce)
			hkMark(hkMarioMark, hkMarioMarkT, mario, hkMarioSpeed, dt);
		if (hkState == 1) {
			const bool foPress = hkBtnX && !hkFoWasX;
			hkFoWasX = hkBtnX;
			if (hkPause > 0) {
				hkPause -= dt;
				if (hkPause <= 0) // the faceoff: the puck drops after a moment no one knows
					hkFo = 1, hkFoT = 1.5f, hkFoCount = 0, hkMsg = btnLine(2, N_("Faceoff: press %s on Go!")), hkMsgT = 3;
			} else if (hkFo) {
				// X as it drops wins it (near the dot); too early, or slower than their centre, it's theirs
				const float dx = mario.x - hkC.x, dz = mario.z - hkC.z;
				const bool there = marioOnIce && dx * dx + dz * dz < 400 * 400;
				int win = 0; // 1 Mario, 2 the soldiers
				hkFoT -= dt;
				if (hkFo == 1) {
					const int n = (int)ceilf(hkFoT / 0.5f); // 3, 2, 1 counted down to the drop (1.5 s: Allebale)
					if (n != hkFoCount && n > 0 && n <= 3)
						hkFoCount = n, snprintf(hkMsgBuf, sizeof hkMsgBuf, T("Faceoff: press %s on Go!  %d"), btn('B'), n), hkMsg = hkMsgBuf, hkMsgT = 1, sound(kSndHurry, mario);
					if (foPress && there)
						win = 2, hkMsg = N_("Too early!"), hkMsgT = 1.2f;
					else if (hkFoT <= 0)
						hkFo = 2, hkFoT = (0.35f + 0.25f * frand(itemSeed)) * hkD(1.0f, 0.85f, 0.7f), hkMsg = N_("Go!"), hkMsgT = 0.8f, sound(kSndGo, hkC), hkSound(kHkWhistle, 0.8f);
				} else if (foPress && there)
					win = 1;
				else if (hkFoT <= 0)
					win = 2;
				if (win) {
					hkFo = 0, hkCharge = 0, hkFoSwallow = true; // (the X that won it is no shot)
					if (win == 1)
						hkOwner = -2, hkLastTouch = -2, sound(kSndSlap, hkC);
					else
						for (size_t i = 0; i < hp.size(); i++)
							if (hp[i].team == 1 && !hp[i].goalie && hp[i].lane == 1) {
								hkPuck = hp[i].at, hkOwner = (int)i, hkLastTouch = (int)i, hp[i].cool = 0.3f, sound(kSndShot, hkC);
								break;
							}
				}
			} else {
				hkClock -= dt;
				if (hkPeriod == 3 && hkClock < 10 && hkClock > 0 && (int)hkClock != hkHurryLast) // the last ten seconds ticking
					hkHurryLast = (int)hkClock, sound(kSndHurry, mario);
				if (hkClock <= 0) { // the period over
					if (hkPeriod < 3) {
						snprintf(hkMsgBuf, sizeof hkMsgBuf, T("End of period %d"), hkPeriod), hkMsg = hkMsgBuf, hkMsgT = 2.5f, sound(kSndPeriod, mario), hkSound(kHkBuzzer, 0.75f);
						hkPeriod++, hkClock = 60, hkFaceoff(), hkPause = 3.0f, hkOrganT = 2.2f;
					} else if (hkScore[0] == hkScore[1]) { // tied: overtime, the next goal wins (again till someone scores)
						hkMsg = N_("Overtime! Next goal wins"), hkMsgT = 3, sound(kSndPeriod, mario), hkSound(kHkBuzzer, 0.75f);
						hkPeriod++, hkClock = 60, hkFaceoff(), hkPause = 3.0f, hkOrganT = 2.2f;
					} else
						hkEnd(hkScore[0] > hkScore[1]);
				}
			}
			// ---- the puck
			if (live) {
				if (hkOwner == -2) {
					hkPuck = add(v(mario.x, hkIce, mario.z), mul(mfwd, 100)), hkPuckVel = v(0, 0, 0);
					if (!marioOnIce || hkMarioDown > 0)
						hkOwner = -1;
				} else if (hkOwner >= 0) {
					const HPlayer& o = hp[hkOwner];
					hkPuck = add(v(o.at.x, hkIce, o.at.z), mul(v(sinf(o.yaw), 0, cosf(o.yaw)), 95)), hkPuckVel = v(0, 0, 0);
				} else {
					const V prev = hkPuck;
					hkPuck = add(hkPuck, mul(hkPuckVel, dt)), hkPuckVel = mul(hkPuckVel, expf(-0.35f * dt));
					// the goals: over a goal line between the posts, into the net; the net's sides and back turn it
					for (int g = 0; g < 2; g++) {
						const float s = hkSide(g), was = (prev.z - hkG[g].z) * s, is = (hkPuck.z - hkG[g].z) * s, ax = fabsf(hkPuck.x - hkG[g].x);
						if (was <= 0 && is > 0 && ax < kHkW - 25) {
							hkScore[1 - g]++;
							snprintf(hkMsgBuf, sizeof hkMsgBuf, g ? T("The elves scored!  %d - %d") : T("The soldiers scored!  %d - %d"), hkScore[0], hkScore[1]);
							hkMsg = hkMsgBuf, hkMsgT = 2.5f, sound(kSndGoal, hkG[g]), hkCrowd = 3.5f, hkCrowdCheer = g == 1; // (the elves' scoring cheered, the soldiers' booed)
							hkSound(kHkWhistle, 0.8f), hkHornT = g == 1 ? 0.35f : 0; // the horn for the elves' goals
							for (int k = 0; k < 6; k++)
								addPuff(add(hkG[g], v((k - 2.5f) * 120, 150, s * 150)), 40);
							if (hkPeriod > 3) // overtime: that goal wins it
								hkEnd(g == 1);
							else
								hkFaceoff(), hkPause = 2.5f;
							break;
						}
						if (is > 0 && is < 420 && ax < kHkW + 40) { // behind the line by the net: off its sides or back
							if (was <= 0)
								hkPuckVel.z = -hkPuckVel.z * 0.6f, hkPuck.z = prev.z, sound(kSndPost, hkPuck), hkCrowd = fmaxf(hkCrowd, 1.0f), hkCrowdCheer = g == 1; // off the post: a clang (and the crowd)
							else if (ax > kHkW - 40)
								hkPuckVel.x = -hkPuckVel.x * 0.6f, hkPuck.x = prev.x, sound(kSndBoards, hkPuck);
						}
					}
					// the boards: off them
					if (!hkInside(hkPuck, 40)) {
						const float nx = (hkPuck.x - hkC.x) / ((hkRX - 40) * (hkRX - 40)), nz = (hkPuck.z - hkC.z) / ((hkRZ - 40) * (hkRZ - 40)), nl = sqrtf(nx * nx + nz * nz);
						const V n = v(nx / nl, 0, nz / nl);
						const float vn = dot(hkPuckVel, n);
						if (vn > 0)
							hkPuckVel = sub(hkPuckVel, mul(n, 1.75f * vn));
						hkPuck = hkClamp(hkPuck, 40);
						if (fabsf(vn) > 300)
							sound(kSndBoards, hkPuck);
					}
					// picked up: by Mario, or a player on his feet
					if (hkFree <= 0 || hkLastTouch != -2) {
						const float dx = hkPuck.x - mario.x, dz = hkPuck.z - mario.z;
						if (marioOnIce && hkMarioCool <= 0 && hkMarioDown <= 0 && dx * dx + dz * dz < 120 * 120) {
							// a one-timer (NHL 94): B held as an elf's pass reaches him, it's shot on at once, hard
							const bool pass = hkLastTouch >= 0 && hp[hkLastTouch].team == 0 && !hp[hkLastTouch].goalie;
							if (pass && hkBtnX && !hkFoSwallow) {
								const V goal = hkG[1];
								hkShootPuck(v(goal.x + (frand(itemSeed) - 0.5f) * 2 * (kHkW - 100) - hkPuck.x, 0, goal.z - hkPuck.z), 3600 + 500 * hkCharge, -2);
								hkMarioCool = 0.4f, hkCharge = 0, hkSwing = 0.32f, hkSwingPower = 0.8f, hkFoSwallow = true, addPuff(add(hkPuck, v(0, 30, 0)), 40);
								hkMsg = N_("One-timer!"), hkMsgT = 1.0f;
							} else
								hkOwner = -2;
						}
					}
					for (size_t i = 0; i < hp.size() && hkOwner == -1; i++) {
						if ((hkFree > 0 && hkLastTouch == (int)i) || hp[i].down > 0)
							continue;
						const float dx = hkPuck.x - hp[i].at.x, dz = hkPuck.z - hp[i].at.z;
						// a goalie's reach: less while he's sliding across (beaten by a deke)
						const float gsp = hp[i].goalie ? fabsf(hp[i].vel.x) : 0, reach = hp[i].goalie ? (hkGoalieObj[hp[i].team] ? 200.0f : 150.0f) * (gsp > 300 ? 0.65f : 1.0f) * (hp[i].team == 1 ? hkD(1.0f, 1.1f, 1.2f) : 1.0f) : 105.0f;
						if (hp[i].cool <= 0 && dx * dx + dz * dz < reach * reach) {
							const bool shot = hp[i].goalie && hkLastTouch != (int)i && dot(hkPuckVel, hkPuckVel) > 1100.0f * 1100.0f;
							if (shot) // a save: the pads, and the crowd
								hkSound(kHkPad, 0.8f), hkCrowd = fmaxf(hkCrowd, 1.2f), hkCrowdCheer = hp[i].team == 0;
							// a rebound (NHL 94): off his pads out in front, more often off a hard shot, for whoever's there first
							if (shot && frand(itemSeed) < fminf(0.75f, 0.35f + sqrtf(dot(hkPuckVel, hkPuckVel)) / 9000.0f) * (hp[i].team == 1 ? hkD(1.0f, 0.8f, 0.6f) : 1.0f)) {
								const float out = -hkSide(hp[i].team), a = (frand(itemSeed) - 0.5f) * 2.2f, sp = 600 + 500 * frand(itemSeed);
								hkPuckVel = v(sinf(a) * sp, 0, cosf(a) * sp * out), hkPuck.z = hp[i].at.z + out * 90;
								hkLastTouch = (int)i, hkFree = 0.3f, hp[i].cool = 0.7f;
								break;
							}
							// a one-timer: a team mate's pass reaching him near their goal, shot on at once
							const int lt = hkLastTouch;
							const bool mate = lt == -2 ? hp[i].team == 0 : lt >= 0 && lt != (int)i && hp[lt].team == hp[i].team && !hp[lt].goalie;
							const V og = hkG[1 - hp[i].team];
							const float gx = og.x - hp[i].at.x, gz = og.z - hp[i].at.z;
							if (!hp[i].goalie && mate && dot(hkPuckVel, hkPuckVel) > 900.0f * 900.0f && gx * gx + gz * gz < 2000.0f * 2000.0f &&
							    frand(itemSeed) < (hp[i].team == 0 ? 0.9f : hkD(0.6f, 0.7f, 0.8f))) {
								hkShootPuck(v(og.x + (frand(itemSeed) - 0.5f) * 2 * (kHkW - 100) - hkPuck.x, 0, og.z - hkPuck.z), 3400, (int)i);
								hp[i].cool = 0.5f, hp[i].wind = 0, addPuff(add(hkPuck, v(0, 30, 0)), 35);
								if (hp[i].team == 0)
									hkMsg = N_("One-timer!"), hkMsgT = 1.0f;
								break;
							}
							hkOwner = (int)i, hkLastTouch = (int)i, hp[i].cool = 0.3f;
						}
					}
				}
				// stealing (as NHL 94's): skating into whoever has the puck, at the puck or him, knocks it off his stick (the
				// faster the likelier), and it's yours if you were at the puck itself; a carrier skating away keeps it more
				for (size_t i = 0; i < hp.size(); i++) {
					const int ownerTeam = hkOwner == -2 ? 0 : hkOwner >= 0 ? hp[hkOwner].team : -1;
					HPlayer& t = hp[i];
					if (ownerTeam < 0 || t.team == ownerTeam || t.cool > 0 || t.down > 0 || t.goalie)
						continue;
					const V carrier = hkOwner == -2 ? mario : hp[hkOwner].at;
					const float px = hkPuck.x - t.at.x, pz = hkPuck.z - t.at.z, cx = carrier.x - t.at.x, cz = carrier.z - t.at.z;
					const bool atPuck = px * px + pz * pz < 95 * 95, atHim = cx * cx + cz * cz < 110 * 110;
					if (!atPuck && !atHim)
						continue;
					const float sp = sqrtf(t.vel.x * t.vel.x + t.vel.z * t.vel.z);
					t.cool = 0.45f; // (one try at a time)
					if (frand(itemSeed) < fminf(0.85f, 0.35f + sp / 2400.0f) * (t.team == 1 ? hkD(1.0f, 1.15f, 1.3f) : hkD(1.0f, 0.75f, 0.55f))) {
						if (hkOwner >= 0)
							hp[hkOwner].cool = 0.6f;
						if (atPuck)
							hkOwner = (int)i, hkLastTouch = (int)i, sound(kSndShot, hkPuck), hkSound(kHkPass, 0.5f);
						else { // knocked loose
							const float l = sqrtf(cx * cx + cz * cz) + 0.01f;
							hkOwner = -1, hkLastTouch = (int)i, hkFree = 0.2f, hkPuckVel = v(cx / l * 700 + (frand(itemSeed) - 0.5f) * 500, 0, cz / l * 700 + (frand(itemSeed) - 0.5f) * 500);
							sound(kSndShot, hkPuck), hkSound(kHkPass, 0.5f);
						}
						if (hkOwner == -1 || hkOwner == (int)i)
							hkMarioCool = fmaxf(hkMarioCool, 0.35f);
					}
				}
				// Mario skating into a soldier with the puck: the same
				if (hkOwner >= 0 && hp[hkOwner].team == 1 && marioOnIce && hkMarioDown <= 0 && hkMarioCool <= 0 && hkStealCool <= 0) {
					const HPlayer& o = hp[hkOwner];
					const float px = hkPuck.x - mario.x, pz = hkPuck.z - mario.z, cx = o.at.x - mario.x, cz = o.at.z - mario.z;
					const bool atPuck = px * px + pz * pz < 110 * 110, atHim = cx * cx + cz * cz < 120 * 120;
					if (atPuck || atHim) {
						hkStealCool = 0.45f;
						if (frand(itemSeed) < fminf(0.85f, 0.35f + hkMarioSpeed / 2400.0f) * hkD(1.0f, 0.65f, 0.45f)) {
							hp[hkOwner].cool = 0.6f;
							if (atPuck)
								hkOwner = -2, hkLastTouch = -2;
							else {
								const float l = sqrtf(cx * cx + cz * cz) + 0.01f;
								hkOwner = -1, hkLastTouch = -2, hkFree = 0.15f, hkPuckVel = v(cx / l * 700, 0, cz / l * 700);
							}
							sound(kSndShot, hkPuck), hkSound(kHkPass, 0.5f);
						}
					}
				}
			}
			// ---- the players
			const int ownerTeam = hkOwner == -2 ? 0 : hkOwner >= 0 ? hp[hkOwner].team : -1;
			for (size_t i = 0; i < hp.size(); i++) {
				HPlayer& h = hp[i];
				h.cool -= dt, h.phase += dt, h.down -= dt, h.tackleCool -= dt, h.spin -= dt;
				const float s = hkSide(h.team);
				const V own = hkG[h.team], opp = hkG[1 - h.team];
				V target = h.at;
				float speed = h.team ? 1060.0f * hkD(1.0f, 1.08f, 1.16f) : 1270.0f; // (a fifth faster than at first: NHL 94's pace, Allebale; the soldiers by the difficulty)
				if (!live)
					target = h.at, speed = 0;
				else if (h.down > 0) // staggering: drifting on
					target = add(h.at, mul(h.vel, 0.2f)), speed = 300;
				else if (h.goalie) { // in front of the goal, across with the puck; clearing it when he has it
					target = v(fmaxf(own.x - kHkW + 80, fminf(own.x + kHkW - 80, own.x + (hkPuck.x - own.x) * 0.6f)), hkIce, own.z - s * 140);
					// slow across (NHL 94's deke): a carrier cutting across in front of him leaves him behind, the far side open
					speed = h.team == 1 ? 620 * hkD(1.0f, 1.12f, 1.25f) : 620;
					if (hkOwner == (int)i && h.cool <= 0)
						hkShootPuck(v((frand(itemSeed) - 0.5f) * 1.6f, 0, -s), 1800, (int)i), h.cool = 0.8f;
				} else if (hkOwner == (int)i) { // with the puck: at their goal, a wound-up shot; or a pass ahead
					const V to = sub(opp, h.at);
					const float dist = sqrtf(to.x * to.x + to.z * to.z);
					target = add(opp, v((h.lane - 1) * 300.0f, 0, s * 500));
					// close in, the soldiers deke (NHL 94's): across in front of the goal, away from its goalie, shooting once he lags
					float lag = 1e9f;
					if (h.team == 1 && dist < 1300)
						for (const HPlayer& g : hp)
							if (g.goalie && g.team != h.team) {
								const float acrossTo = g.at.x > opp.x ? -1.0f : 1.0f;
								target = v(opp.x + acrossTo * 380, hkIce, opp.z + s * 420), lag = fabsf(g.at.x - h.at.x);
							}
					// the soldiers think (Allebale, Dec 11: smarter): pressed by one of the other side ahead of him, a pass to
					// an open team mate, or round the one in his way; a shot only with the way to the goal clear, or close
					V press = h.at;
					float pressD = 1e9f;
					if (h.team == 1) {
						for (const HPlayer& o : hp)
							if (o.team == 0 && !o.goalie && o.down <= 0) {
								const float ox = o.at.x - h.at.x, oz = o.at.z - h.at.z, od = ox * ox + oz * oz;
								if (od < pressD && (ox * to.x + oz * to.z) > 0)
									pressD = od, press = o.at;
							}
						const float ox = mario.x - h.at.x, oz = mario.z - h.at.z, od = ox * ox + oz * oz;
						if (marioOnIce && hkMarioDown <= 0 && od < pressD && (ox * to.x + oz * to.z) > 0)
							pressD = od, press = mario;
						pressD = sqrtf(pressD);
						if (pressD < 600) { // round him: aside, away from him
							const V aw = sub(h.at, press);
							const float side = (aw.x * to.z - aw.z * to.x) > 0 ? 1.0f : -1.0f;
							target = add(h.at, add(mul(to, 400.0f / (dist + 1)), v(to.z / (dist + 1) * 350 * side, 0, -to.x / (dist + 1) * 350 * side)));
						}
					}
					V passTo;
					if (h.team == 1 && h.wind <= 0 && h.cool <= 0 && pressD < hkD(380.0f, 480.0f, 580.0f) && hkPassTo(i, passTo)) {
						hkShootPuck(sub(passTo, h.at), fminf(2400, 1400 + 0.4f * sqrtf(dot(sub(passTo, h.at), sub(passTo, h.at)))), (int)i), h.cool = 0.6f;
					} else if (h.team == 1 && h.wind <= 0 && h.cool <= 0 && dist < 1800 && !hkClear(h, h.at, opp) && dist > 700 && frand(itemSeed) < 2.0f * dt && hkPassTo(i, passTo)) {
						hkShootPuck(sub(passTo, h.at), 1700, (int)i), h.cool = 0.6f; // the shot blocked: across to a team mate
					} else if (h.team == 1 && h.wind <= 0 && h.cool <= 0 && dist >= 1800 && frand(itemSeed) < 0.8f * dt && hkPassTo(i, passTo) && (h.at.z - passTo.z) * s > 500) {
						hkShootPuck(sub(passTo, h.at), 1800, (int)i), h.cool = 0.6f; // up the ice to one ahead
					} else if (h.wind > 0) { // winding up: slower, then the shot (harder the longer)
						h.wind += dt, speed *= 0.4f;
						if (h.wind >= h.windFor) {
							V aim = v(opp.x + (frand(itemSeed) - 0.5f) * 2 * (kHkW - 90) - h.at.x, 0, opp.z - h.at.z);
							if (h.team == 1) // the soldiers: at the side of the goal its goalie is further from
								for (const HPlayer& g : hp)
									if (g.goalie && g.team != h.team)
										aim.x = opp.x + (g.at.x > opp.x ? -1.0f : 1.0f) * (kHkW - 110) * (0.6f + 0.4f * frand(itemSeed)) - h.at.x;
							hkShootPuck(aim, 1700 + 2300 * h.windFor + (h.team == 1 ? hkD(0.0f, 250.0f, 500.0f) : 0.0f), (int)i), h.cool = 0.6f, h.wind = 0, addPuff(add(hkPuck, v(0, 30, 0)), 20 + 30 * h.windFor);
						}
					} else if (h.team == 0 && marioOnIce && hkMarioDown <= 0 && h.cool <= 0 && (hkC.z - mario.z) * s > 0 && [&] {
						const float mx = mario.x - h.at.x, mz = mario.z - h.at.z, md = sqrtf(mx * mx + mz * mz);
						if (md < 900 || frand(itemSeed) > 3.0f * dt)
							return false;
						for (const HPlayer& o : hp) // a soldier in the way: not now
							if (o.team == 1) {
								const float ox = o.at.x - h.at.x, oz = o.at.z - h.at.z, along = (ox * mx + oz * mz) / md;
								if (along > 0 && along < md && fabsf(ox * mz - oz * mx) / md < 160)
									return false;
							}
						return true;
					}()) { // a pass up to Mario, a little ahead of him
						const float fy = p.yaw / 57.29578f, lead = fminf(fmaxf(p.forward_speed, 0.0f), 40.0f) * 8;
						const V to2 = sub(v(mario.x + sinf(fy) * lead, hkIce, mario.z + cosf(fy) * lead), h.at);
						hkShootPuck(to2, fminf(2600, 1500 + 0.4f * sqrtf(to2.x * to2.x + to2.z * to2.z)), (int)i), h.cool = 0.6f;
					} else if (dist < 1700 && h.cool <= 0 && (h.team == 0 || (dist < 1300 ? lag > 220 || dist < 560 : hkClear(h, h.at, opp))))
						h.wind = 0.001f, h.windFor = 0.2f + 0.7f * frand(itemSeed);
					else if (h.cool <= 0 && frand(itemSeed) < 0.5f * dt) { // a pass to a team mate ahead (Mario too, for the elves)
						V best = h.at;
						float gain = 400;
						for (size_t j = 0; j < hp.size(); j++)
							if (j != i && hp[j].team == h.team && !hp[j].goalie && hp[j].down <= 0) {
								const float g = (h.at.z - hp[j].at.z) * s;
								if (g > gain)
									gain = g, best = hp[j].at;
							}
						if (h.team == 0 && marioOnIce && (h.at.z - mario.z) * s > gain)
							best = mario;
						if (best.x != h.at.x || best.z != h.at.z)
							hkShootPuck(sub(best, h.at), 1500, (int)i), h.cool = 0.6f;
					}
				} else if (ownerTeam == h.team) { // a team mate has it: ahead of him, in my lane
					const V lead = hkOwner == -2 ? mario : hp[hkOwner].at;
					target = v(hkC.x + (h.lane - 1) * 900.0f, hkIce, lead.z - s * 700);
					// in their half (NHL 94): one to the far side of their goal for a one-timer, the other high in the slot
					if ((hkC.z - lead.z) * s > 0) {
						const float across = lead.x > opp.x ? -1.0f : 1.0f;
						target = h.lane == 0 ? v(opp.x + across * 520, hkIce, opp.z + s * 620) : v(opp.x - across * 150, hkIce, opp.z + s * 1300);
					}
				} else { // loose, or theirs: the nearest of us goes for it (and at whoever has it), the others back
					float best = 1e9f;
					int chaser = -1;
					for (size_t j = 0; j < hp.size(); j++)
						if (hp[j].team == h.team && !hp[j].goalie && hp[j].down <= 0) {
							const float dx = hp[j].at.x - hkPuck.x, dz = hp[j].at.z - hkPuck.z, dd = dx * dx + dz * dz;
							if (dd < best)
								best = dd, chaser = (int)j;
						}
					if (h.team == 0 && marioOnIce) { // the elves leave it to Mario when he's nearer
						const float dx = mario.x - hkPuck.x, dz = mario.z - hkPuck.z;
						if (dx * dx + dz * dz < best)
							chaser = -2;
					}
					if (chaser == (int)i) {
						target = add(hkPuck, mul(hkPuckVel, 0.25f)), speed *= 1.05f;
					} else if (h.team == 1 && ownerTeam == 0) { // the soldiers: each on one of the other side (the nearest), between him and their goal
						V mark = h.at;
						float md = 1e9f;
						for (const HPlayer& o : hp)
							if (o.team == 0 && !o.goalie) {
								const float ox = o.at.x - h.at.x, oz = o.at.z - h.at.z;
								if (ox * ox + oz * oz < md)
									md = ox * ox + oz * oz, mark = o.at;
							}
						const float ox = mario.x - h.at.x, oz = mario.z - h.at.z;
						if (marioOnIce && ox * ox + oz * oz < md)
							mark = mario;
						const V back = sub(own, mark);
						const float bl = sqrtf(back.x * back.x + back.z * back.z) + 0.01f;
						target = add(mark, mul(back, fminf(220.0f, bl * 0.5f) / bl));
					} else
						target = add(add(mul(hkPuck, 0.55f), mul(own, 0.45f)), v((h.lane - 1) * 600.0f, 0, 0)), speed *= 0.8f;
					// the soldiers tackle: whoever of the other side has the puck, the chaser lunging at him when close; now and
					// then an elf (or Mario) near one without it too
					if (h.team == 1 && live && h.down <= 0 && h.tackleCool <= 0 && h.lunge <= 0) {
						const bool marioHas = hkOwner == -2;
						const V carrier = marioHas ? mario : hkOwner >= 0 && hp[hkOwner].team == 0 ? hp[hkOwner].at : v(1e9f, 0, 1e9f);
						const float cx = carrier.x - h.at.x, cz = carrier.z - h.at.z, cd = sqrtf(cx * cx + cz * cz);
						const float cyaw = marioHas ? p.yaw / 57.29578f : hkOwner >= 0 ? hp[hkOwner].yaw : 0;
						if (cd < 300 && frand(itemSeed) < 2.2f * hkD(1.0f, 1.3f, 1.7f) * dt && hkTackleFrom(h.at, carrier, cyaw) != 0) // (not from behind: it never works)
							h.lunge = 0.25f, h.tackleCool = 3.0f + 1.5f * frand(itemSeed), h.lungeAt = marioHas ? -2 : hkOwner;
						else if (frand(itemSeed) < 0.35f * dt) {
							for (size_t j = 0; j < hp.size(); j++)
								if (hp[j].team == 0 && !hp[j].goalie && hp[j].down <= 0) {
									const float ex = hp[j].at.x - h.at.x, ez = hp[j].at.z - h.at.z;
									if (ex * ex + ez * ez < 260 * 260 && hkTackleFrom(h.at, hp[j].at, hp[j].yaw) != 0) {
										h.lunge = 0.25f, h.tackleCool = 4.0f, h.lungeAt = (int)j;
										break;
									}
								}
							const float mx2 = mario.x - h.at.x, mz2 = mario.z - h.at.z;
							if (h.lunge <= 0 && marioOnIce && hkMarioDown <= 0 && mx2 * mx2 + mz2 * mz2 < 260 * 260 && hkTackleFrom(h.at, mario, p.yaw / 57.29578f) != 0)
								h.lunge = 0.25f, h.tackleCool = 4.0f, h.lungeAt = -2;
						}
					}
					// a soldier near Mario goes at him for a check now and then
					const float mx = mario.x - h.at.x, mz = mario.z - h.at.z;
					if (h.team == 1 && chaser != (int)i && marioOnIce && h.tackleCool <= 0 && mx * mx + mz * mz < 600 * 600)
						target = mario, speed = 1060.0f * hkD(1.0f, 1.08f, 1.16f) * 1.05f; // (5% more going at him)
				}
				// a check: skating fast into a player of the other side (Mario too)
				const float sp0 = sqrtf(h.vel.x * h.vel.x + h.vel.z * h.vel.z);
				if (live && h.down <= 0 && !h.goalie && sp0 > 450 && h.tackleCool <= 0) {
					for (size_t j = 0; j < hp.size(); j++)
						if (hp[j].team != h.team && !hp[j].goalie && hp[j].down <= 0) {
							const float dx = hp[j].at.x - h.at.x, dz = hp[j].at.z - h.at.z;
							if (dx * dx + dz * dz < 95 * 95) {
								h.tackleCool = 1.5f;
								if (frand(itemSeed) < hkCheckChance(h.at, sp0, hp[j].at, hp[j].yaw))
									hkKnockDown((int)j, h.at, sp0 / 1000.0f);
							}
						}
					const float dx = mario.x - h.at.x, dz = mario.z - h.at.z;
					if (h.team == 1 && marioOnIce && hkMarioDown <= 0 && dx * dx + dz * dz < 110 * 110) {
						h.tackleCool = 1.2f;
						if (frand(itemSeed) < hkCheckChance(h.at, sp0, mario, p.yaw / 57.29578f))
							hkKnockMario(p, h.at);
					}
				}
				// skate there (gliding: turning the speed over, not at once; a lunge fast), inside the boards
				if (h.lunge > 0 && h.team == 1) { // a soldier's tackle: at the one he picked; landing, him down (Mario shoved)
					const V at2 = h.lungeAt == -2 ? mario : h.lungeAt >= 0 && h.lungeAt < (int)hp.size() ? hp[h.lungeAt].at : h.at;
					target = at2;
					const float lx = at2.x - h.at.x, lz = at2.z - h.at.z;
					if (lx * lx + lz * lz < 120 * 120) {
						h.lunge = 0;
						const bool onMario = h.lungeAt == -2 && marioOnIce && hkMarioDown <= 0;
						const int way = onMario ? hkTackleFrom(h.at, mario, p.yaw / 57.29578f) : h.lungeAt >= 0 ? hkTackleFrom(h.at, hp[h.lungeAt].at, hp[h.lungeAt].yaw) : 0;
						if (frand(itemSeed) >= hkTackleChance(way))
							hkTackleMiss(onMario ? mario : h.lungeAt >= 0 ? hp[h.lungeAt].at : h.at);
						else if (onMario)
							hkKnockMario(p, h.at, way == 3 ? 300.0f : 140.0f), hkSound(kHkPad, 0.7f);
						else if (h.lungeAt >= 0)
							hkTackle(h.lungeAt, h.at, way);
					}
				}
				h.lunge -= dt;
				V want = sub(target, h.at);
				want.y = 0;
				const float wl = sqrtf(dot(want, want));
				const float top = h.lunge > 0 ? speed + 1500 : speed; // (a lunge as Mario's: 1500 more, a quarter second)
				const V wv = wl > 40 ? mul(want, fminf(top, wl * 3) / wl) : v(0, 0, 0);
				h.vel = add(h.vel, mul(sub(wv, h.vel), fminf(1, dt * (h.lunge > 0 ? 8.0f : h.down > 0 ? 1.0f : 2.3f)) /* (long glides, wide turns: NHL 94) */));
				h.at = hkClamp(add(h.at, mul(h.vel, dt)), 90), h.at.y = hkIce;
				const float sp = sqrtf(h.vel.x * h.vel.x + h.vel.z * h.vel.z);
				hkMark(h.lastMark, h.markT, h.at, sp, dt);
				if (sp > 60 && h.down <= 0) {
					float a = atan2f(h.vel.x, h.vel.z) - h.yaw;
					while (a > kPi) a -= 2 * kPi;
					while (a < -kPi) a += 2 * kPi;
					h.yaw += a * fminf(1, dt * 8);
				} else if (h.goalie) {
					float a = (s > 0 ? kPi : 0) - h.yaw;
					while (a > kPi) a -= 2 * kPi;
					while (a < -kPi) a += 2 * kPi;
					h.yaw += a * fminf(1, dt * 5);
				}
				hkDrawPlayer(h, sp);
			}
		} else if (hkState == 3 && hkShineBring > 0 && hkShine && game().object_set_position) { // won: the Shine comes to Mario
			hkShineBring -= dt;
			SmsVec3 s3 = {p.position.x, p.position.y + 80, p.position.z};
			game().object_set_position(hkShine, &s3);
		}
		if (hkState != 1) // between games: the players stand about the rink, the puck at the middle
			for (size_t i = 0; i < hp.size(); i++)
				hp[i].down = 0, hp[i].wind = 0, hkDrawPlayer(hp[i], 0);
		toyFrame(m, hkPuck, 0), draw(mPuck, m);
		if (hkState == 1 && hkOwner == -2) { // with the puck: where his shot goes (a red ring on the goal), whom X passes to (an arrow over him)
			const float fy = hkMarioYaw;
			const V mfwd = v(sinf(fy), 0, cosf(fy));
			V at;
			if (hkAim(hkPuck, mfwd, at))
				toyFrame(m, add(at, v(0, 55, 0)), kPi / 2), draw(mHkAim, m);
			const int t = hkPassPick(hkMarioAt, mfwd);
			if (t >= 0)
				toyFrame(m, add(hp[t].at, v(0, 230 + 12 * sinf((float)now * 6), 0)), (float)now * 2), draw(mHkPassMark, m);
		}
		if (hkCrowd > 0) { // the crowd: Piantas' voices from the stands, a few a second (cheers, or boos)
			hkCrowd -= dt;
			if (frand(itemSeed) < 6 * dt) {
				const uint32_t id = hkCrowdCheer ? hkCheer(frand(itemSeed)) : hkBoo(frand(itemSeed));
				sound(id, add(hkRef, v(-300 - 500 * frand(itemSeed), 300, (frand(itemSeed) - 0.5f) * 3000)));
			}
		}
		// the skates' marks on the ice, fading
		if (!marks.empty() && SMS_API_HAS(&api(), models) && api().models->draw_triangles) {
			static std::vector<SmsCorner> c;
			c.clear();
			for (size_t i = 0; i < marks.size();) {
				SkateMark& k = marks[i];
				k.life -= dt;
				if (k.life <= 0) {
					marks[i] = marks.back(), marks.pop_back();
					continue;
				}
				const V d = sub(k.b, k.a);
				const float l = sqrtf(d.x * d.x + d.z * d.z) + 0.01f, w = 3.0f;
				const V sd = v(-d.z / l * w, 0, d.x / l * w);
				const float f = fminf(1, k.life / 3);
				SmsCorner q;
				q.r = (uint8_t)(200 + 50 * f), q.g = (uint8_t)(225 + 28 * f), q.b = 255, q.a = 255;
				const V pts[4] = {sub(k.a, sd), add(k.a, sd), add(k.b, sd), sub(k.b, sd)};
				const int ord[6] = {0, 2, 1, 0, 3, 2};
				if (f > 0.15f)
					for (int j = 0; j < 6; j++)
						q.x = pts[ord[j]].x, q.y = pts[ord[j]].y, q.z = pts[ord[j]].z, c.push_back(q);
				i++;
			}
			if (!c.empty())
				api().models->draw_triangles(&c[0], (int)c.size());
		}
	}
	// a player drawn: leaning into his skating, swaying stride to stride; down on the ice when knocked over; his stick
	// (wound up for a shot), his skates; a Pianta goalie put where he is instead
	void hkDrawPlayer(HPlayer& h, float sp)
	{
		if (h.goalie && hkPutGoalie(h))
			return;
		if (tooFar(h.at.x, h.at.z))
			return;
		float m[3][4];
		const V at = add(h.at, v(0, 18, 0)); // (up on his blades)
		// knocked down (NHL 94's big hit): over onto his back in a quarter second, sliding, up again in the last third
		float flat = 0;
		if (h.down > 0) {
			const float k = 1 - h.down / fmaxf(0.1f, h.downFor);
			flat = k < 0.2f ? k / 0.2f : k > 0.7f ? (1 - k) / 0.3f : 1;
		}
		const float lean = h.down > 0 ? -1.45f * flat : fminf(0.35f, sp / 2500), sway = sp > 100 && h.down <= 0 ? 0.12f * sinf(h.phase * 6) : 0;
		const float roll = h.down > 0 ? 0.15f * sinf(h.phase * 9) * (1 - flat) : sway, swing = h.wind > 0 ? -0.9f * fminf(1, h.wind / fmaxf(0.2f, h.windFor)) : h.cool > 0.3f ? 0.5f : 0;
		const V base = at;
		const float yawWas = h.yaw; // tackled: spun round twice, fast then slowing (drawn so; his way kept)
		if (h.spin > 0) {
			const float k = 1 - h.spin / 0.9f;
			h.yaw += 4 * kPi * (1 - (1 - k) * (1 - k));
		}
		if (h.team == 0) {
			toyFrame(m, base, h.yaw, lean, v(0, 0, 0), roll), draw(mHkElf[h.goalie ? 1 : 0], m);
			toyFrame(m, add(base, v(sinf(h.yaw) * lean * kElfNeckY, kElfNeckY * cosf(lean), cosf(h.yaw) * lean * kElfNeckY)), h.yaw, lean * 0.5f), draw(mHkElfHead[h.goalie ? 1 : 0], m);
		} else {
			toyFrame(m, base, h.yaw, lean, v(0, 0, 0), roll), draw(tsBody, m), draw(tsHead, m), draw(tsHat, m), draw(tsArm[0], m), draw(tsArm[1], m);
			const float stride = h.down > 0 ? 0 : 0.4f * sinf(h.phase * 6) * (sp > 100);
			toyFrame(m, base, h.yaw, lean + stride, v(0, 50, 0), roll), draw(tsLeg[0], m);
			toyFrame(m, base, h.yaw, lean - stride, v(0, 50, 0), roll), draw(tsLeg[1], m);
		}
		toyFrame(m, base, h.yaw, lean, v(0, 0, 0), roll), draw(mSkates, m);
		toyFrame(m, base, h.yaw, swing, v(10, 100, 24), roll), draw(mStick, m);
		h.yaw = yawWas;
	}
	// the puck off the screen (Allebale, Dec 12): an arrow at the screen's edge, pointing to it
	void hkPuckArrow(const SmsDrawApi* dr, float cw, float ch)
	{
		if (!dr->triangle || !SMS_API_HAS(&api(), camera) || !api().camera->get || api().camera->size < offsetof(SmsCameraApi, world_to_canvas) + sizeof(void*) ||
		    !api().camera->world_to_canvas)
			return;
		SmsCamera cam;
		memset(&cam, 0, sizeof cam);
		cam.size = sizeof cam;
		if (!api().camera->get(&cam) || !cam.valid)
			return;
		const SmsVec3 pk = {hkPuck.x, hkIce + 10, hkPuck.z};
		float sx = 0, sy = 0;
		const float edge = 46;
		const bool front = api().camera->world_to_canvas(&pk, &sx, &sy, nullptr) != 0;
		if (front && sx > edge && sx < cw - edge && sy > edge && sy < ch - edge)
			return; // on the screen
		// which way: the puck as the camera sees it, across and up (right behind it too)
		const float xc = cam.view[0][0] * pk.x + cam.view[0][1] * pk.y + cam.view[0][2] * pk.z + cam.view[0][3];
		const float yc = cam.view[1][0] * pk.x + cam.view[1][1] * pk.y + cam.view[1][2] * pk.z + cam.view[1][3];
		float dx = front ? sx - cw / 2 : xc, dy = front ? sy - ch / 2 : -yc;
		const float l = sqrtf(dx * dx + dy * dy);
		if (l < 0.001f)
			return;
		dx /= l, dy /= l;
		const float t = fminf(fabsf(dx) > 0.001f ? (cw / 2 - edge) / fabsf(dx) : 1e9f, fabsf(dy) > 0.001f ? (ch / 2 - edge) / fabsf(dy) : 1e9f);
		const float ax = cw / 2 + dx * t, ay = ch / 2 + dy * t;
		const float px = -dy, py = dx; // across the arrow
		const float pulse = 1 + 0.12f * sinf((float)now * 8);
		for (int k = 0; k < 2; k++) { // a dark edge, then the yellow
			const float z = (k ? 22.0f : 28.0f) * pulse, b = k ? 0 : 4;
			const float tipx = ax + dx * (z * 0.6f + b), tipy = ay + dy * (z * 0.6f + b), backx = ax - dx * z * 0.6f, backy = ay - dy * z * 0.6f;
			dr->triangle(tipx, tipy, backx + px * z * 0.55f, backy + py * z * 0.55f, backx - px * z * 0.55f, backy - py * z * 0.55f,
			             k ? SMS_RGBA(255, 220, 40, 245) : SMS_RGBA(20, 20, 24, 220));
		}
		if (dr->circle) // the puck under it
			dr->circle(ax - dx * 22, ay - dy * 22, 7 * pulse, SMS_RGBA(20, 20, 24, 235));
	}
	void hockeyHud()
	{
		if (!hockeyHere || !SMS_API_HAS(&api(), draw) || (hkState != 1 && hkMsgT <= 0))
			return;
		const SmsDrawApi* dr = api().draw;
		float cw = 640, ch = 480;
		if (dr->canvas)
			dr->canvas(&cw, &ch);
		char buf[384];
		if (hkState == 1) {
			const int t = (int)ceilf(fmaxf(0, hkClock));
			if (hkPeriod > 3)
				snprintf(buf, sizeof buf, T("Overtime   %d:%02d   Elves %d - %d Soldiers"), t / 60, t % 60, hkScore[0], hkScore[1]);
			else
				snprintf(buf, sizeof buf, T("Period %d   %d:%02d   Elves %d - %d Soldiers"), hkPeriod, t / 60, t % 60, hkScore[0], hkScore[1]);
			say(dr, cw / 2, 18, 20, SMS_RGBA(255, 255, 255, 255), SMS_TEXT_CENTER | SMS_TEXT_OUTLINE, buf);
			// the boost: a bar, grey while it rests
			const float bw = 120, bx = cw / 2 - bw / 2, by = 44, f = hkBoostCool > 0 ? 1 - hkBoostCool / 4.0f : hkStamina / 2.0f; // (resting: filling back up)
			if (dr->rect) {
				dr->rect(bx - 2, by - 2, bw + 4, 12, SMS_RGBA(0, 0, 0, 160));
				dr->rect(bx, by, bw * fmaxf(0, fminf(1, f)), 8, hkBoostCool > 0 ? SMS_RGBA(150, 150, 150, 220) : SMS_RGBA(90, 200, 255, 240));
			}
			hkPuckArrow(dr, cw, ch);
			if (hkByGoalie)
				say(dr, cw / 2, ch * 0.78f, 22, SMS_RGBA(255, 255, 255, 255), SMS_TEXT_CENTER | SMS_TEXT_OUTLINE, btnLine(0, N_("%s   End the match")));
		}
		if (hkMsgT > 0 && !viaFludd(hkMsg, hkMsgT, hkSaidT))
			say(dr, cw / 2, ch * 0.3f, 28, SMS_RGBA(255, 230, 90, 255), SMS_TEXT_CENTER | SMS_TEXT_OUTLINE, T(hkMsg));
	}

	// ==== the snowmobile race (a level's "Race start" and "Race gate N" markers, its "Snowmobile" surfing Blooper
	// and its "Race Shine", kept out of reach): cross the start on the snowmobile and the clock starts (a minute: Allebale won it in one);
	// through every gate in turn and back over the start line, the Shine comes down to it. Off the snowmobile, or
	// the time up: back to the start to try again (crashing hard is the game's own: Mario's lost, the race starts over).
	struct Gate { V at; float yaw; };
	std::vector<Gate> gates;
	Gate raceStart = {{0, 0, 0}, 0};
	SmsObject sledObj = 0, raceShine = 0;
	V sledHome = {0, 0, 0}, shineHome = {0, 0, 0};
	int raceLooks = 0, nextGate = 0, raceState = 0; // 0 waiting at the start, 1 racing, 2 won
	float raceTime = 0, raceMsg = 0, offSled = 0, sideWas = 0, shineBring = 0;
	bool ridden = false;
	const char* raceText = "";
	bool sledHidden = false;
	SmsMesh sledMesh = 0, gatePole = 0, gateBanner = 0, gateLit = 0;
	// the race's ride as Santa's sled (setting "race_ride": 0 the sled and two reindeer, 1 the snowmobile): a little
	// sleigh Mario sits in, two reindeer before it in harness, their legs galloping as he goes
	SmsMesh miniSleigh = 0, deerBare = 0, deerFront = 0, deerHind = 0, strap = 0;
	float gallop = 0, sledSpeed = 0;
	static const uint32_t kSurf = 0x810446;
	float sideOf(const Gate& g, V p) const { return sinf(g.yaw) * (p.x - g.at.x) + cosf(g.yaw) * (p.z - g.at.z); }
	// the elf who starts the race: an NPC standing within 1500 of the start line
	bool raceElfAt(SmsObject npc)
	{
		SmsVec3 at;
		if (gates.empty() || !game().object_position || !game().object_position(npc, &at))
			return false;
		const float dx = at.x - raceStart.at.x, dz = at.z - raceStart.at.z;
		return dx * dx + dz * dz < 1500.0f * 1500.0f;
	}
	void raceArm()
	{
		raceState = 1, nextGate = 0, raceTime = 60, offSled = 0, ridden = false, raceText = N_("Go!"), raceMsg = 1.5f;
		sound(0x3867, raceStart.at);
	}
	// out of the race (crashed, off the snowmobile, or out of time): Mario lost, the episode starts over
	void raceLose(const char* why)
	{
		raceState = 3, raceText = why, raceMsg = 4.0f;
		if (player().hurt)
			player().hurt(8);
	}
	void raceReset(const char* why)
	{
		raceState = 0, nextGate = 0, raceTime = 0, offSled = 0;
		raceText = why, raceMsg = why[0] ? 3.0f : 0;
		// Mario and the snowmobile back behind the start line, facing along the course
		const V back = v(raceStart.at.x - sinf(raceStart.yaw) * 500, raceStart.at.y + 50, raceStart.at.z - cosf(raceStart.yaw) * 500);
		SmsVec3 at = {back.x, back.y, back.z}, still = {0, 0, 0};
		if (player().set_status)
			player().set_status(0x0C400201, 0); // standing (off it, if he was on it)
		player().set_position(&at), player().set_velocity(&still);
		if (player().set_yaw)
			player().set_yaw(raceStart.yaw * 57.29578f);
		if (sledObj && game().object_set_position) {
			SmsVec3 s = {back.x + sinf(raceStart.yaw) * 160, raceStart.at.y, back.z + cosf(raceStart.yaw) * 160};
			game().object_set_position(sledObj, &s);
		}
	}
	// ---- the snowmobile's own sound (Allebale, Dec 11): the Blooper's water sounds left out while Mario rides it, and in
	// their place a two-stroke engine made here, its revs following his speed (short clips laid end to end, each fading
	// into the next: audio->play_clip), the snow hissing under it, a rev as it sets off and a crunch landing a jump
	bool canClip() const
	{
		return SMS_API_HAS(&api(), audio) && api().audio->size >= offsetof(SmsAudioApi, play_clip) + sizeof(void*) && api().audio->play_clip;
	}
	struct Engine { double phase = 0; float lp = 0, hp = 0, hpIn = 0, rpm = 0.2f, buzz = 0; unsigned seed = 7; };
	Engine engine;
	float engineHop = 0, sledFx = 0;
	bool sledRiding = false;
	std::vector<int16_t> engineClip, revClip, crunchClip;
	static const int kSfxRate = 32000;
	// `n` samples of the engine at `rpm` (0 idle .. 1 flat out), from `e` (left where `keep` samples in), louder with `gain`;
	// the snow's hiss under it by `snow`
	static void engineSound(Engine& e, std::vector<float>& out, int n, int keep, float rpm0, float rpm1, float snow, float gain)
	{
		out.resize(n);
		Engine kept = e;
		for (int i = 0; i < n; i++) {
			if (i == keep)
				kept = e;
			const float k = (float)i / n, rpm = rpm0 + (rpm1 - rpm0) * k;
			const double f0 = 34.0 + rpm * 150.0; // firings a second
			e.phase += f0 / kSfxRate;
			const float fr = (float)(e.phase - floor(e.phase));
			e.seed = e.seed * 1664525u + 1013904223u;
			const float noise = ((e.seed >> 9) & 0xFFFF) / 32768.0f - 1.0f;
			// a firing: a sharp knock dying away, rough (two-stroke), over a buzzing saw a little out of step
			const float knock = expf(-fr * 9.0f) * (0.75f + 0.5f * noise) - 0.11f;
			e.buzz += (float)((f0 * 2.01) / kSfxRate);
			e.buzz -= floorf(e.buzz);
			const float saw = 2 * e.buzz - 1;
			float x = 0.62f * knock + 0.16f * saw + 0.10f * noise * (1 - fr);
			const float cut = 0.10f + rpm * 0.16f; // brighter as it revs
			e.lp += (x - e.lp) * cut;
			// the snow: hiss (noise, its lows taken out)
			e.hp = 0.92f * (e.hp + noise - e.hpIn), e.hpIn = noise;
			out[i] = gain * (e.lp * (0.85f + 0.3f * rpm) + snow * 0.22f * e.hp);
		}
		if (keep < n)
			e = kept;
	}
	static void toClip(const std::vector<float>& in, std::vector<int16_t>& out, int fadeIn, int fadeOut)
	{
		const int n = (int)in.size();
		out.resize(n);
		for (int i = 0; i < n; i++) {
			float g = 1;
			if (i < fadeIn)
				g = (float)i / fadeIn;
			if (n - 1 - i < fadeOut)
				g = fminf(g, (float)(n - 1 - i) / fadeOut);
			const float v_ = in[i] * g * 32767.0f;
			out[i] = (int16_t)(v_ > 32767 ? 32767 : v_ < -32768 ? -32768 : v_);
		}
	}
	// Santa's sled's sounds (Allebale, Dec 17: no engine, no reindeer voices; the sounds made here "sounded like ass"):
	// sounds/sled.ogg (Allebale's sledding recording, looped: its end faded into its start) played in clips laid end to
	// end as the engine's, louder the faster
	std::vector<int16_t> sledPcm, sledClip;
	bool sledPcmTried = false;
	size_t sledAt = 0;
	float sledHop = 0, sledLoud = 0;
	bool sledLoad()
	{
		if (!sledPcmTried) {
			sledPcmTried = true;
			int channels = 0, rate = 0;
			short* out = nullptr;
			const std::string path = std::string(api().core->mod_dir(handle())) + "/sounds/sled.ogg";
			const int frames = stb_vorbis_decode_filename(path.c_str(), &channels, &rate, &out);
			if (frames > 0 && out && channels > 0) {
				sledPcm.resize(frames);
				for (int i = 0; i < frames; i++) {
					int sum = 0;
					for (int c = 0; c < channels; c++)
						sum += out[i * channels + c];
					sledPcm[i] = (int16_t)(sum / channels);
				}
				if (rate != kSfxRate)
					warn("sounds/sled.ogg is at %d a second, not %d", rate, kSfxRate);
			} else
				warn("sounds/sled.ogg could not be read");
			free(out);
		}
		return !sledPcm.empty();
	}
	void sledSound(const SmsPlayer& p, float dt, bool riding)
	{
		if (setting("race_ride", 0) == 0) {
			sledFx -= dt;
			if (riding && !sledRiding)
				sledHop = 0, sledLoud = 0;
			sledRiding = riding;
			if (!riding || !canClip())
				return;
			// (no whip: Allebale, Dec 17: "a high pitched whipping sound that sounds bad")
			// the sledding: louder the faster, quiet standing still
			const float want = fminf(1.0f, fmaxf(0.0f, p.forward_speed / 30.0f));
			sledLoud += (want - sledLoud) * fminf(1.0f, dt * 3.0f);
			sledHop -= dt;
			if (sledHop > 0 || !sledLoad())
				return;
			const int n = (int)(0.30f * kSfxRate), hop = (int)(0.18f * kSfxRate), fade = n - hop;
			const float vol = setting("sled_volume", 100) / 100.0f; // the setting's slider
			if (sledLoud > 0.03f && vol > 0) {
				std::vector<float> f(n);
				for (int i = 0; i < n; i++)
					f[i] = sledPcm[(sledAt + i) % sledPcm.size()] / 32768.0f * vol;
				toClip(f, sledClip, fade, fade);
				api().audio->play_clip(&sledClip[0], n, kSfxRate, 0.9f * sledLoud);
			}
			sledAt = (sledAt + hop) % sledPcm.size();
			sledHop += 0.18f;
			if (sledHop < -0.1f)
				sledHop = 0;
			return;
		}
		sledFx -= dt;
		if (riding && !sledRiding) // on it: the engine coughs into life
			engine.rpm = 0.15f, engineHop = 0, sledRev();
		sledRiding = riding;
		if (!riding || !canClip())
			return;
		const float want = 0.18f + 0.82f * fminf(1.0f, fmaxf(0.0f, p.forward_speed / 38.0f));
		const float from = engine.rpm;
		engine.rpm += (want - engine.rpm) * fminf(1.0f, dt * (want > engine.rpm ? 3.0f : 1.6f));
		engineHop -= dt;
		if (engineHop > 0)
			return;
		// a clip 0.30 s long every 0.18 s: each fades into the next over 0.12 s
		const int n = (int)(0.30f * kSfxRate), hop = (int)(0.18f * kSfxRate), fade = n - hop;
		std::vector<float> f;
		const float snow = fminf(1.0f, p.forward_speed / 25.0f);
		engineSound(engine, f, n, hop, from, engine.rpm, snow, 0.35f);
		toClip(f, engineClip, fade, fade);
		api().audio->play_clip(&engineClip[0], n, kSfxRate, 1.0f);
		engineHop += 0.18f;
		if (engineHop < -0.1f)
			engineHop = 0;
	}
	void sledRev() // revved, off it goes
	{
		if (!canClip())
			return;
		Engine e = engine;
		std::vector<float> f;
		const int n = (int)(0.9f * kSfxRate);
		f.resize(n);
		std::vector<float> part;
		for (int i = 0; i < n; i += 800) { // up and back down a little
			const float k0 = (float)i / n, k1 = (float)(i + 800) / n;
			const float r0 = k0 < 0.4f ? 0.15f + k0 / 0.4f * 0.8f : 0.95f - (k0 - 0.4f) * 0.5f, r1 = k1 < 0.4f ? 0.15f + k1 / 0.4f * 0.8f : 0.95f - (k1 - 0.4f) * 0.5f;
			engineSound(e, part, std::min(800, n - i), 1 << 30, r0, r1, 0, 0.32f);
			std::copy(part.begin(), part.end(), f.begin() + i);
		}
		toClip(f, revClip, 200, 6000);
		api().audio->play_clip(&revClip[0], n, kSfxRate, 1.0f);
	}
	void sledCrunch() // landing in the snow
	{
		if (!canClip() || sledFx > 0)
			return;
		sledFx = 0.35f;
		const int n = (int)(0.28f * kSfxRate);
		std::vector<float> f(n);
		unsigned seed = 99;
		float lp = 0, grain = 0;
		for (int i = 0; i < n; i++) {
			seed = seed * 1664525u + 1013904223u;
			const float noise = ((seed >> 9) & 0xFFFF) / 32768.0f - 1.0f;
			if (((seed >> 3) & 63) == 0) // the snow's crackle: little grains breaking
				grain = 1;
			grain *= 0.93f;
			lp += (noise - lp) * 0.25f;
			const float k = (float)i / n;
			f[i] = (0.7f * lp + 0.5f * noise * grain) * expf(-k * 5.0f) * (k < 0.02f ? k / 0.02f : 1) * 0.8f +
			       0.5f * sinf(i * 2 * kPi * 70.0f / kSfxRate) * expf(-k * 14.0f); // and a thump
		}
		toClip(f, crunchClip, 40, 600);
		api().audio->play_clip(&crunchClip[0], n, kSfxRate, 0.6f);
	}
	// the race's own music while it's on (music/race.ogg: fast and Christmassy, Allebale), the level's back after
	void raceMusic() { gameMusic("race", raceState == 1); }
	// a game's own music while it's on (music/<name>.ogg: the race's, the hockey match's), the level's back after
	void gameMusic(const char* name, bool on)
	{
		const bool want = on && setting("music", 1) && canPlayMusic() && fanfareT <= 0;
		if (want && zoneTrack != name) {
			const Track* t = loadTrack(name);
			if (!t)
				return;
			zoneTrack = name, zoneMusic = true;
			musicPcm = t->pcm, musicRate = t->rate, musicLoop = t->loop, musicTried = true;
			musicVolume = setting("music_volume", 40);
			musicOn = api().audio->play_music(&musicPcm[0], (int)(musicPcm.size() / 2), musicRate, musicLoop, musicVolume / 100.0f) != 0;
		} else if (!want && zoneTrack == name) {
			zoneTrack.clear();
			musicStop();
			if (christmasLevel && zones.empty())
				musicStart();
		}
	}
	void drawSled(V at, float yaw, bool running)
	{
		const SmsMesh meshes[] = {miniSleigh, deerBare, deerFront, deerHind, deerMesh[1], deerMesh[2], deerMesh[3], strap};
		sledPose(at, yaw, running, gallop, [&](int k, float m[3][4]) { draw(meshes[k], m); });
	}
	void raceTick(const SmsPlayer& p, float dt)
	{
		if (raceLooks < 8 && gates.empty() && game().find_object && game().object_position) {
			raceLooks++;
			SmsObject s = game().find_object("Race start");
			SmsVec3 a;
			if (!s || !game().object_position(s, &a))
				return;
			raceStart.at = v(a.x, a.y, a.z), raceStart.yaw = objectYaw(raceStart.at) * kPi / 180;
			for (int i = 1; i <= 64; i++) {
				char name[24];
				snprintf(name, sizeof name, "Race gate %d", i);
				SmsObject o = game().find_object(name);
				if (!o || !game().object_position(o, &a))
					break;
				Gate g;
				g.at = v(a.x, a.y, a.z), g.yaw = objectYaw(g.at) * kPi / 180;
				gates.push_back(g);
			}
			sledObj = game().find_object("Snowmobile"), raceShine = game().find_object("Race Shine");
			if (sledObj && game().object_position(sledObj, &a))
				sledHome = v(a.x, a.y, a.z);
			if (raceShine && game().object_position(raceShine, &a))
				shineHome = v(a.x, a.y, a.z);
			raceLooks = 99;
			info("a snowmobile race: %d gates%s%s", (int)gates.size(), sledObj ? "" : " (no Snowmobile)", raceShine ? "" : " (no Race Shine)");
			if (!sledMesh)
				sledMesh = make(snowmobile), gatePole = make(raceGatePole), gateBanner = make(raceBanner), gateLit = make(raceBannerLit);
		}
		if (gates.empty())
			return;
		float m[3][4];
		const bool riding = p.status == kSurf;
		sledSound(p, dt, riding && sledObj);
		// the Blooper's own look hidden, every frame (riding it, the game put it back: Allebale saw it in both): the
		// snowmobile or Santa's sled drawn in its place, or under Mario riding it
		if (sledObj && SMS_API_HAS(&api(), actor) && api().actor->set_model_scale)
			api().actor->set_model_scale(sledObj, 0.001f);
		// (Dec 17: Allebale still saw it ridden, the scale not holding then) every part of its model left out of drawing too,
		// every frame
		if (sledObj && partsHave(offsetof(SmsPartsApi, hide) + sizeof(void*))) {
			const int hid = parts->hide(sledObj, "", 1);
			if (!sledHidden) {
				sledHidden = true;
				info("the race's Blooper hidden: %d parts of its model", hid);
				if (partsHave(offsetof(SmsPartsApi, hide_worn) + sizeof(void*)))
					for (int k = 0; k < 12; k++)
						parts->hide_worn(sledObj, k, 1);
			}
		}
		const bool reindeer = setting("race_ride", 0) == 0;
		if (reindeer && !miniSleigh) {
			deerMeshes();
			miniSleigh = make(sleighMini), deerBare = make(deerBodyBare), deerFront = make(deerLegFront), deerHind = make(deerLegHind), strap = make(harnessStrap);
			if (!strap)
				warn("too few models left for Santa's sled (the game keeps 64 for all mods)");
		}
		sledSpeed = riding ? p.forward_speed : 0;
		gallop += dt * (riding ? 1.2f + fminf(p.forward_speed, 40.0f) * 0.11f : 0) * 2 * kPi;
		if (reindeer && strap && deerMesh[3]) {
			SmsVec3 a = p.position;
			float yaw = p.yaw / 57.29578f;
			if (!riding && sledObj && game().object_position(sledObj, &a))
				yaw = objectYaw(sledHome) * kPi / 180;
			if (riding || sledObj)
				drawSled(v(a.x, a.y, a.z), yaw, riding && p.forward_speed > 2); // (its runners on the snow: 50 lower they were under it)
		}
		if (riding && reindeer) {
			if (p.forward_speed > 8 && player().set_position && game().out_of_walls) {
				const float extra = fminf(p.forward_speed, 30.0f) * 0.45f;
				SmsVec3 want = {p.position.x + sinf(p.yaw / 57.29578f) * extra, p.position.y, p.position.z + cosf(p.yaw / 57.29578f) * extra}, out = want;
				game().out_of_walls(&want, 60.0f, &out, nullptr);
				if (fabsf(out.x - want.x) < 0.5f && fabsf(out.z - want.z) < 0.5f)
					player().set_position(&want);
			}
		} else if (riding) {
			toyFrame(m, v(p.position.x, p.position.y + 60, p.position.z), p.yaw / 57.29578f), draw(sledMesh, m);
			// a little faster on snow than the game's Blooper on land: a nudge along his facing, kept out of walls
			if (p.forward_speed > 8 && player().set_position && game().out_of_walls) {
				const float extra = fminf(p.forward_speed, 30.0f) * 0.45f;
				SmsVec3 want = {p.position.x + sinf(p.yaw / 57.29578f) * extra, p.position.y, p.position.z + cosf(p.yaw / 57.29578f) * extra}, out = want;
				game().out_of_walls(&want, 60.0f, &out, nullptr);
				if (fabsf(out.x - want.x) < 0.5f && fabsf(out.z - want.z) < 0.5f)
					player().set_position(&want);
			}
		} else if (sledObj && !reindeer) {
			SmsVec3 a;
			if (game().object_position(sledObj, &a))
				toyFrame(m, v(a.x, a.y + 60, a.z), objectYaw(sledHome) * kPi / 180), draw(sledMesh, m);
		}
		// the gates (and the start, the last one): the next one lit
		for (size_t i = 0; i <= gates.size(); i++) {
			const Gate& g = i < gates.size() ? gates[i] : raceStart;
			if (tooFar(g.at.x, g.at.z))
				continue;
			const V r = v(cosf(g.yaw), 0, -sinf(g.yaw));
			const float half = 450;
			toyFrame(m, add(g.at, mul(r, half)), g.yaw), draw(gatePole, m);
			toyFrame(m, sub(g.at, mul(r, half)), g.yaw), draw(gatePole, m);
			toyFrame(m, g.at, g.yaw); // (the garland 900 wide as made)
			draw(raceState == 1 && (int)i == nextGate ? gateLit : gateBanner, m);
		}
		const V pos = v(p.position.x, p.position.y, p.position.z);
		const float side = sideOf(raceStart, pos);
		const float sdx = pos.x - raceStart.at.x, sdz = pos.z - raceStart.at.z, nearStart = sdx * sdx + sdz * sdz;
		if (raceState == 1) { // (started by talking to the elf at the start)
			raceTime -= dt;
			// on it once, then crashed off it (or knocked off): out
			if (riding)
				ridden = true;
			offSled = !ridden || riding ? 0 : offSled + dt;
			if (raceTime <= 0)
				raceLose(N_("Time's up!"));
			else if (offSled > 0.5f)
				raceLose(N_("Crashed!"));
			else if (nextGate < (int)gates.size()) {
				const Gate& g = gates[nextGate];
				const float dx = pos.x - g.at.x, dz = pos.z - g.at.z;
				if (dx * dx + dz * dz < 650 * 650 && fabsf(pos.y - g.at.y) < 600)
					nextGate++, sound(0x3867, pos), addPuff(add(g.at, v(0, 200, 0)), 40);
			} else if (nearStart < 700 * 700 && ((sideWas < 0) != (side < 0) || nearStart < 500 * 500)) { // home (over the line either way: a track may come back from in front of it): the Shine comes down at the line
				raceState = 2, raceText = N_("You won!"), raceMsg = 4.0f, shineBring = 3.0f;
			}
		}
		// won: the Shine comes to Mario (a Blooper can't be got off, and one riding past it misses it), touched and his. Not if he got off it.
		if (raceState == 2 && shineBring > 0 && riding && raceShine && game().object_set_position) { // (not once he has it: his status changes)
			shineBring -= dt;
			SmsVec3 s = {pos.x, pos.y + 80, pos.z};
			game().object_set_position(raceShine, &s);
		}
		if (raceState == 3 && p.health > 0 && raceMsg <= 0)
			raceState = 0;
		sideWas = side;
		raceMsg -= dt;
		raceMusic();
	}
	// the clock and what's said, at the top of the screen
	void raceHud()
	{
		if (gates.empty() || !SMS_API_HAS(&api(), draw) || (raceState != 1 && raceMsg <= 0))
			return;
		const SmsDrawApi* dr = api().draw;
		float cw = 640, ch = 480;
		if (dr->canvas)
			dr->canvas(&cw, &ch);
		char buf[384];
		if (raceState == 1) {
			const int t = (int)ceilf(raceTime);
			snprintf(buf, sizeof buf, T("%d:%02d   Gate %d of %d"), t / 60, t % 60, nextGate < (int)gates.size() ? nextGate + 1 : (int)gates.size(), (int)gates.size());
			if (nextGate >= (int)gates.size())
				snprintf(buf, sizeof buf, T("%d:%02d   To the finish!"), t / 60, t % 60);
			say(dr, cw / 2, 18, 22, raceTime < 30 ? SMS_RGBA(255, 90, 80, 255) : SMS_RGBA(255, 255, 255, 255), SMS_TEXT_CENTER | SMS_TEXT_OUTLINE, buf);
		}
		if (raceMsg > 0)
			if (!viaFludd(raceText, raceMsg, raceSaidT))
				say(dr, cw / 2, ch * 0.3f, 30, SMS_RGBA(255, 230, 90, 255), SMS_TEXT_CENTER | SMS_TEXT_OUTLINE, T(raceText));
	}

	// one gingerbread man drawn: walking (his limbs swinging), hit by water (trembling, melting lower and wider
	// as he soaks), jumped on (squashed, then his pieces flying apart and falling) or melted away
	// a gnome's pose eased toward what he does: his walk swells and dies away with his speed, a waddle and a lean into it,
	// arms swinging with his steps or hanging and swaying a little as he breathes; a throw wound back over his shoulder
	// and whipped forward, follow through and all; arms up holding Mario, or flinching from the water
	void gnomePose(Ginger& g, float dt)
	{
		g.life += dt;
		const float want = fminf(1.0f, g.speed / 420.0f);
		g.gait += (want - g.gait) * fminf(1.0f, dt * (want > g.gait ? 7.0f : 5.0f));
		g.lean += (0.10f + 0.12f * want - g.lean) * fminf(1.0f, dt * 4.0f) * (want > 0.05f ? 1 : 0) + (0 - g.lean) * fminf(1.0f, dt * 4.0f) * (want > 0.05f ? 0 : 1);
		float k = 1.0f - expf(-dt * 12.0f);
		for (int side = 0; side < 2; side++) {
			const float sgn = side ? 1.0f : -1.0f;
			const float walk = -0.75f * g.gait * sinf(g.phase) * (side ? 1 : -1);
			float x = walk + 0.06f * (1 - g.gait) * sinf(g.life * 1.7f + side * 1.3f), z = 0.10f * sgn * (1 + 0.3f * (1 - g.gait) * sinf(g.life * 2.2f));
			if (g.swing > 0 && side == 1) { // the throw: wound back, whipped over, followed through
				const float t = 1 - g.swing / 0.35f;
				x = t < 0.35f ? 1.1f * (t / 0.35f) : t < 0.6f ? 1.1f - 3.9f * ((t - 0.35f) / 0.25f) : -2.8f + 1.9f * ((t - 0.6f) / 0.4f);
				z = 0.25f, k = 1.0f - expf(-dt * 40.0f);
			} else if (g.swing > 0) // the other arm out for balance
				x = -0.5f, z = -0.45f;
			if (g.hold > 0)
				x = -3.0f, z = 0.25f * sgn;
			if (g.hurt > 0) // flinching, arms up, shaking
				x = -2.0f + 0.15f * sinf(g.life * 31 + side), z = 0.4f * sgn;
			g.armX[side] += (x - g.armX[side]) * k, g.armZ[side] += (z - g.armZ[side]) * k;
		}
	}
	void drawGinger(const Ginger& g, float speed)
	{
		float sy = 1.0f, sw = 1.0f;                         // his height and width, times his own
		if (g.kind == 1)                                    // a gnome: a little smaller than Mario
			sy = sw = kGnomeScale;
		const float thin = g.kind == 1 ? 1.0f : 0.62f;      // how thick a cookie is (a gnome is round)
		const float soak = g.wet / 5.0f;                    // 0 dry, 1 melted
		sy -= 0.25f * soak, sw += 0.12f * soak;
		float shake = g.hurt > 0 ? 4.0f * sinf(g.hurt * 70.0f) : 0.0f;
		float burst = -1;                                   // jumped on: 0..1 through his falling apart
		float flat = 1.0f, spread = 0.0f;                   // splatted on a wall: how thick still; arms and legs out
		if (g.dying > 0 && g.dieKind == 1) {                // melted: down into a puddle of dough
			const float k = g.dying / 1.2f;
			sy *= 1.0f - 0.92f * k, sw *= 1.0f + 0.9f * k, shake = 0;
		} else if (g.dying > 0 && g.dieKind == 2) {         // splatted: flat against the wall, then sliding down it
			const float k = g.dying < 0.12f ? g.dying / 0.12f : 1.0f;
			flat = 1.0f - 0.85f * k, spread = k, sw *= 1.0f + 0.3f * k, shake = 0;
		} else if (g.dying > 0) {
			if (g.dying < 0.15f)
				sy *= 1.0f - 2.8f * g.dying, sw *= 1.0f + 2.0f * g.dying; // squashed flat first
			else
				burst = (g.dying - 0.15f) / 1.05f, sy *= 0.58f, sw *= 1.3f;
		}
		const V right = v(cosf(g.yaw), 0, -sinf(g.yaw)), up = v(0, 1, 0), fwd = v(sinf(g.yaw), 0, cosf(g.yaw));
		const bool gnome = g.kind == 1 && g.dying <= 0;
		const float swing = gnome ? 0.6f * g.gait * sinf(g.phase) : speed > 1 ? 0.55f * sinf(g.phase) : 0.0f;
		// a gnome's bob: up over each foot as it passes under him, smooth (twice a stride); breathing when he stands
		const float bob = gnome ? 5.0f * g.gait * cosf(g.phase) * cosf(g.phase) + 1.2f * (1 - g.gait) * sinf(g.life * 2.2f)
		                        : speed > 1 ? 4.0f * fabsf(sinf(g.phase)) : 0.0f;
		if (gnome)
			sy *= 1.0f + 0.015f * (1 - g.gait) * sinf(g.life * 2.2f);
		// a piece's frame: its own x, y, z turned about x (a swing forward and back) and z (out to the side)
		auto frame = [&](float m[3][4], V at, float swingX, float outZ) {
			float cx = cosf(swingX), sx = sinf(swingX), cz = cosf(outZ), sz = sinf(outZ);
			V ax = add(mul(right, cz), mul(up, sz));
			V ay = add(mul(up, cz * cx), add(mul(right, -sz * cx), mul(fwd, sx)));
			V az = sub(mul(fwd, cx), mul(add(mul(up, cz), mul(right, -sz)), sx));
			ax = mul(ax, sw), ay = mul(ay, sy), az = mul(az, sw * thin * flat);
			m[0][0] = ax.x, m[0][1] = ay.x, m[0][2] = az.x, m[0][3] = at.x;
			m[1][0] = ax.y, m[1][1] = ay.y, m[1][2] = az.y, m[1][3] = at.y;
			m[2][0] = ax.z, m[2][1] = ay.z, m[2][2] = az.z, m[2][3] = at.z;
		};
		// flying apart: a piece pushed out its way and up, falling, tumbling
		// Once down, it lies flat on its back on the ground (its frame's origin `rest` above it), where it landed,
		// settling there over 0.15 s; before, its origin was held off the ground but the piece kept standing up from
		// it, so his body hung in the air (Allebale).
		auto fly = [&](V at, V way, float spin, float rest, float& swingX, float& outZ) -> V {
			if (burst < 0)
				return at;
			const float t = burst * 1.05f;
			// when it comes down to the ground: 330 t - 900 t^2 = drop (the later root)
			const float drop = g.at.y + rest - at.y;
			const float disc = 330.0f * 330.0f - 4 * 900.0f * drop;
			const float land = disc > 0 ? (330.0f + sqrtf(disc)) / 1800.0f : 0.0f;
			const float tt = t < land ? t : land;
			V o = add(mul(way, 260.0f * tt), v(0, 330.0f * tt - 900.0f * tt * tt, 0));
			const float sx = swingX + spin * tt * 9, oz = outZ + spin * tt * 5;
			if (t < land) {
				swingX = sx, outZ = oz;
				return add(at, o);
			}
			const float k = fminf((t - land) / 0.15f, 1.0f); // settling flat
			swingX = sx + (-1.5708f - sx) * k, outZ = oz * (1 - k);
			o.y = drop;
			return add(at, o);
		};
		float m[3][4];
		V base = add(add(g.at, v(0, bob, 0)), mul(right, shake));
		if (g.dieKind == 2 && g.dying > 0.4f) // sliding down the wall
			base.y -= 60.0f * (g.dying - 0.4f) * (g.dying - 0.4f) * 3.0f;
		float bx = 0, bz = 0;
		if (gnome) // leaning into his walk, waddling side to side with his steps
			bx = g.lean + (g.swing > 0 ? 0.25f * sinf(kPi * (1 - g.swing / 0.35f)) : 0), bz = 0.07f * g.gait * sinf(g.phase);
		// (fly first, on its own: it turns bx and bz, and a call's arguments may be read in any order, so passed
		// alongside they were read before it, and the body never lay down; Allebale saw it standing in the air)
		const V bodyAt = fly(base, v(0, 0.3f, 0), 0.4f, 23.0f * sw, bx, bz);
		frame(m, bodyAt, bx, bz);
		draw(g.kind == 1 ? nBody : gBody, m);
		for (int side = 0; side < 2; side++) {
			const float sgn = side ? 1.0f : -1.0f;
			V hip = add(base, add(mul(right, kHipX * sgn * sw), mul(up, kHipY * sy)));
			float lx = swing * (side ? 1 : -1), lz = 0.6f * spread * sgn;
			if (gnome) // the leg swinging forward lifts out a little (a waddle)
				lz += 0.05f * g.gait * sgn * fmaxf(0.0f, sinf(g.phase) * (side ? 1 : -1));
			V hipAt = fly(hip, add(mul(right, sgn * 0.8f), mul(fwd, 0.3f)), sgn, 12.0f * sw, lx, lz);
			frame(m, hipAt, lx, lz);
			draw(g.kind == 1 ? nLeg[side] : gLeg[side], m);
			V shoulder = add(base, add(mul(right, kShoulderX * sgn * sw), mul(up, kShoulderY * sy)));
			if (gnome) // carried with his body as it leans and waddles
				shoulder = add(base, add(add(mul(right, kShoulderX * sgn * sw + kShoulderY * sy * -sinf(bz)), mul(up, kShoulderY * sy * cosf(bx) * cosf(bz))), mul(fwd, kShoulderY * sy * sinf(bx))));
			float armSwing = -swing * 0.8f * (side ? 1 : -1), armOut = 0;
			if (g.swing > 0 && side == 1) // his right arm swung at Mario: up and forward, then down
				armSwing = -2.4f * (g.swing / 0.35f), armOut = 0.3f;
			if (g.hold > 0) // holding Mario up over his head: both arms straight up
				armSwing = -3.0f, armOut = 0.25f * sgn;
			if (g.hurt > 0) // flinching from the water: arms up over him
				armSwing = -2.0f, armOut = 0.4f * sgn;
			if (gnome) // (eased: gnomePose), leaning with his body
				armSwing = g.armX[side] + bx, armOut = g.armZ[side] + bz;
			if (spread > 0) // splatted: arms flung out wide
				armSwing = 0, armOut = 1.3f * spread * sgn;
			V shAt = fly(shoulder, add(mul(right, sgn * 1.0f), mul(fwd, -0.4f)), -sgn, 11.0f * sw, armSwing, armOut);
			frame(m, shAt, armSwing, armOut);
			draw(g.kind == 1 ? nArm[side] : gArm[side], m);
		}
	}

	// Ice floes: where a level puts invisible coins named "Ice floe N" on the water (their y the water's top,
	// their scale x a hundredth of their size across), floating slabs of ice Mario stands on: bobbing, and
	// sinking and tipping toward him under his weight (api->bodies, the game's moving ground; drawn by the mod)
	const SmsBodiesApi* bodies = nullptr;
	struct Floe {
		SmsBody body;
		V at;
		float r, yaw, phase;
		float sink, vsink, tx, vtx, tz, vtz; // sinking, and tipping about x and z, with their speeds
		std::vector<V> pts;                    // its outline in its own frame (round y)
		std::vector<SmsCorner> shape;          // its triangles in its own frame, coloured (drawn)
		std::vector<SmsVec3> solid;            // and its solid shape
		bool on;                               // Mario on it last frame
	};
	std::vector<Floe> floes;
	int floeLooks = 0;
	double floeClock = -1;
	void floeShape(Floe& f, unsigned seed)
	{
		// an uneven slab of sea ice, the same each time for the same floe: a snowy top a little domed, a bevelled
		// rim, its sides pale above the water and deep blue below it, narrowing down to its bottom
		const int n = 12;
		const float top = 60, rim = 40, line = -15, bottom = -160;
		std::vector<float> wob(n);
		f.pts.clear();
		for (int k = 0; k < n; k++) {
			seed = seed * 1103515245u + 12345u;
			wob[k] = 0.82f + 0.26f * ((seed >> 16) & 1023) / 1023.0f;
			const float a = 2 * kPi * k / n + 0.2f * (((seed >> 6) & 255) / 255.0f - 0.5f);
			f.pts.push_back(v(cosf(a) * f.r * wob[k], 0, sinf(a) * f.r * wob[k]));
		}
		Mesh m;
		const V c = v(0, top + 6, 0);
		const V up = v(0, 1, 0);
		// a triangle the right way out: `out` the way its front faces
		struct Face {
			static void tri(Mesh& m, V a, V b, V c2, V out, Rgb col)
			{
				if (dot(cross(sub(b, a), sub(c2, a)), out) < 0)
					std::swap(b, c2);
				m.tri(a, b, c2, col);
			}
		};
		for (int k = 0; k < n; k++) {
			const V a = f.pts[k], b = f.pts[(k + 1) % n], mid = mul(add(a, b), 0.5f);
			const unsigned h = (seed >> (k % 16)) ^ (unsigned)(k * 2654435761u);
			const bool snow = (h & 3) != 0; // patches of snow on the ice
			const Rgb kTop = snow ? Rgb{246, 250, 255} : Rgb{205, 228, 246};
			const V ia = v(a.x * 0.9f, top, a.z * 0.9f), ib = v(b.x * 0.9f, top, b.z * 0.9f);
			const V oa = v(a.x, rim, a.z), ob = v(b.x, rim, b.z);
			const V wa = v(a.x * 1.01f, line, a.z * 1.01f), wb = v(b.x * 1.01f, line, b.z * 1.01f);
			const V da = v(a.x * 0.85f, bottom, a.z * 0.85f), db = v(b.x * 0.85f, bottom, b.z * 0.85f);
			Face::tri(m, c, ia, ib, up, kTop);                                          // the top
			Face::tri(m, ia, oa, ob, add(up, mid), Rgb{222, 238, 250}), Face::tri(m, ia, ob, ib, add(up, mid), Rgb{222, 238, 250}); // the rim
			Face::tri(m, oa, wa, wb, mid, Rgb{172, 208, 236}), Face::tri(m, oa, wb, ob, mid, Rgb{172, 208, 236}); // above the water
			Face::tri(m, wa, da, db, mid, Rgb{86, 136, 188}), Face::tri(m, wa, db, wb, mid, Rgb{86, 136, 188});   // under it
		}
		f.shape = m.corners;
		// solid: its top level with the rim's inside, and its sides down to the bottom
		Mesh s2;
		for (int k = 0; k < n; k++) {
			const V a = f.pts[k], b = f.pts[(k + 1) % n], mid = mul(add(a, b), 0.5f);
			Face::tri(s2, v(0, top, 0), v(a.x, top - 4, a.z), v(b.x, top - 4, b.z), up, Rgb{255, 255, 255});
			Face::tri(s2, v(a.x, top - 4, a.z), v(a.x, bottom, a.z), v(b.x, bottom, b.z), mid, Rgb{255, 255, 255});
			Face::tri(s2, v(a.x, top - 4, a.z), v(b.x, bottom, b.z), v(b.x, top - 4, b.z), mid, Rgb{255, 255, 255});
		}
		f.solid.resize(s2.corners.size());
		for (size_t k = 0; k < s2.corners.size(); k++)
			f.solid[k].x = s2.corners[k].x, f.solid[k].y = s2.corners[k].y, f.solid[k].z = s2.corners[k].z;
	}
	void floesTick(const SmsPlayer& p)
	{
		if (!bodies)
			return;
		if (floes.empty() && floeLooks < 8 && game().find_object && game().object_position) {
			floeLooks++;
			for (int i = 1; i < 64; i++) {
				char name[24];
				snprintf(name, sizeof name, "Ice floe %d", i);
				SmsObject o = game().find_object(name);
				SmsVec3 at;
				if (!o || !game().object_position(o, &at))
					continue;
				Floe f;
				memset(&f.body, 0, sizeof f.body);
				f.at = v(at.x, at.y, at.z), f.r = 300, f.yaw = 0, f.phase = i * 1.7f;
				f.sink = f.vsink = f.tx = f.vtx = f.tz = f.vtz = 0;
				SmsObjectInfo oi;
				for (int k = 0;; k++) { // its turn and size from the stage's object where it is
					memset(&oi, 0, sizeof oi);
					oi.size = sizeof oi;
					if (!game().object_info || !game().object_info(0, 0xFFFFFFFFu, "", k, &oi))
						break;
					if (fabsf(oi.position.x - at.x) < 30 && fabsf(oi.position.z - at.z) < 30) {
						f.yaw = oi.rotation.y * kPi / 180;
						if (oi.scale.x > 0.5f && oi.scale.x < 20)
							f.r = oi.scale.x * 100;
						break;
					}
				}
				floeShape(f, 977u * i + 13u);
				f.on = false;
				f.body = bodies->create(handle(), &f.solid[0], (int)f.solid.size() / 3, 0x0000); // (not ice: too slippery, Allebale)
				if (!f.body)
					continue;
				floes.push_back(f);
			}
			if (!floes.empty())
				floeLooks = 99, info("%d ice floes float here", (int)floes.size());
		}
		const double now = api().core->time();
		float dt = floeClock < 0 ? 0.0f : (float)(now - floeClock);
		floeClock = now;
		if (dt > 0.1f)
			dt = 0.1f;
		static std::vector<SmsCorner> drawn;
		drawn.clear();
		for (size_t i = 0; i < floes.size(); i++) {
			Floe& f = floes[i];
			// under Mario's weight it sinks a little and tips his way (more the further out he stands)
			float wantSink = 0, wantX = 0, wantZ = 0;
			const bool on = bodies->standing(f.body, 0) != 0;
			if (on) {
				const float dx = p.position.x - f.at.x, dz = p.position.z - f.at.z, c = cosf(f.yaw), sn = sinf(f.yaw);
				const float lx = dx * c - dz * sn, lz = dx * sn + dz * c; // into its own frame
				wantSink = -30;
				wantZ = -0.10f * lx / f.r, wantX = 0.10f * lz / f.r;
				if (!f.on) { // landed: a dip and a lurch his way, and a splash at its edge (a little less: too much, Allebale)
					f.vsink -= 90 + fminf(fabsf(p.velocity.y) * 0.35f, 100);
					f.vtx += wantX * 2.5f, f.vtz += wantZ * 2.5f;
					if (game().splash && game().size >= offsetof(SmsGameApi, splash) + sizeof(void*)) {
						const float l = sqrtf(dx * dx + dz * dz) + 1;
						SmsVec3 at = {f.at.x + dx / l * f.r, f.at.y, f.at.z + dz / l * f.r};
						game().splash(&at, 18);
					}
				}
			} else if (f.on) // jumped off: it bobs back up
				f.vsink += 45;
			f.on = on;
			const float k = 32, d = 6.5f; // springs, soft, a little bouncy
			f.vsink += (k * (wantSink - f.sink) - d * f.vsink) * dt, f.sink += f.vsink * dt;
			f.vtx += (k * (wantX - f.tx) - d * f.vtx) * dt, f.tx += f.vtx * dt;
			f.vtz += (k * (wantZ - f.tz) - d * f.vtz) * dt, f.tz += f.vtz * dt;
			// and always bobbing on the water, rocking a little
			const float t = (float)now + f.phase, bob = 7 * sinf(t * 1.3f), ax = f.tx + 0.012f * sinf(t * 0.9f), az = f.tz + 0.012f * sinf(t * 1.1f + 1);
			// its frame: turned about y, then tipped about x and z
			const float cy = cosf(f.yaw), sy = sinf(f.yaw), cx = cosf(ax), sx = sinf(ax), cz = cosf(az), sz = sinf(az);
			// R = Ry * Rx * Rz
			const float rx[3][3] = {{cz, -sz, 0}, {cx * sz, cx * cz, -sx}, {sx * sz, sx * cz, cx}};
			const float m[3][4] = {{cy * rx[0][0] + sy * rx[2][0], cy * rx[0][1] + sy * rx[2][1], cy * rx[0][2] + sy * rx[2][2], f.at.x},
			                       {rx[1][0], rx[1][1], rx[1][2], f.at.y + bob + f.sink},
			                       {-sy * rx[0][0] + cy * rx[2][0], -sy * rx[0][1] + cy * rx[2][1], -sy * rx[0][2] + cy * rx[2][2], f.at.z}};
			bodies->place(f.body, m);
			if (tooFar(f.at.x, f.at.z))
				continue;
			for (size_t c = 0; c < f.shape.size(); c++) {
				SmsCorner w = f.shape[c];
				const float x = w.x, y = w.y, z = w.z;
				w.x = m[0][0] * x + m[0][1] * y + m[0][2] * z + m[0][3];
				w.y = m[1][0] * x + m[1][1] * y + m[1][2] * z + m[1][3];
				w.z = m[2][0] * x + m[2][1] * y + m[2][2] * z + m[2][3];
				drawn.push_back(w);
			}
		}
		if (!drawn.empty())
			api().models->draw_triangles(&drawn[0], (int)drawn.size());
	}

	// Level hazards ("level_hazards", On), where a level puts invisible coins named for them (the Super Mario Bros
	// level has them all; drawn with its own pictures, hazard_pictures.h):
	//   "Lift down N"          a column of 4 lifts (398 by 318, 510 apart, its top lift's top where the coin is) going down
	//                          and round again from the top, as Super Mario Bros' lifts do; Mario rides them (api->bodies)
	//   "Jumping fish N"       a fish leaping out of the water the way the coin is turned, 1500 across and 650 up, every
	//                          3.2 s (each a little after the one before); touching it hurts
	//   "Fire jet N"           fire bursting up there for 1.5 s of every 4.5 (each 0.7 s after the one before, so all
	//                          are out together for 1.6 s), a puff of smoke before; it burns Mario
	//   "Falling bridge N" and "Falling bridge N end"   a bridge from the one to the other (480 wide, 80 thick, its top
	//                          where the coins are): it stands for 4 s, falls block by block from its end, and builds itself
	//                          again block by block from its start
	struct LiftCol { V at; std::vector<SmsBody> b; std::vector<float> lastTop; };
	struct Fish { V at, dir; float phase; bool wet; };
	struct Jet { V at; float phase; bool was; };
	struct Bridge { V a, b; std::vector<SmsBody> seg; float len; int n; double trig, rest; bool hasAxe, gateOpen; V axe, gateAt; SmsBody gate; int fallen; };
	std::vector<LiftCol> lifts;
	std::vector<Fish> fishes;
	std::vector<Jet> jets;
	std::vector<Bridge> bridges;
	int hazardLooks = 0;
	double hazardHurt = 0;
	SmsTexture texFish = 0, texLiftTop = 0, texLiftSide = 0, texBridge = 0, texGlow = 0;
	static constexpr float kLiftW = 398, kLiftD = 318, kLiftT = 39, kLiftGap = 510, kLiftSpeed = 170;
	static constexpr int kLiftN = 4;
	static constexpr float kBridgeW = 480, kBridgeT = 80, kBridgeBlock = 80;
	// a box's solid shape, its middle at the origin, its top at y 0
	static std::vector<SmsVec3> boxSolid(float w, float d, float t)
	{
		const float x = w / 2, z = d / 2;
		const V c[8] = {v(-x, -t, -z), v(x, -t, -z), v(x, -t, z), v(-x, -t, z), v(-x, 0, -z), v(x, 0, -z), v(x, 0, z), v(-x, 0, z)};
		static const int f[6][4] = {{4, 7, 6, 5}, {0, 1, 2, 3}, {0, 4, 5, 1}, {1, 5, 6, 2}, {2, 6, 7, 3}, {3, 7, 4, 0}};
		std::vector<SmsVec3> s;
		for (int i = 0; i < 6; i++) {
			const int q[6] = {f[i][0], f[i][1], f[i][2], f[i][0], f[i][2], f[i][3]};
			for (int k = 0; k < 6; k++) {
				SmsVec3 p = {c[q[k]].x, c[q[k]].y, c[q[k]].z};
				s.push_back(p);
			}
		}
		return s; // (out of the box: (b - a) x (c - a) points out)
	}
	static void texQuad(std::vector<SmsTexCorner>& out, V a, V b, V c, V d, float u0, float v0, float u1, float v1, uint8_t lit)
	{
		const V p[6] = {a, b, c, a, c, d};
		const float uv[6][2] = {{u0, v0}, {u1, v0}, {u1, v1}, {u0, v0}, {u1, v1}, {u0, v1}};
		for (int i = 0; i < 6; i++) {
			SmsTexCorner k;
			k.x = p[i].x, k.y = p[i].y, k.z = p[i].z, k.u = uv[i][0], k.v = uv[i][1];
			k.r = k.g = k.b = lit, k.a = 255;
			out.push_back(k);
		}
	}
	// a box drawn: its top in `top`, its sides in `side` (u along each side, a picture every `rep` units), its middle at
	// `at` (top at its y), turned `yaw` (radians) about y
	static void texBox(std::vector<SmsTexCorner>& top, std::vector<SmsTexCorner>& side, V at, float w, float d, float t, float yaw, float rep,
	                   float topU, float topV)
	{
		const float c = cosf(yaw), s = sinf(yaw);
		auto P = [&](float x, float y, float z) { return v(at.x + x * c + z * s, at.y + y, at.z - x * s + z * c); };
		const float x = w / 2, z = d / 2;
		{ // (its top: u along x, topU pictures; v along z, topV)
			const V q[6] = {P(-x, 0, -z), P(-x, 0, z), P(x, 0, z), P(-x, 0, -z), P(x, 0, z), P(x, 0, -z)};
			const float uv[6][2] = {{0, 0}, {0, topV}, {topU, topV}, {0, 0}, {topU, topV}, {topU, 0}};
			for (int i = 0; i < 6; i++) {
				SmsTexCorner k;
				k.x = q[i].x, k.y = q[i].y, k.z = q[i].z, k.u = uv[i][0], k.v = uv[i][1], k.r = k.g = k.b = 255, k.a = 255;
				top.push_back(k);
			}
		}
		texQuad(side, P(-x, 0, z), P(-x, -t, z), P(x, -t, z), P(x, 0, z), 0, 0, w / rep, 1, 200);    // +z
		texQuad(side, P(x, 0, -z), P(x, -t, -z), P(-x, -t, -z), P(-x, 0, -z), 0, 0, w / rep, 1, 170); // -z
		texQuad(side, P(x, 0, z), P(x, -t, z), P(x, -t, -z), P(x, 0, -z), 0, 0, d / rep, 1, 215);     // +x
		texQuad(side, P(-x, 0, -z), P(-x, -t, -z), P(-x, -t, z), P(-x, 0, z), 0, 0, d / rep, 1, 185); // -x
		texQuad(top, P(-x, -t, z), P(-x, -t, -z), P(x, -t, -z), P(x, -t, z), 0, 0, topV, topU, 120);  // underneath
	}
	void hazardTextures()
	{
		if (texFish || !api().models->texture_create)
			return;
		texFish     = api().models->texture_create(handle(), kFishPic, kFishPicW, kFishPicH);
		texLiftTop  = api().models->texture_create(handle(), kLiftTopPic, kLiftTopPicW, kLiftTopPicH);
		texLiftSide = api().models->texture_create(handle(), kLiftSidePic, kLiftSidePicW, kLiftSidePicH);
		texBridge   = api().models->texture_create(handle(), kBridgePic, kBridgePicW, kBridgePicH);
		std::vector<uint8_t> px = softDot(32, 0.15f);
		texGlow     = api().models->texture_create(handle(), &px[0], 32, 32);
	}
	bool marker(const char* name, V& at)
	{
		SmsObject o = game().find_object ? game().find_object(name) : nullptr;
		SmsVec3 p;
		if (!o || !game().object_position || !game().object_position(o, &p))
			return false;
		at = v(p.x, p.y, p.z);
		return true;
	}
	void hazardsLook()
	{
		if (hazardLooks >= 8 || !game().find_object)
			return;
		hazardLooks++;
		char name[40];
		V at, end;
		// the last load's bodies of this stage, to use again: only while every one of them is still there (another
		// stage's are freed by the game as it makes new ones)
		bool spareOk = true;
		for (size_t i = 0; i < liftSpare.size() && spareOk; i++)
			spareOk = bodies && bodies->hide(liftSpare[i]);
		for (size_t i = 0; i < bridgeSpare.size() && spareOk; i++)
			spareOk = bodies && bodies->hide(bridgeSpare[i].second);
		for (size_t i = 0; i < gateSpare.size() && spareOk; i++)
			spareOk = bodies && bodies->hide(gateSpare[i]);
		if (!spareOk)
			liftSpare.clear(), bridgeSpare.clear(), gateSpare.clear();
		if (lifts.empty() && bodies)
			for (int i = 1; i <= 32; i++) {
				snprintf(name, sizeof name, "Lift down %d", i);
				if (!marker(name, at))
					continue;
				LiftCol c;
				c.at = at;
				// (only its top: Mario jumps up through it from below and lands on it, no walls round it)
				std::vector<SmsVec3> s = boxSolid(kLiftW, kLiftD, kLiftT);
				s.resize(6);
				for (int k = 0; k < kLiftN; k++) {
					SmsBody b = 0;
					if (!liftSpare.empty())
						b = liftSpare.back(), liftSpare.pop_back();
					else
						b = bodies->create(handle(), &s[0], (int)s.size() / 3, 0x0000);
					if (b)
						c.b.push_back(b);
				}
				lifts.push_back(c);
			}
		if (fishes.empty())
			for (int i = 1; i <= 32; i++) {
				snprintf(name, sizeof name, "Jumping fish %d", i);
				if (!marker(name, at))
					continue;
				const float a = objectYaw(at) * kPi / 180;
				Fish f = {at, v(sinf(a), 0, cosf(a)), (i - 1) * 0.8f, false};
				fishes.push_back(f);
			}
		if (jets.empty())
			for (int i = 1; i <= 32; i++) {
				snprintf(name, sizeof name, "Fire jet %d", i);
				if (!marker(name, at))
					continue;
				Jet j = {at, (i - 1) * 0.7f, false}; // (each 0.7 s after the one before: then all out for 1.6 s)
				jets.push_back(j);
			}
		if (bridges.empty() && bodies)
			for (int i = 1; i <= 16; i++) {
				snprintf(name, sizeof name, "Falling bridge %d", i);
				if (!marker(name, at))
					continue;
				snprintf(name, sizeof name, "Falling bridge %d end", i);
				if (!marker(name, end))
					continue;
				Bridge br;
				br.a = at, br.b = end, br.trig = -1, br.rest = 0, br.gate = 0, br.gateOpen = false, br.fallen = 0;
				// an axe: the bridge falls only when Mario touches it; a gate (a box from "... gate" to "... gate corner")
				// solid till then
				snprintf(name, sizeof name, "Falling bridge %d axe", i);
				br.hasAxe = marker(name, br.axe);
				V g0, g1;
				char n2[48];
				snprintf(name, sizeof name, "Falling bridge %d gate", i);
				snprintf(n2, sizeof n2, "Falling bridge %d gate corner", i);
				if (marker(name, g0) && marker(n2, g1)) {
					const float w = fabsf(g1.x - g0.x), d = fabsf(g1.z - g0.z), t = fabsf(g1.y - g0.y);
					br.gateAt = v((g0.x + g1.x) / 2, fmaxf(g0.y, g1.y), (g0.z + g1.z) / 2);
					if (!gateSpare.empty())
						br.gate = gateSpare.back(), gateSpare.pop_back();
					else {
						std::vector<SmsVec3> gs = boxSolid(w, d, t);
						br.gate = bodies->create(handle(), &gs[0], (int)gs.size() / 3, 0x0000);
					}
				}
				br.len = sqrtf((end.x - at.x) * (end.x - at.x) + (end.z - at.z) * (end.z - at.z));
				br.n = (int)(br.len / kBridgeBlock + 0.5f);
				if (br.n < 1 || br.n > 200)
					continue;
				std::vector<SmsVec3> s = boxSolid(br.len / br.n, kBridgeW, kBridgeT);
				for (int k = 0; k < br.n; k++) {
					SmsBody b = spareBridge(br.len / br.n);
					if (!b)
						b = bodies->create(handle(), &s[0], (int)s.size() / 3, 0x0000);
					if (b)
						br.seg.push_back(b);
				}
				bridges.push_back(br);
			}
		bowsersLook();
		if (!lifts.empty() || !fishes.empty() || !jets.empty() || !bridges.empty() || !bowsers.empty()) {
			hazardLooks = 99;
			info("level hazards: %d lift columns, %d fish, %d fire jets, %d falling bridges", (int)lifts.size(), (int)fishes.size(),
			     (int)jets.size(), (int)bridges.size());
		}
	}
	void hazardHit(const SmsPlayer& p, V from)
	{
		const double now = api().core->time();
		if (now < hazardHurt || p.invincible)
			return;
		hazardHurt = now + 1.2;
		knockMario(p, from, 25.0f, 35.0f);
	}
	static void place(SmsBody b, const SmsBodiesApi* bd, V at, float yaw)
	{
		const float c = cosf(yaw), s = sinf(yaw);
		const float m[3][4] = {{c, 0, s, at.x}, {0, 1, 0, at.y}, {-s, 0, c, at.z}};
		bd->place(b, m);
	}
	// a level whose Hurts ground is lava: an object named "Lava burns" there (Super Mario Bros): Mario touching it is
	// burnt and thrown up out of it as by the game's fire goop, instead of standing in it hurt (he got stuck, Allebale)
	int lavaLooks = 0;
	bool lavaBurns = false;
	double lavaHurtAt = 0;
	double lavaNow() { return api().core->time(); }
	void lavaTick(const SmsPlayer& p)
	{
		if (lavaLooks < 60 && game().find_object) {
			lavaLooks++;
			if (game().find_object("Lava burns"))
				lavaLooks = 99, lavaBurns = true, info("lava burns here");
		}
		if (!lavaBurns || !game().ground)
			return;
		SmsGround g;
		memset(&g, 0, sizeof g);
		g.size = sizeof g;
		SmsVec3 q = {p.position.x, p.position.y + 20, p.position.z};
		if (!game().ground(&q, &g) || g.floor_type != 0x000b || p.position.y > g.floor + 15)
			return;
		if (player().size >= offsetof(SmsPlayerApi, burn) + sizeof(void*) && player().burn && player().burn())
			return;
		// not burnt: the game's own Hurts ground had hurt him first (he blinks, and burning skips a blinking Mario), so
		// he only bounced, silent (Allebale): sent burning all the same, screaming, holding his bottom
		const uint32_t kFireDown = 0x208B7, kFireJumpEnd = 0x8000239;
		if (p.status == kFireDown || p.status == kFireJumpEnd || lavaNow() < lavaHurtAt)
			return;
		lavaHurtAt = lavaNow() + 0.5;
		if (player().set_status && player().set_status(kFireDown, 1)) {
			if (player().set_velocity) { // (up out of it, as the fire goop throws him)
				SmsVec3 vel = {p.velocity.x, 45, p.velocity.z};
				player().set_velocity(&vel);
			}
			sound(0x1813, v(p.position.x, p.position.y, p.position.z));
			if (game().particle) {
				SmsVec3 at = {p.position.x, p.position.y, p.position.z};
				game().particle(6, &at);
			}
			return;
		}
		if (player().set_velocity) { // (the game would not have it: up and out all the same)
			SmsVec3 vel = {p.velocity.x, 45, p.velocity.z};
			player().set_velocity(&vel);
		}
	}
	// Switch doors ("level_hazards"): invisible coins "Door N" and "Door N corner" are a locked door filling the box
	// between them, solid; one named "Switch N" a blue P switch that opens it when Mario stands or lands on it (the
	// door rises into the roof). Open till the stage loads again. A switch pressed is a checkpoint too: a life lost
	// there, Mario starts again beside it with its door open (gone leaving the stage any other way).
	struct SwDoor { V lo, hi, sw; SmsBody body; bool hasSw, open; double openAt; int num; };
	std::vector<SwDoor> doors;
	bool cpSet = false;      // a checkpoint in this stage (cpArea, cpEpisode): Mario starts at cpAt
	bool cpBack = false;     // a life lost with one: the stage comes back with it
	int cpArea = -1, cpEpisode = -1;
	unsigned cpOpen = 0;     // the doors opened by then (bit N-1: Door N)
	V cpAt;
	float cpYaw = 0;
	void checkpointAt(const SwDoor& d, int i)
	{
		SmsGameState g;
		memset(&g, 0, sizeof g);
		g.size = sizeof g;
		game().state(&g);
		// beside the switch, on the side toward its door, facing the door
		const V mid = v((d.lo.x + d.hi.x) / 2, d.sw.y, (d.lo.z + d.hi.z) / 2);
		float dx = mid.x - d.sw.x, dz = mid.z - d.sw.z, len = sqrtf(dx * dx + dz * dz);
		if (len < 1)
			dx = 1, dz = 0, len = 1;
		dx /= len, dz /= len;
		V at = v(d.sw.x + dx * 170, d.sw.y + 20, d.sw.z + dz * 170);
		float fl;
		if (groundAt(v(at.x, at.y + 200, at.z), fl) && fl > d.sw.y - 300)
			at.y = fl;
		else
			at = v(d.sw.x, d.sw.y + 140, d.sw.z); // (no ground there: on the switch, already pressed)
		cpAt = at, cpYaw = atan2f(dx, dz) * 180.0f / kPi;
		cpArea = g.area, cpEpisode = g.episode, cpOpen |= 1u << i, cpSet = true;
		info("checkpoint at switch %d (%.0f %.0f %.0f)", i + 1, at.x, at.y, at.z);
	}
	std::vector<SmsBody> doorSpare;
	int doorLooks = 0;
	SmsMesh doorMesh = 0, switchMesh = 0;
	void doorsTick(const SmsPlayer& p)
	{
		if (doorLooks < 8 && game().find_object && bodies) {
			doorLooks++;
			bool spareOk = true;
			for (size_t i = 0; i < doorSpare.size() && spareOk; i++)
				spareOk = bodies->hide(doorSpare[i]) != 0;
			if (!spareOk)
				doorSpare.clear();
			char n1[40], n2[48];
			for (int i = 1; i <= 16 && doors.empty(); i++) {
				V a, b;
				snprintf(n1, sizeof n1, "Door %d", i), snprintf(n2, sizeof n2, "Door %d corner", i);
				if (!marker(n1, a) || !marker(n2, b))
					continue;
				SwDoor d;
				d.lo = v(fminf(a.x, b.x), fminf(a.y, b.y), fminf(a.z, b.z)), d.hi = v(fmaxf(a.x, b.x), fmaxf(a.y, b.y), fmaxf(a.z, b.z));
				snprintf(n1, sizeof n1, "Switch %d", i);
				d.hasSw = marker(n1, d.sw), d.open = false, d.openAt = 0, d.num = i;
				if (cpSet && (cpOpen & (1u << (i - 1)))) // (back at the checkpoint: open, as it was left)
					d.open = true, d.openAt = -100;
				float fl;
				if (d.hasSw && groundAt(d.sw, fl) && fl <= d.sw.y + 80 && fl > d.sw.y - 600)
					d.sw.y = fl; // (on the ground under its coin)
				if (!doorSpare.empty())
					d.body = doorSpare.back(), doorSpare.pop_back();
				else {
					std::vector<SmsVec3> s = boxSolid(1, 1, 1);
					d.body = bodies->create(handle(), &s[0], (int)s.size() / 3, 0x0000);
				}
				doors.push_back(d);
			}
			if (!doors.empty())
				doorLooks = 99, info("%d switch doors here", (int)doors.size());
		}
		if (doors.empty())
			return;
		if (!doorMesh && api().models->create) {
			Mesh a, b;
			switchDoor(a), pSwitch(b);
			doorMesh   = api().models->create(handle(), &a.corners[0], (int)a.corners.size());
			switchMesh = api().models->create(handle(), &b.corners[0], (int)b.corners.size());
		}
		const double now = api().core->time();
		for (size_t i = 0; i < doors.size(); i++) {
			SwDoor& d = doors[i];
			const V size = sub(d.hi, d.lo), mid = v((d.lo.x + d.hi.x) / 2, d.lo.y, (d.lo.z + d.hi.z) / 2);
			if (!d.open && d.hasSw) { // Mario on the switch
				// (touched, walked into or jumped on: it has no solid shape of its own)
				const float dx = p.position.x - d.sw.x, dz = p.position.z - d.sw.z, dy = p.position.y - d.sw.y;
				if (fabsf(dx) < 90 && fabsf(dz) < 90 && dy > -30 && dy < 170) {
					d.open = true, d.openAt = now;
					sound(0x3878, d.sw), sound(0x3867, mid);
					info("switch %d pressed: its door opens", (int)i + 1);
					checkpointAt(d, d.num - 1);
				}
			}
			// the door: rising into the roof once open (not solid from halfway)
			const float rise = d.open ? fminf(1.0f, (float)(now - d.openAt) / 1.2f) : 0.0f;
			if (rise < 0.5f) {
				// (the unit box stretched to the door, its top at y 0 of boxSolid: placed at the door's top)
				const float m[3][4] = {{size.x, 0, 0, mid.x}, {0, size.y, 0, d.hi.y}, {0, 0, size.z, mid.z}};
				bodies->place(d.body, m);
			} else
				bodies->hide(d.body);
			if (rise < 1) {
				const float dm[3][4] = {{size.x, 0, 0, mid.x}, {0, size.y, 0, d.lo.y + rise * size.y}, {0, 0, size.z, mid.z}};
				draw(doorMesh, dm);
			}
			if (d.hasSw) { // the switch, 120 across, squashed once pressed
				const float h = d.open ? 30.0f : 120.0f;
				const float sm[3][4] = {{120, 0, 0, d.sw.x}, {0, h, 0, d.sw.y}, {0, 0, 120, d.sw.z}};
				draw(switchMesh, sm);
			}
		}
	}


	// Lakitu Racer ("level_hazards"; the Super Mario Bros level's race track): "Lakitu Racer" where the fight starts (Mario
	// within 2000 of it), "Lakitu path N" the track's way round (a loop), "Lakitu Shine" the Shine it gives (kept out
	// of reach till then). Lakitu flies ahead of Mario round the track on his cloud, dropping Spinies onto it (they walk
	// at Mario; touching one hurts); every so often he swoops low and slow in front of him: stomped then, he is hit, three
	// times and he is beaten and the Shine comes to Mario. Julmust bottles appear on the track ahead now and then.
	struct Spiny { V at; float vy, life; bool down; float back; uint32_t id; };
	uint32_t spinyIds = 0;
	struct RaceBottle { V at; float life; };
	std::vector<V> lkPath;
	std::vector<float> lkLen;   // the length round to each point
	std::vector<Spiny> spinies;
	std::vector<RaceBottle> lkBottles;
	int lkLooks = 0, lkState = 0, lkHits = 0; // state: 0 waiting, 1 racing, 2 beaten (falling), 3 done
	V lkStart = v(0, 0, 0), lkAt = v(0, 0, 0);
	float lkS = 0, lkYaw = 0, lkSwoop = 0, lkSwoopIn = 8, lkDrop = 2, lkHurtT = 0, lkBottleIn = 12, lkFall = 0, lkMsgT = 0, lkShineBring = 0;
	float lkGround = 0;
	float spinyRest = 0; // after a Spiny hurt Mario, none can for so long (as the gingerbread men: they pummelled him to death)
	const char* lkMsg = "";
	double lkClock = -1;
	SmsObject lkShine = 0;
	int redCoinsGot = 0; // 1 once the 8 red coins' Shine was brought out in this stage
	SmsMesh mLkCloud = 0, mLkBody = 0, mSpiny = 0;
	float lkTotal() const { return lkLen.empty() ? 0 : lkLen.back(); }
	V lkPoint(float sp) const // the point a way `sp` round the loop (its ground's height not in it)
	{
		const float L = lkTotal();
		sp = fmodf(sp, L);
		if (sp < 0) sp += L;
		for (size_t i = 0; i + 1 < lkLen.size(); i++)
			if (sp <= lkLen[i + 1]) {
				const float t = (sp - lkLen[i]) / fmaxf(1, lkLen[i + 1] - lkLen[i]);
				const V a = lkPath[i], b = lkPath[(i + 1) % lkPath.size()];
				return add(a, mul(sub(b, a), t));
			}
		return lkPath[0];
	}
	float lkProgress(V at) const // how far round the loop the nearest point to `at` is
	{
		float best = 1e30f, bs = 0;
		for (size_t i = 0; i < lkPath.size(); i++) {
			const V a = lkPath[i], b = lkPath[(i + 1) % lkPath.size()];
			const V ab = sub(b, a);
			const float l2 = fmaxf(1, ab.x * ab.x + ab.z * ab.z);
			float t = ((at.x - a.x) * ab.x + (at.z - a.z) * ab.z) / l2;
			t = fmaxf(0, fminf(1, t));
			const float dx = at.x - (a.x + ab.x * t), dz = at.z - (a.z + ab.z * t), d = dx * dx + dz * dz;
			if (d < best) best = d, bs = lkLen[i] + t * (lkLen[i + 1] - lkLen[i]);
		}
		return bs;
	}
	float lkFloor(V at, float fallback)
	{
		float f;
		return groundAt(v(at.x, at.y + 2000, at.z), f) && f > at.y - 800 ? f : fallback;
	}
	// a photo on a marker "Miyamoto photo" (the Super Mario Bros level's easter egg): standing on it, always turning to face Mario;
	// with "Miyamoto photo box" and "... corner", only while Mario is in that box (the room it is in)
	SmsTexture texPhoto = 0;
	int photoLooks = 0;
	bool photoHere = false;
	V photoAt = {0, 0, 0}, photoLo = {0, 0, 0}, photoHi = {0, 0, 0};
	bool photoBox = false;
	float photoYaw = 0;
	double photoClock = -1;
	// A snowy plain out to the horizon round a level (Allebale, Dec 17: Santa's Village's edge was a wall ending
	// sharp against the sky): objects named "Snow horizon" and "Snow horizon corner" at two opposite corners of the
	// level's edge, at the height of its edge wall's top. Drawn by the mod (not solid): from the edge it rises gently
	// into low rolling hills, out to 200,000 (the game draws to 300,000), paler and bluer far off.
	int horizonLooks = 0;
	bool horizonHere = false;
	SmsMesh horizonMesh = 0;
	V horizonLo, horizonHi;
	static void horizonBuild(Mesh& m, V lo, V hi)
	{
		const V c = v((lo.x + hi.x) / 2, (lo.y + hi.y) / 2, (lo.z + hi.z) / 2);
		const float hx = fmaxf(1.0f, (hi.x - lo.x) / 2), hz = fmaxf(1.0f, (hi.z - lo.z) / 2);
		const int na = 128, nr = 28;
		const float reach = 200000;
		std::vector<V> grid((na + 1) * (nr + 1));
		std::vector<float> haze((nr + 1));
		for (int i = 0; i <= na; i++) {
			const float a = 2 * kPi * i / na, ca = cosf(a), sa = sinf(a);
			// where the ray from the middle leaves the level's box
			const float t = fminf(fabsf(ca) > 1e-6f ? hx / fabsf(ca) : 1e9f, fabsf(sa) > 1e-6f ? hz / fabsf(sa) : 1e9f);
			const V edge = v(c.x + ca * t, c.y, c.z + sa * t);
			for (int j = 0; j <= nr; j++) {
				const float k = (float)j / nr, d = reach * k * k * k + 300 * k; // (rings closer near the edge)
				const float rise = 2200 * (1 - expf(-d / 18000));
				const float hill = (1 - expf(-d / 25000)) *
				                   (520 * sinf(a * 5 + d / 21000) + 330 * sinf(a * 11 - d / 9000 + 1.3f) + 180 * sinf(a * 23 + d / 5000 + 0.4f));
				grid[i * (nr + 1) + j] = v(edge.x + ca * d, c.y - 10 + rise + hill, edge.z + sa * d);
				haze[j] = fminf(1.0f, d / 160000);
			}
		}
		m.light = norm(v(0.3f, 0.9f, 0.3f));
		for (int i = 0; i < na; i++)
			for (int j = 0; j < nr; j++) {
				const float f = haze[j];
				const Rgb col = {(uint8_t)(246 - 26 * f), (uint8_t)(249 - 18 * f), (uint8_t)(252 - 8 * f)};
				const V a = grid[i * (nr + 1) + j], b = grid[(i + 1) * (nr + 1) + j], cc = grid[(i + 1) * (nr + 1) + j + 1], d = grid[i * (nr + 1) + j + 1];
				m.quad(a, b, cc, d, col); // facing up
			}
		m.smooth(70);
	}
	void horizonTick()
	{
		if (!horizonHere && horizonLooks < 60 && game().find_object) {
			horizonLooks++;
			V a, b;
			if (marker("Snow horizon", a) && marker("Snow horizon corner", b)) {
				horizonHere = true, horizonLooks = 99;
				const V lo = v(fminf(a.x, b.x), (a.y + b.y) / 2, fminf(a.z, b.z)), hi = v(fmaxf(a.x, b.x), (a.y + b.y) / 2, fmaxf(a.z, b.z));
				if (!horizonMesh || lo.x != horizonLo.x || lo.y != horizonLo.y || lo.z != horizonLo.z || hi.x != horizonHi.x || hi.z != horizonHi.z) {
					if (horizonMesh && api().models->destroy)
						api().models->destroy(handle(), horizonMesh), horizonMesh = 0;
					Mesh m;
					horizonBuild(m, lo, hi);
					horizonMesh = api().models->create(handle(), &m.corners[0], (int)m.corners.size());
					horizonLo = lo, horizonHi = hi;
				}
				info("a snowy plain to the horizon here");
			}
		}
		if (!horizonHere || !horizonMesh)
			return;
		const float id[3][4] = {{1, 0, 0, 0}, {0, 1, 0, 0}, {0, 0, 1, 0}};
		// (straight to the game: draw()'s distance and sight checks look at its frame's origin, the level's middle, and
		// hid it from most of the level; Allebale saw none of it in the game)
		api().models->draw(horizonMesh, SMS_FRAME_WORLD, 0, id);
	}
	void photoTick(const SmsPlayer& p)
	{
		if (!photoHere && photoLooks < 8 && game().find_object) {
			photoLooks++;
			if (marker("Miyamoto photo", photoAt)) {
				photoHere = true, photoLooks = 99, photoClock = -1;
				V a, b;
				photoBox = marker("Miyamoto photo box", a) && marker("Miyamoto photo box corner", b);
				if (photoBox)
					photoLo = v(fminf(a.x, b.x), fminf(a.y, b.y), fminf(a.z, b.z)), photoHi = v(fmaxf(a.x, b.x), fmaxf(a.y, b.y), fmaxf(a.z, b.z));
				photoYaw = atan2f(p.position.x - photoAt.x, p.position.z - photoAt.z);
			}
		}
		const SmsModelApi* md = api().models;
		if (!photoHere || !md->draw_textured || !md->texture_create)
			return;
		if (!texPhoto)
			texPhoto = md->texture_create(handle(), kPhotoPic, kPhotoPicW, kPhotoPicH);
		const double now = api().core->time();
		const float dt = photoClock < 0 ? 0 : fminf((float)(now - photoClock), 0.1f);
		photoClock = now;
		const float dx = p.position.x - photoAt.x, dz = p.position.z - photoAt.z;
		if (dx * dx + dz * dz > 1) { // turning to him, quickly but not at once
			float d = atan2f(dx, dz) - photoYaw;
			while (d > 3.14159265f) d -= 6.2831853f;
			while (d < -3.14159265f) d += 6.2831853f;
			photoYaw += d * fminf(1.0f, dt * 6);
		}
		if (tooFar(photoAt.x, photoAt.z))
			return;
		if (photoBox && (p.position.x < photoLo.x || p.position.x > photoHi.x || p.position.y < photoLo.y || p.position.y > photoHi.y ||
		                 p.position.z < photoLo.z || p.position.z > photoHi.z))
			return; // (Mario not in its room)
		const float hw = 397, h = 797;
		const V r = v(cosf(photoYaw) * hw, 0, -sinf(photoYaw) * hw), up = v(0, h, 0); // (facing along its yaw)
		static std::vector<SmsTexCorner> t;
		t.clear();
		const V bl = sub(photoAt, r), br = add(photoAt, r);
		texQuad(t, add(bl, up), add(br, up), br, bl, 0, 0, 1, 1, 255); // (wound as the fish are, facing Mario)
		md->draw_textured(&t[0], (int)t.size(), texPhoto, SMS_BLEND_ALPHA); // (its background cut out)
	}
	void lakituTick(const SmsPlayer& p)
	{
		if (lkLooks < 8 && lkPath.empty() && game().find_object) {
			lkLooks++;
			V a;
			if (marker("Lakitu Racer", a)) {
				lkStart = a;
				char n[32];
				for (int i = 1; i <= 64; i++) {
					snprintf(n, sizeof n, "Lakitu path %d", i);
					if (marker(n, a)) lkPath.push_back(a);
				}
				if (lkPath.size() < 3) lkPath.clear();
				else {
					lkLen.assign(1, 0);
					for (size_t i = 0; i < lkPath.size(); i++) {
						const V d = sub(lkPath[(i + 1) % lkPath.size()], lkPath[i]);
						lkLen.push_back(lkLen.back() + sqrtf(d.x * d.x + d.z * d.z));
					}
					lkShine = game().find_object("Lakitu Shine");
					lkLooks = 99, info("Lakitu Racer: a track of %d points, %.0f round", (int)lkPath.size(), lkTotal());
				}
			}
		}
		if (lkPath.empty())
			return;
		if (!mLkCloud && api().models->create)
			mLkCloud = make(lakituCloud), mLkBody = make(lakituBody), mSpiny = make(spinyMesh);
		if (!mJulmust && api().models->create)
			mJulmust = make(julmustBottle);
		const double tnow = api().core->time();
		const float dt = lkClock < 0 ? 0.0f : fminf(0.1f, (float)(tnow - lkClock));
		lkClock = tnow;
		const V mario = v(p.position.x, p.position.y, p.position.z);
		if (lkMsgT > 0) lkMsgT -= dt;
		if (spinyRest > 0) spinyRest -= dt;
		float m[3][4];
		if (lkState == 0) { // waiting at the start, bobbing
			lkAt = add(lkStart, v(0, 420 + 20 * sinf((float)tnow * 2), 0));
			const V d = sub(mario, lkStart);
			if (d.x * d.x + d.z * d.z < 2000.0f * 2000.0f && fabsf(d.y) < 800) {
				lkState = 1, lkHits = 0, lkS = lkProgress(lkStart), lkSwoopIn = 7, lkDrop = 2, lkBottleIn = 10;
				lkMsg = N_("Lakitu Racer! Stomp him when he swoops low"), lkMsgT = 4;
				sound(0x89AC, lkAt);
			}
		} else if (lkState == 1) {
			const float sm = lkProgress(mario);
			// where he wants to be: well ahead of Mario, high; swooping: just ahead of him, low
			float lead = 1500, high = 420;
			if (lkSwoop > 0) {
				lkSwoop -= dt;
				const float k = fminf(1, fminf(lkSwoop, 4.0f - lkSwoop) / 0.8f); // (down 0.8 s, low, up 0.8 s)
				lead = 1500 - 1100 * k, high = 420 - 300 * k;
			} else if ((lkSwoopIn -= dt) <= 0)
				lkSwoop = 4, lkSwoopIn = 9 + 3 * (lkHits % 2);
			float want = sm + lead, ahead = want - lkS;
			const float L = lkTotal();
			while (ahead > L / 2) ahead -= L;
			while (ahead < -L / 2) ahead += L;
			const float speed = lkSwoop > 0 ? 1800.0f : 2400.0f; // (Mario runs about 1000 a second; on julmust more; faster, Allebale)
			lkS += fmaxf(-speed * dt, fminf(speed * dt, ahead * 3 * dt));
			const V pt = lkPoint(lkS), nx = lkPoint(lkS + 100);
			lkGround = lkFloor(pt, lkGround == 0 ? lkStart.y : lkGround);
			const V target = v(pt.x, lkGround + high + 15 * sinf((float)tnow * 3), pt.z);
			lkAt = add(lkAt, mul(sub(target, lkAt), fminf(1, dt * 4)));
			lkYaw = atan2f(nx.x - pt.x, nx.z - pt.z) + kPi; // (looking back at Mario)
			// Spinies: dropped while he is high
			if (lkSwoop <= 0 && (lkDrop -= dt) <= 0 && spinies.size() < 12) { // (more of them, Allebale)
				Spiny sp = {lkAt, 0, 9, false, 0, 0};
				spinies.push_back(sp), lkDrop = 1.1f;
			}
			// a julmust bottle on the track ahead now and then
			if ((lkBottleIn -= dt) <= 0 && lkBottles.size() < 2) {
				const V b = lkPoint(sm + 900);
				RaceBottle rb = {v(b.x, lkFloor(b, lkGround), b.z), 20};
				lkBottles.push_back(rb), lkBottleIn = 22;
			}
			// stomped from above as he swoops; touched otherwise, it hurts
			if (lkHurtT > 0) lkHurtT -= dt;
			const float dx = mario.x - lkAt.x, dz = mario.z - lkAt.z, dy = mario.y - lkAt.y;
			// (FLUDD Weapons: two defeats' worth of shots is a stomp)
			const bool shotDown = shotAt(4, 0, lkAt, 130, -80, 170, dt, 2).defeated && lkHurtT <= 0;
			const bool stomped  = dx * dx + dz * dz < 150 * 150 && dy > -80 && dy < 230 && p.velocity.y < 0 && dy > 30;
			if ((shotDown || (dx * dx + dz * dz < 150 * 150 && dy > -80 && dy < 230)) && lkHurtT <= 0) {
				if (shotDown || stomped) {
					lkHits++, lkHurtT = 1.5f, lkSwoop = fminf(lkSwoop, 0.8f);
					if (stomped && player().set_velocity) { SmsVec3 up = {p.velocity.x, 55, p.velocity.z}; player().set_velocity(&up); }
					sound(0x89A6, lkAt), addPuff(lkAt, 70);
					if (lkHits >= 3) {
						lkState = 2, lkFall = 0, lkMsg = N_("Lakitu beaten!"), lkMsgT = 4, sound(0x89AC, lkAt), lkShineBring = 3;
						spinies.clear();
					} else {
						static char buf[256];
						snprintf(buf, sizeof buf, T("%d more!"), 3 - lkHits), lkMsg = buf, lkMsgT = 1.5f;
					}
				} else if (lkHurtT <= 0)
					hazardHit(p, lkAt);
			}
		} else if (lkState == 2) { // beaten: down he goes, spinning; the Shine to Mario
			lkFall += dt, lkAt.y -= 600 * dt * lkFall, lkYaw += dt * 9;
			if (lkFall > 3) lkState = 3;
		}
		if (lkShineBring > 0 && lkShine && game().object_set_position) {
			lkShineBring -= dt;
			SmsVec3 s3 = {p.position.x, p.position.y + 80, p.position.z};
			game().object_set_position(lkShine, &s3);
		}
		// the Spinies: falling to the track, then walking at Mario; into the lava or old, gone
		for (size_t i = 0; i < spinies.size();) {
			Spiny& sp = spinies[i];
			sp.life -= dt;
			bool gone = sp.life <= 0;
			if (sp.id == 0)
				sp.id = ++spinyIds;
			if (shotAt(5, sp.id, sp.at, 55, -10, 90, dt).defeated)
				gone = true, addPuff(sp.at, 60), sound(0x2803, sp.at); // FLUDD Weapons on it
			if (!sp.down) {
				sp.vy -= 2400 * dt, sp.at.y += sp.vy * dt;
				const float fl = lkFloor(sp.at, -1e9f);
				if (sp.at.y < lkGround - 600) gone = true;
				else if (fl > -1e8f && sp.at.y <= fl) {
					sp.at.y = fl, sp.down = true;
					if (fl < lkGround - 8) gone = true; // (into the lava, under the track)
				}
			} else {
				const float dx = mario.x - sp.at.x, dz = mario.z - sp.at.z, d = sqrtf(dx * dx + dz * dz);
				sp.back -= dt;
				const float walk = sp.back > 0 ? -300.0f : 520.0f; // (after hurting him: backing off a while)
				if (d > 1) {
					const V next = v(sp.at.x + dx / d * walk * dt, sp.at.y, sp.at.z + dz / d * walk * dt);
					const float fl = lkFloor(next, -1e9f);
					if (fl > sp.at.y - 60 && fl < sp.at.y + 60) sp.at = v(next.x, fl, next.z); // (not off the track's edge)
				}
				if (d < 110 && fabsf(mario.y - sp.at.y) < 120 && spinyRest <= 0 && !p.invincible) {
					hazardHit(p, sp.at), spinyRest = 5, sp.back = 2;
					for (size_t k = 0; k < spinies.size(); k++) spinies[k].back = fmaxf(spinies[k].back, 1.0f); // (all of them back off)
				}
			}
			if (gone) { addPuff(add(sp.at, v(0, 40, 0)), 40), spinies[i] = spinies.back(), spinies.pop_back(); continue; }
			if (!tooFar(sp.at.x, sp.at.z)) {
				const float yaw = atan2f(mario.x - sp.at.x, mario.z - sp.at.z);
				toyFrame(m, sp.at, sp.down ? yaw : (float)tnow * 6), draw(mSpiny, m);
			}
			i++;
		}
		// the bottles
		for (size_t i = 0; i < lkBottles.size();) {
			RaceBottle& b = lkBottles[i];
			b.life -= dt;
			const float dx = mario.x - b.at.x, dz = mario.z - b.at.z, dy = mario.y - b.at.y;
			if (dx * dx + dz * dz < 120 * 120 && dy > -150 && dy < 340) {
				julmust = 60, sound(0x3867, b.at), addPuff(add(b.at, v(0, 150, 0)), 50), b.life = 0;
			}
			if (b.life <= 0) { lkBottles[i] = lkBottles.back(), lkBottles.pop_back(); continue; }
			toyFrame(m, add(b.at, v(0, 15 + 12 * sinf((float)tnow * 2.5f + i), 0)), (float)tnow * 1.5f + i), draw(mJulmust, m);
			i++;
		}
		if (lkState < 3 && !tooFar(lkAt.x, lkAt.z)) {
			const float flash = lkHurtT > 0 && fmodf(lkHurtT, 0.2f) < 0.1f;
			if (!flash) {
				toyFrame(m, lkAt, lkYaw), draw(mLkCloud, m);
				toyFrame(m, add(lkAt, v(0, 10, 0)), lkYaw, lkState == 2 ? 0.6f : 0), draw(mLkBody, m);
			}
		}
	}
	// Episode 8, Krampus (Allebale, Dec 17): where a level has invisible coins "Yule goat" (where the straw goat stands, turned
	// as the coin is), "Krampus" (where he lurks) and optionally "Krampus perch" (where he watches from while the goat rages)
	// and a Shine named "Krampus Shine" (kept away; brought to Mario at the end). Mario coming near: Krampus (Shadow Mario
	// dressed as him) sets the goat alight with his torch; it rages at Mario (it thinks he did it) like a bull (Dec 18): it
	// screams (sounds/goat.ogg), then charges straight at him, and he dodges it as a matador, till he has put out its 7
	// fires with FLUDD; then it turns on Krampus and charges him down,
	// and Mario sprays him or jumps on him while he is down: 3 hits, he melts away, and the Shine comes to Mario.
	struct KFire { V at; float hp; }; // at: in the goat's frame
	// the level's own straw goat (Christmas Mountain's, before level 154 took it out for the mod's): models/old_goat.bin,
	// for each of its pictures its size and corners (SmsTexCorner, relative to the "Yule goat" marker as the level had it,
	// turned -90), the pictures models/old_goat<k>.rgba; drawn where there is no Krampus
	struct OldGoatPart { SmsTexture tex = 0; std::vector<SmsTexCorner> c; };
	std::vector<OldGoatPart> oldGoat;
	bool oldGoatTried = false;
	V goatMarker = {0, 0, 0};
	float goatMarkerYaw = 0;
	std::vector<SmsTexCorner> oldGoatOut;
	bool oldGoatDraw()
	{
		const SmsModelApi* md = api().models;
		if (!oldGoatTried) {
			oldGoatTried = true;
			const std::string dir = std::string(api().core->mod_dir(handle())) + "/models/";
			FILE* f = fopen((dir + "old_goat.bin").c_str(), "rb");
			if (f) {
				int hdr[3];
				for (int k = 0; fread(hdr, sizeof hdr, 1, f) == 1 && hdr[2] > 0 && hdr[2] < 100000; k++) {
					OldGoatPart part;
					part.c.resize(hdr[2]);
					if (fread(&part.c[0], 24, hdr[2], f) != (size_t)hdr[2])
						break;
					char name[32];
					snprintf(name, sizeof name, "old_goat%d.rgba", k);
					std::vector<uint8_t> px((size_t)hdr[0] * hdr[1] * 4);
					if (FILE* t = fopen((dir + name).c_str(), "rb")) {
						if (fread(&px[0], 1, px.size(), t) == px.size() && md->texture_create)
							part.tex = md->texture_create(handle(), &px[0], hdr[0], hdr[1]);
						fclose(t);
					}
					oldGoat.push_back(part);
				}
				fclose(f);
			}
			if (oldGoat.empty())
				warn("models/old_goat.bin could not be read: the mod's goat stands there instead");
		}
		if (oldGoat.empty() || !md->draw_textured || tooFar(goatMarker.x, goatMarker.z))
			return !oldGoat.empty();
		const float turn = goatMarkerYaw + kPi / 2, c = cosf(turn), sn = sinf(turn);
		for (const OldGoatPart& part : oldGoat) {
			oldGoatOut.resize(part.c.size());
			for (size_t i = 0; i < part.c.size(); i++) {
				SmsTexCorner k = part.c[i];
				const float x = k.x, z = k.z;
				k.x = goatMarker.x + c * x + sn * z, k.y = goatMarker.y + k.y, k.z = goatMarker.z - sn * x + c * z;
				oldGoatOut[i] = k;
			}
			md->draw_textured(&oldGoatOut[0], (int)oldGoatOut.size(), part.tex, SMS_BLEND_SOLID);
		}
		return true;
	}
	// the matador (Dec 18): a charge past him (it runs on straight), or one that hit him
	bool kpChargeHit = false, kpChargePast = false, kpGoHome = false;
	float kpChargeClose = 1e9f;
	// its scream before a charge: sounds/goat.ogg (Allebale's recording), read once
	std::vector<int16_t> goatPcm;
	bool goatPcmTried = false;
	void goatScream()
	{
		if (!goatPcmTried) {
			goatPcmTried = true;
			int channels = 0, rate = 0;
			short* out = nullptr;
			const std::string path = std::string(api().core->mod_dir(handle())) + "/sounds/goat.ogg";
			const int frames = stb_vorbis_decode_filename(path.c_str(), &channels, &rate, &out);
			if (frames > 0 && out && channels > 0) {
				goatPcm.resize(frames);
				for (int i = 0; i < frames; i++) {
					int sum = 0;
					for (int c = 0; c < channels; c++)
						sum += out[i * channels + c];
					goatPcm[i] = (int16_t)(sum / channels);
				}
				goatRate = rate;
			} else
				warn("sounds/goat.ogg could not be read");
			free(out);
		}
		if (!goatPcm.empty() && canClip())
			api().audio->play_clip(&goatPcm[0], (int)goatPcm.size(), goatRate, 1.0f);
	}
	int goatRate = 32000;
	int kpLooks = 0, kpState = 0, kpSub = 0, kpCycle = 0, krHits = 0, krAnim = 0;
	bool kpHere = false;
	V goatHome = {0, 0, 0}, goatAt = {0, 0, 0}, goatDir = {0, 0, 1}, krAt = {0, 0, 0}, krLurk = {0, 0, 0}, krPerch = {0, 0, 0}, krVel = {0, 0, 0};
	float goatYaw = 0, goatHomeYaw = 0, goatSpeed = 0, goatGait = 0, goatHeadDown = 0, goatRear = 0, goatT = 0, kpT = 0, krYaw = 0, krGait = 0;
	float stompR = -1, krSoak = 0, krDownT = 0, krMelt = 0, kpMsgT = 0, kpShineBring = 0, kpHurtT = 0, goatPaw = 0, krAir = 0;
	const char* kpMsg = "";
	KFire kFires[7];
	SmsObject kpShine = 0;
	double kpClock = -1;
	SmsMesh mGoatBody = 0, mGoatHead = 0, mGoatLeg = 0, mKrCostume[10] = {};
	std::vector<SmsCorner> kpTris;
	static const int kKpFires = 7;
	void kpSay(const char* m, float t) { kpMsg = m, kpMsgT = t; }
	void krHitSay()
	{
		static char buf[256];
		if (krHits < 3)
			snprintf(buf, sizeof buf, T("%d more!"), 3 - krHits), kpSay(buf, 1.5f);
	}
	int firesLeft() const
	{
		int n = 0;
		for (int i = 0; i < kKpFires; i++)
			n += kFires[i].hp > 0;
		return n;
	}
	// the goat's body frame (and where a point of it is in the world)
	// (the goat is drawn 1.25 times the size it is made at: the size of the level's own straw goat it stands in for)
	static constexpr float kGoatSize = 1.25f;
	void goatFrame(float m[3][4]) const { toyFrame(m, goatAt, goatYaw, -goatRear, v(0, 0, -300 * kGoatSize), 0, v(kGoatSize, kGoatSize, kGoatSize)); }
	bool krHere = false; // ("Krampus" there too: episode 8's story; without him the goat just stands there)
	// a step of something on the ground towards `to`, kept out of walls: false when a wall (or a drop) stopped it
	bool kpStep(V& at, V to, float speed, float radius, float dt)
	{
		const float dx = to.x - at.x, dz = to.z - at.z, d = sqrtf(dx * dx + dz * dz);
		if (d < 1)
			return true;
		const float step = fminf(d, speed * dt);
		SmsVec3 want = {at.x + dx / d * step, at.y + 120, at.z + dz / d * step}, out = want;
		if (game().out_of_walls)
			game().out_of_walls(&want, radius, &out, nullptr);
		const bool walled = fabsf(out.x - want.x) + fabsf(out.z - want.z) > 4;
		float fl;
		if (!groundAt(v(out.x, at.y + 200, out.z), fl) || fl > at.y + 220 || fl < at.y - 400)
			return false; // (a wall too high, or off an edge)
		at = v(out.x, fl, out.z);
		return !walled;
	}
	void krampusTick(const SmsPlayer& p)
	{
		gameMusic("goatbattle", kpHere && kpState >= 2 && kpState <= 4); // the fight's own music (Allebale's track, Dec 19)
		if (kpLooks < 60 && !kpHere && game().find_object) {
			kpLooks++;
			V g, k;
			if (marker("Yule goat", g)) {
				krHere = marker("Krampus", k);
				if (!krHere)
					k = g;
				goatMarker = g, goatMarkerYaw = objectYaw(g) * kPi / 180;
				// (the markers may be a little under the ground, out of Mario's way: they are coins)
				float fl;
				if (groundAt(v(g.x, g.y + 400, g.z), fl)) g.y = fl;
				if (groundAt(v(k.x, k.y + 400, k.z), fl)) k.y = fl;
				kpHere = true, goatHome = goatAt = g, krLurk = krAt = k;
				goatHomeYaw = goatYaw = objectYaw(g) * kPi / 180;
				if (!marker("Krampus perch", krPerch))
					krPerch = add(k, mul(norm(v(k.x - g.x + 1e-3f, 0, k.z - g.z)), 1800));
				else if (groundAt(v(krPerch.x, krPerch.y + 400, krPerch.z), fl))
					krPerch.y = fl;
				krYaw = atan2f(g.x - k.x, g.z - k.z);
				kpShine = game().find_object("Krampus Shine");
				const V spots[kKpFires] = {v(0, 840, 240), v(0, 850, -20), v(0, 820, -300), v(210, 640, 140), v(-210, 640, -160), v(0, 760, -500), v(0, 900, 470)};
				for (int i = 0; i < kKpFires; i++)
					kFires[i].at = spots[i], kFires[i].hp = 0;
				info(krHere ? "Krampus and the Yule goat are here" : "the Yule goat is here");
			}
		}
		if (!kpHere || !SMS_API_HAS(&api(), models) || !api().models->draw_triangles)
			return;
		// without Krampus (episodes 1 to 7) the level's own straw goat, as it was before the mod drew it (Allebale, Dec 18)
		if (!krHere && oldGoatDraw())
			return;
		if (!mGoatBody) {
			mGoatBody = make(goatBody), mGoatHead = make(goatHead), mGoatLeg = make(goatLeg);
			void (*costume[10])(Mesh&) = {krampusHorns, krampusCoat, krampusSkirt, krampusTongue, krampusSwitch, krampusTorch,
			                              krampusLegFur<-1, 0>, krampusLegFur<1, 0>, krampusLegFur<-1, 1>, krampusLegFur<1, 1>};
			for (int i = 0; i < 10; i++)
				mKrCostume[i] = make(costume[i]);
		}
		const double tnow = api().core->time();
		const float dt = kpClock < 0 ? 0.0f : fminf(0.1f, (float)(tnow - kpClock));
		kpClock = tnow;
		const float t = (float)tnow;
		const V mario = v(p.position.x, p.position.y, p.position.z);
		kpT += dt, goatT += dt;
		if (kpMsgT > 0) kpMsgT -= dt;
		if (kpHurtT > 0) kpHurtT -= dt;
		auto toward = [](float& yaw, float want, float rate) {
			float d = want - yaw;
			while (d > kPi) d -= 2 * kPi;
			while (d < -kPi) d += 2 * kPi;
			yaw += fmaxf(-rate, fminf(rate, d));
		};
		auto flat = [](V a, V b) { const float dx = a.x - b.x, dz = a.z - b.z; return sqrtf(dx * dx + dz * dz); };
		krAnim = 0;
		// ---- what happens
		if (kpState == 0) { // waiting: the goat standing, Krampus lurking by it
			if (krHere && flat(mario, goatHome) < 3200 && fabsf(mario.y - goatHome.y) < 1500)
				kpState = 1, kpT = 0, kpSay(N_("Krampus!"), 2.5f), sound(0x89AC, krAt);
		} else if (kpState == 1) { // he creeps up and sets it alight, and runs off laughing
			const V side = add(goatAt, v(cosf(goatYaw) * 330 * kGoatSize, 0, -sinf(goatYaw) * 330 * kGoatSize));
			if (kpT < 2.0f) {
				kpStep(krAt, side, 380, 40, dt), krAnim = 1, krGait += dt * 5;
				toward(krYaw, atan2f(side.x - krAt.x, side.z - krAt.z), dt * 5);
			} else if (kpT < 3.8f) {
				krAnim = 4, toward(krYaw, atan2f(goatAt.x - krAt.x, goatAt.z - krAt.z), dt * 5);
				const int lit = (int)((kpT - 2.2f) / 0.22f);
				for (int i = 0; i < kKpFires && i <= lit; i++)
					if (kFires[i].hp <= 0) {
						float g[3][4];
						goatFrame(g);
						kFires[i].hp = 1, addPuff(through34(g, kFires[i].at), 80);
					}
				if (kpT > 2.2f && kpT - dt <= 2.2f)
					kpSay(N_("He set the Yule goat on fire!"), 3);
			} else {
				krAnim = kpT < 4.4f ? 3 : 2, krGait += dt * 9;
				if (kpT >= 4.4f) {
					kpStep(krAt, krPerch, 900, 40, dt);
					toward(krYaw, atan2f(krPerch.x - krAt.x, krPerch.z - krAt.z), dt * 8);
				}
				goatRear = fminf(0.45f, goatRear + dt * 1.2f);
				if (kpT > 5.6f)
					kpState = 2, kpSub = 0, goatT = 0, kpCycle = 0, kpSay(N_("It thinks it was you! Put the fire out with FLUDD. When it screams, it charges: dodge it!"), 5);
			}
		} else if (kpState == 2) { // the goat raging at Mario like a bull (Allebale, Dec 18): it screams, charges, and he dodges
			krAnim = fmodf(t, 5.0f) < 1.6f ? 3 : 0, toward(krYaw, atan2f(mario.x - krAt.x, mario.z - krAt.z), dt * 3);
			const float wantYaw = atan2f(mario.x - goatAt.x, mario.z - goatAt.z);
			// where Mario is in the goat's frame: across (ax) and ahead of its middle (az)
			const float gdx = mario.x - goatAt.x, gdz = mario.z - goatAt.z, gc = cosf(goatYaw), gs = sinf(goatYaw);
			const float ax = gc * gdx - gs * gdz, az = gs * gdx + gc * gdz;
			if (kpGoHome && flat(goatAt, goatHome) < 1200)
				kpGoHome = false;
			if (kpSub == 0 && (kpGoHome || flat(goatAt, goatHome) > 3000)) { // run off far, or stuck: trotting back first
				const float homeYaw = atan2f(goatHome.x - goatAt.x, goatHome.z - goatAt.z);
				toward(goatYaw, homeYaw, dt * 3), goatSpeed = 800, goatGait += dt * goatSpeed * 0.012f;
				goatHeadDown = fmaxf(0, goatHeadDown - dt), goatRear = 0, goatT = 0;
				goatDir = v(sinf(goatYaw), 0, cosf(goatYaw));
				if (!kpStep(goatAt, add(goatAt, mul(goatDir, 400)), goatSpeed, 360, dt)) // (a wall in the way: round it)
					goatYaw += dt * 2.5f;
			} else if (kpSub == 0) { // eyeing him, pawing the ground, its head going down
				toward(goatYaw, wantYaw, dt * 2.6f), goatSpeed = 0, goatPaw += dt * 9;
				goatHeadDown = fminf(0.55f, goatHeadDown + dt * 0.9f), goatRear = fmaxf(0, goatRear - dt * 1.5f);
				if (goatT > 0.6f) // its rest between charges (1.3 s till 1.17.0, Allebale: faster)
					kpSub = 4, goatT = 0, goatPaw = 0, goatScream();
			} else if (kpSub == 4) { // screaming: up on its hind legs a moment, then its head down at him
				toward(goatYaw, wantYaw, dt * 3.0f);
				goatRear = goatT < 0.45f ? fminf(0.35f, goatRear + dt * 1.4f) : fmaxf(0, goatRear - dt * 2.5f);
				goatHeadDown = goatT < 0.45f ? fmaxf(0, goatHeadDown - dt) : fminf(0.6f, goatHeadDown + dt * 2);
				if (goatT > 1.0f) {
					kpSub = 1, goatT = 0, goatRear = 0, kpChargeHit = false, kpChargeClose = 1e9f, kpChargePast = false;
					goatDir = v(sinf(goatYaw), 0, cosf(goatYaw));
				}
			} else if (kpSub == 1) { // charging: fast and straight, as a bull (it hardly turns once it is off)
				toward(goatYaw, wantYaw, dt * (kpChargePast ? 0.0f : 0.22f));
				goatDir = v(sinf(goatYaw), 0, cosf(goatYaw));
				goatSpeed = fminf(2400, goatSpeed + dt * 4200), goatGait += dt * goatSpeed * 0.012f;
				const bool ok = kpStep(goatAt, add(goatAt, mul(goatDir, 400)), goatSpeed, 360, dt);
				if (az > -200 * kGoatSize)
					kpChargeClose = fminf(kpChargeClose, fabsf(ax));
				if (!kpChargePast && az < -200 * kGoatSize) // past him: it runs on straight
					kpChargePast = true, goatT = fminf(goatT, 2.2f);
				const bool outward = (goatAt.x - goatHome.x) * goatDir.x + (goatAt.z - goatHome.z) * goatDir.z > 0;
				if (!ok || goatT > (kpChargePast ? 2.8f : 3.2f) || (flat(goatAt, goatHome) > 4200 && outward)) {
					if (!ok && goatT < 0.5f) // (stopped as soon as it set off: stuck against something; back home first)
						kpGoHome = true;
					kpSub = 2, goatT = ok ? 0 : -0.8f; // (into a wall: stunned a while longer)
					if (!ok) addPuff(add(goatAt, add(mul(goatDir, 500), v(0, 500, 0))), 120), sound(0x89A6, goatAt);
				}
			} else if (kpSub == 2) { // slowing, its head coming up
				goatSpeed = fmaxf(0, goatSpeed - dt * 4000), goatHeadDown = fmaxf(0, goatHeadDown - dt * 0.8f);
				if (goatSpeed > 0)
					kpStep(goatAt, add(goatAt, mul(goatDir, 400)), goatSpeed, 360, dt), goatGait += dt * goatSpeed * 0.012f;
				if (goatT > 0.9f)
					kpSub = 0, goatT = 0;
			}
			// running into it hurts (in its frame: inside its body, or under its head)
			if (fabsf(ax) < 280 * kGoatSize && az > -620 * kGoatSize && az < 760 * kGoatSize && mario.y < goatAt.y + 1150 * kGoatSize) {
				if (kpSub == 1 && !kpChargePast)
					kpChargeHit = true;
				hazardHit(p, goatAt);
			}
			// its fires: growing back slowly; all out, it calms
			for (int i = 0; i < kKpFires; i++)
				if (kFires[i].hp > 0)
					kFires[i].hp = fminf(1, kFires[i].hp + dt * 0.04f);
			if (firesLeft() == 0) {
				kpState = 3, kpT = 0, goatSpeed = 0, goatRear = 0, stompR = -1;
				kpSay(N_("The fire is out! The goat knows it was Krampus!"), 4), sound(0x89AC, goatAt);
			}
				} else if (kpState == 3 || kpState == 4) { // the goat after Krampus; Mario sprays him or jumps on him while he's down
			// Krampus: laughing on his perch at first; then knocked flying, down a while, up and staggering off
			if (krAir > 0) {
				krVel.y -= 2600 * dt;
				V next = add(krAt, mul(krVel, dt));
				float fl;
				if (groundAt(v(next.x, next.y + 300, next.z), fl) && next.y <= fl && krVel.y < 0)
					next.y = fl, krVel = v(0, 0, 0), krAir = 0, krDownT = 2.6f, addPuff(add(next, v(0, 30, 0)), 70);
				krAt = next;
			}
			if (krDownT > 0)
				krDownT -= dt, krAnim = 5;
			else if (kpState == 3)
				krAnim = 3, toward(krYaw, atan2f(goatAt.x - krAt.x, goatAt.z - krAt.z), dt * 4);
			else if (krAir == 0) { // staggering away from the goat
				krAnim = 6, krGait += dt * 4;
				const V away = add(krAt, mul(norm(v(krAt.x - goatAt.x + 1e-3f, 0, krAt.z - goatAt.z)), 300));
				const V aim = flat(away, goatHome) > 3500 ? goatHome : away;
				kpStep(krAt, aim, 260, 40, dt);
				toward(krYaw, atan2f(aim.x - krAt.x, aim.z - krAt.z) + 0.6f * sinf(t * 2), dt * 3);
			}
			// the goat: steaming a moment, then after him
			if (kpState == 3 && kpT < 1.8f)
				goatSpeed = 0, goatPaw += dt * 9, goatHeadDown = fminf(0.55f, goatHeadDown + dt * 0.5f), toward(goatYaw, atan2f(krAt.x - goatAt.x, krAt.z - goatAt.z), dt * 2);
			else if (krDownT > 0 || krAir > 0)
				goatSpeed = fmaxf(0, goatSpeed - dt * 3000), goatHeadDown = fmaxf(0, goatHeadDown - dt * 0.6f);
			else {
				toward(goatYaw, atan2f(krAt.x - goatAt.x, krAt.z - goatAt.z), dt * 2.4f);
				goatDir = v(sinf(goatYaw), 0, cosf(goatYaw));
				goatSpeed = fminf(1300, goatSpeed + dt * 2000), goatHeadDown = fminf(0.5f, goatHeadDown + dt);
				kpStep(goatAt, add(goatAt, mul(goatDir, 400)), goatSpeed, 360, dt);
				if (flat(goatAt, krAt) < 560 * kGoatSize) // butted: flying
					kpState = 4, krHits++, krVel = add(mul(goatDir, 900), v(0, 1300, 0)), krAt.y += 5, krAir = 1, krSoak = 0, sound(0x89A6, krAt), krHitSay();
			}
			if (goatSpeed > 0)
				goatGait += dt * goatSpeed * 0.012f;
			// Mario's water on him, or Mario landing on him
			const float hx = mario.x - krAt.x, hz = mario.z - krAt.z;
			if (kpState == 4 && krHits < 3 && kpHurtT <= 0) {
				const bool stomp = hx * hx + hz * hz < 110 * 110 && mario.y > krAt.y + 20 && mario.y < krAt.y + 200 && p.velocity.y < 0;
				if (stomp && player().set_velocity) {
					SmsVec3 up = {p.velocity.x, 55, p.velocity.z};
					player().set_velocity(&up);
				}
				if (stomp || shotAt(6, 0, krAt, 80, 0, 190, dt, 2).defeated || krSoak >= (krDownT > 0 ? 14 : 26)) {
					krHits++, krSoak = 0, kpHurtT = 0.8f, addPuff(add(krAt, v(0, 80, 0)), 90), sound(0x89A6, krAt), krHitSay();
					krVel = add(mul(norm(v(hx == 0 ? 1 : -hx, 0, -hz)), 500), v(0, 900, 0)), krAt.y += 5, krAir = 1, krDownT = 0;
				}
			}
			if (krHits >= 3 && krAir == 0 && kpState == 4)
				kpState = 5, kpT = 0, krMelt = 0, kpShineBring = 3, kpSay(N_("Krampus is beaten! Christmas is saved, Mario!"), 5), sound(0x89AC, krAt);
		} else if (kpState == 5) { // he melts away; the goat stands calm
			krMelt = fminf(1, krMelt + dt * 0.6f), krAnim = 5;
			goatSpeed = 0, goatHeadDown = fmaxf(0, goatHeadDown - dt * 0.5f), goatRear = 0;
		}
		if (kpShineBring > 0 && kpShine && game().object_set_position) {
			kpShineBring -= dt;
			SmsVec3 s3 = {p.position.x, p.position.y + 80, p.position.z};
			game().object_set_position(kpShine, &s3);
		}
		// ---- the water: FLUDD's drops putting out the goat's fires, and soaking Krampus
		float gm[3][4];
		goatFrame(gm);
		V fireAt[kKpFires];
		for (int i = 0; i < kKpFires; i++)
			fireAt[i] = through34(gm, kFires[i].at);
		if (kpState == 2) // FLUDD Weapons' shots put them out too (they are water): two defeats' worth each
			for (int f = 0; f < kKpFires; f++)
				if (kFires[f].hp > 0) {
					const WeaponHits::Taken w = shotAt(7, (size_t)f, fireAt[f], 200, -200, 200, 0, 2);
					if (w.defeated && w.weapon != 5) // (not with fire goop)
						kFires[f].hp = 0, addPuff(fireAt[f], 140), sound(0x3857, fireAt[f]);
				}
		if (SMS_API_HAS(&api(), water) && (kpState == 2 || kpState == 4)) {
			const int n = api().water->count();
			for (int i = 0; i < n; i++) {
				SmsWaterDrop d;
				memset(&d, 0, sizeof d);
				d.size = sizeof d;
				if (!api().water->get(i, &d) || d.tag != 0 || d.alive <= 0)
					continue;
				const V w = v(d.position.x, d.position.y, d.position.z);
				bool used = false;
				if (kpState == 2)
					for (int f = 0; f < kKpFires && !used; f++) {
						const V q = sub(w, fireAt[f]);
						if (kFires[f].hp > 0 && dot(q, q) < 320.0f * 320.0f) {
							kFires[f].hp -= 0.012f, used = true; // (Dec 18: slower, Allebale)
							if (kFires[f].hp <= 0)
								kFires[f].hp = 0, addPuff(fireAt[f], 140), sound(0x3857, fireAt[f]);
							else if (((int)(kFires[f].hp * 100)) % 9 == 0)
								addPuff(add(fireAt[f], v(0, 60, 0)), 70);
						}
					}
				else {
					const V q = sub(w, add(krAt, v(0, krDownT > 0 ? 30 : 75, 0)));
					if (dot(q, q) < 120.0f * 120.0f && krAir == 0)
						krSoak += 1, used = true;
				}
				if (used) {
					d.alive = 0;
					api().water->set(i, &d);
				}
			}
		}
		// ---- drawn
		if (tooFar(goatAt.x, goatAt.z) && tooFar(krAt.x, krAt.z))
			return;
		float h[3][4], l[3][4], k3[3][4];
		const float bob = goatSpeed > 0 ? 18 * fabsf(sinf(goatGait)) : 4 * sinf(t * 1.3f);
		goatAt.y += bob;
		goatFrame(gm);
		goatAt.y -= bob;
		draw(mGoatBody, gm);
		toyFrame(k3, v(0, 700, 400), 0, goatHeadDown + (kpState == 2 && kpSub == 3 ? -0.3f : 0)), mul34(gm, k3, h), draw(mGoatHead, h);
		const V hips[4] = {v(150, 440, 300), v(-150, 440, 300), v(150, 440, -300), v(-150, 440, -300)};
		const float run = fminf(1, goatSpeed / 1200);
		for (int i = 0; i < 4; i++) {
			float swing = run * 0.6f * sinf(goatGait + (i < 2 ? 0 : 2.2f) + (i & 1 ? 0.5f : 0));
			if (i == 0 && goatPaw > 0)
				swing += 0.45f * fmaxf(0, sinf(goatPaw));
			if (goatRear > 0 && i < 2)
				swing += goatRear * 0.9f;
			toyFrame(k3, hips[i], 0, swing), mul34(gm, k3, l), draw(mGoatLeg, l);
		}
		kpTris.clear();
		for (int i = 0; i < kKpFires; i++)
			if (kFires[i].hp > 0)
				flameClump(kpTris, fireAt[i], (160 + 260 * kFires[i].hp) * kGoatSize, t, i * 0.37f);
		if (krHere && (kpState < 5 || krMelt < 1)) {
			ShPose sp;
			krampusPose(krAnim, t, krGait, sp);
			float root[3][4], W[kShJointCount][3][4], S[kShJointCount][3][4];
			toyFrame(root, add(krAt, v(0, krAnim == 5 ? 22 : 0, 0)), krYaw, krAnim == 5 ? -1.45f : 0);
			shadowFrames(root, sp, W, S);
			shadowSkin(S, kpTris, t, krMelt, krAt);
			if (krMelt < 0.35f) {
				static const char* on[10] = {"jnt_head", "jnt_chest", "jnt_waist", "jnt_head", "jnt_hand_R", "jnt_hand_L", "jnt_leg_R1", "jnt_leg_L1", "jnt_leg_R2", "jnt_leg_L2"};
				static int onJ[10] = {-1};
				if (onJ[0] < 0)
					for (int i = 0; i < 10; i++)
						onJ[i] = shJoint(on[i]);
				for (int i = 0; i < 10; i++)
					if (i != 5 || kpState <= 1) // (his torch only till he has used it)
						draw(mKrCostume[i], S[onJ[i]]);
				if (kpState <= 1) // the torch's fire
					flameClump(kpTris, through34(S[onJ[5]], kTorchTip), 26, t, 0.9f);
			}
		}
		if (!kpTris.empty())
			api().models->draw_triangles(&kpTris[0], (int)kpTris.size());
	}
	void krampusHud()
	{
		if (!kpHere || !SMS_API_HAS(&api(), draw))
			return;
		const SmsDrawApi* dr = api().draw;
		float cw = 640, ch = 480;
		if (dr->canvas) dr->canvas(&cw, &ch);
		char buf[384];
		if (kpState == 2) {
			snprintf(buf, sizeof buf, T("Fires left   %d / %d"), firesLeft(), kKpFires);
			say(dr, cw / 2, 18, 20, SMS_RGBA(255, 200, 120, 255), SMS_TEXT_CENTER | SMS_TEXT_OUTLINE, buf);
		} else if (kpState == 3 || kpState == 4) {
			snprintf(buf, sizeof buf, T("Krampus   %d / 3"), krHits);
			say(dr, cw / 2, 18, 20, SMS_RGBA(255, 255, 255, 255), SMS_TEXT_CENTER | SMS_TEXT_OUTLINE, buf);
		}
		if (kpMsgT > 0 && !viaFludd(kpMsg, kpMsgT, kpSaidT))
			say(dr, cw / 2, ch * 0.3f, 26, SMS_RGBA(255, 230, 90, 255), SMS_TEXT_CENTER | SMS_TEXT_OUTLINE, T(kpMsg));
	}
	// The wardrobes (see wardrobeShape): found once a stage; Mario in front of one (within 260 of its doors, facing it) sees
	// "B  Change suit", and B (taken from the game there) puts the next suit on him: Santa, an elf, the 1985 suit, the suit of
	// blocks, his own clothes (the "costume" setting, saved)
	struct Wardrobe { V at; float yaw; int look; SmsBody body; float shake; };
	std::vector<Wardrobe> wardrobes;
	std::vector<SmsBody> wardSpare;
	int wardLooks = 0, wardNear = -1;
	bool wardPress = false, wardHeldB = false, wardrobePicked = false;
	float wardMsgT = 0;
	char wardMsg[256] = "";
	SmsMesh mWardrobe[3] = {};
	double wardClock = -1;
	void wardrobesTick(const SmsPlayer& p)
	{
		if (wardLooks < 60 && wardrobes.empty() && game().find_object) {
			wardLooks++;
			static const char* kNames[3] = {"Wardrobe", "Wardrobe ice", "Wardrobe retro"};
			for (int look = 0; look < 3; look++) {
				V a;
				if (!marker(kNames[look], a))
					continue;
				float yawHere = objectYaw(a) * kPi / 180;
				// against a wall (within 220 of it): its back to the wall, whatever its turn says
				if (game().size >= offsetof(SmsGameApi, wall_at) + sizeof(void*) && game().wall_at) {
					const SmsVec3 mid = {a.x, a.y + 160, a.z};
					SmsVec3 wn;
					// (only a wall it already nearly backs onto: Super Mario Bros' took a sliver of a block beside it, Dec 18)
					if (game().wall_at(&mid, 220.0f, &wn) && (wn.x * wn.x + wn.z * wn.z) > 0.25f
					    && (wn.x * sinf(yawHere) + wn.z * cosf(yawHere)) / sqrtf(wn.x * wn.x + wn.z * wn.z) > 0.5f)
						yawHere = atan2f(wn.x, wn.z);
				}
				float fl;
				if (groundAt(v(a.x, a.y + 300, a.z), fl) && fl < a.y + 300 && fl > a.y - 400)
					a.y = fl;
				Wardrobe w = {a, yawHere, look, 0, 0};
				info("a wardrobe at %.0f %.0f %.0f, turned %.0f", a.x, a.y, a.z, yawHere * 180 / kPi);
				if (bodies) {
					bool spareOk = true;
					for (size_t i = 0; i < wardSpare.size() && spareOk; i++)
						spareOk = bodies->hide(wardSpare[i]) != 0;
					if (!spareOk)
						wardSpare.clear();
					if (!wardSpare.empty())
						w.body = wardSpare.back(), wardSpare.pop_back();
					else {
						std::vector<SmsVec3> s = boxSolid(1, 1, 1);
						w.body = bodies->create(handle(), &s[0], (int)s.size() / 3, 0x0000);
					}
				}
				wardrobes.push_back(w);
			}
			if (!wardrobes.empty())
				wardLooks = 99, info("%d wardrobes here", (int)wardrobes.size());
		}
		wardNear = -1;
		if (wardrobes.empty())
			return;
		const double tnow = api().core->time();
		const float dt = wardClock < 0 ? 0.0f : fminf(0.1f, (float)(tnow - wardClock));
		wardClock = tnow;
		if (wardMsgT > 0) wardMsgT -= dt;
		static void (*const kLook[3])(Mesh&) = {wardrobeWood, wardrobeIce, wardrobeRetro};
		for (size_t i = 0; i < wardrobes.size(); i++) {
			Wardrobe& w = wardrobes[i];
			if (!mWardrobe[w.look] && api().models->create)
				mWardrobe[w.look] = make(kLook[w.look]);
			const float c = cosf(w.yaw), s = sinf(w.yaw);
			if (w.body && bodies) { // solid: a box 180 by 100 by 330 turned with it (boxSolid's top at its y 0)
				const float bm[3][4] = {{c * 180, 0, s * 100, w.at.x}, {0, 330, 0, w.at.y + 330}, {-s * 180, 0, c * 100, w.at.z}};
				bodies->place(w.body, bm);
			}
			// Mario in front of it, facing it
			const V front = add(w.at, v(s * 130, 0, c * 130));
			const float dx = p.position.x - front.x, dz = p.position.z - front.z;
			if (dx * dx + dz * dz < 160.0f * 160.0f && fabsf(p.position.y - w.at.y) < 150 && p.on_ground) {
				float d = atan2f(w.at.x - p.position.x, w.at.z - p.position.z) - p.yaw * kPi / 180;
				while (d > kPi) d -= 2 * kPi;
				while (d < -kPi) d += 2 * kPi;
				if (fabsf(d) < 1.2f)
					wardNear = (int)i;
			}
			w.shake = fmaxf(0, w.shake - dt);
			if (!tooFar(w.at.x, w.at.z)) {
				float m[3][4];
				toyFrame(m, w.at, w.yaw + 0.05f * sinf((float)tnow * 40) * w.shake, 0, v(0, 0, 0), 0.03f * sinf((float)tnow * 33) * w.shake);
				draw(mWardrobe[w.look], m);
			}
		}
		if (wardPress && wardNear >= 0) {
			static const int kOrder[5] = {1, 2, 3, 4, 0};
			static const char* kSuit[5] = {N_("His own clothes"), N_("Santa suit"), N_("Elf suit"), N_("Retro suit (1985)"), N_("Retro suit of blocks")};
			const int now = config().get_int(handle(), "costume", 1);
			int next = 1;
			for (int k = 0; k < 5; k++)
				if (kOrder[k] == now)
					next = kOrder[(k + 1) % 5];
			if (config().set_int) {
				config().set_int(handle(), "costume", next);
				if (config().save)
					config().save(handle());
			}
			wardrobePicked = true;
			Wardrobe& w = wardrobes[wardNear];
			w.shake = 0.5f;
			snprintf(wardMsg, sizeof wardMsg, "%s", T(kSuit[next])), wardMsgT = 2;
			for (int k = 0; k < 8; k++) {
				const float a = 2 * kPi * k / 8;
				addPuff(v(p.position.x + 70 * cosf(a), p.position.y + 40 + 25 * (k & 1), p.position.z + 70 * sinf(a)), 40);
			}
			sound(0x3867, w.at);
			info("the wardrobe: %s", kSuit[next]);
		}
		wardPress = false;
	}
	// The mod's messages (not NPCs' talk) in FLUDD's balloon on the HUD (game->fludd_says, the game's API 1.8 from
	// Dec 17; Allebale), whether Mario has FLUDD or not; a game without it has them drawn on the screen as before.
	// Each message's timer is watched (viaFludd): set up again since the last look, a new message, said once.
	// a stage of Christmas Mountain (one of its markers there): its plain Piantas' lines are the level's own
	bool mountainStage() const
	{
		static const char* const kMarks[] = {"Snow horizon", "Music icecave", "Music workshop", "Music smb-overworld", "Yule goat"};
		for (const char* m : kMarks)
			if (game().find_object && game().find_object(m))
				return true;
		return false;
	}
	// the language its text is in (setting "language", lang.h)
	void pickLanguage() const
	{
		const bool has = SMS_API_HAS(&game(), language) && game().language;
		lang::choose(setting("language", 0), has ? game().language() : nullptr, has);
	}
	// ---- text in the game's font, or the language's own letters (letters.h)
	mutable std::map<const letters::Set*, SmsImage> letterImages;
	SmsImage lettersFor(const letters::Set* set) const
	{
		std::map<const letters::Set*, SmsImage>::iterator it = letterImages.find(set);
		if (it == letterImages.end()) {
			const SmsDrawApi* dr = SMS_API_HAS(&api(), draw) ? api().draw : nullptr;
			it = letterImages.insert(std::make_pair(set, dr && dr->image_load ? dr->image_load(handle(), set->file) : 0)).first;
			if (!it->second)
				core().log(handle(), SMS_LOG_WARN, "%s could not be read: the mod's text is in English", set->file);
		}
		if (!it->second)
			lang::state().now = lang::EN;
		return it->second;
	}
	// as draw->text; own letters in lines no wider than the picture (or `most`), y the first line's (or, `up`, the last's).
	// Returns how high it is.
	float say(const SmsDrawApi* dr, float x, float y, float size, SmsColor c, int flags, const char* text, float most = 0, bool up = false) const
	{
		const letters::Set* set = letterSet();
		const SmsImage im = set && letters::own(*set, text) ? lettersFor(set) : 0;
		if (!im) {
			dr->text(x, y, size, c, flags, text);
			return size;
		}
		if (most <= 0) {
			float cw = 640, ch = 480;
			if (dr->canvas) dr->canvas(&cw, &ch);
			most = cw * 0.86f;
		}
		std::vector<std::string> lines;
		if (letters::width(*set, size, text) <= most)
			lines.push_back(text); // (its spaces as they are)
		else {
			const std::vector<letters::Piece> parts = letters::pieces(text);
			for (size_t i = 0; i < parts.size(); i++) {
				const std::string longer = lines.empty() ? parts[i].text : lines.back() + (parts[i].space ? " " : "") + parts[i].text;
				if (lines.empty())
					lines.push_back(longer);
				else if (letters::width(*set, size, longer.c_str()) > most)
					lines.push_back(parts[i].text);
				else
					lines.back() = longer;
			}
		}
		const float step = size * 1.25f;
		if (up)
			y -= step * (float)(lines.size() - 1);
		for (size_t i = 0; i < lines.size(); i++)
			letters::text(*dr, *set, im, x, y + step * (float)i, size, c, flags, lines[i].c_str());
		return step * (float)lines.size();
	}
	// what an NPC says, in a box low on the screen, when the balloon's font lacks the language's letters (the balloon
	// shows "...")
	void talkHud()
	{
		if (talkLine.empty() || !SMS_API_HAS(&api(), draw) || !letterSet() || !lettersFor(letterSet()))
			return;
		const SmsDrawApi* dr = api().draw;
		float cw = 640, ch = 480;
		if (dr->canvas) dr->canvas(&cw, &ch);
		const float w = fminf(cw - 60, 560), size = 20, foot = ch - 52;
		// (measured first: drawn see-through)
		const float high = say(dr, cw / 2, foot, size, SMS_RGBA(255, 255, 255, 0), SMS_TEXT_CENTER, talkLine.c_str(), w - 40, true);
		if (dr->rect)
			dr->rect(cw / 2 - w / 2, foot + size * 1.25f - high - 12, w, high + 22, SMS_RGBA(10, 24, 60, 200));
		say(dr, cw / 2, foot, size, SMS_RGBA(255, 255, 255, 255), SMS_TEXT_CENTER | SMS_TEXT_SHADOW, talkLine.c_str(), w - 40, true);
	}
	bool fluddBalloon() const { return game().size >= offsetof(SmsGameApi, fludd_says) + sizeof(void*) && game().fludd_says; }
	// the text in lines for a balloon of the game's, in the language pack's own letters; false when the game or the pack can't
	bool packLines(const char* text, int most, int mostLetters, std::vector<std::string>& lines) const
	{
		const balloon::Set* set = packSet();
		return set && fluddBalloon() && game().fludd_says(nullptr, 0) == 1 && balloon::lines(*set, balloon::kPlain, text, most, mostLetters, lines);
	}
	std::string packAsked; // the message packCan is about
	bool packCan = false;
	float fluddFor = 0;
	bool fluddWaiting = false;
	// the game's buttons named as on the player's controller (setting "prompts", as Map Teleport's): the port reads the
	// bottom face button as A and the right one as B (PlayStation's X and O, a Switch controller's B and A)
	const char* btn(char game) const
	{
		switch (setting("prompts", 0)) {
		case 1: return game == 'A' ? "X" : game == 'B' ? "O" : game == 'X' ? T("Square") : T("Triangle");
		case 2: return game == 'A' ? "B" : game == 'B' ? "A" : game == 'X' ? "Y" : "X";
		default: return game == 'A' ? "A" : game == 'B' ? "B" : game == 'X' ? "X" : "Y";
		}
	}
	char btnText[3][512];
	const char* btnLine(int slot, const char* fmt) // fmt with one %s: the game's B
	{
		snprintf(btnText[slot], sizeof btnText[slot], T(fmt), btn('B'));
		return btnText[slot];
	}
	void fluddSay(const char* text, float secs)
	{
		// in the player's language, wrapped to the balloon: 28 letters a line, 3 lines a balloon; a longer one (a
		// translation) said in balloons one after another
		text = T(text);
		std::vector<std::string> lines;
		if (letterSet() && packLines(text, 350, 100, lines))
			text = "";
		std::string line, word;
		int lineLetters = 0, wordLetters = 0;
		auto put = [&]() {
			if (!line.empty() && lineLetters + 1 + wordLetters > 28)
				lines.push_back(line), line.clear(), lineLetters = 0;
			line += (line.empty() ? "" : " ") + word, lineLetters += (lineLetters ? 1 : 0) + wordLetters;
			word.clear(), wordLetters = 0;
		};
		for (const char* q = text;; q++) {
			if (*q == ' ' || *q == 0) {
				if (!word.empty())
					put();
				if (*q == 0)
					break;
			} else
				word += *q, wordLetters += ((unsigned char)*q & 0xC0) != 0x80;
		}
		if (!line.empty())
			lines.push_back(line);
		fluddPages.clear();
		for (size_t i = 0; i < lines.size(); i += 3) {
			std::string page = lines[i];
			for (size_t k = i + 1; k < i + 3 && k < lines.size(); k++)
				page += "\n" + lines[k];
			fluddPages.push_back(page);
		}
		fluddFor = fluddPages.size() > 1 ? fmaxf(2.5f, secs / (float)fluddPages.size()) : secs;
		fluddPage = 0, fluddNextAt = -1, fluddWaiting = !fluddPages.empty();
		fluddTick();
	}
	std::vector<std::string> fluddPages;
	size_t fluddPage = 0;
	double fluddNextAt = -1;
	void fluddTick()
	{
		if (!fluddWaiting || !fluddBalloon())
			return;
		const double tnow = api().core->time();
		if (fluddNextAt >= 0 && tnow < fluddNextAt)
			return;
		if (fluddPage < fluddPages.size() && game().fludd_says(fluddPages[fluddPage].c_str(), fluddFor))
			fluddPage++, fluddNextAt = tnow + fluddFor;
		if (fluddPage >= fluddPages.size())
			fluddWaiting = false;
	}
	// true when FLUDD says it (so it is not drawn): `t` the message's timer, `lastT` this message's last look
	bool viaFludd(const char* text, float t, float& lastT)
	{
		if (!fluddBalloon())
			return false;
		if (!balloonHasIt() && letterSet() && lettersFor(letterSet()) && text && text[0]) { // (letters the balloon's font may lack: then drawn)
			std::vector<std::string> lines;
			if (packAsked != text)
				packAsked = text, packCan = packLines(T(text), 350, 100, lines);
			if (!packCan)
				return false;
		}
		if (t > lastT + 0.01f && text && text[0])
			fluddSay(text, t);
		lastT = t;
		return true;
	}
	float hkSaidT = 0, raceSaidT = 0, lkSaidT = 0, kpSaidT = 0, wardSaidT = 0;
	// FLUDD's word at the start of each of Christmas Mountain's episodes (Allebale, Dec 18): in its main stage (the one with the
	// "Snow horizon" and the Yule goat), once an episode is begun, a few balloons one after another
	int introEp = -1, introPart = 0;
	float introT = 0, introSaidT = 0, introWait = 0;
	double introClock = -1;
	static const char* const* introLines(int ep)
	{
		static const char* const e1[] = {N_("Mario! The gnomes have taken over Santa's Castle!"), N_("They are up on its roof. We must stop them!"),
		                                 N_("Something new: hold L to aim like in a shooter, which makes aiming easier."),
		                                 N_("And press D-pad Down for first person. Press it again to go back."), nullptr};
		static const char* const e2[] = {N_("The gnomes are off the roof, but they have taken shelter inside Santa's Castle!"),
		                                 N_("They are wreaking havoc in there. Let's go!"), nullptr};
		static const char* const e3[] = {N_("Santa is letting you use one of his sleds, as a token of his appreciation!"),
		                                 N_("He has made a little challenge for you, too."), nullptr};
		static const char* const e4[] = {N_("Mario! The gnomes have taken over Santa's ice cave!"), nullptr};
		static const char* const e5[] = {N_("We have been invited to play a friendly ice hockey match..."),
		                                 N_("...against some of the enemies who have turned good!"), nullptr};
		static const char* const e6[] = {N_("I have picked up something that looks like a time device."), N_("We should check it out!"), nullptr};
		static const char* const e7[] = {N_("I have picked up a scavenger hunt for red coins!"),
		                                 N_("They are in the village, the castle, the ice cave and the time device."),
		                                 N_("Let's finish the village first, then check all of the others!"), nullptr};
		static const char* const e8[] = {N_("Is that Shadow Mario dressed as Krampus?"), N_("What is he doing? We should check it out!"),
		                                 N_("Could Shadow Mario have been behind all the gnomes and the other enemies?"), nullptr};
		static const char* const* all[8] = {e1, e2, e3, e4, e5, e6, e7, e8};
		return ep >= 1 && ep <= 8 ? all[ep - 1] : nullptr;
	}
	void introHud()
	{
		const double tnow = api().core->time();
		const float dt = introClock < 0 ? 0.0f : fminf(0.1f, (float)(tnow - introClock));
		introClock = tnow;
		if (!horizonHere || !kpHere || !SMS_API_HAS(&api(), draw))
			return;
		if (introT <= 0 && introPart == 0) { // a new episode begun: FLUDD speaks after a moment
			const int ep = talkEpisode();
			if (ep <= 0 || ep == introEp || !introLines(ep))
				return;
			if ((introWait += dt) < 1.5f)
				return;
			introEp = ep, introPart = 0, introWait = 0, introT = 5.5f;
		}
		const char* const* lines = introLines(introEp);
		if (!lines || !lines[introPart]) {
			introPart = 0, introT = 0;
			return;
		}
		introT -= dt;
		if (introT <= 0) {
			if (lines[++introPart])
				introT = 5.5f;
			else {
				introPart = 0, introT = 0;
				return;
			}
		}
		const SmsDrawApi* dr = api().draw;
		float cw = 640, ch = 480;
		if (dr->canvas) dr->canvas(&cw, &ch);
		if (!viaFludd(lines[introPart], introT, introSaidT))
			say(dr, cw / 2, ch * 0.3f, 22, SMS_RGBA(255, 230, 90, 255), SMS_TEXT_CENTER | SMS_TEXT_OUTLINE, T(lines[introPart]));
	}
	void wardrobeHud()
	{
		if (wardrobes.empty() || !SMS_API_HAS(&api(), draw) || (wardNear < 0 && wardMsgT <= 0))
			return;
		const SmsDrawApi* dr = api().draw;
		float cw = 640, ch = 480;
		if (dr->canvas) dr->canvas(&cw, &ch);
		if (wardMsgT > 0 && !viaFludd(wardMsg, wardMsgT, wardSaidT))
			say(dr, cw / 2, ch * 0.3f, 26, SMS_RGBA(255, 230, 90, 255), SMS_TEXT_CENTER | SMS_TEXT_OUTLINE, T(wardMsg));
		else
			say(dr, cw / 2, ch * 0.78f, 22, SMS_RGBA(255, 255, 255, 255), SMS_TEXT_CENTER | SMS_TEXT_OUTLINE, btnLine(1, N_("%s   Change suit")));
	}
	void lakituHud()
	{
		if (lkPath.empty() || !SMS_API_HAS(&api(), draw) || (lkState != 1 && lkMsgT <= 0))
			return;
		const SmsDrawApi* dr = api().draw;
		float cw = 640, ch = 480;
		if (dr->canvas) dr->canvas(&cw, &ch);
		if (lkState == 1) {
			char buf[256];
			snprintf(buf, sizeof buf, T("Lakitu Racer   %d / 3"), lkHits);
			say(dr, cw / 2, 18, 20, SMS_RGBA(255, 255, 255, 255), SMS_TEXT_CENTER | SMS_TEXT_OUTLINE, buf);
		}
		if (lkMsgT > 0 && !viaFludd(lkMsg, lkMsgT, lkSaidT))
			say(dr, cw / 2, ch * 0.3f, 28, SMS_RGBA(255, 230, 90, 255), SMS_TEXT_CENTER | SMS_TEXT_OUTLINE, T(lkMsg));
	}
	// a level without FLUDD: an object named "No FLUDD" there (Super Mario Bros); he has it back leaving
	int noFluddLooks = 0;
	void noFluddTick()
	{
		if (noFluddLooks >= 60 || !game().find_object)
			return;
		noFluddLooks++;
		if (game().find_object("No FLUDD"))
			noFluddLooks = 99, hkFludd(0), info("no FLUDD in this stage");
	}
	void hazardsTick(const SmsPlayer& p)
	{
		noFluddTick();
		photoTick(p); // (part of the level's look: whatever the level_hazards setting)
		SmsCamera camv;
		memset(&camv, 0, sizeof camv);
		camv.size = sizeof camv;
		const SmsCamera* cam = SMS_API_HAS(&api(), camera) && api().camera->get(&camv) && camv.valid ? &camv : nullptr;
		if (!setting("level_hazards", 1)) {
			for (size_t i = 0; i < lifts.size(); i++)
				for (size_t k = 0; k < lifts[i].b.size(); k++)
					bodies->hide(lifts[i].b[k]);
			for (size_t i = 0; i < bridges.size(); i++)
				for (size_t k = 0; k < bridges[i].seg.size(); k++)
					bodies->hide(bridges[i].seg[k]);
			return;
		}
		hazardsLook();
		if (lifts.empty() && fishes.empty() && jets.empty() && bridges.empty() && bowsers.empty())
			return;
		hazardTextures();
		const double now = api().core->time();
		static std::vector<SmsTexCorner> tTop, tSide, tFish, tBridge, tGlow;
		tTop.clear(), tSide.clear(), tFish.clear(), tBridge.clear(), tGlow.clear();
		// lifts: each column's lifts going down, round again from the top
		const float span = kLiftN * kLiftGap;
		for (size_t i = 0; i < lifts.size(); i++) {
			LiftCol& c = lifts[i];
			for (size_t k = 0; k < c.b.size(); k++) {
				const float d = fmodf((float)(k * kLiftGap) + (float)fmod(now * kLiftSpeed, (double)span), span);
				const V at = v(c.at.x, c.at.y - d, c.at.z);
				// Mario on it goes down with it (standing still the game leaves him where he is, in the air,
				// until the ground is 100 below him); not when it went round to the top
				// (only while he stands: not jumping or falling, and not above the lift: a jump leaves it at once)
				if (c.lastTop.size() != c.b.size())
					c.lastTop.assign(c.b.size(), at.y);
				const float was = c.lastTop[k];
				c.lastTop[k]    = at.y;
				// (by where he is, over it and at its top of last tick: the game's ground of his may be another's)
				const bool over = fabsf(p.position.x - at.x) < kLiftW / 2 + 10 && fabsf(p.position.z - at.z) < kLiftD / 2 + 10;
				const bool onIt = over && (p.status & 0x800) == 0 && p.velocity.y <= 0.5f && p.position.y <= was + 6 && p.position.y >= was - 30 && fabsf(was - at.y) < 50;
				if (onIt && player().set_position) {
					SmsVec3 to = {p.position.x, at.y, p.position.z};
					player().set_position(&to);
					if (player().set_fall_start)
						player().set_fall_start(at.y);
				}
				place(c.b[k], bodies, at, 0);
				if (!tooFar(at.x, at.z))
					texBox(tTop, tSide, at, kLiftW, kLiftD, kLiftT, 0, kLiftW / 3, 1, 1);
			}
		}
		// fish: out of the water along their way, up and down again
		for (size_t i = 0; i < fishes.size(); i++) {
			Fish& f = fishes[i];
			const float T = 1.6f, cyc = 3.2f, ph = fmodf((float)now + f.phase, cyc);
			const bool out = ph < T;
			if (out != f.wet && game().splash && game().size >= offsetof(SmsGameApi, splash) + sizeof(void*)) { // a splash going in and out
				const V w = out ? f.at : add(f.at, mul(f.dir, 1500));
				SmsVec3 s3 = {w.x, w.y, w.z};
				game().splash(&s3, 14);
			}
			f.wet = out;
			if (!out)
				continue;
			const float s = ph / T;
			const V at = add(add(f.at, mul(f.dir, 1500 * s)), v(0, 4 * 650 * s * (1 - s), 0));
			const float dx = p.position.x - at.x, dz = p.position.z - at.z, dy = p.position.y + 80 - at.y;
			if (dx * dx + dz * dz < 95 * 95 && fabsf(dy) < 130)
				hazardHit(p, at);
			if (!cam || tooFar(at.x, at.z))
				continue;
			const V right = norm(v(cam->view[0][0], cam->view[0][1], cam->view[0][2])), up = norm(v(cam->view[1][0], cam->view[1][1], cam->view[1][2]));
			const bool flip = dot(f.dir, right) > 0; // (its picture faces left: turned round when it leaps to the right)
			const V hr = mul(right, 75), hu = mul(up, 75);
			texQuad(tFish, add(sub(at, hr), hu), add(add(at, hr), hu), sub(add(at, hr), hu), sub(sub(at, hr), hu), flip ? 1.0f : 0.0f, 0,
			        flip ? 0.0f : 1.0f, 1, 255);
		}
		// fire jets: 2 s of fire in every 4, a puff of smoke just before
		for (size_t i = 0; i < jets.size(); i++) {
			Jet& j = jets[i];
			const float ph = fmodf((float)now + 1000.0f - j.phase, 4.5f);
			const bool on = ph < 1.5f;
			if (on && !j.was)
				sound(0x3867, j.at);
			j.was = on;
			if (on) {
				const float dx = p.position.x - j.at.x, dz = p.position.z - j.at.z;
				if (dx * dx + dz * dz < 100 * 100 && p.position.y < j.at.y + 300 && p.position.y > j.at.y - 60)
					hazardHit(p, j.at);
			}
			if (!cam || tooFar(j.at.x, j.at.z))
				continue;
			const V right = norm(v(cam->view[0][0], cam->view[0][1], cam->view[0][2])), up = norm(v(cam->view[1][0], cam->view[1][1], cam->view[1][2]));
			if (on) {
				const float grow = ph < 0.25f ? ph / 0.25f : (ph > 1.25f ? (1.5f - ph) / 0.25f : 1.0f);
				for (int k = 0; k < 7; k++) {
					const float h = (k + 0.5f) / 7, fl = sinf((float)now * 23 + k * 2.1f + (float)i);
					const V c = add(j.at, v(9 * fl, 300 * h * grow, 9 * sinf((float)now * 19 + k)));
					const float sz = (70 - 40 * h + 10 * fl) * (0.5f + 0.5f * grow);
					const V hr = mul(right, sz), hu = mul(up, sz);
					quad(tGlow, add(sub(c, hr), hu), add(add(c, hr), hu), sub(add(c, hr), hu), sub(sub(c, hr), hu), 255, (uint8_t)(220 - 150 * h),
					     (uint8_t)(90 - 70 * h), (uint8_t)(230 - 120 * h));
				}
			} else if (ph > 3.9f) { // smoke before it bursts
				const float k = (ph - 3.9f) / 0.6f;
				const V c = add(j.at, v(0, 40 + 60 * k, 0));
				const V hr = mul(right, 50 + 30 * k), hu = mul(up, 50 + 30 * k);
				quad(tGlow, add(sub(c, hr), hu), add(add(c, hr), hu), sub(add(c, hr), hu), sub(sub(c, hr), hu), 255, 110, 40, (uint8_t)(90 * k));
			}
		}
		// falling bridges: still until Mario stands on one; then, after a moment's shaking, falling from the end a
		// block every 0.25 s, gone 2 s, built again from the start, and still for at least 4 s before it falls again
		for (size_t i = 0; i < bridges.size(); i++) {
			Bridge& br = bridges[i];
			const int n = (int)br.seg.size();
			const float shake = 1.0f, step = 0.25f, fallFor = 1.2f, gone = 2.0f, build = 0.15f, rest = 4.0f;
			const float cyc = shake + n * step + gone + n * build;
			if (br.trig >= 0 && now - br.trig > cyc)
				br.trig = -1, br.rest = now + rest;
			if (br.trig < 0 && now >= br.rest) {
				if (br.hasAxe) { // (Mario touching the axe, or jumping on it)
					const float dx = p.position.x - br.axe.x, dz = p.position.z - br.axe.z, dy = p.position.y - br.axe.y;
					if (dx * dx + dz * dz < 130 * 130 && dy > -60 && dy < 260)
						br.trig = now, br.gateOpen = true, sound(0x3867, br.axe);
				} else
					for (int k = 0; k < n; k++)
						if (bodies->standing && bodies->standing(br.seg[k], 0)) {
							br.trig = now;
							break;
						}
			}
			if (br.gate) {
				if (br.gateOpen)
					bodies->hide(br.gate);
				else
					place(br.gate, bodies, br.gateAt, 0);
			}
			const float ph = br.trig < 0 ? -1.0f : (float)(now - br.trig);
			{ // a crumbling block's sound as each one goes
				const int fallen = ph < shake ? 0 : std::min(n, (int)((ph - shake) / step) + 1);
				if (fallen > br.fallen && ph < shake + n * step + 0.1f) {
					const float bl0 = br.len / n;
					const V dir0 = v((br.b.x - br.a.x) / br.len, 0, (br.b.z - br.a.z) / br.len);
					sound(0x3878, add(br.a, mul(dir0, (fallen - 0.5f) * bl0)));
				}
				br.fallen = ph < 0 ? 0 : fallen;
			}
			const V dir = v((br.b.x - br.a.x) / br.len, 0, (br.b.z - br.a.z) / br.len);
			const float yaw = atan2f(dir.z, dir.x) * -1.0f, bl = br.len / n;
			for (int k = 0; k < n; k++) {
				V at = add(br.a, mul(dir, (k + 0.5f) * bl));
				float drop = 0;
				bool solid = true, seen = true;
				if (ph >= 0) {
					const float fallAt = shake + k * step;                   // (from the start, where Mario steps on)
					const float backAt = shake + n * step + gone + k * build; // (built again from the start too)
					if (ph < shake)
						at.y += 4 * sinf(ph * 60 + k);                      // shaking first
					else if (ph >= fallAt && ph < backAt) {
						solid = false;
						const float t = ph - fallAt;
						if (t < fallFor)
							drop = 0.5f * 2500 * t * t;
						else
							seen = false;
					}
					if (ph >= backAt && ph < backAt + 0.12f) // rising back into place
						drop = 300 * (1 - (ph - backAt) / 0.12f), solid = false;
				}
				if (solid)
					place(br.seg[k], bodies, at, yaw);
				else
					bodies->hide(br.seg[k]);
				at.y -= drop;
				if (seen && !tooFar(at.x, at.z))
					texBox(tBridge, tBridge, at, bl, kBridgeW, kBridgeT, yaw, 160, bl / 160, kBridgeW / 160);
			}
		}
		lavaTick(p);
		doorsTick(p);
		lakituTick(p);
		bowsersTick(p, cam, tGlow);
		const SmsModelApi* md = api().models;
		if (!md->draw_textured)
			return;
		if (!tTop.empty())
			md->draw_textured(&tTop[0], (int)tTop.size(), texLiftTop, SMS_BLEND_SOLID);
		if (!tSide.empty())
			md->draw_textured(&tSide[0], (int)tSide.size(), texLiftSide, SMS_BLEND_SOLID);
		if (!tBridge.empty())
			md->draw_textured(&tBridge[0], (int)tBridge.size(), texBridge, SMS_BLEND_SOLID);
		if (!tFish.empty())
			md->draw_textured(&tFish[0], (int)tFish.size(), texFish, SMS_BLEND_ALPHA);
		if (!tGlow.empty())
			md->draw_textured(&tGlow[0], (int)tGlow.size(), texGlow, SMS_BLEND_ADD);
	}

	// Bowser ("level_hazards"): where a level puts an invisible coin named "Bowser N", a Bowser of the mod's own (not
	// the game's boss): he wakes when Mario comes within 2200, turns to him, paces and hops, breathes a fireball at
	// him every 3 s, and hurts him to touch. Nothing else beats him: he falls when the ground goes from under him (a
	// falling bridge) and is gone in the lava below (gone till the stage loads again).
	struct BowserE {
		V home, at;
		float yaw, vy, phase, fireT, mouth, hopT;
		int state; // 0 asleep, 1 awake, 2 falling to his end, 3 gone
		float endT;
	};
	struct Fireball { V at, vel; float life, ty; };
	std::vector<BowserE> bowsers;
	std::vector<Fireball> fireballs;
	SmsMesh bowserMesh[2] = {0, 0};
	double bowserClock = -1;
	void bowsersLook()
	{
		if (!bowsers.empty())
			return;
		char name[40];
		V at;
		for (int i = 1; i <= 8; i++) {
			snprintf(name, sizeof name, "Bowser %d", i);
			if (!marker(name, at))
				continue;
			BowserE b;
			memset(&b, 0, sizeof b);
			b.home = b.at = at, b.yaw = objectYaw(at) * kPi / 180, b.phase = i * 1.7f, b.fireT = 1.5f, b.hopT = 3 + i;
			bowsers.push_back(b);
		}
		if (!bowsers.empty())
			info("%d Bowser here", (int)bowsers.size());
	}
	bool groundAt(V at, float& floor)
	{
		SmsGround g;
		memset(&g, 0, sizeof g);
		g.size = sizeof g;
		SmsVec3 q = {at.x, at.y + 80, at.z};
		if (!game().ground || !game().ground(&q, &g))
			return false;
		floor = g.floor;
		return true;
	}
	void bowsersTick(const SmsPlayer& p, const SmsCamera* cam, std::vector<SmsTexCorner>& glow)
	{
		if (bowsers.empty())
			return;
		const double now = api().core->time();
		float dt = bowserClock < 0 ? 0.0f : (float)(now - bowserClock);
		bowserClock = now;
		if (dt > 0.1f)
			dt = 0.1f;
		if (!bowserMesh[0] && api().models->create) {
			Detailed fine;
			Mesh m[2];
			bowserBody(m[0]), bowserHead(m[1]);
			for (int k = 0; k < 2; k++)
				bowserMesh[k] = makeSmooth(m[k]);
			if (!bowserMesh[1])
				warn("too few models left for Bowser (the game keeps 64 for all mods)");
		}
		const float scale = 0.9f;
		for (size_t i = 0; i < bowsers.size(); i++) {
			BowserE& b = bowsers[i];
			if (b.state == 3) {
				// back again (after a save state too, Allebale) once the bridges stand again and Mario is away from his place
				bool falling = false;
				for (size_t k = 0; k < bridges.size(); k++)
					falling = falling || bridges[k].trig >= 0;
				const float hx = p.position.x - b.home.x, hz = p.position.z - b.home.z;
				if (b.endT <= -2 && !falling && hx * hx + hz * hz > 800 * 800)
					b.state = 0, b.at = b.home, b.vy = 0, b.fireT = 1.5f, b.mouth = 0;
				else if (b.endT <= 0 || !cam)
					b.endT -= dt;
				continue;
			}
			const float dx = p.position.x - b.at.x, dz = p.position.z - b.at.z, dist = sqrtf(dx * dx + dz * dz);
			if (b.state == 0) {
				float fl;
				if (dist < 2200 && fabsf(p.position.y - b.home.y) < 1200 && groundAt(b.home, fl) && fabsf(fl - b.home.y) < 40)
					b.state = 1, b.at = b.home, b.vy = 0, b.at.y = fl;
				else
					continue;
			}
			if (b.state == 1) {
				// turns to Mario
				float a = atan2f(dx, dz) - b.yaw;
				while (a > kPi) a -= 2 * kPi;
				while (a < -kPi) a += 2 * kPi;
				b.yaw += fmaxf(-2.5f * dt, fminf(2.5f * dt, a));
				// paces back and forth by his place, and hops now and then
				b.phase += dt;
				const float tx = b.home.x + 160 * sinf(b.phase * 0.7f), tz = b.home.z + 60 * sinf(b.phase * 0.45f);
				b.at.x += fmaxf(-130 * dt, fminf(130 * dt, tx - b.at.x));
				b.at.z += fmaxf(-130 * dt, fminf(130 * dt, tz - b.at.z));
			}
			// falls where nothing holds him up
			float fl = -1e9f;
			const bool has = groundAt(b.at, fl);
			const bool onGround = has && b.vy <= 0 && b.at.y <= fl + 3 && b.at.y >= fl - 40;
			if (b.state == 1 && onGround) {
				b.at.y = fl, b.vy = 0;
				b.hopT -= dt;
				if (b.hopT <= 0)
					{ unsigned seed = (unsigned)(i * 31 + (int)(now * 7)); b.vy = 650, b.hopT = 4 + frand(seed) * 3; }
			}
			if (!(b.state == 1 && onGround && b.vy == 0)) {
				b.vy -= 2600 * dt;
				const float was = b.at.y;
				b.at.y += b.vy * dt;
				if (b.state == 1 && has && was >= fl - 1 && b.at.y <= fl && fl > b.home.y - 150)
					b.at.y = fl, b.vy = 0; // landed
			}
			if (b.state == 1 && b.at.y < b.home.y - 140) // off the bridge: down into the lava, crying out
				b.state = 2, sound(0x89AC, b.at), sound(0x89A6, b.at);
			if (b.state == 2 && b.at.y < b.home.y - 330) {
				b.state = 3, b.endT = 1.2f;
				sound(0x3867, b.at);
				info("Bowser fell into the lava");
			}
			// hurts to touch
			if (b.state == 1) {
				const float dy = p.position.y - b.at.y;
				if (dist < 115 && dy > -60 && dy < 280)
					hazardHit(p, b.at);
			}
			// his fire: a fireball every 3 s at Mario, out of his mouth, its glow there a moment first
			V fwd = v(sinf(b.yaw), 0, cosf(b.yaw)), right = v(cosf(b.yaw), 0, -sinf(b.yaw)), up = v(0, 1, 0);
			const V neck = add(b.at, mul(add(add(mul(right, kBowserNeck.x), mul(up, kBowserNeck.y)), mul(fwd, kBowserNeck.z)), scale));
			const V mouth = add(neck, mul(add(mul(fwd, 100), mul(up, 10)), scale));
			if (b.state == 1) {
				b.fireT -= dt;
				if (b.fireT < 0.5f)
					b.mouth = fminf(1, b.mouth + dt * 3);
				else
					b.mouth = fmaxf(0, b.mouth - dt * 3);
				if (b.fireT <= 0) {
					b.fireT = 3.0f;
					if (dist < 2600 && fireballs.size() < 24) {
						const V to = v(p.position.x - mouth.x, 0, p.position.z - mouth.z);
						const float l = sqrtf(to.x * to.x + to.z * to.z);
						Fireball f = {mouth, l > 1 ? mul(to, 720 / l) : mul(fwd, 720), 4.5f, p.position.y + 70};
						fireballs.push_back(f);
						sound(0x89A2, mouth), sound(0x3867, mouth);
					}
				}
			}
			// drawn: the body waddling as he walks, the head up a little as he breathes fire
			const float bob = b.state == 1 ? fabsf(sinf(b.phase * 4.4f)) * 6 : 0, roll = b.state == 1 ? 0.05f * sinf(b.phase * 4.4f) : 0.3f;
			const float cr = cosf(roll), sr = sinf(roll);
			const V r2 = add(mul(right, cr), mul(up, -sr)), u2 = add(mul(up, cr), mul(right, sr));
			const V base = add(b.at, v(0, bob, 0));
			const float bm[3][4] = {{r2.x * scale, u2.x * scale, fwd.x * scale, base.x}, {r2.y * scale, u2.y * scale, fwd.y * scale, base.y},
			                        {r2.z * scale, u2.z * scale, fwd.z * scale, base.z}};
			draw(bowserMesh[0], bm);
			const float pitch = 0.35f * b.mouth + 0.04f * sinf(b.phase * 2.2f), cp = cosf(pitch), sp = sinf(pitch);
			const V hf = add(mul(fwd, cp), mul(u2, sp)), hu = add(mul(u2, cp), mul(fwd, -sp));
			const V nk = add(base, mul(add(add(mul(r2, kBowserNeck.x), mul(u2, kBowserNeck.y)), mul(fwd, kBowserNeck.z)), scale));
			const float hm[3][4] = {{r2.x * scale, hu.x * scale, hf.x * scale, nk.x}, {r2.y * scale, hu.y * scale, hf.y * scale, nk.y},
			                        {r2.z * scale, hu.z * scale, hf.z * scale, nk.z}};
			draw(bowserMesh[1], hm);
			if (cam && b.mouth > 0.05f) { // a glow in his mouth
				const V cr2 = norm(v(cam->view[0][0], cam->view[0][1], cam->view[0][2])), cu = norm(v(cam->view[1][0], cam->view[1][1], cam->view[1][2]));
				const float sz = 40 * b.mouth;
				quad(glow, add(sub(mouth, mul(cr2, sz)), mul(cu, sz)), add(add(mouth, mul(cr2, sz)), mul(cu, sz)), sub(add(mouth, mul(cr2, sz)), mul(cu, sz)),
				     sub(sub(mouth, mul(cr2, sz)), mul(cu, sz)), 255, 170, 60, (uint8_t)(200 * b.mouth));
			}
		}
		// the fireballs: straight at where Mario was, down to his height, burning him
		for (size_t i = 0; i < fireballs.size();) {
			Fireball& f = fireballs[i];
			f.life -= dt;
			f.at = add(f.at, mul(f.vel, dt));
			f.at.y += (f.ty - f.at.y) * fminf(1, dt * 2.5f);
			const float dx = p.position.x - f.at.x, dz = p.position.z - f.at.z, dy = p.position.y + 80 - f.at.y;
			if (dx * dx + dz * dz < 75 * 75 && fabsf(dy) < 100)
				hazardHit(p, f.at), f.life = 0;
			if (f.life <= 0) {
				fireballs.erase(fireballs.begin() + i);
				continue;
			}
			if (cam && !tooFar(f.at.x, f.at.z)) {
				const V cr2 = norm(v(cam->view[0][0], cam->view[0][1], cam->view[0][2])), cu = norm(v(cam->view[1][0], cam->view[1][1], cam->view[1][2]));
				const V back = mul(norm(f.vel), -1);
				for (int k = 0; k < 4; k++) { // the flame and its tail
					const V c = add(f.at, mul(back, k * 34.0f));
					const float sz = (k == 0 ? 52 : 44 - k * 9) * (1 + 0.15f * sinf((float)now * 30 + k));
					quad(glow, add(sub(c, mul(cr2, sz)), mul(cu, sz)), add(add(c, mul(cr2, sz)), mul(cu, sz)), sub(add(c, mul(cr2, sz)), mul(cu, sz)),
					     sub(sub(c, mul(cr2, sz)), mul(cu, sz)), 255, (uint8_t)(210 - k * 40), (uint8_t)(80 - k * 20), (uint8_t)(235 - k * 45));
				}
			}
			i++;
		}
		// his end: flames out of the lava where he went in
		for (size_t i = 0; i < bowsers.size(); i++) {
			BowserE& b = bowsers[i];
			if (b.state != 3 || b.endT <= 0 || !cam)
				continue;
			b.endT -= dt;
			const V cr2 = norm(v(cam->view[0][0], cam->view[0][1], cam->view[0][2])), cu = norm(v(cam->view[1][0], cam->view[1][1], cam->view[1][2]));
			const float k = 1 - b.endT / 1.2f;
			for (int j = 0; j < 6; j++) {
				const V c = add(b.at, v(60 * sinf(j * 2.1f), 60 + 260 * k * (0.5f + 0.1f * j), 60 * cosf(j * 1.7f)));
				const float sz = 90 * (1 - k) + 20;
				quad(glow, add(sub(c, mul(cr2, sz)), mul(cu, sz)), add(add(c, mul(cr2, sz)), mul(cu, sz)), sub(add(c, mul(cr2, sz)), mul(cu, sz)),
				     sub(sub(c, mul(cr2, sz)), mul(cu, sz)), 255, 150, 50, (uint8_t)(220 * (1 - k)));
			}
		}
	}

	// Brick blocks (the game's BrickBlock; "brick_blocks", On): Mario jumping up under one breaks it even when only
	// the edge of his head reaches it (the small Super Mario Bros bricks were hard to hit), and a broken brick gives
	// Mario the coins sitting on top of it, as in Super Mario Bros.
	struct BrickSeen { SmsObject o; V at; float half; };
	std::vector<BrickSeen> bricks;
	double brickLook = -10;
	float climbT = -1;
	double climbStart = 0;
	V climbFrom = {0, 0, 0}, climbTo = {0, 0, 0};
	static constexpr uint32_t kBrickBlockType = 0x400002C2;
	float brickHalf(V at)
	{
		// its size: half its model's (200 across) times its scale, from the stage's list of brick blocks
		float best = 1e18f, half = 100;
		if (!game().object_count || !game().object_info)
			return half;
		const int n = game().object_count(kBrickBlockType, kBrickBlockType, "");
		for (int i = 0; i < n && i < 512; i++) {
			SmsObjectInfo oi;
			memset(&oi, 0, sizeof oi);
			oi.size = sizeof oi;
			if (!game().object_info(kBrickBlockType, kBrickBlockType, "", i, &oi))
				continue;
			const float d = (oi.position.x - at.x) * (oi.position.x - at.x) + (oi.position.y - at.y) * (oi.position.y - at.y) + (oi.position.z - at.z) * (oi.position.z - at.z);
			if (d < best)
				best = d, half = 100 * fabsf(oi.scale.y > 0 ? oi.scale.y : 1);
		}
		return half;
	}
	void bricksTick(const SmsPlayer& p)
	{
		if (!setting("brick_blocks", 1) || !SMS_API_HAS(&api(), actor) || !api().actor->near || !game().object_type)
			return;
		const double now = api().core->time();
		if (now - brickLook > 0.3) {
			brickLook = now;
			static SmsObject found[96];
			int n = api().actor->near(&p.position, 1400, 0, found, 96);
			if (n > 96)
				n = 96;
			for (int i = 0; i < n; i++) {
				if (game().object_type(found[i]) != kBrickBlockType)
					continue;
				bool have = false;
				for (size_t k = 0; k < bricks.size() && !have; k++)
					have = bricks[k].o == found[i];
				SmsVec3 q;
				if (have || bricks.size() >= 256 || !game().object_position(found[i], &q))
					continue;
				BrickSeen b = {found[i], v(q.x, q.y, q.z), 0};
				b.half = brickHalf(b.at);
				bricks.push_back(b);
			}
		}
		// pulling himself up onto one he jumped at (Allebale: he would not grab the small bricks' edges)
		if (climbT >= 0 && player().set_position) {
			climbT = (float)(api().core->time() - climbStart);
			const float k1 = fminf(1, climbT / 0.12f), k2 = fmaxf(0, fminf(1, (climbT - 0.12f) / 0.1f));
			SmsVec3 at = {climbFrom.x + (climbTo.x - climbFrom.x) * k2, climbFrom.y + (climbTo.y + 4 - climbFrom.y) * k1,
			              climbFrom.z + (climbTo.z - climbFrom.z) * k2};
			player().set_position(&at);
			if (player().set_velocity) {
				SmsVec3 still = {0, 0, 0};
				player().set_velocity(&still);
			}
			if (player().set_fall_start)
				player().set_fall_start(climbTo.y);
			if (k2 >= 1)
				climbT = -1;
			return;
		}
		if ((p.status & 0x800) != 0 && p.velocity.y < 30 && p.on_yoshi == 0)
			for (size_t i = 0; i < bricks.size(); i++) {
				const BrickSeen& b = bricks[i];
				const float h = b.half, top = b.at.y + h, ox = p.position.x - b.at.x, oz = p.position.z - b.at.z;
				const bool sideX = fabsf(ox) > h - 5 && fabsf(ox) < h + 70 && fabsf(oz) < h + 10;
				const bool sideZ = fabsf(oz) > h - 5 && fabsf(oz) < h + 70 && fabsf(ox) < h + 10;
				if (!(sideX || sideZ) || p.position.y < top - 175 || p.position.y > top - 15)
					continue;
				const float fy = p.yaw * kPi / 180, fx = sinf(fy), fz = cosf(fy);
				const float tx = sideX ? -ox : 0, tz = sideZ ? -oz : 0, tl = sqrtf(tx * tx + tz * tz);
				if (tl < 1 || (fx * tx + fz * tz) / tl < 0.5f)
					continue; // (only one he faces)
				bool covered = false; // (another brick on top of it: no edge there)
				for (size_t k = 0; k < bricks.size() && !covered; k++)
					covered = k != i && fabsf(bricks[k].at.x - b.at.x) < h && fabsf(bricks[k].at.z - b.at.z) < h &&
					          fabsf(bricks[k].at.y - (b.at.y + 2 * h)) < h;
				if (covered || (api().actor->flags(b.o) & SMS_ACTOR_FLAG_DEAD))
					continue;
				const float in = fmaxf(0, h - 25);
				climbFrom = v(p.position.x, p.position.y, p.position.z);
				climbTo   = v(b.at.x + fmaxf(-in, fminf(in, ox)), top, b.at.z + fmaxf(-in, fminf(in, oz)));
				climbT    = 0, climbStart = api().core->time();
				return;
			}
		const bool rising = (p.status & 0x800) != 0 && p.velocity.y > 0;
		for (size_t i = 0; i < bricks.size();) {
			BrickSeen& b = bricks[i];
			bool gone = (api().actor->flags(b.o) & SMS_ACTOR_FLAG_DEAD) != 0;
			if (!gone && rising && api().actor->send) {
				const float bottom = b.at.y - b.half, reach = b.half + 45;
				if (fabsf(p.position.x - b.at.x) < reach && fabsf(p.position.z - b.at.z) < reach && p.position.y < bottom &&
				    p.position.y + 160 + p.velocity.y * 2 >= bottom && api().actor->send(b.o, 0, 0)) {
					gone = true;
					if (player().set_velocity) { // his head bumps it
						SmsVec3 vel = {p.velocity.x, 0, p.velocity.z};
						player().set_velocity(&vel);
					}
				}
			}
			if (!gone) {
				i++;
				continue;
			}
			// the coins on top of it to Mario
			SmsVec3 to = {p.position.x, p.position.y + 60, p.position.z};
			for (size_t k = 0; k < coinsSeen.size(); k++) {
				SmsVec3 c;
				if (coinsSeen[k].taken || !game().object_position(coinsSeen[k].o, &c))
					continue;
				const float dy = c.y - b.at.y;
				if (fabsf(c.x - b.at.x) < b.half + 40 && fabsf(c.z - b.at.z) < b.half + 40 && dy > b.half - 20 && dy < b.half + 260 &&
				    game().object_set_position)
					game().object_set_position(coinsSeen[k].o, &to);
			}
			bricks.erase(bricks.begin() + i);
		}
	}
	// a stage's solid shapes of this mod's own out of it when it loads again (after a life lost the old ones stayed solid
	// in the air where they had stopped, Allebale), kept to be used again rather than destroyed: a save state loaded
	// afterwards had Mario standing on a destroyed one, and the game crashed
	std::vector<SmsBody> liftSpare;
	std::vector<std::pair<float, SmsBody> > bridgeSpare; // (by its block's length)
	std::vector<SmsBody> gateSpare;
	void dropBodies()
	{
		if (!bodies)
			return;
		for (size_t i = 0; i < wardrobes.size(); i++)
			if (wardrobes[i].body)
				bodies->hide(wardrobes[i].body), wardSpare.push_back(wardrobes[i].body);
		wardrobes.clear();
		for (size_t i = 0; i < floes.size(); i++)
			if (floes[i].body)
				bodies->hide(floes[i].body);
		for (size_t i = 0; i < lifts.size(); i++)
			for (size_t k = 0; k < lifts[i].b.size(); k++)
				bodies->hide(lifts[i].b[k]), liftSpare.push_back(lifts[i].b[k]);
		for (size_t i = 0; i < bridges.size(); i++)
			for (size_t k = 0; k < bridges[i].seg.size(); k++)
				bodies->hide(bridges[i].seg[k]), bridgeSpare.push_back(std::make_pair(bridges[i].len / bridges[i].n, bridges[i].seg[k]));
		for (size_t i = 0; i < bridges.size(); i++)
			if (bridges[i].gate)
				bodies->hide(bridges[i].gate), gateSpare.push_back(bridges[i].gate);
		for (size_t i = 0; i < doors.size(); i++)
			if (doors[i].body)
				bodies->hide(doors[i].body), doorSpare.push_back(doors[i].body);
	}
	SmsBody spareBridge(float bl)
	{
		for (size_t i = 0; i < bridgeSpare.size(); i++)
			if (fabsf(bridgeSpare[i].first - bl) < 0.01f) {
				SmsBody b = bridgeSpare[i].second;
				bridgeSpare.erase(bridgeSpare.begin() + i);
				return b;
			}
		return 0;
	}

	// Campfires: where a level puts invisible coins named "Campfire N", a real fire: the game's own (its burning-fire
	// effects, PARTICLE_MS_MAP_FIRE_A/B/C, as its EffectFire objects keep them every tick), and it burns Mario if he stands in it
	struct Campfire { V at; SmsObject o; bool kept; };
	std::vector<Campfire> fires;
	int fireLooks = 0;
	double fireHurt = 0;
	bool firesLoose = false; // the markers took no effects (hidden): the fires started once at their places, for good
	void firesTick(const SmsPlayer& p)
	{
		if (!game().find_object)
			return;
		if (fires.empty() && fireLooks < 8) {
			fireLooks++;
			for (int i = 1; i < 64; i++) {
				char name[24];
				snprintf(name, sizeof name, "Campfire %d", i);
				SmsObject o = game().find_object(name);
				SmsVec3 at;
				if (o && game().object_position && game().object_position(o, &at)) {
					Campfire c = {v(at.x, at.y, at.z), o, false};
					fires.push_back(c);
				}
			}
			if (!fires.empty())
				fireLooks = 99, firesLoose = false, info("%d campfires burn here", (int)fires.size());
		}
		const bool onObj = game().size >= offsetof(SmsGameApi, object_particle) + sizeof(void*) && game().object_particle;
		const double now = api().core->time();
		for (size_t i = 0; i < fires.size(); i++) {
			Campfire& c = fires[i];
			if (!firesLoose && onObj && !tooFar(c.at.x, c.at.z)) {
				const int a = game().object_particle(c.o, 0x1C4, -1), b = game().object_particle(c.o, 0x1C5, -1);
				game().object_particle(c.o, 0x1F5, -1);
				if (a || b)
					c.kept = true;
				else if (!c.kept && i == 0 && game().particle) { // the marker is hidden: they burn at their places instead
					firesLoose = true, info("campfires: the markers take no effects; started once where they are");
					for (size_t k = 0; k < fires.size(); k++) {
						SmsVec3 at = {fires[k].at.x, fires[k].at.y, fires[k].at.z};
						game().particle(0x1C4, &at), game().particle(0x1C5, &at), game().particle(0x1F5, &at);
					}
				}
			}
			// in it: burnt (a point, and not again for a second)
			const float dx = p.position.x - c.at.x, dz = p.position.z - c.at.z;
			if (dx * dx + dz * dz < 110 * 110 && p.position.y < c.at.y + 220 && p.position.y > c.at.y - 60 && now > fireHurt &&
			    player().size >= offsetof(SmsPlayerApi, hurt) + sizeof(void*) && player().hurt && !p.invincible)
				player().hurt(1), fireHurt = now + 1.0;
		}
	}

	// A fireplace's fire (Allebale, Dec 12: Santa's bedroom): where a level puts an invisible coin named "Fireplace fire N",
	// turned as the hearth faces (its front the coin's turn), a fire of the mod's own burns: a glowing bed of embers,
	// flames licking up in two layers (orange round a yellow heart, red tips) that sway, flicker and grow and shrink
	// each on its own, and sparks rising; 600 wide (the coin's scale x times), hurting Mario in it as a campfire does
	struct Hearth { V at; float yaw, w; };
	std::vector<Hearth> hearths;
	int hearthLooks = 0;
	std::vector<SmsCorner> hearthTris;
	static void hearthTri(std::vector<SmsCorner>& out, V a, V b, V c, Rgb ca, Rgb cb, Rgb cc)
	{
		const V p[3] = {a, b, c};
		const Rgb q[3] = {ca, cb, cc};
		for (int i = 0; i < 3; i++) {
			SmsCorner k;
			k.x = p[i].x, k.y = p[i].y, k.z = p[i].z, k.r = q[i].r, k.g = q[i].g, k.b = q[i].b, k.a = 255;
			out.push_back(k);
		}
	}
	void hearthsTick(const SmsPlayer& p)
	{
		if (!game().find_object || !game().object_position)
			return;
		if (hearths.empty() && hearthLooks < 8) {
			hearthLooks++;
			for (int i = 1; i < 16; i++) {
				char name[32];
				snprintf(name, sizeof name, "Fireplace fire %d", i);
				SmsObject o = game().find_object(name);
				SmsVec3 at;
				if (!o || !game().object_position(o, &at))
					continue;
				Hearth h;
				h.at = v(at.x, at.y, at.z), h.yaw = objectYaw(h.at) * kPi / 180, h.w = 600;
				hearths.push_back(h);
			}
			if (!hearths.empty())
				hearthLooks = 99, info("%d fireplaces burn here", (int)hearths.size());
		}
		if (hearths.empty() || !SMS_API_HAS(&api(), models) || !api().models->draw_triangles)
			return;
		const double t = api().core->time();
		hearthTris.clear();
		for (size_t i = 0; i < hearths.size(); i++) {
			const Hearth& h = hearths[i];
			// in it: burnt (a point, and not again for a second)
			const float rx = p.position.x - h.at.x, rz = p.position.z - h.at.z;
			const float along = cosf(h.yaw) * rx - sinf(h.yaw) * rz, across = sinf(h.yaw) * rx + cosf(h.yaw) * rz;
			if (fabsf(along) < h.w * 0.5f && fabsf(across) < 120 && p.position.y < h.at.y + 260 && p.position.y > h.at.y - 60 && t > fireHurt &&
			    player().size >= offsetof(SmsPlayerApi, hurt) + sizeof(void*) && player().hurt && !p.invincible)
				player().hurt(1), fireHurt = t + 1.0;
			if (tooFar(h.at.x, h.at.z))
				continue;
			// its frame: x along the hearth, z out of it
			const V ax = v(cosf(h.yaw), 0, -sinf(h.yaw)), az = v(sinf(h.yaw), 0, cosf(h.yaw));
			auto at = [&](float x, float y, float z) { return add(h.at, add(add(mul(ax, x), v(0, y, 0)), mul(az, z))); };
			// the embers: a low glowing bed, its glow breathing
			const float glow = 0.8f + 0.2f * sinf((float)t * 3.1f) * sinf((float)t * 1.7f + 1);
			const Rgb ember = {(uint8_t)(255 * glow), (uint8_t)(90 * glow), (uint8_t)(20 * glow)}, emberDark = {(uint8_t)(150 * glow), (uint8_t)(30 * glow), 10};
			const float hw = h.w * 0.5f;
			for (int k = 0; k < 6; k++) {
				const float x0 = -hw + h.w * k / 6.0f, x1 = -hw + h.w * (k + 1) / 6.0f, top = 18 + 10 * sinf((float)t * 2.3f + k * 1.9f);
				hearthTri(hearthTris, at(x0, 2, -70), at(x1, 2, -70), at((x0 + x1) / 2, top, 0), emberDark, emberDark, ember);
				hearthTri(hearthTris, at(x1, 2, 70), at(x0, 2, 70), at((x0 + x1) / 2, top, 0), emberDark, emberDark, ember);
				hearthTri(hearthTris, at(x0, 2, 70), at(x0, 2, -70), at((x0 + x1) / 2, top, 0), emberDark, emberDark, ember);
				hearthTri(hearthTris, at(x1, 2, -70), at(x1, 2, 70), at((x0 + x1) / 2, top, 0), emberDark, emberDark, ember);
			}
			// the flames: each a tongue of four faces round its middle, swaying, its height flickering
			const int n = 7;
			for (int layer = 0; layer < 2; layer++) {
				const float sc = layer ? 0.55f : 1.0f;
				const Rgb base = layer ? Rgb{255, 240, 140} : Rgb{255, 150, 30}, tip = layer ? Rgb{255, 200, 60} : Rgb{220, 40, 10};
				for (int k = 0; k < n; k++) {
					const float ph = k * 2.39f + layer * 0.7f;
					const float x = -hw * 0.8f + h.w * 0.8f * (k + 0.5f) / n + 18 * sinf((float)t * 1.3f + ph);
					const float hgt = sc * (170 + 60 * sinf((float)t * 7.1f + ph) * sinf((float)t * 3.3f + ph * 1.7f) + 40 * sinf((float)t * 11.0f + ph * 2.3f)) *
					                  (1.0f - 0.35f * fabsf((k + 0.5f) / n - 0.5f) * 2);
					const float wid = sc * h.w * 0.8f / n * 0.75f, dep = sc * 45;
					const float sx = 25 * sinf((float)t * 4.0f + ph), sz = 12 * sinf((float)t * 3.0f + ph * 0.5f);
					const V tp = at(x + sx, 10 + hgt, sz);
					const V c[4] = {at(x - wid, 10, 0), at(x, 10, dep), at(x + wid, 10, 0), at(x, 10, -dep)};
					for (int e = 0; e < 4; e++) {
						const V a = c[e], b = c[(e + 1) % 4];
						hearthTri(hearthTris, a, b, tp, base, base, tip);
						hearthTri(hearthTris, b, a, tp, base, base, tip); // (both sides)
					}
				}
			}
			// sparks: little bright flecks rising and going out
			for (int k = 0; k < 6; k++) {
				const float life = fmodf((float)t * 0.7f + k * 0.37f, 1.0f), x = -hw * 0.6f + h.w * 0.6f * fmodf(k * 0.618f, 1.0f) + 30 * sinf((float)t * 2 + k);
				const V s0 = at(x, 60 + life * 380, 10 * sinf(k + (float)t)), up = v(0, 8, 0), side = mul(ax, 5);
				const Rgb sp = {255, (uint8_t)(220 - 120 * life), (uint8_t)(80 - 60 * life)};
				hearthTri(hearthTris, sub(s0, side), add(s0, side), add(s0, up), sp, sp, sp);
				hearthTri(hearthTris, add(s0, side), sub(s0, side), add(s0, up), sp, sp, sp);
			}
		}
		if (!hearthTris.empty())
			api().models->draw_triangles(&hearthTris[0], (int)hearthTris.size());
	}

	// Mario gets up faster ("quick_get_up", On): knocked flat (on his back or front, however long the game's own lying
	// there would be), he takes the game's short knock-down instead, a stagger to the ground and straight back up
	void quickGetUp(const SmsPlayer& p)
	{
		if (!setting("quick_get_up", 1) || !player().set_status)
			return;
		const uint32_t s = p.status;
		if (s == 0x20460 || s == 0x20464 || s == 0x20466) // back down, safe back down, catch down
			player().set_status(0x20462, 0);              // short back down
		else if (s == 0x20461 || s == 0x20465)            // fore down, safe fore down
			player().set_status(0x20463, 0);              // short fore down
	}

	// the water of a Christmas level is freezing (the "cold_water" setting): a point of health every 3 seconds in it
	// (under water the game takes air instead)
	// A level with an object named "Freezing water" (the Ice Cave): its water always hurts, at once and every second
	double coldSince = -1;
	int freezingLooks = 0;
	bool freezing = false;
	void coldWater(const SmsPlayer& p)
	{
		const double now = api().core->time();
		if (freezingLooks < 8 && game().find_object)
			freezingLooks++, freezing = freezing || game().find_object("Freezing water") != nullptr;
		if (!p.in_water || !(freezing || (christmasLevel && setting("cold_water", 1))) ||
		    player().size < offsetof(SmsPlayerApi, hurt) + sizeof(void*) || !player().hurt || p.invincible) {
			coldSince = -1;
			return;
		}
		if (coldSince < 0) {
			coldSince = now;
			if (freezing)
				player().hurt(1);
		} else if (now - coldSince >= (freezing ? 1.0 : 3.0))
			player().hurt(1), coldSince = now;
	}

	void tick()
	{
		{
			SmsCamera cam;
			memset(&cam, 0, sizeof cam);
			cam.size = sizeof cam;
			bool camOk = SMS_API_HAS(&api(), camera) && api().camera->get(&cam) && cam.valid;
			viewUpdate(camOk ? &cam : nullptr);
			npcViewTick(camOk ? &cam : nullptr);
			rudolph(camOk ? &cam : nullptr);
			santa();
			drawSnowballs();
		}
		const bool hats = config().get_int(handle(), "santa_hats", 1) != 0;
		const bool clothes = config().get_int(handle(), "winter_clothes", 1) != 0;
		const bool snowmen = config().get_int(handle(), "snowmen", 1) != 0;
		if (!clothes && !dressed.empty())
			untint(dressed, true); // switched off
		const bool canBare = partsHave(offsetof(SmsPartsApi, hide_worn) + sizeof(void*));
		if (!hats && !bare.empty() && canBare)
			unbare();
		if (!snowmen && !snowy.empty())
			untint(snowy, false);
		SmsPlayer p;
		memset(&p, 0, sizeof p);
		p.size = sizeof p;
		if (!player().get || !player().get(&p) || !p.valid)
			return;
		coldWater(p);
		quickGetUp(p);
		floesTick(p);
		firesTick(p);
		hearthsTick(p);
		krampusTick(p);
		wardrobesTick(p);
		horizonTick();
		hazardsTick(p);
		bricksTick(p);
		static SmsObject found[160];
		// Piantas
		if (hats || clothes) {
			int n = api().actor->near(&p.position, 9000.0f, SMS_ACTOR_FLAG_CHARACTER, found, 160);
			if (n > 160)
				n = 160;
			for (int i = 0; i < n; i++) {
				SmsObject o = found[i];
				float m[3][4];
				if (o == santaObj || isDeer(o) || isElf(o) || npcView.hidden(o) || !named(o, kMonte) || !parts->joint(o, "kubi", m))
					continue;
				// an elf's Pianta that came as another handle (the picnic's showed a Pianta in a Santa hat over their
				// elf, Allebale): found by where it stands, hidden as the elf's own is, and kept as the elf's from now on
				{
					SmsVec3 at;
					bool elfHere = false;
					if (game().object_position(o, &at))
						for (size_t k = 0; k < elves.size() && !elfHere; k++)
							if ((at.x - elves[k].at.x) * (at.x - elves[k].at.x) + (at.z - elves[k].at.z) * (at.z - elves[k].at.z) < 90 * 90 &&
							    fabsf(at.y - elves[k].at.y) < 200) {
								elfHere = true, elves[k].o = o, elves[k].hidden = false;
								if (api().actor->set_model_scale)
									api().actor->set_model_scale(o, 0.001f);
							}
					if (elfHere)
						continue;
				}
				if (hats) {
					if (canBare && !bare.count(o)) {
						bareHead(o, 1);
						bare.insert(o);
					}
					if (o != hkGoalieObj[0] && o != hkGoalieObj[1]) // (hockey's goalies: their teams' hats, drawn there)
						draw(hat, m);
				}
				if (clothes && !dressed.count(o)) {
					unsigned pick = (unsigned)(m[0][3] * 0.37f + m[2][3] * 0.61f);
					parts->tint(o, "fuku", kWinter[pick % (sizeof kWinter / sizeof kWinter[0])]);
					dressed.insert(o);
				}
			}
		}


		// snowmen
		if (snowmen) {
			int n = api().actor->near(&p.position, 9000.0f, SMS_ACTOR_FLAG_SMALL_ENEMY, found, 160);
			if (n > 160)
				n = 160;
			std::vector<Ball> balls;
			for (int i = 0; i < n; i++) {
				Ball b;
				b.obj = found[i];
				if (npcView.hidden(b.obj) || !named(b.obj, kDango) || !parts->joint(b.obj, "body", b.m))
					continue;
				V up     = v(b.m[0][0], b.m[1][0], b.m[2][0]); // the joint's x axis, scaled as the model is
				float sc = sqrtf(dot(up, up));
				b.radius = 60 * sc;
				b.centre = add(v(b.m[0][3], b.m[1][3], b.m[2][3]), mul(up, kBall.x));
				balls.push_back(b);
				if (!snowy.count(b.obj) && game().object_set_tint) {
					game().object_set_tint(b.obj, 0xF4F7FFFFu);
					snowy.insert(b.obj);
				}
			}
			for (size_t i = 0; i < balls.size(); i++) {
				const Ball& b = balls[i];
				bool above = false, belowHead = false;
				for (size_t k = 0; k < balls.size(); k++) {
					if (k == i)
						continue;
					const Ball& o = balls[k];
					float dx = o.centre.x - b.centre.x, dz = o.centre.z - b.centre.z, dy = o.centre.y - b.centre.y;
					if (dx * dx + dz * dz > b.radius * b.radius * 0.6f || dy < b.radius * 0.8f || dy > b.radius * 3.2f)
						continue;
					above = true;
					// the one on top of it has nothing over it: then this one holds the head up
					bool topOther = true;
					for (size_t j = 0; j < balls.size(); j++) {
						if (j == k)
							continue;
						const Ball& q = balls[j];
						float qx = q.centre.x - o.centre.x, qz = q.centre.z - o.centre.z, qy = q.centre.y - o.centre.y;
						if (qx * qx + qz * qz <= o.radius * o.radius * 0.6f && qy >= o.radius * 0.8f && qy <= o.radius * 3.2f)
							topOther = false;
					}
					if (topOther)
						belowHead = true;
				}
				// The face and hat are the head's: a ball on top with nothing ever stacked on it. Once a ball has
				// had one on top it is body for good, so with the head knocked off the balls left stay a
				// headless body (Allebale: each had grown a face and hat). Balls are not stacked yet when they
				// first come into view, so this goes by "ever", not by how they were first seen.
				if (above)
					wasUnder.insert(b.obj);
				if (!above && !wasUnder.count(b.obj))
					draw(head, b.m);
				else if (!above)
					draw(buttons, b.m);
				else {
					draw(buttons, b.m);
					if (belowHead)
						draw(arms, b.m);
				}
			}
		}

		// the mod's own enemies after the snowmen (the game draws only so many of the mods' models a moment)
		if (setting("gingerbread", 1))
			gingerbread(p);
		// bauble Bob-ombs: where a level puts invisible coins named "Bauble N"
		if (setting("baubles", 1))
			bombsTick(p);
		if (setting("cave_trolls", 1)) // the Ice Cave's trolls (before the toys: their broken pieces fly with the toys')
			trollsTick(p);
		if (setting("toys", 1)) // Santa's Workshop's toys, alive
			toysTick(p);
		beltsTick(p);
		if (setting("toys", 1)) // and its factory's machines, trees and pools
			factoryTick(p);
		julmustTick(p);
		trainTick();
		hockeyTick(p);
		iciclesTick(p);
		{ // the snowmobile race
			static double raceClock = -1;
			float rdt = raceClock < 0 ? 0.0f : (float)(now - raceClock);
			raceClock = now;
			raceTick(p, rdt > 0.1f ? 0.1f : rdt);
		}
		presentsTick(p);
		starsTick(p);
		if (musicOn && !setting("music", 1))
			musicStop();
		else if (musicOn && setting("music_volume", 40) != musicVolume) { // the slider moved: the same music, its new volume
			musicVolume = setting("music_volume", 40);
			api().audio->play_music(&musicPcm[0], (int)(musicPcm.size() / 2), musicRate, musicLoop, musicVolume / 100.0f);
		}
		else if (christmasLevel && !musicOn && setting("music", 1) && !musicPcm.empty() && zones.empty())
			musicStart();
		fanfareTick();
		zonesTick(p);
		if (setting("santa", 1))
			episodeLook(), santaTick(p), deerTick(p), elfTick(p), sleighTick(p);
		if (setting("nozzle_presents", 1))
			nozzleBoxesTick();
	}

	void talk(SmsEvTalk& e)
	{
		static const char* const kLines[] = {
		    N_("Ho ho ho! Merry Christmas, Mario!"), N_("Have you been good this year? I have a feeling you have!"),
		    N_("Those presents are all for you. Go on, grab them!"),
		    N_("The gingerbread men are naughty. Spray them and they melt!"),
		    N_("Mind the baubles, they go off with a bang!"),
		    N_("Rudolph is a good friend of yours, isn't he? Ho ho ho!")};
		const int kCount = (int)(sizeof kLines / sizeof kLines[0]);
		if (talkLogs < 12) { // what talks there were (for finding why Santa might not talk)
			talkLogs++;
			const char* n = e.npc && game().object_name ? game().object_name(e.npc) : nullptr;
			info("talk %s with %s", e.what == SMS_TALK_START ? "starts" : e.what == SMS_TALK_MESSAGE ? "message" : "ends",
			     n ? n : "(no name)");
		}
		// the race's elf by the start line: what to do, and when the talk ends, the clock starts (as Ricco Harbor's
		// Blooper race)
		// the hockey referee: what to do, and when the talk ends the game starts
		if (e.npc && hkRefereeAt(e.npc)) {
			if (e.what == SMS_TALK_END) {
				if (hkState == 0)
					hkStart();
				return;
			}
			e.text = wrap20(hkState == 3 ? N_("What a game! Well played, Mario!") : btnLine(2, N_("Hockey! Elves vs soldiers, 3 periods. %s shoots. Win it!")));
			return;
		}
		if (e.npc && raceElfAt(e.npc)) {
			if (e.what == SMS_TALK_END) {
				if (raceState == 0)
					raceArm();
				return;
			}
			// (short and wrapped: the balloon shows three lines of 20; Allebale: the long one ran off it)
			e.text = wrap20(raceState == 2 ? N_("You did it! The fastest sled ride ever!") : N_("All gates and back in a minute. Don't crash! GO!"));
			return;
		}
		// Christmas Mountain's own lines (its plain Piantas'), in the player's language: the level gives every stage
		// the same 15, message i the (i mod 15)th (the launcher's applyMessages)
		const char* levelLine = nullptr;
		if (e.npc && e.what == SMS_TALK_MESSAGE && (e.message & 0xffff0000u) && lang::now() != lang::EN && mountainStage()) {
			static const char* const kMountain[15] = {
			    N_("Merry Christmas! The whole mountain smells of cocoa!"), N_("Brrr! It's SO cold! I miss the beach... but I love snow!"),
			    N_("The lake is frozen, but the ice floes wobble. Careful!"), N_("Have you seen the ice hotel? Even the beds are ice!"),
			    N_("The reindeer live in the stable by Santa's castle."), N_("The toboggan run is fast! Hold on to your hat!"),
			    N_("Gingerbread men run about here. Spray them with water!"),
			    N_("Gingerbread houses taste best when no one lives in them."),
			    N_("My toes are frozen and my nose is red. Merry Christmas!"),
			    N_("In the ice cave the crystals glow all night. So pretty!"),
			    N_("The baubles on the ground go BOOM! Keep your distance!"),
			    N_("Warm your hands at the campfires. Just don't sit on them!"),
			    N_("Eight red coins are hidden all over the mountain. Find them!"),
			    N_("Happy holidays! May your FLUDD never freeze!"),
			    N_("The big straw goat? Keep fire away from it. It burns a lot.")};
			levelLine = wrap20(kMountain[(e.message & 0xffffu) % 15]);
		}
		if (!e.npc || e.what == SMS_TALK_END || !setting("santa", 1)) {
			if (levelLine)
				e.text = levelLine;
			return;
		}
		if (const char* does = deerTalk(e.npc, e.what == SMS_TALK_START)) { // a reindeer
			e.text = wrap20(does);
			return;
		}
		if (const char* hurts = hurtTalk(e.npc, e.what == SMS_TALK_START)) { // lying hurt (Santa too)
			e.text = wrap20(hurts);
			return;
		}
		if (const char* says = friendTalk(e.npc, e.what == SMS_TALK_START)) { // an elf, a grumpy Pianta
			e.text = wrap20(says);
			return;
		}
		if (!santaHere) {
			if (levelLine)
				e.text = levelLine;
			return;
		}
		if (e.npc != santaObj) { // the same NPC may come as another handle: by its name, or where it stands
			const char* n = game().object_name ? game().object_name(e.npc) : nullptr;
			SmsVec3 at;
			const bool byName = n && !strcmp(n, "Santa");
			const bool byPlace = !(n && *n) && game().object_position(e.npc, &at) &&
			                     (at.x - santaAt.x) * (at.x - santaAt.x) + (at.z - santaAt.z) * (at.z - santaAt.z) < 80 * 80;
			if (!byName && !byPlace) {
				if (levelLine)
					e.text = levelLine;
				return;
			}
		}
		// with gnomes about (on the castle's roof), he asks Mario to chase them off
		static const char* const kGnomeLines[] = {
		    N_("Mario! Thank goodness! The gnomes on the castle roof pelted me with snowballs!"),
		    N_("They tipped my sleigh over too! My elves are too scared to go to the workshop."),
		    N_("Please chase the gnomes off the roof, so my elves can make presents again!"),
		    N_("Or else there will be no presents this Christmas! Ho... ho... oh dear.")};
		// with the gnomes in the workshop (a marker "Talk workshop"), he asks Mario's help to clean it out
		static const char* const kWorkshopLines[] = {
		    N_("Mario, you did it! The gnomes are off the roof. Ho ho ho!"),
		    N_("But now they're turning my workshop upside down!"),
		    N_("Help me clean out the workshop, so my elves can work!"),
		    N_("Christmas Eve is coming. I'm counting on you, Mario!")};
		// on the hockey game's day (a marker "Talk hockey"), he talks of it
		static const char* const kHockeyLines[] = {
		    N_("Ho ho ho! Hockey day! My elves need you, Mario!"),
		    N_("I made those toy soldiers. Now they want to win!"),
		    N_("Score one for old Santa, Mario! Ho ho ho!"),
		    N_("Talk to the referee at the rink to start the game.")};
		// once the workshop is clean (a marker "Santa thanks"), he thanks Mario between his usual lines
		static const char* const kThanks[] = {
		    N_("Thank you, Mario! My workshop is clean again!"),
		    N_("My elves are back at work, all thanks to you!"),
		    N_("You saved Christmas, Mario! Ho ho ho!")};
		// (the marker first: in Santa's Workshop the gnomes are there too, inside it)
		const bool workshop = game().find_object("Talk workshop") != 0, hockey = !workshop && markerNow("Talk hockey") != 0;
		const bool thanks = !workshop && !hockey && markerNow("Santa thanks") != 0, gnomes = !workshop && !hockey && !thanks && talkGnomes();
		const int count = gnomes || workshop || hockey ? 4 : thanks ? kCount + 3 : kCount;
		if (e.what == SMS_TALK_START) // each talk his next line
			santaLine = (santaLine + 1) % count;
		if (santaLine < 0 || santaLine >= count)
			santaLine = 0;
		// (thanks: a thank you, a usual line, a thank you... then the rest of the usual ones)
		const char* line = thanks ? (santaLine < 6 ? (santaLine % 2 ? kLines[santaLine / 2] : kThanks[santaLine / 2]) : kLines[santaLine - 3]) : 0;
		e.text = wrap20(gnomes ? kGnomeLines[santaLine] : workshop ? kWorkshopLines[santaLine] : hockey ? kHockeyLines[santaLine] : thanks ? line : kLines[santaLine]);
		if (!santaSpoke)
			santaSpoke = true, info("Santa talks (his lines in the balloon)");
	}

	int load() override
	{
		// the language first: the options' words are in it (another chosen shows in them after a restart)
		pickLanguage();
		{
			std::vector<const char*> names;
			names.push_back(TM("Same as the game"));
			for (int i = 1; i <= lang::COUNT; i++)
				names.push_back(lang::shown(lang::kChoices[i]));
			optionChoice("language", TM("Language (the Mods menu changes after a restart)"), names, 0);
		}
		optionBool("santa_hats", TM("Santa hats on Piantas"), true);
		optionBool("presents", TM("Coins are Christmas presents (in the HUD too)"), true);
		optionBool("stars", TM("Shines are Christmas stars (in the HUD too)"), true);
		optionBool("music", TM("Christmas music in Christmas levels (made with AI)"), true);
		optionNumber("music_volume", TM("Christmas music volume (percent)"), 40, 0, 100, 5);
		optionNumber("draw_distance", TM("Draw distance of the Christmas things (thousands, 0 all)"), 6, 0, 60, 2);
		optionNumber("npc_draw_distance", TM("Draw distance of the game's own characters and enemies (thousands, 0 all)"), 60, 0, 60, 1);
		optionBool("cold_water", TM("Icy water in Christmas levels hurts Mario"), true);
		optionBool("quick_get_up", TM("Mario gets up faster after being knocked down"), true);
		optionBool("santa", TM("Santa, his reindeer, elves and sleigh where a level puts them"), true);
		optionBool("nozzle_presents", TM("Nozzle boxes wrapped as Christmas presents"), true);
		optionBool("winter_clothes", TM("Winter colours on Piantas' clothes"), true);
		optionBool("snowmen", TM("Strollin' Stu stacks are snowmen"), true);
		optionBool("exit_return", TM("Back through a level's door, start beside it"), true);
		optionBool("snow_steps", TM("White footprints and puffs of snow in snowy levels"), true);
		optionChoice("snowfall", TM("Falling snow"), {TM("Off"), TM("In snowy levels"), TM("Everywhere")}, 1);
		optionBool("rudolph", TM("Yoshi is Rudolph the red-nosed reindeer"), true);
		optionBool("rudolph_nose_snow", TM("A little snow on Rudolph's nose"), true);
		optionChoice("costume", TM("Mario's costume"), {TM("His own clothes"), TM("Santa"), TM("Elf"), TM("Retro suit (1985 colours)"), TM("Retro suit of blocks")}, 1); // Santa (Allebale, Dec 23; the retro suit 1.18.1)
		optionChoice("retro_look", TM("Mario's retro suit where a level asks for it"), {TM("His own suit in the 1985 colours"), TM("A suit of blocks"), TM("Off")}, 0);
		optionBool("santa_beard", TM("A white beard with Mario's costume"), true);
		optionBool("no_moustache", TM("No Mario moustache"), false);
		optionBool("christmas_fludd", TM("FLUDD wrapped for Christmas"), true);
		optionBool("snowball_fludd", TM("FLUDD throws snowballs"), false);
		optionBool("gingerbread", TM("Gingerbread men walk about where a level puts them"), true);
		optionChoice("race_ride", TM("What Mario rides in the sled race"), {TM("Santa's sled and reindeer"), TM("A snowmobile")}, 0);
		optionChoice("prompts", TM("Button prompts for"), {"Xbox", "PlayStation", "Switch", "GameCube"}, 0);
		optionNumber("sled_volume", TM("Santa's sled sound volume (percent)"), 100, 0, 200, 5);
		optionChoice("hockey_difficulty", TM("Ice hockey difficulty"), {TM("Very easy"), TM("Easy"), TM("Normal"), TM("Hard"), TM("Very hard")}, 4); // (Very hard the default: Allebale)
		optionNumber("julmust_speed", TM("How much faster julmust makes Mario run (percent)"), 10, 0, 300, 5);
		optionBool("hidden_unseen", TM("Christmas things behind walls and floors are not drawn (faster)"), true);
		optionBool("cave_trolls", TM("Cave trolls guard the places where a level puts them"), true);
		optionBool("toys", TM("Toys come alive and the toy factory's machines run where a level puts them"), true);
		optionBool("gingerbread_chase", TM("Gingerbread men chase and hit Mario (jump on them)"), true);
		optionBool("baubles", TM("Bauble Bob-ombs walk about where a level puts them"), true);
		optionBool("baubles_chase", TM("Bauble Bob-ombs light up, chase Mario and explode (jump on them)"), true);
		optionBool("ice", TM("Ice ground in a level marked Icy ground is slippery"), true);
		optionBool("level_hazards", TM("Lifts, fish, fire jets, falling bridges and Bowser where a level puts them"), true);
		optionBool("brick_blocks", TM("Brick blocks break easily from below, give their coins, Mario climbs onto them"), true);
		optionBool("teleports", TM("Teleports where a level names invisible coins Teleport 1 and its exit"), true);
		optionBool("enemies_once", TM("Beaten gingerbread men and bauble Bob-ombs stay gone till the level loads"), true);

		// snow: the stage's markers looked for again, its prints and puffs gone with it
		on(SMS_EV_STAGE_LOADED, [this](SmsEvent&) {
			markerLooks = 0, snowyGround = snowfall = icyGround = false;
			chimneys.clear(), chimneyLooks = 0;
			skate = Skate();
			prints.clear(), puffs.clear(), lastValid = false;
		});
		if (SMS_API_HAS(&api(), models)) {
			makeSnow();
			on<SmsEvTick>(SMS_EV_TICK, [this](SmsEvTick& t) { snow(t.dt > 0 ? t.dt : 1.0f / 60); });
		}
		// a stage left by its own way out (a stage exit): Mario starts beside the exit back to it
		// hockey: B shoots (kept from the game: no FLUDD's, nor anything else of his, while there's a rink)
		on<SmsEvPadRead>(SMS_EV_PAD_READ, [this](SmsEvPadRead& r) {
			if (r.pads && wardNear >= 0) { // (in front of a wardrobe: B changes the suit)
				const bool b = (r.pads[0].buttons & SMS_PAD_B) != 0;
				if (b && !wardHeldB)
					wardPress = true;
				wardHeldB = b;
				r.pads[0].buttons &= (uint16_t)~SMS_PAD_B;
				return;
			}
			wardHeldB = false;
			if (!r.pads || !hockeyHere || hkState != 1) // (only while a game is on: B talks before it)
				return;
			const uint16_t bt = r.pads[0].buttons;
			const bool b = (bt & SMS_PAD_B) != 0;
			if (b && !hkHeldB)
				hkPressB = true;
			hkHeldB = b, hkBtnX = b, hkBtnA = (bt & SMS_PAD_A) != 0; // (hkBtnX: the shot's button, B again: Allebale)
			const bool x = (bt & SMS_PAD_X) != 0;
			if (x && !hkHeldX)
				hkPressTackle = true;
			hkHeldX = x;
			r.pads[0].buttons &= (uint16_t)~(SMS_PAD_B | SMS_PAD_A | SMS_PAD_X); // (B shoots, A the speed boost, X tackles: no jumping in a game)
		});
		on<SmsEvStage>(SMS_EV_STAGE_LEAVING, [this](SmsEvStage&) { // FLUDD back on his back for the next stage
			if (hkFluddOff)
				hkFludd(1);
			hkFluddOff = false;
		});
		on<SmsEvStage>(SMS_EV_STAGE_LEAVING, [this](SmsEvStage& st) {
			SmsGameState g;
			memset(&g, 0, sizeof g);
			g.size = sizeof g;
			game().state(&g);
			const bool wayOut = st.reason == SMS_LEAVE_WAY_OUT;
			leftArea    = wayOut ? g.area : -1;
			leftEpisode = wayOut ? g.episode : -1;
		});
		on<SmsEvPlayerSpawn>(SMS_EV_PLAYER_SPAWN, [this](SmsEvPlayerSpawn& sp) {
			if (config().get_int(handle(), "exit_return", 1))
				spawnBesideExit(sp);
			else
				leftArea = leftEpisode = -1;
		});
		// a switch door's checkpoint: kept through a life lost in its stage, gone any other way out
		on<SmsEvStage>(SMS_EV_STAGE_LEAVING, [this](SmsEvStage& st) {
			cpBack = cpSet && st.reason == SMS_LEAVE_LIFE_LOST;
			if (!cpBack)
				cpSet = false, cpOpen = 0;
		});
		on<SmsEvPlayerSpawn>(SMS_EV_PLAYER_SPAWN, [this](SmsEvPlayerSpawn& sp) {
			if (!cpSet || !cpBack)
				return;
			cpBack = false;
			SmsGameState g;
			memset(&g, 0, sizeof g);
			g.size = sizeof g;
			game().state(&g);
			if (g.area != cpArea || g.episode != cpEpisode) {
				cpSet = false, cpOpen = 0;
				return;
			}
			sp.position.x = cpAt.x, sp.position.y = cpAt.y, sp.position.z = cpAt.z;
			sp.yaw = cpYaw, sp.has_position = 1;
			info("back at the checkpoint");
		});
		// api->parts: right after `models` in Chase's port with it (the snowman-enemy branch), after
		// reflections and grass in Remastered: found by its magic in the pointers after `models`
		if (SMS_API_HAS(&api(), models)) {
			const size_t at = offsetof(SmsApi, models) + sizeof(void*);
			for (int k = 0; k < 3 && !parts; k++) {
				const size_t off = at + k * sizeof(void*);
				if (api().size < off + sizeof(void*))
					break;
				const SmsPartsApi* t = *(const SmsPartsApi* const*)((const char*)&api() + off);
				if (t && t->magic == SMS_PARTS_MAGIC)
					parts = t;
			}
		}
		// api->bodies (Allebale's game): the floating ice floes; also found by its magic after `models`
		if (SMS_API_HAS(&api(), models)) {
			const size_t at = offsetof(SmsApi, models) + sizeof(void*);
			for (int k = 0; k < 6 && !bodies; k++) {
				const size_t off = at + k * sizeof(void*);
				if (api().size < off + sizeof(void*))
					break;
				const SmsBodiesApi* t = *(const SmsBodiesApi* const*)((const char*)&api() + off);
				if (t && t->magic == SMS_BODIES_MAGIC && t->size >= sizeof(SmsBodiesApi))
					bodies = t;
			}
			if (!bodies)
				info("this game has no api->bodies: no floating ice floes");
		}
		if (!parts || !SMS_API_HAS(&api(), models) || !SMS_API_HAS(&api(), actor)) {
			warn("this game has no api->parts: no hats, clothes or snowmen");
			return 0;
		}
		antlers = make(rudolphAntlers);
		nose    = make(rudolphNose);
		noseSnow = make(rudolphNoseSnow);
		sHat     = make(santaHatMario);
		sBelt    = make(santaBelt);
		sCuffR   = make(santaCuffR);
		sCuffL   = make(santaCuffL);
		sLegR    = make(santaLegCuffR);
		sLegL    = make(santaLegCuffL);
		sBeard   = make(santaBeard);
		sTache   = make(santaMoustache);
		sMouth   = make(marioMouth);
		ball     = make(snowball);
		eHat     = make(elfHatMario);
		eEars    = make(elfEars);
		fluddDeco = make(fluddRibbon);
		hat     = make(santaHat);
		head    = make(snowmanHead);
		gBody   = make(gingerBody);
		{
			Detailed fine;
			Mesh a0, a1, l0, l1;
			gingerArm(a0, -1), gingerArm(a1, 1), gingerLeg(l0, -1), gingerLeg(l1, 1);
			gArm[0] = makeSmooth(a0), gArm[1] = makeSmooth(a1), gLeg[0] = makeSmooth(l0), gLeg[1] = makeSmooth(l1);
		}
		nBody = make(gnomeBody);
		{
			Detailed fine;
			Mesh a0, a1, l0, l1;
			gnomeArm(a0, -1), gnomeArm(a1, 1), gnomeLeg(l0, -1), gnomeLeg(l1, 1);
			nArm[0] = makeSmooth(a0), nArm[1] = makeSmooth(a1), nLeg[0] = makeSmooth(l0), nLeg[1] = makeSmooth(l1);
		}
		buttons = make(snowmanButtons); // (the snowmen's first: the game keeps 64 models for all mods together)
		arms    = make(snowmanArms);
		{
			// bauble Bob-ombs: one model a look (body, pattern, cap and loop, eyes together, so one drawing each),
			// a white one for its flash, its foot, key and a bit of glass
			static const Rgb kA[4] = {kBaubleGold, kSilver, {255, 255, 255}, {200, 30, 40}};
			static const Rgb kB[4] = {{255, 255, 255}, kBaubleGold, kSilver, kBaubleGold};
			for (int k = 0; k < 8; k++) {
				Mesh lm;
				lm.sphere(v(0, 0, 0), 1.0f, kBaubleBody[k], 16, 12);
				baublePattern(lm, k % 5, kA[(k * 3) % 4], kB[(k * 3) % 4]);
				baubleCap(lm);
				bombFace(lm);
				bombLook[k] = makeSmooth(lm);
				Mesh pm;
				bombPiece(pm, kBaubleBody[k]);
				bombPieces[k] = api().models->create(handle(), &pm.corners[0], (int)pm.corners.size());
				}
			Mesh wm, ft, ky;
			wm.sphere(v(0, 0, 0), 1.02f, kBaubleBody[8], 16, 12);
			baubleCap(wm);
			bombFoot(ft), bombKey(ky);
			bombFlash = makeSmooth(wm), bombFootMesh = makeSmooth(ft), bombKeyMesh = makeSmooth(ky);
			if (!bombLook[7] || !bombKeyMesh)
				warn("too few models left for the bauble Bob-ombs (the game keeps 64 for all mods)");
		}

		// talking to Santa: his lines in the game's own balloon, the next one each message
		on<SmsEvTalk>(SMS_EV_TALK, [this](SmsEvTalk& e) {
			const char* was = e.text;
			talk(e);
			if (e.text != was && e.text == kTalkDots) // (a language whose letters the balloon lacks: talkHud)
				talkLine = talkNext;
			else if (e.what != SMS_TALK_START)
				talkLine.clear();
		});
		// a level's Yoshi egg named "Unlocked..." is there on any save file (the game asks for Yoshi's Shine first);
		// nothing is saved: only while in that level
		on<SmsEvYoshiEgg>(SMS_EV_YOSHI_EGG, [this](SmsEvYoshiEgg& e) {
			const char* n = e.kind == SMS_EGG_STAGE && e.object && game().object_name ? game().object_name(e.object) : nullptr;
			if (n && !strncmp(n, "Unlocked", 8) && !e.present)
				e.present = 1, info("Yoshi's egg there for this level (%s)", n);
		});
		// the stage's own music left out while the Christmas music plays (its first, the stage's; again later)
		// sliding on snow: the game's stop turned down while the slide goes on (snowSlide)
		on<SmsEvPlayerStatus>(SMS_EV_PLAYER_STATUS, [this](SmsEvPlayerStatus& e) -> int {
			return slide.on && e.from == kCatch && e.to == kCatchLost ? SMS_CANCEL : SMS_CONTINUE;
		});
		on<SmsEvMusic>(SMS_EV_MUSIC, [this](SmsEvMusic& e) -> int {
			if (!e.start)
				return SMS_CONTINUE;
			if (!christmasLevel)
				christmasLevel = christmasMarkers();
			if (e.id == 0x8001000A && (christmasLevel || musicOn || !zones.empty()) && shineFanfare()) // MSD_BGM_GET_SHINE
				return SMS_CANCEL;
			zonesLook();
			if (christmasLevel && !musicOn && zones.empty())
				musicStart();
			if (!musicOn && !zones.empty() && !stageMusic) // (a level with music boxes: its own never plays)
				stageMusic = e.id;
			if (!musicOn && !(zones.size() && e.id == stageMusic))
				return SMS_CONTINUE;
			if (!stageMusic)
				stageMusic = e.id;
			return e.id == stageMusic ? SMS_CANCEL : SMS_CONTINUE;
		});
		// riding the snowmobile: the Blooper's water sounds left out (MSD_SE_MA_SURF_*), the snowmobile's own instead
		on<SmsEvSound>(SMS_EV_SOUND, [this](SmsEvSound& e) -> int {
			if (!sledRiding)
				return SMS_CONTINUE;
			for (uint32_t id : {e.id, e.id + 8}) {
				if (id == 0x0828 || id == 0x0829) // SURF_JUMP (landing), SURF_GND_ON_WATER
					return sledCrunch(), SMS_CANCEL;
				if (id == 0x0826 || id == 0x0027 || id == 0x117D || id == 0x117E || id == 0x117F) // SURF_START_ACCEL (its own rev instead), _TAME, _WATER, _AIR, _SLIP
					return SMS_CANCEL;
			}
			return SMS_CONTINUE;
		});
		on(SMS_EV_STAGE_LEAVING, [this](SmsEvent&) { musicStop(), fanfareT = 0, christmasLevel = false, stageMusic = 0, zones.clear(), zoneLooks = 0, zoneTrack.clear(); });
		on<SmsEvShineSetup>(SMS_EV_SHINE_SETUP, [this](SmsEvShineSetup& e) {
			const bool now = inPlay(); // (made while playing: one more of this stage's)
			if (shinesStageLive && !now) // the first of a new stage's
				shinesSeen.clear(), shinesStageLive = false;
			shineSetups += now ? 0 : 1;
			if (e.object && shinesSeen.size() < 256) {
				ShineSeen sh = {e.object, e.collected != 0, false};
				shinesSeen.push_back(sh);
			}
		});
		// The 8 red coins' Shine (a level has no stage script to bring it): a Shine named "Red coin Shine" (kept out of
		// reach) comes to "Red coin Shine spot" when the stage has one, or just over Mario, as the eighth is taken
		on<SmsEvItem>(SMS_EV_ITEM_COLLECTED, [this](SmsEvItem& e) {
			// counted by the game's own red coin count (flag 0x60000, raised before this): a save state loaded
			// between red coins put a count of the mod's own past eight, and the Shine never came (Allebale)
			if (e.kind != SMS_ITEM_RED_COIN || !game().find_object || !game().object_set_position || !game().flag_get)
				return;
			if (game().flag_get(0x60000) < 8) {
				redCoinsGot = 0; // (brought before a save state from before then was loaded: again at the eighth)
				return;
			}
			if (redCoinsGot)
				return;
			SmsObject sh = game().find_object("Red coin Shine");
			if (!sh) {
				info("the 8 red coins: no Shine named Red coin Shine here");
				return;
			}
			redCoinsGot = 1;
			SmsVec3 at = e.position;
			at.y += 250;
			SmsObject spot = game().find_object("Red coin Shine spot");
			if (spot && game().object_position)
				game().object_position(spot, &at);
			game().object_set_position(sh, &at);
			info("the 8 red coins: their Shine brought out");
		});
		on<SmsEvItemSetup>(SMS_EV_ITEM_SETUP, [this](SmsEvItemSetup& e) {
			if (!teleportMod() && !inPlay()) // (left to the Teleport Markers mod when it's loaded)
				teleports.coin(&api(), e.object, e.position);
			// one made while playing (Brutal Mario's more enemies bring coins of their own) is one more of this stage's:
			// taken for a new stage's first, the next stage's were added to a list with this one's in it, gone, and
			// hiding their models crashed the game
			const bool now = inPlay();
			if (coinsStageLive && !now) // the first of a new stage's: the last one's are gone
				coinsSeen.clear(), coinsStageLive = false;
			coinSetups += now ? 0 : 1;
			if (e.kind >= SMS_ITEM_COIN && e.kind <= SMS_ITEM_BLUE_COIN && coinsSeen.size() < 4096) {
				CoinSeen c = {e.object, e.kind == SMS_ITEM_COIN ? 0 : e.kind == SMS_ITEM_RED_COIN ? 1 : 2, false, -1, false};
				coinsSeen.push_back(c);
			}
		});
		on<SmsEvItem>(SMS_EV_ITEM_COLLECTED, [this](SmsEvItem& e) {
			for (size_t i = 0; i < coinsSeen.size(); i++)
				if (coinsSeen[i].o == e.item)
					coinsSeen[i].taken = true;
		});
		on(SMS_EV_STAGE_LOADED, [this](SmsEvent&) { teleports.stageLoaded(), npcView.stageLoaded(); });
		on<SmsEvTick>(SMS_EV_TICK, [this](SmsEvTick&) {
			if (teleportMod() || !setting("teleports", 1))
				return;
			SmsPlayer p = SmsPlayer();
			p.size = sizeof p;
			if (api().player && api().player->get && api().player->get(&p) && teleports.tick(&api(), p))
				sound(0x3867, v(p.position.x, p.position.y, p.position.z));
		});
		on(SMS_EV_STAGE_LOADED, [this](SmsEvent&) { weapons.clear(); dropBodies(); bowsers.clear(), fireballs.clear(), bowserClock = -1, bricks.clear(), brickLook = -10, climbT = -1; coinsStageLive = true, shinesStageLive = true, staleAfterLoad(), christmasLevel = christmasMarkers(), christmasLevel ? musicStart() : musicStop(), epLooked = false, santaHere = false, santaObj = 0, santaLooks = 0, santaLookedAt = -10, deer.clear(), deerLooks = 0, elves.clear(), elfLooks = 0, sleighs.clear(), sleighLooks = 0, gnomeLooks = 0, gnomeStage = false, wrapped.clear(), tintedBoxes.clear(), wrapWait = 0, coinModelHidden[0] = coinModelHidden[1] = coinModelHidden[2] = false; dressed.clear(), snowy.clear(), bare.clear(), wasUnder.clear(), bombs.clear(), baubleLooks = 0, bombClock = -1, floes.clear(), floeLooks = 0, floeClock = -1, fires.clear(), fireLooks = 0, firesLoose = false, gingers.clear(), gnomeSnow.clear(), gingerLooks = 0, gates.clear(), raceLooks = 0, raceState = 0, nextGate = 0, raceMsg = 0, shineBring = 0, sledObj = 0, raceShine = 0, sledHidden = false, sledRiding = false, trolls.clear(), trollLooks = 0, trollClock = -1, toys.clear(), bits.clear(), corks.clear(), toyLooks = 0, toyClock = -1, belts.clear(), dropSlats(), beltLooks = 0, beltClock = -1, julmusts.clear(), julmustLooks = 0, icicles.clear(), icicleLooks = 0, hockeyHere = false, hockeyLooks = 0, hkState = 0, hkMsgT = 0, hp.clear(), marks.clear(), freezing = false, freezingLooks = 0, machines.clear(), items.clear(), factoryLooks = 0, factoryClock = -1, puddles.clear(), gingerCoins.clear(), nextCoin = 0, lifts.clear(), fishes.clear(), jets.clear(), bridges.clear(), hazardLooks = 0, zones.clear(), zoneLooks = 0, zoneTrack.clear(), plainCoinLooks = 0, plainCoins = false, retroLooks = 0, retroHere = false, noFluddLooks = 0, lavaLooks = 0, lavaBurns = false, doors.clear(), doorLooks = 0, lkPath.clear(), lkLen.clear(), lkLooks = 0, lkState = 0, spinies.clear(), lkBottles.clear(), lkClock = -1, lkShine = 0, lkShineBring = 0, lkMsgT = 0, lkGround = 0, spinyRest = 0, photoLooks = 0, photoHere = false, retroMarioLooks = 0, retroMario = false, horizonLooks = 0, horizonHere = false, redCoinsGot = 0, dropTrack(), trainLooks = 0, trainClock = -1, kpLooks = 0, kpHere = false, kpState = 0, kpGoHome = false, krHits = 0, krMelt = 0, kpShineBring = 0, stompR = -1, kpMsgT = 0, goatRear = 0, goatHeadDown = 0, goatSpeed = 0, goatPaw = 0, krAir = 0, krDownT = 0, krVel = v(0, 0, 0), kpClock = -1, wardLooks = 0, wardNear = -1, wardrobePicked = false, wardMsgT = 0, wardClock = -1, fluddWaiting = false, talkLine.clear(), hkSaidT = raceSaidT = lkSaidT = kpSaidT = wardSaidT = 0; }); // the tints (and what was hidden) went with the old stage
		on(SMS_EV_TICK, [this](SmsEvent&) { tick(); });
		on(SMS_EV_DRAW, [this](SmsEvent&) { pickLanguage(), letterSet() ? (void)lettersFor(letterSet()) : (void)0, raceHud(), hockeyHud(), lakituHud(), krampusHud(), wardrobeHud(), introHud(), talkHud(), fluddTick(); });
		on<SmsEvWaterEmit>(SMS_EV_WATER_EMIT, [this](SmsEvWaterEmit& e) -> int { return onWaterEmit(e); });
		on<SmsEvWaterLand>(SMS_EV_WATER_LAND, [this](SmsEvWaterLand& e) -> int { return onWaterLand(e); });
		if (core().event_id) { // FLUDD Weapons' shots, bursts and goop on this mod's enemies (weapon_hits.h)
			weapons.api       = &api();
			weapons.mod       = handle();
			weapons.goopEvent = core().event_id("fludd-weapons.goop_at");
			on<WeaponHits::Shot>(core().event_id("fludd-weapons.shot"), [this](WeaponHits::Shot& e) { weapons.onShot(e, core().time()); });
			on<WeaponHits::Blast>(core().event_id("fludd-weapons.blast"), [this](WeaponHits::Blast& e) { weapons.onBlast(e, core().time()); });
		}
		info("loaded: Santa hats, winter clothes, snowmen, Rudolph, Santa Mario and Christmas FLUDD");
		return 0;
	}
};

} // namespace

SMS_MOD_CLASS(ChristmasAdditions)

#ifdef CA_EXPORT_EDITOR_MODELS
// The world editor's look of the gingerbread men and bauble Bob-ombs (mod/editor/*.obj, shown on their marker
// coins, in metres as OBJ files are): built by the same code the game draws them with, in their standing pose, as OBJ with vertex colours.
// Made by tools/editor-models.sh; the files ship in the mod, and the editor reads them from the mod's folder.
#include <cstdio>
namespace {
struct Obj {
	FILE* f;
	int n;
	// a piece's corners through a frame: columns x, y, z and the origin
	void add(const Mesh& m, const float t[3][4])
	{
		for (size_t i = 0; i < m.corners.size(); i++) {
			const SmsCorner& k = m.corners[i];
			const float x = t[0][0] * k.x + t[0][1] * k.y + t[0][2] * k.z + t[0][3];
			const float y = t[1][0] * k.x + t[1][1] * k.y + t[1][2] * k.z + t[1][3];
			const float z = t[2][0] * k.x + t[2][1] * k.y + t[2][2] * k.z + t[2][3];
			// in metres, as 3D models are (100 game units)
			fprintf(f, "v %.5f %.5f %.5f %.4f %.4f %.4f\n", x / 100, y / 100, z / 100, k.r / 255.0f, k.g / 255.0f, k.b / 255.0f);
		}
		for (size_t i = 0; i + 2 < m.corners.size(); i += 3)
			fprintf(f, "f %d %d %d\n", n + (int)i + 1, n + (int)i + 2, n + (int)i + 3);
		n += (int)m.corners.size();
	}
};
void frameAt(float t[3][4], V cx, V cy, V cz, V at)
{
	const V c[4] = {cx, cy, cz, at};
	for (int j = 0; j < 4; j++)
		t[0][j] = c[j].x, t[1][j] = c[j].y, t[2][j] = c[j].z;
}
} // namespace

int main(int argc, char** argv)
{
	const std::string dir = argc > 1 ? argv[1] : ".";
	if (argc > 2 && std::string(argv[2]) == "wardrobe") { // (the three wardrobes, for checking: not shipped)
		Obj o = {fopen((dir + "/wardrobe.obj").c_str(), "w"), 0};
		void (*kinds[3])(Mesh&) = {wardrobeWood, wardrobeIce, wardrobeRetro};
		for (int i = 0; i < 3; i++) {
			Mesh m;
			kinds[i](m);
			float t[3][4];
			toyFrame(t, v(i * 260.0f - 260, 0, 0), 0), o.add(m, t);
		}
		fclose(o.f);
		return 0;
	}
	{ // the cave troll (as he stands); with "troll": his poses too, for checking, not shipped
		const float pose[5][6] = {{0, 0, 0, 0, 0, 0}, {-0.18f, 0, 0, -0.5f, -2.5f, 0}, {0.40f, 0, 0, 0.4f, 0.45f, 0}, {0, 0.06f, 1, 0, 0, 0.4f}, {0, 0, 0, 0, 0, 0}}; // bend, roll, walk, arms, head
		const int n = argc > 2 && std::string(argv[2]) == "troll" ? 5 : 1;
		for (int q = 0; q < n; q++) {
			char name[32];
			snprintf(name, sizeof name, q ? "/troll-pose-%d.obj" : "/cave-troll.obj", q);
			Obj o = {fopen((dir + name).c_str(), "w"), 0};
			if (!o.f)
				return 1;
			fprintf(o.f, "# Christmas Additions: cave-troll.obj (made by tools/editor-models.sh)\n");
			void (*const kBuild[6])(Mesh&) = {trollBody, trollHead, trollLegL, trollLegR, trollArmL, trollArmR};
			float f[6][3][4], t[3][4];
			trollPose(f, v(0, 0, 0), 0, 0, pose[q][0], pose[q][1], pose[q][1], pose[q][2], pose[q][3], pose[q][4], pose[q][5], v(1, 1, 1));
			for (int k = 0; k < 6; k++) {
				Mesh a;
				kBuild[k](a), o.add(a, f[k]);
			}
			if (q == 4) {
				Mesh a;
				ChristmasAdditions::trollIceBlock(a), toyFrame(t, v(0, 0, 0), 0), o.add(a, t);
			}
			fclose(o.f);
		}
		if (n > 1)
			return 0;
	}
	if (argc > 2 && std::string(argv[2]) == "krampus") { // (episode 8's goat and Krampus in a few poses, for checking: not shipped)
		Obj o = {fopen((dir + "/krampus.obj").c_str(), "w"), 0};
		float t[3][4];
		Mesh body, head, leg;
		goatBody(body), goatHead(head), goatLeg(leg);
		toyFrame(t, v(0, 0, 0), 0), o.add(body, t);
		float h[3][4], hd[3][4];
		toyFrame(hd, v(0, 700, 400), 0, argc > 3 ? 0.5f : 0), toyFrame(t, v(0, 0, 0), 0), mul34(t, hd, h), o.add(head, h);
		const V hips[4] = {v(150, 440, 300), v(-150, 440, 300), v(150, 440, -300), v(-150, 440, -300)};
		for (int i = 0; i < 4; i++) {
			float l[3][4];
			toyFrame(l, hips[i], 0, i == 0 ? 0.5f : 0), o.add(leg, l);
		}
		void (*costume[])(Mesh&) = {krampusHorns, krampusCoat, krampusSkirt, krampusTongue, krampusSwitch, krampusTorch, krampusLegFur<-1, 0>, krampusLegFur<1, 0>,
		                            krampusLegFur<-1, 1>, krampusLegFur<1, 1>};
		const char* on[] = {"jnt_head", "jnt_chest", "jnt_waist", "jnt_head", "jnt_hand_R", "jnt_hand_L", "jnt_leg_R1", "jnt_leg_L1", "jnt_leg_R2", "jnt_leg_L2"};
		for (int pose = 0; pose < 7; pose++) {
			ShPose sp;
			krampusPose(pose, 1.3f, 1.2f, sp);
			float root[3][4], W[kShJointCount][3][4], S[kShJointCount][3][4];
			toyFrame(root, v(600 + pose * 180.0f, 0, 0), 0, pose == 5 ? -1.5f : 0);
			shadowFrames(root, sp, W, S);
			std::vector<SmsCorner> skin;
			shadowSkin(S, skin, 1.0f, 0, v(0, 0, 0));
			Mesh sm;
			sm.corners = skin;
			toyFrame(t, v(0, 0, 0), 0), o.add(sm, t);
			for (int k = 0; k < 10; k++) {
				Mesh c;
				costume[k](c);
				o.add(c, S[shJoint(on[k])]);
			}
		}
		fclose(o.f);
		return 0;
	}
	if (argc > 2 && std::string(argv[2]) == "retro") { // (the retro suit's pieces in their joints' frames, for checking: not shipped)
		Mesh a;
		retroCap(a);
		float t[3][4];
		toyFrame(t, v(0, 0, 0), 0);
		Obj o = {fopen((dir + "/retro_cap.obj").c_str(), "w"), 0};
		o.add(a, t);
		fclose(o.f);
		return 0;
	}
	if (argc > 2 && std::string(argv[2]) == "smoothlook") { // (flat and smooth shading side by side, for checking: not shipped)
		for (int sm = 0; sm < 2; sm++) {
			gMeshDetail = sm ? 1.5f : 1;
			Mesh a, b, c, d, e, f, g;
			gMeshDetail = 1;
			elfStanding(a, 0), elfHead(b, 0), santaBody(c), deerHead(d, false), gnomeBody(e), gingerBody(f), deerBody(g);
			Mesh* all[] = {&a, &b, &c, &d, &e, &f, &g};
			if (sm)
				for (Mesh* m : all)
					m->smooth();
			Obj o = {fopen((dir + (sm ? "/look_smooth.obj" : "/look_flat.obj")).c_str(), "w"), 0};
			float t[3][4];
			toyFrame(t, v(0, 0, 0), 0), o.add(a, t), o.add(b, t);
			toyFrame(t, v(300, 0, 0), 0, 0, v(0, 0, 0), 0, v(0.45f, 0.45f, 0.45f)), o.add(c, t);
			toyFrame(t, v(600, 50, 0), 0, 0, v(0, 0, 0), 0, v(0.6f, 0.6f, 0.6f)), o.add(d, t);
			toyFrame(t, v(800, 0, 0), 0, 0, v(0, 0, 0), 0, v(1.4f, 1.4f, 1.4f)), o.add(e, t);
			toyFrame(t, v(1000, 0, 0), 0), o.add(f, t);
			toyFrame(t, v(1300, 0, 0), 0, 0, v(0, 0, 0), 0, v(0.4f, 0.4f, 0.4f)), o.add(g, t);
			fclose(o.f);
		}
		return 0;
	}
	if (argc > 2 && std::string(argv[2]) == "sled") { // (a look at Santa's sled, running, for checking it: not shipped)
		Mesh mm[8];
		sleighMini(mm[0]), deerBodyBare(mm[1]), deerLegFront(mm[2]), deerLegHind(mm[3]), deerNeck(mm[4]), deerHead(mm[5], false), deerTail(mm[6]), harnessStrap(mm[7]);
		for (int run = 0; run < 2; run++) {
			Obj o = {fopen((dir + (run ? "/sled_run.obj" : "/sled_stand.obj")).c_str(), "w"), 0};
			sledPose(v(0, 0, 0), 0, run != 0, 1.3f, [&](int k, float m[3][4]) { o.add(mm[k], m); });
			fclose(o.f);
		}
		for (int lit = 0; lit < 2; lit++) { // and a gate, unlit and lit
			Mesh pole, band;
			raceGatePole(pole), lit ? raceBannerLit(band) : raceBanner(band);
			Obj o = {fopen((dir + (lit ? "/gate_lit.obj" : "/gate.obj")).c_str(), "w"), 0};
			float f[3][4];
			toyFrame(f, v(450, 0, 0), 0), o.add(pole, f);
			toyFrame(f, v(-450, 0, 0), 0), o.add(pole, f);
			toyFrame(f, v(0, 0, 0), 0), o.add(band, f);
			fclose(o.f);
		}
		return 0;
	}
	{ // a gingerbread man standing, x his right, y up, z forward; a cookie's thickness (0.62) front to back
		Obj o = {fopen((dir + "/gingerbread.obj").c_str(), "w"), 0};
		if (!o.f)
			return 1;
		fprintf(o.f, "# Christmas Additions: a gingerbread man (made by tools/editor-models.sh)\n");
		const V X = v(1, 0, 0), Y = v(0, 1, 0), Z = v(0, 0, 0.62f);
		float t[3][4];
		Mesh body, arm[2], leg[2];
		gingerBody(body);
		frameAt(t, X, Y, Z, v(0, 0, 0)), o.add(body, t);
		for (int s = 0; s < 2; s++) {
			const float sgn = s ? 1.0f : -1.0f;
			gingerLeg(leg[s], s ? 1 : -1), gingerArm(arm[s], s ? 1 : -1);
			frameAt(t, X, Y, Z, v(kHipX * sgn, kHipY, 0)), o.add(leg[s], t);
			frameAt(t, X, Y, Z, v(kShoulderX * sgn, kShoulderY, 0)), o.add(arm[s], t);
		}
		fclose(o.f);
	}
	{ // Santa standing, his arms a little out (x his right, y up, z forward)
		Obj o = {fopen((dir + "/santa.obj").c_str(), "w"), 0};
		if (!o.f)
			return 1;
		fprintf(o.f, "# Christmas Additions: Santa (made by tools/editor-models.sh)\n");
		float t[3][4];
		Mesh body, arm[2];
		santaBody(body);
		frameAt(t, v(1, 0, 0), v(0, 1, 0), v(0, 0, 1), v(0, 0, 0)), o.add(body, t);
		for (int s = 0; s < 2; s++) {
			const float sgn = s ? 1.0f : -1.0f, c = cosf(0.12f), sn = sinf(sgn * 0.12f);
			santaArm(arm[s], s ? 1 : -1);
			frameAt(t, v(c, sn, 0), v(-sn, c, 0), v(0, 0, 1), v(kSantaShoulderX * sgn, kSantaShoulderY, 0)), o.add(arm[s], t);
		}
		fclose(o.f);
	}
	{ // a gnome standing, as the gingerbread man (x his right, y up, z forward), round
		Obj o = {fopen((dir + "/gnome.obj").c_str(), "w"), 0};
		if (!o.f)
			return 1;
		fprintf(o.f, "# Christmas Additions: a gnome (made by tools/editor-models.sh)\n");
		const V X = v(kGnomeScale, 0, 0), Y = v(0, kGnomeScale, 0), Z = v(0, 0, kGnomeScale);
		float t[3][4];
		Mesh body, arm[2], leg[2];
		gnomeBody(body);
		frameAt(t, X, Y, Z, v(0, 0, 0)), o.add(body, t);
		for (int s = 0; s < 2; s++) {
			const float sgn = s ? 1.0f : -1.0f;
			gnomeLeg(leg[s], s ? 1 : -1), gnomeArm(arm[s], s ? 1 : -1);
			frameAt(t, X, Y, Z, mul(v(kHipX * sgn, kHipY, 0), kGnomeScale)), o.add(leg[s], t);
			frameAt(t, X, Y, Z, mul(v(kShoulderX * sgn, kShoulderY, 0), kGnomeScale)), o.add(arm[s], t);
		}
		fclose(o.f);
	}
	{ // a bauble Bob-omb (its first look, red) on its feet: its own frame x up, y forward, z to its right
		Obj o = {fopen((dir + "/bauble.obj").c_str(), "w"), 0};
		if (!o.f)
			return 1;
		fprintf(o.f, "# Christmas Additions: a bauble Bob-omb (made by tools/editor-models.sh)\n");
		const float R = 46, footY = 14; // kBombR, kBombFootY
		float t[3][4];
		const Rgb kA = kBaubleGold, kB = {255, 255, 255};
		Mesh look, key, foot;
		look.sphere(v(0, 0, 0), 1.0f, kBaubleBody[0], 16, 12);
		baublePattern(look, 0, kA, kB);
		baubleCap(look);
		bombFace(look);
		bombKey(key), bombFoot(foot);
		const V mid = v(0, footY + R, 0);
		frameAt(t, v(0, R, 0), v(0, 0, R), v(R, 0, 0), mid), o.add(look, t), o.add(key, t);
		for (int s = -1; s <= 1; s += 2)
			frameAt(t, v(0, R, 0), v(0, 0, R), v(R, 0, 0), v(0.42f * R * s, 0.16f * R, 0)), o.add(foot, t);
		fclose(o.f);
	}
	{ // the elves (green), standing and sitting (the seat at kElfSeat), and a reindeer, and the sleighs
		const char* const kFiles[5] = {"elf.obj", "elf-sitting.obj", "reindeer.obj", "sleigh.obj", "sleigh-tipped.obj"};
		const char* const kWhat[5] = {"an elf", "an elf sitting", "a reindeer", "Santa's sleigh", "Santa's sleigh tipped over"};
		for (int k = 0; k < 5; k++) {
			Obj o = {fopen((dir + "/" + kFiles[k]).c_str(), "w"), 0};
			if (!o.f)
				return 1;
			fprintf(o.f, "# Christmas Additions: %s (made by tools/editor-models.sh)\n", kWhat[k]);
			float t[3][4];
			Mesh a, b, c, d;
			if (k < 2) {
				k ? elfSitting(a, 1) : elfStanding(a, 1);
				elfHead(b, 1);
				frameAt(t, v(1, 0, 0), v(0, 1, 0), v(0, 0, 1), v(0, 0, 0)), o.add(a, t);
				frameAt(t, v(1, 0, 0), v(0, 1, 0), v(0, 0, 1), v(0, k ? kElfSitNeckY : kElfNeckY, 0)), o.add(b, t);
			}
			else if (k == 2) {
				deerBody(a), deerNeck(b), deerHead(c, false), deerTail(d);
				frameAt(t, v(1, 0, 0), v(0, 1, 0), v(0, 0, 1), v(0, 0, 0)), o.add(a, t);
				frameAt(t, v(1, 0, 0), v(0, 1, 0), v(0, 0, 1), v(0, kDeerShoulderY, kDeerShoulderZ)), o.add(b, t);
				frameAt(t, v(1, 0, 0), v(0, 1, 0), v(0, 0, 1), v(0, kDeerShoulderY + kDeerNeckY, kDeerShoulderZ + kDeerNeckZ)), o.add(c, t);
				frameAt(t, v(1, 0, 0), v(0, 1, 0), v(0, 0, 1), v(0, kDeerTailY, kDeerTailZ)), o.add(d, t);
			}
			else {
				k == 3 ? sleighUpright(a) : sleighTipped(a);
				frameAt(t, v(1, 0, 0), v(0, 1, 0), v(0, 0, 1), v(0, 0, 0)), o.add(a, t);
			}
			fclose(o.f);
		}
	}
	{ // the workshop's toys, and its factory's machines (as each stands at rest)
		const char* const kFiles[14] = {"toy-soldier.obj", "rocking-horse.obj", "jack.obj", "saw.obj", "press.obj", "hammer.obj", "sprayer.obj", "assembly.obj", "magic-tree.obj", "plastic-pool.obj", "julmust.obj", "icicle.obj", "candy-machine.obj", "gnome-assembly.obj"};
		for (int k = 0; k < 14; k++) {
			Obj o = {fopen((dir + "/" + kFiles[k]).c_str(), "w"), 0};
			if (!o.f)
				return 1;
			fprintf(o.f, "# Christmas Additions: %s (made by tools/editor-models.sh)\n", kFiles[k]);
			float t[3][4];
			std::vector<std::pair<void (*)(Mesh&), V> > parts; // a piece and where its origin goes
			void (*const soldier[7])(Mesh&) = {soldierLegL, soldierLegR, soldierBody, soldierArmL, soldierArmR, soldierHead, soldierHat};
			if (k == 0)
				for (int j = 0; j < 7; j++)
					parts.push_back(std::make_pair(soldier[j], v(0, 0, 0)));
			else if (k == 1)
				parts.push_back(std::make_pair(rockingHorse, v(0, 0, 0)));
			else if (k == 2)
				parts.push_back(std::make_pair(jackBox, v(0, 0, 0))), parts.push_back(std::make_pair(jackSpring, v(0, 120, 0))), parts.push_back(std::make_pair(jackHead, v(0, 220, 0)));
			else if (k == 3)
				parts.push_back(std::make_pair(sawHousing, v(0, 0, 0))), parts.push_back(std::make_pair(sawBlade, v(-390, 520, 0))), parts.push_back(std::make_pair(sawBlade, v(0, 520, 0))), parts.push_back(std::make_pair(sawBlade, v(390, 520, 0)));
			else if (k == 4)
				parts.push_back(std::make_pair(pressFrame, v(0, 0, 0))), parts.push_back(std::make_pair(pressHead, v(0, 650, 0)));
			else if (k == 5)
				parts.push_back(std::make_pair(hammerGantry, v(0, 0, 0))), parts.push_back(std::make_pair(hammerSwing, v(0, 1050, 0)));
			else if (k == 6)
				parts.push_back(std::make_pair(sprayerPost, v(0, 0, 0)));
			else if (k == 7)
				for (int sd = -1; sd <= 1; sd += 2) // (their heads too: Allebale saw them headless in the editor)
					parts.push_back(std::make_pair(workBench, v(sd * 1000.0f, 0, sd * 260.0f))), parts.push_back(std::make_pair(sd < 0 ? elfWorker<0> : elfWorker<1>, v(sd * 770.0f, 0, sd * 260.0f))),
					    parts.push_back(std::make_pair(sd < 0 ? elfWorkerHead<0> : elfWorkerHead<1>, v(sd * 770.0f, kElfNeckY, sd * 260.0f)));
			else if (k == 8)
				parts.push_back(std::make_pair(magicTrunk, v(0, 0, 0))), parts.push_back(std::make_pair(magicCrown, v(0, 0, 0)));
			else if (k == 9)
				parts.push_back(std::make_pair(poolRim, v(0, 0, 0))), parts.push_back(std::make_pair(poolSurface<0>, v(0, 96, 0)));
			else if (k == 10)
				parts.push_back(std::make_pair(julmustBottle, v(0, 15, 0)));
			else if (k == 11)
				parts.push_back(std::make_pair(icicleMesh, v(0, 0, 0)));
			else if (k == 13)
				for (int sd = -1; sd <= 1; sd += 2)
					parts.push_back(std::make_pair(workBench, v(sd * 1000.0f, 0, sd * 260.0f))), parts.push_back(std::make_pair(gnomeWorker, v(sd * 770.0f, 0, sd * 260.0f)));
			else {
				parts.push_back(std::make_pair(candyCabinet, v(0, 0, 0))), parts.push_back(std::make_pair(candyWheel, v(450, 600, 0)));
				for (int j = 0; j < 8; j++)
					parts.push_back(std::make_pair(j % 4 == 0 ? candyBall<0> : j % 4 == 1 ? candyBall<1> : j % 4 == 2 ? candyBall<2> : candyBall<3>, v(160 * cosf(j * 0.8f), 1120 + (j % 3) * 50, 160 * sinf(j * 0.8f))));
			}
			for (size_t j = 0; j < parts.size(); j++) {
				Mesh a;
				parts[j].first(a);
				// the assembly's elves face the belt (their own z turned to the middle)
				const float turn = (k == 7 && j % 3) || (k == 13 && (j % 2)) ? (parts[j].second.x < 0 ? kPi / 2 : -kPi / 2) : 0;
				toyFrame(t, parts[j].second, turn), o.add(a, t);
			}
			fclose(o.f);
		}
	}
	if (argc > 3) { // a look at the magic tree's round and the sweets (not shipped): tree-<tt>.obj, candy-items.obj
		const std::string d = argv[3];
		void (*const look[12])(Mesh&) = {treeStump, magicTrunk, crownTier<0>, crownTier<1>, crownTier<2>, crownStar, elfWorker<0>, elfWorker<1>, elfWorkerHead<0>, elfWorkerHead<1>, magicAxe, woodChip};
		const float when[] = {1.3f, 2.9f, 3.5f, 4.8f, 7.3f, 7.6f, 9.8f, 10.7f, 11.2f, 13.0f};
		for (float tt : when) {
			char name[64];
			snprintf(name, sizeof name, "/tree-%05.2f.obj", tt);
			Obj o = {fopen((d + name).c_str(), "w"), 0};
			ChristmasAdditions::Machine mc;
			mc.at = v(0, 0, 0), mc.yaw = 0, mc.phase = 0;
			ChristmasAdditions::treeLook(mc, tt, 0, [&](int k, const float (*fm)[4]) { Mesh a; look[k](a); o.add(a, fm); });
			fclose(o.f);
		}
		{
			Obj e = {fopen((d + "/evil.obj").c_str(), "w"), 0};
			float t[3][4];
			void (*const soldier[7])(Mesh&) = {soldierLegL, soldierLegR, soldierBody, soldierArmL, soldierArmR, soldierHead, soldierHat};
			gMeshEvil = true;
			for (int k = 0; k < 7; k++) {
				Mesh a;
				soldier[k](a);
				if (k == 5)
					gMeshEvil = false, evilSoldierFace(a), gMeshEvil = true;
				toyFrame(t, v(0, 0, 0), 0), e.add(a, t);
			}
			Mesh h, jb, jh, gw;
			rockingHorse(h), jackBox(jb), jackHead(jh);
			gMeshEvil = false, evilHorseFace(h), evilJackFace(jh), gnomeWorker(gw);
			toyFrame(t, v(300, 0, 0), 0), e.add(h, t);
			toyFrame(t, v(600, 0, 0), 0), e.add(jb, t);
			toyFrame(t, v(600, 220, 0), 0), e.add(jh, t);
			toyFrame(t, v(-250, 0, 0), 0), e.add(gw, t);
			fclose(e.f);
		}
		Obj o = {fopen((d + "/candy-items.obj").c_str(), "w"), 0};
		void (*const c[4])(Mesh&) = {candyItem<0>, candyItem<1>, candyItem<2>, candyItem<3>};
		for (int k = 0; k < 4; k++) {
			Mesh a;
			c[k](a);
			float t[3][4];
			toyFrame(t, v(k * 450.0f, 0, 0), 0), o.add(a, t);
		}
		{
			Mesh a;
			candyChute(a);
			float t[3][4];
			toyFrame(t, v(0, 960, 440), 0.3f, 1.2f, v(0, 0, 0), 0, v(1, 900, 1)), o.add(a, t);
			Mesh b;
			candyCabinet(b);
			toyFrame(t, v(0, 0, 0), 0), o.add(b, t);
		}
		fclose(o.f);
	}
	if (argc > 2) { // a look at the presents (not shipped): present0..2.obj and present0..2.rgba
		{ // and the julmust bottle
			Obj o = {fopen((std::string(argv[2]) + "/julmust.obj").c_str(), "w"), 0};
			Mesh m;
			julmustBottle(m);
			float t[3][4];
			frameAt(t, v(1, 0, 0), v(0, 1, 0), v(0, 0, 1), v(0, 0, 0)), o.add(m, t);
			fclose(o.f);
		}
		{
			Obj o = {fopen((std::string(argv[2]) + "/star.obj").c_str(), "w"), 0};
			Mesh m;
			christmasStar(m, false);
			float t[3][4];
			frameAt(t, v(1, 0, 0), v(0, 1, 0), v(0, 0, 1), v(0, 0, 0)), o.add(m, t);
			fclose(o.f);
			std::vector<uint8_t> px;
			starPicture(px);
			FILE* f = fopen((std::string(argv[2]) + "/star.rgba").c_str(), "wb");
			fwrite(&px[0], 1, px.size(), f);
			fclose(f);
		}
		for (int k = 0; k < 3; k++) {
			char name[64];
			snprintf(name, sizeof name, "%s/present%d.obj", argv[2], k);
			Obj o = {fopen(name, "w"), 0};
			Mesh m;
			present(m, k);
			float t[3][4];
			frameAt(t, v(1, 0, 0), v(0, 1, 0), v(0, 0, 1), v(0, 0, 0)), o.add(m, t);
			fclose(o.f);
			std::vector<uint8_t> px;
			presentPicture(px, k);
			snprintf(name, sizeof name, "%s/present%d.rgba", argv[2], k);
			FILE* f = fopen(name, "wb");
			fwrite(&px[0], 1, px.size(), f);
			fclose(f);
		}
	}
	return 0;
}
#endif
