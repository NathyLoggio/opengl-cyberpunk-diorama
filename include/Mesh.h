#ifndef MESH_H
#define MESH_H

#include <glad/glad.h>
#include <glm/glm.hpp>
#include <glm/gtc/matrix_transform.hpp>
#include <string>
#include <vector>

#include <cstddef>

// Estruturas de Dados
struct Vertex {
    glm::vec3 Position;
    glm::vec3 Normal;
    glm::vec2 TexCoords;
};

struct Texture {
    unsigned int id;
    std::string type;
    std::string path;
};

struct Material {
    glm::vec3 ambient;
    glm::vec3 diffuse;
    glm::vec3 specular;
    float shininess;
};

class Mesh {
public:
    std::string                 name;
    std::vector<Vertex>       vertices;
    std::vector<unsigned int> indices;
    std::vector<Texture>      textures;
    Material                  material;
    glm::vec3                 pivot;
    glm::vec3                 position;
    glm::vec3                 rotation;
    glm::vec3                 scale;
    bool                      selected;
    unsigned int VAO;

    // Construtor
    Mesh(std::string name, std::vector<Vertex> vertices, std::vector<unsigned int> indices,
         std::vector<Texture> textures, Material mat) {
        this->name = name;
        this->vertices = vertices;
        this->indices = indices;
        this->textures = textures;
        this->material = mat;
        this->position = glm::vec3(0.0f);
        this->rotation = glm::vec3(0.0f);
        this->scale = glm::vec3(1.0f);
        this->selected = false;

        calculatePivot();
        setupMesh();
    }

    void Draw(unsigned int shaderID) {
        // 1. Vincula as texturas adequadas
        unsigned int diffuseNr = 1;
        bool hasDiffuseTexture = false;
        for(unsigned int i = 0; i < textures.size(); i++) {
            glActiveTexture(GL_TEXTURE0 + i); 
            
            std::string number;
            std::string name = textures[i].type;
            if(name == "texture_diffuse") {
                number = std::to_string(diffuseNr++);
                hasDiffuseTexture = true;
            }
            
            // Envia para o uniform do shader (ex: "texture_diffuse1")
            glUniform1i(glGetUniformLocation(shaderID, (name + number).c_str()), i);
            glBindTexture(GL_TEXTURE_2D, textures[i].id);
        }
        glUniform1i(glGetUniformLocation(shaderID, "hasDiffuseTexture"), hasDiffuseTexture);
        
        // 2. Envia os materiais para o cálculo de luz de Phong
        glUniform3f(glGetUniformLocation(shaderID, "material.ambient"), material.ambient.x, material.ambient.y, material.ambient.z);
        glUniform3f(glGetUniformLocation(shaderID, "material.diffuse"), material.diffuse.x, material.diffuse.y, material.diffuse.z);
        glUniform3f(glGetUniformLocation(shaderID, "material.specular"), material.specular.x, material.specular.y, material.specular.z);
        glUniform1f(glGetUniformLocation(shaderID, "material.shininess"), material.shininess > 0.0f ? material.shininess : 32.0f);

        // 3. Desenha a malha
        glBindVertexArray(VAO);
        glDrawElements(GL_TRIANGLES, indices.size(), GL_UNSIGNED_INT, 0);
        glBindVertexArray(0);

        // 4. Limpa a textura ativa
        glActiveTexture(GL_TEXTURE0);
    }

private:
    unsigned int VBO, EBO;

    void calculatePivot() {
        pivot = glm::vec3(0.0f);
        if (vertices.empty()) return;

        // Centro geométrico usado como pivô local da sub-malha
        for (const auto& vertex : vertices)
            pivot += vertex.Position;

        pivot /= static_cast<float>(vertices.size());
    }

    void setupMesh() {
        glGenVertexArrays(1, &VAO);
        glGenBuffers(1, &VBO);
        glGenBuffers(1, &EBO);

        glBindVertexArray(VAO);

        glBindBuffer(GL_ARRAY_BUFFER, VBO);
        glBufferData(GL_ARRAY_BUFFER, vertices.size() * sizeof(Vertex), &vertices[0], GL_STATIC_DRAW);

        glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, EBO);
        glBufferData(GL_ELEMENT_ARRAY_BUFFER, indices.size() * sizeof(unsigned int), &indices[0], GL_STATIC_DRAW);

        // Posições dos vértices (layout 0)
        glEnableVertexAttribArray(0);
        glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, sizeof(Vertex), (void*)0);
        
        // Normais (layout 1)
        glEnableVertexAttribArray(1);
        glVertexAttribPointer(1, 3, GL_FLOAT, GL_FALSE, sizeof(Vertex), (void*)offsetof(Vertex, Normal));
        
        // Coordenadas de Textura UV (layout 2)
        glEnableVertexAttribArray(2);
        glVertexAttribPointer(2, 2, GL_FLOAT, GL_FALSE, sizeof(Vertex), (void*)offsetof(Vertex, TexCoords));

        glBindVertexArray(0);
    }
};

#endif
