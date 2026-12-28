// Automatic player: reads a script and really plays (keys, collision and aim), with no window.
#pragma once
#include <string>
struct Game; int runBot(Game& g, const std::string& script, const std::string& out, bool joy = false, bool early = false);  // joy: connects an SDL virtual controller; early: opens the menu with one era lit, as the game does
