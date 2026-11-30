// Trabalho de Computação Gráfica: personagem modelado no Blender, carregado em OpenGL
// e animado no código, com câmera livre/órbita.
//
// Uso:
//   ./cena3d                                   (janela interativa)
//   ./cena3d --captura saida.bmp [opções]      (renderiza sem abrir janela, salva e sai)
//
// Opções da captura (também valem para o modo interativo como estado inicial):
//   --clipe N        animação 0..5 (padrão 1)
//   --tempo S        segundos de animação antes de capturar (padrão 2)
//   --modo livre     começa na câmera livre em vez da órbita
//   --fov F --near N --far F
//   --sem-zbuffer    desliga o teste de profundidade
//   --wireframe
#include <cstdio>
#include <cstdlib>
#include <cstring>

#include "App.h"
#include "Paths.h"

int main(int argc, char** argv) {
    initResourceRoot(argv[0]);

    AppOptions opt;
    for (int i = 1; i < argc; ++i) {
        auto is = [&](const char* flag) { return std::strcmp(argv[i], flag) == 0; };
        bool hasValue = i + 1 < argc;
        if (is("--captura") && hasValue) opt.capturePath = argv[++i];
        else if (is("--tempo") && hasValue) opt.captureSeconds = (float)std::atof(argv[++i]);
        else if (is("--clipe") && hasValue) opt.clip = std::atoi(argv[++i]);
        else if (is("--modo") && hasValue) opt.freeCamera = std::strcmp(argv[++i], "livre") == 0;
        else if (is("--fov") && hasValue) opt.fov = (float)std::atof(argv[++i]);
        else if (is("--near") && hasValue) opt.zNear = (float)std::atof(argv[++i]);
        else if (is("--far") && hasValue) opt.zFar = (float)std::atof(argv[++i]);
        else if (is("--sem-zbuffer")) opt.depthTest = false;
        else if (is("--wireframe")) opt.wireframe = true;
        else {
            std::fprintf(stderr, "Opção desconhecida: %s (veja o topo de src/main.cpp)\n", argv[i]);
            return 1;
        }
    }

    App app(opt);
    return app.run();
}
