#pragma once
// Matemática 3D mínima usada no pipeline modelo → mundo → câmera → projeção.
// As matrizes ficam em "column-major", o mesmo formato que o OpenGL espera:
// m[coluna][linha]. Assim dá para enviar direto com glUniformMatrix4fv(..., GL_FALSE, ...).
#include <cmath>

constexpr float kPi = 3.14159265358979f;

inline float radians(float graus) { return graus * kPi / 180.0f; }
inline float degrees(float rad) { return rad * 180.0f / kPi; }
inline float clampf(float v, float lo, float hi) { return v < lo ? lo : (v > hi ? hi : v); }
inline float mixf(float a, float b, float t) { return a + (b - a) * t; }
inline float smoothstep01(float t) { t = clampf(t, 0.0f, 1.0f); return t * t * (3.0f - 2.0f * t); }

// Fator de suavização exponencial: aproxima um valor do alvo na mesma velocidade
// qualquer que seja o FPS. "rate" maior = resposta mais rápida.
inline float smoothFactor(float rate, float dt) { return 1.0f - std::exp(-rate * dt); }

// Ângulo equivalente em [-180, 180), para interpolar pelo caminho mais curto.
inline float wrapDegrees(float a) {
    a = std::fmod(a + 180.0f, 360.0f);
    if (a < 0.0f) a += 360.0f;
    return a - 180.0f;
}

struct Vec3 {
    float x = 0, y = 0, z = 0;
    constexpr Vec3() = default;
    constexpr Vec3(float x_, float y_, float z_) : x(x_), y(y_), z(z_) {}
    Vec3 operator+(const Vec3& o) const { return {x + o.x, y + o.y, z + o.z}; }
    Vec3 operator-(const Vec3& o) const { return {x - o.x, y - o.y, z - o.z}; }
    Vec3 operator*(float s) const { return {x * s, y * s, z * s}; }
    Vec3 operator/(float s) const { return {x / s, y / s, z / s}; }
    Vec3 operator-() const { return {-x, -y, -z}; }
    Vec3& operator+=(const Vec3& o) { x += o.x; y += o.y; z += o.z; return *this; }
};

inline float dot(const Vec3& a, const Vec3& b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline Vec3 cross(const Vec3& a, const Vec3& b) {
    return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x};
}
inline float length(const Vec3& v) { return std::sqrt(dot(v, v)); }
inline Vec3 normalize(const Vec3& v) { float l = length(v); return l > 0.0f ? v / l : v; }
inline Vec3 lerp(const Vec3& a, const Vec3& b, float t) { return a + (b - a) * t; }

struct Vec4 {
    float x = 0, y = 0, z = 0, w = 0;
    constexpr Vec4() = default;
    constexpr Vec4(float x_, float y_, float z_, float w_) : x(x_), y(y_), z(z_), w(w_) {}
};

struct Mat3 {
    float m[3][3];  // m[coluna][linha]
    Mat3() : m{} {}
    const float* data() const { return &m[0][0]; }
};

struct Mat4 {
    float m[4][4];  // m[coluna][linha]
    Mat4() : m{} {}

    static Mat4 identity() {
        Mat4 r;
        for (int i = 0; i < 4; ++i) r.m[i][i] = 1.0f;
        return r;
    }

    const float* data() const { return &m[0][0]; }

    Mat4 operator*(const Mat4& b) const {
        Mat4 r;
        for (int c = 0; c < 4; ++c)
            for (int l = 0; l < 4; ++l) {
                float s = 0.0f;
                for (int k = 0; k < 4; ++k) s += m[k][l] * b.m[c][k];
                r.m[c][l] = s;
            }
        return r;
    }

    // Aplica a matriz a um ponto (w = 1).
    Vec3 transformPoint(const Vec3& p) const {
        return {m[0][0] * p.x + m[1][0] * p.y + m[2][0] * p.z + m[3][0],
                m[0][1] * p.x + m[1][1] * p.y + m[2][1] * p.z + m[3][1],
                m[0][2] * p.x + m[1][2] * p.y + m[2][2] * p.z + m[3][2]};
    }
};

inline Mat4 translate(const Vec3& t) {
    Mat4 r = Mat4::identity();
    r.m[3][0] = t.x;
    r.m[3][1] = t.y;
    r.m[3][2] = t.z;
    return r;
}

inline Mat4 scale(const Vec3& s) {
    Mat4 r = Mat4::identity();
    r.m[0][0] = s.x;
    r.m[1][1] = s.y;
    r.m[2][2] = s.z;
    return r;
}

// Rotações no sentido anti-horário olhando do lado positivo do eixo (regra da mão direita).
inline Mat4 rotateX(float graus) {
    float c = std::cos(radians(graus)), s = std::sin(radians(graus));
    Mat4 r = Mat4::identity();
    r.m[1][1] = c;  r.m[2][1] = -s;
    r.m[1][2] = s;  r.m[2][2] = c;
    return r;
}

inline Mat4 rotateY(float graus) {
    float c = std::cos(radians(graus)), s = std::sin(radians(graus));
    Mat4 r = Mat4::identity();
    r.m[0][0] = c;  r.m[2][0] = s;
    r.m[0][2] = -s; r.m[2][2] = c;
    return r;
}

inline Mat4 rotateZ(float graus) {
    float c = std::cos(radians(graus)), s = std::sin(radians(graus));
    Mat4 r = Mat4::identity();
    r.m[0][0] = c;  r.m[1][0] = -s;
    r.m[0][1] = s;  r.m[1][1] = c;
    return r;
}

// Projeção perspectiva (mesma fórmula do gluPerspective / glm::perspective).
// fovY: abertura vertical em graus; near/far: planos de recorte (devem ser > 0).
// Leva o "frustum" (pirâmide de visão) para o cubo [-1, 1]³ das coordenadas normalizadas.
inline Mat4 perspective(float fovY, float aspect, float zNear, float zFar) {
    float f = 1.0f / std::tan(radians(fovY) * 0.5f);
    Mat4 r;
    r.m[0][0] = f / aspect;
    r.m[1][1] = f;
    r.m[2][2] = (zFar + zNear) / (zNear - zFar);
    r.m[2][3] = -1.0f;  // w' = -z: é isso que faz a divisão por profundidade (perspectiva)
    r.m[3][2] = 2.0f * zFar * zNear / (zNear - zFar);
    return r;
}

// Matriz View: muda do espaço do mundo para o espaço da câmera, que fica na origem
// olhando para -Z com o eixo Y para cima.
inline Mat4 lookAt(const Vec3& eye, const Vec3& center, const Vec3& up) {
    Vec3 f = normalize(center - eye);    // para onde a câmera olha
    Vec3 s = normalize(cross(f, up));    // direita
    Vec3 u = cross(s, f);                // cima de verdade
    Mat4 r = Mat4::identity();
    r.m[0][0] = s.x;  r.m[1][0] = s.y;  r.m[2][0] = s.z;
    r.m[0][1] = u.x;  r.m[1][1] = u.y;  r.m[2][1] = u.z;
    r.m[0][2] = -f.x; r.m[1][2] = -f.y; r.m[2][2] = -f.z;
    r.m[3][0] = -dot(s, eye);
    r.m[3][1] = -dot(u, eye);
    r.m[3][2] = dot(f, eye);
    return r;
}

// Matriz das normais: inversa transposta da parte 3x3 da Model. Mantém as normais
// perpendiculares à superfície mesmo quando há escala não uniforme.
inline Mat3 normalMatrix(const Mat4& model) {
    auto a = [&](int l, int c) { return model.m[c][l]; };
    float c00 = a(1, 1) * a(2, 2) - a(1, 2) * a(2, 1);
    float c01 = -(a(1, 0) * a(2, 2) - a(1, 2) * a(2, 0));
    float c02 = a(1, 0) * a(2, 1) - a(1, 1) * a(2, 0);
    float c10 = -(a(0, 1) * a(2, 2) - a(0, 2) * a(2, 1));
    float c11 = a(0, 0) * a(2, 2) - a(0, 2) * a(2, 0);
    float c12 = -(a(0, 0) * a(2, 1) - a(0, 1) * a(2, 0));
    float c20 = a(0, 1) * a(1, 2) - a(0, 2) * a(1, 1);
    float c21 = -(a(0, 0) * a(1, 2) - a(0, 2) * a(1, 0));
    float c22 = a(0, 0) * a(1, 1) - a(0, 1) * a(1, 0);
    float det = a(0, 0) * c00 + a(0, 1) * c01 + a(0, 2) * c02;
    float inv = std::fabs(det) > 1e-12f ? 1.0f / det : 0.0f;
    // A matriz dos cofatores dividida pelo determinante já é a inversa transposta.
    const float cof[3][3] = {{c00, c01, c02}, {c10, c11, c12}, {c20, c21, c22}};
    Mat3 r;
    for (int l = 0; l < 3; ++l)
        for (int c = 0; c < 3; ++c) r.m[c][l] = cof[l][c] * inv;
    return r;
}
