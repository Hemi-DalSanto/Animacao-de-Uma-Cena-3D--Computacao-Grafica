#pragma once
#include <cstddef>
#include "Animation.h"
#include "math3d.h"

struct PartSpec {
    const char* name;
    const char* objFile;
    const char* parent;
    Part channel;
    Vec3 pivot;
    Vec4 color;

    bool optional = false;
    Vec3 boxCenter{};
    Vec3 boxSize{};
};

inline constexpr float kCharacterScale = 1.0f;
inline constexpr float kLegLength = 0.49f;
inline constexpr float kFocusHeight = 1.05f;
inline constexpr float kStrollRadius = 2.5f;
inline constexpr float kStrollDegreesPerSecond = 25.0f;

inline const PartSpec kCharacterParts[] = {
    {"corpo",         "assets/corpo.obj",         "raiz",  Part::Body, {-0.123f, 0.5518f, 0.1278f},  {0.31f, 0.78f, 0.69f, 1.0f},
     false, {0.0f, 1.05f, 0.0f}, {0.9f, 1.1f, 0.55f}},
    {"braco_esq",     "assets/braco_esq.obj",     "corpo", Part::ArmL, {0.3946f, 1.4555f, 0.0409f},  {0.25f, 0.65f, 0.60f, 1.0f},
     false, {0.53f, 1.0f, 0.0f}, {0.1f, 0.6f, 0.1f}},
    {"braco_dir",     "assets/braco_dir.obj",     "corpo", Part::ArmR, {-0.6974f, 1.4939f, 0.0079f}, {0.25f, 0.65f, 0.60f, 1.0f},
     false, {-0.53f, 1.0f, 0.0f}, {0.1f, 0.6f, 0.1f}},
    {"perna_esq",     "assets/perna_esq.obj",     "raiz",  Part::LegL, {0.0919f, 0.4952f, 0.0034f},  {0.25f, 0.55f, 0.54f, 1.0f},
     false, {0.22f, 0.25f, 0.0f}, {0.12f, 0.5f, 0.12f}},
    {"perna_dir",     "assets/perna_dir.obj",     "raiz",  Part::LegR, {-0.399f, 0.4874f, -0.0036f}, {0.25f, 0.55f, 0.54f, 1.0f},
     false, {-0.22f, 0.25f, 0.0f}, {0.12f, 0.5f, 0.12f}},
    {"rosto",         "assets/rosto.obj",         "corpo", Part::None, {0.0f, 0.0f, 0.0f},           {0.76f, 0.96f, 0.82f, 1.0f},
     true, {}, {}},
    {"expressao",     "assets/expressao.obj",     "corpo", Part::None, {0.0f, 0.0f, 0.0f},           {0.05f, 0.05f, 0.05f, 1.0f},
     true, {}, {}},

    // Botões individuais com as cores da referência do BMO
    {"btn_fita",      "assets/btn_fita.obj",      "corpo", Part::None, {0.0f, 0.0f, 0.0f},           {0.06f, 0.22f, 0.16f, 1.0f},
     true, {}, {}},
    {"btn_azul",      "assets/btn_azul.obj",      "corpo", Part::None, {0.0f, 0.0f, 0.0f},           {0.05f, 0.12f, 0.62f, 1.0f},
     true, {}, {}},
    {"btn_cruz",      "assets/btn_cruz.obj",      "corpo", Part::None, {0.0f, 0.0f, 0.0f},           {0.98f, 0.82f, 0.05f, 1.0f},
     true, {}, {}},
    {"btn_triangulo", "assets/btn_triangulo.obj", "corpo", Part::None, {0.0f, 0.0f, 0.0f},           {0.05f, 0.85f, 0.92f, 1.0f},
     true, {}, {}},
    {"btn_verde",     "assets/btn_verde.obj",     "corpo", Part::None, {0.0f, 0.0f, 0.0f},           {0.10f, 0.88f, 0.15f, 1.0f},
     true, {}, {}},
    {"btn_rosa",      "assets/btn_rosa.obj",      "corpo", Part::None, {0.0f, 0.0f, 0.0f},           {0.95f, 0.08f, 0.45f, 1.0f},
     true, {}, {}},
};

inline constexpr std::size_t kCharacterPartCount = sizeof(kCharacterParts) / sizeof(kCharacterParts[0]);