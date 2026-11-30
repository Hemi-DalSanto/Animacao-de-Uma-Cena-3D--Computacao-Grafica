#include "App.h"

#define GLFW_INCLUDE_NONE
#include <GLFW/glfw3.h>

#include <algorithm>
#include <cstdint>
#include <cstdio>
#include <filesystem>
#include <fstream>
#include <vector>

#include "Paths.h"

namespace {
constexpr int kWindowWidth = 1280;
constexpr int kWindowHeight = 720;
constexpr float kCaptureDt = 1.0f / 60.0f;

// BMP 24 bits sem compressão: abre em qualquer visualizador (Windows, macOS, Linux).
// As linhas do glReadPixels vêm de baixo para cima, que é a mesma ordem do BMP.
bool writeBMP(const std::string& path, int w, int h, const std::vector<unsigned char>& rgba) {
    const int rowSize = (w * 3 + 3) & ~3;
    const uint32_t dataSize = (uint32_t)(rowSize * h);
    unsigned char header[54] = {'B', 'M'};
    auto put32 = [&](int at, uint32_t v) {
        for (int i = 0; i < 4; ++i) header[at + i] = (unsigned char)(v >> (8 * i));
    };
    put32(2, 54 + dataSize);
    put32(10, 54);
    put32(14, 40);
    put32(18, (uint32_t)w);
    put32(22, (uint32_t)h);
    header[26] = 1;   // planos
    header[28] = 24;  // bits por pixel
    put32(34, dataSize);

    std::ofstream f(path, std::ios::binary);
    if (!f) return false;
    f.write((const char*)header, sizeof(header));
    std::vector<unsigned char> row(rowSize, 0);
    for (int y = 0; y < h; ++y) {
        for (int x = 0; x < w; ++x) {
            const unsigned char* p = &rgba[(size_t)(y * w + x) * 4];
            row[x * 3 + 0] = p[2];
            row[x * 3 + 1] = p[1];
            row[x * 3 + 2] = p[0];
        }
        f.write((const char*)row.data(), rowSize);
    }
    return (bool)f;
}

std::string nextScreenshotName() {
    std::filesystem::create_directories("capturas");
    for (int i = 1;; ++i) {
        char name[64];
        std::snprintf(name, sizeof(name), "capturas/captura_%03d.bmp", i);
        if (!fileExists(name)) return name;
    }
}
}  // namespace

void OffscreenTarget::ensure(int w, int h) {
    if (w == width && h == height && fbo) return;
    release();
    width = w;
    height = h;

    glGenFramebuffers(1, &msFbo);
    glBindFramebuffer(GL_FRAMEBUFFER, msFbo);
    glGenRenderbuffers(1, &msColor);
    glBindRenderbuffer(GL_RENDERBUFFER, msColor);
    glRenderbufferStorageMultisample(GL_RENDERBUFFER, 4, GL_RGBA8, w, h);
    glFramebufferRenderbuffer(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, GL_RENDERBUFFER, msColor);
    glGenRenderbuffers(1, &msDepth);
    glBindRenderbuffer(GL_RENDERBUFFER, msDepth);
    glRenderbufferStorageMultisample(GL_RENDERBUFFER, 4, GL_DEPTH_COMPONENT24, w, h);
    glFramebufferRenderbuffer(GL_FRAMEBUFFER, GL_DEPTH_ATTACHMENT, GL_RENDERBUFFER, msDepth);

    glGenFramebuffers(1, &fbo);
    glBindFramebuffer(GL_FRAMEBUFFER, fbo);
    glGenRenderbuffers(1, &color);
    glBindRenderbuffer(GL_RENDERBUFFER, color);
    glRenderbufferStorage(GL_RENDERBUFFER, GL_RGBA8, w, h);
    glFramebufferRenderbuffer(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, GL_RENDERBUFFER, color);

    glBindFramebuffer(GL_FRAMEBUFFER, 0);
}

void OffscreenTarget::release() {
    if (msFbo) glDeleteFramebuffers(1, &msFbo);
    if (fbo) glDeleteFramebuffers(1, &fbo);
    if (msColor) glDeleteRenderbuffers(1, &msColor);
    if (msDepth) glDeleteRenderbuffers(1, &msDepth);
    if (color) glDeleteRenderbuffers(1, &color);
    msFbo = fbo = msColor = msDepth = color = 0;
    width = height = 0;
}

App::App(const AppOptions& options) : options_(options) {}

App::~App() {
    if (window_) {
        offscreen_.release();
        glfwDestroyWindow(window_);
    }
    glfwTerminate();
}

bool App::init() {
    if (!glfwInit()) {
        std::fprintf(stderr, "Falha ao iniciar o GLFW\n");
        return false;
    }
    glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR, 3);
    glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR, 3);
    glfwWindowHint(GLFW_OPENGL_PROFILE, GLFW_OPENGL_CORE_PROFILE);
    glfwWindowHint(GLFW_OPENGL_FORWARD_COMPAT, GL_TRUE);  // obrigatório no macOS
    glfwWindowHint(GLFW_SAMPLES, 4);                      // antisserrilhado (MSAA)
    bool capture = !options_.capturePath.empty();
    if (capture) glfwWindowHint(GLFW_VISIBLE, GLFW_FALSE);

    window_ = glfwCreateWindow(kWindowWidth, kWindowHeight, "Cena 3D", nullptr, nullptr);
    if (!window_) {
        std::fprintf(stderr, "Falha ao criar a janela OpenGL 3.3\n");
        return false;
    }
    glfwMakeContextCurrent(window_);
    glfwSwapInterval(1);  // vsync

#if defined(_WIN32)
    if (!gladLoadGLLoader((GLADloadproc)glfwGetProcAddress)) {
        std::fprintf(stderr, "Falha ao carregar as funções do OpenGL (glad)\n");
        return false;
    }
#endif
    std::printf("OpenGL %s | %s\n", (const char*)glGetString(GL_VERSION), (const char*)glGetString(GL_RENDERER));

    // Callbacks: o GLFW chama funções soltas, então guardamos o ponteiro da App na janela.
    glfwSetWindowUserPointer(window_, this);
    glfwSetKeyCallback(window_, [](GLFWwindow* w, int key, int, int action, int mods) {
        static_cast<App*>(glfwGetWindowUserPointer(w))->onKey(key, action, mods);
    });
    glfwSetCursorPosCallback(window_, [](GLFWwindow* w, double x, double y) {
        static_cast<App*>(glfwGetWindowUserPointer(w))->onCursor(x, y);
    });
    glfwSetScrollCallback(window_, [](GLFWwindow* w, double, double dy) {
        static_cast<App*>(glfwGetWindowUserPointer(w))->onScroll(dy);
    });

    // Shaders: usa os do Aluno 2 (basic.*) quando existirem; senão, o de depuração.
    std::string vert = resourcePath("shaders/basic.vert");
    std::string frag = resourcePath("shaders/basic.frag");
    bool loaded = false;
    if (fileExists(vert) && fileExists(frag)) {
        loaded = shader_.load(vert, frag);
        if (loaded) std::printf("[shader] usando shaders/basic.vert + basic.frag\n");
    }
    if (!loaded) {
        loaded = shader_.load(resourcePath("shaders/debug.vert"), resourcePath("shaders/debug.frag"));
        if (loaded) std::printf("[shader] usando shaders/debug.* (provisório, sem iluminação)\n");
    }
    if (!loaded) return false;

    scene_.build();
    scene_.animator().play((Clip)std::clamp(options_.clip, 0, (int)Clip::Count - 1), 0.0f);
    scene_.update(0.0f);

    camera_.setOrbitTarget(scene_.focusPoint());
    camera_.setMode(options_.freeCamera ? Camera::Mode::Free : Camera::Mode::Orbit);
    camera_.reset();
    camera_.setProjection(options_.fov, options_.zNear, options_.zFar);
    depthTest_ = options_.depthTest;
    wireframe_ = options_.wireframe;
    return true;
}

int App::run() {
    if (!init()) return 1;
    return options_.capturePath.empty() ? runInteractive() : runCapture();
}

int App::runInteractive() {
    printHelp();
    double last = glfwGetTime();
    while (!glfwWindowShouldClose(window_)) {
        // deltaTime: tempo real desde o último quadro. Tudo que se move é multiplicado
        // por ele, então a cena anda na mesma velocidade a 30 ou a 144 FPS.
        double now = glfwGetTime();
        float dt = std::min((float)(now - last), 0.1f);  // limita se a janela travar (arrastar etc.)
        last = now;

        glfwPollEvents();
        step(dt, readInput());

        int fbw = 0, fbh = 0;
        glfwGetFramebufferSize(window_, &fbw, &fbh);  // em telas Retina é maior que a janela
        if (fbw > 0 && fbh > 0) {
            render(fbw, fbh);
            if (screenshotRequested_) {
                screenshotRequested_ = false;
                std::string name = nextScreenshotName();
                if (saveScreenshot(name, fbw, fbh)) std::printf("Captura salva em %s\n", name.c_str());
            }
        }
        glfwSwapBuffers(window_);
        updateTitle(dt);
    }
    return 0;
}

int App::runCapture() {
    // Simula a animação com passo fixo (resultado sempre igual) e salva o último quadro.
    int steps = std::max(1, (int)(options_.captureSeconds / kCaptureDt + 0.5f));
    for (int i = 0; i < steps; ++i) step(kCaptureDt, CameraInput{});
    if (!saveScreenshot(options_.capturePath, kWindowWidth, kWindowHeight)) {
        std::fprintf(stderr, "Não consegui salvar %s\n", options_.capturePath.c_str());
        return 1;
    }
    std::printf("Captura salva em %s (%s, câmera %s, t = %.2f s)\n", options_.capturePath.c_str(),
                clipName(scene_.animator().clip()), camera_.modeName(), options_.captureSeconds);
    return 0;
}

void App::step(float dt, const CameraInput& input) {
    scene_.update(dt);
    camera_.setOrbitTarget(scene_.focusPoint());
    camera_.update(dt, input);
}

void App::render(int width, int height) {
    glViewport(0, 0, width, height);
    glClearColor(0.62f, 0.75f, 0.86f, 1.0f);

    // Teste de profundidade (Z-buffer): para cada pixel guarda a distância do que já foi
    // desenhado e só aceita fragmentos mais próximos. Sem ele, vale a ordem de desenho.
    if (depthTest_) {
        glEnable(GL_DEPTH_TEST);
        glDepthFunc(GL_LESS);
    } else {
        glDisable(GL_DEPTH_TEST);
    }
    glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
    glPolygonMode(GL_FRONT_AND_BACK, wireframe_ ? GL_LINE : GL_FILL);

    float aspect = (float)width / (float)height;
    scene_.draw(shader_, camera_.viewMatrix(), camera_.projectionMatrix(aspect), camera_.position());

    glPolygonMode(GL_FRONT_AND_BACK, GL_FILL);
}

bool App::saveScreenshot(const std::string& path, int width, int height) {
    offscreen_.ensure(width, height);
    glBindFramebuffer(GL_FRAMEBUFFER, offscreen_.msFbo);
    render(width, height);

    // Resolve o MSAA e lê os pixels
    glBindFramebuffer(GL_READ_FRAMEBUFFER, offscreen_.msFbo);
    glBindFramebuffer(GL_DRAW_FRAMEBUFFER, offscreen_.fbo);
    glBlitFramebuffer(0, 0, width, height, 0, 0, width, height, GL_COLOR_BUFFER_BIT, GL_NEAREST);
    glBindFramebuffer(GL_READ_FRAMEBUFFER, offscreen_.fbo);
    std::vector<unsigned char> pixels((size_t)width * height * 4);
    glPixelStorei(GL_PACK_ALIGNMENT, 1);
    glReadPixels(0, 0, width, height, GL_RGBA, GL_UNSIGNED_BYTE, pixels.data());
    glBindFramebuffer(GL_FRAMEBUFFER, 0);

    return writeBMP(path, width, height, pixels);
}

CameraInput App::readInput() {
    auto down = [&](int key) { return glfwGetKey(window_, key) == GLFW_PRESS; };
    auto axis = [&](int neg, int pos) { return (down(pos) ? 1.0f : 0.0f) - (down(neg) ? 1.0f : 0.0f); };

    CameraInput in;
    in.move.x = axis(GLFW_KEY_A, GLFW_KEY_D);
    in.move.y = axis(GLFW_KEY_Q, GLFW_KEY_E);
    in.move.z = axis(GLFW_KEY_S, GLFW_KEY_W);
    in.turnX = axis(GLFW_KEY_LEFT, GLFW_KEY_RIGHT);
    in.turnY = axis(GLFW_KEY_DOWN, GLFW_KEY_UP);
    in.fast = down(GLFW_KEY_LEFT_SHIFT) || down(GLFW_KEY_RIGHT_SHIFT);
    in.mouseDx = mouseDx_;
    in.mouseDy = mouseDy_;
    in.zoom = scroll_;
    mouseDx_ = mouseDy_ = scroll_ = 0;
    return in;
}

void App::onCursor(double x, double y) {
    if (haveCursor_) {
        bool dragging = glfwGetMouseButton(window_, GLFW_MOUSE_BUTTON_LEFT) == GLFW_PRESS ||
                        glfwGetMouseButton(window_, GLFW_MOUSE_BUTTON_RIGHT) == GLFW_PRESS;
        if (dragging) {
            mouseDx_ += (float)(x - lastX_);
            mouseDy_ += (float)(y - lastY_);
        }
    }
    lastX_ = x;
    lastY_ = y;
    haveCursor_ = true;
}

void App::onScroll(double dy) { scroll_ += (float)dy; }

void App::onKey(int key, int action, int) {
    if (action == GLFW_RELEASE) return;
    bool pressed = action == GLFW_PRESS;  // as demais teclas aceitam repetição (segurar)

    if (key >= GLFW_KEY_0 && key < GLFW_KEY_0 + (int)Clip::Count && pressed) {
        scene_.animator().play((Clip)(key - GLFW_KEY_0));
        return;
    }
    switch (key) {
        case GLFW_KEY_ESCAPE: glfwSetWindowShouldClose(window_, GLFW_TRUE); break;
        case GLFW_KEY_TAB: if (pressed) camera_.toggleMode(); break;
        case GLFW_KEY_R: if (pressed) camera_.reset(); break;
        case GLFW_KEY_P: if (pressed) scene_.animator().togglePause(); break;
        case GLFW_KEY_COMMA: scene_.animator().scaleSpeed(1.0f / 1.25f); break;
        case GLFW_KEY_PERIOD: scene_.animator().scaleSpeed(1.25f); break;
        case GLFW_KEY_N: camera_.scaleNear(1.0f / 1.5f); break;
        case GLFW_KEY_M: camera_.scaleNear(1.5f); break;
        case GLFW_KEY_K: camera_.scaleFar(1.0f / 1.5f); break;
        case GLFW_KEY_L: camera_.scaleFar(1.5f); break;
        case GLFW_KEY_Z: if (pressed) depthTest_ = !depthTest_; break;
        case GLFW_KEY_F: if (pressed) wireframe_ = !wireframe_; break;
        case GLFW_KEY_C: if (pressed) screenshotRequested_ = true; break;
        case GLFW_KEY_H: if (pressed) printHelp(); break;
        default: break;
    }
}

void App::updateTitle(float dt) {
    titleTimer_ += dt;
    ++titleFrames_;
    if (titleTimer_ < 0.25f) return;
    const Animator& anim = scene_.animator();
    char title[256];
    std::snprintf(title, sizeof(title),
                  "Cena 3D | camera %s | %s%s x%.2f | FOV %.0f  near %.2f  far %.0f | Z-buffer %s | %.0f FPS",
                  camera_.modeName(), clipName(anim.clip()), anim.paused() ? " (pausa)" : "", anim.speed(),
                  camera_.fov(), camera_.nearPlane(), camera_.farPlane(), depthTest_ ? "ligado" : "DESLIGADO",
                  titleFrames_ / titleTimer_);
    glfwSetWindowTitle(window_, title);
    titleTimer_ = 0;
    titleFrames_ = 0;
}

void App::printHelp() const {
    std::printf(
        "\n=== Controles ===\n"
        "Tab            alterna câmera livre / órbita (começa em órbita)\n"
        "W A S D        livre: anda | órbita: W/S aproxima/afasta, A/D gira em volta\n"
        "Q / E          livre: desce/sobe | órbita: abaixa/levanta a câmera\n"
        "Shift          mais rápido\n"
        "Mouse (arraste com botão esquerdo ou direito) e setas: olhar / girar\n"
        "Rodinha        FOV (zoom da lente)\n"
        "N / M          near plane menor / maior\n"
        "K / L          far plane menor / maior\n"
        "Z              liga/desliga o teste de profundidade (Z-buffer)\n"
        "F              wireframe\n"
        "0..5           animação: 0 neutra, 1 parado, 2 andando, 3 dançando, 4 acenando, 5 passeando\n"
        "P              pausa a animação     , / .   mais devagar / mais rápido\n"
        "R              volta a câmera ao início\n"
        "C              salva captura em capturas/\n"
        "H              mostra esta ajuda    Esc  sai\n\n");
}
