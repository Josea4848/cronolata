// Jogador automático: lê um roteiro e joga de verdade (teclas, colisão e mira), sem janela.
#pragma once
#include <string>
struct Game; int runBot(Game& g, const std::string& script, const std::string& out, bool joy = false);  // joy: liga um controle virtual do SDL
