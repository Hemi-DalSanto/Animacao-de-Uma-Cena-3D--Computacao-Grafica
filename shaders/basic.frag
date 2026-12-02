#version 330 core

in vec3 vWorldPos;
in vec3 vNormal;

uniform vec4 uColor;
uniform vec3 uLightPos;
uniform vec3 uLightColor;
uniform float uAmbientStrength;

out vec4 FragColor;

void main() {
    // 1. Iluminação Ambiente
    vec3 ambient = uAmbientStrength * uLightColor;

    // 2. Iluminação Difusa (produto escalar entre Normal e Direção da Luz)
    vec3 norm = normalize(vNormal);
    vec3 lightDir = normalize(uLightPos - vWorldPos);
    float diff = max(dot(norm, lightDir), 0.0);
    vec3 diffuse = diff * uLightColor;

    // 3. Cor final do fragmento
    vec3 result = (ambient + diffuse) * uColor.rgb;
    FragColor = vec4(result, uColor.a);
}