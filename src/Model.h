#pragma once
#include <string>
#include <vector>

#include "Renderable.h"
#include "gl.h"
#include "math3d.h"

struct Vec2 {
    float x = 0.0f, y = 0.0f;
};

struct Vertex {
    Vec3 position;
    Vec3 normal;
    Vec2 texCoords;
};

class Model : public Renderable {
public:
    explicit Model(const std::string& path);
    ~Model() override;

    void draw(GLuint program) const override;

private:
    GLuint vao_ = 0;
    GLuint vbo_ = 0;
    GLuint ebo_ = 0;
    GLsizei indexCount_ = 0;

    void loadOBJ(const std::string& path, std::vector<Vertex>& vertices, std::vector<unsigned int>& indices);
};