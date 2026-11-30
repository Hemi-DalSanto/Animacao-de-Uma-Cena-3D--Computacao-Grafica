#version 330 core
// Shader PROVISÓRIO do Aluno 1, só para testar câmera, MVP e animação.
// O Aluno 2 cria shaders/basic.vert e basic.frag (iluminação ambiente + difusa);
// quando eles existem, o programa passa a usá-los automaticamente.

layout(location = 0) in vec3 aPos;
layout(location = 1) in vec3 aNormal;

uniform mat4 uModel;
uniform mat4 uView;
uniform mat4 uProjection;
uniform mat3 uNormalMatrix;

out vec3 vWorldPos;
out vec3 vNormal;

void main() {
    // modelo → mundo
    vec4 world = uModel * vec4(aPos, 1.0);
    vWorldPos = world.xyz;
    vNormal = uNormalMatrix * aNormal;
    // mundo → câmera (View) → recorte (Projection). A divisão por w e o viewport o OpenGL faz.
    gl_Position = uProjection * uView * world;
}
