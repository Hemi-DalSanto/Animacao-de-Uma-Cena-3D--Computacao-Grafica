#pragma once
#include "math3d.h"

// Canais de animação: cada peça móvel do personagem segue um deles.
// None = peça fixa no pai (ex.: rosto, botões: vão junto com o corpo).
enum class Part { None = -1, Root, Body, ArmL, ArmR, LegL, LegR, Count };
constexpr int kPartCount = (int)Part::Count;

// Deslocamento e rotação (graus em X, Y, Z) de uma peça em relação à pose de repouso.
// Convenção do modelo: olha para +Z, Y para cima, braço esquerdo do personagem em +X.
//   rotação X > 0: o topo da peça vai para a frente (+Z); num braço pendurado, a mão vai para trás.
//   rotação Z > 0: no braço esquerdo, levanta o braço para o lado (no direito, use Z < 0).
struct PartPose {
    Vec3 offset;
    Vec3 rotation;
};

struct Pose {
    PartPose parts[kPartCount];
    PartPose& operator[](Part p) { return parts[(int)p]; }
    const PartPose& operator[](Part p) const { return parts[(int)p]; }
};

Pose blendPoses(const Pose& a, const Pose& b, float w);

// Animações ("clipes") disponíveis. Cada uma é uma função do tempo.
enum class Clip { Neutral, Idle, Walk, Dance, Wave, Stroll, Count };
const char* clipName(Clip c);
Pose evaluateClip(Clip c, float t);

// Toca um clipe por vez; ao trocar, faz uma transição suave (crossfade) entre o
// clipe anterior e o novo, para as peças não pularem de posição.
class Animator {
public:
    void play(Clip c, float fadeSeconds = 0.5f);
    void update(float dt);
    Pose pose() const;

    Clip clip() const { return current_; }
    float time() const { return time_; }
    bool paused() const { return paused_; }
    float speed() const { return speed_; }
    void togglePause() { paused_ = !paused_; }
    void scaleSpeed(float factor);

private:
    Clip current_ = Clip::Idle;
    Clip previous_ = Clip::Neutral;
    float time_ = 0;      // tempo dentro do clipe atual
    float prevTime_ = 0;  // tempo do clipe anterior (continua correndo durante o crossfade)
    float fade_ = 1;      // 0 → 1 durante a transição
    float fadeDuration_ = 0.5f;
    float speed_ = 1;
    bool paused_ = false;
};
