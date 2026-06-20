#ifndef MODEL_H
#define MODEL_H

#include <glad/glad.h>
#include <glm/glm.hpp>
#include <glm/gtc/matrix_transform.hpp>
#include <glm/gtc/type_ptr.hpp>
#include <assimp/Importer.hpp>
#include <assimp/scene.h>
#include <assimp/postprocess.h>
#include <stb_image.h>

#include "Mesh.h"

#include <string>
#include <vector>
#include <iostream>
#include <cstring>

unsigned int TextureFromFile(const char *path, const std::string &directory);

class Model {
public:
    std::vector<Texture> textures_loaded; // Otimização: armazena texturas já carregadas
    std::vector<Mesh>    meshes; 
    std::string          directory;

    Model(std::string const &path) {
        loadModel(path);
    }

    void Draw(unsigned int shaderID, const glm::mat4& parentMatrix = glm::mat4(1.0f), bool parentSelected = false) {
        for(unsigned int i = 0; i < meshes.size(); i++) {
            Mesh& mesh = meshes[i];

            // Transforma a sub-malha ao redor do seu próprio pivô
            glm::mat4 localMatrix = glm::mat4(1.0f);
            localMatrix = glm::translate(localMatrix, mesh.position);
            localMatrix = glm::translate(localMatrix, mesh.pivot);
            localMatrix = glm::rotate(localMatrix, glm::radians(mesh.rotation.x), glm::vec3(1.0f, 0.0f, 0.0f));
            localMatrix = glm::rotate(localMatrix, glm::radians(mesh.rotation.y), glm::vec3(0.0f, 1.0f, 0.0f));
            localMatrix = glm::rotate(localMatrix, glm::radians(mesh.rotation.z), glm::vec3(0.0f, 0.0f, 1.0f));
            localMatrix = glm::scale(localMatrix, mesh.scale);
            localMatrix = glm::translate(localMatrix, -mesh.pivot);

            glm::mat4 finalMatrix = parentMatrix * localMatrix;
            glUniformMatrix4fv(glGetUniformLocation(shaderID, "model"), 1, GL_FALSE, glm::value_ptr(finalMatrix));
            glUniform1i(glGetUniformLocation(shaderID, "selected"), parentSelected || mesh.selected);

            meshes[i].Draw(shaderID);
        }
    }

private:
    void loadModel(std::string const &path) {
        Assimp::Importer importer;
        // Importa o modelo triangulando e invertendo os UVs (padrão OpenGL)
        const aiScene* scene = importer.ReadFile(path, aiProcess_Triangulate | aiProcess_FlipUVs);
        if(scene) {
            // Modelo carregado com sucesso - Teste :))
            std::cout << "Modelo carregado com sucesso! Numero de meshes: " << scene->mNumMeshes << std::endl;
        }

        if(!scene || scene->mFlags & AI_SCENE_FLAGS_INCOMPLETE || !scene->mRootNode) {
            std::cout << "ERRO ASSIMP: " << importer.GetErrorString() << std::endl;
            return;
        }
        directory = path.substr(0, path.find_last_of('/'));

        processNode(scene->mRootNode, scene);
    }

    void processNode(aiNode *node, const aiScene *scene) {
        // Processa todas as malhas do nó atual
        for(unsigned int i = 0; i < node->mNumMeshes; i++) {
            aiMesh* mesh = scene->mMeshes[node->mMeshes[i]];
            meshes.push_back(processMesh(mesh, scene));
        }
        // Processa os nós filhos recursivamente
        for(unsigned int i = 0; i < node->mNumChildren; i++) {
            processNode(node->mChildren[i], scene);
        }
    }
    // Processa uma malha individual e retorna um objeto Mesh
    Mesh processMesh(aiMesh *mesh, const aiScene *scene) {
        std::vector<Vertex> vertices;
        std::vector<unsigned int> indices;
        std::vector<Texture> textures;

        Material material;
        material.ambient = glm::vec3(0.5f, 0.5f, 0.5f); // Garante que a luz ambiente reflita algo
        material.diffuse = glm::vec3(0.8f, 0.8f, 0.8f); // Garante a cor base
        material.specular = glm::vec3(1.0f, 1.0f, 1.0f); // Garante o brilho
        material.shininess = 32.0f;

        // 1. Processar Vértices
        for(unsigned int i = 0; i < mesh->mNumVertices; i++) {
            Vertex vertex;
            glm::vec3 vector; 
            
            // Posições
            vector.x = mesh->mVertices[i].x;
            vector.y = mesh->mVertices[i].y;
            vector.z = mesh->mVertices[i].z;
            vertex.Position = vector;

            // Normais
            if (mesh->HasNormals()) {
                vector.x = mesh->mNormals[i].x;
                vector.y = mesh->mNormals[i].y;
                vector.z = mesh->mNormals[i].z;
                vertex.Normal = vector;
            }

            // Coordenadas de Textura
            if(mesh->mTextureCoords[0]) {
                glm::vec2 vec;
                vec.x = mesh->mTextureCoords[0][i].x;
                vec.y = mesh->mTextureCoords[0][i].y;
                vertex.TexCoords = vec;
            } else {
                vertex.TexCoords = glm::vec2(0.0f, 0.0f);
            }

            vertices.push_back(vertex);
        }

        // 2. Processar Índices
        for(unsigned int i = 0; i < mesh->mNumFaces; i++) {
            aiFace face = mesh->mFaces[i];
            for(unsigned int j = 0; j < face.mNumIndices; j++)
                indices.push_back(face.mIndices[j]);
        }

        // 3. Processar Material
        if(mesh->mMaterialIndex >= 0) {
            aiMaterial* aiMat = scene->mMaterials[mesh->mMaterialIndex];
            aiColor3D color(0.f, 0.f, 0.f);
            float shininess = 0.0f;

            if (AI_SUCCESS == aiMat->Get(AI_MATKEY_COLOR_AMBIENT, color))
                material.ambient = glm::vec3(color.r, color.g, color.b);
            if (AI_SUCCESS == aiMat->Get(AI_MATKEY_COLOR_DIFFUSE, color))
                material.diffuse = glm::vec3(color.r, color.g, color.b);
            if (AI_SUCCESS == aiMat->Get(AI_MATKEY_COLOR_SPECULAR, color))
                material.specular = glm::vec3(color.r, color.g, color.b);
            if (AI_SUCCESS == aiMat->Get(AI_MATKEY_SHININESS, shininess))
                material.shininess = shininess;

            // Carrega texturas difusas
            std::vector<Texture> diffuseMaps = loadMaterialTextures(aiMat, aiTextureType_DIFFUSE, "texture_diffuse");
            textures.insert(textures.end(), diffuseMaps.begin(), diffuseMaps.end());
        }

        std::string meshName = mesh->mName.length > 0 ? mesh->mName.C_Str() : "UnnamedMesh";
        return Mesh(meshName, vertices, indices, textures, material);
    }
    // Função para carregar texturas de um material
    std::vector<Texture> loadMaterialTextures(aiMaterial *mat, aiTextureType type, std::string typeName) {
        std::vector<Texture> textures;
        for(unsigned int i = 0; i < mat->GetTextureCount(type); i++) {
            aiString str;
            mat->GetTexture(type, i, &str);
            
            // Verifica se a textura já foi carregada
            bool skip = false;
            for(unsigned int j = 0; j < textures_loaded.size(); j++) {
                if(textures_loaded[j].path == str.C_Str()) {
                    textures.push_back(textures_loaded[j]);
                    skip = true; 
                    break;
                }
            }
            if(!skip) {
                Texture texture;
                texture.id = TextureFromFile(str.C_Str(), this->directory);
                texture.type = typeName;
                texture.path = str.C_Str();
                textures.push_back(texture);
                textures_loaded.push_back(texture);
            }
        }
        return textures;
    }
};

// Função auxiliar para carregar texturas, tratando caminhos corrompidos pelo Assimp
inline unsigned int TextureFromFile(const char *path, const std::string &directory) {
    std::string filename = std::string(path);

    // 1. Limpeza de caminhos: remove pastas absolutas (C:/...) e mantém apenas o nome do arquivo
    size_t lastSlash = filename.find_last_of("/\\");
    if (lastSlash != std::string::npos) {
        filename = filename.substr(lastSlash + 1);
    }
    
    // 2. Garante que não ficou nenhum resto de unidade de disco (como C:)
    size_t driveColon = filename.find_last_of(":");
    if (driveColon != std::string::npos) {
        filename = filename.substr(driveColon + 1);
    }

    // 3. Monta o caminho correto relativo à pasta do diorama
    std::string fullPath = directory + '/' + filename;

    unsigned int textureID;
    glGenTextures(1, &textureID);
    
    int width, height, nrComponents;
    unsigned char *data = stbi_load(fullPath.c_str(), &width, &height, &nrComponents, 0);
    
    if (data) {
        GLenum format = (nrComponents == 4) ? GL_RGBA : GL_RGB;

        glBindTexture(GL_TEXTURE_2D, textureID);
        glTexImage2D(GL_TEXTURE_2D, 0, format, width, height, 0, format, GL_UNSIGNED_BYTE, data);
        glGenerateMipmap(GL_TEXTURE_2D);

        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_REPEAT);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_REPEAT);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR_MIPMAP_LINEAR);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);

        stbi_image_free(data);
    } else {
        std::cout << "Falha crítica ao carregar textura: " << fullPath << std::endl;
        stbi_image_free(data);
    }

    return textureID;
}

#endif
