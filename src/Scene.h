#pragma once
#include <memory>
#include <string>
#include <vector>

#include "Animation.h"
#include "Renderable.h"
#include "ShaderProgram.h"
#include "math3d.h"

// Um nó da cena: uma peça (ou um grupo vazio) com transformação relativa ao pai.
struct SceneNode {
    std::string name;
    int parent = -1;                   // índice do pai em Scene::nodes_ (-1 = mundo)
    std::unique_ptr<Renderable> mesh;  // pode ser nulo (nó só de agrupamento)
    Vec4 color{1, 1, 1, 1};
    Vec3 pivot;                        // ponto em volta do qual a peça gira (junta)
    Part channel = Part::None;         // canal de animação que move este nó

    // Transformação local atual (vem da animação a cada quadro)
    Vec3 offset;
    Vec3 rotation;  // graus em X, Y, Z
    Vec3 scale{1, 1, 1};

    Mat4 world = Mat4::identity();     // matriz Model final (mundo), recalculada todo quadro
};

// Cena hierárquica: chão + personagem articulado. Calcula a matriz Model de cada
// peça (Model = Model_do_pai × Local) e desenha tudo com o shader ativo.
class Scene {
public:
    void build();
    void update(float dt);
    void draw(const ShaderProgram& shader, const Mat4& view, const Mat4& projection, const Vec3& eye) const;

    Animator& animator() { return animator_; }
    const Animator& animator() const { return animator_; }

    // Ponto que a câmera de órbita deve seguir (o personagem, mesmo passeando).
    Vec3 focusPoint() const;

private:
    int addNode(SceneNode node);
    int findNode(const std::string& name) const;
    void updateWorldMatrices();

    std::vector<SceneNode> nodes_;  // pais sempre antes dos filhos
    Animator animator_;
    int rootNode_ = -1;
    float time_ = 0;
};
