#!/bin/sh
# Compila a cena 3D. No macOS usa o GLFW que já vem na pasta deps/.
# No Linux é preciso ter o GLFW instalado (ex.: sudo apt install libglfw3-dev).
set -e
cd "$(dirname "$0")"

SOURCES=$(ls src/*.cpp)

if [ "$(uname)" = "Darwin" ]; then
    clang++ -std=c++17 -O2 -Wall -Wextra $SOURCES -Ideps/glfw/include deps/glfw/lib/libglfw3.a \
        -framework Cocoa -framework IOKit -framework OpenGL -framework CoreFoundation -framework QuartzCore \
        -o cena3d
else
    g++ -std=c++17 -O2 -Wall -Wextra $SOURCES -lglfw -lGL -o cena3d
fi
echo "Pronto. Rode com: ./cena3d"
