#include "Model.h"

#include <cstddef>
#include <cstdio>
#include <fstream>
#include <sstream>

Model::Model(const std::string& path) {
    std::vector<Vertex> vertices;
    std::vector<unsigned int> indices;
    loadOBJ(path, vertices, indices);

    indexCount_ = static_cast<GLsizei>(indices.size());
    if (indexCount_ == 0) return;

    glGenVertexArrays(1, &vao_);
    glGenBuffers(1, &vbo_);
    glGenBuffers(1, &ebo_);

    glBindVertexArray(vao_);

    glBindBuffer(GL_ARRAY_BUFFER, vbo_);
    glBufferData(GL_ARRAY_BUFFER, vertices.size() * sizeof(Vertex), vertices.data(), GL_STATIC_DRAW);

    glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, ebo_);
    glBufferData(GL_ELEMENT_ARRAY_BUFFER, indices.size() * sizeof(unsigned int), indices.data(), GL_STATIC_DRAW);

    // Location 0: Posição (vec3)
    glEnableVertexAttribArray(0);
    glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, sizeof(Vertex), (void*)offsetof(Vertex, position));

    // Location 1: Normal (vec3)
    glEnableVertexAttribArray(1);
    glVertexAttribPointer(1, 3, GL_FLOAT, GL_FALSE, sizeof(Vertex), (void*)offsetof(Vertex, normal));

    // Location 2: Coordenadas de textura (vec2)
    glEnableVertexAttribArray(2);
    glVertexAttribPointer(2, 2, GL_FLOAT, GL_FALSE, sizeof(Vertex), (void*)offsetof(Vertex, texCoords));

    glBindVertexArray(0);
}

Model::~Model() {
    if (ebo_) glDeleteBuffers(1, &ebo_);
    if (vbo_) glDeleteBuffers(1, &vbo_);
    if (vao_) glDeleteVertexArrays(1, &vao_);
}

void Model::loadOBJ(const std::string& path, std::vector<Vertex>& vertices, std::vector<unsigned int>& indices) {
    std::ifstream file(path);
    if (!file.is_open()) {
        std::fprintf(stderr, "[Model] Erro ao abrir arquivo: %s\n", path.c_str());
        return;
    }

    std::vector<Vec3> tempPositions;
    std::vector<Vec2> tempTexCoords;
    std::vector<Vec3> tempNormals;

    std::string line;
    while (std::getline(file, line)) {
        std::istringstream iss(line);
        std::string prefix;
        iss >> prefix;

        if (prefix == "v") {
            Vec3 p;
            iss >> p.x >> p.y >> p.z;
            tempPositions.push_back(p);
        } else if (prefix == "vt") {
            Vec2 t;
            iss >> t.x >> t.y;
            tempTexCoords.push_back(t);
        } else if (prefix == "vn") {
            Vec3 n;
            iss >> n.x >> n.y >> n.z;
            tempNormals.push_back(n);
        } else if (prefix == "f") {
            std::string token;
            for (int i = 0; i < 3; ++i) {
                if (!(iss >> token)) break;
                unsigned int vIdx = 0, vtIdx = 0, vnIdx = 0;
                if (std::sscanf(token.c_str(), "%u/%u/%u", &vIdx, &vtIdx, &vnIdx) != 3) {
                    if (std::sscanf(token.c_str(), "%u//%u", &vIdx, &vnIdx) != 2) {
                        std::sscanf(token.c_str(), "%u/%u", &vIdx, &vtIdx);
                    }
                }

                Vertex vert{};
                if (vIdx > 0 && vIdx <= tempPositions.size()) vert.position = tempPositions[vIdx - 1];
                if (vtIdx > 0 && vtIdx <= tempTexCoords.size()) vert.texCoords = tempTexCoords[vtIdx - 1];
                if (vnIdx > 0 && vnIdx <= tempNormals.size()) vert.normal = tempNormals[vnIdx - 1];

                vertices.push_back(vert);
                indices.push_back(static_cast<unsigned int>(vertices.size() - 1));
            }
        }
    }
}

void Model::draw(GLuint program) const {
    (void)program;
    if (vao_ == 0 || indexCount_ == 0) return;
    glBindVertexArray(vao_);
    glDrawElements(GL_TRIANGLES, indexCount_, GL_UNSIGNED_INT, nullptr);
    glBindVertexArray(0);
}