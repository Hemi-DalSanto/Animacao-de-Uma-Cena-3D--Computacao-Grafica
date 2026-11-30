#include "Animation.h"

#include <algorithm>
#include <cmath>

#include "CharacterRig.h"

namespace {
constexpr float kTau = 2.0f * kPi;

// Quanto o quadril desce quando a perna gira "angle" graus a partir da vertical:
// assim o pé de apoio continua encostando no chão enquanto anda.
float hipDrop(float angle) { return kLegLength * (1.0f - std::cos(radians(angle))); }

Pose idle(float t) {
    Pose p;
    float breath = std::sin(kTau * 0.5f * t);  // respira a cada 2 s
    p[Part::Body].offset.y = 0.015f * breath;
    p[Part::Body].rotation.z = 1.5f * std::sin(kTau * 0.25f * t);
    p[Part::ArmL].rotation = {4.0f * std::sin(kTau * 0.5f * t + 1.0f), 0, 6.0f + 3.0f * breath};
    p[Part::ArmR].rotation = {4.0f * std::sin(kTau * 0.5f * t + 2.0f), 0, -(6.0f + 3.0f * breath)};
    return p;
}

Pose walk(float t) {
    Pose p;
    float s = std::sin(kTau * 1.1f * t);  // 1,1 passadas por segundo
    float legAngle = 28.0f * s;
    // Perna esquerda vai para a frente (X < 0) enquanto o braço esquerdo vai para trás
    p[Part::LegL].rotation.x = -legAngle;
    p[Part::LegR].rotation.x = legAngle;
    p[Part::ArmL].rotation = {32.0f * s, 0, 6.0f};
    p[Part::ArmR].rotation = {-32.0f * s, 0, -6.0f};
    p[Part::Body].rotation = {3.0f, 6.0f * s, 0};  // leve inclinação para a frente + balanço
    p[Part::Root].offset.y = -hipDrop(legAngle);
    return p;
}

Pose dance(float t) {
    Pose p;
    float beat = std::sin(kTau * 2.0f * t);  // 2 batidas por segundo
    float sway = std::sin(kTau * 1.0f * t);
    p[Part::Root].offset.y = 0.1f * std::max(0.0f, beat);  // pulinho a cada batida
    p[Part::Root].rotation.y = 20.0f * std::sin(kTau * 0.5f * t);
    p[Part::Body].rotation.z = 8.0f * sway;
    p[Part::ArmL].rotation.z = 110.0f + 35.0f * beat;
    p[Part::ArmR].rotation.z = -(110.0f - 35.0f * beat);
    p[Part::LegL].rotation.z = 12.0f * std::max(0.0f, sway);
    p[Part::LegR].rotation.z = -12.0f * std::max(0.0f, -sway);
    return p;
}

Pose wave(float t) {
    Pose p = idle(t);
    // Braço direito levantado, abanando de um lado para o outro
    p[Part::ArmR].rotation = {-10.0f, 0, -150.0f + 20.0f * std::sin(kTau * 1.5f * t)};
    p[Part::Body].rotation.z = 3.0f;
    return p;
}

Pose stroll(float t) {
    Pose p = walk(t);
    // Anda em círculo. O centro fica em (-R, 0, 0) para o passeio começar na origem
    // olhando para +Z. É a matriz Model da raiz que leva o personagem pelo mundo.
    float theta = radians(kStrollDegreesPerSecond) * t;
    p[Part::Root].offset.x = kStrollRadius * std::cos(theta) - kStrollRadius;
    p[Part::Root].offset.z = kStrollRadius * std::sin(theta);
    p[Part::Root].rotation.y = wrapDegrees(-degrees(theta));  // vira na direção do movimento
    return p;
}
}  // namespace

Pose blendPoses(const Pose& a, const Pose& b, float w) {
    Pose r;
    for (int i = 0; i < kPartCount; ++i) {
        r.parts[i].offset = lerp(a.parts[i].offset, b.parts[i].offset, w);
        r.parts[i].rotation = lerp(a.parts[i].rotation, b.parts[i].rotation, w);
    }
    return r;
}

const char* clipName(Clip c) {
    switch (c) {
        case Clip::Neutral: return "pose neutra";
        case Clip::Idle: return "parado";
        case Clip::Walk: return "andando";
        case Clip::Dance: return "dançando";
        case Clip::Wave: return "acenando";
        case Clip::Stroll: return "passeando";
        default: return "?";
    }
}

Pose evaluateClip(Clip c, float t) {
    switch (c) {
        case Clip::Idle: return idle(t);
        case Clip::Walk: return walk(t);
        case Clip::Dance: return dance(t);
        case Clip::Wave: return wave(t);
        case Clip::Stroll: return stroll(t);
        default: return Pose{};
    }
}

void Animator::play(Clip c, float fadeSeconds) {
    if (c == current_) return;
    previous_ = current_;
    prevTime_ = time_;
    current_ = c;
    time_ = 0;  // cada clipe começa do início
    fadeDuration_ = std::max(fadeSeconds, 0.001f);
    fade_ = 0;
}

void Animator::update(float dt) {
    float step = paused_ ? 0.0f : dt * speed_;
    time_ += step;
    prevTime_ += step;
    // O crossfade usa o tempo real, então termina mesmo com a animação pausada.
    if (fade_ < 1.0f) fade_ = std::min(1.0f, fade_ + dt / fadeDuration_);
}

Pose Animator::pose() const {
    Pose cur = evaluateClip(current_, time_);
    if (fade_ >= 1.0f) return cur;
    return blendPoses(evaluateClip(previous_, prevTime_), cur, smoothstep01(fade_));
}

void Animator::scaleSpeed(float factor) { speed_ = clampf(speed_ * factor, 0.1f, 4.0f); }
