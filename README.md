# OpenGL Cyberpunk Diorama

Projeto final da disciplina de Computação Gráfica desenvolvido em C++ utilizando OpenGL Moderna.

O objetivo do projeto é implementar um leitor e visualizador de cenas 3D capaz de carregar modelos externos, aplicar materiais e texturas, renderizar iluminação baseada no modelo de Phong, permitir navegação livre na cena, seleção de objetos e animações por curvas paramétricas.

A cena principal é baseada em um mapa simples isométrico obtido a partir de um modelo 3D licenciado do Sketchfab e adaptado para fins acadêmicos.

---

## Demonstração

O que foi realizado até agora?

* Remover funções obsoletas de carregamento manual de OBJ e MTL (loadSimpleOBJ, loadTexture, getTexturePathFromMTL). em Camera.cpp 
* Adicionar classe Model.h para importar cenas via Assimp, processar nós recursivamente e extrair texturas difusas.
* Adicionar classe Mesh.h para organizar Vértices, Índices e Materiais orientados a objetos.
* Refatorar o main loop para utilizar a nova arquitetura orientada a objetos (diorama.Draw()).

---

## Funcionalidades Planejadas

### Renderização

* [X] Leitura de múltiplos modelos 3D
* [X] Importação de modelos via Assimp
* [X] Renderização com OpenGL Moderna
* [X] Sistema de materiais
* [X] Suporte a texturas

### Iluminação

* [X] Modelo de iluminação de Phong
* [X] Componentes ambiente (Ka)
* [X] Componentes difusas (Kd)
* [X] Componentes especulares (Ks)
* [X] Sistema de três pontos: Key, Fill e Backlight
* [X] Intensidade e atenuação configuráveis
* [X] Mapeamento de tom para cores neon

### Navegação

* [X] Câmera em primeira pessoa
* [X] Controle por teclado
* [X] Controle por mouse
* [X] Zoom por scroll

### Manipulação de Objetos

* [X] Seleção de objetos por Ray Casting e AABB
* [X] Translação
* [X] Rotação
* [X] Escala uniforme

### Sistema de Cena

* [X] Carregamento por arquivo de texto
* [X] Identificação de entidades por tags
* [X] Instanciação de objetos
* [X] Configuração de luzes
* [X] Configuração de câmera
* [X] Objetos estáticos, interativos e dinâmicos

### Animação

* [X] Curvas paramétricas de Bézier cúbica
* [X] Trajetórias cíclicas
* [X] Flutuação vertical por senoide
* [X] Animações atribuídas por tag

### Controles

* `WASD`: movimenta a câmera
* Mouse: orienta a câmera
* Clique esquerdo: seleciona o objeto no centro da visão
* `TAB` ou `1` a `4`: seleciona um grupo de sub-malhas do diorama
* `1`: lata grande; `2`: lixeira pequena; `3`: caixas; `4`: sacos de lixo
* `0`: sai do modo de grupos e retorna à seleção de entidades
* Setas: move o grupo ativo no plano X/Z
* `R` e `F`: sobe ou desce o grupo no eixo Y
* `Q` e `E`: rotaciona o grupo no eixo Y
* `Z` e `X`: aumenta ou diminui a escala do grupo

### Configuração da cena

Cada modelo possui uma tag e um modo. Apenas entidades `INTERACTIVE` participam do Ray Casting.

```text
MODEL tag caminho posX posY posZ escX escY escZ modo
```

As luzes recebem cor, intensidade e os três coeficientes de atenuação.

```text
LIGHT tag posX posY posZ corR corG corB intensidade constante linear quadratica
```

A animação senoidal utiliza amplitude vertical e duração do ciclo.

```text
SINE tag amplitude duracao
```

A curva de Bézier utiliza quatro pontos relativos à posição inicial do modelo.

```text
BEZIER tag duracao P0.x P0.y P0.z P1.x P1.y P1.z P2.x P2.y P2.z P3.x P3.y P3.z
```

Os quatro pontos são relativos à posição do modelo. Para uma trajetória sem salto, `P0` e `P3` devem ser iguais.

---

## Estrutura do Projeto

```text
opengl-cyberpunk-diorama/

├── assets/
│   ├── models/
│   ├── textures/
│   └── scenes/
│
├── docs/
│
├── include/
│
├── shaders/
│
├── src/
│
├── CMakeLists.txt
└── README.md
```

---

## Tecnologias Utilizadas

* C++
* OpenGL 3.3+
* GLFW
* GLAD
* GLM
* Assimp
* stb_image
* CMake

---

## Requisitos Acadêmicos

O projeto contempla os seguintes requisitos da disciplina:

* Leitura de múltiplos modelos OBJ
* Aplicação de materiais MTL
* Iluminação de Phong
* Controle de câmera
* Seleção de objetos
* Transformações geométricas
* Arquivo de configuração de cena
* Fontes de luz configuráveis
* Animações por curvas paramétricas

---

## Assets Utilizados

these are the credits to the artist that made the bicycle: “low poly bicycle” (https://skfb.ly/pEUwN) 
by homeleon is licensed under Creative Commons Attribution (http://creativecommons.org/licenses/by/4.0/).

As a Reference I decided to edit an isometric project as a 3D Model.
Credits: by DarianDS is licensed under Creative Commons Attribution (http://creativecommons.org/licenses/by/4.0/).

---

## Roadmap

### Fase 1

* Estruturação do projeto ✅
* Configuração do ambiente ✅
* Organização dos assets ✅

### Fase 2

* Importação do diorama ✅
* Renderização básica ✅

### Fase 3

* Materiais e texturas ✅ 

### Fase 4

* Iluminação Phong ✅ 

### Fase 5

* Sistema de câmera ✅ 

### Fase 6

* Seleção e transformação de objetos ✅

### Fase 7

* Arquivo "cena.txt" da cena ✅

### Fase 8

* Animações e refinamentos ✅

---

## Autor

**Nathaly Loggiovini**

## Ciência da Computação – Unisinos

## Disciplina: Computação Gráfica

## Professor: Guilherme Chagas Kurtz