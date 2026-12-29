// The mod's lines in the game's own speech balloons (an NPC's, FLUDD's) in the languages whose letters only their
// language pack's font has (Ukrainian, Russian, Korean, Hindi, Arabic, Japanese, Chinese): given to the game as the pack
// writes them, wrapped by the pack's letters' widths (balloon_letters.h, made by tools/lang/balloon.py). A game that can
// show them answers 1 to fludd_says(nullptr, 0); in others, and for a line with a letter the pack has not, the mod draws
// the line itself (letters.h).
#pragma once
#include "letters.h"

namespace balloon {

struct Letter {
	uint32_t cp;
	unsigned char width;
};
struct Word {
	const char* shown; // as in the mod's own text (letters.h: private characters)
	const char* given; // as the pack has it
	int width;
};
struct Set {
	const Letter* letters;
	size_t letterCount;
	const Word* words; // Hindi's and Arabic's
	size_t wordCount;
	bool fromRight;
};

// a letter or a word's width, -1 not in the pack
inline int letterWidth(const Set& s, uint32_t cp)
{
	size_t lo = 0, hi = s.letterCount;
	while (lo < hi) {
		const size_t m = (lo + hi) / 2;
		if (s.letters[m].cp < cp)
			lo = m + 1;
		else
			hi = m;
	}
	return lo < s.letterCount && s.letters[lo].cp == cp ? s.letters[lo].width : -1;
}
inline const Word* findWord(const Set& s, const std::string& shown)
{
	size_t lo = 0, hi = s.wordCount;
	while (lo < hi) {
		const size_t m = (lo + hi) / 2;
		if (strcmp(s.words[m].shown, shown.c_str()) < 0)
			lo = m + 1;
		else
			hi = m;
	}
	return lo < s.wordCount && shown == s.words[lo].shown ? &s.words[lo] : nullptr;
}
inline bool isPrivate(uint32_t cp) { return cp >= 0xE000 && cp < 0xF900; }

// one piece of a line (no space in it) as the pack writes it, added to `out`; its width, -1 when it can't
inline int convert(const Set& s, const unsigned char* plain, const std::string& piece, std::string& out)
{
	int width = 0;
	for (const char* t = piece.c_str(); *t;) {
		const char* from  = t;
		const uint32_t cp = letters::next(t);
		if (isPrivate(cp)) {
			for (const char* q = t; *q && isPrivate(letters::next(q));)
				t = q;
			const Word* w = findWord(s, std::string(from, t - from));
			if (!w)
				return -1;
			out += w->given, width += w->width;
			continue;
		}
		const int own = letterWidth(s, cp);
		if (own >= 0) {
			out.append(from, t - from), width += own;
			continue;
		}
		const char* same = cp == 0xAB || cp == 0xBB || cp == 0x201C || cp == 0x201D ? "\"" : cp == 0x2013 || cp == 0x2014 ? "-" : cp == 0x2026 ? "..." : nullptr;
		const std::string ascii = same ? std::string(same) : cp >= 32 && cp < 127 ? std::string(1, (char)cp) : std::string();
		if (ascii.empty())
			return -1;
		for (size_t i = 0; i < ascii.size(); i++)
			width += plain[ascii[i] - 32];
		out += ascii;
	}
	return width;
}

inline int count(const std::string& s)
{
	int n = 0;
	for (const char* t = s.c_str(); *t; n++)
		letters::next(t);
	return n;
}

// `text` (as T() has it) in lines no wider than `most` and of `mostLetters` at most; false when the pack can't write it
inline bool lines(const Set& s, const unsigned char* plain, const char* text, int most, int mostLetters, std::vector<std::string>& out)
{
	out.clear();
	std::vector<int> wide;
	const std::vector<letters::Piece> parts = letters::pieces(text);
	for (size_t i = 0; i < parts.size(); i++) {
		std::string word;
		const int w = convert(s, plain, parts[i].text, word);
		if (w < 0) {
			out.clear();
			return false;
		}
		const int gap = parts[i].space ? plain[0] : 0;
		if (out.empty() || wide.back() + gap + w > most || count(out.back()) + (gap ? 1 : 0) + count(word) > mostLetters)
			out.push_back(word), wide.push_back(w);
		else
			out.back() += (gap ? " " : "") + word, wide.back() += gap + w;
	}
	if (s.fromRight) { // each line turned round, and set to the right of the widest
		int widest = 0;
		for (size_t i = 0; i < wide.size(); i++)
			widest = wide[i] > widest ? wide[i] : widest;
		for (size_t i = 0; i < out.size(); i++) {
			const int gap = (widest - wide[i]) / plain[0], room = mostLetters - count(out[i]);
			out[i] = std::string((size_t)(gap < room ? gap : room), ' ') + letters::laidOut(out[i]);
		}
	}
	return !out.empty();
}
} // namespace balloon
