#pragma once
#include <string>

#include "Camera.h"
#include "Scene.h"
#include "ShaderProgram.h"
#include "gl.h"

struct GLFWwindow;

// Opções da linha de comando (ver main.cpp)
struct AppOptions {
    std::string capturePath;    // --captura arquivo.bmp: renderiza fora da tela, salva e sai
    float captureSeconds = 2;   // --tempo: segundos de animação simulados antes da captura
    int clip = 1;               // --clipe
    bool freeCamera = false;    // --modo livre
    float fov = 60, zNear = 0.1f, zFar = 100;  // --fov, --near, --far
    bool depthTest = true;      // --sem-zbuffer
    bool wireframe = false;     // --wireframe
};

// Alvo de renderização fora da tela (capturas). Usa MSAA e depois resolve numa textura simples.
struct OffscreenTarget {
    GLuint msFbo = 0, msColor = 0, msDepth = 0;
    GLuint fbo = 0, color = 0;
    int width = 0, height = 0;
    void ensure(int w, int h);
    void release();
};

// Janela, contexto OpenGL, loop principal com deltaTime e tratamento de entrada.
class App {
public:
    explicit App(const AppOptions& options);
    ~App();
    int run();

private:
    bool init();
    int runInteractive();
    int runCapture();

    void step(float dt, const CameraInput& input);
    void render(int width, int height);
    CameraInput readInput();
    bool saveScreenshot(const std::string& path, int width, int height);
    void updateTitle(float dt);
    void printHelp() const;

    void onKey(int key, int action, int mods);
    void onCursor(double x, double y);
    void onScroll(double dy);

    AppOptions options_;
    GLFWwindow* window_ = nullptr;
    Camera camera_;
    Scene scene_;
    ShaderProgram shader_;
    OffscreenTarget offscreen_;

    bool depthTest_ = true;
    bool wireframe_ = false;
    bool screenshotRequested_ = false;

    // Mouse: acumulado entre um quadro e outro
    double lastX_ = 0, lastY_ = 0;
    bool haveCursor_ = false;
    float mouseDx_ = 0, mouseDy_ = 0, scroll_ = 0;

    // Título da janela (FPS)
    float titleTimer_ = 0;
    int titleFrames_ = 0;
};
