// Languages. The text in the code is in Portuguese and serves as the key: each language is a table of pairs (lang_en.cpp).
// Whatever draws or measures text already translates by itself; only sentences put together from pieces need tr() or trf().
#pragma once
#include <atomic>
#include <initializer_list>
#include <string>
#include <vector>

enum Lang { LG_PT, LG_EN, LG_N };
inline const char* const LANG_NAME[LG_N] = {"Português", "English"};
struct TextPair { const char *pt, *to; };
extern const TextPair EN_TEXT[]; extern const int EN_TEXT_N;

extern std::atomic<int> lang;
const char* tr(const char* s);         // the translation, or s itself if there is none
std::string tr(const std::string& s);
std::string trf(const char* s, std::initializer_list<std::string> a);  // sentence with {} in place of each part; {1}, {2}... when the order changes in the translation
constexpr int WORLD_LANG = LG_EN;      // what is written on the objects of the game: the Station speaks English, whatever the language of the menus
struct InTongue { int o; explicit InTongue(int l); InTongue(const InTongue&) = delete; ~InTongue(); };  // while it exists, this thread translates to l
struct Spot { float x, y, size; std::string s; };  // text drawn: middle of the line, top and size
struct TextLog { std::vector<Spot> v, *o; TextLog(); TextLog(const TextLog&) = delete; ~TextLog(); };  // while it exists, records every text drawn in this thread
bool logging(); void logText(float x, float y, float size, const std::string& s);
struct WorldText : InTongue { WorldText(); };  // for drawing an object: in English, or in the reader's language when the text is being collected (read.cpp)
struct KeepText { KeepText(); ~KeepText(); };  // while it exists, nothing is translated: it is what the player wrote
void watchText(bool on);               // records what was requested and has no translation (tests)
void noVoice(const std::string& s);    // a spoken line that has no recording: shown along with the missing texts
int missingText();                     // shows what was recorded; returns how many
