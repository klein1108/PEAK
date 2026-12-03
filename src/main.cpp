//     Universidade Federal do Rio Grande do Sul
//             Instituto de Informática
//       Departamento de Informática Aplicada
//
//    INF01047 Computação Gráfica e Visualização I
//               Prof. Eduardo Gastal
//
//     CÓDIGO BASE PARA O TRABALHO FINAL
//

// Arquivos "headers" padrões de C podem ser incluídos em um
// programa C++, sendo necessário somente adicionar o caractere
// "c" antes de seu nome, e remover o sufixo ".h". Exemplo:
//    #include <stdio.h> // Em C
//  vira
//    #include <cstdio> // Em C++
//
#include <cmath>
#include <cstdio>
#include <cstdlib>

// Headers abaixo são específicos de C++
#include <set>
#include <map>
#include <stack>
#include <string>
#include <vector>
#include <limits>
#include <fstream>
#include <sstream>
#include <stdexcept>
#include <algorithm>

// Headers das bibliotecas OpenGL
#include <glad/glad.h>  // Criação de contexto OpenGL 3.3
#include <GLFW/glfw3.h> // Criação de janelas do sistema operacional

// Headers da biblioteca GLM: criação de matrizes e vetores.
#include <glm/mat4x4.hpp>
#include <glm/vec4.hpp>
#include <glm/gtc/type_ptr.hpp>

// Headers da biblioteca para carregar modelos obj
#include <tiny_obj_loader.h>

#include <stb_image.h>

// Headers locais, definidos na pasta "include/"
#include "utils.h"
#include "matrices.h"
#include "backpack.h"
#include "hand_itens.h"
#include "character.h"
#include "health.h"
#include "hud_vida.h"
#include "hud_itens.h"
#include "camera.h"

#define BOX 7
#define SPHERE 0
#define BUNNY 1
#define PLANE 2
#define CHARACTER_BODY 3
#define CHARACTER_HEAD 4
#define CHARACTER_CLOTHES 5
#define CHARACTER_HAT 6
#define HAND 8
#define BACKPACK 9
#define WALL 11
#define ROCK 10
#define APPLE 12

// Posição (no referencial do personagem) onde o item aparece na mão direita em
// 3ª pessoa. Ajuste se o item não ficar exatamente na mão do modelo.
#define MAO_3P_X -1.2f
#define MAO_3P_Y 2.3f
#define MAO_3P_Z 0.3f



#define GROUND_DEFAULT_SX 200.0f
#define GROUND_DEFAULT_SY 1.0f
#define GROUND_DEFAULT_SZ 200.0f

#define CLIMB_REACH 0.6f
#define MOUSE_SENS 0.0015f

// Estrutura que representa um modelo geométrico carregado a partir de um
// arquivo ".obj". Veja https://en.wikipedia.org/wiki/Wavefront_.obj_file .
struct ObjModel
{
    tinyobj::attrib_t attrib;
    std::vector<tinyobj::shape_t> shapes;
    std::vector<tinyobj::material_t> materials;

    // Este construtor lê o modelo de um arquivo utilizando a biblioteca tinyobjloader.
    // Veja: https://github.com/syoyo/tinyobjloader
    ObjModel(const char *filename, const char *basepath = NULL, bool triangulate = true)
    {
        printf("Carregando objetos do arquivo \"%s\"...\n", filename);

        // Se basepath == NULL, então setamos basepath como o dirname do
        // filename, para que os arquivos MTL sejam corretamente carregados caso
        // estejam no mesmo diretório dos arquivos OBJ.
        std::string fullpath(filename);
        std::string dirname;
        if (basepath == NULL)
        {
            auto i = fullpath.find_last_of("/");
            if (i != std::string::npos)
            {
                dirname = fullpath.substr(0, i + 1);
                basepath = dirname.c_str();
            }
        }

        std::string warn;
        std::string err;
        bool ret = tinyobj::LoadObj(&attrib, &shapes, &materials, &warn, &err, filename, basepath, triangulate);

        if (!err.empty())
            fprintf(stderr, "\n%s\n", err.c_str());

        if (!ret)
            throw std::runtime_error("Erro ao carregar modelo.");

        for (size_t shape = 0; shape < shapes.size(); ++shape)
        {
            if (shapes[shape].name.empty())
            {
                fprintf(stderr,
                        "*********************************************\n"
                        "Erro: Objeto sem nome dentro do arquivo '%s'.\n"
                        "Veja https://www.inf.ufrgs.br/~eslgastal/fcg-faq-etc.html#Modelos-3D-no-formato-OBJ .\n"
                        "*********************************************\n",
                        filename);
                throw std::runtime_error("Objeto sem nome.");
            }
            printf("- Objeto '%s'\n", shapes[shape].name.c_str());
        }

        printf("OK.\n");
    }
};

// Declaração de funções utilizadas para pilha de matrizes de modelagem.
void PushMatrix(glm::mat4 M);
void PopMatrix(glm::mat4 &M);

// Declaração de várias funções utilizadas em main().  Essas estão definidas
// logo após a definição de main() neste arquivo.
void BuildTrianglesAndAddToVirtualScene(ObjModel *);                         // Constrói representação de um ObjModel como malha de triângulos para renderização
void ComputeNormals(ObjModel *model);                                        // Computa normais de um ObjModel, caso não existam.
void LoadShadersFromFiles();                                                 // Carrega os shaders de vértice e fragmento, criando um programa de GPU
void LoadTextureImage(const char *filename);                                 // Função que carrega imagens de textura
void DrawVirtualObject(const char *object_name);                             // Desenha um objeto armazenado em g_VirtualScene
void DrawVirtualObjectMaterials(const char *object_name);                    // Desenha um objeto trecho a trecho, com a cor Kd de cada material
GLuint LoadShader_Vertex(const char *filename);                              // Carrega um vertex shader
GLuint LoadShader_Fragment(const char *filename);                            // Carrega um fragment shader
void LoadShader(const char *filename, GLuint shader_id);                     // Função utilizada pelas duas acima
GLuint CreateGpuProgram(GLuint vertex_shader_id, GLuint fragment_shader_id); // Cria um programa de GPU
void PrintObjModelInfo(ObjModel *);                                          // Imprime no terminal informações sobre um modelo geométrico carregado a partir de um arquivo ".obj"
void BuildBoxAndAddToVirtualScene(const char *name);     // Constrói um cubo (caixa) e adiciona o mesmo na cena virtual
void BuildRockAndAddToVirtualScene(const char *name, glm::vec3 half, float r,float amp, float freq, float seed, int N = 24); 
void BuildIrregularPyramidRockAndAddToVirtualScene(const char *name, float base_radius, float height, bool invertida, float noise_amp = 0.18f, float tip_roundness = 0.22f, float seed = 1.0f, int sides = 7);
bool ResolvePlayerBoxCollisions(Player &player, float radius, float height);
bool TryMantleOnTopOfBoxes(Player &player, float radius, float height);
void UpdatePlayerClimbState(Player &player, float radius, float height);
void BuildRockColliders();
bool ResolvePlayerRockCollisions(Player &p, float radius, float height);
void BuildHemisphereRockAndAddToVirtualScene(const char *name,float radius,float height_scale = 0.85f, float noise_amp = 0.14f, float seed = 1.0f,int rings = 8,int sides = 14);
void BuildPointedEllipsoidRockAndAddToVirtualScene(const char *name,glm::vec3 radii,float sharpness = 0.45f,float noise_amp = 0.12f,float seed = 1.0f,int rings = 10,int sides = 14);

// Declaração de funções auxiliares para renderizar texto dentro da janela
// OpenGL. Estas funções estão definidas no arquivo "textrendering.cpp".
void TextRendering_Init();
float TextRendering_LineHeight(GLFWwindow *window);
float TextRendering_CharWidth(GLFWwindow *window);
void TextRendering_PrintString(GLFWwindow *window, const std::string &str, float x, float y, float scale = 1.0f);
void TextRendering_PrintMatrix(GLFWwindow *window, glm::mat4 M, float x, float y, float scale = 1.0f);
void TextRendering_PrintVector(GLFWwindow *window, glm::vec4 v, float x, float y, float scale = 1.0f);
void TextRendering_PrintMatrixVectorProduct(GLFWwindow *window, glm::mat4 M, glm::vec4 v, float x, float y, float scale = 1.0f);
void TextRendering_PrintMatrixVectorProductMoreDigits(GLFWwindow *window, glm::mat4 M, glm::vec4 v, float x, float y, float scale = 1.0f);
void TextRendering_PrintMatrixVectorProductDivW(GLFWwindow *window, glm::mat4 M, glm::vec4 v, float x, float y, float scale = 1.0f);

// Funções abaixo renderizam como texto na janela OpenGL algumas matrizes e
// outras informações do programa. Definidas após main().
void TextRendering_ShowModelViewProjection(GLFWwindow *window, glm::mat4 projection, glm::mat4 view, glm::mat4 model, glm::vec4 p_model);
void TextRendering_ShowEulerAngles(GLFWwindow *window);
void TextRendering_ShowProjection(GLFWwindow *window);
void TextRendering_ShowFramesPerSecond(GLFWwindow *window);

// Funções callback para comunicação com o sistema operacional e interação do
// usuário. Veja mais comentários nas definições das mesmas, abaixo.
void FramebufferSizeCallback(GLFWwindow *window, int width, int height);
void ErrorCallback(int error, const char *description);
void KeyCallback(GLFWwindow *window, int key, int scancode, int action, int mode);
void MouseButtonCallback(GLFWwindow *window, int button, int action, int mods);
void CursorPosCallback(GLFWwindow *window, double xpos, double ypos);
void ScrollCallback(GLFWwindow *window, double xoffset, double yoffset);

// Itens / mochila
void MostrarMensagem(const std::string &msg);
void MenuMochila_Confirmar();
void DesenharItemMao(const Item &item, const glm::mat4 &modelo);

// Trecho de um objeto que usa um único material (cor Kd do arquivo .mtl)
struct SubMesh
{
    size_t first_index; // primeiro índice dentro do vetor indices[]
    size_t num_indices; // quantidade de índices deste trecho
    glm::vec3 kd;       // cor difusa do material
};

// Definimos uma estrutura que armazenará dados necessários para renderizar
// cada objeto da cena virtual.
struct SceneObject
{
    std::string name;              // Nome do objeto
    size_t first_index;            // Índice do primeiro vértice dentro do vetor indices[] definido em BuildTrianglesAndAddToVirtualScene()
    size_t num_indices;            // Número de índices do objeto dentro do vetor indices[] definido em BuildTrianglesAndAddToVirtualScene()
    GLenum rendering_mode;         // Modo de rasterização (GL_TRIANGLES, GL_TRIANGLE_STRIP, etc.)
    GLuint vertex_array_object_id; // ID do VAO onde estão armazenados os atributos do modelo
    glm::vec3 bbox_min;            // Axis-Aligned Bounding Box do objeto
    glm::vec3 bbox_max;
    std::vector<SubMesh> parts; // trechos por material (usado pela mochila)
    std::vector<glm::vec3> tris;
};

// Estrutura que representa um paralelepípedo (caixa) na cena virtual.
struct BoxObject
{
    glm::vec3 pos;   // centro da base
    glm::vec3 scale; // largura, altura, profundidade
    int type; // BOX = pedra normal, WALL = paredão
    
};

struct ClimbContact
{
    bool hit = false;
    glm::vec3 point = glm::vec3(0.0f);
    glm::vec3 normal = glm::vec3(0.0f);
    float distance = 0.0f;
};

// Estrutura que representa um triângulo na cena virtual.
struct Tri { glm::vec3 a, b, c; };

//estrutura que representa uma rocha na cena virtual, com seu nome, posição, escala, triângulos e caixa envolvente
struct RockObject
{
    std::string mesh_name;
    glm::vec3 pos;         // posição no mundo
    glm::vec3 scale;       // escala (x, y, z)
    std::vector<Tri> tris; // triângulos em coordenadas de mundo (preenchido no main)
    glm::vec3 bmin, bmax;  // caixa envolvente em coordenadas de mundo
};


// Vetor independente de rochas na cena
std::vector<RockObject> g_Rocks = {
    {"rock_A", {-12.0f, 2.0f, -130.0f}, {2.0f, 2.0f, 2.0f}},
    {"rock_B", { -6.0f, 2.0f, -130.0f}, {2.0f, 2.0f, 2.0f}},
    {"rock_C", {  0.0f, 2.0f, 20.0f}, {20.0f, 60.0f, 20.0f}},
    {"rock_D", {  6.0f, 2.0f, -130.0f}, {2.0f, 2.0f, 2.0f}},
    {"rock_E", { 12.0f, 2.0f, -130.0f}, {2.0f, 2.0f, 2.0f}},
    {"rock_pyramid",     {-18.0f, 0.0f, -110.0f}, {1.0f, 1.0f, 1.0f}},
    {"rock_inv_pyramid", { 34.0f, 80.0f, 79.0f}, {10.0f, 10.0f, 5.0f}},
    
    
    {"rock_A",{0.0f, 85.0f, 200.0f}, {150.0f, 175.0f, 90.0f}},
    {"rock_A", {-60.0f, 60.0f, 80.0f}, {30.0f, 30.0f, 30.0f}},

    {"rock_hemisphere", {15.0f, 0.0f, 10.0f}, {15.0f, 10.0f, 15.0f}},
    {"rock_hemisphere", {-10.0f, 0.0f, -54.0f}, {12.0f, 8.0f, 13.0f}},
    {"rock_hemisphere", {-36.0f, 0.0f, -12.0f}, {12.0f, 4.0f, 13.0f}},
    {"rock_hemisphere", {-39.0f, 0.0f, 41.0f}, {15.0f, 17.0f, 15.0f}},
    {"rock_hemisphere", {11.0f, 0.0f, 68.0f}, {15.0f, 5.0f, 15.0f}},
    {"rock_hemisphere", {-92.0f, 0.0f, 18.0f}, {17.0f, 6.0f, 17.0f}},
    {"rock_hemisphere", {55.0f, 0.0f, 61.0f}, {20.0f, 23.0f, 20.0f}},
    {"rock_hemisphere", {-5.0f, 0.0f, -106.0f}, {10.0f, 4.0f, 8.0f}},

    
    {"rock_inv_pyramid", { -17.6f, 20.0f, -7.2f}, {4.0f, 5.0f, 3.0f}},
    {"rock_inv_pyramid", { -71.6f, 55.0f, 54.2f}, {8.0f, 6.0f, 7.0f}},
    {"rock_ellipsoid",  { 27.0f, 100.1f, 43.0f}, {10.0f, 10.0f, 10.0f}},
    {"rock_pyramid",     {3.38f, 0.0f, -71.0f}, {2.0f, 5.0f, 3.0f}},
    {"rock_pyramid",     {-20.0f, 0.0f, -90.0f}, {4.0f, 6.0f, 7.0f}},
    {"rock_pyramid",     {-78.0f, 0.0f, 9.0f}, {3.0f, 6.0f, 3.0f}},
    {"rock_pyramid",     {-100.0f, 0.0f, 60.0f}, {10.0f, 12.0f, 12.0f}},

    {"rock_C", {  -1.0f, 2.0f, 63.0f}, {40.0f, 80.0f, 40.0f}},
    {"rock_C", {  -42.0f, 100.0f, 33.0f}, {15.0f, 20.0f, 15.0f}},
    

};

// VETOR DE CAIXAS NA CENA VIRTUAL
std::vector<BoxObject> g_Boxes = {

    {{-0.3f, 0.0f, -140.0f}, {6.0f, 20.0f, 6.0f}},

    {{-7.3f, 0.0f, -15.0f}, {6.0f, 23.0f, 6.0f}},
    {{-12.0f, 0.0f, -24.0f}, {5.0f, 19.0f, 5.0f}},
    {{-1.75f, 0.0f, -26.0f}, {4.0f, 15.0f, 4.0f}},
    {{-87.0f, 77.0f, 78.0f}, {15.0f, 20.0f, 15.0f}},
};

// Abaixo definimos variáveis globais utilizadas em várias funções do código.

// A cena virtual é uma lista de objetos nomeados, guardados em um dicionário
// (map).  Veja dentro da função BuildTrianglesAndAddToVirtualScene() como que são incluídos
// objetos dentro da variável g_VirtualScene, e veja na função main() como
// estes são acessados.
std::map<std::string, SceneObject> g_VirtualScene;

// Pilha que guardará as matrizes de modelagem.
std::stack<glm::mat4> g_MatrixStack;

// Razão de proporção da janela (largura/altura). Veja função FramebufferSizeCallback().
float g_ScreenRatio = 1.0f;

// Ângulos de Euler que controlam a rotação de um dos cubos da cena virtual
float g_AngleX = 0.0f;
float g_AngleY = 0.0f;
float g_AngleZ = 0.0f;

// "g_LeftMouseButtonPressed = true" se o usuário está com o botão esquerdo do mouse
// pressionado no momento atual. Veja função MouseButtonCallback().
bool g_LeftMouseButtonPressed = false;
bool g_RightMouseButtonPressed = false;  // Análogo para botão direito do mouse
bool g_MiddleMouseButtonPressed = false; // Análogo para botão do meio do mouse

// Variáveis que definem a câmera em coordenadas esféricas, controladas pelo
// usuário através do mouse (veja função CursorPosCallback()). A posição
// efetiva da câmera é calculada dentro da função main(), dentro do loop de
// renderização.
float g_CameraTheta = 0.0f;    // Ângulo no plano ZX em relação ao eixo Z
float g_CameraPhi = 0.0f;      // Ângulo em relação ao eixo Y
float g_CameraDistance = 3.5f; // Distância da câmera para a origem

// Variáveis que controlam rotação do antebraço
float g_ForearmAngleZ = 0.0f;
float g_ForearmAngleX = 0.0f;

// Variáveis que controlam translação do torso
float g_TorsoPositionX = 0.0f;
float g_TorsoPositionY = 0.0f;

// Variável que controla o tipo de projeção utilizada: perspectiva ou ortográfica.
bool g_UsePerspectiveProjection = true;

// Variável que controla se o texto informativo será mostrado na tela.
bool g_ShowInfoText = true;

// Variáveis que definem um programa de GPU (shaders). Veja função LoadShadersFromFiles().
GLuint g_GpuProgramID = 0;
GLint g_model_uniform;
GLint g_view_uniform;
GLint g_projection_uniform;
GLint g_object_id_uniform;
GLint g_bbox_min_uniform;
GLint g_bbox_max_uniform;
GLint g_material_kd_uniform;

// Número de texturas carregadas pela função LoadTextureImage()
GLuint g_NumLoadedTextures = 0;

bool CameraPointInsideSolid(const glm::vec3 &p, float margin)
{
    // Chão (plano em y = 0)
    if (p.y < margin)
        return true;

    // Caixas e paredão
    for (const BoxObject &b : g_Boxes)
    {
        if (p.x > b.pos.x - b.scale.x / 2 - margin && p.x < b.pos.x + b.scale.x / 2 + margin &&
            p.y > b.pos.y - margin               && p.y < b.pos.y + b.scale.y + margin &&
            p.z > b.pos.z - b.scale.z / 2 - margin && p.z < b.pos.z + b.scale.z / 2 + margin)
            return true;
    }
    return false;
}

void ApplyCameraCollision(Camera &cam)
{
    if (cam.isPrimeiraPessoa)
        return;

    glm::vec3 target  = glm::vec3(cam.lookat_l);
    glm::vec3 desired = glm::vec3(cam.position_c);
    glm::vec3 d = desired - target;

    const int   steps  = 60;
    const float margin = 0.4f;
    float tFree = 1.0f;

    for (int i = 1; i <= steps; ++i)
    {
        float t = (float)i / steps;
        if (CameraPointInsideSolid(target + d * t, margin))
        {
            tFree = (float)(i - 1) / steps;
            break;
        }
    }

    const float tMin = 0.15f;
    if (tFree < tMin) tFree = tMin;

    glm::vec3 newPos = target + d * tFree;
    cam.position_c  = glm::vec4(newPos, 1.0f);
    cam.view_vector = cam.lookat_l - cam.position_c;
}

Player player(0.0f, 0.0f, -150.0f);

Backpack mochila;

HandItens maos;          // itens nas mãos (teclas 1 e 2)
MenuMochila menuMochila; // roda da mochila
HudItens hudItens;

std::string g_MsgHud; // mensagem curta na tela
float g_MsgTempo = 0.0f;

Health vida;

HudVida hudVida;

Camera camera;

float tempoAnterior = (float)glfwGetTime();

int main(int argc, char *argv[])
{
    // Inicializamos a biblioteca GLFW, utilizada para criar uma janela do
    // sistema operacional, onde poderemos renderizar com OpenGL.
    int success = glfwInit();
    if (!success)
    {
        fprintf(stderr, "ERROR: glfwInit() failed.\n");
        std::exit(EXIT_FAILURE);
    }

    // Definimos o callback para impressão de erros da GLFW no terminal
    glfwSetErrorCallback(ErrorCallback);

    // Pedimos para utilizar OpenGL versão 3.3 (ou superior)
    glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR, 3);
    glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR, 3);

#ifdef __APPLE__
    glfwWindowHint(GLFW_OPENGL_FORWARD_COMPAT, GL_TRUE);
#endif

    // Pedimos para utilizar o perfil "core", isto é, utilizaremos somente as
    // funções modernas de OpenGL.
    glfwWindowHint(GLFW_OPENGL_PROFILE, GLFW_OPENGL_CORE_PROFILE);

    // Criamos uma janela do sistema operacional, com 800 colunas e 600 linhas
    // de pixels, e com título "INF01047 ...".

    // PEGA MONITOR PRINCIPAL
    GLFWmonitor *monitor = glfwGetPrimaryMonitor();

    // DESCOBRE RESOLUCAO DA TELA
    const GLFWvidmode *mode = glfwGetVideoMode(monitor);

    // APLICA FULLSCREEN NA TELA
    GLFWwindow *window = glfwCreateWindow(mode->width, mode->height, "INF01047 - 586981 - Lucas Klein", monitor, NULL);

    // ESCONDE O CURSOR DO MOUSE E PRENDE ELE DENTRO DA JANELA DO JOGO
    glfwSetInputMode(window, GLFW_CURSOR, GLFW_CURSOR_DISABLED);

    if (!window)
    {
        glfwTerminate();
        fprintf(stderr, "ERROR: glfwCreateWindow() failed.\n");
        std::exit(EXIT_FAILURE);
    }

    // Definimos a função de callback que será chamada sempre que o usuário
    // pressionar alguma tecla do teclado ...
    glfwSetKeyCallback(window, KeyCallback);
    // ... ou clicar os botões do mouse ...
    glfwSetMouseButtonCallback(window, MouseButtonCallback);
    // ... ou movimentar o cursor do mouse em cima da janela ...
    glfwSetCursorPosCallback(window, CursorPosCallback);
    // ... ou rolar a "rodinha" do mouse.
    glfwSetScrollCallback(window, ScrollCallback);

    // Indicamos que as chamadas OpenGL deverão renderizar nesta janela
    glfwMakeContextCurrent(window);

    // Carregamento de todas funções definidas por OpenGL 3.3, utilizando a
    // biblioteca GLAD.
    gladLoadGLLoader((GLADloadproc)glfwGetProcAddress);

    // Definimos a função de callback que será chamada sempre que a janela for
    // redimensionada, por consequência alterando o tamanho do "framebuffer"
    // (região de memória onde são armazenados os pixels da imagem).
    glfwSetFramebufferSizeCallback(window, FramebufferSizeCallback);

    // Chamamos a função de callback acima uma vez antes de iniciar o loop de
    // renderização, para definir corretamente a razão de proporção da tela.
    int fbw, fbh;
    glfwGetFramebufferSize(window, &fbw, &fbh);
    FramebufferSizeCallback(window, fbw, fbh);

    // Imprimimos no terminal informações sobre a GPU do sistema
    const GLubyte *vendor = glGetString(GL_VENDOR);
    const GLubyte *renderer = glGetString(GL_RENDERER);
    const GLubyte *glversion = glGetString(GL_VERSION);
    const GLubyte *glslversion = glGetString(GL_SHADING_LANGUAGE_VERSION);

    printf("GPU: %s, %s, OpenGL %s, GLSL %s\n", vendor, renderer, glversion, glslversion);

    // Carregamos os shaders de vértices e de fragmentos que serão utilizados
    // para renderização. Veja slides 180-200 do documento Aula_03_Rendering_Pipeline_Grafico.pdf.
    //
    LoadShadersFromFiles();

    // Carregamos duas imagens para serem utilizadas como textura
    LoadTextureImage("../../data/seaside_rock_diff_1k.jpg");        // TextureImage0
    LoadTextureImage("../../data/rocky_terrain_02_diff_1k.jpg"); // TextureImage1

    // CARREGANDO TEXTURAS DO PERSONAGEM
    LoadTextureImage("../../data/BODY.png");         // TextureImage2
    LoadTextureImage("../../data/CLOTHES_MALE.png"); // TextureImage3
    LoadTextureImage("../../data/HEAD.png");         // TextureImage4
    LoadTextureImage("../../data/aerial_grass_rock_diff_1k.jpg"); // TextureImage6
    LoadTextureImage("../../data/apple_outer.png");  // TextureImage 5
 
    

    // Construímos a representação de objetos geométricos através de malhas de triângulos

    // Adiconando objeto que representa o chão da cena virtual
    ObjModel planemodel("../../data/plane.obj");
    ComputeNormals(&planemodel);
    BuildTrianglesAndAddToVirtualScene(&planemodel);

    // ADICIONANDO OBJETO DO PERSONAGEM
    ObjModel charmodel("../../data/PEAKchar.obj");
    ComputeNormals(&charmodel);
    BuildTrianglesAndAddToVirtualScene(&charmodel);

    // Adicionando objeto da mão do personagem
    ObjModel handmodel("../../data/hand1.obj");
    ComputeNormals(&handmodel);
    BuildTrianglesAndAddToVirtualScene(&handmodel);

    // Adicionando objeto da mochila (shapes: "bag", "sleepingbag", "Plane.004")
    ObjModel backpackmodel("../../data/backpack.obj");
    ComputeNormals(&backpackmodel);
    BuildTrianglesAndAddToVirtualScene(&backpackmodel);

    // Adicionando objeto da maçã
    ObjModel applemodel("../../data/apple.obj");
    ComputeNormals(&applemodel);
    BuildTrianglesAndAddToVirtualScene(&applemodel);

    // Posição inicial da mochila no chão (ajuste para ficar perto do spawn)
    mochila.colocarNoChao(glm::vec3(0.14f, 20.0f, -135.0f));

    // Construímos uma caixa (cubo) e adicionamos a mesma na cena virtual.
    BuildBoxAndAddToVirtualScene("box");

    //                            nome       meias-dimensões       raio  ruído  freq  seed
    BuildRockAndAddToVirtualScene("rock_A", {1.0f, 0.70f, 0.80f}, 0.25f, 0.05f, 2.0f, 1.0f); // bloco
    BuildRockAndAddToVirtualScene("rock_B", {1.3f, 0.45f, 0.90f}, 0.18f, 0.04f, 2.5f, 2.0f); // laje
    BuildRockAndAddToVirtualScene("rock_C", {0.6f, 1.10f, 0.70f}, 0.30f, 0.06f, 2.0f, 3.0f); // pilar
    BuildRockAndAddToVirtualScene("rock_D", {1.0f, 0.80f, 0.90f}, 0.35f, 0.14f, 3.0f, 4.0f); // bem irregular
    BuildRockAndAddToVirtualScene("rock_E", {0.9f, 0.80f, 0.90f}, 0.50f, 0.08f, 1.5f, 5.0f); // quase arredondada

        // Pirâmide irregular suavizada (base embaixo, topo afinado e arredondado)
    BuildIrregularPyramidRockAndAddToVirtualScene(
        "rock_pyramid", 2.2f, 3.6f, false, 0.22f, 0.16f, 11.0f
    );

        // Pirâmide invertida irregular suavizada (base larga em cima, ponta arredondada embaixo)
    BuildIrregularPyramidRockAndAddToVirtualScene(
        "rock_inv_pyramid", 2.2f, 3.6f, true, 0.22f, 0.16f, 27.0f
    );

    // Semiesfera irregular (base em y = 0)
    BuildHemisphereRockAndAddToVirtualScene("rock_hemisphere", 2.2f, 0.85f, 0.14f, 7.0f);

    // Elipsoide meio pontudo e suavizado (centrado em y = 0, de -radii.y até +radii.y)
    BuildPointedEllipsoidRockAndAddToVirtualScene("rock_ellipsoid", {1.2f, 2.3f, 1.0f}, 0.48f, 0.12f, 19.0f);

    // Construímos as caixas envolventes (colliders) das rochas, para serem utilizadas na detecção de colisões
    BuildRockColliders();

    // teste temporario
    for (const char *n : {"the_peakchar_body", "the_peakchar_head", "the_peakchar_hat"})
    {
        SceneObject &o = g_VirtualScene[n];
        printf("%s: x[%.2f, %.2f] y[%.2f, %.2f] z[%.2f, %.2f]\n", n,
               o.bbox_min.x, o.bbox_max.x, o.bbox_min.y, o.bbox_max.y, o.bbox_min.z, o.bbox_max.z);
    }


    if (argc > 1)
    {
        ObjModel model(argv[1]);
        BuildTrianglesAndAddToVirtualScene(&model);
    }

    // Inicializamos o código para renderização de texto.
    TextRendering_Init();

    // Inicializamos o HUD de vida/estamina (shader próprio, ver hud_vida.h).
    hudVida.init();

    // Habilitamos o Z-buffer. Veja slides 104-116 do documento Aula_09_Projecoes.pdf.
    glEnable(GL_DEPTH_TEST);

    // Habilitamos o Backface Culling. Veja slides 8-13 do documento Aula_02_Fundamentos_Matematicos.pdf, slides 23-34 do documento Aula_13_Clipping_and_Culling.pdf e slides 112-123 do documento Aula_14_Laboratorio_3_Revisao.pdf.
    glEnable(GL_CULL_FACE);
    glCullFace(GL_BACK);
    glFrontFace(GL_CCW);

    // Ficamos em um loop infinito, renderizando, até que o usuário feche a janela
    while (!glfwWindowShouldClose(window))
    {

        // CALCULA DELTA TIME
        float tempoAtual = (float)glfwGetTime();
        float deltaT = tempoAtual - tempoAnterior;
        tempoAnterior = tempoAtual;

        if (g_MsgTempo > 0.0f)
            g_MsgTempo -= deltaT;

        // Com a roda da mochila aberta o personagem fica parado
        if (!menuMochila.aberto)
            player.processaInput(window, g_CameraTheta, deltaT, vida);
        player.atualizarFisica(deltaT);

        TryMantleOnTopOfBoxes(player, 0.9f, 4.9f);

        bool naCaixa = ResolvePlayerBoxCollisions(player, 0.9f, 4.9f);
        bool naRocha = ResolvePlayerRockCollisions(player, 0.9f, 4.9f);
        naCaixa = naCaixa || naRocha;

        UpdatePlayerClimbState(player, 0.9f, 4.9f);

        if (naCaixa)
        {
            player.velocidadeY = 0.0f;
            player.impulsoX = 0.0f;
            player.impulsoZ = 0.0f;
            player.isNoChao = true;
        }
        else if (player.posY > player.alturaChao)
        {
            player.iniciarQueda(); // cai mantendo o momento quando cair da borda do bloco
        }

        // VIDA: o peso só conta enquanto a mochila está equipada.
        vida.atualizar(deltaT, mochila.estado == Backpack::Estado::Equipped ? mochila.pesoItens() : 0.0f);

        // 3. CÂMERA
        camera.atualizar(player.posX, player.posY, player.posZ, g_CameraTheta, g_CameraPhi);
        ApplyCameraCollision(camera);
        glm::mat4 view = Matrix_Camera_View(camera.position_c, camera.view_vector, camera.up_vector);
                
        // Aqui executamos as operações de renderização

        // Definimos a cor do "fundo" do framebuffer como branco.  Tal cor é
        // definida como coeficientes RGBA: Red, Green, Blue, Alpha; isto é:
        // Vermelho, Verde, Azul, Alpha (valor de transparência).
        // Conversaremos sobre sistemas de cores nas aulas de Modelos de Iluminação.
        //
        //           R     G     B     A
        glClearColor(0.9f, 0.9f, 1.0f, 1.0f);

        // "Pintamos" todos os pixels do framebuffer com a cor definida acima,
        // e também resetamos todos os pixels do Z-buffer (depth buffer).
        glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);

        // Pedimos para a GPU utilizar o programa de GPU criado acima (contendo
        // os shaders de vértice e fragmentos).
        glUseProgram(g_GpuProgramID);

        // Computamos a posição da câmera utilizando coordenadas esféricas.  As
        // variáveis g_CameraDistance, g_CameraPhi, e g_CameraTheta são
        // controladas pelo mouse do usuário. Veja as funções CursorPosCallback()
        // e ScrollCallback().
        float r = g_CameraDistance;
        float y = r * sin(g_CameraPhi);
        float z = r * cos(g_CameraPhi) * cos(g_CameraTheta);
        float x = r * cos(g_CameraPhi) * sin(g_CameraTheta);

        // Abaixo definimos as varáveis que efetivamente definem a câmera virtual.
        // Veja slides 195-227 e 229-234 do documento Aula_08_Sistemas_de_Coordenadas.pdf.
        glm::vec4 camera_position_c = glm::vec4(x, y, z, 1.0f);             // Ponto "c", centro da câmera
        glm::vec4 camera_lookat_l = glm::vec4(0.0f, 0.0f, 0.0f, 1.0f);      // Ponto "l", para onde a câmera (look-at) estará sempre olhando
        glm::vec4 camera_view_vector = camera_lookat_l - camera_position_c; // Vetor "view", sentido para onde a câmera está virada
        glm::vec4 camera_up_vector = glm::vec4(0.0f, 1.0f, 0.0f, 0.0f);     // Vetor "up" fixado para apontar para o "céu" (eito Y global)

        // Computamos a matriz "View" utilizando os parâmetros da câmera para
        // definir o sistema de coordenadas da câmera.  Veja slides 2-14, 184-190 e 236-242 do documento Aula_08_Sistemas_de_Coordenadas.pdf.
        glm::mat4 cam = Matrix_Camera_View(camera_position_c, camera_view_vector, camera_up_vector);

        // Agora computamos a matriz de Projeção.
        glm::mat4 projection;

        // Note que, no sistema de coordenadas da câmera, os planos near e far
        // estão no sentido negativo! Veja slides 176-204 do documento Aula_09_Projecoes.pdf.
        float nearplane = -0.1f;  // Posição do "near plane"
        float farplane = -500.0f; // Posição do "far plane"

        if (g_UsePerspectiveProjection)
        {
            // Projeção Perspectiva.
            // Para definição do field of view (FOV), veja slides 205-215 do documento Aula_09_Projecoes.pdf.
            float field_of_view = 3.141592 / 3.0f; // 90 graus
            projection = Matrix_Perspective(field_of_view, g_ScreenRatio, nearplane, farplane);
        }
        else
        {
            // Projeção Ortográfica.
            // Para definição dos valores l, r, b, t ("left", "right", "bottom", "top"),
            // PARA PROJEÇÃO ORTOGRÁFICA veja slides 219-224 do documento Aula_09_Projecoes.pdf.
            // Para simular um "zoom" ortográfico, computamos o valor de "t"
            // utilizando a variável g_CameraDistance.
            float t = 1.5f * g_CameraDistance / 2.5f;
            float b = -t;
            float r = t * g_ScreenRatio;
            float l = -r;
            projection = Matrix_Orthographic(l, r, b, t, nearplane, farplane);
        }

        glm::mat4 model = Matrix_Identity(); // Transformação identidade de modelagem

        // Enviamos as matrizes "view" e "projection" para a placa de vídeo
        // (GPU). Veja o arquivo "shader_vertex.glsl", onde estas são
        // efetivamente aplicadas em todos os pontos.
        glUniformMatrix4fv(g_view_uniform, 1, GL_FALSE, glm::value_ptr(view));
        glUniformMatrix4fv(g_projection_uniform, 1, GL_FALSE, glm::value_ptr(projection));

        // Desenhamos o plano do chão
        glm::mat4 modelground = Matrix_Translate(0.0f, 0.0f, 0.0f) * Matrix_Scale(
                                                                         GROUND_DEFAULT_SX,
                                                                         GROUND_DEFAULT_SY,
                                                                         GROUND_DEFAULT_SZ);
        glUniformMatrix4fv(g_model_uniform, 1, GL_FALSE, glm::value_ptr(modelground));
        glUniform1i(g_object_id_uniform, PLANE);
        DrawVirtualObject("the_plane");

        // Criamos uma nova matriz para o personagem (sem a escala gigante do chão)
        // Se o chão estiver em Y = 0.0f, você pode precisar subir o personagem um pouco no eixo Y
        // para ele não ficar enterrado pela metade (ex: Matrix_Translate(0.0f, 1.0f, 0.0f))

        const float OFFSET_MODELO = 0.0f;

        float anguloCorpo = g_CameraTheta + OFFSET_MODELO;

        // escalar não move o  corpo, fica virado para a parede
        if (player.escalando)
            anguloCorpo = atan2f(-player.paredeNX, -player.paredeNZ) + OFFSET_MODELO;

        glm::mat4 model_personagem =
            Matrix_Translate(player.posX, player.posY, player.posZ) *
            Matrix_Rotate_Y(anguloCorpo);

        glUniformMatrix4fv(g_model_uniform, 1, GL_FALSE, glm::value_ptr(model_personagem));

        if (!camera.isPrimeiraPessoa)
        {
            glUniform1i(g_object_id_uniform, CHARACTER_BODY);
            DrawVirtualObject("the_peakchar_body");

            glUniform1i(g_object_id_uniform, CHARACTER_CLOTHES);
            DrawVirtualObject("the_peakchar_clothes");

            glUniform1i(g_object_id_uniform, CHARACTER_HEAD);
            DrawVirtualObject("the_peakchar_head");

            glUniform1i(g_object_id_uniform, CHARACTER_HAT);
            DrawVirtualObject("the_peakchar_hat");

            // Item segurado na mão direita (cubo colorido provisório)
            if (const Item *it = maos.itemAtual())
                DesenharItemMao(*it, model_personagem *
                                         Matrix_Translate(MAO_3P_X, MAO_3P_Y, MAO_3P_Z) *
                                         Matrix_Scale(0.45f, 0.45f, 0.45f) *
                                         Matrix_Translate(0.0f, -0.5f, 0.0f));
        }
        else
        {
            // Mãos desenhadas "por cima" da cena, para não atravessarem paredes
            glClear(GL_DEPTH_BUFFER_BIT);

            // Referencial da câmera: +Z = para onde ela olha, +X = esquerda do jogador
            glm::mat4 base =
                Matrix_Translate(camera.position_c.x, camera.position_c.y, camera.position_c.z) *
                Matrix_Rotate_Y(g_CameraTheta) *
                Matrix_Rotate_X(-g_CameraPhi);

            // O hand1.obj está fora da origem; este vetor leva o centro dele para (0,0,0)
            glm::mat4 centraliza = Matrix_Translate(1.5f, -2.6f, 0.62f);

            // Animação de subida: mãos se alternam enquanto o jogador sobe
            float anim = 0.0f;
            if (player.escalando)
                anim = sinf((float)glfwGetTime() * 6.0f) * 0.25f;

            glUniform1i(g_object_id_uniform, HAND);

            const float ANGULO_MAO = 1.5708f; // +90°

            // Fator de escala para ajustar o tamanho das mãos (valores menores que 1.0 diminuem o tamanho)
            float escalaMao = 0.7f;

            // Mão direita
            glm::mat4 maoD = base *
                             Matrix_Translate(-0.6f, -0.5f + anim, 1.0f) *
                             Matrix_Rotate_Y(ANGULO_MAO) *
                             Matrix_Scale(escalaMao, escalaMao, escalaMao) *
                             centraliza;
            glUniformMatrix4fv(g_model_uniform, 1, GL_FALSE, glm::value_ptr(maoD));
            DrawVirtualObject("BODY.004");

            // Mão esquerda (combina o espelhamento em X com a redução de escala)
            glm::mat4 maoE = base *
                             Matrix_Translate(0.6f, -0.5f - anim, 1.0f) *
                             Matrix_Scale(-escalaMao, escalaMao, escalaMao) *
                             Matrix_Rotate_Y(ANGULO_MAO) *
                             centraliza;
            glUniformMatrix4fv(g_model_uniform, 1, GL_FALSE, glm::value_ptr(maoE));
            glFrontFace(GL_CW); // espelhar inverte a ordem dos vértices; sem isso o culling some com a mão
            DrawVirtualObject("BODY.004");
            glFrontFace(GL_CCW);

            // Item segurado na mão direita (cubo colorido provisório)
            if (const Item *it = maos.itemAtual())
                DesenharItemMao(*it, base *
                                         Matrix_Translate(-0.6f, -0.35f + anim, 1.3f) *
                                         Matrix_Rotate_Y(0.4f) *
                                         Matrix_Scale(0.35f, 0.35f, 0.35f) *
                                         Matrix_Translate(0.0f, -0.5f, 0.0f));
        }
                // Desenhamos as rochas
        const char *rocks[5] = {
            "rock_A", "rock_B", "rock_C", "rock_D", "rock_E"
        };

        glUniform1i(g_object_id_uniform, ROCK);

        glUniform1i(g_object_id_uniform, ROCK);

        for (const RockObject &r : g_Rocks)
        {
            glm::mat4 model_rock =
                Matrix_Translate(r.pos.x, r.pos.y, r.pos.z) *
                Matrix_Scale(r.scale.x, r.scale.y, r.scale.z);

            glUniformMatrix4fv(g_model_uniform, 1, GL_FALSE, glm::value_ptr(model_rock));
            DrawVirtualObject(r.mesh_name.c_str());
        }

        // Desenhamos as caixas (cubos) da cena virtual
        for (const BoxObject &b : g_Boxes)
        {
            glUniform1i(g_object_id_uniform, b.type);
            glm::mat4 model_box = Matrix_Translate(b.pos.x, b.pos.y, b.pos.z) * Matrix_Scale(b.scale.x, b.scale.y, b.scale.z);
            glUniformMatrix4fv(g_model_uniform, 1, GL_FALSE, glm::value_ptr(model_box));
            DrawVirtualObject("box");
        }

        // Desenhamos a mochila (no chão, ou nas costas se estiver equipada)
        {
            bool desenhaMochila = true;
            glm::mat4 modelMochila;
            if (mochila.estado == Backpack::Estado::Ground)
                modelMochila = mochila.modeloNoChao();
            else if (!camera.isPrimeiraPessoa)
                modelMochila = mochila.modeloEquipada(model_personagem);
            else
                desenhaMochila = false; // em primeira pessoa não aparece nas costas

            if (desenhaMochila)
            {
                glUniform1i(g_object_id_uniform, BACKPACK);
                glUniformMatrix4fv(g_model_uniform, 1, GL_FALSE, glm::value_ptr(modelMochila));
                for (const char *n : {"bag", "sleepingbag", "Plane.004"})
                    DrawVirtualObjectMaterials(n);
            }
        }

        // Desenhando a maçã
        glUniform1i(g_object_id_uniform, APPLE);
        float escalaMaca = 50.0f;
        glm::mat4 model_apple =
            Matrix_Translate(2.0f, player.alturaChao, 2.0f) *
            Matrix_Scale(escalaMaca, escalaMaca, escalaMaca);
        glUniformMatrix4fv(g_model_uniform, 1, GL_FALSE, glm::value_ptr(model_apple));
        DrawVirtualObject("apple_whole");

        // HUD da mochila
        {
            float padHud = TextRendering_LineHeight(window);
            TextRendering_PrintString(window, mochila.textoHud(), -1.0f + padHud / 10, -1.0f + 5 * padHud, 1.0f);
            if (!menuMochila.aberto && mochila.jogadorPerto(player.posX, player.posY, player.posZ))
                TextRendering_PrintString(window, "[E] Abrir mochila", -0.2f, -0.5f, 1.0f);
            if (g_MsgTempo > 0.0f)
                TextRendering_PrintString(window, g_MsgHud, -0.3f, -0.35f, 1.0f);
        }

        // Imprimimos na tela os ângulos de Euler que controlam a rotação do
        // terceiro cubo.
        TextRendering_ShowEulerAngles(window);

        // Imprimimos na informação sobre a matriz de projeção sendo utilizada.
        TextRendering_ShowProjection(window);

        // Imprimimos na tela informação sobre o número de quadros renderizados
        // por segundo (frames per second).
        TextRendering_ShowFramesPerSecond(window);

        // HUD de vida + estamina (estilo PEAK)
        hudVida.desenhar(window, vida, deltaT);

        // HUD de itens: barra de itens (mãos/mochila) + roda da mochila
        hudItens.desenhar(window, hudVida, maos, mochila, menuMochila);

        // O framebuffer onde OpenGL executa as operações de renderização não
        // é o mesmo que está sendo mostrado para o usuário, caso contrário
        // seria possível ver artefatos conhecidos como "screen tearing". A
        // chamada abaixo faz a troca dos buffers, mostrando para o usuário
        // tudo que foi renderizado pelas funções acima.
        // Veja o link: https://en.wikipedia.org/w/index.php?title=Multiple_buffering&oldid=793452829#Double_buffering_in_computer_graphics
        glfwSwapBuffers(window);

        // Verificamos com o sistema operacional se houve alguma interação do
        // usuário (teclado, mouse, ...). Caso positivo, as funções de callback
        // definidas anteriormente usando glfwSet*Callback() serão chamadas
        // pela biblioteca GLFW.
        glfwPollEvents();
    }

    // Finalizamos o uso dos recursos do sistema operacional
    glfwTerminate();

    // Fim do programa
    return 0;
}

// Função que carrega uma imagem para ser utilizada como textura
void LoadTextureImage(const char *filename)
{
    printf("Carregando imagem \"%s\"... ", filename);

    // Primeiro fazemos a leitura da imagem do disco
    stbi_set_flip_vertically_on_load(true);
    int width;
    int height;
    int channels;
    unsigned char *data = stbi_load(filename, &width, &height, &channels, 3);

    if (data == NULL)
    {
        fprintf(stderr, "ERROR: Cannot open image file \"%s\".\n", filename);
        std::exit(EXIT_FAILURE);
    }

    printf("OK (%dx%d).\n", width, height);

    // Agora criamos objetos na GPU com OpenGL para armazenar a textura
    GLuint texture_id;
    GLuint sampler_id;
    glGenTextures(1, &texture_id);
    glGenSamplers(1, &sampler_id);

    // Veja slides 95-96 do documento Aula_20_Mapeamento_de_Texturas.pdf
    glSamplerParameteri(sampler_id, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
    glSamplerParameteri(sampler_id, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);

    // Parâmetros de amostragem da textura.
    glSamplerParameteri(sampler_id, GL_TEXTURE_MIN_FILTER, GL_LINEAR_MIPMAP_LINEAR);
    glSamplerParameteri(sampler_id, GL_TEXTURE_MAG_FILTER, GL_LINEAR);

    // Agora enviamos a imagem lida do disco para a GPU
    glPixelStorei(GL_UNPACK_ALIGNMENT, 1);
    glPixelStorei(GL_UNPACK_ROW_LENGTH, 0);
    glPixelStorei(GL_UNPACK_SKIP_PIXELS, 0);
    glPixelStorei(GL_UNPACK_SKIP_ROWS, 0);

    GLuint textureunit = g_NumLoadedTextures;
    glActiveTexture(GL_TEXTURE0 + textureunit);
    glBindTexture(GL_TEXTURE_2D, texture_id);
    glTexImage2D(GL_TEXTURE_2D, 0, GL_SRGB8, width, height, 0, GL_RGB, GL_UNSIGNED_BYTE, data);
    glGenerateMipmap(GL_TEXTURE_2D);
    glBindSampler(textureunit, sampler_id);

    stbi_image_free(data);

    g_NumLoadedTextures += 1;
}

// Função que desenha um objeto armazenado em g_VirtualScene. Veja definição
// dos objetos na função BuildTrianglesAndAddToVirtualScene().
void DrawVirtualObject(const char *object_name)
{
    // "Ligamos" o VAO. Informamos que queremos utilizar os atributos de
    // vértices apontados pelo VAO criado pela função BuildTrianglesAndAddToVirtualScene(). Veja
    // comentários detalhados dentro da definição de BuildTrianglesAndAddToVirtualScene().
    glBindVertexArray(g_VirtualScene[object_name].vertex_array_object_id);

    // Setamos as variáveis "bbox_min" e "bbox_max" do fragment shader
    // com os parâmetros da axis-aligned bounding box (AABB) do modelo.
    glm::vec3 bbox_min = g_VirtualScene[object_name].bbox_min;
    glm::vec3 bbox_max = g_VirtualScene[object_name].bbox_max;
    glUniform4f(g_bbox_min_uniform, bbox_min.x, bbox_min.y, bbox_min.z, 1.0f);
    glUniform4f(g_bbox_max_uniform, bbox_max.x, bbox_max.y, bbox_max.z, 1.0f);

    // Pedimos para a GPU rasterizar os vértices dos eixos XYZ
    // apontados pelo VAO como linhas. Veja a definição de
    // g_VirtualScene[""] dentro da função BuildTrianglesAndAddToVirtualScene(), e veja
    // a documentação da função glDrawElements() em
    // http://docs.gl/gl3/glDrawElements.
    glDrawElements(
        g_VirtualScene[object_name].rendering_mode,
        g_VirtualScene[object_name].num_indices,
        GL_UNSIGNED_INT,
        (void *)(g_VirtualScene[object_name].first_index * sizeof(GLuint)));

    // "Desligamos" o VAO, evitando assim que operações posteriores venham a
    // alterar o mesmo. Isso evita bugs.
    glBindVertexArray(0);
}

// Desenha um objeto de g_VirtualScene trecho a trecho, enviando a cor Kd de
// cada material no uniform "material_kd". Usado pela mochila.
void DrawVirtualObjectMaterials(const char *object_name)
{
    SceneObject &o = g_VirtualScene[object_name];

    glBindVertexArray(o.vertex_array_object_id);

    glUniform4f(g_bbox_min_uniform, o.bbox_min.x, o.bbox_min.y, o.bbox_min.z, 1.0f);
    glUniform4f(g_bbox_max_uniform, o.bbox_max.x, o.bbox_max.y, o.bbox_max.z, 1.0f);

    for (const SubMesh &p : o.parts)
    {
        glUniform3f(g_material_kd_uniform, p.kd.x, p.kd.y, p.kd.z);
        glDrawElements(
            o.rendering_mode,
            p.num_indices,
            GL_UNSIGNED_INT,
            (void *)(p.first_index * sizeof(GLuint)));
    }

    glBindVertexArray(0);
}

// Função que carrega os shaders de vértices e de fragmentos que serão
// utilizados para renderização. Veja slides 180-200 do documento Aula_03_Rendering_Pipeline_Grafico.pdf.
//
void LoadShadersFromFiles()
{
    // Note que o caminho para os arquivos "shader_vertex.glsl" e
    // "shader_fragment.glsl" estão fixados, sendo que assumimos a existência
    // da seguinte estrutura no sistema de arquivos:
    //
    //    + FCG_Lab_01/
    //    |
    //    +--+ bin/
    //    |  |
    //    |  +--+ Release/  (ou Debug/ ou Linux/)
    //    |     |
    //    |     o-- main.exe
    //    |
    //    +--+ src/
    //       |
    //       o-- shader_vertex.glsl
    //       |
    //       o-- shader_fragment.glsl
    //
    GLuint vertex_shader_id = LoadShader_Vertex("../../src/shader_vertex.glsl");
    GLuint fragment_shader_id = LoadShader_Fragment("../../src/shader_fragment.glsl");

    // Deletamos o programa de GPU anterior, caso ele exista.
    if (g_GpuProgramID != 0)
        glDeleteProgram(g_GpuProgramID);

    // Criamos um programa de GPU utilizando os shaders carregados acima.
    g_GpuProgramID = CreateGpuProgram(vertex_shader_id, fragment_shader_id);

    // Buscamos o endereço das variáveis definidas dentro do Vertex Shader.
    // Utilizaremos estas variáveis para enviar dados para a placa de vídeo
    // (GPU)! Veja arquivo "shader_vertex.glsl" e "shader_fragment.glsl".
    g_model_uniform = glGetUniformLocation(g_GpuProgramID, "model");           // Variável da matriz "model"
    g_view_uniform = glGetUniformLocation(g_GpuProgramID, "view");             // Variável da matriz "view" em shader_vertex.glsl
    g_projection_uniform = glGetUniformLocation(g_GpuProgramID, "projection"); // Variável da matriz "projection" em shader_vertex.glsl
    g_object_id_uniform = glGetUniformLocation(g_GpuProgramID, "object_id");   // Variável "object_id" em shader_fragment.glsl
    g_bbox_min_uniform = glGetUniformLocation(g_GpuProgramID, "bbox_min");
    g_bbox_max_uniform = glGetUniformLocation(g_GpuProgramID, "bbox_max");
    g_material_kd_uniform = glGetUniformLocation(g_GpuProgramID, "material_kd");

    // Variáveis em "shader_fragment.glsl" para acesso das imagens de textura
    glUseProgram(g_GpuProgramID);
    glUniform1i(glGetUniformLocation(g_GpuProgramID, "TextureImage0"), 0);
    glUniform1i(glGetUniformLocation(g_GpuProgramID, "TextureImage1"), 1);
    glUniform1i(glGetUniformLocation(g_GpuProgramID, "TextureImage2"), 2);

    // ADICIONANDO TEXTURAS DO PERSOANGEM
    glUniform1i(glGetUniformLocation(g_GpuProgramID, "TextureImage3"), 3);
    glUniform1i(glGetUniformLocation(g_GpuProgramID, "TextureImage4"), 4);
    glUniform1i(glGetUniformLocation(g_GpuProgramID, "TextureImage5"), 5);
    glUseProgram(0);
}

// Função que pega a matriz M e guarda a mesma no topo da pilha
void PushMatrix(glm::mat4 M)
{
    g_MatrixStack.push(M);
}

// Função que remove a matriz atualmente no topo da pilha e armazena a mesma na variável M
void PopMatrix(glm::mat4 &M)
{
    if (g_MatrixStack.empty())
    {
        M = Matrix_Identity();
    }
    else
    {
        M = g_MatrixStack.top();
        g_MatrixStack.pop();
    }
}

// Função que computa as normais de um ObjModel, caso elas não tenham sido
// especificadas dentro do arquivo ".obj"
void ComputeNormals(ObjModel *model)
{
    if (!model->attrib.normals.empty())
        return;

    // Primeiro computamos as normais para todos os TRIÂNGULOS.
    // Segundo, computamos as normais dos VÉRTICES através do método proposto
    // por Gouraud, onde a normal de cada vértice vai ser a média das normais de
    // todas as faces que compartilham este vértice e que pertencem ao mesmo "smoothing group".

    // Obtemos a lista dos smoothing groups que existem no objeto
    std::set<unsigned int> sgroup_ids;
    for (size_t shape = 0; shape < model->shapes.size(); ++shape)
    {
        size_t num_triangles = model->shapes[shape].mesh.num_face_vertices.size();

        assert(model->shapes[shape].mesh.smoothing_group_ids.size() == num_triangles);

        for (size_t triangle = 0; triangle < num_triangles; ++triangle)
        {
            assert(model->shapes[shape].mesh.num_face_vertices[triangle] == 3);
            unsigned int sgroup = model->shapes[shape].mesh.smoothing_group_ids[triangle];
            assert(sgroup >= 0);
            sgroup_ids.insert(sgroup);
        }
    }

    size_t num_vertices = model->attrib.vertices.size() / 3;
    model->attrib.normals.reserve(3 * num_vertices);

    // Processamos um smoothing group por vez
    for (const unsigned int &sgroup : sgroup_ids)
    {
        std::vector<int> num_triangles_per_vertex(num_vertices, 0);
        std::vector<glm::vec4> vertex_normals(num_vertices, glm::vec4(0.0f, 0.0f, 0.0f, 0.0f));

        // Acumulamos as normais dos vértices de todos triângulos deste smoothing group
        for (size_t shape = 0; shape < model->shapes.size(); ++shape)
        {
            size_t num_triangles = model->shapes[shape].mesh.num_face_vertices.size();

            for (size_t triangle = 0; triangle < num_triangles; ++triangle)
            {
                unsigned int sgroup_tri = model->shapes[shape].mesh.smoothing_group_ids[triangle];

                if (sgroup_tri != sgroup)
                    continue;

                glm::vec4 vertices[3];
                for (size_t vertex = 0; vertex < 3; ++vertex)
                {
                    tinyobj::index_t idx = model->shapes[shape].mesh.indices[3 * triangle + vertex];
                    const float vx = model->attrib.vertices[3 * idx.vertex_index + 0];
                    const float vy = model->attrib.vertices[3 * idx.vertex_index + 1];
                    const float vz = model->attrib.vertices[3 * idx.vertex_index + 2];
                    vertices[vertex] = glm::vec4(vx, vy, vz, 1.0);
                }

                const glm::vec4 a = vertices[0];
                const glm::vec4 b = vertices[1];
                const glm::vec4 c = vertices[2];

                const glm::vec4 n = crossproduct(b - a, c - a);

                for (size_t vertex = 0; vertex < 3; ++vertex)
                {
                    tinyobj::index_t idx = model->shapes[shape].mesh.indices[3 * triangle + vertex];
                    num_triangles_per_vertex[idx.vertex_index] += 1;
                    vertex_normals[idx.vertex_index] += n;
                }
            }
        }

        // Computamos a média das normais acumuladas
        std::vector<size_t> normal_indices(num_vertices, 0);

        for (size_t vertex_index = 0; vertex_index < vertex_normals.size(); ++vertex_index)
        {
            if (num_triangles_per_vertex[vertex_index] == 0)
                continue;

            glm::vec4 n = vertex_normals[vertex_index] / (float)num_triangles_per_vertex[vertex_index];
            n /= norm(n);

            model->attrib.normals.push_back(n.x);
            model->attrib.normals.push_back(n.y);
            model->attrib.normals.push_back(n.z);

            size_t normal_index = (model->attrib.normals.size() / 3) - 1;
            normal_indices[vertex_index] = normal_index;
        }

        // Escrevemos os índices das normais para os vértices dos triângulos deste smoothing group
        for (size_t shape = 0; shape < model->shapes.size(); ++shape)
        {
            size_t num_triangles = model->shapes[shape].mesh.num_face_vertices.size();

            for (size_t triangle = 0; triangle < num_triangles; ++triangle)
            {
                unsigned int sgroup_tri = model->shapes[shape].mesh.smoothing_group_ids[triangle];

                if (sgroup_tri != sgroup)
                    continue;

                for (size_t vertex = 0; vertex < 3; ++vertex)
                {
                    tinyobj::index_t idx = model->shapes[shape].mesh.indices[3 * triangle + vertex];
                    model->shapes[shape].mesh.indices[3 * triangle + vertex].normal_index =
                        normal_indices[idx.vertex_index];
                }
            }
        }
    }
}

// Constrói triângulos para futura renderização a partir de um ObjModel.
void BuildTrianglesAndAddToVirtualScene(ObjModel *model)
{
    GLuint vertex_array_object_id;
    glGenVertexArrays(1, &vertex_array_object_id);
    glBindVertexArray(vertex_array_object_id);

    std::vector<GLuint> indices;
    std::vector<float> model_coefficients;
    std::vector<float> normal_coefficients;
    std::vector<float> texture_coefficients;

    for (size_t shape = 0; shape < model->shapes.size(); ++shape)
    {
        size_t first_index = indices.size();
        size_t num_triangles = model->shapes[shape].mesh.num_face_vertices.size();

        // Em 2026-05-18, corrigido bug encontrado pelo aluno Arthur Prediger:
        // std::numeric_limits<float>::min() retorna o menor valor positivo
        // normalizado representável, não o menor valor possível (negativo). Para
        // inicializar o limite máximo da bounding box com um valor "muito
        // pequeno", deve ser usado std::numeric_limits<float>::lowest()
        const float minval = std::numeric_limits<float>::lowest();
        const float maxval = std::numeric_limits<float>::max();

        glm::vec3 bbox_min = glm::vec3(maxval, maxval, maxval);
        glm::vec3 bbox_max = glm::vec3(minval, minval, minval);

        // Trechos do objeto agrupados por material (cor Kd do .mtl)
        std::vector<SubMesh> parts;
        int ultimoMat = -2;

        for (size_t triangle = 0; triangle < num_triangles; ++triangle)
        {
            int mid = model->shapes[shape].mesh.material_ids[triangle];
            if (mid != ultimoMat)
            {
                glm::vec3 kd(0.6f);
                if (mid >= 0 && mid < (int)model->materials.size())
                    kd = glm::vec3(model->materials[mid].diffuse[0],
                                   model->materials[mid].diffuse[1],
                                   model->materials[mid].diffuse[2]);
                parts.push_back({first_index + 3 * triangle, 0, kd});
                ultimoMat = mid;
            }
            parts.back().num_indices += 3;

            assert(model->shapes[shape].mesh.num_face_vertices[triangle] == 3);

            for (size_t vertex = 0; vertex < 3; ++vertex)
            {
                tinyobj::index_t idx = model->shapes[shape].mesh.indices[3 * triangle + vertex];

                indices.push_back(first_index + 3 * triangle + vertex);

                const float vx = model->attrib.vertices[3 * idx.vertex_index + 0];
                const float vy = model->attrib.vertices[3 * idx.vertex_index + 1];
                const float vz = model->attrib.vertices[3 * idx.vertex_index + 2];
                // printf("tri %d vert %d = (%.2f, %.2f, %.2f)\n", (int)triangle, (int)vertex, vx, vy, vz);
                model_coefficients.push_back(vx);   // X
                model_coefficients.push_back(vy);   // Y
                model_coefficients.push_back(vz);   // Z
                model_coefficients.push_back(1.0f); // W

                bbox_min.x = std::min(bbox_min.x, vx);
                bbox_min.y = std::min(bbox_min.y, vy);
                bbox_min.z = std::min(bbox_min.z, vz);
                bbox_max.x = std::max(bbox_max.x, vx);
                bbox_max.y = std::max(bbox_max.y, vy);
                bbox_max.z = std::max(bbox_max.z, vz);

                // Inspecionando o código da tinyobjloader, o aluno Bernardo
                // Sulzbach (2017/1) apontou que a maneira correta de testar se
                // existem normais e coordenadas de textura no ObjModel é
                // comparando se o índice retornado é -1. Fazemos isso abaixo.

                if (idx.normal_index != -1)
                {
                    const float nx = model->attrib.normals[3 * idx.normal_index + 0];
                    const float ny = model->attrib.normals[3 * idx.normal_index + 1];
                    const float nz = model->attrib.normals[3 * idx.normal_index + 2];
                    normal_coefficients.push_back(nx);   // X
                    normal_coefficients.push_back(ny);   // Y
                    normal_coefficients.push_back(nz);   // Z
                    normal_coefficients.push_back(0.0f); // W
                }

                if (idx.texcoord_index != -1)
                {
                    const float u = model->attrib.texcoords[2 * idx.texcoord_index + 0];
                    const float v = model->attrib.texcoords[2 * idx.texcoord_index + 1];
                    texture_coefficients.push_back(u);
                    texture_coefficients.push_back(v);
                }
            }
        }

        size_t last_index = indices.size() - 1;

        SceneObject theobject;
        theobject.name = model->shapes[shape].name;
        theobject.first_index = first_index;                  // Primeiro índice
        theobject.num_indices = last_index - first_index + 1; // Número de indices
        theobject.rendering_mode = GL_TRIANGLES;              // Índices correspondem ao tipo de rasterização GL_TRIANGLES.
        theobject.vertex_array_object_id = vertex_array_object_id;

        theobject.bbox_min = bbox_min;
        theobject.bbox_max = bbox_max;
        theobject.parts = parts;

        g_VirtualScene[model->shapes[shape].name] = theobject;
    }

    GLuint VBO_model_coefficients_id;
    glGenBuffers(1, &VBO_model_coefficients_id);
    glBindBuffer(GL_ARRAY_BUFFER, VBO_model_coefficients_id);
    glBufferData(GL_ARRAY_BUFFER, model_coefficients.size() * sizeof(float), NULL, GL_STATIC_DRAW);
    glBufferSubData(GL_ARRAY_BUFFER, 0, model_coefficients.size() * sizeof(float), model_coefficients.data());
    GLuint location = 0;            // "(location = 0)" em "shader_vertex.glsl"
    GLint number_of_dimensions = 4; // vec4 em "shader_vertex.glsl"
    glVertexAttribPointer(location, number_of_dimensions, GL_FLOAT, GL_FALSE, 0, 0);
    glEnableVertexAttribArray(location);
    glBindBuffer(GL_ARRAY_BUFFER, 0);

    if (!normal_coefficients.empty())
    {
        GLuint VBO_normal_coefficients_id;
        glGenBuffers(1, &VBO_normal_coefficients_id);
        glBindBuffer(GL_ARRAY_BUFFER, VBO_normal_coefficients_id);
        glBufferData(GL_ARRAY_BUFFER, normal_coefficients.size() * sizeof(float), NULL, GL_STATIC_DRAW);
        glBufferSubData(GL_ARRAY_BUFFER, 0, normal_coefficients.size() * sizeof(float), normal_coefficients.data());
        location = 1;             // "(location = 1)" em "shader_vertex.glsl"
        number_of_dimensions = 4; // vec4 em "shader_vertex.glsl"
        glVertexAttribPointer(location, number_of_dimensions, GL_FLOAT, GL_FALSE, 0, 0);
        glEnableVertexAttribArray(location);
        glBindBuffer(GL_ARRAY_BUFFER, 0);
    }

    if (!texture_coefficients.empty())
    {
        GLuint VBO_texture_coefficients_id;
        glGenBuffers(1, &VBO_texture_coefficients_id);
        glBindBuffer(GL_ARRAY_BUFFER, VBO_texture_coefficients_id);
        glBufferData(GL_ARRAY_BUFFER, texture_coefficients.size() * sizeof(float), NULL, GL_STATIC_DRAW);
        glBufferSubData(GL_ARRAY_BUFFER, 0, texture_coefficients.size() * sizeof(float), texture_coefficients.data());
        location = 2;             // "(location = 1)" em "shader_vertex.glsl"
        number_of_dimensions = 2; // vec2 em "shader_vertex.glsl"
        glVertexAttribPointer(location, number_of_dimensions, GL_FLOAT, GL_FALSE, 0, 0);
        glEnableVertexAttribArray(location);
        glBindBuffer(GL_ARRAY_BUFFER, 0);
    }

    GLuint indices_id;
    glGenBuffers(1, &indices_id);

    // "Ligamos" o buffer. Note que o tipo agora é GL_ELEMENT_ARRAY_BUFFER.
    glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, indices_id);
    glBufferData(GL_ELEMENT_ARRAY_BUFFER, indices.size() * sizeof(GLuint), NULL, GL_STATIC_DRAW);
    glBufferSubData(GL_ELEMENT_ARRAY_BUFFER, 0, indices.size() * sizeof(GLuint), indices.data());
    // glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, 0); // XXX Errado!
    //

    // "Desligamos" o VAO, evitando assim que operações posteriores venham a
    // alterar o mesmo. Isso evita bugs.
    glBindVertexArray(0);
}

// Função que resolve colisões entre o jogador e os objetos do tipo BoxObject
bool ResolvePlayerBoxCollisions(Player &player, float radius, float height)
{
    bool landed = false;

    for (const BoxObject &b : g_Boxes)
    {
        // calcula intervalo de posicionamento da caixa
        float minX = b.pos.x - b.scale.x / 2, maxX = b.pos.x + b.scale.x / 2;
        float minY = b.pos.y, maxY = b.pos.y + b.scale.y;
        float minZ = b.pos.z - b.scale.z / 2, maxZ = b.pos.z + b.scale.z / 2;

        // calcula intervalo de posicionamento do player
        float pMinY = player.posY, pMaxY = player.posY + height;

        // se o player tiver acima ou embaixo da caixa , desconsidera a colisão para essa caixa
        if (pMaxY <= minY || pMinY >= maxY)
            continue;

        // se o player estiver fora do raio da caixa, desconsidera a colisão para essa caixa
        float cx = std::min(std::max(player.posX, minX), maxX);
        float cz = std::min(std::max(player.posZ, minZ), maxZ);
        float dx = player.posX - cx;
        float dz = player.posZ - cz;
        float dist = std::sqrt(dx * dx + dz * dz);

        if (dist >= radius)
            continue;

        // calcula o vetor normal e a profundidade de penetração
        float nx, nz, penH;
        if (dist > 1e-5f)
        {
            nx = dx / dist;
            nz = dz / dist;
            penH = radius - dist;
        }
        else
        {
            float dl = player.posX - minX, dr = maxX - player.posX;
            float db = player.posZ - minZ, df = maxZ - player.posZ;
            float m = std::min(std::min(dl, dr), std::min(db, df));
            nx = 0.0f;
            nz = 0.0f;
            if (m == dl)
                nx = -1.0f;
            else if (m == dr)
                nx = 1.0f;
            else if (m == db)
                nz = -1.0f;
            else
                nz = 1.0f;
            penH = radius + m;
        }

        float toDown = pMaxY - minY, toUp = maxY - pMinY;
        float penY = std::min(toDown, toUp);

        if (penY <= penH)
        {
            if (toUp < toDown)
            {
                player.posY = maxY;
                landed = true;
            }
            else
            {
                player.posY = minY - height;
                player.velocidadeY = 0.0f;
            }
        }
        else
        {
            player.posX += nx * penH;
            player.posZ += nz * penH;
        }
    }
    return landed;
}

// Função que verifica se o jogador está em contato com uma caixa, para fins de escalada
static bool ClimbContactWithBox(const BoxObject &b, const Player &p,
                                float radius, float height, float reach,
                                ClimbContact &out)
{
    float minX = b.pos.x - b.scale.x / 2, maxX = b.pos.x + b.scale.x / 2;
    float minY = b.pos.y, maxY = b.pos.y + b.scale.y;
    float minZ = b.pos.z - b.scale.z / 2, maxZ = b.pos.z + b.scale.z / 2;

    if (p.posY + height <= minY || p.posY >= maxY)
        return false;

    float cx = std::min(std::max(p.posX, minX), maxX);
    float cz = std::min(std::max(p.posZ, minZ), maxZ);

    float dx = p.posX - cx;
    float dz = p.posZ - cz;
    float dist = std::sqrt(dx * dx + dz * dz);

    float nx, nz;
    if (dist > 1e-5f)
    {
        nx = dx / dist;
        nz = dz / dist;
    }
    else
    {
        float dl = p.posX - minX, dr = maxX - p.posX;
        float db = p.posZ - minZ, df = maxZ - p.posZ;
        float m = std::min(std::min(dl, dr), std::min(db, df));

        nx = 0.0f;
        nz = 0.0f;
        if (m == dl)
        {
            nx = -1.0f;
            cx = minX;
        }
        else if (m == dr)
        {
            nx = 1.0f;
            cx = maxX;
        }
        else if (m == db)
        {
            nz = -1.0f;
            cz = minZ;
        }
        else
        {
            nz = 1.0f;
            cz = maxZ;
        }
        dist = -m;
    }

    if (dist > radius + reach)
        return false;

    out.hit = true;
    out.point = glm::vec3(cx, p.posY, cz);
    out.normal = glm::vec3(nx, 0.0f, nz);
    out.distance = dist;
    return true;
}
// Transforma os triângulos de cada rocha para coordenadas de mundo (pos + escala)
void BuildRockColliders()
{
    for (RockObject &r : g_Rocks)
    {
        const SceneObject &o = g_VirtualScene[r.mesh_name];
        r.tris.clear();
        r.bmin = glm::vec3(1e9f);
        r.bmax = glm::vec3(-1e9f);

        for (size_t i = 0; i + 2 < o.tris.size(); i += 3)
        {
            Tri t;
            t.a = r.pos + o.tris[i]     * r.scale;
            t.b = r.pos + o.tris[i + 1] * r.scale;
            t.c = r.pos + o.tris[i + 2] * r.scale;
            r.tris.push_back(t);

            glm::vec3 vs[3] = {t.a, t.b, t.c};
            for (int k = 0; k < 3; ++k)
            {
                r.bmin = glm::min(r.bmin, vs[k]);
                r.bmax = glm::max(r.bmax, vs[k]);
            }
        }
        printf("Colisor %s: %d triangulos\n", r.mesh_name.c_str(), (int)r.tris.size());
    }
}

// Ponto do triângulo mais próximo de p
static glm::vec3 ClosestPointOnTriangle(const glm::vec3 &p, const Tri &t)
{
    glm::vec3 ab = t.b - t.a, ac = t.c - t.a, ap = p - t.a;
    float d1 = glm::dot(ab, ap), d2 = glm::dot(ac, ap);
    if (d1 <= 0.0f && d2 <= 0.0f) return t.a;

    glm::vec3 bp = p - t.b;
    float d3 = glm::dot(ab, bp), d4 = glm::dot(ac, bp);
    if (d3 >= 0.0f && d4 <= d3) return t.b;

    float vc = d1 * d4 - d3 * d2;
    if (vc <= 0.0f && d1 >= 0.0f && d3 <= 0.0f)
        return t.a + ab * (d1 / (d1 - d3));

    glm::vec3 cp = p - t.c;
    float d5 = glm::dot(ab, cp), d6 = glm::dot(ac, cp);
    if (d6 >= 0.0f && d5 <= d6) return t.c;

    float vb = d5 * d2 - d1 * d6;
    if (vb <= 0.0f && d2 >= 0.0f && d6 <= 0.0f)
        return t.a + ac * (d2 / (d2 - d6));

    float va = d3 * d6 - d5 * d4;
    if (va <= 0.0f && (d4 - d3) >= 0.0f && (d5 - d6) >= 0.0f)
        return t.b + (t.c - t.b) * ((d4 - d3) / ((d4 - d3) + (d5 - d6)));

    float denom = 1.0f / (va + vb + vc);
    return t.a + ab * (vb * denom) + ac * (vc * denom);
}

// Teste rápido: o jogador está perto da caixa envolvente da rocha?
static bool PlayerNearRock(const Player &p, const RockObject &r, float radius, float height, float margin)
{
    return !(p.posX + radius + margin < r.bmin.x || p.posX - radius - margin > r.bmax.x ||
             p.posY + height + margin < r.bmin.y || p.posY - margin > r.bmax.y ||
             p.posZ + radius + margin < r.bmin.z || p.posZ - radius - margin > r.bmax.z);
}

// Empurra o jogador para fora das rochas. Retorna true se ele está apoiado em cima de alguma.
bool ResolvePlayerRockCollisions(Player &p, float radius, float height)
{
    bool landed = false;
    const float offs[3] = {radius, height * 0.5f, height - radius}; // pés, meio, cabeça

    for (int iter = 0; iter < 2; ++iter)
        for (const RockObject &r : g_Rocks)
        {
            if (!PlayerNearRock(p, r, radius, height, 0.0f))
                continue;

            for (int k = 0; k < 3; ++k)
                for (const Tri &t : r.tris)
                {
                    glm::vec3 c(p.posX, p.posY + offs[k], p.posZ);
                    glm::vec3 d = c - ClosestPointOnTriangle(c, t);
                    float dist2 = glm::dot(d, d);
                    if (dist2 >= radius * radius || dist2 < 1e-10f)
                        continue;

                    float dist = std::sqrt(dist2);
                    glm::vec3 n = d / dist;
                    float pen = radius - dist;

                    if (n.y > 0.7f)         // chão / topo da rocha
                    {
                        p.posY += pen / n.y;
                        landed = true;
                    }
                    else if (n.y < -0.7f)   // teto
                    {
                        p.posY -= pen / (-n.y);
                        if (p.velocidadeY > 0.0f) p.velocidadeY = 0.0f;
                    }
                    else                    // parede
                    {
                        float hl2 = n.x * n.x + n.z * n.z;
                        p.posX += n.x * pen / hl2;
                        p.posZ += n.z * pen / hl2;
                    }
                }
        }
    return landed;
}

// Contato de escalada com as rochas: só superfícies íngremes (paredes)
static bool FindRockClimbContact(const Player &p, float radius, float height, ClimbContact &out)
{
    const float R = radius + CLIMB_REACH;
    const float offs[3] = {radius, height * 0.5f, height - radius};
    float best = std::numeric_limits<float>::max();
    out = ClimbContact();

    for (const RockObject &r : g_Rocks)
    {
        if (!PlayerNearRock(p, r, radius, height, CLIMB_REACH))
            continue;

        for (int k = 0; k < 3; ++k)
            for (const Tri &t : r.tris)
            {
                glm::vec3 c(p.posX, p.posY + offs[k], p.posZ);
                glm::vec3 q = ClosestPointOnTriangle(c, t);
                glm::vec3 d = c - q;
                float dist2 = glm::dot(d, d);
                if (dist2 > R * R || dist2 < 1e-10f)
                    continue;

                float dist = std::sqrt(dist2);
                glm::vec3 n = d / dist;
                if (std::fabs(n.y) > 0.7f)      // chão ou teto: não dá para se agarrar
                    continue;

                float hl = std::sqrt(n.x * n.x + n.z * n.z);
                if (dist < best && hl > 1e-5f)
                {
                    best = dist;
                    out.hit = true;
                    out.point = glm::vec3(q.x, p.posY, q.z);
                    out.normal = glm::vec3(n.x / hl, 0.0f, n.z / hl);
                    out.distance = dist;
                }
            }
    }
    return out.hit;
}

static bool FindClimbSurface(const Player &player, float radius, float height, ClimbContact &best)
{
    const float reach = CLIMB_REACH;
    best = ClimbContact();
    float bestDist = std::numeric_limits<float>::max();

    for (const BoxObject &b : g_Boxes)
    {
        ClimbContact c;
        if (ClimbContactWithBox(b, player, radius, height, reach, c) && c.distance < bestDist)
        {
            best = c;
            bestDist = c.distance;
        }
    }

    ClimbContact rc;
    if (FindRockClimbContact(player, radius, height, rc) && rc.distance < bestDist)
    {
        best = rc;
        bestDist = rc.distance;
    }

    return best.hit;
}

void UpdatePlayerClimbState(Player &player, float radius, float height)
{
    ClimbContact contact;
    bool found = FindClimbSurface(player, radius, height, contact);

    player.tocandoParede = found;
    if (!found)
        return;

    player.paredeNX = contact.normal.x;
    player.paredeNZ = contact.normal.z;

    if (player.escalando)
    {
        player.posX = contact.point.x + contact.normal.x * radius;
        player.posZ = contact.point.z + contact.normal.z * radius;
    }
}

// Função que tenta colocar o jogador no topo de uma caixa, caso ele esteja escalando essa caixa.
// True se jogador foi colocado no topo , false caso contrário
bool TryMantleOnTopOfBoxes(Player &player, float radius, float height)
{
    if (!player.escalando)
        return false;

    const float mantleMargin = 0.3f;

    for (const BoxObject &b : g_Boxes)
    {
        ClimbContact contact;
        if (!ClimbContactWithBox(b, player, radius, height, CLIMB_REACH, contact))
            continue;

        float minX = b.pos.x - b.scale.x / 2, maxX = b.pos.x + b.scale.x / 2;
        float minZ = b.pos.z - b.scale.z / 2, maxZ = b.pos.z + b.scale.z / 2;
        float top = b.pos.y + b.scale.y;

        if (player.posY >= top - mantleMargin)
        {
            player.posX = std::min(std::max(player.posX, minX + radius), maxX - radius);
            player.posZ = std::min(std::max(player.posZ, minZ + radius), maxZ - radius);
            player.posY = top;
            player.velocidadeY = 0.0f;
            player.escalando = false;
            player.isNoChao = true;
            return true;
        }
    }
    return false;
}
//Constrói semiesfera irregular (rocha) e adiciona ao g_VirtualScene. A base da semiesfera é plana, e o topo é arredondado. O parâmetro "height_scale" controla a altura da semiesfera, e o parâmetro "noise_amp" controla a irregularidade da superfície.
void BuildHemisphereRockAndAddToVirtualScene(
    const char *name,
    float radius,
    float height_scale,
    float noise_amp,
    float seed,
    int rings,
    int sides)
{
    if (rings < 3) rings = 3;
    if (sides < 6) sides = 6;
    const float PI = 3.14159265358979323846f;

    // Grade de (rings + 1) anéis: r = 0 é a base (y = 0), r = rings é o topo
    std::vector<std::vector<glm::vec3>> grid(rings + 1, std::vector<glm::vec3>(sides));

    for (int r = 0; r <= rings; ++r)
    {
        float t = (float)r / (float)rings; // 0 (base) -> 1 (polo superior)
        float phi = t * (PI * 0.5f);       // 0 -> pi/2

        // Perfil da semiesfera (último anel fecha próximo ao polo com pequena calota suavizada)
        float ring_r = (r == rings) ? (radius * 0.08f) : (radius * cosf(phi));
        float base_y = radius * height_scale * sinf(phi);

        for (int s = 0; s < sides; ++s)
        {
            float theta = (2.0f * PI * s) / (float)sides;

            // Ruído 3D suave para deixar a superfície rochosa e não lisa
            float n1 = sinf(theta * 3.0f + phi * 2.5f + seed * 1.7f);
            float n2 = cosf(theta * 5.0f - phi * 3.0f + seed * 2.3f);
            float n3 = sinf(theta * 2.0f + phi * 4.0f - seed * 1.1f);
            float disp = 1.0f + noise_amp * (0.50f * n1 + 0.30f * n2 + 0.20f * n3);

            float rr = ring_r * disp;
            float x = rr * cosf(theta);
            float z = rr * sinf(theta);

            // Base fica em y = 0 para apoiar bem no chão; o resto recebe relevo vertical
            float y = (r == 0) ? 0.0f : (base_y * (1.0f + noise_amp * 0.35f * n2));

            grid[r][s] = glm::vec3(x, y, z);
        }
    }

    // Centros das tampas (base plana e topo abaulado)
    glm::vec3 bottom_center(0.0f);
    glm::vec3 top_center(0.0f);
    for (int s = 0; s < sides; ++s)
    {
        bottom_center += grid[0][s];
        top_center    += grid[rings][s];
    }
    bottom_center /= (float)sides;
    top_center    /= (float)sides;
    top_center.y  += radius * height_scale * 0.03f;

    std::vector<glm::vec3> positions;
    std::vector<glm::vec2> texcoords;
    std::vector<GLuint> indices;

    auto add_outward_tri = [&](glm::vec3 a, glm::vec3 b, glm::vec3 c,
                               glm::vec2 uva, glm::vec2 uvb, glm::vec2 uvc,
                               glm::vec3 expected_out_dir)
    {
        glm::vec3 n = glm::cross(b - a, c - a);
        if (glm::dot(n, expected_out_dir) < 0.0f)
        {
            std::swap(b, c);
            std::swap(uvb, uvc);
        }
        GLuint idx = (GLuint)positions.size();
        positions.push_back(a); texcoords.push_back(uva);
        positions.push_back(b); texcoords.push_back(uvb);
        positions.push_back(c); texcoords.push_back(uvc);
        indices.push_back(idx);
        indices.push_back(idx + 1);
        indices.push_back(idx + 2);
    };

    // Paredes da cúpula
    for (int r = 0; r < rings; ++r)
    {
        float v0 = (float)r / rings;
        float v1 = (float)(r + 1) / rings;

        for (int s = 0; s < sides; ++s)
        {
            int next = (s + 1) % sides;
            float u0 = (float)s / sides;
            float u1 = (float)(s + 1) / sides;

            glm::vec3 p00 = grid[r][s];
            glm::vec3 p10 = grid[r][next];
            glm::vec3 p11 = grid[r + 1][next];
            glm::vec3 p01 = grid[r + 1][s];

            glm::vec3 mid = (p00 + p10 + p11 + p01) * 0.25f;
            glm::vec3 outward(mid.x, mid.y + 0.1f, mid.z);

            add_outward_tri(p00, p10, p11, {u0, v0}, {u1, v0}, {u1, v1}, outward);
            add_outward_tri(p00, p11, p01, {u0, v0}, {u1, v1}, {u0, v1}, outward);
        }
    }

    // Tampa inferior (-Y)
    for (int s = 0; s < sides; ++s)
    {
        int next = (s + 1) % sides;
        add_outward_tri(bottom_center, grid[0][s], grid[0][next],
                        {0.5f, 0.5f}, {0.0f, 0.0f}, {1.0f, 0.0f},
                        glm::vec3(0.0f, -1.0f, 0.0f));
    }

    // Calota superior (+Y)
    for (int s = 0; s < sides; ++s)
    {
        int next = (s + 1) % sides;
        add_outward_tri(top_center, grid[rings][s], grid[rings][next],
                        {0.5f, 0.5f}, {0.0f, 1.0f}, {1.0f, 1.0f},
                        glm::vec3(0.0f, 1.0f, 0.0f));
    }

    // Monta buffers e adiciona em g_VirtualScene
    std::vector<GLfloat> model_coefficients, normal_coefficients, texture_coefficients;
    glm::vec3 bbox_min( std::numeric_limits<float>::infinity());
    glm::vec3 bbox_max(-std::numeric_limits<float>::infinity());

    for (size_t i = 0; i < positions.size(); i += 3)
    {
        glm::vec3 a = positions[i], b = positions[i + 1], c = positions[i + 2];
        glm::vec3 n = glm::normalize(glm::cross(b - a, c - a));
        for (int k = 0; k < 3; ++k)
        {
            glm::vec3 p = positions[i + k];
            glm::vec2 uv = texcoords[i + k];
            bbox_min = glm::min(bbox_min, p);
            bbox_max = glm::max(bbox_max, p);
            model_coefficients.insert(model_coefficients.end(), {p.x, p.y, p.z, 1.0f});
            normal_coefficients.insert(normal_coefficients.end(), {n.x, n.y, n.z, 0.0f});
            texture_coefficients.insert(texture_coefficients.end(), {uv.x, uv.y});
        }
    }

    GLuint VAO, VBO_pos, VBO_norm, VBO_uv, EBO;
    glGenVertexArrays(1, &VAO);
    glBindVertexArray(VAO);

    glGenBuffers(1, &VBO_pos);
    glBindBuffer(GL_ARRAY_BUFFER, VBO_pos);
    glBufferData(GL_ARRAY_BUFFER, model_coefficients.size() * sizeof(GLfloat), model_coefficients.data(), GL_STATIC_DRAW);
    glVertexAttribPointer(0, 4, GL_FLOAT, GL_FALSE, 0, (void *)0);
    glEnableVertexAttribArray(0);

    glGenBuffers(1, &VBO_norm);
    glBindBuffer(GL_ARRAY_BUFFER, VBO_norm);
    glBufferData(GL_ARRAY_BUFFER, normal_coefficients.size() * sizeof(GLfloat), normal_coefficients.data(), GL_STATIC_DRAW);
    glVertexAttribPointer(1, 4, GL_FLOAT, GL_FALSE, 0, (void *)0);
    glEnableVertexAttribArray(1);

    glGenBuffers(1, &VBO_uv);
    glBindBuffer(GL_ARRAY_BUFFER, VBO_uv);
    glBufferData(GL_ARRAY_BUFFER, texture_coefficients.size() * sizeof(GLfloat), texture_coefficients.data(), GL_STATIC_DRAW);
    glVertexAttribPointer(2, 2, GL_FLOAT, GL_FALSE, 0, (void *)0);
    glEnableVertexAttribArray(2);

    glGenBuffers(1, &EBO);
    glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, EBO);
    glBufferData(GL_ELEMENT_ARRAY_BUFFER, indices.size() * sizeof(GLuint), indices.data(), GL_STATIC_DRAW);

    glBindVertexArray(0);

    SceneObject obj;
    obj.name = name;
    obj.first_index = 0;
    obj.num_indices = indices.size();
    obj.rendering_mode = GL_TRIANGLES;
    obj.vertex_array_object_id = VAO;
    obj.bbox_min = bbox_min;
    obj.bbox_max = bbox_max;
    obj.tris = positions;
    g_VirtualScene[name] = obj;

}

//Constrói elipsoide meio pontudo e suavizado (parece uma pedra) e adiciona ao g_VirtualScene. O parâmetro "sharpness" controla o quão pontudo o elipsoide será, e o parâmetro "noise_amp" controla a irregularidade da superfície.
void BuildPointedEllipsoidRockAndAddToVirtualScene(
    const char *name,
    glm::vec3 radii,   // ex.: {1.2f, 2.4f, 1.0f} -> alongado em Y
    float sharpness,   // 0.0 = elipsoide normal, 0.45 = pontas afinadas suavemente
    float noise_amp,
    float seed,
    int rings,
    int sides)
{
    if (rings < 4) rings = 4;
    if (sides < 6) sides = 6;
    const float PI = 3.14159265358979323846f;

    // Anéis internos de r = 1 até r = rings - 1 (os polos são fechados suavemente depois)
    int inner_rings = rings - 1;
    std::vector<std::vector<glm::vec3>> grid(inner_rings, std::vector<glm::vec3>(sides));

    for (int r = 0; r < inner_rings; ++r)
    {
        // t vai de -0.92 (polo inferior) até +0.92 (polo superior)
        float frac = (float)(r + 1) / (float)rings; // (0, 1)
        float t = -1.0f + 2.0f * frac;               // (-1, +1)

        // Perfil elipsoidal: cos(asin(t)) = sqrt(1 - t^2)
        float base_profile = sqrtf(std::max(0.0f, 1.0f - t * t));

        // Afina progressivamente perto das pontas (|t| -> 1) sem criar quina seca
        float pinch = 1.0f - sharpness * powf(fabsf(t), 1.6f);
        float profile = base_profile * std::max(0.15f, pinch);

        // Leve curvatura assimétrica no eixo para parecer pedra natural
        float bend_x = noise_amp * 0.5f * sinf(t * 2.2f + seed);
        float bend_z = noise_amp * 0.5f * cosf(t * 1.9f - seed);

        for (int s = 0; s < sides; ++s)
        {
            float theta = (2.0f * PI * s) / (float)sides;

            float n1 = sinf(theta * 3.0f + t * 3.0f + seed * 1.5f);
            float n2 = cosf(theta * 4.0f - t * 2.5f + seed * 2.7f);
            float disp = 1.0f + noise_amp * (0.6f * n1 + 0.4f * n2) * base_profile;

            float x = radii.x * profile * cosf(theta) * disp + bend_x;
            float z = radii.z * profile * sinf(theta) * disp + bend_z;
            float y = radii.y * t + noise_amp * 0.25f * n2 * base_profile;

            grid[r][s] = glm::vec3(x, y, z);
        }
    }

    // Polos suavizados (não são agulhas; acompanham a curvatura e o bend)
    glm::vec3 bottom_pole(
        noise_amp * 0.5f * sinf(-2.2f + seed),
        -radii.y * (1.0f + sharpness * 0.12f),
        noise_amp * 0.5f * cosf(-1.9f - seed)
    );
    glm::vec3 top_pole(
        noise_amp * 0.5f * sinf(2.2f + seed),
        radii.y * (1.0f + sharpness * 0.12f),
        noise_amp * 0.5f * cosf(1.9f - seed)
    );

    std::vector<glm::vec3> positions;
    std::vector<glm::vec2> texcoords;
    std::vector<GLuint> indices;

    auto add_outward_tri = [&](glm::vec3 a, glm::vec3 b, glm::vec3 c,
                               glm::vec2 uva, glm::vec2 uvb, glm::vec2 uvc,
                               glm::vec3 expected_out_dir)
    {
        glm::vec3 n = glm::cross(b - a, c - a);
        if (glm::dot(n, expected_out_dir) < 0.0f)
        {
            std::swap(b, c);
            std::swap(uvb, uvc);
        }
        GLuint idx = (GLuint)positions.size();
        positions.push_back(a); texcoords.push_back(uva);
        positions.push_back(b); texcoords.push_back(uvb);
        positions.push_back(c); texcoords.push_back(uvc);
        indices.push_back(idx);
        indices.push_back(idx + 1);
        indices.push_back(idx + 2);
    };

    // Faixas centrais do elipsoide
    for (int r = 0; r < inner_rings - 1; ++r)
    {
        float v0 = (float)(r + 1) / rings;
        float v1 = (float)(r + 2) / rings;

        for (int s = 0; s < sides; ++s)
        {
            int next = (s + 1) % sides;
            float u0 = (float)s / sides;
            float u1 = (float)(s + 1) / sides;

            glm::vec3 p00 = grid[r][s];
            glm::vec3 p10 = grid[r][next];
            glm::vec3 p11 = grid[r + 1][next];
            glm::vec3 p01 = grid[r + 1][s];

            glm::vec3 mid = (p00 + p10 + p11 + p01) * 0.25f;

            add_outward_tri(p00, p10, p11, {u0, v0}, {u1, v0}, {u1, v1}, mid);
            add_outward_tri(p00, p11, p01, {u0, v0}, {u1, v1}, {u0, v1}, mid);
        }
    }

    // Calota da ponta inferior
    for (int s = 0; s < sides; ++s)
    {
        int next = (s + 1) % sides;
        glm::vec3 mid = (bottom_pole + grid[0][s] + grid[0][next]) / 3.0f;
        add_outward_tri(bottom_pole, grid[0][s], grid[0][next],
                        {0.5f, 0.0f}, {(float)s / sides, 1.0f / rings}, {(float)(s + 1) / sides, 1.0f / rings},
                        mid);
    }

    // Calota da ponta superior
    int last = inner_rings - 1;
    for (int s = 0; s < sides; ++s)
    {
        int next = (s + 1) % sides;
        glm::vec3 mid = (top_pole + grid[last][s] + grid[last][next]) / 3.0f;
        add_outward_tri(top_pole, grid[last][s], grid[last][next],
                        {0.5f, 1.0f}, {(float)s / sides, 1.0f - 1.0f / rings}, {(float)(s + 1) / sides, 1.0f - 1.0f / rings},
                        mid);
    }

    // Monta buffers e adiciona em g_VirtualScene
    std::vector<GLfloat> model_coefficients, normal_coefficients, texture_coefficients;
    glm::vec3 bbox_min( std::numeric_limits<float>::infinity());
    glm::vec3 bbox_max(-std::numeric_limits<float>::infinity());

    for (size_t i = 0; i < positions.size(); i += 3)
    {
        glm::vec3 a = positions[i], b = positions[i + 1], c = positions[i + 2];
        glm::vec3 n = glm::normalize(glm::cross(b - a, c - a));
        for (int k = 0; k < 3; ++k)
        {
            glm::vec3 p = positions[i + k];
            glm::vec2 uv = texcoords[i + k];
            bbox_min = glm::min(bbox_min, p);
            bbox_max = glm::max(bbox_max, p);
            model_coefficients.insert(model_coefficients.end(), {p.x, p.y, p.z, 1.0f});
            normal_coefficients.insert(normal_coefficients.end(), {n.x, n.y, n.z, 0.0f});
            texture_coefficients.insert(texture_coefficients.end(), {uv.x, uv.y});
        }
    }

    GLuint VAO, VBO_pos, VBO_norm, VBO_uv, EBO;
    glGenVertexArrays(1, &VAO);
    glBindVertexArray(VAO);

    glGenBuffers(1, &VBO_pos);
    glBindBuffer(GL_ARRAY_BUFFER, VBO_pos);
    glBufferData(GL_ARRAY_BUFFER, model_coefficients.size() * sizeof(GLfloat), model_coefficients.data(), GL_STATIC_DRAW);
    glVertexAttribPointer(0, 4, GL_FLOAT, GL_FALSE, 0, (void *)0);
    glEnableVertexAttribArray(0);

    glGenBuffers(1, &VBO_norm);
    glBindBuffer(GL_ARRAY_BUFFER, VBO_norm);
    glBufferData(GL_ARRAY_BUFFER, normal_coefficients.size() * sizeof(GLfloat), normal_coefficients.data(), GL_STATIC_DRAW);
    glVertexAttribPointer(1, 4, GL_FLOAT, GL_FALSE, 0, (void *)0);
    glEnableVertexAttribArray(1);

    glGenBuffers(1, &VBO_uv);
    glBindBuffer(GL_ARRAY_BUFFER, VBO_uv);
    glBufferData(GL_ARRAY_BUFFER, texture_coefficients.size() * sizeof(GLfloat), texture_coefficients.data(), GL_STATIC_DRAW);
    glVertexAttribPointer(2, 2, GL_FLOAT, GL_FALSE, 0, (void *)0);
    glEnableVertexAttribArray(2);

    glGenBuffers(1, &EBO);
    glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, EBO);
    glBufferData(GL_ELEMENT_ARRAY_BUFFER, indices.size() * sizeof(GLuint), indices.data(), GL_STATIC_DRAW);

    glBindVertexArray(0);

    SceneObject obj;
    obj.name = name;
    obj.first_index = 0;
    obj.num_indices = indices.size();
    obj.rendering_mode = GL_TRIANGLES;
    obj.vertex_array_object_id = VAO;
    obj.bbox_min = bbox_min;
    obj.bbox_max = bbox_max;
    obj.tris = positions;
    g_VirtualScene[name] = obj;
}

// Gera uma pirâmide irregular com pontas e arestas suavizadas e adiciona em g_VirtualScene.
void BuildIrregularPyramidRockAndAddToVirtualScene(
    const char *name,
    float base_radius,
    float height,
    bool invertida,
    float noise_amp ,
    float tip_roundness ,
    float seed ,
    int sides ) // 6 a 8 lados dá um visual ótimo de pedra irregular
{
    if (sides < 4) sides = 4;
    const float PI = 3.14159265358979323846f;

    // 3 camadas simples: 0 = base de baixo, 1 = meio (suaviza o corpo), 2 = topo
    // Cada camada tem (altura_relativa, raio_relativo)
    float t_y[3] = {0.0f, 0.55f, 1.0f};
    float t_r[3];

    if (!invertida)
    {
        t_r[0] = 1.0f;                                  // base larga
        t_r[1] = 0.58f;                                 // meio
        t_r[2] = tip_roundness;                         // ponta suavizada (chanfrada)
    }
    else
    {
        t_r[0] = tip_roundness;                         // ponta suavizada embaixo
        t_r[1] = 0.58f;                                 // meio
        t_r[2] = 1.0f;                                  // base larga em cima
    }

    // Deslocamento sutil da ponta para não ficar simétrica
    glm::vec2 tip_shift(
        noise_amp * 0.8f * sinf(seed * 1.7f),
        noise_amp * 0.8f * cosf(seed * 2.3f)
    );

    glm::vec3 ring[3][16]; // suporta até 16 lados
    if (sides > 16) sides = 16;

    for (int layer = 0; layer < 3; ++layer)
    {
        float y = t_y[layer] * height;
        float shift_factor = invertida ? (1.0f - t_y[layer]) : t_y[layer];

        for (int i = 0; i < sides; ++i)
        {
            float ang = (2.0f * PI * i) / (float)sides;

            // Irregularidade simples por vértice
            float irreg = 1.0f
                + 0.20f * sinf(2.0f * ang + seed + layer * 0.9f)
                + 0.12f * cosf(3.0f * ang - seed * 1.5f);

            float r = base_radius * t_r[layer] * irreg;

            float x = r * cosf(ang) + tip_shift.x * shift_factor;
            float z = r * sinf(ang) + tip_shift.y * shift_factor;
            float dy = noise_amp * 0.25f * sinf(ang * 2.0f + seed + layer);

            // Não deixa a base afundar abaixo de y = 0
            float final_y = (layer == 0) ? 0.0f : (y + dy);

            ring[layer][i] = glm::vec3(x, final_y, z);
        }
    }

    // Centros das tampas com leve abaulamento para suavizar a ponta
    glm::vec3 bottom_center(0.0f);
    glm::vec3 top_center(0.0f);
    for (int i = 0; i < sides; ++i)
    {
        bottom_center += ring[0][i];
        top_center    += ring[2][i];
    }
    bottom_center /= (float)sides;
    top_center    /= (float)sides;

    if (!invertida)
        top_center.y += height * 0.06f;    // leve domo na ponta superior
    else
        bottom_center.y -= height * 0.04f; // leve domo na ponta inferior

    std::vector<glm::vec3> positions;
    std::vector<glm::vec2> texcoords;
    std::vector<GLuint> indices;

    // Adiciona triângulo garantindo que a normal aponte para fora (dir_esperada)
    auto add_outward_tri = [&](glm::vec3 a, glm::vec3 b, glm::vec3 c,
                               glm::vec2 uva, glm::vec2 uvb, glm::vec2 uvc,
                               glm::vec3 expected_out_dir)
    {
        glm::vec3 n = glm::cross(b - a, c - a);
        if (glm::dot(n, expected_out_dir) < 0.0f)
        {
            std::swap(b, c);
            std::swap(uvb, uvc);
        }
        GLuint idx = (GLuint)positions.size();
        positions.push_back(a); texcoords.push_back(uva);
        positions.push_back(b); texcoords.push_back(uvb);
        positions.push_back(c); texcoords.push_back(uvc);
        indices.push_back(idx);
        indices.push_back(idx + 1);
        indices.push_back(idx + 2);
    };

    // 1. Laterais (2 faixas: base->meio e meio->topo)
    for (int layer = 0; layer < 2; ++layer)
    {
        float v0 = layer * 0.5f;
        float v1 = (layer + 1) * 0.5f;

        for (int i = 0; i < sides; ++i)
        {
            int next = (i + 1) % sides;
            float u0 = (float)i / sides;
            float u1 = (float)(i + 1) / sides;

            glm::vec3 p00 = ring[layer][i];
            glm::vec3 p10 = ring[layer][next];
            glm::vec3 p11 = ring[layer + 1][next];
            glm::vec3 p01 = ring[layer + 1][i];

            glm::vec3 mid = (p00 + p10 + p11 + p01) * 0.25f;
            glm::vec3 outward(mid.x, 0.0f, mid.z);

            add_outward_tri(p00, p10, p11, {u0, v0}, {u1, v0}, {u1, v1}, outward);
            add_outward_tri(p00, p11, p01, {u0, v0}, {u1, v1}, {u0, v1}, outward);
        }
    }

    // 2. Tampa inferior (aponta para -Y)
    for (int i = 0; i < sides; ++i)
    {
        int next = (i + 1) % sides;
        add_outward_tri(
            bottom_center, ring[0][i], ring[0][next],
            {0.5f, 0.5f}, {0.0f, 0.0f}, {1.0f, 0.0f},
            glm::vec3(0.0f, -1.0f, 0.0f)
        );
    }

    // 3. Tampa superior (aponta para +Y)
    for (int i = 0; i < sides; ++i)
    {
        int next = (i + 1) % sides;
        add_outward_tri(
            top_center, ring[2][i], ring[2][next],
            {0.5f, 0.5f}, {0.0f, 1.0f}, {1.0f, 1.0f},
            glm::vec3(0.0f, 1.0f, 0.0f)
        );
    }

    // Normais por triângulo (visual facetado de rocha, sem risco de normal zerada)
    std::vector<GLfloat> model_coefficients;
    std::vector<GLfloat> normal_coefficients;
    std::vector<GLfloat> texture_coefficients;

    glm::vec3 bbox_min( std::numeric_limits<float>::infinity());
    glm::vec3 bbox_max(-std::numeric_limits<float>::infinity());

    for (size_t i = 0; i < positions.size(); i += 3)
    {
        glm::vec3 a = positions[i];
        glm::vec3 b = positions[i + 1];
        glm::vec3 c = positions[i + 2];
        glm::vec3 n = glm::normalize(glm::cross(b - a, c - a));

        for (int k = 0; k < 3; ++k)
        {
            glm::vec3 p = positions[i + k];
            glm::vec2 uv = texcoords[i + k];

            bbox_min = glm::min(bbox_min, p);
            bbox_max = glm::max(bbox_max, p);

            model_coefficients.insert(model_coefficients.end(), {p.x, p.y, p.z, 1.0f});
            normal_coefficients.insert(normal_coefficients.end(), {n.x, n.y, n.z, 0.0f});
            texture_coefficients.insert(texture_coefficients.end(), {uv.x, uv.y});
        }
    }

    GLuint VAO, VBO_pos, VBO_norm, VBO_uv, EBO;
    glGenVertexArrays(1, &VAO);
    glBindVertexArray(VAO);

    glGenBuffers(1, &VBO_pos);
    glBindBuffer(GL_ARRAY_BUFFER, VBO_pos);
    glBufferData(GL_ARRAY_BUFFER, model_coefficients.size() * sizeof(GLfloat), model_coefficients.data(), GL_STATIC_DRAW);
    glVertexAttribPointer(0, 4, GL_FLOAT, GL_FALSE, 0, (void *)0);
    glEnableVertexAttribArray(0);

    glGenBuffers(1, &VBO_norm);
    glBindBuffer(GL_ARRAY_BUFFER, VBO_norm);
    glBufferData(GL_ARRAY_BUFFER, normal_coefficients.size() * sizeof(GLfloat), normal_coefficients.data(), GL_STATIC_DRAW);
    glVertexAttribPointer(1, 4, GL_FLOAT, GL_FALSE, 0, (void *)0);
    glEnableVertexAttribArray(1);

    glGenBuffers(1, &VBO_uv);
    glBindBuffer(GL_ARRAY_BUFFER, VBO_uv);
    glBufferData(GL_ARRAY_BUFFER, texture_coefficients.size() * sizeof(GLfloat), texture_coefficients.data(), GL_STATIC_DRAW);
    glVertexAttribPointer(2, 2, GL_FLOAT, GL_FALSE, 0, (void *)0);
    glEnableVertexAttribArray(2);

    glGenBuffers(1, &EBO);
    glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, EBO);
    glBufferData(GL_ELEMENT_ARRAY_BUFFER, indices.size() * sizeof(GLuint), indices.data(), GL_STATIC_DRAW);

    glBindVertexArray(0);

    SceneObject obj;
    obj.name = name;
    obj.first_index = 0;
    obj.num_indices = indices.size();
    obj.rendering_mode = GL_TRIANGLES;
    obj.vertex_array_object_id = VAO;
    obj.bbox_min = bbox_min;
    obj.bbox_max = bbox_max;

    obj.tris = positions;
    g_VirtualScene[name] = obj;
}

// Constrói um cubo (caixa) e adiciona o mesmo na cena virtual
void BuildBoxAndAddToVirtualScene(const char *name)
{
    std::vector<GLuint> indices;
    std::vector<float> pos, nor, uv;

    // Adiciona uma face (2 triângulos). Os 4 cantos devem estar em ordem
    // anti-horária vista de FORA, por causa do GL_CULL_FACE / GL_CCW.
    auto addFace = [&](glm::vec3 a, glm::vec3 b, glm::vec3 c, glm::vec3 d, glm::vec3 n)
    {
        glm::vec3 corners[4] = {a, b, c, d};
        float us[4] = {0.0f, 1.0f, 1.0f, 0.0f};
        float vs[4] = {0.0f, 0.0f, 1.0f, 1.0f};
        int order[6] = {0, 1, 2, 0, 2, 3};

        for (int k = 0; k < 6; ++k)
        {
            int i = order[k];
            indices.push_back((GLuint)indices.size());
            pos.insert(pos.end(), {corners[i].x, corners[i].y, corners[i].z, 1.0f});
            nor.insert(nor.end(), {n.x, n.y, n.z, 0.0f});
            uv.insert(uv.end(), {us[i], vs[i]});
        }
    };

    const float h = 0.5f;
    // Frente (+Z)
    addFace({-h, 0, h}, {h, 0, h}, {h, 1, h}, {-h, 1, h}, {0, 0, 1});
    // Trás (-Z)
    addFace({h, 0, -h}, {-h, 0, -h}, {-h, 1, -h}, {h, 1, -h}, {0, 0, -1});
    // Direita (+X)
    addFace({h, 0, h}, {h, 0, -h}, {h, 1, -h}, {h, 1, h}, {1, 0, 0});
    // Esquerda (-X)
    addFace({-h, 0, -h}, {-h, 0, h}, {-h, 1, h}, {-h, 1, -h}, {-1, 0, 0});
    // Topo (+Y)
    addFace({-h, 1, h}, {h, 1, h}, {h, 1, -h}, {-h, 1, -h}, {0, 1, 0});
    // Base (-Y)
    addFace({-h, 0, -h}, {h, 0, -h}, {h, 0, h}, {-h, 0, h}, {0, -1, 0});

    GLuint vao;
    glGenVertexArrays(1, &vao);
    glBindVertexArray(vao);

    auto upload = [](const std::vector<float> &data, GLuint location, GLint dims)
    {
        GLuint vbo;
        glGenBuffers(1, &vbo);
        glBindBuffer(GL_ARRAY_BUFFER, vbo);
        glBufferData(GL_ARRAY_BUFFER, data.size() * sizeof(float), data.data(), GL_STATIC_DRAW);
        glVertexAttribPointer(location, dims, GL_FLOAT, GL_FALSE, 0, 0);
        glEnableVertexAttribArray(location);
        glBindBuffer(GL_ARRAY_BUFFER, 0);
    };
    upload(pos, 0, 4);
    upload(nor, 1, 4);
    upload(uv, 2, 2);

    GLuint ebo;
    glGenBuffers(1, &ebo);
    glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, ebo);
    glBufferData(GL_ELEMENT_ARRAY_BUFFER, indices.size() * sizeof(GLuint), indices.data(), GL_STATIC_DRAW);
    glBindVertexArray(0);

    SceneObject obj;
    obj.name = name;
    obj.first_index = 0;
    obj.num_indices = indices.size();
    obj.rendering_mode = GL_TRIANGLES;
    obj.vertex_array_object_id = vao;
    obj.bbox_min = glm::vec3(-h, 0.0f, -h);
    obj.bbox_max = glm::vec3(h, 1.0f, h);
    g_VirtualScene[name] = obj;
}


// Carrega um Vertex Shader de um arquivo GLSL. Veja definição de LoadShader() abaixo.
GLuint LoadShader_Vertex(const char *filename)
{
    // Criamos um identificador (ID) para este shader, informando que o mesmo
    // será aplicado nos vértices.
    GLuint vertex_shader_id = glCreateShader(GL_VERTEX_SHADER);

    // Carregamos e compilamos o shader
    LoadShader(filename, vertex_shader_id);

    // Retorna o ID gerado acima
    return vertex_shader_id;
}

// Carrega um Fragment Shader de um arquivo GLSL . Veja definição de LoadShader() abaixo.
GLuint LoadShader_Fragment(const char *filename)
{
    // Criamos um identificador (ID) para este shader, informando que o mesmo
    // será aplicado nos fragmentos.
    GLuint fragment_shader_id = glCreateShader(GL_FRAGMENT_SHADER);

    // Carregamos e compilamos o shader
    LoadShader(filename, fragment_shader_id);

    // Retorna o ID gerado acima
    return fragment_shader_id;
}

// Rocha = caixa de meias-dimensões "half", com cantos/arestas arredondados (raio r)
// e ruído de amplitude "amp". Os vértices são soldados entre as faces, então as
// normais ficam suaves também nas arestas.
void BuildRockAndAddToVirtualScene(const char *name, glm::vec3 half, float r,
                                   float amp, float freq, float seed, int N)
{
    std::vector<int> ids((N + 1) * (N + 1) * (N + 1), -1);
    std::vector<glm::vec3> P;
    std::vector<GLuint> indices;
    glm::vec3 inner = half - glm::vec3(r);

    auto noise = [&](glm::vec3 q)
    {
        q = q * freq + glm::vec3(seed, seed * 1.7f, seed * 2.3f);
        return 0.5f * std::sin(q.x + std::sin(q.z * 1.3f)) * std::sin(q.y * 1.1f + std::sin(q.x * 0.9f))
             + 0.3f * std::sin(q.z * 2.3f + q.x * 1.7f) * std::sin(q.y * 2.9f - q.z * 1.9f)
             + 0.2f * std::sin(q.x * 4.7f + q.y * 3.1f) * std::sin(q.z * 5.3f);
    };

    auto getVertex = [&](const int c[3]) -> GLuint
    {
        int key = (c[0] * (N + 1) + c[1]) * (N + 1) + c[2];
        if (ids[key] >= 0)
            return (GLuint)ids[key];

        glm::vec3 Q = glm::vec3((float)c[0], (float)c[1], (float)c[2]) / (float)N * 2.0f - glm::vec3(1.0f);
        Q *= half;
        glm::vec3 p = glm::clamp(Q, -inner, inner); // ponto mais próximo do "núcleo" da caixa
        glm::vec3 n = glm::normalize(Q - p);        // direção radial do arredondamento
        glm::vec3 pos = p + n * r;
        pos += n * amp * noise(pos);

        P.push_back(pos);
        ids[key] = (int)P.size() - 1;
        return (GLuint)ids[key];
    };

    // 6 faces do cubo subdividido (eixo a, lado 0 ou N)
    for (int a = 0; a < 3; ++a)
        for (int s = 0; s <= N; s += N)
            for (int i = 0; i < N; ++i)
                for (int j = 0; j < N; ++j)
                {
                    GLuint v[4];
                    int du[4] = {0, 1, 1, 0}, dv[4] = {0, 0, 1, 1};
                    for (int k = 0; k < 4; ++k)
                    {
                        int c[3];
                        c[a] = s;
                        c[(a + 1) % 3] = i + du[k];
                        c[(a + 2) % 3] = j + dv[k];
                        v[k] = getVertex(c);
                    }
                    if (s == N) indices.insert(indices.end(), {v[0], v[1], v[2],  v[0], v[2], v[3]});
                    else        indices.insert(indices.end(), {v[0], v[2], v[1],  v[0], v[3], v[2]});
                }

    // Normais suaves: soma das normais das faces em cada vértice
    std::vector<glm::vec3> Nr(P.size(), glm::vec3(0.0f));
    for (size_t t = 0; t < indices.size(); t += 3)
    {
        glm::vec3 fn = glm::cross(P[indices[t + 1]] - P[indices[t]], P[indices[t + 2]] - P[indices[t]]);
        for (int k = 0; k < 3; ++k) Nr[indices[t + k]] += fn;
    }

    std::vector<float> pos, nor, uv;
    glm::vec3 bmin(1e9f), bmax(-1e9f);
    for (size_t i = 0; i < P.size(); ++i)
    {
        glm::vec3 n = glm::normalize(Nr[i]);
        pos.insert(pos.end(), {P[i].x, P[i].y, P[i].z, 1.0f});
        nor.insert(nor.end(), {n.x, n.y, n.z, 0.0f});
        uv.insert(uv.end(), {(P[i].x + P[i].z) * 0.5f, P[i].y * 0.5f});
        bmin = glm::min(bmin, P[i]);
        bmax = glm::max(bmax, P[i]);
    }

    GLuint vao;
    glGenVertexArrays(1, &vao);
    glBindVertexArray(vao);
    auto upload = [](const std::vector<float> &data, GLuint location, GLint dims)
    {
        GLuint vbo;
        glGenBuffers(1, &vbo);
        glBindBuffer(GL_ARRAY_BUFFER, vbo);
        glBufferData(GL_ARRAY_BUFFER, data.size() * sizeof(float), data.data(), GL_STATIC_DRAW);
        glVertexAttribPointer(location, dims, GL_FLOAT, GL_FALSE, 0, 0);
        glEnableVertexAttribArray(location);
        glBindBuffer(GL_ARRAY_BUFFER, 0);
    };
    upload(pos, 0, 4);
    upload(nor, 1, 4);
    upload(uv, 2, 2);

    GLuint ebo;
    glGenBuffers(1, &ebo);
    glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, ebo);
    glBufferData(GL_ELEMENT_ARRAY_BUFFER, indices.size() * sizeof(GLuint), indices.data(), GL_STATIC_DRAW);
    glBindVertexArray(0);

    SceneObject obj;
    obj.name = name;
    obj.first_index = 0;
    obj.num_indices = indices.size();
    obj.rendering_mode = GL_TRIANGLES;
    obj.vertex_array_object_id = vao;
    obj.bbox_min = bmin;
    obj.bbox_max = bmax;
    for (GLuint i : indices) obj.tris.push_back(P[i]);
    g_VirtualScene[name] = obj;
}
// Função auxilar, utilizada pelas duas funções acima. Carrega código de GPU de
// um arquivo GLSL e faz sua compilação.
void LoadShader(const char *filename, GLuint shader_id)
{
    // Lemos o arquivo de texto indicado pela variável "filename"
    // e colocamos seu conteúdo em memória, apontado pela variável
    // "shader_string".
    std::ifstream file;
    try
    {
        file.exceptions(std::ifstream::failbit);
        file.open(filename);
    }
    catch (std::exception &e)
    {
        fprintf(stderr, "ERROR: Cannot open file \"%s\".\n", filename);
        std::exit(EXIT_FAILURE);
    }
    std::stringstream shader;
    shader << file.rdbuf();
    std::string str = shader.str();
    const GLchar *shader_string = str.c_str();
    const GLint shader_string_length = static_cast<GLint>(str.length());

    // Define o código do shader GLSL, contido na string "shader_string"
    glShaderSource(shader_id, 1, &shader_string, &shader_string_length);

    // Compila o código do shader GLSL (em tempo de execução)
    glCompileShader(shader_id);

    // Verificamos se ocorreu algum erro ou "warning" durante a compilação
    GLint compiled_ok;
    glGetShaderiv(shader_id, GL_COMPILE_STATUS, &compiled_ok);

    GLint log_length = 0;
    glGetShaderiv(shader_id, GL_INFO_LOG_LENGTH, &log_length);

    // Alocamos memória para guardar o log de compilação.
    // A chamada "new" em C++ é equivalente ao "malloc()" do C.
    GLchar *log = new GLchar[log_length];
    glGetShaderInfoLog(shader_id, log_length, &log_length, log);

    // Imprime no terminal qualquer erro ou "warning" de compilação
    if (log_length != 0)
    {
        std::string output;

        if (!compiled_ok)
        {
            output += "ERROR: OpenGL compilation of \"";
            output += filename;
            output += "\" failed.\n";
            output += "== Start of compilation log\n";
            output += log;
            output += "== End of compilation log\n";
        }
        else
        {
            output += "WARNING: OpenGL compilation of \"";
            output += filename;
            output += "\".\n";
            output += "== Start of compilation log\n";
            output += log;
            output += "== End of compilation log\n";
        }

        fprintf(stderr, "%s", output.c_str());
    }

    // A chamada "delete" em C++ é equivalente ao "free()" do C
    delete[] log;
}

// Esta função cria um programa de GPU, o qual contém obrigatoriamente um
// Vertex Shader e um Fragment Shader.
GLuint CreateGpuProgram(GLuint vertex_shader_id, GLuint fragment_shader_id)
{
    // Criamos um identificador (ID) para este programa de GPU
    GLuint program_id = glCreateProgram();

    // Definição dos dois shaders GLSL que devem ser executados pelo programa
    glAttachShader(program_id, vertex_shader_id);
    glAttachShader(program_id, fragment_shader_id);

    // Linkagem dos shaders acima ao programa
    glLinkProgram(program_id);

    // Verificamos se ocorreu algum erro durante a linkagem
    GLint linked_ok = GL_FALSE;
    glGetProgramiv(program_id, GL_LINK_STATUS, &linked_ok);

    // Imprime no terminal qualquer erro de linkagem
    if (linked_ok == GL_FALSE)
    {
        GLint log_length = 0;
        glGetProgramiv(program_id, GL_INFO_LOG_LENGTH, &log_length);

        // Alocamos memória para guardar o log de compilação.
        // A chamada "new" em C++ é equivalente ao "malloc()" do C.
        GLchar *log = new GLchar[log_length];

        glGetProgramInfoLog(program_id, log_length, &log_length, log);

        std::string output;

        output += "ERROR: OpenGL linking of program failed.\n";
        output += "== Start of link log\n";
        output += log;
        output += "\n== End of link log\n";

        // A chamada "delete" em C++ é equivalente ao "free()" do C
        delete[] log;

        fprintf(stderr, "%s", output.c_str());
    }

    // Os "Shader Objects" podem ser marcados para deleção após serem linkados
    glDeleteShader(vertex_shader_id);
    glDeleteShader(fragment_shader_id);

    // Retornamos o ID gerado acima
    return program_id;
}

// Definição da função que será chamada sempre que a janela do sistema
// operacional for redimensionada, por consequência alterando o tamanho do
// "framebuffer" (região de memória onde são armazenados os pixels da imagem).
void FramebufferSizeCallback(GLFWwindow *window, int width, int height)
{
    // Indicamos que queremos renderizar em toda região do framebuffer. A
    // função "glViewport" define o mapeamento das "normalized device
    // coordinates" (NDC) para "pixel coordinates".  Essa é a operação de
    // "Screen Mapping" ou "Viewport Mapping" vista em aula ({+ViewportMapping2+}).
    glViewport(0, 0, width, height);

    // Atualizamos também a razão que define a proporção da janela (largura /
    // altura), a qual será utilizada na definição das matrizes de projeção,
    // tal que não ocorra distorções durante o processo de "Screen Mapping"
    // acima, quando NDC é mapeado para coordenadas de pixels. Veja slides 205-215 do documento Aula_09_Projecoes.pdf.
    //
    // O cast para float é necessário pois números inteiros são arredondados ao
    // serem divididos!
    g_ScreenRatio = (float)width / height;
}

// Variáveis globais que armazenam a última posição do cursor do mouse, para
// que possamos calcular quanto que o mouse se movimentou entre dois instantes
// de tempo. Utilizadas no callback CursorPosCallback() abaixo.
double g_LastCursorPosX, g_LastCursorPosY;

// Função callback chamada sempre que o usuário aperta algum dos botões do mouse
void MouseButtonCallback(GLFWwindow *window, int button, int action, int mods)
{
    // Roda da mochila aberta: clique esquerdo confirma o slot escolhido
    if (menuMochila.aberto && button == GLFW_MOUSE_BUTTON_LEFT && action == GLFW_PRESS)
    {
        MenuMochila_Confirmar();
        return;
    }

    if (button == GLFW_MOUSE_BUTTON_LEFT && action == GLFW_PRESS)
    {
        // Se o usuário pressionou o botão esquerdo do mouse, guardamos a
        // posição atual do cursor nas variáveis g_LastCursorPosX e
        // g_LastCursorPosY.  Também, setamos a variável
        // g_LeftMouseButtonPressed como true, para saber que o usuário está
        // com o botão esquerdo pressionado.
        glfwGetCursorPos(window, &g_LastCursorPosX, &g_LastCursorPosY);
        g_LeftMouseButtonPressed = true;
    }
    if (button == GLFW_MOUSE_BUTTON_LEFT && action == GLFW_RELEASE)
    {
        // Quando o usuário soltar o botão esquerdo do mouse, atualizamos a
        // variável abaixo para false.
        g_LeftMouseButtonPressed = false;
    }
    if (button == GLFW_MOUSE_BUTTON_RIGHT && action == GLFW_PRESS)
    {
        // Se o usuário pressionou o botão esquerdo do mouse, guardamos a
        // posição atual do cursor nas variáveis g_LastCursorPosX e
        // g_LastCursorPosY.  Também, setamos a variável
        // g_RightMouseButtonPressed como true, para saber que o usuário está
        // com o botão esquerdo pressionado.
        glfwGetCursorPos(window, &g_LastCursorPosX, &g_LastCursorPosY);
        g_RightMouseButtonPressed = true;
    }
    if (button == GLFW_MOUSE_BUTTON_RIGHT && action == GLFW_RELEASE)
    {
        // Quando o usuário soltar o botão esquerdo do mouse, atualizamos a
        // variável abaixo para false.
        g_RightMouseButtonPressed = false;
    }
    if (button == GLFW_MOUSE_BUTTON_MIDDLE && action == GLFW_PRESS)
    {
        // Se o usuário pressionou o botão esquerdo do mouse, guardamos a
        // posição atual do cursor nas variáveis g_LastCursorPosX e
        // g_LastCursorPosY.  Também, setamos a variável
        // g_MiddleMouseButtonPressed como true, para saber que o usuário está
        // com o botão esquerdo pressionado.
        glfwGetCursorPos(window, &g_LastCursorPosX, &g_LastCursorPosY);
        g_MiddleMouseButtonPressed = true;
    }
    if (button == GLFW_MOUSE_BUTTON_MIDDLE && action == GLFW_RELEASE)
    {
        // Quando o usuário soltar o botão esquerdo do mouse, atualizamos a
        // variável abaixo para false.
        g_MiddleMouseButtonPressed = false;
    }
}

// Função callback chamada sempre que o usuário movimentar o cursor do mouse em
// cima da janela OpenGL.
void CursorPosCallback(GLFWwindow *window, double xpos, double ypos)
{
    // Abaixo executamos o seguinte: caso o botão esquerdo do mouse esteja
    // pressionado, computamos quanto que o mouse se movimento desde o último
    // instante de tempo, e usamos esta movimentação para atualizar os
    // parâmetros que definem a posição da câmera dentro da cena virtual.
    // Assim, temos que o usuário consegue controlar a câmera.

    static bool first = true;
    static double lastX = 0.0, lastY = 0.0;
    if (first)
    {
        lastX = xpos;
        lastY = ypos;
        first = false;
    }

    float dx = xpos - lastX;
    float dy = ypos - lastY;
    lastX = xpos;
    lastY = ypos;

    // Roda da mochila aberta: o mouse move o cursor da roda, não a câmera
    if (menuMochila.aberto)
    {
        menuMochila.mover(dx, dy);
        return;
    }

    g_CameraTheta -= MOUSE_SENS * dx;
    g_CameraPhi -= MOUSE_SENS * dy;

    float phimax = 3.141592f / 2 - 0.01f;
    if (g_CameraPhi > phimax)
        g_CameraPhi = phimax;
    if (g_CameraPhi < -phimax)
        g_CameraPhi = -phimax;

    if (g_RightMouseButtonPressed)
    {
        // Deslocamento do cursor do mouse em x e y de coordenadas de tela!
        float dx = xpos - g_LastCursorPosX;
        float dy = ypos - g_LastCursorPosY;

        // Atualizamos parâmetros da antebraço com os deslocamentos
        g_ForearmAngleZ -= 0.01f * dx;
        g_ForearmAngleX += 0.01f * dy;

        // Atualizamos as variáveis globais para armazenar a posição atual do
        // cursor como sendo a última posição conhecida do cursor.
        g_LastCursorPosX = xpos;
        g_LastCursorPosY = ypos;
    }

    if (g_MiddleMouseButtonPressed)
    {
        // Deslocamento do cursor do mouse em x e y de coordenadas de tela!
        float dx = xpos - g_LastCursorPosX;
        float dy = ypos - g_LastCursorPosY;

        // Atualizamos parâmetros da antebraço com os deslocamentos
        g_TorsoPositionX += 0.01f * dx;
        g_TorsoPositionY -= 0.01f * dy;

        // Atualizamos as variáveis globais para armazenar a posição atual do
        // cursor como sendo a última posição conhecida do cursor.
        g_LastCursorPosX = xpos;
        g_LastCursorPosY = ypos;
    }
}

// Função callback chamada sempre que o usuário movimenta a "rodinha" do mouse.
void ScrollCallback(GLFWwindow *window, double xoffset, double yoffset)
{
    // Atualizamos a distância da câmera para a origem utilizando a
    // movimentação da "rodinha", simulando um ZOOM.
    g_CameraDistance -= 0.1f * yoffset;

    // Uma câmera look-at nunca pode estar exatamente "em cima" do ponto para
    // onde ela está olhando, pois isto gera problemas de divisão por zero na
    // definição do sistema de coordenadas da câmera. Isto é, a variável abaixo
    // nunca pode ser zero. Versões anteriores deste código possuíam este bug,
    // o qual foi detectado pelo aluno Vinicius Fraga (2017/2).
    const float verysmallnumber = std::numeric_limits<float>::epsilon();
    if (g_CameraDistance < verysmallnumber)
        g_CameraDistance = verysmallnumber;
}

void Correcao_KeyCallback(int key, int action, int mod);

void MostrarMensagem(const std::string &msg)
{
    g_MsgHud = msg;
    g_MsgTempo = 2.5f;
}

// Desenha um cubo colorido no lugar do modelo do item (provisório).
// Usa o mesmo caminho de render da mochila (cor via material_kd).
void DesenharItemMao(const Item &item, const glm::mat4 &modelo)
{
    glm::vec3 c = corItem(item);
    glUniform1i(g_object_id_uniform, BACKPACK);
    glUniform3f(g_material_kd_uniform, c.x, c.y, c.z);
    glUniformMatrix4fv(g_model_uniform, 1, GL_FALSE, glm::value_ptr(modelo));
    DrawVirtualObject("box");
}

// Clique/Confirmação na roda da mochila:
//  - slot vazio  -> guarda o item que está na mão
//  - slot cheio  -> pega o item para uma mão livre
//  - "Vestir"    -> coloca a mochila nas costas
void MenuMochila_Confirmar()
{
    int sel = menuMochila.selecionado;
    if (sel < 0)
        return;

    if (sel == MenuMochila::kVestir)
    {
        if (menuMochila.podeVestir && mochila.equipar())
        {
            menuMochila.fechar();
            MostrarMensagem("Mochila equipada");
        }
        return;
    }

    if (sel >= mochila.availableSlots)
        return;

    if (mochila.itens[sel].vazio())
    {
        if (maos.selecionado < 0 || maos.slots[maos.selecionado].vazio())
        {
            MostrarMensagem("Segure um item (tecla 1/2) para guardar");
            return;
        }
        Item it;
        maos.remover(maos.selecionado, &it);
        mochila.colocarNoSlot(sel, it);
        MostrarMensagem("Guardou: " + it.nome);
    }
    else
    {
        int destino = maos.slotLivre();
        if (destino < 0)
        {
            MostrarMensagem("Maos cheias");
            return;
        }
        Item it;
        mochila.removerItem(sel, &it);
        maos.slots[destino] = it;
        maos.selecionado = destino;
        MostrarMensagem("Pegou: " + it.nome);
    }
}

// Definição da função que será chamada sempre que o usuário pressionar alguma
// tecla do teclado. Veja http://www.glfw.org/docs/latest/input_guide.html#input_key
void KeyCallback(GLFWwindow *window, int key, int scancode, int action, int mod)
{
    // =======================
    // Não modifique esta chamada! Ela é utilizada para correção automatizada dos
    // laboratórios. Deve ser sempre o primeiro comando desta função KeyCallback().
    Correcao_KeyCallback(key, action, mod);
    // =======================

    // Se o usuário pressionar a tecla ESC, fechamos a janela.
    if (key == GLFW_KEY_ESCAPE && action == GLFW_PRESS)
        glfwSetWindowShouldClose(window, GL_TRUE);

    // O código abaixo implementa a seguinte lógica:
    //   Se apertar tecla X       então g_AngleX += delta;
    //   Se apertar tecla shift+X então g_AngleX -= delta;
    //   Se apertar tecla Y       então g_AngleY += delta;
    //   Se apertar tecla shift+Y então g_AngleY -= delta;
    //   Se apertar tecla Z       então g_AngleZ += delta;
    //   Se apertar tecla shift+Z então g_AngleZ -= delta;

    float delta = 3.141592 / 16; // 22.5 graus, em radianos.

    if (key == GLFW_KEY_X && action == GLFW_PRESS)
    {
        g_AngleX += (mod & GLFW_MOD_SHIFT) ? -delta : delta;
    }

    if (key == GLFW_KEY_Y && action == GLFW_PRESS)
    {
        g_AngleY += (mod & GLFW_MOD_SHIFT) ? -delta : delta;
    }
    if (key == GLFW_KEY_Z && action == GLFW_PRESS)
    {
        g_AngleZ += (mod & GLFW_MOD_SHIFT) ? -delta : delta;
    }

    // Se o usuário apertar a tecla espaço, resetamos os ângulos de Euler para zero.
    if (key == GLFW_KEY_SPACE && action == GLFW_PRESS)
    {
        g_AngleX = 0.0f;
        g_AngleY = 0.0f;
        g_AngleZ = 0.0f;
        g_ForearmAngleX = 0.0f;
        g_ForearmAngleZ = 0.0f;
        g_TorsoPositionX = 0.0f;
        g_TorsoPositionY = 0.0f;
    }

    // Se o usuário apertar a tecla P, utilizamos projeção perspectiva.
    if (key == GLFW_KEY_P && action == GLFW_PRESS)
    {
        g_UsePerspectiveProjection = true;
    }

    // Se o usuário apertar a tecla O, utilizamos projeção ortográfica.
    if (key == GLFW_KEY_O && action == GLFW_PRESS)
    {
        g_UsePerspectiveProjection = false;
    }

    // Se o usuário apertar a tecla H, fazemos um "toggle" do texto informativo mostrado na tela.
    if (key == GLFW_KEY_H && action == GLFW_PRESS)
    {
        g_ShowInfoText = !g_ShowInfoText;
    }

    // Se o usuário apertar a tecla R, recarregamos os shaders dos arquivos "shader_fragment.glsl" e "shader_vertex.glsl".
    if (key == GLFW_KEY_R && action == GLFW_PRESS)
    {
        LoadShadersFromFiles();
        fprintf(stdout, "Shaders recarregados!\n");
        fflush(stdout);
    }

    if (key == GLFW_KEY_C && action == GLFW_PRESS)
    {
        camera.isPrimeiraPessoa = !camera.isPrimeiraPessoa; // Inverte o estado
    }

    // E: abre/fecha a roda da mochila que está no chão (se estiver perto)
    if (key == GLFW_KEY_E && action == GLFW_PRESS)
    {
        if (menuMochila.aberto)
            menuMochila.fechar();
        else if (mochila.jogadorPerto(player.posX, player.posY, player.posZ) &&
                 player.isNoChao && !player.escalando)
            menuMochila.abrir(true, mochila.availableSlots);
    }

    // G: solta a mochila à frente do jogador
    if (key == GLFW_KEY_G && action == GLFW_PRESS && !menuMochila.aberto)
    {
        mochila.soltar(player.posX, player.alturaChao, player.posZ, g_CameraTheta);
    }

    // 1, 2: segura o item do slot de mão (apertar de novo guarda a mão)
    for (int i = 0; i < HandItens::N; ++i)
        if (key == GLFW_KEY_1 + i && action == GLFW_PRESS)
            maos.alternar(i);

    // Tecla logo após as mãos (3): abre/fecha a roda da mochila vestida
    if (key == GLFW_KEY_1 + HandItens::N && action == GLFW_PRESS)
    {
        if (menuMochila.aberto)
            menuMochila.fechar();
        else if (mochila.estado == Backpack::Estado::Equipped && player.isNoChao && !player.escalando)
            menuMochila.abrir(false, mochila.availableSlots);
    }

    // T: TESTE - cria um item de teste numa mão livre (não há itens no mundo ainda)
    if (key == GLFW_KEY_T && action == GLFW_PRESS)
    {
        static const Item testes[] = {
            {1, "Maca", 0.5f}, {2, "Graveto", 0.3f}, {3, "Barra", 0.2f}, {4, "Pedra", 3.0f}, {5, "Kit", 1.0f}};
        static int prox = 0;
        if (maos.adicionar(testes[prox % 5]))
            ++prox;
        else
            MostrarMensagem("Maos cheias");
    }

    // K / L / N: TESTE - toma 10 de dano / cura 10 de dano / come (-10 de fome)
    if (key == GLFW_KEY_K && action == GLFW_PRESS)
        vida.aplicarDano(10.0f);
    if (key == GLFW_KEY_L && action == GLFW_PRESS)
        vida.curarDano(10.0f);
    if (key == GLFW_KEY_N && action == GLFW_PRESS)
        vida.comer(10.0f);
}

// Definimos o callback para impressão de erros da GLFW no terminal
void ErrorCallback(int error, const char *description)
{
    fprintf(stderr, "ERROR: GLFW: %s\n", description);
}

// Esta função recebe um vértice com coordenadas de modelo p_model e passa o
// mesmo por todos os sistemas de coordenadas armazenados nas matrizes model,
// view, e projection; e escreve na tela as matrizes e pontos resultantes
// dessas transformações.
void TextRendering_ShowModelViewProjection(
    GLFWwindow *window,
    glm::mat4 projection,
    glm::mat4 view,
    glm::mat4 model,
    glm::vec4 p_model)
{
    if (!g_ShowInfoText)
        return;

    glm::vec4 p_world = model * p_model;
    glm::vec4 p_camera = view * p_world;
    glm::vec4 p_clip = projection * p_camera;
    glm::vec4 p_ndc = p_clip / p_clip.w;

    float pad = TextRendering_LineHeight(window);

    TextRendering_PrintString(window, " Model matrix             Model     In World Coords.", -1.0f, 1.0f - pad, 1.0f);
    TextRendering_PrintMatrixVectorProduct(window, model, p_model, -1.0f, 1.0f - 2 * pad, 1.0f);

    TextRendering_PrintString(window, "                                        |  ", -1.0f, 1.0f - 6 * pad, 1.0f);
    TextRendering_PrintString(window, "                            .-----------'  ", -1.0f, 1.0f - 7 * pad, 1.0f);
    TextRendering_PrintString(window, "                            V              ", -1.0f, 1.0f - 8 * pad, 1.0f);

    TextRendering_PrintString(window, " View matrix              World     In Camera Coords.", -1.0f, 1.0f - 9 * pad, 1.0f);
    TextRendering_PrintMatrixVectorProduct(window, view, p_world, -1.0f, 1.0f - 10 * pad, 1.0f);

    TextRendering_PrintString(window, "                                        |  ", -1.0f, 1.0f - 14 * pad, 1.0f);
    TextRendering_PrintString(window, "                            .-----------'  ", -1.0f, 1.0f - 15 * pad, 1.0f);
    TextRendering_PrintString(window, "                            V              ", -1.0f, 1.0f - 16 * pad, 1.0f);

    TextRendering_PrintString(window, " Projection matrix        Camera                    In NDC", -1.0f, 1.0f - 17 * pad, 1.0f);
    TextRendering_PrintMatrixVectorProductDivW(window, projection, p_camera, -1.0f, 1.0f - 18 * pad, 1.0f);

    int width, height;
    glfwGetFramebufferSize(window, &width, &height);

    glm::vec2 a = glm::vec2(-1, -1);
    glm::vec2 b = glm::vec2(+1, +1);
    glm::vec2 p = glm::vec2(0, 0);
    glm::vec2 q = glm::vec2(width, height);

    glm::mat4 viewport_mapping = Matrix(
        (q.x - p.x) / (b.x - a.x), 0.0f, 0.0f, (b.x * p.x - a.x * q.x) / (b.x - a.x),
        0.0f, (q.y - p.y) / (b.y - a.y), 0.0f, (b.y * p.y - a.y * q.y) / (b.y - a.y),
        0.0f, 0.0f, 1.0f, 0.0f,
        0.0f, 0.0f, 0.0f, 1.0f);

    TextRendering_PrintString(window, "                                                       |  ", -1.0f, 1.0f - 22 * pad, 1.0f);
    TextRendering_PrintString(window, "                            .--------------------------'  ", -1.0f, 1.0f - 23 * pad, 1.0f);
    TextRendering_PrintString(window, "                            V                           ", -1.0f, 1.0f - 24 * pad, 1.0f);

    TextRendering_PrintString(window, " Viewport matrix           NDC      In Pixel Coords.", -1.0f, 1.0f - 25 * pad, 1.0f);
    TextRendering_PrintMatrixVectorProductMoreDigits(window, viewport_mapping, p_ndc, -1.0f, 1.0f - 26 * pad, 1.0f);
}

// Escrevemos na tela os ângulos de Euler definidos nas variáveis globais
// g_AngleX, g_AngleY, e g_AngleZ.
void TextRendering_ShowEulerAngles(GLFWwindow *window)
{
    if (!g_ShowInfoText)
        return;

    float pad = TextRendering_LineHeight(window);

    char buffer[80];
    snprintf(buffer, 80, "Euler Angles rotation matrix = Z(%.2f)*Y(%.2f)*X(%.2f)\n", g_AngleZ, g_AngleY, g_AngleX);

    TextRendering_PrintString(window, buffer, -1.0f + pad / 10, -1.0f + 2 * pad / 10, 1.0f);
}

// Escrevemos na tela qual matriz de projeção está sendo utilizada.
void TextRendering_ShowProjection(GLFWwindow *window)
{
    if (!g_ShowInfoText)
        return;

    float lineheight = TextRendering_LineHeight(window);
    float charwidth = TextRendering_CharWidth(window);

    if (g_UsePerspectiveProjection)
        TextRendering_PrintString(window, "Perspective", 1.0f - 13 * charwidth, -1.0f + 2 * lineheight / 10, 1.0f);
    else
        TextRendering_PrintString(window, "Orthographic", 1.0f - 13 * charwidth, -1.0f + 2 * lineheight / 10, 1.0f);
}

// Escrevemos na tela o número de quadros renderizados por segundo (frames per
// second).
void TextRendering_ShowFramesPerSecond(GLFWwindow *window)
{
    if (!g_ShowInfoText)
        return;

    // Variáveis estáticas (static) mantém seus valores entre chamadas
    // subsequentes da função!
    static float old_seconds = (float)glfwGetTime();
    static int ellapsed_frames = 0;
    static char buffer[20] = "?? fps";
    static int numchars = 7;

    ellapsed_frames += 1;

    // Recuperamos o número de segundos que passou desde a execução do programa
    float seconds = (float)glfwGetTime();

    // Número de segundos desde o último cálculo do fps
    float ellapsed_seconds = seconds - old_seconds;

    if (ellapsed_seconds > 1.0f)
    {
        numchars = snprintf(buffer, 20, "%.2f fps", ellapsed_frames / ellapsed_seconds);

        old_seconds = seconds;
        ellapsed_frames = 0;
    }

    float lineheight = TextRendering_LineHeight(window);
    float charwidth = TextRendering_CharWidth(window);

    TextRendering_PrintString(window, buffer, 1.0f - (numchars + 1) * charwidth, 1.0f - lineheight, 1.0f);
}

// Função para debugging: imprime no terminal todas informações de um modelo
// geométrico carregado de um arquivo ".obj".
// Veja: https://github.com/syoyo/tinyobjloader/blob/22883def8db9ef1f3ffb9b404318e7dd25fdbb51/loader_example.cc#L98
void PrintObjModelInfo(ObjModel *model)
{
    const tinyobj::attrib_t &attrib = model->attrib;
    const std::vector<tinyobj::shape_t> &shapes = model->shapes;
    const std::vector<tinyobj::material_t> &materials = model->materials;

    printf("# of vertices  : %d\n", (int)(attrib.vertices.size() / 3));
    printf("# of normals   : %d\n", (int)(attrib.normals.size() / 3));
    printf("# of texcoords : %d\n", (int)(attrib.texcoords.size() / 2));
    printf("# of shapes    : %d\n", (int)shapes.size());
    printf("# of materials : %d\n", (int)materials.size());

    for (size_t v = 0; v < attrib.vertices.size() / 3; v++)
    {
        printf("  v[%ld] = (%f, %f, %f)\n", static_cast<long>(v),
               static_cast<const double>(attrib.vertices[3 * v + 0]),
               static_cast<const double>(attrib.vertices[3 * v + 1]),
               static_cast<const double>(attrib.vertices[3 * v + 2]));
    }

    for (size_t v = 0; v < attrib.normals.size() / 3; v++)
    {
        printf("  n[%ld] = (%f, %f, %f)\n", static_cast<long>(v),
               static_cast<const double>(attrib.normals[3 * v + 0]),
               static_cast<const double>(attrib.normals[3 * v + 1]),
               static_cast<const double>(attrib.normals[3 * v + 2]));
    }

    for (size_t v = 0; v < attrib.texcoords.size() / 2; v++)
    {
        printf("  uv[%ld] = (%f, %f)\n", static_cast<long>(v),
               static_cast<const double>(attrib.texcoords[2 * v + 0]),
               static_cast<const double>(attrib.texcoords[2 * v + 1]));
    }

    // For each shape
    for (size_t i = 0; i < shapes.size(); i++)
    {
        printf("shape[%ld].name = %s\n", static_cast<long>(i),
               shapes[i].name.c_str());
        printf("Size of shape[%ld].indices: %lu\n", static_cast<long>(i),
               static_cast<unsigned long>(shapes[i].mesh.indices.size()));

        size_t index_offset = 0;

        assert(shapes[i].mesh.num_face_vertices.size() ==
               shapes[i].mesh.material_ids.size());

        printf("shape[%ld].num_faces: %lu\n", static_cast<long>(i),
               static_cast<unsigned long>(shapes[i].mesh.num_face_vertices.size()));

        // For each face
        for (size_t f = 0; f < shapes[i].mesh.num_face_vertices.size(); f++)
        {
            size_t fnum = shapes[i].mesh.num_face_vertices[f];

            printf("  face[%ld].fnum = %ld\n", static_cast<long>(f),
                   static_cast<unsigned long>(fnum));

            // For each vertex in the face
            for (size_t v = 0; v < fnum; v++)
            {
                tinyobj::index_t idx = shapes[i].mesh.indices[index_offset + v];
                printf("    face[%ld].v[%ld].idx = %d/%d/%d\n", static_cast<long>(f),
                       static_cast<long>(v), idx.vertex_index, idx.normal_index,
                       idx.texcoord_index);
            }

            printf("  face[%ld].material_id = %d\n", static_cast<long>(f),
                   shapes[i].mesh.material_ids[f]);

            index_offset += fnum;
        }

        printf("shape[%ld].num_tags: %lu\n", static_cast<long>(i),
               static_cast<unsigned long>(shapes[i].mesh.tags.size()));
        for (size_t t = 0; t < shapes[i].mesh.tags.size(); t++)
        {
            printf("  tag[%ld] = %s ", static_cast<long>(t),
                   shapes[i].mesh.tags[t].name.c_str());
            printf(" ints: [");
            for (size_t j = 0; j < shapes[i].mesh.tags[t].intValues.size(); ++j)
            {
                printf("%ld", static_cast<long>(shapes[i].mesh.tags[t].intValues[j]));
                if (j < (shapes[i].mesh.tags[t].intValues.size() - 1))
                {
                    printf(", ");
                }
            }
            printf("]");

            printf(" floats: [");
            for (size_t j = 0; j < shapes[i].mesh.tags[t].floatValues.size(); ++j)
            {
                printf("%f", static_cast<const double>(
                                 shapes[i].mesh.tags[t].floatValues[j]));
                if (j < (shapes[i].mesh.tags[t].floatValues.size() - 1))
                {
                    printf(", ");
                }
            }
            printf("]");

            printf(" strings: [");
            for (size_t j = 0; j < shapes[i].mesh.tags[t].stringValues.size(); ++j)
            {
                printf("%s", shapes[i].mesh.tags[t].stringValues[j].c_str());
                if (j < (shapes[i].mesh.tags[t].stringValues.size() - 1))
                {
                    printf(", ");
                }
            }
            printf("]");
            printf("\n");
        }
    }

    for (size_t i = 0; i < materials.size(); i++)
    {
        printf("material[%ld].name = %s\n", static_cast<long>(i),
               materials[i].name.c_str());
        printf("  material.Ka = (%f, %f ,%f)\n",
               static_cast<const double>(materials[i].ambient[0]),
               static_cast<const double>(materials[i].ambient[1]),
               static_cast<const double>(materials[i].ambient[2]));
        printf("  material.Kd = (%f, %f ,%f)\n",
               static_cast<const double>(materials[i].diffuse[0]),
               static_cast<const double>(materials[i].diffuse[1]),
               static_cast<const double>(materials[i].diffuse[2]));
        printf("  material.Ks = (%f, %f ,%f)\n",
               static_cast<const double>(materials[i].specular[0]),
               static_cast<const double>(materials[i].specular[1]),
               static_cast<const double>(materials[i].specular[2]));
        printf("  material.Tr = (%f, %f ,%f)\n",
               static_cast<const double>(materials[i].transmittance[0]),
               static_cast<const double>(materials[i].transmittance[1]),
               static_cast<const double>(materials[i].transmittance[2]));
        printf("  material.Ke = (%f, %f ,%f)\n",
               static_cast<const double>(materials[i].emission[0]),
               static_cast<const double>(materials[i].emission[1]),
               static_cast<const double>(materials[i].emission[2]));
        printf("  material.Ns = %f\n",
               static_cast<const double>(materials[i].shininess));
        printf("  material.Ni = %f\n", static_cast<const double>(materials[i].ior));
        printf("  material.dissolve = %f\n",
               static_cast<const double>(materials[i].dissolve));
        printf("  material.illum = %d\n", materials[i].illum);
        printf("  material.map_Ka = %s\n", materials[i].ambient_texname.c_str());
        printf("  material.map_Kd = %s\n", materials[i].diffuse_texname.c_str());
        printf("  material.map_Ks = %s\n", materials[i].specular_texname.c_str());
        printf("  material.map_Ns = %s\n",
               materials[i].specular_highlight_texname.c_str());
        printf("  material.map_bump = %s\n", materials[i].bump_texname.c_str());
        printf("  material.map_d = %s\n", materials[i].alpha_texname.c_str());
        printf("  material.disp = %s\n", materials[i].displacement_texname.c_str());
        printf("  <<PBR>>\n");
        printf("  material.Pr     = %f\n", materials[i].roughness);
        printf("  material.Pm     = %f\n", materials[i].metallic);
        printf("  material.Ps     = %f\n", materials[i].sheen);
        printf("  material.Pc     = %f\n", materials[i].clearcoat_thickness);
        printf("  material.Pcr    = %f\n", materials[i].clearcoat_thickness);
        printf("  material.aniso  = %f\n", materials[i].anisotropy);
        printf("  material.anisor = %f\n", materials[i].anisotropy_rotation);
        printf("  material.map_Ke = %s\n", materials[i].emissive_texname.c_str());
        printf("  material.map_Pr = %s\n", materials[i].roughness_texname.c_str());
        printf("  material.map_Pm = %s\n", materials[i].metallic_texname.c_str());
        printf("  material.map_Ps = %s\n", materials[i].sheen_texname.c_str());
        printf("  material.norm   = %s\n", materials[i].normal_texname.c_str());
        std::map<std::string, std::string>::const_iterator it(
            materials[i].unknown_parameter.begin());
        std::map<std::string, std::string>::const_iterator itEnd(
            materials[i].unknown_parameter.end());

        for (; it != itEnd; it++)
        {
            printf("  material.%s = %s\n", it->first.c_str(), it->second.c_str());
        }
        printf("\n");
    }
}

// set makeprg=cd\ ..\ &&\ make\ run\ >/dev/null
// vim: set spell spelllang=pt_br :