# Museu do Futebol — Computação Gráfica

Projeto de museu virtual 3D desenvolvido em C com OpenGL, GLU e GLUT, conforme o enunciado de Computação Gráfica da UFSJ.

## Exposição

A sala apresenta três peças em pedestais, da esquerda para a direita:

1. Camisa do Corinthians;
2. Taça da Libertadores, no centro e girando continuamente;
3. Camisa do Atletico-MG (letreiro sem acento).

Uma bola de futebol também atravessa a parte frontal do piso, em primeiro plano para ficar visível ao visitante. Ela quica e gira enquanto se desloca. A malha visual representa o padrão clássico: 12 faces pentagonais pretas e 20 faces hexagonais brancas, formando um icosaedro truncado arredondado sobre uma esfera. A animação começa automaticamente quando o programa é aberto.

Os modelos são construídos com primitivas geométricas (cubos, esferas, cilindros, discos e toros), combinadas por translação, rotação e escala. A sala inclui um teto escuro com três luminárias retangulares pretas, instaladas diretamente acima de cada peça. As luminárias e os fachos branco-quentes só acendem no modo extra de três spots; nos modos escuro e de duas fontes pontuais elas permanecem apagadas.

## Requisitos

No Ubuntu/Linux, instale o compilador e as bibliotecas de desenvolvimento:

```bash
sudo apt update
sudo apt install build-essential freeglut3-dev libglu1-mesa-dev libgl1-mesa-dev
```

## Compilar

Entre na pasta do projeto e execute:

```bash
make
```

O programa utiliza a implementação FreeGLUT (incluída em `freeglut3-dev`) para encerrar corretamente o loop da janela ao pressionar ESC.

Alternativamente, compile diretamente:

```bash
gcc -Wall -Wextra -pedantic -std=c99 main.c camera.c scene.c -o museu -lglut -lGLU -lGL -lm
```

## Executar

```bash
./museu
```

Para remover o executável gerado:

```bash
make clean
```

## Controles

| Tecla | Ação |
|---|---|
| W / S | Avançar / recuar; na ortográfica também aproxima/afasta o enquadramento sem criar perspectiva |
| A / D | Mover para esquerda / direita |
| Q / E | Subir / descer a câmera |
| Setas | Alterar a orientação da câmera |
| P | Projeção perspectiva |
| O | Projeção ortográfica (sem redução de tamanho com a distância) |
| F | Flat Shading: evidencia as facetas das superfícies curvas |
| G | Smooth Shading: suaviza as transições de iluminação |
| L | Ciclar os modos: escuro → duas fontes pontuais originais → três spots (modo extra) → escuro |
| Espaço | Pausar / retomar a animação da taça e da bola |
| ESC | Encerrar a janela e finalizar o processo no terminal |

## Conceitos gráficos implementados

- **Câmera virtual:** `gluLookAt`, com posição, direção de visão e vetor vertical calculado a partir da base ortonormal da câmera; movimentação frontal, lateral e vertical, além de yaw e pitch. Q/E alteram somente a altura, sem inclinar a câmera; as setas controlam a orientação. No modo ortográfico, a inclinação vertical é limitada a -9°/+6° para evitar que a câmera aponte para o teto ou enquadre a exposição quase de perfil. O vetor vertical perpendicular à direção de visão evita rolagem e instabilidade. A movimentação lateral usa o vetor direita da câmera, de modo que A desloca para a esquerda e D para a direita.
- **Perspectiva:** `gluPerspective(60°, aspecto, 0.1, 100.0)`. A dimensão aparente varia com a distância.
- **Ortográfica:** `glOrtho`, com volume ampliado e limites proporcionais à janela, além de planos de recorte (`near = 0.1`, `far = 100.0`); não há redução aparente dos objetos com a distância. W/S deslocam a câmera no eixo frontal e também ajustam o volume ortográfico (zoom de enquadramento), pois uma translação ao longo do eixo de visão, isoladamente, não altera o tamanho aparente dos objetos nessa projeção. Esse ajuste mantém a projeção ortográfica: não cria convergência de linhas nem perspectiva. Q/E movem a câmera verticalmente sem modificar sua inclinação. A tecla O alterna para esse volume durante a execução.
- **Modo inicial escuro:** o programa começa com as fontes desligadas e iluminação ambiente bem reduzida, evitando abrir com a sala totalmente clara.
- **Iluminação principal (duas fontes pontuais):** ao pressionar L uma vez, entram as duas fontes pontuais neutras e simétricas da implementação original, posicionadas em (-4.0, 5.5, 1.0) e (4.0, 5.5, 1.0). Elas usam componentes ambiente, difusa e especular e não possuem direção, cutoff ou concentração de luz sobre as peças. Seus parâmetros de intensidade e atenuação foram restaurados aos valores do código original.
- **Modo escuro:** desativa as fontes de luz e reduz a iluminação ambiente global, deixando a sala e as luminárias apagadas.
- **Modo extra de três spots:** somente neste modo as três luminárias do teto acendem e os spots direcionais, um acima de cada peça, concentram a luz nos objetos. Os fachos cônicos translúcidos têm semiabertura de 19 graus. Uma fonte auxiliar invisível simula o espalhamento/rebatimento da luz e ajuda a iluminar piso e paredes. A placa “MUSEU DO FUTEBOL” mantém a fonte bitmap e o tamanho originais do projeto.
- **Ciclo da tecla L:** o programa inicia no modo escuro; a primeira pressão em L ativa as duas fontes pontuais originais; a segunda ativa o modo extra de três spots; a terceira retorna ao modo escuro. Assim, pressionar L duas vezes a partir da inicialização ativa o modo extra.
- **Materiais:** as camisas possuem brilho especular moderado; a taça utiliza material metálico com brilho especular maior; a bola utiliza material claro com brilho discreto.
- **Limite da aproximação:** como o projeto usa a iluminação fixa do OpenGL, o espalhamento no ar e a luz rebatida são aproximados com fachos translúcidos e uma luz de preenchimento; não há cálculo físico completo de iluminação global nem sombras projetadas reais.
- **Sombreamento:** `GL_FLAT` e `GL_SMOOTH`, alternados pelas teclas F e G. A tecla F também configura as normais dos cilindros da taça como `GLU_FLAT`, tornando as faces facetadas mais perceptíveis; G restaura `GLU_SMOOTH`, com reflexos e transições mais contínuos. O terminal informa o modo selecionado.
- **Animação:** a taça gira continuamente em torno do eixo Y. A bola desloca-se lateralmente na parte frontal do piso, gira durante o movimento e quica verticalmente. A superfície da bola possui painéis pentagonais pretos distribuídos ao redor da esfera, com regiões brancas hexagonais entre eles. A tecla Espaço pausa ou retoma as duas animações.

## Organização dos arquivos

- `main.c`: criação da janela, callbacks e teclado.
- `camera.c` / `camera.h`: câmera e projeções.
- `scene.c` / `scene.h`: ambiente, iluminação, materiais, objetos e animações.
- `Makefile`: compilação simplificada.

## Relatório

O enunciado também exige um relatório em PDF com identificação da dupla, descrição da cena, parâmetros de câmera e projeções, iluminação, materiais, animação, dificuldades, contribuição de cada integrante, uso de ferramentas externas/IA, conclusão e referências. Os dados da dupla e as capturas de tela devem ser acrescentados pelos integrantes após executar o projeto. O uso de IA na implementação deve ser declarado no relatório, conforme a seção 7 do enunciado.
