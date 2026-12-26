// Recorded speech: the English lines read by tools/voices.py, kept in src/voices.bin inside the executable.
#pragma once
#include <string>
#include <vector>

namespace speech {
int find(const std::string& english);                  // the recording of a line, or -1
std::vector<int> pieces(const std::string& english);   // the same for a line put together from parts, split at | and at quotes; empty if any part is missing
float length(int clip);                                // in seconds
void decode(int clip, std::vector<short>& out);        // adds it to out, at RATE
int count();
constexpr int RATE = 16000;
}
