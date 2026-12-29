// FLUDD Weapons' shots, bursts and goop on this mod's own enemies (they are no objects of the game's, so its
// water hits never reach them). FLUDD Weapons tells of each shot in flight by custom events (its src/others.h
// says how); this keeps where the enemies stood at the last tick, finds the one a shot reaches first, and
// gives each enemy what hit it when it asks (take(), once a tick each, which also says where it stands now).
#pragma once
#include "sms_mod.h"

#include <math.h>
#include <stddef.h>
#include <string.h>

#include <vector>

struct WeaponHits {
	// FLUDD Weapons' others.h, as it is
	struct Shot {
		uint32_t size;
		SmsVec3 from, to;
		float radius;
		int weapon, player;
		uint32_t shot;
		float share;
		int sure, hit;
		SmsVec3 at;
		float dist;
		uint32_t owner;
	};
	struct Blast {
		uint32_t size;
		SmsVec3 at;
		float radius;
		int weapon, player;
		uint32_t shot;
		float share;
		int hits;
	};
	struct GoopAt {
		uint32_t size;
		SmsVec3 at;
		float reach;
		int kind;
		float defeat;
	};

	// one enemy: an upright round body from `at` (its feet) between lo and hi
	struct Target {
		uint32_t id;
		SmsVec3 at;
		float radius, lo, hi;
		float hurt;         // what hit it since it last asked, in parts of a defeat
		float wayX, wayZ;   // the way that flew
		int weapon;         // the last one that did (0 none)
		double seen, lastHit;
		float worn;         // parts of a defeat so far (forgotten 4 seconds after the last hit)
	};
	std::vector<Target> targets;
	uint32_t goopEvent = 0;
	const SmsApi* api  = nullptr;
	SmsMod* mod        = nullptr;

	enum { kOwner = 0xCA000000u }; // this mod's (FLUDD Weapons gives it back)

	void clear() { targets.clear(); }

	Target* find(uint32_t id)
	{
		for (size_t i = 0; i < targets.size(); i++)
			if (targets[i].id == id)
				return &targets[i];
		return nullptr;
	}

	// How far along from..to the segment (its own radius r) first meets the body, 0..1, or -1.
	static float meets(const SmsVec3& a, const SmsVec3& b, float r, const Target& t)
	{
		const float dx = b.x - a.x, dy = b.y - a.y, dz = b.z - a.z;
		const float ox = a.x - t.at.x, oz = a.z - t.at.z, R = t.radius + r;
		const float qa = dx * dx + dz * dz, qb = ox * dx + oz * dz, qc = ox * ox + oz * oz - R * R;
		float s0 = 0, s1 = 1;
		if (qa < 1e-6f) { // straight up or down
			if (qc > 0)
				return -1;
		} else {
			const float q = qb * qb - qa * qc;
			if (q < 0)
				return -1;
			const float root = sqrtf(q);
			s0 = fmaxf(0, (-qb - root) / qa), s1 = fminf(1, (-qb + root) / qa);
			if (s0 > s1)
				return -1;
		}
		// and between its feet and its top there
		const float lo = t.at.y + t.lo - r, hi = t.at.y + t.hi + r;
		if (fabsf(dy) < 1e-6f)
			return a.y >= lo && a.y <= hi ? s0 : -1;
		float u0 = (lo - a.y) / dy, u1 = (hi - a.y) / dy;
		if (u0 > u1) {
			const float k = u0;
			u0 = u1, u1 = k;
		}
		s0 = fmaxf(s0, u0), s1 = fminf(s1, u1);
		return s0 <= s1 ? s0 : -1;
	}

	static void add(Target& t, float share, int weapon, float wx, float wz)
	{
		t.hurt += share, t.weapon = weapon;
		const float l = sqrtf(wx * wx + wz * wz);
		if (l > 1e-3f)
			t.wayX += wx / l, t.wayZ += wz / l;
	}

	void onShot(Shot& e, double now)
	{
		if (e.sure) {
			if ((e.owner & 0xFF000000u) != (uint32_t)kOwner)
				return;
			if (Target* t = find(e.owner & 0xFFFFFFu))
				add(*t, e.share, e.weapon, e.to.x - e.from.x, e.to.z - e.from.z);
			return;
		}
		const float dx = e.to.x - e.from.x, dy = e.to.y - e.from.y, dz = e.to.z - e.from.z;
		const float len = sqrtf(dx * dx + dy * dy + dz * dz);
		for (size_t i = 0; i < targets.size(); i++) {
			const Target& t = targets[i];
			if (now - t.seen > 0.25)
				continue; // gone, or not there to be hit now
			const float s = meets(e.from, e.to, e.radius, t);
			if (s < 0 || (e.hit && s * len >= e.dist))
				continue;
			e.hit = 1, e.dist = s * len, e.owner = (uint32_t)kOwner | t.id;
			e.at.x = e.from.x + dx * s, e.at.y = e.from.y + dy * s, e.at.z = e.from.z + dz * s;
		}
	}

	void onBlast(Blast& e, double now)
	{
		for (size_t i = 0; i < targets.size(); i++) {
			Target& t = targets[i];
			if (now - t.seen > 0.25)
				continue;
			const float x = t.at.x - e.at.x, z = t.at.z - e.at.z, R = e.radius + t.radius * 0.5f;
			if (x * x + z * z > R * R || t.at.y + t.hi < e.at.y - 400 || t.at.y + t.lo > e.at.y + 400)
				continue;
			add(t, e.share, e.weapon, x, z);
			e.hits++;
		}
	}

	struct Taken {
		bool hit, defeated; // hit this tick; worn all the way down
		float wayX, wayZ;   // the way it flew (across the ground, unit; 0 0 none)
		int weapon;         // FLUDD Weapons' number (5 fire goop, 6 electric, 7 black, 8 ice)
	};

	// Enemy `id` stands at `at` now: what hit it since last tick. `tough`: this many defeats' worth to beat it.
	Taken take(uint32_t id, float x, float y, float z, float radius, float lo, float hi, float dt, double now, float tough = 1)
	{
		Taken out = {false, false, 0, 0, 0};
		id &= 0xFFFFFFu;
		Target* t = find(id);
		if (!t) {
			Target n;
			memset(&n, 0, sizeof n);
			n.id = id, n.seen = now;
			targets.push_back(n);
			t = &targets.back();
		}
		if (now - t->seen > 1.0)
			t->hurt = t->worn = 0, t->weapon = 0; // back after a while away: as new
		t->seen = now, t->at.x = x, t->at.y = y, t->at.z = z, t->radius = radius, t->lo = lo, t->hi = hi;
		float hurt = t->hurt;
		out.weapon = t->weapon;
		const float l = sqrtf(t->wayX * t->wayX + t->wayZ * t->wayZ);
		if (l > 1e-3f)
			out.wayX = t->wayX / l, out.wayZ = t->wayZ / l;
		// standing in goop: worn down over the seconds the player's settings give it
		if (goopEvent && api) {
			GoopAt q;
			memset(&q, 0, sizeof q);
			q.size = sizeof q, q.at = t->at, q.reach = radius * 0.4f;
			q.at.y += lo;
			api->core->emit(mod, goopEvent, &q, sizeof q);
			if (q.kind && q.defeat > 0)
				hurt += dt / q.defeat, out.weapon = q.kind;
		}
		out.hit = out.weapon != 0;
		t->hurt = 0, t->weapon = 0, t->wayX = t->wayZ = 0;
		if (out.hit)
			t->lastHit = now;
		else if (now - t->lastHit > 4.0)
			t->worn = 0;
		t->worn += hurt / (tough > 0.01f ? tough : 1);
		if (t->worn >= 0.999f)
			out.defeated = true, t->worn = 0;
		return out;
	}
};
