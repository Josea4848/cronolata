// Recorded speech: the English lines read by tools/voices.py, kept in src/voices.bin inside the executable.
#pragma once
#include <string>
#include <vector>

namespace speech {
int find(const std::string& english);                  // the recording of a line, or -1
std::vector<int> pieces(const std::string& english);   // the same for a line put together from parts, split at | and at quotes; empty if any part is missing
float length(int clip);                                // in seconds
float talk(int clip);                                  // a line of a recorded scene: when the voice in it stops, in seconds. The silence until the next line is part of the clip. 0 for any other line
void decode(int clip, std::vector<short>& out);        // adds it to out, at RATE
int count();
constexpr int RATE = 16000;
constexpr float JOIN = .06f;                           // how long a clip of a scene goes on under the next one; the same in tools/scenes.py
}
