// Teleports a level places (the same code in Teleport Markers and Christmas Additions): invisible coins named
//   "Teleport <id>"             where Mario steps in (touching it: within 120 units across, a little above and below);
//   "Teleport <id> <size>"      the same, catching him within <size> units (a pit's whole floor, say);
//   "Teleport <id> exit"        where he comes out, facing as he was;
//   "Teleport <id> exit <deg>"  the same, facing that way (0 the level's +Z, 90 its +X, as the editor's turn);
//   "Teleport <id> corner"      with it, the way in is the box between it and "Teleport <id>" (a pit, a doorway);
//   "Teleport <id> look"        with it, Mario comes out facing it.
// (A number after a name needs the coin found as the stage makes it; "corner" and "look" are found by name.)
// <id> is a number or a word; any number of ways in may lead to one way out. Found as the stage makes its coins
// (SMS_EV_ITEM_SETUP), by their names, and looked for by name too ("Teleport 1" to "Teleport 99" and their exits:
// an invisible coin makes no model, so the setup event may never tell of it). After a teleport, a way in does nothing again till Mario has left it.
#ifndef TELEPORTS_H
#define TELEPORTS_H
#include <sms_mod.h>
#include <string>
#include <vector>
#include <cstdlib>
#include <cstring>
#include <cctype>
#include <cmath>
#include <cstdio>
#include <cstddef>

struct Teleports {
	struct In { std::string id; SmsVec3 at; float size; bool box; SmsVec3 lo, hi; };
	struct Out { std::string id; SmsVec3 at; float yaw; bool turned; };
	struct Mark { std::string id; SmsVec3 at; };
	std::vector<Mark> corners, looks_at;
	std::vector<In> ins;
	std::vector<Out> outs;
	bool fresh = true;  // the next coin set up is a new stage's
	int looks = 0;      // tries at finding them by name this stage
	int inside = -1;    // the way in Mario stands in (none again till he leaves it)

	void stageLoaded() { fresh = true, inside = -1, looks = 0; }

	// one of the stage's coins: kept when its name is a teleport's
	void coin(const SmsApi* api, SmsObject o, const SmsVec3& placed)
	{
		if (fresh)
			ins.clear(), outs.clear(), corners.clear(), looks_at.clear(), seen.clear(), fresh = false, inside = -1;
		if (!o || !api->game || !api->game->object_name)
			return;
		named(api, o, api->game->object_name(o), placed);
	}
	// the stage's objects named "Teleport 1" to "Teleport 99" and "... exit", by name (a few tries as it starts)
	void look(const SmsApi* api)
	{
		if (looks >= 6 || !api->game || !api->game->find_object)
			return;
		looks++;
		if (fresh)
			ins.clear(), outs.clear(), corners.clear(), looks_at.clear(), seen.clear(), fresh = false;
		static const char* const kinds[4] = {"Teleport %d", "Teleport %d exit", "Teleport %d corner", "Teleport %d look"};
		int missing = 0;
		for (int i = 1; i <= 999 && missing < 40; i++) { // (till 40 numbers in a row have none)
			bool any = false;
			for (int e = 0; e < 4; e++) {
				char name[40];
				snprintf(name, sizeof name, kinds[e], i);
				SmsObject o = api->game->find_object(name);
				if (!o)
					continue;
				any = true;
				bool known = false;
				for (const SmsObject k : seen)
					known = known || k == o;
				if (known)
					continue;
				SmsVec3 zero = {0, 0, 0};
				named(api, o, name, zero);
			}
			missing = any ? 0 : missing + 1;
		}
		finish();
	}
	// the boxes and the facings: each way in with its corner, each way out turned to its look
	void finish()
	{
		for (In& t : ins)
			for (const Mark& c : corners)
				if (c.id == t.id) {
					t.box = true;
					t.lo = {fminf(t.at.x, c.at.x), fminf(t.at.y, c.at.y), fminf(t.at.z, c.at.z)};
					t.hi = {fmaxf(t.at.x, c.at.x), fmaxf(t.at.y, c.at.y), fmaxf(t.at.z, c.at.z)};
				}
		for (Out& o : outs)
			for (const Mark& l : looks_at)
				if (l.id == o.id && !o.turned)
					o.turned = true, o.yaw = atan2f(l.at.x - o.at.x, l.at.z - o.at.z) * 57.29578f;
	}
	std::vector<SmsObject> seen;
	void named(const SmsApi* api, SmsObject o, const char* name, const SmsVec3& placed)
	{
		if (!name || strncmp(name, "Teleport ", 9) != 0)
			return;
		for (const SmsObject k : seen)
			if (k == o)
				return;
		seen.push_back(o);
		SmsVec3 at = placed;
		if (at.x == 0 && at.y == 0 && at.z == 0 && api->game->object_position)
			api->game->object_position(o, &at);
		// the words after "Teleport": <id> [exit] [number]
		std::vector<std::string> w;
		for (const char* s = name + 9; *s;) {
			while (*s == ' ')
				s++;
			const char* e = s;
			while (*e && *e != ' ')
				e++;
			if (e > s)
				w.push_back(std::string(s, e - s));
			s = e;
		}
		if (w.empty())
			return;
		std::string id = w[0];
		for (char& c : id)
			c = (char)tolower((unsigned char)c);
		std::string kind = w.size() >= 2 ? w[1] : "";
		for (char& c : kind)
			c = (char)tolower((unsigned char)c);
		if (kind == "corner" || kind == "look") {
			Mark m = {id, at};
			(kind == "corner" ? corners : looks_at).push_back(m);
			finish();
			return;
		}
		const bool isExit = kind == "exit";
		const size_t numAt = isExit ? 2 : 1;
		const bool hasNum = w.size() > numAt && (isdigit((unsigned char)w[numAt][0]) || w[numAt][0] == '-');
		const float num = hasNum ? (float)atof(w[numAt].c_str()) : 0.0f;
		if (isExit) {
			Out t = {id, at, num, hasNum};
			outs.push_back(t);
		} else {
			In t = {id, at, hasNum && num > 10 ? num : 120.0f, false, at, at};
			ins.push_back(t);
		}
		finish();
	}

	static bool within(const In& t, const SmsVec3& p)
	{
		if (t.box) // (a little round it: Mario's own size; from just under it to a little over)
			return p.x > t.lo.x - 40 && p.x < t.hi.x + 40 && p.z > t.lo.z - 40 && p.z < t.hi.z + 40 && p.y > t.lo.y - 60 && p.y < t.hi.y + 40;
		const float dx = p.x - t.at.x, dz = p.z - t.at.z, dy = p.y - t.at.y;
		const float below = t.size > 150 ? t.size * 0.5f : 100.0f, above = t.size > 300 ? t.size : 300.0f;
		return dx * dx + dz * dz < t.size * t.size && dy > -below && dy < above;
	}
	// each tick: Mario in a way in is put at its way out. True when he was moved this tick.
	bool tick(const SmsApi* api, const SmsPlayer& p)
	{
		if (p.valid && (looks < 2 || ins.empty() || outs.empty()))
			look(api);
		if (!p.valid || ins.empty() || outs.empty() || !api->player || !api->player->set_position)
			return false;
		int now = -1;
		for (size_t i = 0; i < ins.size() && now < 0; i++)
			if (within(ins[i], p.position))
				now = (int)i;
		if (now < 0) {
			inside = -1;
			return false;
		}
		if (now == inside)
			return false;
		const Out* to = nullptr;
		for (const Out& o : outs)
			if (o.id == ins[now].id) {
				to = &o;
				break;
			}
		if (!to)
			return false;
		SmsVec3 at = {to->at.x, to->at.y + 5.0f, to->at.z}, still = {0, 0, 0};
		api->player->set_position(&at);
		if (api->player->set_velocity)
			api->player->set_velocity(&still);
		if (api->player->set_forward_speed)
			api->player->set_forward_speed(0);
		if (to->turned && api->player->size >= offsetof(SmsPlayerApi, set_yaw) + sizeof(void*) && api->player->set_yaw)
			api->player->set_yaw(to->yaw);
		// standing in a way in where he comes out: that one waits till he leaves it
		inside = -1;
		for (size_t i = 0; i < ins.size(); i++)
			if (within(ins[i], at))
				inside = (int)i;
		return true;
	}
};
#endif
