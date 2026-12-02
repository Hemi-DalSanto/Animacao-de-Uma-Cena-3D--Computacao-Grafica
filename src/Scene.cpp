#include "Scene.h"

#include <cstdio>

#include "CharacterRig.h"
#include "Paths.h"
#include "Primitives.h"
#include "Model.h"

// ===== Ponto de integração com o Aluno 2 =====
// Quando a classe Model (leitor de .obj com VAO/VBO/EBO) existir, inclua "Model.h"
// e troque o corpo desta função por:
//     return std::make_unique<Model>(path);
// Model precisa herdar de Renderable (ver Renderable.h). Enquanto esta função
// devolver nullptr, a cena desenha caixas provisórias no lugar das peças.
static std::unique_ptr<Renderable> loadModel(const std::string& path) {
    (void)path;
    return std::make_unique<Model>(path);
}

int Scene::addNode(SceneNode node) {
    nodes_.push_back(std::move(node));
    return (int)nodes_.size() - 1;
}

int Scene::findNode(const std::string& name) const {
    for (int i = 0; i < (int)nodes_.size(); ++i)
        if (nodes_[i].name == name) return i;
    return -1;
}

void Scene::build() {
    nodes_.clear();

    // Ambiente: chão (caixa fina com o topo em y = 0) e uma grade para dar noção de movimento
    SceneNode floor;
    floor.name = "chao";
    floor.mesh = PrimitiveMesh::box({0, -0.05f, 0}, {30, 0.1f, 30});
    floor.color = {0.50f, 0.55f, 0.50f, 1};
    addNode(std::move(floor));

    SceneNode grid;
    grid.name = "grade";
    grid.mesh = PrimitiveMesh::grid(15, 30, 0.003f);
    grid.color = {0.70f, 0.75f, 0.70f, 1};
    addNode(std::move(grid));

    // Personagem: "personagem" posiciona e escala na cena; "raiz" é o que a animação
    // move pelo mundo (passeio, pulinhos). As peças ficam penduradas nela.
    SceneNode character;
    character.name = "personagem";
    character.scale = {kCharacterScale, kCharacterScale, kCharacterScale};
    int characterNode = addNode(std::move(character));

    SceneNode root;
    root.name = "raiz";
    root.parent = characterNode;
    root.channel = Part::Root;
    rootNode_ = addNode(std::move(root));

    for (const PartSpec& spec : kCharacterParts) {
        int parent = findNode(spec.parent);
        if (parent < 0) {
            std::fprintf(stderr, "[cena] %s: pai '%s' não existe, peça ignorada\n", spec.name, spec.parent);
            continue;
        }

        std::string path = resourcePath(spec.objFile);
        std::unique_ptr<Renderable> mesh;
        if (fileExists(path)) {
            mesh = loadModel(path);
            if (!mesh)
                std::printf("[cena] %-10s %s existe, mas loadModel() ainda não lê .obj\n", spec.name, spec.objFile);
            else
                std::printf("[cena] %-10s carregado de %s\n", spec.name, spec.objFile);
        }
        if (!mesh) {
            if (spec.optional) continue;
            mesh = PrimitiveMesh::box(spec.boxCenter, spec.boxSize);
            std::printf("[cena] %-10s caixa provisória (sem %s)\n", spec.name, spec.objFile);
        }

        SceneNode node;
        node.name = spec.name;
        node.parent = parent;
        node.mesh = std::move(mesh);
        node.color = spec.color;
        node.pivot = spec.pivot;
        node.channel = spec.channel;
        addNode(std::move(node));
    }

    updateWorldMatrices();
}

void Scene::update(float dt) {
    time_ += dt;
    animator_.update(dt);

    Pose pose = animator_.pose();
    for (SceneNode& n : nodes_) {
        if (n.channel == Part::None) continue;
        n.offset = pose[n.channel].offset;
        n.rotation = pose[n.channel].rotation;
    }
    updateWorldMatrices();
}

void Scene::updateWorldMatrices() {
    for (SceneNode& n : nodes_) {
        // Gira em volta da junta: leva o pivô para a origem, gira/escala e devolve.
        // Lida da direita para a esquerda: T(-pivô) → S → Rz → Rx → Ry → T(pivô + deslocamento)
        Mat4 local = translate(n.offset + n.pivot) * rotateY(n.rotation.y) * rotateX(n.rotation.x) *
                     rotateZ(n.rotation.z) * scale(n.scale) * translate(-n.pivot);
        // Hierarquia: o filho herda tudo o que o pai fez (o braço acompanha o corpo).
        n.world = n.parent >= 0 ? nodes_[n.parent].world * local : local;
    }
}

void Scene::draw(const ShaderProgram& shader, const Mat4& view, const Mat4& projection, const Vec3& eye) const {
    shader.use();
    shader.setMat4("uView", view);
    shader.setMat4("uProjection", projection);
    shader.setVec3("uViewPos", eye);
    shader.setFloat("uTime", time_);
    shader.setVec3("uLightPos", {3.0f, 5.0f, 4.0f});
    shader.setVec3("uLightColor", {1.0f, 1.0f, 1.0f});
    shader.setFloat("uAmbientStrength", 0.30f);
    // Aluno 2: uniforms de luz (direção/posição, cor, força da ambiente) podem ser enviados aqui.

    for (const SceneNode& n : nodes_) {
        if (!n.mesh) continue;
        shader.setMat4("uModel", n.world);
        shader.setMat3("uNormalMatrix", normalMatrix(n.world));
        shader.setVec4("uColor", n.color);
        n.mesh->draw(shader.id());
    }
}

Vec3 Scene::focusPoint() const {
    // Segue a raiz no chão (x, z), mas não os pulinhos (y): a câmera não fica sacudindo.
    const SceneNode& root = nodes_[rootNode_];
    return nodes_[root.parent].world.transformPoint({root.offset.x, kFocusHeight, root.offset.z});
}
