// Finds and unpacks the recorded speech. The file is a table of contents (hash of the text, place, samples and, in the scenes, samples until the voice stops), in order of hash, and then the sound in
// IMA ADPCM, four bits per sample. tools/voices.py writes it.
#include "speech.hpp"
#include <algorithm>
#include <cstdint>
#include <cstring>

// The file goes into the executable through the assembler: no compiler the packages use would take five million numbers gladly.
#ifdef _WIN32
#define SECTION ".section .rdata,\"dr\"\n"
#else
#define SECTION ".section .rodata\n"
#endif
asm(SECTION ".global voices_bin\n.balign 16\nvoices_bin:\n.incbin \"" VOICES_BIN "\"\n.balign 16\n.text\n");
extern "C" const unsigned char voices_bin[];

namespace speech {
struct Item { uint32_t hash, at, samples, talk; };
static uint32_t word(size_t at) { uint32_t v; std::memcpy(&v, voices_bin + at, 4); return v; }
static Item item(int i) { return {word(12 + i * 16), word(16 + i * 16), word(20 + i * 16), word(24 + i * 16)}; }
int count() { return (int)word(4); }
int find(const std::string& s) {
    uint32_t h = 2166136261u; for (unsigned char c : s) h = (h ^ c) * 16777619u;
    int a = 0, b = count(); while (a < b) { const int m = (a + b) / 2; if (item(m).hash < h) a = m + 1; else b = m; }
    return a < count() && item(a).hash == h ? a : -1;
}
std::vector<int> pieces(const std::string& s) {
    if (const int k = find(s); k >= 0) return {k};
    std::vector<int> o; std::string p; const auto add = [&] {
        size_t a = p.find_first_not_of(" ."), b = p.find_last_not_of(' '); const std::string t = a == std::string::npos ? "" : p.substr(a, b - a + 1); p.clear(); if (t.empty()) return true; const int k = find(t); if (k < 0) return false; o.push_back(k); return true; };
    for (char c : s) if (c == '|' || c == '"') { if (!add()) return {}; } else p += c;
    return add() ? o : std::vector<int>{};
}
float length(int k) { return k < 0 ? 0 : (float)item(k).samples / RATE; }
float talk(int k) { return k < 0 ? 0 : (float)item(k).talk / RATE; }
void decode(int k, std::vector<short>& out) {
    static const int STEP[89] = {7, 8, 9, 10, 11, 12, 13, 14, 16, 17, 19, 21, 23, 25, 28, 31, 34, 37, 41, 45, 50, 55, 60, 66, 73, 80, 88, 97, 107, 118, 130, 143, 157, 173, 190, 209, 230, 253, 279, 307, 337, 371, 408, 449, 494, 544, 598, 658, 724, 796, 876, 963, 1060, 1166, 1282, 1411, 1552, 1707, 1878, 2066, 2272, 2499, 2749, 3024, 3327, 3660, 4026, 4428, 4871, 5358, 5894, 6484, 7132, 7845, 8630, 9493, 10442, 11487, 12635, 13899, 15289, 16818, 18500, 20350, 22385, 24623, 27086, 29794, 32767};
    static const int NEXT[8] = {-1, -1, -1, -1, 2, 4, 6, 8}; if (k < 0) return; const Item it = item(k); const unsigned char* d = voices_bin + it.at; int p = 0, i = 0; out.reserve(out.size() + it.samples);
    for (uint32_t n = 0; n < it.samples; n++) { const int c = n & 1 ? d[n / 2] >> 4 : d[n / 2] & 15, s = STEP[i]; int v = s >> 3; if (c & 4) v += s; if (c & 2) v += s >> 1; if (c & 1) v += s >> 2; p = std::clamp(c & 8 ? p - v : p + v, -32768, 32767); i = std::clamp(i + NEXT[c & 7], 0, 88); out.push_back((short)p); }
}
}
