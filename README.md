# Animação de uma Cena 3D – Computação Gráfica

Personagem modelado no Blender, exportado em peças `.obj` e carregado numa aplicação OpenGL 3.3
(perfil core) em C++ com GLFW. O personagem é animado no código (as peças giram em volta das juntas) e
a câmera pode ser livre (primeira pessoa) ou em órbita em volta do modelo.

## Divisão do trabalho

| Parte | Responsável | Situação |
|---|---|---|
| Setup do projeto, janela OpenGL, teste de profundidade | Aluno 1 | pronto |
| Classe `Camera` (WASD + mouse/setas + deltaTime, livre e órbita) | Aluno 1 | pronto |
| Matrizes Model, View e Projection (FOV, near, far) | Aluno 1 | pronto (`src/math3d.h`) |
| `Scene` hierárquica e animação ao longo do tempo | Aluno 1 | pronto |
| Modelagem no Blender, peças separadas, normais | Aluno 2 | pendente |
| Exportação dos `.obj` para `assets/` | Aluno 2 | pendente ([assets/LEIA-ME.md](assets/LEIA-ME.md)) |
| Classe `Model`/`Mesh` (leitura do `.obj`, VAO/VBO/EBO) | Aluno 2 | pendente |
| Shaders com iluminação ambiente + difusa | Aluno 2 | pendente |

Enquanto a parte do Aluno 2 não chega, a cena desenha **caixas provisórias** no lugar das peças (membros
esquerdos em laranja, direitos em azul) e usa um **shader de depuração** sem iluminação. Assim já dá para
testar câmera, matrizes e animação.

## Como compilar e rodar

```sh
./build.sh
./cena3d
```

- **macOS**: o script usa o GLFW 3.4 que já vem em `deps/glfw` (universal, Intel e Apple Silicon). Só
  precisa do compilador (`xcode-select --install`).
- **Linux**: instale o GLFW antes (`sudo apt install libglfw3-dev`).
- **Windows**: o código já está preparado (`src/gl.h`), mas precisa do GLFW para Windows e do
  [glad](https://glad.dav1d.de) (OpenGL 3.3, Core) em `deps/glad`. Não foi testado no Windows.

## Controles

| Tecla | Ação |
|---|---|
| `Tab` | alterna câmera **livre** / **órbita** (começa em órbita) |
| `W A S D` | livre: anda · órbita: `W`/`S` aproxima/afasta, `A`/`D` gira em volta |
| `Q` / `E` | livre: desce/sobe · órbita: abaixa/levanta a câmera |
| `Shift` | mais rápido |
| mouse (arrastar com botão esquerdo ou direito) e setas | olhar / girar em volta |
| rodinha | FOV (zoom da lente) |
| `N` / `M` | near plane menor / maior |
| `K` / `L` | far plane menor / maior |
| `Z` | liga/desliga o teste de profundidade (Z-buffer) |
| `F` | wireframe |
| `0`…`5` | animação: neutra, parado, andando, dançando, acenando, passeando (em círculo) |
| `P` | pausa a animação · `,` / `.` mais devagar / mais rápido |
| `R` | volta a câmera para a posição inicial |
| `C` | salva uma captura em `capturas/` (BMP) |
| `H` | mostra a ajuda no terminal · `Esc` sai |

O título da janela mostra o modo da câmera, a animação, FOV, near, far, se o Z-buffer está ligado e o FPS.

### Capturas sem abrir janela (para o relatório)

```sh
./cena3d --captura dancando.bmp --clipe 3 --tempo 1.1
./cena3d --captura sem_zbuffer.bmp --clipe 2 --sem-zbuffer
./cena3d --captura near_grande.bmp --near 4.8
```

Opções: `--clipe N`, `--tempo S`, `--modo livre`, `--fov F`, `--near N`, `--far F`, `--sem-zbuffer`,
`--wireframe`. A animação é simulada com passo fixo, então a mesma linha sempre gera a mesma imagem.

## Estrutura

```
src/
  main.cpp           opções da linha de comando
  App.*              janela GLFW, contexto OpenGL, loop com deltaTime, entrada, Z-buffer, capturas
  Camera.*           câmera livre/órbita com movimento suave; matrizes View e Projection
  math3d.h           vetores e matrizes: translate, rotate, scale, lookAt, perspective, normalMatrix
  Scene.*            nós hierárquicos, matriz Model de cada peça, desenho
  CharacterRig.h     quais .obj formam o personagem, pais, juntas (pivôs) e cores
  Animation.*        poses, clipes de animação e transição suave entre eles
  ShaderProgram.*    compila/liga os shaders e envia uniforms
  Primitives.*       chão, grade e caixas provisórias
  Renderable.h       interface que os modelos do Aluno 2 implementam
  Paths.*            acha shaders/ e assets/ a partir da pasta atual ou do executável
  gl.h               inclui o OpenGL certo para cada sistema
shaders/debug.*      shader provisório (o Aluno 2 cria basic.vert/basic.frag)
assets/              .obj/.mtl do Blender (ver assets/LEIA-ME.md)
deps/glfw/           GLFW 3.4 pré-compilado para macOS (licença zlib)
```

## Pipeline: modelo → mundo → câmera → projeção → tela

Cada vértice passa por `gl_Position = Projection × View × Model × posição`:

1. **Model** (`Scene::updateWorldMatrices`): leva a peça do espaço do `.obj` para o mundo. Cada peça gira
   em volta da própria junta e herda a transformação do pai:

   `Local = T(deslocamento + pivô) · Ry · Rx · Rz · S · T(−pivô)`  e  `Model = Model_do_pai · Local`

   Por isso o braço acompanha o corpo quando o corpo balança, e o personagem inteiro anda pelo mundo
   quando a raiz se move (clipe "passeando").
2. **View** (`Camera::viewMatrix` → `lookAt`): coloca a câmera na origem olhando para −Z.
3. **Projection** (`Camera::projectionMatrix` → `perspective`): perspectiva com FOV vertical, proporção da
   janela, *near* e *far*. Leva a pirâmide de visão para o cubo [−1, 1]³; o que fica fora é recortado
   (dá para ver isso aumentando o near com `M`).
4. **Divisão por w e viewport**: feitas pelo OpenGL. O `glViewport` usa o tamanho do *framebuffer*, que
   em telas Retina é o dobro do tamanho da janela.

O **teste de profundidade** fica em `App::render`: `glEnable(GL_DEPTH_TEST)`, `glDepthFunc(GL_LESS)` e
`glClear(... | GL_DEPTH_BUFFER_BIT)` em todo quadro. Desligando com `Z`, os membros de trás aparecem por
cima do corpo, porque passa a valer a ordem em que as peças são desenhadas.

A matemática está escrita à mão em `src/math3d.h` (sem GLM), com as mesmas fórmulas do `gluPerspective`
e do `gluLookAt`.

### Câmera suave e deltaTime

`App::runInteractive` mede o tempo entre quadros (`dt`). Todo movimento é multiplicado por `dt`, então a
velocidade é a mesma a 30 ou 144 FPS. Em vez de mudar a posição/ângulo direto, a entrada muda um
**alvo**, e o valor real se aproxima dele com `valor += (alvo − valor) · (1 − e^(−taxa·dt))`. Isso dá
aceleração e frenagem suaves, também independentes do FPS. Na órbita, o alvo da câmera segue o personagem
(inclusive no passeio em círculo), e ao trocar de modo a câmera continua de onde estava.

### Animação

Cada clipe (`src/Animation.cpp`) é uma função do tempo que devolve uma **pose**: deslocamento e rotação
de cada canal (raiz, corpo, braços, pernas). Exemplo, andando: `perna_esq.x = −28°·sen(2π·1,1·t)` e o
braço do mesmo lado com o sinal oposto. Ao trocar de clipe, o `Animator` mistura a pose antiga com a nova
por 0,5 s (*crossfade*), para nada pular de posição.

## Integração com a parte do Aluno 2

1. **Modelos**: criar `src/Model.h/.cpp` com uma classe que herda de `Renderable`
   (ver [src/Renderable.h](src/Renderable.h)) e lê o `.obj` no construtor. Depois, em
   [src/Scene.cpp](src/Scene.cpp), trocar o corpo de `loadModel()` por `return std::make_unique<Model>(path);`.
   O `build.sh` já compila todo `src/*.cpp`.
2. **Layout dos vértices**: `location 0` = posição (vec3), `location 1` = normal (vec3).
3. **Shaders**: criar `shaders/basic.vert` e `shaders/basic.frag`. Se existirem, o programa usa esses no
   lugar do `debug.*`. Uniforms que a cena já envia:

   | uniform | tipo | conteúdo |
   |---|---|---|
   | `uModel` | mat4 | matriz Model da peça |
   | `uView`, `uProjection` | mat4 | câmera e projeção |
   | `uNormalMatrix` | mat3 | inversa transposta da Model (para as normais) |
   | `uViewPos` | vec3 | posição da câmera no mundo |
   | `uColor` | vec4 | cor da peça (de `CharacterRig.h`; o `Model` pode trocar pela do `.mtl`) |
   | `uTime` | float | tempo em segundos |

   Uniforms de luz podem ser enviados em `Scene::draw` (há um comentário marcando o lugar).
4. **Juntas e cores**: ajustar os pivôs e as cores em [src/CharacterRig.h](src/CharacterRig.h) para o
   modelo final ([assets/LEIA-ME.md](assets/LEIA-ME.md) explica como tirar os pivôs do Blender).
