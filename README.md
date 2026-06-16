# OpenGL Cyberpunk Diorama

Projeto final da disciplina de Computação Gráfica desenvolvido em C++ utilizando OpenGL Moderna.

O objetivo do projeto é implementar um leitor e visualizador de cenas 3D capaz de carregar modelos externos, aplicar materiais e texturas, renderizar iluminação baseada no modelo de Phong, permitir navegação livre na cena, seleção de objetos e animações por curvas paramétricas.

A cena principal é baseada em um diorama isométrico cyberpunk obtido a partir de um modelo 3D licenciado do Sketchfab e adaptado para fins acadêmicos.

---

## Demonstração

Ainda está em desenvolvimento.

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

* [ ] Modelo de iluminação de Phong
* [ ] Componentes ambiente (Ka)
* [ ] Componentes difusas (Kd)
* [ ] Componentes especulares (Ks)
* [ ] Múltiplas fontes de luz
* [ ] Intensidade configurável

### Navegação

* [X] Câmera em primeira pessoa
* [X] Controle por teclado
* [X] Controle por mouse
* [X] Zoom por scroll

### Manipulação de Objetos

* [ ] Seleção de objetos
* [ ] Translação
* [ ] Rotação
* [ ] Escala uniforme

### Sistema de Cena

* [ ] Carregamento por JSON
* [ ] Instanciação de objetos
* [ ] Configuração de luzes
* [ ] Configuração de câmera

### Animação

* [ ] Curvas paramétricas
* [ ] Trajetórias cíclicas
* [ ] Objetos animados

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

### Diorama Principal

Cyberpunk Back Alley Isometric

Origem:
https://sketchfab.com/

Todos os direitos pertencem aos respectivos autores dos modelos e texturas utilizados.

---

## Roadmap

### Fase 1

* Estruturação do projeto
* Configuração do ambiente
* Organização dos assets

### Fase 2

* Importação do diorama
* Renderização básica

### Fase 3

* Materiais e texturas

### Fase 4

* Iluminação Phong

### Fase 5

* Sistema de câmera

### Fase 6

* Seleção e transformação de objetos

### Fase 7

* Arquivo JSON da cena

### Fase 8

* Animações e refinamentos

---

## Autor

**Nathaly Loggiovini**

## Ciência da Computação – Unisinos

## Disciplina: Computação Gráfica

## Professor: Guilherme Chagas Kurtz