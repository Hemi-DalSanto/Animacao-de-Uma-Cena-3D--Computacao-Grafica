#pragma once
// Montagem do personagem: quais .obj formam o boneco, quem é pai de quem e onde ficam
// as juntas (pivôs). Como o .obj não guarda ossos (Armature), cada peça é exportada
// separada e a "articulação" é feita aqui, multiplicando as matrizes de cada peça.
//
// Quando o modelo do Blender chegar, normalmente só este arquivo muda:
// ajuste os pivôs e as cores (como tirar os pivôs do Blender: assets/LEIA-ME.md).
#include "Animation.h"
#include "math3d.h"

struct PartSpec {
    const char* name;     // nome do nó na cena
    const char* objFile;  // caminho relativo à pasta do projeto
    const char* parent;   // nome do nó pai
    Part channel;         // canal de animação que move a peça (Part::None = fixa no pai)
    Vec3 pivot;           // junta (ombro, quadril...) nas coordenadas do .obj
    Vec4 color;           // cor enviada em uColor (o modelo pode trocar pela do .mtl)
    bool optional;        // peça decorativa: se o .obj não existir, não aparece
    Vec3 boxCenter;       // caixa provisória desenhada enquanto o .obj não existe
    Vec3 boxSize;
};

// Medidas em unidades do .obj (exportar do Blender com Y para cima, olhando para +Z,
// pés em Y = 0). As caixas provisórias usam as mesmas medidas.
constexpr float kCharacterScale = 1.0f;  // escala geral do personagem na cena
constexpr float kFocusHeight = 0.9f;     // altura que a câmera de órbita mira
constexpr float kLegLength = 0.5f;       // do quadril ao pé (usado para o pé não afundar ao andar)
constexpr float kStrollRadius = 2.0f;    // raio do passeio em círculo
constexpr float kStrollDegreesPerSecond = 25.0f;

// Os nós "personagem" (posição/escala na cena) e "raiz" (canal Part::Root) são criados
// pela Scene antes destas peças. A ordem importa: o pai tem que vir antes do filho.
inline const PartSpec kCharacterParts[] = {
    // nome        arquivo                  pai      canal       pivô (junta)          cor
    {"corpo",     "assets/corpo.obj",     "raiz",  Part::Body, {0.0f, 0.5f, 0.0f},   {0.78f, 0.80f, 0.82f, 1},
     false, {0.0f, 1.05f, 0.0f}, {0.9f, 1.1f, 0.55f}},
    {"braco_esq", "assets/braco_esq.obj", "corpo", Part::ArmL, {0.5f, 1.3f, 0.0f},   {0.95f, 0.60f, 0.25f, 1},
     false, {0.53f, 1.0f, 0.0f}, {0.1f, 0.6f, 0.1f}},
    {"braco_dir", "assets/braco_dir.obj", "corpo", Part::ArmR, {-0.5f, 1.3f, 0.0f},  {0.30f, 0.55f, 0.95f, 1},
     false, {-0.53f, 1.0f, 0.0f}, {0.1f, 0.6f, 0.1f}},
    {"perna_esq", "assets/perna_esq.obj", "raiz",  Part::LegL, {0.22f, 0.5f, 0.0f},  {0.95f, 0.60f, 0.25f, 1},
     false, {0.22f, 0.25f, 0.0f}, {0.12f, 0.5f, 0.12f}},
    {"perna_dir", "assets/perna_dir.obj", "raiz",  Part::LegR, {-0.22f, 0.5f, 0.0f}, {0.30f, 0.55f, 0.95f, 1},
     false, {-0.22f, 0.25f, 0.0f}, {0.12f, 0.5f, 0.12f}},
    // Peças decorativas presas ao corpo (rosto em relevo, botões...). Opcionais.
    {"rosto",     "assets/rosto.obj",     "corpo", Part::None, {0, 0, 0},            {0.10f, 0.10f, 0.12f, 1},
     true, {}, {}},
    {"detalhes",  "assets/detalhes.obj",  "corpo", Part::None, {0, 0, 0},            {0.90f, 0.85f, 0.30f, 1},
     true, {}, {}},
};
