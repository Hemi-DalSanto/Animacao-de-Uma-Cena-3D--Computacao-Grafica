#pragma once
#include "math3d.h"

// O que o teclado e o mouse pediram neste quadro. A câmera não conhece o GLFW:
// quem monta esta struct é a App, o que deixa a Camera fácil de testar e reaproveitar.
struct CameraInput {
    Vec3 move;            // x: direita(+)/esquerda(-), y: sobe(+)/desce(-), z: frente(+)/trás(-)
    float mouseDx = 0;    // deslocamento do mouse com botão pressionado (pixels)
    float mouseDy = 0;
    float turnX = 0;      // setas: -1..1 (esquerda/direita)
    float turnY = 0;      // setas: -1..1 (baixo/cima)
    float zoom = 0;       // cliques da rodinha (+ aproxima)
    bool fast = false;    // Shift
};

// Câmera com dois modos:
//  - Livre (primeira pessoa / "voo"): WASD anda, mouse ou setas giram.
//  - Órbita: gira em volta de um alvo (o personagem), que ela segue suavemente.
// Todo movimento usa deltaTime e suavização exponencial, então a velocidade
// não depende do FPS e não há trancos.
class Camera {
public:
    enum class Mode { Free, Orbit };

    Camera();

    void update(float dt, const CameraInput& in);
    void toggleMode();
    void reset();
    void setMode(Mode m) { if (m != mode_) toggleMode(); }

    void setOrbitTarget(const Vec3& target) { orbitTarget_ = target; }

    Mat4 viewMatrix() const;
    Mat4 projectionMatrix(float aspect) const;

    // Parâmetros da projeção perspectiva
    void setProjection(float fovDeg, float zNear, float zFar);
    void scaleNear(float factor);
    void scaleFar(float factor);
    float fov() const { return fov_; }
    float nearPlane() const { return near_; }
    float farPlane() const { return far_; }

    Mode mode() const { return mode_; }
    const char* modeName() const { return mode_ == Mode::Free ? "livre" : "orbita"; }
    Vec3 position() const { return position_; }
    Vec3 front() const;
    Vec3 right() const;

    // Ajustes de sensação (podem ser mudados à vontade)
    float moveSpeed = 3.0f;          // unidades por segundo no modo livre
    float fastMultiplier = 3.0f;     // com Shift
    float mouseSensitivity = 0.2f;   // graus por pixel
    float turnSpeed = 90.0f;         // graus por segundo com as setas
    float orbitSpeed = 90.0f;        // graus por segundo (A/D, Q/E, setas) na órbita
    float zoomSpeed = 1.5f;          // W/S na órbita (fator exponencial por segundo)

private:
    void updateFree(float dt, const CameraInput& in);
    void updateOrbit(float dt, const CameraInput& in);
    Vec3 orbitPosition() const;
    void lookAtPoint(const Vec3& p);

    Mode mode_ = Mode::Orbit;

    // Estado comum: posição e orientação (graus). yaw = 0 olha para -Z; yaw > 0 vira à direita.
    Vec3 position_;
    float yaw_ = 0, pitch_ = 0;

    // Modo livre: valores-alvo que a orientação/velocidade perseguem suavemente
    float targetYaw_ = 0, targetPitch_ = 0;
    Vec3 velocity_;

    // Modo órbita: coordenadas esféricas em volta do alvo
    Vec3 orbitTarget_{0, 1, 0};
    Vec3 smoothTarget_{0, 1, 0};
    float azimuth_ = 0, elevation_ = 0, distance_ = 5;
    float targetAzimuth_ = 0, targetElevation_ = 0, targetDistance_ = 5;

    // Transição suave de orientação ao passar do modo livre para a órbita
    float blend_ = 1;
    float blendFromYaw_ = 0, blendFromPitch_ = 0;

    // Projeção
    float fov_ = 60, targetFov_ = 60;
    float near_ = 0.1f, far_ = 100.0f;
};
