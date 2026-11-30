#pragma once
#include <memory>
#include <vector>

#include "Renderable.h"
#include "math3d.h"

// Formas simples geradas no código: o chão da cena e as caixas provisórias que
// seguram o lugar das peças enquanto os .obj do Blender não estão prontos.
// Usa o mesmo layout de vértices dos modelos (posição + normal).
class PrimitiveMesh : public Renderable {
public:
    static std::unique_ptr<PrimitiveMesh> box(const Vec3& center, const Vec3& size);
    static std::unique_ptr<PrimitiveMesh> grid(float halfSize, int divisions, float y);

    ~PrimitiveMesh() override;
    PrimitiveMesh(const PrimitiveMesh&) = delete;
    PrimitiveMesh& operator=(const PrimitiveMesh&) = delete;

    void draw(GLuint program) const override;

private:
    PrimitiveMesh(const std::vector<float>& vertices, const std::vector<unsigned>& indices, GLenum mode);

    GLuint vao_ = 0, vbo_ = 0, ebo_ = 0;
    GLsizei indexCount_ = 0;
    GLenum mode_ = GL_TRIANGLES;
};
