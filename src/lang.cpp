#include "lang.hpp"
#include <cstdio>
#include <mutex>
#include <set>
#include <string_view>
#include <unordered_map>

std::atomic<int> lang{LG_PT};
static thread_local int keep = 0;
static thread_local int tongue = -1; static thread_local std::vector<Spot>* spots = nullptr;
InTongue::InTongue(int l) : o(tongue) { tongue = l; }
InTongue::~InTongue() { tongue = o; }
TextLog::TextLog() : o(spots) { spots = &v; }
TextLog::~TextLog() { spots = o; }
bool logging() { return spots; }
void logText(float x, float y, float size, const std::string& s) { if (spots) spots->push_back({x, y, size, s}); }
WorldText::WorldText() : InTongue(spots ? tongue >= 0 ? tongue : (int)lang : WORLD_LANG) {}
KeepText::KeepText() { keep++; }
KeepText::~KeepText() { keep--; }

static bool watching = false; static std::mutex mx; static std::set<std::string> miss;
void watchText(bool on) { watching = on; }
// Text put together from pieces gets here already translated, and is not in the table. Only what still looks like Portuguese matters.
static bool looksPt(std::string t) {
    static const char* const NAMES[] = {"Vaughn", "VAUGHN", "Ted", "TED", "ipê", "IPÊ", "Ipê", "Embaúba", "Juçara", "Lucy", "LUCY", "Português"}; for (auto* n : NAMES) for (size_t p; (p = t.find(n)) != t.npos;) t.erase(p, std::string_view(n).size());
    static const char* const W[] = {"ã", "õ", "ç", "Ã", "Õ", "Ç", "ê", "Ê", "ú", "Ú", " de ", " da ", " que ", " não ", " uma ", " um ", " com ", " para ", " na ", "Ver ", "Ler ", "Usar ", "Olhar ", "Examinar ", "Abrir ", "Muda "};
    for (auto* w : W) if (t.find(w) != t.npos) return true; return t == "Examinar";
}
void noVoice(const std::string& s) { if (watching) { std::lock_guard<std::mutex> l(mx); miss.insert("(sem gravação) " + s); } }
int missingText() { std::lock_guard<std::mutex> l(mx); for (auto& s : miss) printf("  sem tradução: %s\n", s.c_str()); return (int)miss.size(); }

static const char* find(std::string_view s) {
    static const std::unordered_map<std::string_view, const char*> EN = [] { std::unordered_map<std::string_view, const char*> m; for (int i = 0; i < EN_TEXT_N; i++) m[EN_TEXT[i].pt] = EN_TEXT[i].to; return m; }();
    if ((tongue >= 0 ? tongue : (int)lang) == LG_PT || keep || s.empty()) return nullptr; auto i = EN.find(s); if (i != EN.end()) return i->second;
    if (watching && looksPt(std::string(s))) { std::lock_guard<std::mutex> l(mx); miss.insert(std::string(s)); } return nullptr;
}
const char* tr(const char* s) { const char* t = s ? find(s) : nullptr; return t ? t : s; }
std::string tr(const std::string& s) { const char* t = find(s); return t ? std::string(t) : s; }
std::string trf(const char* s, std::initializer_list<std::string> a) {
    std::string o; size_t n = 0; for (const char* p = tr(s); *p; p++) {
        if (*p == '{' && (p[1] == '}' || (p[1] >= '1' && p[1] <= '9' && p[2] == '}'))) { const size_t k = p[1] == '}' ? n++ : p[1] - '1'; if (k < a.size()) o += tr(*(a.begin() + k)); p += p[1] == '}' ? 1 : 2; } else o += *p;
    } return o;
}
