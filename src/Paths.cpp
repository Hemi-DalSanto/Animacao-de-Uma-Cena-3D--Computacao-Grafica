#include "Paths.h"

#include <filesystem>

namespace fs = std::filesystem;

static fs::path gExecutableDir;

void initResourceRoot(const char* argv0) {
    std::error_code ec;
    fs::path exe = fs::absolute(argv0, ec);
    if (!ec) gExecutableDir = exe.parent_path();
}

bool fileExists(const std::string& path) {
    std::error_code ec;
    return fs::is_regular_file(path, ec);
}

std::string resourcePath(const std::string& relative) {
    if (fileExists(relative)) return relative;
    if (!gExecutableDir.empty()) {
        fs::path candidate = gExecutableDir / relative;
        if (fileExists(candidate.string())) return candidate.string();
    }
    return relative;  // não achou: devolve como veio, quem chamou mostra o erro
}
