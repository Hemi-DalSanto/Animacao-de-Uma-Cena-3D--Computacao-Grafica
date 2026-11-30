#pragma once
#include "gl.h"

// Contrato entre a cena (Aluno 1) e os modelos carregados do .obj (Aluno 2).
//
// Antes de chamar draw(), a Scene já ativou o shader e enviou:
//   uModel, uNormalMatrix  - matriz Model da peça e matriz das normais (mat3)
//   uView, uProjection     - câmera e projeção perspectiva
//   uViewPos, uTime        - posição da câmera (mundo) e tempo em segundos
//   uColor                 - cor da peça definida em CharacterRig.h
//
// draw() só precisa ligar o VAO e desenhar. Se o modelo tiver cores próprias
// (lidas do .mtl), pode sobrescrever uColor antes de desenhar cada parte:
//     glUniform4f(glGetUniformLocation(program, "uColor"), r, g, b, 1.0f);
//
// Layout de vértices esperado pelo shader: location 0 = posição (vec3),
// location 1 = normal (vec3). Location 2 (texcoord) é opcional.
class Renderable {
public:
    virtual ~Renderable() = default;
    virtual void draw(GLuint program) const = 0;
};
