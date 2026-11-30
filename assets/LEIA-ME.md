# assets/

Pasta dos modelos exportados do Blender. A cena procura estes arquivos (definidos em
`src/CharacterRig.h`):

| arquivo | peça | gira em volta de | obrigatório |
|---|---|---|---|
| `corpo.obj` | corpo | base do corpo | sim |
| `braco_esq.obj` | braço esquerdo do personagem | ombro | sim |
| `braco_dir.obj` | braço direito | ombro | sim |
| `perna_esq.obj` | perna esquerda | quadril | sim |
| `perna_dir.obj` | perna direita | quadril | sim |
| `rosto.obj` | olhos/boca em relevo, presos ao corpo | (acompanha o corpo) | não |
| `detalhes.obj` | botões e outros enfeites, presos ao corpo | (acompanha o corpo) | não |

Se um arquivo obrigatório faltar, aparece uma caixa provisória no lugar. Os opcionais simplesmente não
aparecem. Se o rosto e os detalhes já estiverem dentro do `corpo.obj` com materiais próprios no `.mtl`,
não precisa dos opcionais.

## Como modelar e exportar

- Modelar em pé, com os pés em Z = 0 e o personagem **olhando para a vista frontal** (Numpad 1), ou seja,
  para −Y. Assim ele fica olhando para +Z no OpenGL, que é a convenção da animação.
- **Não mover as peças entre as exportações**: cada `.obj` sai com as coordenadas que tem na cena do
  Blender, então as peças se encaixam sozinhas quando carregadas.
- Exportar cada peça com *File → Export → Wavefront (.obj)*, selecionando só a peça:
  - Limit to: **Selected Only**
  - Forward Axis: **−Z**, Up Axis: **Y** (o padrão)
  - Geometry: **Apply Modifiers**, **Normals**, **Triangulated Mesh**
  - Materials: **Export** (gera o `.mtl` com a cor difusa `Kd` de cada material)
- Antes de exportar: *Object → Apply → All Transforms* e conferir as normais com
  *Overlays → Face Orientation* (tudo azul por fora).

## Como tirar os pivôs (juntas) do Blender

1. Em Edit Mode, selecione um vértice (ou o centro) onde fica o ombro e use
   *Shift+S → Cursor to Selected*.
2. Leia a posição do cursor 3D em *N → View → 3D Cursor → Location* (X, Y, Z).
3. Como o OBJ troca os eixos (Y do Blender vira −Z, Z vira Y), no código use **(X, Z, −Y)**.
   Exemplo: ombro em (0,5; 0; 1,3) no Blender → `{0.5f, 1.3f, 0.0f}` em `src/CharacterRig.h`.

Repita para o outro ombro, os dois quadris e a base do corpo. Ajuste também `kFocusHeight` (altura que a
câmera mira), `kLegLength` (quadril até o pé) e, se o modelo ficar grande ou pequeno demais,
`kCharacterScale`.
