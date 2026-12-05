// NPC draw distance (the same code in NPC Draw Distance and Christmas Additions): the stage's own characters
// (Piantas, Nokis) and small enemies (Goombas, Strollin' Stus...; not bosses) left undrawn while they are further than a set distance from the camera (across the
// ground), and drawn again when they come back within it. Their model drawn at nothing (actor->set_model_scale)
// and what they wear left off (parts->hide_worn); they still walk and talk as before. Looked over 4 times a
// second. A character the mod using this draws itself (`skip`) is left alone.
#ifndef NPC_DRAW_DISTANCE_H
#define NPC_DRAW_DISTANCE_H
#include <sms_mod.h>
#include <vector>
#include <cstddef>

struct NpcDrawDistance {
	struct Hid { SmsObject o; unsigned worn; }; // worn: the places (bits) left off
	std::vector<Hid> hid;
	std::vector<SmsObject> shown; // put back by the last look (for the mod's own things on them)
	double next = 0;

	void stageLoaded() { hid.clear(), shown.clear(), next = 0; } // (the old stage's characters are gone)

	bool hidden(SmsObject o) const
	{
		for (size_t i = 0; i < hid.size(); i++)
			if (hid[i].o == o)
				return true;
		return false;
	}

	static bool canWorn(const SmsApi* api)
	{
		return SMS_API_HAS(api, parts) && api->parts->size >= offsetof(SmsPartsApi, hide_worn) + sizeof(void*) &&
		       api->parts->worn_name && api->parts->hide_worn;
	}

	void hide(const SmsApi* api, SmsObject o)
	{
		Hid h = {o, 0};
		if (!api->actor->set_model_scale(o, 0.001f))
			return;
		if (canWorn(api))
			for (int i = 0; i < 12; i++)
				if (api->parts->worn_name(o, i) && api->parts->hide_worn(o, i, 1))
					h.worn |= 1u << i;
		hid.push_back(h);
	}
	void show(const SmsApi* api, size_t k)
	{
		const Hid h = hid[k];
		api->actor->set_model_scale(h.o, 1.0f);
		if (canWorn(api))
			for (int i = 0; i < 12; i++)
				if (h.worn & (1u << i))
					api->parts->hide_worn(h.o, i, 0);
		shown.push_back(h.o);
		hid[k] = hid.back(), hid.pop_back();
	}
	// every one drawn again (the setting turned off, or another mod doing it now)
	void showAll(const SmsApi* api)
	{
		shown.clear();
		if (!SMS_API_HAS(api, actor) || !api->actor->set_model_scale)
			return hid.clear();
		while (!hid.empty())
			show(api, hid.size() - 1);
	}

	// each tick: `distance` in units (0 or less: all drawn), `eye` the camera, `now` in seconds; skip(o) true for
	// a character to leave alone. Returns true when it looked (then `shown` holds who was put back).
	template <class Skip>
	bool tick(const SmsApi* api, float distance, const SmsVec3& eye, double now, Skip skip)
	{
		if (distance <= 0) {
			if (!hid.empty())
				return showAll(api), true;
			return false;
		}
		if (now < next && now >= next - 1.0)
			return false;
		next = now + 0.25;
		shown.clear();
		if (!SMS_API_HAS(api, actor) || !api->actor->near || !api->actor->set_model_scale || !api->game ||
		    !api->game->object_position)
			return false;
		static SmsObject found[512];
		int n = api->actor->near(&eye, 1.0e6f, SMS_ACTOR_FLAG_CHARACTER | SMS_ACTOR_FLAG_SMALL_ENEMY, found, 512);
		if (n > 512)
			n = 512;
		const float d2 = distance * distance;
		// the hidden ones first: back when near again (or gone from the stage)
		for (size_t k = hid.size(); k-- > 0;) {
			SmsObject o = hid[k].o;
			bool there = false;
			for (int i = 0; i < n && !there; i++)
				there = found[i] == o;
			if (there && skip(o)) { // the mod's own now (it draws it, and hides its model itself)
				hid[k] = hid.back(), hid.pop_back();
				continue;
			}
			SmsVec3 at;
			if (!there || !api->game->object_position(o, &at) ||
			    (at.x - eye.x) * (at.x - eye.x) + (at.z - eye.z) * (at.z - eye.z) <= d2)
				show(api, k);
		}
		for (int i = 0; i < n; i++) {
			SmsObject o = found[i];
			SmsVec3 at;
			if (hidden(o) || skip(o) || !api->game->object_position(o, &at))
				continue;
			if ((at.x - eye.x) * (at.x - eye.x) + (at.z - eye.z) * (at.z - eye.z) > d2)
				hide(api, o);
		}
		return true;
	}
};

#endif
