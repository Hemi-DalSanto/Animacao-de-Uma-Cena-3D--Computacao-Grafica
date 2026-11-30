#version 330 core
// Sombreamento de depuração (não é a iluminação do trabalho): as faces que olham para
// a câmera ficam mais claras, só para dar leitura de volume enquanto não há luz.

in vec3 vWorldPos;
in vec3 vNormal;

uniform vec4 uColor;
uniform vec3 uViewPos;

out vec4 FragColor;

void main() {
    vec3 n = normalize(vNormal);
    vec3 toCamera = normalize(uViewPos - vWorldPos);
    float facing = abs(dot(n, toCamera));
    FragColor = vec4(uColor.rgb * (0.45 + 0.55 * facing), uColor.a);
}
