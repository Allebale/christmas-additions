// Text in the letters the game's font for mods lacks: Ukrainian, Russian, Korean, Hindi, Arabic, Japanese, Chinese, Greek, Persian,
// Turkish, Czech, Vietnamese and Thai (the game draws
// ASCII and the Latin letters with their marks; Finnish is among those). Each language's letters are one picture,
// mod/letters/<code>.png, and a table (letter_tables.h), made by tools/lang/letters.py, where Hindi, Arabic, Persian and Thai words are
// shaped too (private characters, U+E000 on; an Arabic word's from left to right). Arabic and Persian lines are laid out here from
// right to left, word by word, their numbers and Latin words kept as they are. Japanese, Chinese and Thai lines have U+200B between their
// phrases, where they may be broken (it draws nothing).
#pragma once
#include <stdint.h>
#include <string.h>
#include <string>
#include <vector>
#include "sms_mod.h"

namespace letters {

struct Letter {
	uint32_t cp;
	uint16_t u, v, w, h; // in the picture
	float x, y, advance; // from the pen on the line's foot, in its pixels
};
struct Set {
	const char* file;
	int w, h;
	const Letter* list; // in order of cp
	size_t count;
	float scale, base; // a picture's pixel, and the line's foot from its top, for a line 1 high
	bool fromRight;
	bool latin; // its lines have the Latin letters too (Turkish, Czech, Vietnamese, Icelandic): drawn whole in these, not mixed with the game's
};

inline uint32_t next(const char*& t)
{
	const unsigned char* u = (const unsigned char*)t;
	uint32_t cp = u[0];
	const int more = cp >= 0xF0 ? 3 : cp >= 0xE0 ? 2 : cp >= 0xC0 ? 1 : 0;
	cp = more == 3 ? cp & 7 : more == 2 ? cp & 15 : more == 1 ? cp & 31 : cp;
	for (int i = 1; i <= more; i++) {
		if ((u[i] & 0xC0) != 0x80) {
			t += i;
			return '?';
		}
		cp = cp << 6 | (u[i] & 63);
	}
	t += more + 1;
	return cp;
}
inline void put(std::string& s, uint32_t cp)
{
	if (cp < 0x80)
		s += (char)cp;
	else if (cp < 0x800)
		s += (char)(0xC0 | cp >> 6), s += (char)(0x80 | (cp & 63));
	else
		s += (char)(0xE0 | cp >> 12), s += (char)(0x80 | (cp >> 6 & 63)), s += (char)(0x80 | (cp & 63));
}
inline const Letter* find(const Set& s, uint32_t cp)
{
	size_t lo = 0, hi = s.count;
	while (lo < hi) {
		const size_t m = (lo + hi) / 2;
		if (s.list[m].cp < cp)
			lo = m + 1;
		else
			hi = m;
	}
	return lo < s.count && s.list[lo].cp == cp ? &s.list[lo] : nullptr;
}
// has the text a letter of the set's own, past what the game's font has?
inline bool own(const Set& s, const char* text)
{
	for (const char* t = text; *t;) {
		const uint32_t cp = next(t);
		if (s.latin && !find(s, cp))
			return false;
		if (!s.latin && cp >= 0x370 && find(s, cp))
			return true;
	}
	return s.latin && *text;
}

inline char mirror(char c) { return c == '(' ? ')' : c == ')' ? '(' : c; }
inline bool loose(char c) { return c == '(' || c == ')' || c == '.' || c == ',' || c == ':' || c == '!' || c == '?'; }
// an Arabic line as it is drawn, from left to right
inline std::string laidOut(const std::string& s)
{
	std::vector<std::string> parts; // words, and the spaces between them
	for (size_t i = 0; i < s.size();) {
		size_t j = i;
		while (j < s.size() && (s[j] == ' ') == (s[i] == ' '))
			j++;
		parts.push_back(s.substr(i, j - i));
		i = j;
	}
	auto arabic = [](const std::string& w) {
		for (const char* t = w.c_str(); *t;) {
			const uint32_t cp = next(t);
			if ((cp >= 0xE000 && cp < 0xF900) || (cp >= 0x600 && cp < 0x700) || (cp >= 0xFB50 && cp < 0xFF00)) // (balloon.h's: joined letters)
				return true;
		}
		return false;
	};
	std::string out;
	for (size_t i = 0; i < parts.size();) {
		if (parts[i][0] == ' ' || arabic(parts[i])) {
			out = parts[i++] + out;
			continue;
		}
		std::string run = parts[i++]; // numbers and Latin words, one space apart, stay in their order
		while (i + 1 < parts.size() && parts[i] == " " && !arabic(parts[i + 1]))
			run += " " + parts[i + 1], i += 2;
		size_t a = 0, b = run.size();
		while (a < b && loose(run[a]))
			a++;
		while (b > a && loose(run[b - 1]))
			b--;
		std::string turned; // what is round it: turned over
		for (size_t k = run.size(); k > b; k--)
			turned += mirror(run[k - 1]);
		turned += run.substr(a, b - a);
		for (size_t k = a; k > 0; k--)
			turned += mirror(run[k - 1]);
		out = turned + out;
	}
	return out;
}

// text's pieces a line may be broken between: at its spaces (`space` true: one was before it) and U+200B
struct Piece {
	std::string text;
	bool space;
};
inline std::vector<Piece> pieces(const char* text)
{
	std::vector<Piece> out;
	Piece p = {"", false};
	bool space = false;
	for (const char* t = text;; t++) {
		const bool brk = !strncmp(t, "\xE2\x80\x8B", 3);
		if (*t && *t != ' ' && !brk) {
			if (p.text.empty())
				p.space = space, space = false;
			p.text += *t;
			continue;
		}
		if (!p.text.empty())
			out.push_back(p), p.text.clear();
		if (!*t)
			return out;
		if (brk)
			t += 2;
		else
			space = true;
	}
}

inline float width(const Set& s, float size, const char* text)
{
	float w = 0;
	for (const char* t = text; *t;) {
		const Letter* l = find(s, next(t));
		l = l ? l : find(s, '?');
		w += l ? l->advance : 0;
	}
	return w * s.scale * size;
}

inline void run(const SmsDrawApi& d, const Set& s, SmsImage im, float x, float y, float size, SmsColor c, const std::string& text)
{
	const float k = s.scale * size;
	y += s.base * size;
	for (const char* t = text.c_str(); *t;) {
		const Letter* l = find(s, next(t));
		l = l ? l : find(s, '?');
		if (!l)
			continue;
		if (l->w)
			d.image_region(im, x + l->x * k, y + l->y * k, l->w * k, l->h * k, (float)l->u / s.w, (float)l->v / s.h,
			               (float)(l->u + l->w) / s.w, (float)(l->v + l->h) / s.h, c);
		x += l->advance * k;
	}
}

// as draw->text
inline float text(const SmsDrawApi& d, const Set& s, SmsImage im, float x, float y, float size, SmsColor c, int flags, const char* t)
{
	const std::string line = s.fromRight ? laidOut(t) : std::string(t);
	const float w = width(s, size, line.c_str());
	if (flags & SMS_TEXT_CENTER)
		x -= w * 0.5f;
	else if (flags & SMS_TEXT_RIGHT)
		x -= w;
	const float px = size / 12.0f;
	const SmsColor dark = (SmsColor)((c & 0xFF) * 0.75f);
	if (flags & SMS_TEXT_OUTLINE) {
		static const int o[8][2] = {{-1, -1}, {0, -1}, {1, -1}, {-1, 0}, {1, 0}, {-1, 1}, {0, 1}, {1, 1}};
		for (int i = 0; i < 8; i++)
			run(d, s, im, x + o[i][0] * px, y + o[i][1] * px, size, dark, line);
	} else if (flags & SMS_TEXT_SHADOW)
		run(d, s, im, x + px, y + px, size, dark, line);
	run(d, s, im, x, y, size, c, line);
	return w;
}
} // namespace letters
