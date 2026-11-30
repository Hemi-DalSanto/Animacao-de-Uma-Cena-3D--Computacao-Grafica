#include "Primitives.h"

PrimitiveMesh::PrimitiveMesh(const std::vector<float>& vertices, const std::vector<unsigned>& indices,
                             GLenum mode)
    : indexCount_((GLsizei)indices.size()), mode_(mode) {
    glGenVertexArrays(1, &vao_);
    glGenBuffers(1, &vbo_);
    glGenBuffers(1, &ebo_);

    glBindVertexArray(vao_);
    glBindBuffer(GL_ARRAY_BUFFER, vbo_);
    glBufferData(GL_ARRAY_BUFFER, vertices.size() * sizeof(float), vertices.data(), GL_STATIC_DRAW);
    glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, ebo_);
    glBufferData(GL_ELEMENT_ARRAY_BUFFER, indices.size() * sizeof(unsigned), indices.data(), GL_STATIC_DRAW);

    const GLsizei stride = 6 * sizeof(float);
    glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, stride, (void*)0);
    glEnableVertexAttribArray(0);
    glVertexAttribPointer(1, 3, GL_FLOAT, GL_FALSE, stride, (void*)(3 * sizeof(float)));
    glEnableVertexAttribArray(1);
    glBindVertexArray(0);
}

PrimitiveMesh::~PrimitiveMesh() {
    glDeleteBuffers(1, &ebo_);
    glDeleteBuffers(1, &vbo_);
    glDeleteVertexArrays(1, &vao_);
}

void PrimitiveMesh::draw(GLuint) const {
    glBindVertexArray(vao_);
    glDrawElements(mode_, indexCount_, GL_UNSIGNED_INT, nullptr);
    glBindVertexArray(0);
}

std::unique_ptr<PrimitiveMesh> PrimitiveMesh::box(const Vec3& center, const Vec3& size) {
    // Cada face tem a própria normal e 4 cantos em sentido anti-horário vistos de fora.
    struct Face {
        Vec3 normal;
        Vec3 corners[4];
    };
    const Face faces[6] = {
        {{1, 0, 0}, {{1, -1, 1}, {1, -1, -1}, {1, 1, -1}, {1, 1, 1}}},
        {{-1, 0, 0}, {{-1, -1, -1}, {-1, -1, 1}, {-1, 1, 1}, {-1, 1, -1}}},
        {{0, 1, 0}, {{-1, 1, 1}, {1, 1, 1}, {1, 1, -1}, {-1, 1, -1}}},
        {{0, -1, 0}, {{-1, -1, -1}, {1, -1, -1}, {1, -1, 1}, {-1, -1, 1}}},
        {{0, 0, 1}, {{-1, -1, 1}, {1, -1, 1}, {1, 1, 1}, {-1, 1, 1}}},
        {{0, 0, -1}, {{1, -1, -1}, {-1, -1, -1}, {-1, 1, -1}, {1, 1, -1}}},
    };
    Vec3 half = size * 0.5f;
    std::vector<float> v;
    std::vector<unsigned> idx;
    for (const Face& f : faces) {
        unsigned base = (unsigned)(v.size() / 6);
        for (const Vec3& c : f.corners) {
            v.insert(v.end(), {center.x + c.x * half.x, center.y + c.y * half.y, center.z + c.z * half.z,
                               f.normal.x, f.normal.y, f.normal.z});
        }
        idx.insert(idx.end(), {base, base + 1, base + 2, base, base + 2, base + 3});
    }
    return std::unique_ptr<PrimitiveMesh>(new PrimitiveMesh(v, idx, GL_TRIANGLES));
}

std::unique_ptr<PrimitiveMesh> PrimitiveMesh::grid(float halfSize, int divisions, float y) {
    std::vector<float> v;
    std::vector<unsigned> idx;
    float step = 2.0f * halfSize / (float)divisions;
    auto addLine = [&](Vec3 a, Vec3 b) {
        unsigned base = (unsigned)(v.size() / 6);
        v.insert(v.end(), {a.x, a.y, a.z, 0, 1, 0, b.x, b.y, b.z, 0, 1, 0});
        idx.insert(idx.end(), {base, base + 1});
    };
    for (int i = 0; i <= divisions; ++i) {
        float t = -halfSize + step * (float)i;
        addLine({t, y, -halfSize}, {t, y, halfSize});
        addLine({-halfSize, y, t}, {halfSize, y, t});
    }
    return std::unique_ptr<PrimitiveMesh>(new PrimitiveMesh(v, idx, GL_LINES));
}
