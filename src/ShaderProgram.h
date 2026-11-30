#pragma once
#include <string>

#include "gl.h"
#include "math3d.h"

// Compila e liga um par vertex/fragment shader lido de arquivo e envia uniforms.
// (O conteúdo dos .vert/.frag com a iluminação é do Aluno 2; esta classe só os carrega.)
class ShaderProgram {
public:
    ShaderProgram() = default;
    ~ShaderProgram();
    ShaderProgram(const ShaderProgram&) = delete;
    ShaderProgram& operator=(const ShaderProgram&) = delete;

    bool load(const std::string& vertPath, const std::string& fragPath);
    void use() const { glUseProgram(id_); }
    GLuint id() const { return id_; }

    // Uniform que não existe no shader (location -1) é ignorado pelo OpenGL, sem erro.
    void setMat4(const char* name, const Mat4& m) const;
    void setMat3(const char* name, const Mat3& m) const;
    void setVec3(const char* name, const Vec3& v) const;
    void setVec4(const char* name, const Vec4& v) const;
    void setFloat(const char* name, float v) const;

private:
    GLuint id_ = 0;
};
