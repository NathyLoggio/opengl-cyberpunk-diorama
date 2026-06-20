#include <iostream>
#include <string>
#include <assert.h>
#include <vector>
#include <algorithm>
#include <cctype>
#include <cmath>
#include <filesystem>
#include <limits>

using namespace std;

// GLAD e GLFW
#include <glad/glad.h>
#include <GLFW/glfw3.h>

// GLM
#include <glm/glm.hpp>
#include <glm/gtc/matrix_transform.hpp>
#include <glm/gtc/type_ptr.hpp>

#include <stb_image.h>

// Inclusão da nova arquitetura orientada a objetos
#include "Model.h"

#include <fstream>
#include <sstream>

// Estrutura para guardar cada objeto da cena e as suas transformações
// Tipos de animacao usados pelo scene loader.
// NONE = parado, BEZIER = trajetoria curva, FLOATING = flutuacao vertical.
enum AnimationType { NONE, BEZIER, FLOATING };

// Cada SceneObject representa uma instancia carregada pela cena.txt.
// A tag identifica o objeto; position/rotation/scale controlam a matriz model.
struct SceneObject {
    std::string tag;
    Model* model;
    glm::vec3 position;
    glm::vec3 basePosition;
    glm::vec3 scale;
    glm::vec3 rotation;
    glm::vec3 boundsMin;
    glm::vec3 boundsMax;
    bool selectable;
    AnimationType animation;
    float animationDuration;
    float floatAmplitude;
    glm::vec3 curve[4];
};

struct SceneLight {
    std::string tag;
    glm::vec3 position;
    glm::vec3 color;
    float intensity;
    float constant;
    float linear;
    float quadratic;
};

// Variáveis globais da cena
// Objetos e luzes que existem na cena atual.
std::vector<SceneObject> sceneObjects;
std::vector<SceneLight> sceneLights;
int selectedObject = -1;
int activeMeshGroup = 0;
bool tabWasPressed = false;

using namespace glm;

enum Camera_Movement { FORWARD, BACKWARD, LEFT, RIGHT };

class Camera {
public:
    glm::vec3 Position, Front, Up, Right, WorldUp;
    float Yaw, Pitch, MovementSpeed, MouseSensitivity, Zoom;

    Camera(glm::vec3 position = glm::vec3(0.0f, 0.0f, 3.0f), glm::vec3 up = glm::vec3(0.0f, 1.0f, 0.0f), float yaw = -90.0f, float pitch = 0.0f) 
        : Front(glm::vec3(0.0f, 0.0f, -1.0f)), MovementSpeed(2.5f), MouseSensitivity(0.05f), Zoom(45.0f) {
        Position = position;
        WorldUp = up;
        Yaw = yaw;
        Pitch = pitch;
        updateCameraVectors();
    }

    glm::mat4 GetViewMatrix() {
        // lookAt cria a matriz View a partir da posicao e direcao da camera.
        return glm::lookAt(Position, Position + Front, Up);
    }

    void ProcessKeyboard(Camera_Movement direction, float deltaTime) {
        // deltaTime mantem a velocidade parecida mesmo em maquinas com FPS diferente.
        float velocity = MovementSpeed * deltaTime;
        if (direction == FORWARD) Position += Front * velocity;
        if (direction == BACKWARD) Position -= Front * velocity;
        if (direction == LEFT) Position -= Right * velocity;
        if (direction == RIGHT) Position += Right * velocity;
    }

    void ProcessMouseMovement(float xoffset, float yoffset, bool constrainPitch = true) {
        // O mouse altera yaw e pitch, que definem para onde a camera esta olhando.
        Yaw += xoffset * MouseSensitivity;
        Pitch += yoffset * MouseSensitivity;
        if (constrainPitch) {
            if (Pitch > 89.0f) Pitch = 89.0f;
            if (Pitch < -89.0f) Pitch = -89.0f;
        }
        updateCameraVectors();
    }

    void ProcessMouseScroll(float yoffset) {
        // O scroll altera o campo de visao, criando o efeito de zoom.
        Zoom -= yoffset;
        if (Zoom < 1.0f) Zoom = 1.0f;
        if (Zoom > 45.0f) Zoom = 45.0f;
    }

private:
    void updateCameraVectors() {
        // Converte yaw/pitch em vetores normalizados: frente, direita e cima.
        glm::vec3 front;
        front.x = cos(glm::radians(Yaw)) * cos(glm::radians(Pitch));
        front.y = sin(glm::radians(Pitch));
        front.z = sin(glm::radians(Yaw)) * cos(glm::radians(Pitch));
        Front = glm::normalize(front);
        Right = glm::normalize(glm::cross(Front, WorldUp));  
        Up    = glm::normalize(glm::cross(Right, Front));
    }
};

const GLuint WIDTH = 800, HEIGHT = 600;

Camera camera(glm::vec3(0.0f, 2.0f, 5.0f)); // Editando de novo a Camera para uma posição mais alta e afastada (TESTING)
float lastX = WIDTH / 2.0f;
float lastY = HEIGHT / 2.0f;
bool firstMouse = true;

float deltaTime = 0.0f;
float lastFrame = 0.0f;

glm::mat4 GetModelMatrix(const SceneObject& obj) {
    // Monta a matriz Model da instancia: translacao, rotacao e escala no mundo.
    glm::mat4 modelMatrix = glm::translate(glm::mat4(1.0f), obj.position);
    modelMatrix = glm::rotate(modelMatrix, glm::radians(obj.rotation.x), glm::vec3(1.0f, 0.0f, 0.0f));
    modelMatrix = glm::rotate(modelMatrix, glm::radians(obj.rotation.y), glm::vec3(0.0f, 1.0f, 0.0f));
    modelMatrix = glm::rotate(modelMatrix, glm::radians(obj.rotation.z), glm::vec3(0.0f, 0.0f, 1.0f));
    return glm::scale(modelMatrix, obj.scale);
}

void CalculateModelBounds(const Model& model, glm::vec3& boundsMin, glm::vec3& boundsMax) {
    // Calcula a caixa de colisao local do modelo para o teste de selecao por raio.
    boundsMin = glm::vec3(std::numeric_limits<float>::max());
    boundsMax = glm::vec3(std::numeric_limits<float>::lowest());

    for (const auto& mesh : model.meshes) {
        for (const auto& vertex : mesh.vertices) {
            boundsMin = glm::min(boundsMin, vertex.Position);
            boundsMax = glm::max(boundsMax, vertex.Position);
        }
    }

    // Evita uma AABB inválida caso o modelo não tenha sido carregado
    if (model.meshes.empty()) {
        boundsMin = glm::vec3(-0.5f);
        boundsMax = glm::vec3(0.5f);
    }
}

glm::vec3 CubicBezier(const glm::vec3 curve[4], float t) {
    // Bezier cubica: quatro pontos de controle produzem uma trajetoria suave.
    // t varia de 0 a 1; no loop principal ele reinicia para manter a animacao ciclica.
    float u = 1.0f - t;
    return (u * u * u) * curve[0]
         + (3.0f * u * u * t) * curve[1]
         + (3.0f * u * t * t) * curve[2]
         + (t * t * t) * curve[3];
}

int FindObjectIndex(const std::string& tag) {
    for (int i = 0; i < static_cast<int>(sceneObjects.size()); ++i) {
        if (sceneObjects[i].tag == tag) return i;
    }
    return -1;
}

int GetMeshGroup(const std::string& meshName) {
    // Classifica a sub-malha pelo nome vindo do OBJ.
    // Isso permite manipular partes do diorama sem separar o arquivo 3D externamente.
    std::string name = meshName;
    std::transform(name.begin(), name.end(), name.begin(),
        [](unsigned char c) { return static_cast<char>(std::tolower(c)); });

    if (name.find("garbagecan") != std::string::npos) return 1;
    if (name.find("trashbin") != std::string::npos) return 2;
    if (name.rfind("box_", 0) == 0 || name.rfind("box.", 0) == 0) return 3;
    if (name.find("garbagebag") != std::string::npos) return 4;
    return 0;
}

const char* GetMeshGroupName(int group) {
    if (group == 1) return "Lata grande";
    if (group == 2) return "Lixeira pequena";
    if (group == 3) return "Caixas de papelao";
    if (group == 4) return "Sacos de lixo";
    return "Nenhum";
}

void SelectMeshGroup(int group) {
    // Seleciona um grupo de sub-malhas e liga o highlight apenas nelas.
    activeMeshGroup = group;
    if (group > 0) selectedObject = -1;
    int selectedMeshes = 0;

    for (auto& obj : sceneObjects) {
        for (auto& mesh : obj.model->meshes) {
            mesh.selected = group > 0 && GetMeshGroup(mesh.name) == group;
            if (mesh.selected) ++selectedMeshes;
        }
    }

    std::cout << "Grupo ativo: " << GetMeshGroupName(group)
              << " (" << selectedMeshes << " sub-malhas)" << std::endl;
}

bool ProcessMeshGroupInput(GLFWwindow* window) {
    // TAB alterna grupos uma vez por pressionamento, evitando troca acelerada.
    bool tabPressed = glfwGetKey(window, GLFW_KEY_TAB) == GLFW_PRESS;
    if (tabPressed && !tabWasPressed)
        SelectMeshGroup(activeMeshGroup % 4 + 1);
    tabWasPressed = tabPressed;

    if (glfwGetKey(window, GLFW_KEY_1) == GLFW_PRESS && activeMeshGroup != 1) SelectMeshGroup(1);
    if (glfwGetKey(window, GLFW_KEY_2) == GLFW_PRESS && activeMeshGroup != 2) SelectMeshGroup(2);
    if (glfwGetKey(window, GLFW_KEY_3) == GLFW_PRESS && activeMeshGroup != 3) SelectMeshGroup(3);
    if (glfwGetKey(window, GLFW_KEY_4) == GLFW_PRESS && activeMeshGroup != 4) SelectMeshGroup(4);
    if (glfwGetKey(window, GLFW_KEY_0) == GLFW_PRESS && activeMeshGroup != 0) SelectMeshGroup(0);

    if (activeMeshGroup == 0) return false;

    // Com grupo ativo, as teclas abaixo manipulam sub-malhas do diorama.
    float moveSpeed = 2.0f * deltaTime;
    glm::vec3 movement(0.0f);
    if (glfwGetKey(window, GLFW_KEY_LEFT) == GLFW_PRESS) movement.x -= moveSpeed;
    if (glfwGetKey(window, GLFW_KEY_RIGHT) == GLFW_PRESS) movement.x += moveSpeed;
    if (glfwGetKey(window, GLFW_KEY_UP) == GLFW_PRESS) movement.z -= moveSpeed;
    if (glfwGetKey(window, GLFW_KEY_DOWN) == GLFW_PRESS) movement.z += moveSpeed;
    if (glfwGetKey(window, GLFW_KEY_R) == GLFW_PRESS) movement.y += moveSpeed;
    if (glfwGetKey(window, GLFW_KEY_F) == GLFW_PRESS) movement.y -= moveSpeed;

    float rotationDelta = 0.0f;
    if (glfwGetKey(window, GLFW_KEY_Q) == GLFW_PRESS) rotationDelta -= 60.0f * deltaTime;
    if (glfwGetKey(window, GLFW_KEY_E) == GLFW_PRESS) rotationDelta += 60.0f * deltaTime;

    float scaleFactor = 1.0f;
    if (glfwGetKey(window, GLFW_KEY_Z) == GLFW_PRESS) scaleFactor *= std::exp(deltaTime);
    if (glfwGetKey(window, GLFW_KEY_X) == GLFW_PRESS) scaleFactor *= std::exp(-deltaTime);

    for (auto& obj : sceneObjects) {
        for (auto& mesh : obj.model->meshes) {
            if (GetMeshGroup(mesh.name) != activeMeshGroup) continue;

            // Cada mesh possui transformacoes locais independentes.
            mesh.position += movement;
            mesh.rotation.y += rotationDelta;
            mesh.scale *= scaleFactor;
            mesh.scale = glm::max(mesh.scale, glm::vec3(0.05f));
        }
    }

    return true;
}

void PrintMeshGroupSummary() {
    // Imprime no terminal quantas sub-malhas foram detectadas em cada grupo.
    int counts[5] = {0, 0, 0, 0, 0};
    for (const auto& obj : sceneObjects) {
        for (const auto& mesh : obj.model->meshes)
            ++counts[GetMeshGroup(mesh.name)];
    }

    for (int group = 1; group <= 4; ++group)
        std::cout << "Grupo detectado: " << GetMeshGroupName(group)
                  << " (" << counts[group] << " sub-malhas)" << std::endl;
}

void LoadScene(const std::string& filepath) {
    // Le a cena.txt e monta camera, luzes, modelos e animacoes sem hardcode no motor.
    std::filesystem::path scenePath(filepath);
    if (!std::filesystem::exists(scenePath)) scenePath = std::filesystem::path("..") / filepath;

    std::ifstream file(scenePath);
    std::string line;

    if (!file.is_open()) {
        std::cout << "Falha ao abrir o arquivo de cena: " << scenePath.string() << std::endl;
        return;
    }

    while (std::getline(file, line)) {
        if (line.empty() || line[0] == '#') continue; // Ignora linhas vazias e comentários

        std::istringstream iss(line);
        std::string type;
        iss >> type;

        if (type == "CAMERA") {
            // CAMERA define a posicao inicial da camera.
            float x, y, z;
            iss >> x >> y >> z;
            camera.Position = glm::vec3(x, y, z);
        } 
        else if (type == "LIGHT") {
            // LIGHT define uma luz pontual neon com cor, intensidade e atenuacao.
            SceneLight light;
            iss >> light.tag
                >> light.position.x >> light.position.y >> light.position.z
                >> light.color.r >> light.color.g >> light.color.b
                >> light.intensity >> light.constant >> light.linear >> light.quadratic;

            if (sceneLights.size() < 3) sceneLights.push_back(light);
        } 
        else if (type == "MODEL") {
            // MODEL instancia um OBJ com tag, caminho, posicao, escala e modo de interacao.
            std::string tag;
            std::string path;
            std::string interaction;
            float px, py, pz, sx, sy, sz;
            iss >> tag >> path >> px >> py >> pz >> sx >> sy >> sz >> interaction;

            std::filesystem::path modelPath(path);
            if (modelPath.is_relative()) modelPath = scenePath.parent_path() / modelPath;
            
            SceneObject obj{};
            obj.tag = tag;
            obj.model = new Model(modelPath.generic_string());
            obj.position = glm::vec3(px, py, pz);
            obj.basePosition = obj.position;
            obj.scale = glm::vec3(sx, sy, sz);
            obj.rotation = glm::vec3(0.0f);
            obj.selectable = interaction == "INTERACTIVE";
            obj.animation = NONE;
            obj.animationDuration = 1.0f;
            obj.floatAmplitude = 0.0f;
            CalculateModelBounds(*obj.model, obj.boundsMin, obj.boundsMax);
            sceneObjects.push_back(obj);
        }
        else if (type == "BEZIER") {
            // BEZIER associa uma curva parametrica a um objeto ja carregado.
            std::string tag;
            float duration;
            glm::vec3 points[4];
            iss >> tag >> duration;
            for (auto& point : points) iss >> point.x >> point.y >> point.z;

            int objectIndex = FindObjectIndex(tag);

            if (objectIndex >= 0 && objectIndex < static_cast<int>(sceneObjects.size()) && duration > 0.0f) {
                SceneObject& obj = sceneObjects[objectIndex];
                obj.animation = BEZIER;
                obj.animationDuration = duration;
                for (int i = 0; i < 4; ++i) obj.curve[i] = points[i];
            } else {
                std::cout << "Curva Bezier invalida para o objeto " << tag << std::endl;
            }
        }
        else if (type == "SINE") {
            // SINE cria a flutuacao vertical usando seno.
            std::string tag;
            float amplitude, duration;
            iss >> tag >> amplitude >> duration;

            int objectIndex = FindObjectIndex(tag);
            if (objectIndex >= 0 && duration > 0.0f) {
                SceneObject& obj = sceneObjects[objectIndex];
                obj.animation = FLOATING;
                obj.floatAmplitude = amplitude;
                obj.animationDuration = duration;
            } else {
                std::cout << "Animacao senoidal invalida para o objeto " << tag << std::endl;
            }
        }
    }
}

// --- SHADERS: Implementação do Modelo de Phong ---
const GLchar *vertexShaderSource = R"(
#version 330 core
layout (location = 0) in vec3 position;
layout (location = 1) in vec3 normal;
layout (location = 2) in vec2 texc;

uniform mat4 projection;
uniform mat4 view;
uniform mat4 model;

out vec2 texCoord;
out vec3 Normal;
out vec3 FragPos;

void main()
{
    gl_Position = projection * view * model * vec4(position, 1.0);
    FragPos = vec3(model * vec4(position, 1.0)); 
    Normal = mat3(transpose(inverse(model))) * normal;  
    texCoord = texc;
})";

const GLchar *fragmentShaderSource = R"(
#version 330 core
in vec2 texCoord;
in vec3 Normal;
in vec3 FragPos;

out vec4 color;

// Recebe os coeficientes lidos do .mtl via Model.h
struct Material {
    vec3 ambient;
    vec3 diffuse;
    vec3 specular;
    float shininess;
}; 

uniform Material material;
uniform sampler2D texture_diffuse1; // Textura enviada pelo Mesh.h
uniform bool hasDiffuseTexture;
uniform bool selected;

// Parâmetros das três luzes neon
struct PointLight {
    vec3 position;
    vec3 color;
    float intensity;
    float constant;
    float linear;
    float quadratic;
};

uniform PointLight lights[3];
uniform int lightCount;
uniform vec3 viewPos;

void main()
{
    vec3 texColor = hasDiffuseTexture ? vec3(texture(texture_diffuse1, texCoord)) : vec3(1.0);
    vec3 norm = normalize(Normal);

    // Trava de segurança: se a normal veio zerada, aponta para cima
    if (length(norm) == 0.0) norm = vec3(0.0, 1.0, 0.0);

    vec3 viewDir = normalize(viewPos - FragPos);
    vec3 result = vec3(0.0);

    for (int i = 0; i < lightCount; ++i) {
        vec3 lightVector = lights[i].position - FragPos;
        float distance = length(lightVector);
        vec3 lightDir = normalize(lightVector);
        float attenuation = 1.0 / (lights[i].constant
                          + lights[i].linear * distance
                          + lights[i].quadratic * distance * distance);
        vec3 radiance = lights[i].color * lights[i].intensity * attenuation;

        // Ambiente colorido, difusa e especular de Phong
        vec3 ambient = material.ambient * texColor * radiance * 0.08;
        float diff = max(dot(norm, lightDir), 0.0);
        vec3 diffuse = material.diffuse * texColor * diff * radiance;
        vec3 reflectDir = reflect(-lightDir, norm);
        float spec = pow(max(dot(viewDir, reflectDir), 0.0), material.shininess);
        vec3 specular = material.specular * spec * radiance;
        result += ambient + diffuse + specular;
    }

    // Realce avermelhado do objeto selecionado
    if (selected) result = mix(result, vec3(1.0, 0.12, 0.12), 0.45);

    // Mapeamento de tom para preservar as cores neon mais intensas
    result = result / (result + vec3(1.0));
    result = pow(result, vec3(1.0 / 2.2));
    color = vec4(result, 1.0);
})";

int setupShader();

bool IntersectAABB(const glm::vec3& rayOrigin, const glm::vec3& rayDirection,
                   const glm::vec3& boundsMin, const glm::vec3& boundsMax, float& distance) {
    // Testa se o raio da camera atravessa a AABB do objeto. Axis Alignbed Bounding Box
    // Se atravessar, retorna a distancia para escolher o objeto mais proximo.
    float nearDistance = 0.0f;
    float farDistance = std::numeric_limits<float>::max();

    for (int axis = 0; axis < 3; ++axis) {
        if (std::abs(rayDirection[axis]) < 0.000001f) {
            if (rayOrigin[axis] < boundsMin[axis] || rayOrigin[axis] > boundsMax[axis]) return false;
            continue; 
        }

        float first = (boundsMin[axis] - rayOrigin[axis]) / rayDirection[axis];
        float second = (boundsMax[axis] - rayOrigin[axis]) / rayDirection[axis];
        if (first > second) std::swap(first, second);

        nearDistance = std::max(nearDistance, first);
        farDistance = std::min(farDistance, second);
        if (nearDistance > farDistance) return false;
    }

    distance = nearDistance;
    return farDistance >= 0.0f;
}

void SelectObject() {
    // Sai do modo de grupos e tenta selecionar uma entidade interativa pelo centro da camera.
    if (activeMeshGroup != 0) SelectMeshGroup(0);
    selectedObject = -1;
    float closestDistance = std::numeric_limits<float>::max();

    // No modo FPS, o clique dispara um raio pelo centro da visão
    for (int i = 0; i < static_cast<int>(sceneObjects.size()); ++i) {
        const SceneObject& obj = sceneObjects[i];
        if (!obj.selectable) continue;

        glm::mat4 inverseModel = glm::inverse(GetModelMatrix(obj));
        glm::vec3 localOrigin = glm::vec3(inverseModel * glm::vec4(camera.Position, 1.0f));
        glm::vec3 localDirection = glm::vec3(inverseModel * glm::vec4(camera.Front, 0.0f));

        float hitDistance;
        if (IntersectAABB(localOrigin, localDirection, obj.boundsMin, obj.boundsMax, hitDistance)
            && hitDistance < closestDistance) {
            closestDistance = hitDistance;
            selectedObject = i;
        }
    }

    if (selectedObject >= 0)
        std::cout << "Objeto selecionado: " << selectedObject << std::endl;
    else
        std::cout << "Nenhum objeto selecionado" << std::endl;
}

void mouse_callback(GLFWwindow* window, double xposIn, double yposIn) {
    // Captura o deslocamento do mouse para girar a camera FPS.
    float xpos = static_cast<float>(xposIn);
    float ypos = static_cast<float>(yposIn);
    if (firstMouse) {
        lastX = xpos;
        lastY = ypos;
        firstMouse = false;
    }
    float xoffset = xpos - lastX;
    float yoffset = lastY - ypos; 
    lastX = xpos;
    lastY = ypos;
    camera.ProcessMouseMovement(xoffset, yoffset);
}

void scroll_callback(GLFWwindow* window, double xoffset, double yoffset) {
    // Scroll controla o zoom da camera.
    camera.ProcessMouseScroll(static_cast<float>(yoffset));
}

void mouse_button_callback(GLFWwindow* window, int button, int action, int mods) {
    // Clique esquerdo dispara o Ray Casting de selecao.
    if (button == GLFW_MOUSE_BUTTON_LEFT && action == GLFW_PRESS) SelectObject();
}

void processInput(GLFWwindow *window) {
    // Entrada principal do teclado: camera, grupos e objeto selecionado.
    if (glfwGetKey(window, GLFW_KEY_ESCAPE) == GLFW_PRESS)
        glfwSetWindowShouldClose(window, true);
    if (glfwGetKey(window, GLFW_KEY_W) == GLFW_PRESS)
        camera.ProcessKeyboard(FORWARD, deltaTime);
    if (glfwGetKey(window, GLFW_KEY_S) == GLFW_PRESS)
        camera.ProcessKeyboard(BACKWARD, deltaTime);
    if (glfwGetKey(window, GLFW_KEY_A) == GLFW_PRESS)
        camera.ProcessKeyboard(LEFT, deltaTime);
    if (glfwGetKey(window, GLFW_KEY_D) == GLFW_PRESS)
        camera.ProcessKeyboard(RIGHT, deltaTime);

    // Quando há um grupo ativo, os comandos atuam nas sub-malhas
    if (ProcessMeshGroupInput(window)) return;

    if (selectedObject < 0 || selectedObject >= static_cast<int>(sceneObjects.size())) return;

    SceneObject& obj = sceneObjects[selectedObject];
    float moveSpeed = 2.0f * deltaTime;
    glm::vec3 movement(0.0f);
    if (glfwGetKey(window, GLFW_KEY_LEFT) == GLFW_PRESS) movement.x -= moveSpeed;
    if (glfwGetKey(window, GLFW_KEY_RIGHT) == GLFW_PRESS) movement.x += moveSpeed;
    if (glfwGetKey(window, GLFW_KEY_UP) == GLFW_PRESS) movement.z -= moveSpeed;
    if (glfwGetKey(window, GLFW_KEY_DOWN) == GLFW_PRESS) movement.z += moveSpeed;
    if (glfwGetKey(window, GLFW_KEY_PAGE_UP) == GLFW_PRESS) movement.y += moveSpeed;
    if (glfwGetKey(window, GLFW_KEY_PAGE_DOWN) == GLFW_PRESS) movement.y -= moveSpeed;
    obj.basePosition += movement;
    obj.position += movement;

    bool reverse = glfwGetKey(window, GLFW_KEY_LEFT_SHIFT) == GLFW_PRESS
                || glfwGetKey(window, GLFW_KEY_RIGHT_SHIFT) == GLFW_PRESS;
    float direction = reverse ? -1.0f : 1.0f;

    // R rotaciona no eixo Y; Shift inverte o sentido
    if (glfwGetKey(window, GLFW_KEY_R) == GLFW_PRESS)
        obj.rotation.y += direction * 60.0f * deltaTime;

    // E altera a escala uniformemente; Shift reduz o objeto
    if (glfwGetKey(window, GLFW_KEY_E) == GLFW_PRESS) {
        float scaleFactor = std::exp(direction * deltaTime);
        obj.scale *= scaleFactor;
        obj.scale = glm::max(obj.scale, glm::vec3(0.05f));
    }
}

int main()
{
    // Inicializa GLFW, cria a janela e registra callbacks de mouse/scroll/clique.
    glfwInit();
    GLFWwindow *window = glfwCreateWindow(WIDTH, HEIGHT, "Diorama Cyberpunk - Phong", nullptr, nullptr);
    glfwMakeContextCurrent(window);

    glfwSetCursorPosCallback(window, mouse_callback);
    glfwSetScrollCallback(window, scroll_callback);
    glfwSetMouseButtonCallback(window, mouse_button_callback);
    glfwSetInputMode(window, GLFW_CURSOR, GLFW_CURSOR_DISABLED);

    if (!gladLoadGLLoader((GLADloadproc)glfwGetProcAddress)) {
        std::cout << "Failed to initialize GLAD" << std::endl;
        return -1;
    }

    glViewport(0, 0, WIDTH, HEIGHT);
    glEnable(GL_DEPTH_TEST);
    glDisable(GL_CULL_FACE); 

    GLuint shaderID = setupShader();

    // A cena passa a ser orquestrada pelo arquivo de configuracao.
    LoadScene("cena.txt");
    PrintMeshGroupSummary();

    glUseProgram(shaderID);

    while (!glfwWindowShouldClose(window)) {
        // Calcula o tempo entre frames para movimentos independentes do FPS.
        float currentFrame = static_cast<float>(glfwGetTime());
        deltaTime = currentFrame - lastFrame;
        lastFrame = currentFrame;

        processInput(window);
        glfwPollEvents();

        // Atualiza cada animação de acordo com a sua predefinição
        for (int i = 0; i < static_cast<int>(sceneObjects.size()); ++i) {
            SceneObject& obj = sceneObjects[i];

            if (obj.animation == BEZIER) {
                // Suzanne: percorre a curva de Bezier em loop continuo.
                float t = std::fmod(currentFrame, obj.animationDuration) / obj.animationDuration;
                obj.position = obj.basePosition + CubicBezier(obj.curve, t);
            }
            else if (obj.animation == FLOATING && i != selectedObject) {
                // Caixa: flutua com seno enquanto nao estiver selecionada.
                float phase = (currentFrame / obj.animationDuration) * 2.0f * 3.14159265f;
                obj.position = obj.basePosition + glm::vec3(0.0f, std::sin(phase) * obj.floatAmplitude, 0.0f);
            }
        }

        glClearColor(0.1f, 0.1f, 0.1f, 1.0f);
        glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);

        glUseProgram(shaderID);

        glm::mat4 projection = glm::perspective(glm::radians(camera.Zoom), (float)WIDTH/(float)HEIGHT, 0.1f, 5000.0f);
        glUniformMatrix4fv(glGetUniformLocation(shaderID, "projection"), 1, GL_FALSE, glm::value_ptr(projection));

        // View vem da camera; Projection usa o zoom atual do scroll.
        glm::mat4 view = camera.GetViewMatrix();
        glUniformMatrix4fv(glGetUniformLocation(shaderID, "view"), 1, GL_FALSE, glm::value_ptr(view));

        // Enviar as três luzes dinâmicas do arquivo de texto para a GPU
        glUniform1i(glGetUniformLocation(shaderID, "lightCount"), static_cast<int>(sceneLights.size()));
        for (int i = 0; i < static_cast<int>(sceneLights.size()); ++i) {
            const SceneLight& light = sceneLights[i];
            std::string prefix = "lights[" + std::to_string(i) + "].";
            glUniform3fv(glGetUniformLocation(shaderID, (prefix + "position").c_str()), 1, glm::value_ptr(light.position));
            glUniform3fv(glGetUniformLocation(shaderID, (prefix + "color").c_str()), 1, glm::value_ptr(light.color));
            glUniform1f(glGetUniformLocation(shaderID, (prefix + "intensity").c_str()), light.intensity);
            glUniform1f(glGetUniformLocation(shaderID, (prefix + "constant").c_str()), light.constant);
            glUniform1f(glGetUniformLocation(shaderID, (prefix + "linear").c_str()), light.linear);
            glUniform1f(glGetUniformLocation(shaderID, (prefix + "quadratic").c_str()), light.quadratic);
        }
        glUniform3fv(glGetUniformLocation(shaderID, "viewPos"), 1, glm::value_ptr(camera.Position));

        // 4. Desenhar os modelos do Scene Loader
        for (int i = 0; i < static_cast<int>(sceneObjects.size()); ++i) {
            // Cada objeto recebe sua matriz model; depois o Model desenha mesh por mesh.
            const SceneObject& obj = sceneObjects[i];
            glm::mat4 modelMatrix = GetModelMatrix(obj);
            obj.model->Draw(shaderID, modelMatrix, i == selectedObject);
        }

        glfwSwapBuffers(window);
    }

    for (auto& obj : sceneObjects) delete obj.model;
    glfwTerminate();
    return 0;
}

int setupShader() {
    // Compila vertex/fragment shader e gera o programa usado na renderizacao.
    GLuint vertexShader = glCreateShader(GL_VERTEX_SHADER);
    glShaderSource(vertexShader, 1, &vertexShaderSource, NULL);
    glCompileShader(vertexShader);
    
    GLint success; GLchar infoLog[512];
    glGetShaderiv(vertexShader, GL_COMPILE_STATUS, &success);
    if (!success) {
        glGetShaderInfoLog(vertexShader, 512, NULL, infoLog);
        std::cout << "ERROR::SHADER::VERTEX::COMPILATION_FAILED\n" << infoLog << std::endl;
    }
    
    GLuint fragmentShader = glCreateShader(GL_FRAGMENT_SHADER);
    glShaderSource(fragmentShader, 1, &fragmentShaderSource, NULL);
    glCompileShader(fragmentShader);
    
    glGetShaderiv(fragmentShader, GL_COMPILE_STATUS, &success);
    if (!success) {
        glGetShaderInfoLog(fragmentShader, 512, NULL, infoLog);
        std::cout << "ERROR::SHADER::FRAGMENT::COMPILATION_FAILED\n" << infoLog << std::endl;
    }
    
    GLuint shaderProgram = glCreateProgram();
    glAttachShader(shaderProgram, vertexShader);
    glAttachShader(shaderProgram, fragmentShader);
    glLinkProgram(shaderProgram);
    
    glGetProgramiv(shaderProgram, GL_LINK_STATUS, &success);
    if (!success) {
        glGetProgramInfoLog(shaderProgram, 512, NULL, infoLog);
        std::cout << "ERROR::SHADER::PROGRAM::LINKING_FAILED\n" << infoLog << std::endl;
    }
    glDeleteShader(vertexShader);
    glDeleteShader(fragmentShader);

    return shaderProgram;
}
