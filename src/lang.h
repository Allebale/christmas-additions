// The mod's text in the player's language (Allebale, Dec 24): English, French, German, Spanish, Italian,
// Polish, Brazilian Portuguese, Swedish, Danish, Norwegian (bokmål),
// Finnish, Ukrainian, Russian, Korean, Hindi, Arabic, Japanese, Chinese (simplified), Greek, Persian,
// Turkish, Czech, Vietnamese, Thai, Indonesian and Icelandic, the languages the launcher has packs for. The setting "language":
// 0 the game's own (game->language), else one of them. T("English text") is the text in the language chosen
// (the English as it is when the table has none). A game without game->language shows letters beyond ASCII
// as '?': there the letters are given without their marks. The table: translations.h, made by
// tools/lang/make.py from lang/*.json.
#pragma once
#include <map>
#include <string>
#include <stdlib.h>
#include <string.h>

// marks English text for the table that is translated where it is used (T(variable))
#define N_(s) s

namespace lang {
enum { EN, FR, DE, ES, IT, PL, PT, SV, DA, NB, FI, UK, RU, KO, HI, AR, JA, ZH, EL, FA, TR, CS, VI, TH, ID, IS, COUNT }; // (new ones last: the setting keeps their number)
// its letters are the mod's own (letters.h): the game's font for mods lacks them
inline bool ownLetters(int l) { return l >= UK && l != ID && l != IS; }

struct Entry {
	const char* en;
	const char* t[COUNT - 1]; // fr, de, es, it, pl, pt-br, sv, da, nb, fi, uk, ru, ko, hi, ar, ja, zh, el, fa, tr, cs, vi, th, id, is
};

// the setting's choices: the game's own, then each language in its own words
static const char* const kChoices[COUNT + 1] = {"Same as the game", "English",  "Français",           "Deutsch", "Español",
                                                "Italiano",         "Polski",   "Português (Brasil)", "Svenska",
                                                "Dansk",            "Norsk (bokmål)", "Suomi", "Ukrainian", "Russian", "Korean", "Hindi", "Arabic", "Japanese", "Chinese",
                                                "Greek", "Persian", "Turkish", "Czech", "Vietnamese", "Thai", "Bahasa Indonesia", "Íslenska"};
// (those with letters of their own in English: the game's font for the Mods menu lacks their letters)

inline char tolowerAscii(char ch) { return ch >= 'A' && ch <= 'Z' ? (char)(ch + 32) : ch; }

inline int fromCode(const char* c)
{
	static const char* const kCodes[COUNT] = {"en", "fr", "de", "es", "it", "pl", "pt", "sv", "da", "nb", "fi", "uk", "ru", "ko", "hi", "ar", "ja", "zh", "el", "fa", "tr", "cs", "vi", "th", "id", "is"};
	if (!c)
		return EN;
	for (int i = 0; i < COUNT; i++)
		if (tolowerAscii(c[0]) == kCodes[i][0] && tolowerAscii(c[1]) == kCodes[i][1])
			return i;
	if (tolowerAscii(c[0]) == 'n' && tolowerAscii(c[1]) == 'o') // Norwegian as "no"
		return NB;
	return EN;
}

struct State {
	int now   = EN;
	bool utf8 = true;
};
inline State& state()
{
	static State s;
	return s;
}

// the language: the setting's (0 the game's, code its language; null: SMS_LANGUAGE, as the launcher sets it)
inline void choose(int setting, const char* code, bool utf8)
{
	if (!code)
		code = getenv("SMS_LANGUAGE");
	state().now  = setting >= 1 && setting <= COUNT ? setting - 1 : fromCode(code);
	state().utf8 = utf8;
}
inline int now() { return state().now; }

// UTF-8 text without its marks (å a, ß ss, ł l), for a game that has only ASCII
inline std::string plain(const char* s)
{
	static const char* const kFrom[] = {"à", "á", "â", "ã", "ä", "å", "ą", "ç", "ć", "è", "é", "ê", "ë", "ę", "ì", "í", "î",
	                                    "ï", "ł", "ñ", "ń", "ò", "ó", "ô", "õ", "ö", "ø", "ś", "ù", "ú", "û", "ü", "ý", "ÿ",
	                                    "ź", "ż", "À", "Á", "Â", "Ã", "Ä", "Å", "Ą", "Ç", "Ć", "È", "É", "Ê", "Ë", "Ę", "Ì",
	                                    "Í", "Î", "Ï", "Ł", "Ñ", "Ń", "Ò", "Ó", "Ô", "Õ", "Ö", "Ø", "Ś", "Ù", "Ú", "Û", "Ü",
	                                    "Ý", "Ź", "Ż", "þ", "ð", "Þ", "Ð", "ß", "œ", "Œ", "æ", "Æ", "¡", "¿", "«", "»", "’", "‘", "“", "”", "„",
	                                    "–", "—", "…", "\xC2\xA0"};
	static const char* const kTo[] = {"a", "a", "a", "a", "a", "a", "a", "c", "c", "e", "e", "e", "e", "e", "i", "i", "i",
	                                  "i", "l", "n", "n", "o", "o", "o", "o", "o", "o", "s", "u", "u", "u", "u", "y", "y",
	                                  "z", "z", "A", "A", "A", "A", "A", "A", "A", "C", "C", "E", "E", "E", "E", "E", "I",
	                                  "I", "I", "I", "L", "N", "N", "O", "O", "O", "O", "O", "O", "S", "U", "U", "U", "U",
	                                  "Y", "Z", "Z", "th", "d", "Th", "D", "ss", "oe", "OE", "ae", "AE", "", "", "\"", "\"", "'", "'", "\"", "\"", "\"",
	                                  "-", "-", "...", " "};
	std::string out;
	for (const char* p = s; *p;) {
		if ((unsigned char)*p < 0x80) {
			out += *p++;
			continue;
		}
		size_t k = 0;
		for (; k < sizeof kFrom / sizeof *kFrom; k++)
			if (!strncmp(p, kFrom[k], strlen(kFrom[k])))
				break;
		if (k < sizeof kFrom / sizeof *kFrom) {
			out += kTo[k];
			p += strlen(kFrom[k]);
		} else {
			out += '?';
			p++;
			while ((*p & 0xC0) == 0x80)
				p++;
		}
	}
	return out;
}

// text the game can show: as it is, or without its marks
inline const char* shown(const char* s)
{
	if (state().utf8 || !s || ownLetters(state().now))
		return s;
	static std::map<const char*, std::string> plainOnes;
	std::map<const char*, std::string>::iterator it = plainOnes.find(s);
	if (it == plainOnes.end())
		it = plainOnes.insert(std::make_pair(s, plain(s))).first;
	return it->second.c_str();
}

// en in the language chosen, from the table
inline const char* tr(const Entry* table, size_t count, const char* en)
{
	if (state().now == EN || !en)
		return en;
	static std::map<std::string, const Entry*> byEnglish;
	if (byEnglish.empty())
		for (size_t i = 0; i < count; i++)
			byEnglish[table[i].en] = &table[i];
	std::map<std::string, const Entry*>::const_iterator it = byEnglish.find(en);
	const char* t = it != byEnglish.end() ? it->second->t[state().now - 1] : nullptr;
	return shown(t && *t ? t : en);
}
} // namespace lang
