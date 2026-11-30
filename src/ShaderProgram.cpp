#include "ShaderProgram.h"

#include <cstdio>
#include <fstream>
#include <sstream>
#include <vector>

static bool readFile(const std::string& path, std::string& out) {
    std::ifstream f(path, std::ios::binary);
    if (!f) return false;
    std::stringstream ss;
    ss << f.rdbuf();
    out = ss.str();
    return true;
}

static GLuint compile(GLenum type, const std::string& source, const std::string& path) {
    GLuint shader = glCreateShader(type);
    const char* src = source.c_str();
    glShaderSource(shader, 1, &src, nullptr);
    glCompileShader(shader);
    GLint ok = 0;
    glGetShaderiv(shader, GL_COMPILE_STATUS, &ok);
    if (!ok) {
        GLint len = 0;
        glGetShaderiv(shader, GL_INFO_LOG_LENGTH, &len);
        std::vector<char> log(len > 1 ? len : 1);
        glGetShaderInfoLog(shader, (GLsizei)log.size(), nullptr, log.data());
        std::fprintf(stderr, "[shader] erro ao compilar %s:\n%s\n", path.c_str(), log.data());
        glDeleteShader(shader);
        return 0;
    }
    return shader;
}

ShaderProgram::~ShaderProgram() {
    if (id_) glDeleteProgram(id_);
}

bool ShaderProgram::load(const std::string& vertPath, const std::string& fragPath) {
    std::string vsrc, fsrc;
    if (!readFile(vertPath, vsrc)) {
        std::fprintf(stderr, "[shader] não abriu %s\n", vertPath.c_str());
        return false;
    }
    if (!readFile(fragPath, fsrc)) {
        std::fprintf(stderr, "[shader] não abriu %s\n", fragPath.c_str());
        return false;
    }

    GLuint vs = compile(GL_VERTEX_SHADER, vsrc, vertPath);
    GLuint fs = compile(GL_FRAGMENT_SHADER, fsrc, fragPath);
    if (!vs || !fs) {
        if (vs) glDeleteShader(vs);
        if (fs) glDeleteShader(fs);
        return false;
    }

    GLuint program = glCreateProgram();
    glAttachShader(program, vs);
    glAttachShader(program, fs);
    glLinkProgram(program);
    glDeleteShader(vs);
    glDeleteShader(fs);

    GLint ok = 0;
    glGetProgramiv(program, GL_LINK_STATUS, &ok);
    if (!ok) {
        GLint len = 0;
        glGetProgramiv(program, GL_INFO_LOG_LENGTH, &len);
        std::vector<char> log(len > 1 ? len : 1);
        glGetProgramInfoLog(program, (GLsizei)log.size(), nullptr, log.data());
        std::fprintf(stderr, "[shader] erro ao ligar %s + %s:\n%s\n", vertPath.c_str(), fragPath.c_str(),
                     log.data());
        glDeleteProgram(program);
        return false;
    }

    if (id_) glDeleteProgram(id_);
    id_ = program;
    return true;
}

void ShaderProgram::setMat4(const char* name, const Mat4& m) const {
    glUniformMatrix4fv(glGetUniformLocation(id_, name), 1, GL_FALSE, m.data());
}

void ShaderProgram::setMat3(const char* name, const Mat3& m) const {
    glUniformMatrix3fv(glGetUniformLocation(id_, name), 1, GL_FALSE, m.data());
}

void ShaderProgram::setVec3(const char* name, const Vec3& v) const {
    glUniform3f(glGetUniformLocation(id_, name), v.x, v.y, v.z);
}

void ShaderProgram::setVec4(const char* name, const Vec4& v) const {
    glUniform4f(glGetUniformLocation(id_, name), v.x, v.y, v.z, v.w);
}

void ShaderProgram::setFloat(const char* name, float v) const {
    glUniform1f(glGetUniformLocation(id_, name), v);
}
