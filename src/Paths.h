#pragma once
#include <string>

// Os arquivos de shaders/ e assets/ são procurados a partir da pasta atual e, se não
// estiverem lá, a partir da pasta do executável. Assim o programa roda de qualquer lugar.
void initResourceRoot(const char* argv0);
std::string resourcePath(const std::string& relative);
bool fileExists(const std::string& path);
