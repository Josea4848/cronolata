#pragma once
#include <string>
// Linux laptops with two graphics cards draw everything on the one in the processor, unless a program asks for the other. (On Windows, two exports in main.cpp ask for it.)
namespace gpu {
void begin(const std::string& folder, bool system);  // before SDL_Init: picks the card and the way to it; folder: where it writes down what worked; system: leave the choice to the system
bool right();                                        // with a context: is this the card that was asked for? If so, writes the way down
void next(char** argv);                              // this way did not work: starts the program again on the next one. Returns only when there is none left
std::string name();                                  // the card in use, without the driver's details
bool weak(const std::string& name);                  // the graphics built into a processor, which start in performance mode
}
