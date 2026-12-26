// Reads aloud, with the Kokoro voices, the lines that tools/voices.py prepares. It is not part of the game: it only runs again when a spoken line changes.
//   speak MODEL_FOLDER < list      each line: speaker, speed, WAV file and phonemes, separated by tabs
// How to build it is in docs/CODE-GUIDE.md, "Voices".
#include "sherpa-onnx/c-api/c-api.h"
#include <cstdio>
#include <cstring>
#include <iostream>
#include <string>
#include <vector>

static std::vector<int32_t> codepoints(const std::string& s) {
    std::vector<int32_t> o; for (size_t i = 0; i < s.size();) { const unsigned char c = s[i]; const int n = c < 0x80 ? 1 : c < 0xE0 ? 2 : c < 0xF0 ? 3 : 4; int32_t v = n == 1 ? c : c & (0xFF >> (n + 1)); for (int k = 1; k < n && i + k < s.size(); k++) v = v << 6 | (s[i + k] & 0x3F); o.push_back(v); i += n; }
    return o;
}
int main(int argc, char** argv) {
    if (argc < 2) { fprintf(stderr, "speak MODEL_FOLDER < list\n"); return 2; }
    const std::string m = argv[1], model = m + "/model.onnx", voices = m + "/voices.bin", tokens = m + "/tokens.txt", lex = m + "/lexicon-us-en.txt";
    SherpaOnnxOfflineTtsConfig c; std::memset(&c, 0, sizeof c); c.model.kokoro.model = model.c_str(); c.model.kokoro.voices = voices.c_str(); c.model.kokoro.tokens = tokens.c_str(); c.model.kokoro.lexicon = lex.c_str(); c.model.kokoro.length_scale = 1; c.model.num_threads = 4; c.model.provider = "cpu"; c.max_num_sentences = 1; c.silence_scale = 1;
    const SherpaOnnxOfflineTts* tts = SherpaOnnxCreateOfflineTts(&c); if (!tts) { fprintf(stderr, "could not load %s\n", m.c_str()); return 1; }
    int bad = 0; std::string l;
    while (std::getline(std::cin, l)) {
        std::vector<std::string> f; for (size_t a = 0;;) { const size_t b = l.find('\t', a); f.push_back(l.substr(a, b == std::string::npos ? b : b - a)); if (b == std::string::npos) break; a = b + 1; }
        if (f.size() != 4) { fprintf(stderr, "bad line: %s\n", l.c_str()); bad++; continue; }
        const auto cp = codepoints(f[3]); const int32_t len = (int32_t)cp.size(); SherpaOnnxGenerationConfig g; std::memset(&g, 0, sizeof g); g.silence_scale = 1; g.sid = std::stoi(f[0]); g.speed = std::stof(f[1]); g.phoneme_codepoints = cp.data(); g.phoneme_codepoints_lens = &len; g.phoneme_codepoints_num_sentences = 1;
        const SherpaOnnxGeneratedAudio* a = SherpaOnnxOfflineTtsGenerateWithConfig(tts, "", &g, nullptr, nullptr);
        if (!a || !a->n) { fprintf(stderr, "no sound: %s\n", f[2].c_str()); bad++; } else { SherpaOnnxWriteWave(a->samples, a->n, a->sample_rate, f[2].c_str()); printf("%s %.2f s\n", f[2].c_str(), (float)a->n / a->sample_rate); fflush(stdout); }
        if (a) SherpaOnnxDestroyOfflineTtsGeneratedAudio(a);
    }
    SherpaOnnxDestroyOfflineTts(tts); return bad ? 1 : 0;
}
