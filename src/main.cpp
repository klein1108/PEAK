#include <cmath>
#include <cstdio>
#include <cstdlib>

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

#include <glad/glad.h>
#include <GLFW/glfw3.h>

#include <glm/mat4x4.hpp>
#include <glm/vec4.hpp>
#include <glm/gtc/type_ptr.hpp>

#include <tiny_obj_loader.h>

#include <stb_image.h>

#include "utils.h"
#include "matrices.h"
#include "backpack.h"
#include "food.h"
#include "medkit.h"
#include "hand_itens.h"
#include "character.h"
#include "health.h"
#include "hud_vida.h"
#include "hud_itens.h"
#include "game_ui.h"
#include "camera.h"
#include "wind.h"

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
#define WIND 13
#define SKY 14
#define PALM_TRUNK 16
#define PALM_LEAF 17
#define MEDKIT 18 // kit de primeiros socorros (igual ao BACKPACK no shader: cor vem do material)

// Modelo do kit (renomeie o arquivo e o .mtl sem espaços e ajuste o "mtllib" dentro do .obj)
#define KIT_MODELO "../../data/first_aid_kit.obj"

#define SMOKE 20 // fumaca da fogueira (billboards translucidos; alpha vem de wind_alpha)
#define FOGUEIRA_RAIO_INTERACAO 5.0f // distancia (em x/z) para apertar F na fogueira
#define FOGUEIRA 19 // fogueira: cor vem do material; as chamas brilham (veja shader_fragment.glsl)

// Fogueira (modelo + .mtl em data/). Fica no ponto mais alto da montanha em (X, Z).
#define FOGUEIRA_MODELO "../../data/fogueira_cartoon.obj"
#define FOGUEIRA_X 0.0f
#define FOGUEIRA_Z 201.0f
#define FOGUEIRA_Y_RESERVA 202.0f // usado so se nao houver superficie em (X, Z)
#define FOGUEIRA_ESCALA 1.2f

#define MAO_3P_X -1.2f
#define MAO_3P_Y 2.3f
#define MAO_3P_Z 0.3f

#define MACA_3P_X MAO_3P_X
#define MACA_3P_Y MAO_3P_Y
#define MACA_3P_Z MAO_3P_Z
#define MACA_3P_TAMANHO 0.8f
#define MACA_3P_ROT_X 0.0f
#define MACA_3P_ROT_Y 0.0f
#define MACA_3P_ROT_Z 0.0f

#define MACA_1P_X -0.6f
#define MACA_1P_Y -0.35f
#define MACA_1P_Z 1.3f
#define MACA_1P_TAMANHO 0.45f
#define MACA_1P_ROT_X 0.0f
#define MACA_1P_ROT_Y 0.4f
#define MACA_1P_ROT_Z 0.0f

// ---- Kit de socorro na mao (ajuste aqui posicao / tamanho / rotacao) ----
// TAMANHO = maior dimensao do kit, em unidades do mundo
#define KIT_3P_X MAO_3P_X
#define KIT_3P_Y MAO_3P_Y
#define KIT_3P_Z MAO_3P_Z
#define KIT_3P_TAMANHO 0.9f
#define KIT_3P_ROT_X 0.0f
#define KIT_3P_ROT_Y 0.0f
#define KIT_3P_ROT_Z 0.0f

#define KIT_1P_X -0.6f
#define KIT_1P_Y -0.35f
#define KIT_1P_Z 1.3f
#define KIT_1P_TAMANHO 0.55f
#define KIT_1P_ROT_X 0.0f
#define KIT_1P_ROT_Y 0.4f
#define KIT_1P_ROT_Z 0.0f

#define GROUND_DEFAULT_SX 800.0f
#define GROUND_DEFAULT_SY 1.0f
#define GROUND_DEFAULT_SZ 800.0f

#define WATER 15
#define WATER_Y 0.6f

#define COLLIDER_ONLY 99

#define CLIMB_REACH 0.6f
#define MOUSE_SENS 0.0015f

// Morte: quanto o corpo sobe ao deitar (compensa a espessura do tronco; ajuste se afundar/flutuar no chao)
#define ALTURA_DEITADO 0.45f

struct ObjModel
{
    tinyobj::attrib_t attrib;
    std::vector<tinyobj::shape_t> shapes;
    std::vector<tinyobj::material_t> materials;

    // Este construtor lê o modelo de um arquivo utilizando a biblioteca tinyobjloader.
    // Veja: https://github.com/syoyo/tinyobjloader
    ObjModel(const char *filename, const char *basepath = NULL, bool triangulate = true)
    {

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
        }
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
void BuildBoxAndAddToVirtualScene(const char *name);                         // Constrói um cubo (caixa) e adiciona o mesmo na cena virtual
void BuildRockAndAddToVirtualScene(const char *name, glm::vec3 half, float r, float amp, float freq, float seed, int N = 24);
void BuildIrregularPyramidRockAndAddToVirtualScene(const char *name, float base_radius, float height, bool invertida, float noise_amp = 0.18f, float tip_roundness = 0.22f, float seed = 1.0f, int sides = 7);
bool ResolvePlayerBoxCollisions(Player &player, float radius, float height);
bool TryMantleOnTopOfBoxes(Player &player, float radius, float height);
void UpdatePlayerClimbState(Player &player, float radius, float height);
void BuildRockColliders();
bool ResolvePlayerRockCollisions(Player &p, float radius, float height);
void BuildHemisphereRockAndAddToVirtualScene(const char *name, float radius, float height_scale = 0.85f, float noise_amp = 0.14f, float seed = 1.0f, int rings = 8, int sides = 14);
void BuildPointedEllipsoidRockAndAddToVirtualScene(const char *name, glm::vec3 radii, float sharpness = 0.45f, float noise_amp = 0.12f, float seed = 1.0f, int rings = 10, int sides = 14);
static void UploadMesh(const char *name, const std::vector<glm::vec3> &P, const std::vector<glm::vec3> &N,
                       const std::vector<glm::vec2> &UV, const std::vector<GLuint> &I);
void BuildPalmAndAddToVirtualScene(const char *name, float height, float lean, int fronds, float frondLen, float seed);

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
void SelecionarMochilaPerto();
void DesenharItemMao(const Item &item, const glm::mat4 &modelo);
void DesenharItemNaMao(const Item &item, bool primeiraPessoa, const glm::mat4 &ref, float anim);
bool ComerDaMao();
void SoltarDaMao();
int AlvoMirado(int &idx); // 0 = nada, 1 = maca, 2 = kit (idx = indice na lista correspondente)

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
    int type;        // BOX = pedra normal, WALL = paredão
};

struct ClimbContact
{
    bool hit = false;
    glm::vec3 point = glm::vec3(0.0f);
    glm::vec3 normal = glm::vec3(0.0f);
    float distance = 0.0f;
};

// Estrutura que representa um triângulo na cena virtual.
struct Tri
{
    glm::vec3 a, b, c;
};

// estrutura que representa uma rocha na cena virtual, com seu nome, posição, escala, triângulos e caixa envolvente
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

    {"rock_C", {0.0f, 2.0f, 20.0f}, {20.0f, 60.0f, 20.0f}},
    {"rock_pyramid", {-18.0f, 0.0f, -110.0f}, {1.0f, 1.0f, 1.0f}},
    {"rock_inv_pyramid", {38.0f, 80.0f, 79.0f}, {10.0f, 10.0f, 5.0f}},

    {"rock_A", {0.0f, 85.0f, 200.0f}, {150.0f, 175.0f, 90.0f}},
    {"rock_A", {-60.0f, 60.0f, 80.0f}, {30.0f, 30.0f, 30.0f}},
    {"rock_A", {50.0f, 70.0f, 115.0f}, {40.0f, 100.0f, 45.0f}},
    {"rock_A", {52.0f, 152.0f, 107.0f}, {50.0f, 40.0f, 50.0f}},
    {"rock_A", {112.0f, 40.0f, 109.0f}, {30.0f, 30.0f, 30.0f}},
    {"rock_A", {-40.0f, 60.0f, 108.0f}, {40.0f, 80.0f, 40.0f}},

    {"rock_A", {-38.0f, 163.0f, 105.0f}, {30.0f, 50.0f, 30.0f}},

    {"rock_hemisphere", {15.0f, 0.0f, 10.0f}, {15.0f, 10.0f, 15.0f}},
    {"rock_hemisphere", {-10.0f, 0.0f, -54.0f}, {12.0f, 8.0f, 13.0f}},
    {"rock_hemisphere", {-36.0f, 0.0f, -12.0f}, {12.0f, 10.0f, 13.0f}},
    {"rock_hemisphere", {-39.0f, 0.0f, 41.0f}, {15.0f, 17.0f, 15.0f}},
    {"rock_hemisphere", {11.0f, 0.0f, 68.0f}, {15.0f, 5.0f, 15.0f}},
    {"rock_hemisphere", {-92.0f, 0.0f, 18.0f}, {17.0f, 6.0f, 17.0f}},
    {"rock_hemisphere", {55.0f, 0.0f, 61.0f}, {20.0f, 23.0f, 20.0f}},
    {"rock_hemisphere", {-5.0f, 0.0f, -100.0f}, {12.0f, 4.0f, 10.0f}},
    {"rock_hemisphere", {64.0f, 0.0f, -15.0f}, {17.0f, 10.0f, 17.0f}},

    {"rock_inv_pyramid", {-17.6f, 20.0f, -7.2f}, {4.0f, 5.0f, 3.0f}},
    {"rock_inv_pyramid", {-71.6f, 55.0f, 54.2f}, {8.0f, 6.0f, 7.0f}},
    {"rock_inv_pyramid", {-7.0f, 117.0f, 70.0f}, {5.0f, 7.0f, 6.0f}},
    {"rock_inv_pyramid", {61.0f, 117.0f, 60.0f}, {5.0f, 5.0f, 6.0f}},

    {"rock_pyramid", {3.38f, 0.0f, -71.0f}, {2.0f, 5.0f, 3.0f}},
    {"rock_pyramid", {-20.0f, 0.0f, -90.0f}, {4.0f, 6.0f, 7.0f}},
    {"rock_pyramid", {-78.0f, 0.0f, 9.0f}, {3.0f, 6.0f, 3.0f}},
    {"rock_pyramid", {-100.0f, 0.0f, 60.0f}, {10.0f, 12.0f, 12.0f}},
    {"rock_pyramid", {24.0f, 0.0f, -29.0f}, {8.0f, 12.0f, 9.0f}},
    {"rock_pyramid", {-68.0f, 80.0f, 71.0f}, {1.0f, 2.0f, 1.0f}},
    {"rock_pyramid", {-48.0f, 114.0f, 102.0f}, {1.0f, 2.0f, 1.0f}},
    {"rock_pyramid", {-32.0f, 114.0f, 95.0f}, {1.0f, 2.0f, 1.0f}},
    {"rock_pyramid", {-23.0f, 113.0f, 114.0f}, {1.0f, 2.0f, 1.0f}},

    {"rock_C", {-1.0f, 2.0f, 63.0f}, {40.0f, 75.0f, 40.0f}},
    {"rock_C", {-15.0f, 47.0f, -1.5f}, {5.0f, 5.0f, 5.0f}},
    {"rock_C", {-43.0f, 60.0f, 36.0f}, {7.0f, 5.0f, 10.0f}},
    {"rock_C", {108.0f, 0.0f, 70.0f}, {20.0f, 25.0f, 20.0f}},
    {"rock_C", {81.0f, 133.0f, 59.0f}, {5.0f, 25.0f, 5.0f}},

};

// VETOR DE CAIXAS NA CENA VIRTUAL
std::vector<BoxObject> g_Boxes = {

    {{-0.3f, 0.0f, -140.0f}, {6.0f, 20.0f, 6.0f}},

    {{-7.3f, 0.0f, -15.0f}, {6.0f, 23.0f, 6.0f}},
    {{-12.0f, 0.0f, -24.0f}, {5.0f, 19.0f, 5.0f}},
    {{-1.75f, 0.0f, -26.0f}, {4.0f, 15.0f, 4.0f}},
    {{-87.0f, 77.0f, 78.0f}, {7.0f, 20.0f, 7.0f}},
    {{-51.0f, 0.0f, -7.0f}, {6.0f, 17.0f, 6.0f}},
    {{-59.0f, 0.0f, -3.0f}, {6.0f, 23.0f, 6.0f}},
    {{-48.0f, 0.0f, 2.0f}, {6.0f, 29.0f, 6.0f}},
    {{-31.0f, 20.0f, 43.0f}, {10.0f, 30.0f, 10.0f}},
    {{36.0f, 0.0f, 64.0f}, {13.0f, 67.0f, 13.0f}},

};

struct PalmObject
{
    std::string mesh; // "palm_A" ou "palm_B"
    glm::vec3 pos;    // base do tronco
    float scale;
    float rotY;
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
GLint g_wind_alpha_uniform;
GLint g_time_uniform;
GLuint g_ShadowFBO = 0, g_ShadowTex = 0;
const int SHADOW_RES = 2048;
GLint g_light_vp_uniform;
std::vector<PalmObject> g_Palms;
std::map<std::string, float> g_PalmHeight;
std::map<std::string, glm::vec3> g_PalmTopLocal; // ponto do tronco perto do topo (espaço do modelo)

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
            p.y > b.pos.y - margin && p.y < b.pos.y + b.scale.y + margin &&
            p.z > b.pos.z - b.scale.z / 2 - margin && p.z < b.pos.z + b.scale.z / 2 + margin)
            return true;
    }
    return false;
}

void ApplyCameraCollision(Camera &cam)
{
    if (cam.isPrimeiraPessoa)
        return;

    glm::vec3 target = glm::vec3(cam.lookat_l);
    glm::vec3 desired = glm::vec3(cam.position_c);
    glm::vec3 d = desired - target;

    const int steps = 60;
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
    if (tFree < tMin)
        tFree = tMin;

    glm::vec3 newPos = target + d * tFree;
    cam.position_c = glm::vec4(newPos, 1.0f);
    cam.view_vector = cam.lookat_l - cam.position_c;
}

// Função que desenha os efeitos visuais do vento na cena virtual.
void DrawWindStreaks(const Wind &w, const Player &p)
{
    if (w.forca < 0.02f)
        return;

    glUseProgram(g_GpuProgramID);

    auto frac = [](float x)
    { return x - std::floor(x); };

    float ang = atan2f(w.dirX, w.dirZ);
    glm::vec3 dir(w.dirX, 0.0f, w.dirZ);
    glm::vec3 right(w.dirZ, 0.0f, -w.dirX);
    float t = (float)glfwGetTime();

    // --- COMEÇO: guarda se o blend já estava ligado ---
    GLboolean blendAntes = glIsEnabled(GL_BLEND);
    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
    glDepthMask(GL_FALSE);

    glUniform1i(g_object_id_uniform, WIND);
    glUniform1f(g_wind_alpha_uniform, 0.8f * std::min(1.0f, w.forca));

    for (int i = 0; i < 160; ++i)
    {
        float rx = frac(sinf(i * 12.9898f) * 43758.5453f);
        float ry = frac(sinf(i * 78.2330f) * 12345.6789f);
        float rz = frac(sinf(i * 39.3460f) * 98765.4321f);

        float travel = fmodf(t * (25.0f + 20.0f * rz) + i * 7.3f, 80.0f) - 40.0f;

        float u = (travel + 40.0f) / 80.0f; // 0..1 ao longo do percurso
        glm::vec3 base = glm::vec3(p.posX, p.posY, p.posZ) + right * ((rx - 0.5f) * 70.0f);
        glm::vec3 P0 = base - dir * 40.0f;
        glm::vec3 P3 = base + dir * 40.0f;
        glm::vec3 P1 = P0 + dir * 25.0f + right * (12.0f * (rz - 0.5f) * 2.0f);
        glm::vec3 P2 = P3 - dir * 25.0f - right * (12.0f * (rz - 0.5f) * 2.0f);
        float v = 1.0f - u;
        glm::vec3 pos = v * v * v * P0 + 3.0f * v * v * u * P1 + 3.0f * v * u * u * P2 + u * u * u * P3;
        // tangente da curva, para orientar o risco ao longo dela
        glm::vec3 tg = 3.0f * v * v * (P1 - P0) + 6.0f * v * u * (P2 - P1) + 3.0f * u * u * (P3 - P2);
        ang = atan2f(tg.x, tg.z);
        pos.y += 0.5f + ry * 18.0f;

        float len = 2.0f + 4.0f * w.forca;
        glm::mat4 m = Matrix_Translate(pos.x, pos.y, pos.z) *
                      Matrix_Rotate_Y(ang) *
                      Matrix_Scale(0.04f, 0.04f, len);
        glUniformMatrix4fv(g_model_uniform, 1, GL_FALSE, glm::value_ptr(m));
        DrawVirtualObject("box");
    }

    // --- FIM: restaura o estado anterior ---
    glDepthMask(GL_TRUE);
    if (!blendAntes)
        glDisable(GL_BLEND);
}

void CreateShadowMap()
{
    glGenTextures(1, &g_ShadowTex);
    glActiveTexture(GL_TEXTURE7); // unidades 0..6 já são das texturas
    glBindTexture(GL_TEXTURE_2D, g_ShadowTex);
    glTexImage2D(GL_TEXTURE_2D, 0, GL_DEPTH_COMPONENT24, SHADOW_RES, SHADOW_RES, 0,
                 GL_DEPTH_COMPONENT, GL_FLOAT, NULL);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_NEAREST);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_NEAREST);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_BORDER);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_BORDER);
    float border[4] = {1.0f, 1.0f, 1.0f, 1.0f};
    glTexParameterfv(GL_TEXTURE_2D, GL_TEXTURE_BORDER_COLOR, border);

    glGenFramebuffers(1, &g_ShadowFBO);
    glBindFramebuffer(GL_FRAMEBUFFER, g_ShadowFBO);
    glFramebufferTexture2D(GL_FRAMEBUFFER, GL_DEPTH_ATTACHMENT, GL_TEXTURE_2D, g_ShadowTex, 0);
    glDrawBuffer(GL_NONE);
    glReadBuffer(GL_NONE);
    if (glCheckFramebufferStatus(GL_FRAMEBUFFER) != GL_FRAMEBUFFER_COMPLETE)
        fprintf(stderr, "ERROR: framebuffer do shadow map incompleto\n");
    glBindFramebuffer(GL_FRAMEBUFFER, 0);
}

Player player(0.55f, 0.0f, -225.0f);

Backpack mochila;
std::vector<Backpack> mochilasExtras; // as outras mochilas do mapa (no chão); veja SelecionarMochilaPerto()

Wind vento;

HandItens maos;          // itens nas mãos (teclas 1 e 2)
MenuMochila menuMochila; // roda da mochila
HudItens hudItens;

std::string g_MsgHud; // mensagem curta na tela
float g_MsgTempo = 0.0f;

Health vida;

HudVida hudVida;

// ---------------- Estado do jogo (menu inicial / jogando / pausa / morte) ----------------
GameUI gameUI;
EstadoJogo g_Estado = EstadoJogo::MenuInicial;
float g_TempoMorte = 0.0f;      // segundos desde a morte
float g_TempoVitoria = 0.0f;    // segundos desde que chegou na fogueira
glm::vec3 g_VitoriaCamIni(0.0f), g_VitoriaLookIni(0.0f); // camera no instante da vitoria (inicio da transicao)
std::string g_CausaMorte;       // texto mostrado na tela de morte
bool g_QuedaParaFrente = false; // true: cai de bruços (quando esta com a mochila nas costas)
bool g_ResetMouse = true;       // o proximo evento do mouse so reinicia o "ultimo ponto" (evita pulo da camera)

Camera camera;

SistemaMacas sistemaMacas;

SistemaKits sistemaKits; // kits de primeiros socorros (curam dano)

// ====================== Superfície superior dos props ======================
// Usada para pôr maçãs/mochilas SOBRE rochas e caixas (e não no chão base).
struct SuperficieHit
{
    bool ok = false;
    float y = 0.0f;
    float inclinacao = 0.0f; // |normal.y|: 1 = totalmente plano
    int prop = -1;           // 0..R-1 = rochas, R.. = caixas (índice em g_Boxes + R)
};

// Raio vertical (de cima para baixo) contra um triângulo, em (x, z).
static bool RaioParaBaixoTri(const Tri &t, float x, float z, float &y, float &ny)
{
    // Teste barato primeiro (ponto dentro do triângulo em XZ): quase todos os triângulos
    // são descartados aqui, sem calcular produto vetorial nem raiz quadrada.
    float d = (t.b.z - t.c.z) * (t.a.x - t.c.x) + (t.c.x - t.b.x) * (t.a.z - t.c.z);
    if (std::fabs(d) < 1e-9f)
        return false;
    float inv = 1.0f / d;
    float l1 = ((t.b.z - t.c.z) * (x - t.c.x) + (t.c.x - t.b.x) * (z - t.c.z)) * inv;
    if (l1 < 0.0f)
        return false;
    float l2 = ((t.c.z - t.a.z) * (x - t.c.x) + (t.a.x - t.c.x) * (z - t.c.z)) * inv;
    if (l2 < 0.0f)
        return false;
    float l3 = 1.0f - l1 - l2;
    if (l3 < 0.0f)
        return false;

    // Só nos triângulos que o raio acerta calculamos a normal (para descartar os quase verticais)
    glm::vec3 n = glm::cross(t.b - t.a, t.c - t.a);
    float len = glm::length(n);
    if (len < 1e-8f)
        return false;
    float nyAbs = std::fabs(n.y / len);
    if (nyAbs < 1e-3f)
        return false;

    y = l1 * t.a.y + l2 * t.b.y + l3 * t.c.y;
    ny = nyAbs;
    return true;
}

// Superfície mais alta (rochas + caixas visíveis) em (x, z).
static SuperficieHit SuperficieMaisAlta(float x, float z)
{
    SuperficieHit best;
    for (size_t i = 0; i < g_Rocks.size(); ++i)
    {
        const RockObject &r = g_Rocks[i];
        if (x < r.bmin.x || x > r.bmax.x || z < r.bmin.z || z > r.bmax.z)
            continue;
        for (const Tri &t : r.tris)
        {
            float y, ny;
            if (RaioParaBaixoTri(t, x, z, y, ny) && (!best.ok || y > best.y))
            {
                best.ok = true;
                best.y = y;
                best.inclinacao = ny;
                best.prop = (int)i;
            }
        }
    }
    for (size_t j = 0; j < g_Boxes.size(); ++j)
    {
        const BoxObject &b = g_Boxes[j];
        if (b.type == COLLIDER_ONLY) // troncos de palmeira etc.
            continue;
        if (std::fabs(x - b.pos.x) > b.scale.x * 0.5f || std::fabs(z - b.pos.z) > b.scale.z * 0.5f)
            continue;
        float top = b.pos.y + b.scale.y;
        if (!best.ok || top > best.y)
        {
            best.ok = true;
            best.y = top;
            best.inclinacao = 1.0f;
            best.prop = (int)(g_Rocks.size() + j);
        }
    }
    return best;
}

// Procura o ponto mais ALTO do prop (acima de alturaMin) onde CABE uma maçã: o chão ao redor,
// num raio "raio", precisa ser do mesmo prop e plano. Pontas finas não passam no teste e o
// prop fica sem maçã. Evita pontos perto de "evitar".
static bool EscolherPontoNoProp(int prop, std::mt19937 &rng, const std::vector<glm::vec3> &evitar,
                                float distEvitar, float alturaMin, float raio, glm::vec3 &out, int amostras = 800)
{
    float x0, x1, z0, z1;
    if (prop < (int)g_Rocks.size())
    {
        const RockObject &r = g_Rocks[prop];
        x0 = r.bmin.x;
        x1 = r.bmax.x;
        z0 = r.bmin.z;
        z1 = r.bmax.z;
    }
    else
    {
        const BoxObject &b = g_Boxes[prop - g_Rocks.size()];
        x0 = b.pos.x - b.scale.x * 0.5f;
        x1 = b.pos.x + b.scale.x * 0.5f;
        z0 = b.pos.z - b.scale.z * 0.5f;
        z1 = b.pos.z + b.scale.z * 0.5f;
    }
    if (x1 - x0 < 2.0f * raio || z1 - z0 < 2.0f * raio) // nem a caixa envolvente comporta uma maçã
        return false;

    std::uniform_real_distribution<float> u(0.0f, 1.0f);

    // passo 0: bem plano; passo 1: aceita terreno irregular/inclinado. Nos dois, TODO o círculo da
    // maçã precisa ter chão (mesma altura, com tolerância que cresce com a distância), então ela
    // nunca fica pendurada na borda. Em cada passo ficamos com o ponto mais ALTO.
    for (int passo = 0; passo < 2; ++passo)
    {
        const float minNyCentro = (passo == 0) ? 0.85f : 0.65f;
        const float minNyAnel = (passo == 0) ? 0.75f : 0.5f;
        const float tolBase = (passo == 0) ? 0.35f : 0.5f;
        const float tolDist = (passo == 0) ? 0.15f : 0.35f; // tolerância extra por metro de distância

        bool achou = false;
        glm::vec3 melhor(0.0f);

        for (int k = 0; k < amostras; ++k)
        {
            float x = x0 + raio + u(rng) * (x1 - x0 - 2.0f * raio);
            float z = z0 + raio + u(rng) * (z1 - z0 - 2.0f * raio);
            SuperficieHit h = SuperficieMaisAlta(x, z);
            if (!h.ok || h.prop != prop || h.y < alturaMin || h.inclinacao < minNyCentro)
                continue;
            if (achou && h.y <= melhor.y) // já temos um ponto mais alto
                continue;

            bool longe = true;
            for (const glm::vec3 &v : evitar)
                if (std::hypot(v.x - x, v.z - z) < distEvitar && std::fabs(v.y - h.y) < 3.0f)
                {
                    longe = false;
                    break;
                }
            if (!longe)
                continue;

            // O chão ao redor pode ser de outro prop encostado, desde que contínuo (sem vazio).
            bool cabe = true;
            for (int anel = 1; anel <= 2 && cabe; ++anel)
                for (int i = 0; i < 16 && cabe; ++i)
                {
                    float a = 6.2831853f * i / 16.0f;
                    float rr = raio * 0.5f * anel;
                    SuperficieHit n = SuperficieMaisAlta(x + rr * std::cos(a), z + rr * std::sin(a));
                    cabe = n.ok && std::fabs(n.y - h.y) < tolBase + tolDist * rr && n.inclinacao >= minNyAnel;
                }
            if (!cabe)
                continue;

            achou = true;
            melhor = glm::vec3(x, h.y, z);
        }
        if (achou)
        {
            out = melhor;
            return true;
        }
    }
    return false;
}

// Altura onde um item largado em (x, z) deve ficar: em cima do prop em que o jogador está,
// em vez de sempre cair no chão base.
static float ChaoParaSoltar(float x, float z)
{
    float yp = player.isNoChao ? player.posY : player.alturaChao;
    SuperficieHit h = SuperficieMaisAlta(x, z);
    if (h.ok && h.y <= yp + 0.5f && h.y >= yp - 3.0f)
        return h.y;
    return yp;
}

float tempoAnterior = (float)glfwGetTime();

void DrawShadowCasters(const glm::mat4 &modelPersonagem)
{
    glUniform1i(g_object_id_uniform, ROCK);
    for (const RockObject &r : g_Rocks)
    {
        glm::mat4 m = Matrix_Translate(r.pos.x, r.pos.y, r.pos.z) * Matrix_Scale(r.scale.x, r.scale.y, r.scale.z);
        glUniformMatrix4fv(g_model_uniform, 1, GL_FALSE, glm::value_ptr(m));
        DrawVirtualObject(r.mesh_name.c_str());
    }

    for (const BoxObject &b : g_Boxes)
    {
#ifdef COLLIDER_ONLY
        if (b.type == COLLIDER_ONLY)
            continue; // caixas invisíveis não projetam sombra
#endif
        glUniform1i(g_object_id_uniform, b.type);
        glm::mat4 m = Matrix_Translate(b.pos.x, b.pos.y, b.pos.z) * Matrix_Scale(b.scale.x, b.scale.y, b.scale.z);
        glUniformMatrix4fv(g_model_uniform, 1, GL_FALSE, glm::value_ptr(m));
        DrawVirtualObject("box");
    }

    for (const PalmObject &pm : g_Palms)
    {
        glm::mat4 m = Matrix_Translate(pm.pos.x, pm.pos.y, pm.pos.z) * Matrix_Rotate_Y(pm.rotY) *
                      Matrix_Scale(pm.scale, pm.scale, pm.scale);
        glUniformMatrix4fv(g_model_uniform, 1, GL_FALSE, glm::value_ptr(m));

        glUniform1i(g_object_id_uniform, PALM_TRUNK);
        DrawVirtualObject((pm.mesh + "_trunk").c_str());

        glDisable(GL_CULL_FACE); // a folha é de dupla face
        glUniform1i(g_object_id_uniform, PALM_LEAF);
        DrawVirtualObject((pm.mesh + "_leaves").c_str());
        glEnable(GL_CULL_FACE);
    }

    // O personagem projeta sombra mesmo em primeira pessoa
    glUniformMatrix4fv(g_model_uniform, 1, GL_FALSE, glm::value_ptr(modelPersonagem));
    glUniform1i(g_object_id_uniform, CHARACTER_BODY);
    DrawVirtualObject("the_peakchar_body");
    glUniform1i(g_object_id_uniform, CHARACTER_CLOTHES);
    DrawVirtualObject("the_peakchar_clothes");
    glUniform1i(g_object_id_uniform, CHARACTER_HEAD);
    DrawVirtualObject("the_peakchar_head");
    glUniform1i(g_object_id_uniform, CHARACTER_HAT);
    DrawVirtualObject("the_peakchar_hat");
}

// Cache de pontos candidatos (calculado uma vez): evita refazer milhares de raios a cada "Novo jogo".
static std::vector<std::vector<glm::vec3>> g_PontosMaca, g_PontosKit; // [prop] -> candidatos

static void PrecalcularPontos(float raioMaca, float raioKit)
{
    const int total = (int)(g_Rocks.size() + g_Boxes.size());
    g_PontosMaca.assign(total, {});
    g_PontosKit.assign(total, {});
    std::mt19937 rng(12345);
    const std::vector<glm::vec3> nada;
    for (int prop = 0; prop < total; ++prop)
    {
        if (prop >= (int)g_Rocks.size() && g_Boxes[prop - g_Rocks.size()].type == COLLIDER_ONLY)
            continue;
        for (int v = 0; v < 4; ++v) // 4 variantes por prop, para manter alguma aleatoriedade
        {
            glm::vec3 p;
            if (EscolherPontoNoProp(prop, rng, nada, 0.0f, 12.0f, raioMaca, p, 150))
                g_PontosMaca[prop].push_back(p);
            if (raioKit > 0.0f && EscolherPontoNoProp(prop, rng, nada, 0.0f, 3.0f, raioKit, p, 150))
                g_PontosKit[prop].push_back(p);
        }
    }
}

static bool SortearDoCache(const std::vector<glm::vec3> &cand, std::mt19937 &rng,
                           const std::vector<glm::vec3> &evitar, float distEvitar, glm::vec3 &out)
{
    std::vector<glm::vec3> c = cand;
    std::shuffle(c.begin(), c.end(), rng);
    for (const glm::vec3 &p : c)
    {
        bool ok = true;
        for (const glm::vec3 &v : evitar)
            if (std::hypot(v.x - p.x, v.z - p.z) < distEvitar && std::fabs(v.y - p.y) < 3.0f)
            {
                ok = false;
                break;
            }
        if (ok)
        {
            out = p;
            return true;
        }
    }
    return false;
}

// Fogueira: shapes do modelo e posicao (base apoiada no topo da montanha)
std::vector<std::string> g_FogueiraFormas;
glm::vec3 g_FogueiraPos(FOGUEIRA_X, FOGUEIRA_Y_RESERVA, FOGUEIRA_Z);
float g_FogueiraBaseY = 0.0f; // bbox_min.y do modelo (para apoiar a base no chao)

// Acha o ponto mais alto da montanha em (FOGUEIRA_X, FOGUEIRA_Z) e coloca a fogueira ali.
static void PosicionarFogueira()
{
    if (g_FogueiraFormas.empty())
        return;
    SuperficieHit h = SuperficieMaisAlta(FOGUEIRA_X, FOGUEIRA_Z);
    float y = h.ok ? h.y : FOGUEIRA_Y_RESERVA;
    if (!h.ok)
        fprintf(stderr, "AVISO: sem superficie na fogueira (%.1f, %.1f); usando y=%.1f\n",
                FOGUEIRA_X, FOGUEIRA_Z, FOGUEIRA_Y_RESERVA);
    else
        fprintf(stderr, "Fogueira em (%.1f, %.1f, %.1f)\n", FOGUEIRA_X, y, FOGUEIRA_Z);
    g_FogueiraPos = glm::vec3(FOGUEIRA_X, y, FOGUEIRA_Z);
}

// true se o jogador esta perto o bastante da fogueira para interagir (F)
static bool PertoDaFogueira()
{
    if (g_FogueiraFormas.empty())
        return false;
    float dx = player.posX - g_FogueiraPos.x, dz = player.posZ - g_FogueiraPos.z;
    return dx * dx + dz * dz <= FOGUEIRA_RAIO_INTERACAO * FOGUEIRA_RAIO_INTERACAO &&
           std::fabs(player.posY - g_FogueiraPos.y) < 4.0f;
}

// Coluna de fumaca gigante saindo da fogueira: quadrados sempre virados para a camera, com borda
// suave (shader SMOKE). Fraca na base e cada vez mais densa e larga conforme sobe, para ser vista
// de longe no ceu. Desenhada por ultimo (translucida), do mais longe para o mais perto.
static void DesenharFumacaFogueira(float t)
{
    if (g_FogueiraFormas.empty())
        return;

    const int N = 70;            // particulas
    const float VIDA = 18.0f;    // segundos para uma particula subir a coluna inteira
    const float ALTURA = 190.0f; // altura da coluna
    const float TAM_BASE = 3.0f, TAM_TOPO = 55.0f;
    const glm::vec2 DERIVA(30.0f, 12.0f); // quanto a coluna entorta (em x, z) ate o topo

    auto frac = [](float x)
    { return x - std::floor(x); };

    glm::vec3 fwd = glm::normalize(glm::vec3(camera.view_vector));
    glm::vec3 right = glm::cross(fwd, glm::vec3(0.0f, 1.0f, 0.0f));
    if (glm::length(right) < 1e-4f)
        return;
    right = glm::normalize(right);
    glm::vec3 up = glm::cross(right, fwd);

    struct P
    {
        glm::vec3 pos;
        float tam, alpha, prof;
    };
    std::vector<P> ps;
    ps.reserve(N);
    const glm::vec3 base = g_FogueiraPos + glm::vec3(0.0f, 2.6f * FOGUEIRA_ESCALA, 0.0f);
    const glm::vec3 cam3(camera.position_c);

    for (int i = 0; i < N; ++i)
    {
        float rx = frac(sinf(i * 12.9898f) * 43758.5453f);
        float rz = frac(sinf(i * 78.2330f) * 12345.6789f);
        float rs = frac(sinf(i * 39.3460f) * 98765.4321f);
        float u = frac(t / VIDA + i / (float)N);

        float espalha = 0.6f + u * 16.0f; // abre conforme sobe
        glm::vec3 pos = base + glm::vec3((rx - 0.5f) * 2.0f * espalha + DERIVA.x * u * u + sinf(t * 0.35f + i) * 5.0f * u,
                                         u * ALTURA,
                                         (rz - 0.5f) * 2.0f * espalha + DERIVA.y * u * u + cosf(t * 0.30f + i * 1.7f) * 5.0f * u);

        float sm = u * u * (3.0f - 2.0f * u);
        float tam = (TAM_BASE + (TAM_TOPO - TAM_BASE) * std::pow(u, 0.75f)) * (0.8f + 0.4f * rs);
        // fraca na base, densa no meio, some devagar no topo
        float sobe = std::min(1.0f, u / 0.45f);
        sobe = sobe * sobe * (3.0f - 2.0f * sobe);
        float some = std::min(1.0f, std::max(0.0f, (u - 0.72f) / 0.28f));
        some = some * some * (3.0f - 2.0f * some);
        float alpha = (0.05f + 0.30f * sobe) * (1.0f - some);
        (void)sm;
        ps.push_back({pos, tam, alpha, glm::dot(pos - cam3, fwd)});
    }
    std::sort(ps.begin(), ps.end(), [](const P &a, const P &b)
              { return a.prof > b.prof; }); // do mais longe para o mais perto

    glUseProgram(g_GpuProgramID);
    GLboolean blendAntes = glIsEnabled(GL_BLEND);
    GLboolean cullAntes = glIsEnabled(GL_CULL_FACE);
    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
    glDisable(GL_CULL_FACE);
    glDepthMask(GL_FALSE);
    glUniform1i(g_object_id_uniform, SMOKE);

    for (const P &p : ps)
    {
        if (p.alpha < 0.004f || p.prof < 0.5f)
            continue;
        // "box" vai de y=0 a y=1 e e fino em z: vira um quadrado voltado para a camera
        glm::mat4 m(1.0f);
        m[0] = glm::vec4(right * p.tam, 0.0f);
        m[1] = glm::vec4(up * p.tam, 0.0f);
        m[2] = glm::vec4(fwd * 0.01f, 0.0f);
        m[3] = glm::vec4(p.pos - up * (0.5f * p.tam), 1.0f);
        glUniform1f(g_wind_alpha_uniform, p.alpha);
        glUniformMatrix4fv(g_model_uniform, 1, GL_FALSE, glm::value_ptr(m));
        DrawVirtualObject("box");
    }

    glDepthMask(GL_TRUE);
    if (cullAntes)
        glEnable(GL_CULL_FACE);
    if (!blendAntes)
        glDisable(GL_BLEND);
}

// Coloca (ou recoloca) mochilas, macas e kits no mapa. Chamada no inicio e a cada "Novo jogo".
static void PopularItensDoMundo()
{
    PosicionarFogueira();
    mochila = Backpack();
    mochilasExtras.clear();

    // ---- 3 mochilas no mapa, todas sobre props (caixas altas), nunca no chão base ----
    {
        // (x, z) do centro de cada caixa escolhida; o y vem da superfície mais alta ali.
        const glm::vec2 spotsMochila[3] = {{-0.3f, -140.0f}, {-31.0f, 43.0f}, {36.0f, 64.0f}};
        mochilasExtras.clear();
        for (int i = 0; i < 3; ++i)
        {
            SuperficieHit h = SuperficieMaisAlta(spotsMochila[i].x, spotsMochila[i].y);
            if (!h.ok)
                fprintf(stderr, "AVISO: sem superficie na mochila %d (%.1f, %.1f)\n", i, spotsMochila[i].x, spotsMochila[i].y);
            glm::vec3 p(spotsMochila[i].x, h.ok ? h.y : 20.0f, spotsMochila[i].y);
            if (i == 0)
                mochila.colocarNoChao(p);
            else
            {
                Backpack extra;
                extra.colocarNoChao(p);
                mochilasExtras.push_back(extra);
            }
        }
    }

    // ---- Uma maçã sobre cada prop de terreno (rochas e caixas), em alturas diferentes ----
    {
        const float chaoMaca = -g_VirtualScene["apple_whole"].bbox_min.y * sistemaMacas.escala;
        const float CHANCE_MACA = 0.65f; // chance de cada prop receber maçã (1.0 = todos)
        const float ALTURA_MIN = 12.0f;  // só props altos ganham maçã (nada perto do chão base)
        // raio livre exigido ao redor da maçã (meia-largura do modelo + folga); mínimo de 1 m
        const SceneObject &ap = g_VirtualScene["apple_whole"];
        // alcance máximo do modelo a partir da origem (a maçã gira, então vale o pior caso)
        const float alcX = std::max(std::fabs(ap.bbox_min.x), std::fabs(ap.bbox_max.x));
        const float alcZ = std::max(std::fabs(ap.bbox_min.z), std::fabs(ap.bbox_max.z));
        const float raioMaca = std::max(1.0f, std::hypot(alcX, alcZ) * sistemaMacas.escala * 1.15f);

        static bool pontosProntos = false; // so a 1a chamada paga o custo; os reinicios so sorteiam
        if (!pontosProntos)
        {
            PrecalcularPontos(raioMaca, sistemaKits.formas.empty() ? 0.0f : sistemaKits.raio);
            pontosProntos = true;
        }

        std::vector<glm::vec3> evitar = {mochila.pos};
        for (const Backpack &b : mochilasExtras)
            evitar.push_back(b.pos);

        std::mt19937 rng(std::random_device{}());
        std::uniform_real_distribution<float> ang(0.0f, 6.2831853f);

        sistemaMacas.macas.clear();
        const int totalProps = (int)(g_Rocks.size() + g_Boxes.size());
        for (int prop = 0; prop < totalProps; ++prop)
        {
            if (prop >= (int)g_Rocks.size() && g_Boxes[prop - g_Rocks.size()].type == COLLIDER_ONLY)
                continue;

            if (std::uniform_real_distribution<float>(0.0f, 1.0f)(rng) > CHANCE_MACA)
                continue; // este prop fica sem maçã (sorteio)

            glm::vec3 p;
            if (!SortearDoCache(g_PontosMaca[prop], rng, evitar, 2.0f, p))
            {
                continue;
            }
            sistemaMacas.adicionar(glm::vec3(p.x, p.y + chaoMaca, p.z), ang(rng));
        }
    }

    // ---- Kits de primeiros socorros espalhados pelo mapa (cada um num prop diferente) ----
    if (!sistemaKits.formas.empty())
    {
        const int NUM_KITS = 8;            // quantidade de kits no mapa
        const float ALTURA_MIN_KIT = 3.0f; // qualquer prop acima do chão base serve

        std::vector<glm::vec3> evitarKit = {mochila.pos};
        for (const Backpack &b : mochilasExtras)
            evitarKit.push_back(b.pos);
        for (const ItemMundo &m : sistemaMacas.macas)
            evitarKit.push_back(m.pos);

        std::mt19937 rngKit(std::random_device{}());
        std::uniform_real_distribution<float> angKit(0.0f, 6.2831853f);

        std::vector<int> propsKit;
        const int totalPropsKit = (int)(g_Rocks.size() + g_Boxes.size());
        for (int prop = 0; prop < totalPropsKit; ++prop)
        {
            if (prop >= (int)g_Rocks.size() && g_Boxes[prop - g_Rocks.size()].type == COLLIDER_ONLY)
                continue;
            propsKit.push_back(prop);
        }
        std::shuffle(propsKit.begin(), propsKit.end(), rngKit);

        sistemaKits.kits.clear();
        for (int prop : propsKit)
        {
            if ((int)sistemaKits.kits.size() >= NUM_KITS)
                break;
            glm::vec3 p;
            if (!SortearDoCache(g_PontosKit[prop], rngKit, evitarKit, 3.0f, p))
                continue;
            sistemaKits.adicionar(p, angKit(rngKit));
            evitarKit.push_back(p);
        }
    }
}

// ====================== Estados do jogo ======================
static void ReiniciarJogo()
{
    const double t0 = glfwGetTime();
    player = Player(0.55f, 0.0f, -225.0f); // mesmo ponto inicial da declaracao de "player"
    vida = Health();
    maos = HandItens();
    menuMochila = MenuMochila();
    g_CameraTheta = 0.0f;
    g_CameraPhi = 0.0f;
    g_MsgTempo = 0.0f;
    g_TempoMorte = 0.0f;
    g_TempoVitoria = 0.0f;
    g_QuedaParaFrente = false;
    hudVida.reiniciar();
    PopularItensDoMundo();
    fprintf(stderr, "ReiniciarJogo: %.0f ms\n", (glfwGetTime() - t0) * 1000.0);
}

static void DefinirEstado(GLFWwindow *window, EstadoJogo novo)
{
    g_Estado = novo;
    // Jogando: cursor preso (camera). Menus: cursor livre para clicar nos botoes.
    glfwSetInputMode(window, GLFW_CURSOR, novo == EstadoJogo::Jogando ? GLFW_CURSOR_DISABLED : GLFW_CURSOR_NORMAL);
    g_ResetMouse = true;
    g_LeftMouseButtonPressed = g_RightMouseButtonPressed = g_MiddleMouseButtonPressed = false;
    gameUI.limparSelecao();
}

static void IniciarMorte(GLFWwindow *window)
{
    // a maior das tres faixas bloqueadas e a "causa"
    const char *causa = "dano";
    float m = vida.penalidadeDano;
    if (vida.penalidadeFome > m)
    {
        m = vida.penalidadeFome;
        causa = "fome";
    }
    if (vida.penalidadePeso > m)
        causa = "peso excessivo";
    g_CausaMorte = std::string("Maior causa: ") + causa;

    g_QuedaParaFrente = (mochila.estado == Backpack::Estado::Equipped); // com mochila nas costas, cai de bruços
    g_TempoMorte = 0.0f;
    menuMochila.fechar();
    player.escalando = false; // processaInput nao roda mais: solta a parede para ele cair
    player.impulsoX = 0.0f;
    player.impulsoZ = 0.0f;
    DefinirEstado(window, EstadoJogo::Morto);
}

// Chegou na fogueira: o personagem se vira de costas para ela (a fogueira fica atras dele) e a
// camera passa para a frente dele, olhando para ele.
static void IniciarVitoria(GLFWwindow *window)
{
    g_VitoriaCamIni = glm::vec3(camera.position_c);
    g_VitoriaLookIni = glm::vec3(camera.lookat_l);
    g_TempoVitoria = 0.0f;
    menuMochila.fechar();
    player.escalando = false;
    player.impulsoX = 0.0f;
    player.impulsoZ = 0.0f;
    float dx = player.posX - g_FogueiraPos.x, dz = player.posZ - g_FogueiraPos.z;
    if (dx * dx + dz * dz > 0.01f)
        g_CameraTheta = atan2f(dx, dz); // olha para longe da fogueira
    DefinirEstado(window, EstadoJogo::Vitoria);
}

static MenuUI *MenuAtual() { return gameUI.menuDe(g_Estado); }

static bool MenuVisivel()
{
    if (g_Estado == EstadoJogo::Vitoria)
        return g_TempoVitoria >= TEMPO_MENU_VITORIA;
    if (g_Estado == EstadoJogo::Morto)
        return g_TempoMorte >= TEMPO_MENU_MORTE;
    return MenuAtual() != nullptr;
}

static void ExecutarAcaoUI(GLFWwindow *window, AcaoUI acao)
{
    switch (acao)
    {
    case AcaoUI::NovoJogo:
        ReiniciarJogo();
        DefinirEstado(window, EstadoJogo::Jogando);
        break;
    case AcaoUI::Continuar:
        DefinirEstado(window, EstadoJogo::Jogando);
        break;
    case AcaoUI::TelaInicial:
        ReiniciarJogo(); // o fundo do menu mostra o jogo "zerado"
        DefinirEstado(window, EstadoJogo::MenuInicial);
        break;
    case AcaoUI::Sair:
        glfwSetWindowShouldClose(window, GLFW_TRUE);
        break;
    default:
        break;
    }
}

// ESC: abre/fecha a pausa (se a roda da mochila estiver aberta, so fecha a roda)
static void TratarEsc(GLFWwindow *window)
{
    if (g_Estado == EstadoJogo::Jogando)
    {
        if (menuMochila.aberto)
            menuMochila.fechar();
        else
            DefinirEstado(window, EstadoJogo::Pausado);
    }
    else if (g_Estado == EstadoJogo::Pausado)
        DefinirEstado(window, EstadoJogo::Jogando);
}

// Teclado nos menus: W/S/A/D/setas navegam, Enter confirma
static void TeclaMenu(GLFWwindow *window, int key, int action)
{
    if (action == GLFW_RELEASE || !MenuVisivel())
        return;
    MenuUI *m = MenuAtual();
    if (key == GLFW_KEY_W || key == GLFW_KEY_UP || key == GLFW_KEY_A || key == GLFW_KEY_LEFT)
        m->mover(-1);
    else if (key == GLFW_KEY_S || key == GLFW_KEY_DOWN || key == GLFW_KEY_D || key == GLFW_KEY_RIGHT)
        m->mover(+1);
    else if (action == GLFW_PRESS && (key == GLFW_KEY_ENTER || key == GLFW_KEY_KP_ENTER))
        ExecutarAcaoUI(window, m->acaoSelecionada());
}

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

    // O jogo abre no menu inicial (cursor livre). O cursor so e preso quando o estado vira Jogando.
    DefinirEstado(window, EstadoJogo::MenuInicial);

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

    // Carregamos os shaders de vértices e de fragmentos que serão utilizados
    // para renderização. Veja slides 180-200 do documento Aula_03_Rendering_Pipeline_Grafico.pdf.
    LoadShadersFromFiles();

    // Carregamos duas imagens para serem utilizadas como textura
    LoadTextureImage("../../data/seaside_rock_diff_1k.jpg");     // TextureImage0
    LoadTextureImage("../../data/rocky_terrain_02_diff_1k.jpg"); // TextureImage1

    // CARREGANDO TEXTURAS DO PERSONAGEM
    LoadTextureImage("../../data/BODY.png");                      // TextureImage2
    LoadTextureImage("../../data/CLOTHES_MALE.png");              // TextureImage3
    LoadTextureImage("../../data/HEAD.png");                      // TextureImage4
    LoadTextureImage("../../data/aerial_grass_rock_diff_1k.jpg"); // TextureImage5
    LoadTextureImage("../../data/apple_outer.png");               // TextureImage6

    // Construímos a representação de objetos geométricos através de malhas de triângulos

    CreateShadowMap();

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

    // Kit de primeiros socorros. Se o arquivo não carregar, o jogo segue sem os kits.
    try
    {
        ObjModel kitmodel(KIT_MODELO);
        // prefixo nas shapes: evita colidir com nomes de outros modelos em g_VirtualScene
        for (tinyobj::shape_t &sh : kitmodel.shapes)
            sh.name = "kit_" + sh.name;
        ComputeNormals(&kitmodel);
        BuildTrianglesAndAddToVirtualScene(&kitmodel);

        glm::vec3 kmin(1e9f), kmax(-1e9f);
        for (const tinyobj::shape_t &sh : kitmodel.shapes)
        {
            const SceneObject &o = g_VirtualScene[sh.name];
            kmin = glm::min(kmin, o.bbox_min);
            kmax = glm::max(kmax, o.bbox_max);
            sistemaKits.formas.push_back(sh.name);
        }
        sistemaKits.calibrar(kmin, kmax);
    }
    catch (const std::exception &e)
    {
        fprintf(stderr, "AVISO: kit de primeiros socorros nao carregado (%s). Confira KIT_MODELO.\n", e.what());
        sistemaKits.formas.clear();
    }

    // Fogueira. Cada shape e desenhado com a cor Kd do seu material (como o kit).
    // Se o arquivo nao carregar, o jogo segue sem a fogueira.
    try
    {
        ObjModel fogmodel(FOGUEIRA_MODELO);
        for (tinyobj::shape_t &sh : fogmodel.shapes)
            sh.name = "fogueira_" + sh.name;
        ComputeNormals(&fogmodel);
        BuildTrianglesAndAddToVirtualScene(&fogmodel);

        float minY = 1e9f;
        for (const tinyobj::shape_t &sh : fogmodel.shapes)
        {
            minY = std::min(minY, g_VirtualScene[sh.name].bbox_min.y);
            g_FogueiraFormas.push_back(sh.name);
        }
        g_FogueiraBaseY = minY;
    }
    catch (const std::exception &e)
    {
        fprintf(stderr, "AVISO: fogueira nao carregada (%s). Confira FOGUEIRA_MODELO.\n", e.what());
        g_FogueiraFormas.clear();
    }

    // (As mochilas e as maçãs são posicionadas mais abaixo, depois de BuildRockColliders(),
    //  porque precisam da geometria das rochas para achar o topo de cada uma.)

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
        "rock_pyramid", 2.2f, 3.6f, false, 0.22f, 0.16f, 11.0f);

    // Pirâmide invertida irregular suavizada (base larga em cima, ponta arredondada embaixo)
    BuildIrregularPyramidRockAndAddToVirtualScene(
        "rock_inv_pyramid", 2.2f, 3.6f, true, 0.22f, 0.16f, 27.0f);

    // Semiesfera irregular (base em y = 0)
    BuildHemisphereRockAndAddToVirtualScene("rock_hemisphere", 2.2f, 0.85f, 0.14f, 7.0f);

    // Elipsoide meio pontudo e suavizado (centrado em y = 0, de -radii.y até +radii.y)
    BuildPointedEllipsoidRockAndAddToVirtualScene("rock_ellipsoid", {1.2f, 2.3f, 1.0f}, 0.48f, 0.12f, 19.0f);

    // Construímos as caixas envolventes (colliders) das rochas, para serem utilizadas na detecção de colisões
    BuildRockColliders();

    //                               nome altura lean folhas comprimento seed
    BuildPalmAndAddToVirtualScene("palm_A", 12.0f, 0.7f, 9, 7.0f, 1.0f);
    BuildPalmAndAddToVirtualScene("palm_B", 15.0f, 0.5f, 8, 8.0f, 4.0f);

    // Posições das instâncias (ajuste para não ficarem dentro de rochas)
    const glm::vec3 palmSpots[] = {
        {60, 0, -85}, {-60, 0, -110}, {90, 0, 30}, {30, 0, -60}, {-35, 0, -75}, {-5, 14, -58}, {9, 6, -104}, {69, 16, -18}};
    for (int i = 0; i < 8; ++i)
        g_Palms.push_back({(i % 2) ? "palm_B" : "palm_A", palmSpots[i],
                           0.9f + 0.1f * (i % 3), i * 1.7f});

    // Colisão dos troncos: caixas invisíveis, escaláveis
    for (const PalmObject &pm : g_Palms)
        g_Boxes.push_back({pm.pos,
                           {1.8f * pm.scale, 0.85f * g_PalmHeight[pm.mesh] * pm.scale, 1.8f * pm.scale},
                           COLLIDER_ONLY});

    // Mochilas, macas e kits (veja PopularItensDoMundo)
    PopularItensDoMundo();

    if (argc > 1)
    {
        ObjModel model(argv[1]);
        BuildTrianglesAndAddToVirtualScene(&model);
    }

    // Inicializamos o código para renderização de texto.
    TextRendering_Init();

    // Inicializamos o HUD de vida/estamina (shader próprio, ver hud_vida.h).
    hudVida.init();
    hudItens.carregarSprites(hudVida); // sprites da maca e do kit nos slots
    gameUI.carregarFundo(hudVida);     // imagem de fundo do menu inicial (data/menuinicial.png)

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
        // limita o passo: com queda rápida, um frame longo faria o jogador atravessar colisores
        deltaT = std::min(deltaT, 0.05f);

        if (g_MsgTempo > 0.0f)
            g_MsgTempo -= deltaT;

        // Menu inicial e pausa congelam o mundo. Na morte so a fisica roda (o corpo cai no chao).
        const bool jogando = (g_Estado == EstadoJogo::Jogando);
        const bool morto = (g_Estado == EstadoJogo::Morto);

        if (jogando || morto)
        {
            // Com a roda da mochila aberta o personagem fica parado
            if (jogando && !menuMochila.aberto)
                player.processaInput(window, g_CameraTheta, g_CameraPhi, deltaT, vida);
            if (morto)
                player.escalando = false;

            player.atualizarFisica(deltaT);
            player.atualizarTropeco(deltaT); // rola/desliza com o momentum da queda

            if (jogando)
            {
                vento.atualizar(deltaT);
                player.aplicarVento(vento.dirX * vento.forca, vento.dirZ * vento.forca, deltaT);
            }

            if (!morto)
                TryMantleOnTopOfBoxes(player, 0.9f, 4.9f);

            // posição antes das colisões: a diferença depois é o "empurrão" da parede (usado p/ quicar)
            const float antesX = player.posX, antesZ = player.posZ;

            bool naCaixa = ResolvePlayerBoxCollisions(player, 0.9f, 4.9f);
            bool naRocha = ResolvePlayerRockCollisions(player, 0.9f, 4.9f);
            naCaixa = naCaixa || naRocha;

            player.reagirAColisao(player.posX - antesX, player.posZ - antesZ, vida);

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

            // Detecta aterrissagem: aplica dano pela altura da queda e inicia o tropeço se for forte
            player.anguloOlhar = g_CameraTheta;  // direção "para frente" usada no arremesso de queda alta
            player.atualizarQueda(deltaT, vida); // o dano de queda ja e aplicado dentro (sem mensagem na tela)

            // VIDA: o peso reduz a vida máxima (Health::pontosPorKg por kg).
            // PESO: mãos (mão direita + slots 1 e 2) sempre contam; a mochila (peso base + itens) só vestida.
            float pesoCarregado = maos.pesoTotal();
            if (mochila.estado == Backpack::Estado::Equipped)
                pesoCarregado += mochila.pesoTotal();
            if (jogando) // morto: a barra fica congelada
                vida.atualizar(deltaT, pesoCarregado);
        }

        // Vida totalmente bloqueada (dano + fome + peso): morreu
        if (jogando && vida.morto())
            IniciarMorte(window);
        if (g_Estado == EstadoJogo::Morto)
            g_TempoMorte += deltaT;
        if (g_Estado == EstadoJogo::Vitoria)
            g_TempoVitoria += deltaT;
        const bool modoMorte = (g_Estado == EstadoJogo::Morto);
        const bool modoVitoria = (g_Estado == EstadoJogo::Vitoria);

        // Menu inicial: nada de terreno nem personagem, so a imagem de fundo e os botoes.
        // (pula sombras, cenario e agua; tambem deixa o menu bem mais leve)
        if (g_Estado == EstadoJogo::MenuInicial)
        {
            int fw, fh;
            glfwGetFramebufferSize(window, &fw, &fh);
            glViewport(0, 0, fw, fh);
            glClearColor(0.0f, 0.0f, 0.0f, 1.0f);
            glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
            gameUI.desenhar(window, hudVida, g_Estado, g_TempoMorte, g_CausaMorte);
            glfwSwapBuffers(window);
            glfwPollEvents();
            continue;
        }

        // Rotação da cambalhota (fórmula de Rodrigues, eixo horizontal). Identidade se não está girando.
        // Usada no corpo (3ª pessoa) e na câmera/mãos (1ª pessoa).
        const float CENTRO_CORPO = 2.4f; // pivô do giro (altura do centro do corpo)
        glm::mat4 giroR(1.0f);
        if (player.giro != 0.0f)
        {
            float c = cosf(player.giro), s = sinf(player.giro);
            float ax = player.giroEixoX, az = player.giroEixoZ; // eixo horizontal (ay = 0)
            // glm é column-major: giroR[coluna][linha]
            giroR[0][0] = c + (1.0f - c) * ax * ax;
            giroR[1][0] = -s * az;
            giroR[2][0] = (1.0f - c) * ax * az;
            giroR[0][1] = s * az;
            giroR[1][1] = c;
            giroR[2][1] = -s * ax;
            giroR[0][2] = (1.0f - c) * ax * az;
            giroR[1][2] = s * ax;
            giroR[2][2] = c + (1.0f - c) * az * az;
        }

        // 3. CÂMERA
        camera.up_vector = glm::vec4(0.0f, 1.0f, 0.0f, 0.0f);
        camera.atualizar(player.posX, player.posY, player.posZ, g_CameraTheta, g_CameraPhi);
        ApplyCameraCollision(camera);
        if (camera.isPrimeiraPessoa && player.giro != 0.0f)
        {
            // a câmera gira junto com o corpo: orbita o centro do corpo e inclina a visão
            glm::vec4 piv(player.posX, player.posY + CENTRO_CORPO, player.posZ, 1.0f);
            camera.position_c = piv + giroR * (camera.position_c - piv);
            camera.view_vector = giroR * camera.view_vector;
            camera.up_vector = giroR * glm::vec4(0.0f, 1.0f, 0.0f, 0.0f);
        }
        glm::mat4 view = Matrix_Camera_View(camera.position_c, camera.view_vector, camera.up_vector);

        // Aqui executamos as operações de renderização
        glClearColor(0.9f, 0.9f, 1.0f, 1.0f);
        glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);

        glUseProgram(g_GpuProgramID);

        const float OFFSET_MODELO = 0.0f;

        float anguloCorpo = g_CameraTheta + OFFSET_MODELO;

        if (player.escalando)
            anguloCorpo = atan2f(-player.paredeNX, -player.paredeNZ) + OFFSET_MODELO;

        // Cambalhota ao tropeçar: rotação em torno de um eixo horizontal (fórmula de Rodrigues),
        // com pivô no centro do corpo
        glm::mat4 giroCorpo = Matrix_Translate(0.0f, CENTRO_CORPO, 0.0f) * giroR * Matrix_Translate(0.0f, -CENTRO_CORPO, 0.0f);

        // Morte: o corpo tomba com o pivo nos pes e fica deitado no chao
        glm::mat4 quedaMorte(1.0f);
        if (modoMorte)
        {
            float tq = std::min(1.0f, g_TempoMorte / TEMPO_QUEDA_MORTE);
            tq = tq * tq * (3.0f - 2.0f * tq); // suaviza (comeca e termina devagar)
            quedaMorte = Matrix_Translate(0.0f, ALTURA_DEITADO * tq, 0.0f) *
                         Matrix_Rotate_X((g_QuedaParaFrente ? 1.5708f : -1.5708f) * tq);
        }

        glm::mat4 model_personagem =
            Matrix_Translate(player.posX, player.posY, player.posZ) *
            giroCorpo *
            Matrix_Rotate_Y(anguloCorpo) *
            quedaMorte;

        // Camera da morte: sobe e passa a olhar para baixo, para o corpo no chao
        if (modoMorte)
        {
            auto lerp3 = [](const glm::vec3 &a, const glm::vec3 &b, float k)
            { return a + (b - a) * k; };

            float tc = std::min(1.0f, g_TempoMorte / 2.5f);
            tc = tc * tc * (3.0f - 2.0f * tc);

            glm::vec3 centro = glm::vec3(model_personagem * glm::vec4(0.0f, CENTRO_CORPO, 0.0f, 1.0f));
            float alt = 10.0f;
            glm::vec3 alvo = centro + glm::vec3(0.0f, alt, 0.0f);
            while (alt > 2.5f && CameraPointInsideSolid(alvo, 0.3f)) // teto de rocha: aproxima
            {
                alt -= 0.5f;
                alvo.y = centro.y + alt;
            }

            // topo da tela = lado da cabeca; gira bem devagar em volta do corpo
            float angCabeca = anguloCorpo + (g_QuedaParaFrente ? 0.0f : 3.14159265f) + g_TempoMorte * 0.12f;
            glm::vec3 cabeca(sinf(angCabeca), 0.0f, cosf(angCabeca));

            glm::vec3 olho = lerp3(glm::vec3(camera.position_c), alvo, tc);
            glm::vec3 dir = glm::normalize(lerp3(glm::normalize(glm::vec3(camera.view_vector)), glm::vec3(0.0f, -1.0f, 0.0f), tc));
            glm::vec3 cima = glm::normalize(lerp3(glm::vec3(0.0f, 1.0f, 0.0f), cabeca, tc));

            camera.position_c = glm::vec4(olho, 1.0f);
            camera.view_vector = glm::vec4(dir, 0.0f);
            camera.up_vector = glm::vec4(cima, 0.0f);
            view = Matrix_Camera_View(camera.position_c, camera.view_vector, camera.up_vector);
        }

        // Camera da vitoria: vai para a frente do personagem e olha para ele
        if (modoVitoria)
        {
            float tc = std::min(1.0f, g_TempoVitoria / 1.6f);
            tc = tc * tc * (3.0f - 2.0f * tc);

            glm::vec3 frente(sinf(g_CameraTheta), 0.0f, cosf(g_CameraTheta));
            glm::vec3 alvo(player.posX, player.posY + 3.0f, player.posZ);
            float dist = 8.0f;
            while (dist > 2.5f && CameraPointInsideSolid(alvo + frente * dist + glm::vec3(0.0f, 1.0f, 0.0f), 0.4f))
                dist -= 0.5f; // rocha no caminho: aproxima
            glm::vec3 olhoFim = alvo + frente * dist + glm::vec3(0.0f, 1.0f, 0.0f);

            glm::vec3 olho = g_VitoriaCamIni + (olhoFim - g_VitoriaCamIni) * tc;
            glm::vec3 mira = g_VitoriaLookIni + (alvo - g_VitoriaLookIni) * tc;
            camera.position_c = glm::vec4(olho, 1.0f);
            camera.lookat_l = glm::vec4(mira, 1.0f);
            camera.view_vector = glm::vec4(mira - olho, 0.0f);
            camera.up_vector = glm::vec4(0.0f, 1.0f, 0.0f, 0.0f);
            view = Matrix_Camera_View(camera.position_c, camera.view_vector, camera.up_vector);
        }

        // PASSO 1: mapa de sombra (câmera ortográfica no Sol)
        glm::mat4 lightVP;
        {
            glm::vec3 sun = glm::normalize(glm::vec3(0.3f, 0.8f, -1.0f)); // IGUAL ao SUN_DIR do shader
            const float R = 120.0f;                                       // meia-largura da área com sombra

            glm::mat4 lightView = Matrix_Camera_View(glm::vec4(sun * 300.0f, 1.0f),
                                                     glm::vec4(-sun, 0.0f),
                                                     glm::vec4(0.0f, 1.0f, 0.0f, 0.0f));
            // centraliza a área no jogador, "travando" no tamanho do texel (evita a sombra tremer)
            glm::vec4 cl = lightView * glm::vec4(player.posX, player.posY, player.posZ, 1.0f);
            float texel = 2.0f * R / SHADOW_RES;
            cl.x = floorf(cl.x / texel) * texel;
            cl.y = floorf(cl.y / texel) * texel;
            glm::mat4 lightProj = Matrix_Orthographic(cl.x - R, cl.x + R, cl.y - R, cl.y + R,
                                                      cl.z + 400.0f, cl.z - 400.0f);
            lightVP = lightProj * lightView;

            glUniformMatrix4fv(g_view_uniform, 1, GL_FALSE, glm::value_ptr(lightView));
            glUniformMatrix4fv(g_projection_uniform, 1, GL_FALSE, glm::value_ptr(lightProj));

            // não pode amostrar a textura em que está desenhando
            glActiveTexture(GL_TEXTURE7);
            glBindTexture(GL_TEXTURE_2D, 0);

            glBindFramebuffer(GL_FRAMEBUFFER, g_ShadowFBO);
            glViewport(0, 0, SHADOW_RES, SHADOW_RES);
            glClear(GL_DEPTH_BUFFER_BIT);
            glEnable(GL_POLYGON_OFFSET_FILL);
            glPolygonOffset(2.0f, 4.0f); // reduz "acne" de sombra
            DrawShadowCasters(model_personagem);
            glDisable(GL_POLYGON_OFFSET_FILL);

            glBindFramebuffer(GL_FRAMEBUFFER, 0);
            int fw, fh;
            glfwGetFramebufferSize(window, &fw, &fh);
            glViewport(0, 0, fw, fh);

            glBindTexture(GL_TEXTURE_2D, g_ShadowTex); // volta a ligar na unidade 7
            glUniformMatrix4fv(g_light_vp_uniform, 1, GL_FALSE, glm::value_ptr(lightVP));
        }

        float r = g_CameraDistance;
        float y = r * sin(g_CameraPhi);
        float z = r * cos(g_CameraPhi) * cos(g_CameraTheta);
        float x = r * cos(g_CameraPhi) * sin(g_CameraTheta);

        glm::vec4 camera_position_c = glm::vec4(x, y, z, 1.0f);
        glm::vec4 camera_lookat_l = glm::vec4(0.0f, 0.0f, 0.0f, 1.0f);
        glm::vec4 camera_view_vector = camera_lookat_l - camera_position_c;
        glm::vec4 camera_up_vector = glm::vec4(0.0f, 1.0f, 0.0f, 0.0f);

        glm::mat4 cam = Matrix_Camera_View(camera_position_c, camera_view_vector, camera_up_vector);

        glm::mat4 projection;

        float nearplane = -0.1f;
        float farplane = -1500.0f;

        if (g_UsePerspectiveProjection)
        {
            float field_of_view = 3.141592 / 3.0f;
            projection = Matrix_Perspective(field_of_view, g_ScreenRatio, nearplane, farplane);
        }
        else
        {
            float t = 1.5f * g_CameraDistance / 2.5f;
            float b = -t;
            float r = t * g_ScreenRatio;
            float l = -r;
            projection = Matrix_Orthographic(l, r, b, t, nearplane, farplane);
        }

        glm::mat4 model = Matrix_Identity();

        glUniformMatrix4fv(g_view_uniform, 1, GL_FALSE, glm::value_ptr(view));
        glUniformMatrix4fv(g_projection_uniform, 1, GL_FALSE, glm::value_ptr(projection));

        // Céu: cubo gigante centrado na câmera, visto por dentro
        glDisable(GL_CULL_FACE);
        glDepthMask(GL_FALSE);
        glUniform1i(g_object_id_uniform, SKY);
        glm::mat4 modelSky = Matrix_Translate(camera.position_c.x, camera.position_c.y - 200.0f, camera.position_c.z) *
                             Matrix_Scale(400.0f, 400.0f, 400.0f);
        glUniformMatrix4fv(g_model_uniform, 1, GL_FALSE, glm::value_ptr(modelSky));
        DrawVirtualObject("box");
        glDepthMask(GL_TRUE);
        glEnable(GL_CULL_FACE);

        // Desenhamos o plano do chão
        glm::mat4 modelground = Matrix_Translate(0.0f, 0.0f, 0.0f) * Matrix_Scale(
                                                                         GROUND_DEFAULT_SX,
                                                                         GROUND_DEFAULT_SY,
                                                                         GROUND_DEFAULT_SZ);
        glUniformMatrix4fv(g_model_uniform, 1, GL_FALSE, glm::value_ptr(modelground));
        glUniform1i(g_object_id_uniform, PLANE);
        DrawVirtualObject("the_plane");

        glUniformMatrix4fv(g_model_uniform, 1, GL_FALSE, glm::value_ptr(model_personagem));

        if (!camera.isPrimeiraPessoa || modoMorte || modoVitoria)
        {
            glUniform1i(g_object_id_uniform, CHARACTER_BODY);
            DrawVirtualObject("the_peakchar_body");

            glUniform1i(g_object_id_uniform, CHARACTER_CLOTHES);
            DrawVirtualObject("the_peakchar_clothes");

            glUniform1i(g_object_id_uniform, CHARACTER_HEAD);
            DrawVirtualObject("the_peakchar_head");

            glUniform1i(g_object_id_uniform, CHARACTER_HAT);
            DrawVirtualObject("the_peakchar_hat");

            if (const Item *it = maos.itemNaMao())
                DesenharItemNaMao(*it, false, model_personagem, 0.0f);
        }
        else
        {

            glm::mat4 base =
                Matrix_Translate(camera.position_c.x, camera.position_c.y, camera.position_c.z) *
                giroR * // mãos acompanham a cambalhota da câmera
                Matrix_Rotate_Y(g_CameraTheta) *
                Matrix_Rotate_X(-g_CameraPhi);

            glm::mat4 centraliza = Matrix_Translate(1.5f, -2.6f, 0.62f);

            float anim = 0.0f;
            if (player.escalando)
                anim = sinf((float)glfwGetTime() * 6.0f) * 0.25f;

            glUniform1i(g_object_id_uniform, HAND);

            const float ANGULO_MAO = 1.5708f;
            float escalaMao = 0.7f;

            glm::mat4 maoD = base *
                             Matrix_Translate(-0.6f, -0.5f + anim, 1.0f) *
                             Matrix_Rotate_Y(ANGULO_MAO) *
                             Matrix_Scale(escalaMao, escalaMao, escalaMao) *
                             centraliza;
            glUniformMatrix4fv(g_model_uniform, 1, GL_FALSE, glm::value_ptr(maoD));
            DrawVirtualObject("BODY.004");

            glm::mat4 maoE = base *
                             Matrix_Translate(0.6f, -0.5f - anim, 1.0f) *
                             Matrix_Scale(-escalaMao, escalaMao, escalaMao) *
                             Matrix_Rotate_Y(ANGULO_MAO) *
                             centraliza;
            glUniformMatrix4fv(g_model_uniform, 1, GL_FALSE, glm::value_ptr(maoE));
            glFrontFace(GL_CW);
            DrawVirtualObject("BODY.004");
            glFrontFace(GL_CCW);

            if (const Item *it = maos.itemNaMao())
                DesenharItemNaMao(*it, true, base, anim);
        }

        // Desenhamos as rochas
        glUniform1i(g_object_id_uniform, ROCK);

        for (const RockObject &r : g_Rocks)
        {
            glm::mat4 model_rock =
                Matrix_Translate(r.pos.x, r.pos.y, r.pos.z) *
                Matrix_Scale(r.scale.x, r.scale.y, r.scale.z);

            glUniformMatrix4fv(g_model_uniform, 1, GL_FALSE, glm::value_ptr(model_rock));
            DrawVirtualObject(r.mesh_name.c_str());
        }

        // Desenhamos as palmeiras
        for (const PalmObject &pm : g_Palms)
        {
            glm::mat4 m = Matrix_Translate(pm.pos.x, pm.pos.y, pm.pos.z) *
                          Matrix_Rotate_Y(pm.rotY) *
                          Matrix_Scale(pm.scale, pm.scale, pm.scale);
            glUniformMatrix4fv(g_model_uniform, 1, GL_FALSE, glm::value_ptr(m));

            glUniform1i(g_object_id_uniform, PALM_TRUNK);
            DrawVirtualObject((pm.mesh + "_trunk").c_str());

            glDisable(GL_CULL_FACE); // a folha é de dupla face
            glUniform1i(g_object_id_uniform, PALM_LEAF);
            DrawVirtualObject((pm.mesh + "_leaves").c_str());
            glEnable(GL_CULL_FACE);
        }

        // Desenhamos as caixas (cubos) da cena virtual
        for (const BoxObject &b : g_Boxes)
        {
            if (b.type == COLLIDER_ONLY)
                continue;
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
            else if (!camera.isPrimeiraPessoa || modoMorte || modoVitoria)
                modelMochila = mochila.modeloEquipada(model_personagem);
            else
                desenhaMochila = false;

            if (desenhaMochila)
            {
                glUniform1i(g_object_id_uniform, BACKPACK);
                glUniformMatrix4fv(g_model_uniform, 1, GL_FALSE, glm::value_ptr(modelMochila));
                for (const char *n : {"bag", "sleepingbag", "Plane.004"})
                    DrawVirtualObjectMaterials(n);
            }
        }

        // Mochilas extras do mapa (sempre no chão/props)
        for (Backpack &b : mochilasExtras)
        {
            glUniform1i(g_object_id_uniform, BACKPACK);
            glUniformMatrix4fv(g_model_uniform, 1, GL_FALSE, glm::value_ptr(b.modeloNoChao()));
            for (const char *n : {"bag", "sleepingbag", "Plane.004"})
                DrawVirtualObjectMaterials(n);
        }

        // Desenhando as maçãs (delegado para food.h)
        sistemaMacas.desenhar(g_model_uniform, g_object_id_uniform, APPLE, "apple_whole", DrawVirtualObject);

        // Kits de primeiros socorros (cada shape com a cor Kd do seu material)
        sistemaKits.desenhar(g_model_uniform, g_object_id_uniform, MEDKIT, DrawVirtualObjectMaterials);

        // Fogueira no topo da montanha (cor vem do material; chamas brilham no shader)
        if (!g_FogueiraFormas.empty())
        {
            glm::mat4 mFog = Matrix_Translate(g_FogueiraPos.x,
                                              g_FogueiraPos.y - g_FogueiraBaseY * FOGUEIRA_ESCALA,
                                              g_FogueiraPos.z) *
                             Matrix_Scale(FOGUEIRA_ESCALA, FOGUEIRA_ESCALA, FOGUEIRA_ESCALA);
            glUniform1i(g_object_id_uniform, FOGUEIRA);
            glUniform1f(g_time_uniform, tempoAtual);
            glUniformMatrix4fv(g_model_uniform, 1, GL_FALSE, glm::value_ptr(mFog));
            for (const std::string &nome : g_FogueiraFormas)
                DrawVirtualObjectMaterials(nome.c_str());
        }

        // Água rasa cobrindo o chão (transparente: vem depois de tudo que é opaco)
        {
            GLboolean blendAntes = glIsEnabled(GL_BLEND);
            glEnable(GL_BLEND);
            glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
            glDepthMask(GL_FALSE);

            glUniform1i(g_object_id_uniform, WATER);
            glUniform1f(g_time_uniform, tempoAtual);

            glm::mat4 mAgua = Matrix_Translate(0.0f, WATER_Y, 0.0f) *
                              Matrix_Scale(GROUND_DEFAULT_SX, 1.0f, GROUND_DEFAULT_SZ);
            glUniformMatrix4fv(g_model_uniform, 1, GL_FALSE, glm::value_ptr(mAgua));
            DrawVirtualObject("the_plane");

            glDepthMask(GL_TRUE);
            if (!blendAntes)
                glDisable(GL_BLEND);
        }

        DesenharFumacaFogueira(tempoAtual); // por ultimo: translucida
        if (!modoVitoria)
            DrawWindStreaks(vento, player);

        if (g_Estado == EstadoJogo::Jogando)
        {
            TextRendering_ShowFramesPerSecond(window);
            hudVida.desenhar(window, vida, deltaT);
            std::string dica;
            if (!menuMochila.aberto && !maos.segurandoLivre())
            {
                int idxDica;
                int alvoDica = AlvoMirado(idxDica);
                if (alvoDica == 1)
                    dica = "[F] Pegar Maca";
                else if (alvoDica == 2)
                    dica = "[F] Pegar Kit de Socorro";
            }
            // Fogueira ao alcance: F encerra o jogo com a vitoria
            if (dica.empty() && !menuMochila.aberto && player.isNoChao && !player.escalando && PertoDaFogueira())
                dica = "[F] Descansar na Fogueira";
            // Mochila no chao ao alcance: mesma dica das macas (F abre a roda da mochila)
            if (dica.empty() && !menuMochila.aberto && player.isNoChao && !player.escalando &&
                mochila.estado != Backpack::Estado::Equipped)
            {
                bool perto = mochila.jogadorPerto(player.posX, player.posY, player.posZ);
                for (Backpack &b : mochilasExtras) // sem const: nao sei se jogadorPerto() e const
                    perto = perto || b.jogadorPerto(player.posX, player.posY, player.posZ);
                if (perto)
                    dica = "[F] Pegar Mochila";
            }
            hudItens.desenhar(window, hudVida, maos, mochila, menuMochila, dica,
                              g_MsgTempo > 0.0f ? g_MsgHud : std::string());

            // Coordenadas atuais do personagem temporario
            std::string coordenadas =
                "X: " + std::to_string(player.posX) +
                " | Y: " + std::to_string(player.posY) +
                " | Z: " + std::to_string(player.posZ);

            TextRendering_PrintString(window, coordenadas, -0.95f, 0.75f, 1.0f);
        }

        // Menu inicial / pausa / tela de morte (por cima de tudo)
        gameUI.desenhar(window, hudVida, g_Estado,
                        g_Estado == EstadoJogo::Vitoria ? g_TempoVitoria : g_TempoMorte, g_CausaMorte);

        glfwSwapBuffers(window);
        glfwPollEvents();
    }

    glfwTerminate();
    return 0;
}

// Função que carrega uma imagem para ser utilizada como textura
void LoadTextureImage(const char *filename)
{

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

    GLuint texture_id;
    GLuint sampler_id;
    glGenTextures(1, &texture_id);
    glGenSamplers(1, &sampler_id);

    glSamplerParameteri(sampler_id, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
    glSamplerParameteri(sampler_id, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);

    glSamplerParameteri(sampler_id, GL_TEXTURE_MIN_FILTER, GL_LINEAR_MIPMAP_LINEAR);
    glSamplerParameteri(sampler_id, GL_TEXTURE_MAG_FILTER, GL_LINEAR);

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

void DrawVirtualObject(const char *object_name)
{
    glBindVertexArray(g_VirtualScene[object_name].vertex_array_object_id);

    glm::vec3 bbox_min = g_VirtualScene[object_name].bbox_min;
    glm::vec3 bbox_max = g_VirtualScene[object_name].bbox_max;
    glUniform4f(g_bbox_min_uniform, bbox_min.x, bbox_min.y, bbox_min.z, 1.0f);
    glUniform4f(g_bbox_max_uniform, bbox_max.x, bbox_max.y, bbox_max.z, 1.0f);

    glDrawElements(
        g_VirtualScene[object_name].rendering_mode,
        g_VirtualScene[object_name].num_indices,
        GL_UNSIGNED_INT,
        (void *)(g_VirtualScene[object_name].first_index * sizeof(GLuint)));

    glBindVertexArray(0);
}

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

void LoadShadersFromFiles()
{
    GLuint vertex_shader_id = LoadShader_Vertex("../../src/shader_vertex.glsl");
    GLuint fragment_shader_id = LoadShader_Fragment("../../src/shader_fragment.glsl");

    if (g_GpuProgramID != 0)
        glDeleteProgram(g_GpuProgramID);

    g_GpuProgramID = CreateGpuProgram(vertex_shader_id, fragment_shader_id);

    g_model_uniform = glGetUniformLocation(g_GpuProgramID, "model");
    g_view_uniform = glGetUniformLocation(g_GpuProgramID, "view");
    g_projection_uniform = glGetUniformLocation(g_GpuProgramID, "projection");
    g_object_id_uniform = glGetUniformLocation(g_GpuProgramID, "object_id");
    g_bbox_min_uniform = glGetUniformLocation(g_GpuProgramID, "bbox_min");
    g_bbox_max_uniform = glGetUniformLocation(g_GpuProgramID, "bbox_max");
    g_material_kd_uniform = glGetUniformLocation(g_GpuProgramID, "material_kd");
    g_wind_alpha_uniform = glGetUniformLocation(g_GpuProgramID, "wind_alpha");
    g_time_uniform = glGetUniformLocation(g_GpuProgramID, "time");
    g_light_vp_uniform = glGetUniformLocation(g_GpuProgramID, "light_vp");

    glUseProgram(g_GpuProgramID);
    glUniform1i(glGetUniformLocation(g_GpuProgramID, "TextureImage0"), 0);
    glUniform1i(glGetUniformLocation(g_GpuProgramID, "TextureImage1"), 1);
    glUniform1i(glGetUniformLocation(g_GpuProgramID, "TextureImage2"), 2);
    glUniform1i(glGetUniformLocation(g_GpuProgramID, "TextureImage3"), 3);
    glUniform1i(glGetUniformLocation(g_GpuProgramID, "TextureImage4"), 4);
    glUniform1i(glGetUniformLocation(g_GpuProgramID, "TextureImage5"), 5);
    glUniform1i(glGetUniformLocation(g_GpuProgramID, "TextureImage6"), 6);
    glUniform1i(glGetUniformLocation(g_GpuProgramID, "ShadowMap"), 7);
    glUseProgram(0);
}

void PushMatrix(glm::mat4 M)
{
    g_MatrixStack.push(M);
}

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

void ComputeNormals(ObjModel *model)
{
    if (!model->attrib.normals.empty())
        return;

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

    for (const unsigned int &sgroup : sgroup_ids)
    {
        std::vector<int> num_triangles_per_vertex(num_vertices, 0);
        std::vector<glm::vec4> vertex_normals(num_vertices, glm::vec4(0.0f, 0.0f, 0.0f, 0.0f));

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

        const float minval = std::numeric_limits<float>::lowest();
        const float maxval = std::numeric_limits<float>::max();

        glm::vec3 bbox_min = glm::vec3(maxval, maxval, maxval);
        glm::vec3 bbox_max = glm::vec3(minval, minval, minval);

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
                model_coefficients.push_back(vx);
                model_coefficients.push_back(vy);
                model_coefficients.push_back(vz);
                model_coefficients.push_back(1.0f);

                bbox_min.x = std::min(bbox_min.x, vx);
                bbox_min.y = std::min(bbox_min.y, vy);
                bbox_min.z = std::min(bbox_min.z, vz);
                bbox_max.x = std::max(bbox_max.x, vx);
                bbox_max.y = std::max(bbox_max.y, vy);
                bbox_max.z = std::max(bbox_max.z, vz);

                if (idx.normal_index != -1)
                {
                    const float nx = model->attrib.normals[3 * idx.normal_index + 0];
                    const float ny = model->attrib.normals[3 * idx.normal_index + 1];
                    const float nz = model->attrib.normals[3 * idx.normal_index + 2];
                    normal_coefficients.push_back(nx);
                    normal_coefficients.push_back(ny);
                    normal_coefficients.push_back(nz);
                    normal_coefficients.push_back(0.0f);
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
        theobject.first_index = first_index;
        theobject.num_indices = last_index - first_index + 1;
        theobject.rendering_mode = GL_TRIANGLES;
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
    GLuint location = 0;
    GLint number_of_dimensions = 4;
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
        location = 1;
        number_of_dimensions = 4;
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
        location = 2;
        number_of_dimensions = 2;
        glVertexAttribPointer(location, number_of_dimensions, GL_FLOAT, GL_FALSE, 0, 0);
        glEnableVertexAttribArray(location);
        glBindBuffer(GL_ARRAY_BUFFER, 0);
    }

    GLuint indices_id;
    glGenBuffers(1, &indices_id);

    glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, indices_id);
    glBufferData(GL_ELEMENT_ARRAY_BUFFER, indices.size() * sizeof(GLuint), NULL, GL_STATIC_DRAW);
    glBufferSubData(GL_ELEMENT_ARRAY_BUFFER, 0, indices.size() * sizeof(GLuint), indices.data());

    glBindVertexArray(0);
}

bool ResolvePlayerBoxCollisions(Player &player, float radius, float height)
{
    bool landed = false;

    for (const BoxObject &b : g_Boxes)
    {
        float minX = b.pos.x - b.scale.x / 2, maxX = b.pos.x + b.scale.x / 2;
        float minY = b.pos.y, maxY = b.pos.y + b.scale.y;
        float minZ = b.pos.z - b.scale.z / 2, maxZ = b.pos.z + b.scale.z / 2;

        float pMinY = player.posY, pMaxY = player.posY + height;

        if (pMaxY <= minY || pMinY >= maxY)
            continue;

        float cx = std::min(std::max(player.posX, minX), maxX);
        float cz = std::min(std::max(player.posZ, minZ), maxZ);
        float dx = player.posX - cx;
        float dz = player.posZ - cz;
        float dist = std::sqrt(dx * dx + dz * dz);

        if (dist >= radius)
            continue;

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
            t.a = r.pos + o.tris[i] * r.scale;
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
    }
}

static glm::vec3 ClosestPointOnTriangle(const glm::vec3 &p, const Tri &t)
{
    glm::vec3 ab = t.b - t.a, ac = t.c - t.a, ap = p - t.a;
    float d1 = glm::dot(ab, ap), d2 = glm::dot(ac, ap);
    if (d1 <= 0.0f && d2 <= 0.0f)
        return t.a;

    glm::vec3 bp = p - t.b;
    float d3 = glm::dot(ab, bp), d4 = glm::dot(ac, bp);
    if (d3 >= 0.0f && d4 <= d3)
        return t.b;

    float vc = d1 * d4 - d3 * d2;
    if (vc <= 0.0f && d1 >= 0.0f && d3 <= 0.0f)
        return t.a + ab * (d1 / (d1 - d3));

    glm::vec3 cp = p - t.c;
    float d5 = glm::dot(ab, cp), d6 = glm::dot(ac, cp);
    if (d6 >= 0.0f && d5 <= d6)
        return t.c;

    float vb = d5 * d2 - d1 * d6;
    if (vb <= 0.0f && d2 >= 0.0f && d6 <= 0.0f)
        return t.a + ac * (d2 / (d2 - d6));

    float va = d3 * d6 - d5 * d4;
    if (va <= 0.0f && (d4 - d3) >= 0.0f && (d5 - d6) >= 0.0f)
        return t.b + (t.c - t.b) * ((d4 - d3) / ((d4 - d3) + (d5 - d6)));

    float denom = 1.0f / (va + vb + vc);
    return t.a + ab * (vb * denom) + ac * (vc * denom);
}

static bool PlayerNearRock(const Player &p, const RockObject &r, float radius, float height, float margin)
{
    return !(p.posX + radius + margin < r.bmin.x || p.posX - radius - margin > r.bmax.x ||
             p.posY + height + margin < r.bmin.y || p.posY - margin > r.bmax.y ||
             p.posZ + radius + margin < r.bmin.z || p.posZ - radius - margin > r.bmax.z);
}

bool ResolvePlayerRockCollisions(Player &p, float radius, float height)
{
    bool landed = false;
    const float offs[3] = {radius, height * 0.5f, height - radius};

    // normal do chão (usada p/ deslizar em ladeiras durante o tropeço); padrão = plano
    p.chaoNX = 0.0f;
    p.chaoNY = 1.0f;
    p.chaoNZ = 0.0f;
    float melhorDistChao = std::numeric_limits<float>::max();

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

                    if (n.y > 0.7f)
                    {
                        p.posY += pen / n.y;
                        landed = true;
                        if (k == 0 && dist < melhorDistChao) // esfera dos pés
                        {
                            melhorDistChao = dist;
                            p.chaoNX = n.x;
                            p.chaoNY = n.y;
                            p.chaoNZ = n.z;
                        }
                    }
                    else if (n.y < -0.7f)
                    {
                        p.posY -= pen / (-n.y);
                        if (p.velocidadeY > 0.0f)
                            p.velocidadeY = 0.0f;
                    }
                    else
                    {
                        float hl2 = n.x * n.x + n.z * n.z;
                        p.posX += n.x * pen / hl2;
                        p.posZ += n.z * pen / hl2;
                    }
                }
        }
    return landed;
}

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
                if (std::fabs(n.y) > 0.7f)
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

void BuildHemisphereRockAndAddToVirtualScene(
    const char *name,
    float radius,
    float height_scale,
    float noise_amp,
    float seed,
    int rings,
    int sides)
{
    if (rings < 3)
        rings = 3;
    if (sides < 6)
        sides = 6;
    const float PI = 3.14159265358979323846f;

    std::vector<std::vector<glm::vec3>> grid(rings + 1, std::vector<glm::vec3>(sides));

    for (int r = 0; r <= rings; ++r)
    {
        float t = (float)r / (float)rings;
        float phi = t * (PI * 0.5f);

        float ring_r = (r == rings) ? (radius * 0.08f) : (radius * cosf(phi));
        float base_y = radius * height_scale * sinf(phi);

        for (int s = 0; s < sides; ++s)
        {
            float theta = (2.0f * PI * s) / (float)sides;

            float n1 = sinf(theta * 3.0f + phi * 2.5f + seed * 1.7f);
            float n2 = cosf(theta * 5.0f - phi * 3.0f + seed * 2.3f);
            float n3 = sinf(theta * 2.0f + phi * 4.0f - seed * 1.1f);
            float disp = 1.0f + noise_amp * (0.50f * n1 + 0.30f * n2 + 0.20f * n3);

            float rr = ring_r * disp;
            float x = rr * cosf(theta);
            float z = rr * sinf(theta);

            float y = (r == 0) ? 0.0f : (base_y * (1.0f + noise_amp * 0.35f * n2));

            grid[r][s] = glm::vec3(x, y, z);
        }
    }

    glm::vec3 bottom_center(0.0f);
    glm::vec3 top_center(0.0f);
    for (int s = 0; s < sides; ++s)
    {
        bottom_center += grid[0][s];
        top_center += grid[rings][s];
    }
    bottom_center /= (float)sides;
    top_center /= (float)sides;
    top_center.y += radius * height_scale * 0.03f;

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
        positions.push_back(a);
        texcoords.push_back(uva);
        positions.push_back(b);
        texcoords.push_back(uvb);
        positions.push_back(c);
        texcoords.push_back(uvc);
        indices.push_back(idx);
        indices.push_back(idx + 1);
        indices.push_back(idx + 2);
    };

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

    for (int s = 0; s < sides; ++s)
    {
        int next = (s + 1) % sides;
        add_outward_tri(bottom_center, grid[0][s], grid[0][next],
                        {0.5f, 0.5f}, {0.0f, 0.0f}, {1.0f, 0.0f},
                        glm::vec3(0.0f, -1.0f, 0.0f));
    }

    for (int s = 0; s < sides; ++s)
    {
        int next = (s + 1) % sides;
        add_outward_tri(top_center, grid[rings][s], grid[rings][next],
                        {0.5f, 0.5f}, {0.0f, 1.0f}, {1.0f, 1.0f},
                        glm::vec3(0.0f, 1.0f, 0.0f));
    }

    std::vector<GLfloat> model_coefficients, normal_coefficients, texture_coefficients;
    glm::vec3 bbox_min(std::numeric_limits<float>::infinity());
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

void BuildPointedEllipsoidRockAndAddToVirtualScene(
    const char *name,
    glm::vec3 radii,
    float sharpness,
    float noise_amp,
    float seed,
    int rings,
    int sides)
{
    if (rings < 4)
        rings = 4;
    if (sides < 6)
        sides = 6;
    const float PI = 3.14159265358979323846f;

    int inner_rings = rings - 1;
    std::vector<std::vector<glm::vec3>> grid(inner_rings, std::vector<glm::vec3>(sides));

    for (int r = 0; r < inner_rings; ++r)
    {
        float frac = (float)(r + 1) / (float)rings;
        float t = -1.0f + 2.0f * frac;

        float base_profile = sqrtf(std::max(0.0f, 1.0f - t * t));

        float pinch = 1.0f - sharpness * powf(fabsf(t), 1.6f);
        float profile = base_profile * std::max(0.15f, pinch);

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

    glm::vec3 bottom_pole(
        noise_amp * 0.5f * sinf(-2.2f + seed),
        -radii.y * (1.0f + sharpness * 0.12f),
        noise_amp * 0.5f * cosf(-1.9f - seed));
    glm::vec3 top_pole(
        noise_amp * 0.5f * sinf(2.2f + seed),
        radii.y * (1.0f + sharpness * 0.12f),
        noise_amp * 0.5f * cosf(1.9f - seed));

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
        positions.push_back(a);
        texcoords.push_back(uva);
        positions.push_back(b);
        texcoords.push_back(uvb);
        positions.push_back(c);
        texcoords.push_back(uvc);
        indices.push_back(idx);
        indices.push_back(idx + 1);
        indices.push_back(idx + 2);
    };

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

    for (int s = 0; s < sides; ++s)
    {
        int next = (s + 1) % sides;
        glm::vec3 mid = (bottom_pole + grid[0][s] + grid[0][next]) / 3.0f;
        add_outward_tri(bottom_pole, grid[0][s], grid[0][next],
                        {0.5f, 0.0f}, {(float)s / sides, 1.0f / rings}, {(float)(s + 1) / sides, 1.0f / rings},
                        mid);
    }

    int last = inner_rings - 1;
    for (int s = 0; s < sides; ++s)
    {
        int next = (s + 1) % sides;
        glm::vec3 mid = (top_pole + grid[last][s] + grid[last][next]) / 3.0f;
        add_outward_tri(top_pole, grid[last][s], grid[last][next],
                        {0.5f, 1.0f}, {(float)s / sides, 1.0f - 1.0f / rings}, {(float)(s + 1) / sides, 1.0f - 1.0f / rings},
                        mid);
    }

    std::vector<GLfloat> model_coefficients, normal_coefficients, texture_coefficients;
    glm::vec3 bbox_min(std::numeric_limits<float>::infinity());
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

void BuildIrregularPyramidRockAndAddToVirtualScene(
    const char *name,
    float base_radius,
    float height,
    bool invertida,
    float noise_amp,
    float tip_roundness,
    float seed,
    int sides)
{
    if (sides < 4)
        sides = 4;
    const float PI = 3.14159265358979323846f;

    float t_y[3] = {0.0f, 0.55f, 1.0f};
    float t_r[3];

    if (!invertida)
    {
        t_r[0] = 1.0f;
        t_r[1] = 0.58f;
        t_r[2] = tip_roundness;
    }
    else
    {
        t_r[0] = tip_roundness;
        t_r[1] = 0.58f;
        t_r[2] = 1.0f;
    }

    glm::vec2 tip_shift(
        noise_amp * 0.8f * sinf(seed * 1.7f),
        noise_amp * 0.8f * cosf(seed * 2.3f));

    glm::vec3 ring[3][16];
    if (sides > 16)
        sides = 16;

    for (int layer = 0; layer < 3; ++layer)
    {
        float y = t_y[layer] * height;
        float shift_factor = invertida ? (1.0f - t_y[layer]) : t_y[layer];

        for (int i = 0; i < sides; ++i)
        {
            float ang = (2.0f * PI * i) / (float)sides;

            float irreg = 1.0f + 0.20f * sinf(2.0f * ang + seed + layer * 0.9f) + 0.12f * cosf(3.0f * ang - seed * 1.5f);

            float r = base_radius * t_r[layer] * irreg;

            float x = r * cosf(ang) + tip_shift.x * shift_factor;
            float z = r * sinf(ang) + tip_shift.y * shift_factor;
            float dy = noise_amp * 0.25f * sinf(ang * 2.0f + seed + layer);

            float final_y = (layer == 0) ? 0.0f : (y + dy);

            ring[layer][i] = glm::vec3(x, final_y, z);
        }
    }

    glm::vec3 bottom_center(0.0f);
    glm::vec3 top_center(0.0f);
    for (int i = 0; i < sides; ++i)
    {
        bottom_center += ring[0][i];
        top_center += ring[2][i];
    }
    bottom_center /= (float)sides;
    top_center /= (float)sides;

    if (!invertida)
        top_center.y += height * 0.06f;
    else
        bottom_center.y -= height * 0.04f;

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
        positions.push_back(a);
        texcoords.push_back(uva);
        positions.push_back(b);
        texcoords.push_back(uvb);
        positions.push_back(c);
        texcoords.push_back(uvc);
        indices.push_back(idx);
        indices.push_back(idx + 1);
        indices.push_back(idx + 2);
    };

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

    for (int i = 0; i < sides; ++i)
    {
        int next = (i + 1) % sides;
        add_outward_tri(
            bottom_center, ring[0][i], ring[0][next],
            {0.5f, 0.5f}, {0.0f, 0.0f}, {1.0f, 0.0f},
            glm::vec3(0.0f, -1.0f, 0.0f));
    }

    for (int i = 0; i < sides; ++i)
    {
        int next = (i + 1) % sides;
        add_outward_tri(
            top_center, ring[2][i], ring[2][next],
            {0.5f, 0.5f}, {0.0f, 1.0f}, {1.0f, 1.0f},
            glm::vec3(0.0f, 1.0f, 0.0f));
    }

    std::vector<GLfloat> model_coefficients;
    std::vector<GLfloat> normal_coefficients;
    std::vector<GLfloat> texture_coefficients;

    glm::vec3 bbox_min(std::numeric_limits<float>::infinity());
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

void BuildBoxAndAddToVirtualScene(const char *name)
{
    std::vector<GLuint> indices;
    std::vector<float> pos, nor, uv;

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
    addFace({-h, 0, h}, {h, 0, h}, {h, 1, h}, {-h, 1, h}, {0, 0, 1});
    addFace({h, 0, -h}, {-h, 0, -h}, {-h, 1, -h}, {h, 1, -h}, {0, 0, -1});
    addFace({h, 0, h}, {h, 0, -h}, {h, 1, -h}, {h, 1, h}, {1, 0, 0});
    addFace({-h, 0, -h}, {-h, 0, h}, {-h, 1, h}, {-h, 1, -h}, {-1, 0, 0});
    addFace({-h, 1, h}, {h, 1, h}, {h, 1, -h}, {-h, 1, -h}, {0, 1, 0});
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

static void UploadMesh(const char *name, const std::vector<glm::vec3> &P, const std::vector<glm::vec3> &N,
                       const std::vector<glm::vec2> &UV, const std::vector<GLuint> &I)
{
    std::vector<float> pos, nor, uv;
    glm::vec3 bmin(1e9f), bmax(-1e9f);
    for (size_t i = 0; i < P.size(); ++i)
    {
        pos.insert(pos.end(), {P[i].x, P[i].y, P[i].z, 1.0f});
        nor.insert(nor.end(), {N[i].x, N[i].y, N[i].z, 0.0f});
        uv.insert(uv.end(), {UV[i].x, UV[i].y});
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
    glBufferData(GL_ELEMENT_ARRAY_BUFFER, I.size() * sizeof(GLuint), I.data(), GL_STATIC_DRAW);
    glBindVertexArray(0);

    SceneObject obj;
    obj.name = name;
    obj.first_index = 0;
    obj.num_indices = I.size();
    obj.rendering_mode = GL_TRIANGLES;
    obj.vertex_array_object_id = vao;
    obj.bbox_min = bmin;
    obj.bbox_max = bmax;
    g_VirtualScene[name] = obj;
}

// Gera name+"_trunk" e name+"_leaves"
void BuildPalmAndAddToVirtualScene(const char *name, float height, float lean, int fronds, float frondLen, float seed)
{
    const float PI = 3.14159265f, PI2 = 6.2831853f;
    g_PalmHeight[name] = height;

    // linha central do tronco (curvada), t em [0,1]
    auto center = [&](float t)
    {
        return glm::vec3(lean * t * t + 0.12f * (sinf(t * 5.0f + seed) - sinf(seed)), height * t, 0.0f);
    };

    auto addNormals = [](const std::vector<glm::vec3> &P, const std::vector<GLuint> &I)
    {
        std::vector<glm::vec3> N(P.size(), glm::vec3(0.0f));
        for (size_t t = 0; t < I.size(); t += 3)
        {
            glm::vec3 fn = glm::cross(P[I[t + 1]] - P[I[t]], P[I[t + 2]] - P[I[t]]);
            for (int k = 0; k < 3; ++k)
                N[I[t + k]] += fn;
        }
        for (glm::vec3 &n : N)
            n = glm::length(n) > 1e-8f ? glm::normalize(n) : glm::vec3(0, 1, 0);
        return N;
    };

    g_PalmTopLocal[name] = center(0.9f); // onde ficam as maçãs (quase no topo)

    // ---------- TRONCO ----------
    {
        const int S = 14, SIDES = 10;
        std::vector<glm::vec3> P;
        std::vector<glm::vec2> UV;
        std::vector<GLuint> I;

        for (int j = 0; j <= S; ++j)
        {
            float t = (float)j / S;
            glm::vec3 c = center(t);
            float r = (0.65f - 0.30f * t) * (1.0f + 0.6f * powf(1.0f - t, 8.0f)); // base alargada
            for (int i = 0; i < SIDES; ++i)
            {
                float a = PI2 * i / SIDES;
                P.push_back(c + glm::vec3(r * cosf(a), 0.0f, r * sinf(a)));
                UV.push_back({(float)i / SIDES, t * height});
            }
        }
        for (int j = 0; j < S; ++j)
            for (int i = 0; i < SIDES; ++i)
            {
                int n = (i + 1) % SIDES;
                GLuint a = j * SIDES + i, b = j * SIDES + n, c = (j + 1) * SIDES + n, d = (j + 1) * SIDES + i;
                float am = PI2 * (i + 0.5f) / SIDES;
                glm::vec3 want(cosf(am), 0.0f, sinf(am));
                GLuint tri[2][3] = {{a, b, c}, {a, c, d}};
                for (auto &tr : tri)
                {
                    glm::vec3 fn = glm::cross(P[tr[1]] - P[tr[0]], P[tr[2]] - P[tr[0]]);
                    if (glm::dot(fn, want) < 0.0f) // garante a face voltada para fora
                        std::swap(tr[1], tr[2]);
                    I.insert(I.end(), {tr[0], tr[1], tr[2]});
                }
            }
        UploadMesh((std::string(name) + "_trunk").c_str(), P, addNormals(P, I), UV, I);
    }

    // ---------- FOLHAS (faixas em Bézier cúbica) ----------
    {
        const int K = 10;
        std::vector<glm::vec3> P;
        std::vector<glm::vec2> UV;
        std::vector<GLuint> I;
        glm::vec3 top = center(1.0f) + glm::vec3(0.0f, 0.2f, 0.0f);
        glm::vec3 up(0, 1, 0);

        for (int f = 0; f < fronds; ++f)
        {
            float phi = PI2 * f / fronds + 0.5f * sinf(seed * 3.1f + f * 2.3f);
            float L = frondLen * (0.85f + 0.3f * (0.5f + 0.5f * sinf(seed + f * 4.7f)));
            float lift = 0.35f + 0.5f * (0.5f + 0.5f * sinf(f * 1.9f + seed));
            glm::vec3 d(cosf(phi), 0.0f, sinf(phi));
            glm::vec3 side(-d.z, 0.0f, d.x);

            glm::vec3 P0 = top;
            glm::vec3 P1 = top + d * (0.30f * L) + up * (0.50f * L * lift);
            glm::vec3 P2 = top + d * (0.70f * L) + up * (0.55f * L * lift);
            glm::vec3 P3 = top + d * (0.95f * L) + up * (L * (0.5f * lift - 0.35f)); // ponta cai

            GLuint base = (GLuint)P.size();
            for (int k = 0; k <= K; ++k)
            {
                float t = (float)k / K, u = 1.0f - t;
                glm::vec3 c = u * u * u * P0 + 3.0f * u * u * t * P1 + 3.0f * u * t * t * P2 + t * t * t * P3;
                float w = 0.14f * L * sinf(PI * powf(t, 0.75f)); // largura da folha
                P.push_back(c - side * w + glm::vec3(0, -0.35f * w, 0));
                UV.push_back({0.0f, t});
                P.push_back(c);
                UV.push_back({0.5f, t});
                P.push_back(c + side * w + glm::vec3(0, -0.35f * w, 0));
                UV.push_back({1.0f, t});
            }
            for (int k = 0; k < K; ++k)
                for (int col = 0; col < 2; ++col)
                {
                    GLuint a = base + 3 * k + col, b = base + 3 * k + col + 1;
                    GLuint c = base + 3 * (k + 1) + col + 1, e = base + 3 * (k + 1) + col;
                    GLuint tri[2][3] = {{a, b, c}, {a, c, e}};
                    for (auto &tr : tri)
                    {
                        glm::vec3 fn = glm::cross(P[tr[1]] - P[tr[0]], P[tr[2]] - P[tr[0]]);
                        if (glm::dot(fn, up) < 0.0f)
                            std::swap(tr[1], tr[2]);
                        I.insert(I.end(), {tr[0], tr[1], tr[2]});
                    }
                }
        }
        UploadMesh((std::string(name) + "_leaves").c_str(), P, addNormals(P, I), UV, I);
    }
}

GLuint LoadShader_Vertex(const char *filename)
{
    GLuint vertex_shader_id = glCreateShader(GL_VERTEX_SHADER);
    LoadShader(filename, vertex_shader_id);
    return vertex_shader_id;
}

GLuint LoadShader_Fragment(const char *filename)
{
    GLuint fragment_shader_id = glCreateShader(GL_FRAGMENT_SHADER);
    LoadShader(filename, fragment_shader_id);
    return fragment_shader_id;
}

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
        return 0.5f * std::sin(q.x + std::sin(q.z * 1.3f)) * std::sin(q.y * 1.1f + std::sin(q.x * 0.9f)) + 0.3f * std::sin(q.z * 2.3f + q.x * 1.7f) * std::sin(q.y * 2.9f - q.z * 1.9f) + 0.2f * std::sin(q.x * 4.7f + q.y * 3.1f) * std::sin(q.z * 5.3f);
    };

    auto getVertex = [&](const int c[3]) -> GLuint
    {
        int key = (c[0] * (N + 1) + c[1]) * (N + 1) + c[2];
        if (ids[key] >= 0)
            return (GLuint)ids[key];

        glm::vec3 Q = glm::vec3((float)c[0], (float)c[1], (float)c[2]) / (float)N * 2.0f - glm::vec3(1.0f);
        Q *= half;
        glm::vec3 p = glm::clamp(Q, -inner, inner);
        glm::vec3 n = glm::normalize(Q - p);
        glm::vec3 pos = p + n * r;
        pos += n * amp * noise(pos);

        P.push_back(pos);
        ids[key] = (int)P.size() - 1;
        return (GLuint)ids[key];
    };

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
                    if (s == N)
                        indices.insert(indices.end(), {v[0], v[1], v[2], v[0], v[2], v[3]});
                    else
                        indices.insert(indices.end(), {v[0], v[2], v[1], v[0], v[3], v[2]});
                }

    std::vector<glm::vec3> Nr(P.size(), glm::vec3(0.0f));
    for (size_t t = 0; t < indices.size(); t += 3)
    {
        glm::vec3 fn = glm::cross(P[indices[t + 1]] - P[indices[t]], P[indices[t + 2]] - P[indices[t]]);
        for (int k = 0; k < 3; ++k)
            Nr[indices[t + k]] += fn;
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
    for (GLuint i : indices)
        obj.tris.push_back(P[i]);
    g_VirtualScene[name] = obj;
}

void LoadShader(const char *filename, GLuint shader_id)
{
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

    glShaderSource(shader_id, 1, &shader_string, &shader_string_length);
    glCompileShader(shader_id);

    GLint compiled_ok;
    glGetShaderiv(shader_id, GL_COMPILE_STATUS, &compiled_ok);

    GLint log_length = 0;
    glGetShaderiv(shader_id, GL_INFO_LOG_LENGTH, &log_length);

    GLchar *log = new GLchar[log_length];
    glGetShaderInfoLog(shader_id, log_length, &log_length, log);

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

    delete[] log;
}

GLuint CreateGpuProgram(GLuint vertex_shader_id, GLuint fragment_shader_id)
{
    GLuint program_id = glCreateProgram();

    glAttachShader(program_id, vertex_shader_id);
    glAttachShader(program_id, fragment_shader_id);

    glLinkProgram(program_id);

    GLint linked_ok = GL_FALSE;
    glGetProgramiv(program_id, GL_LINK_STATUS, &linked_ok);

    if (linked_ok == GL_FALSE)
    {
        GLint log_length = 0;
        glGetProgramiv(program_id, GL_INFO_LOG_LENGTH, &log_length);

        GLchar *log = new GLchar[log_length];
        glGetProgramInfoLog(program_id, log_length, &log_length, log);

        std::string output;

        output += "ERROR: OpenGL linking of program failed.\n";
        output += "== Start of link log\n";
        output += log;
        output += "\n== End of link log\n";

        delete[] log;

        fprintf(stderr, "%s", output.c_str());
    }

    glDeleteShader(vertex_shader_id);
    glDeleteShader(fragment_shader_id);

    return program_id;
}

void FramebufferSizeCallback(GLFWwindow *window, int width, int height)
{
    glViewport(0, 0, width, height);
    g_ScreenRatio = (float)width / height;
}

double g_LastCursorPosX, g_LastCursorPosY;

void MouseButtonCallback(GLFWwindow *window, int button, int action, int mods)
{
    // Menus: o clique vale ao SOLTAR o botao, sobre o mesmo botao em que foi apertado
    if (g_Estado != EstadoJogo::Jogando)
    {
        if (button == GLFW_MOUSE_BUTTON_LEFT && MenuVisivel())
        {
            MenuUI *m = MenuAtual();
            double mx, my;
            glfwGetCursorPos(window, &mx, &my);
            int h = m->sobMouse(window, mx, my);
            if (action == GLFW_PRESS)
                m->pressionado = h;
            else if (action == GLFW_RELEASE)
            {
                int apertado = m->pressionado;
                m->pressionado = -1;
                if (h >= 0 && h == apertado)
                {
                    m->selecionado = h;
                    ExecutarAcaoUI(window, m->acaoSelecionada());
                }
            }
        }
        return;
    }

    // Roda da mochila aberta: clique esquerdo confirma o slot escolhido
    if (menuMochila.aberto && button == GLFW_MOUSE_BUTTON_LEFT && action == GLFW_PRESS)
    {
        MenuMochila_Confirmar();
        return;
    }

    // Botão direito: come o que está na mão
    if (button == GLFW_MOUSE_BUTTON_RIGHT && action == GLFW_PRESS && !menuMochila.aberto)
    {
        if (ComerDaMao())
            return;
    }

    if (button == GLFW_MOUSE_BUTTON_LEFT && action == GLFW_PRESS)
    {
        glfwGetCursorPos(window, &g_LastCursorPosX, &g_LastCursorPosY);
        g_LeftMouseButtonPressed = true;
    }
    if (button == GLFW_MOUSE_BUTTON_LEFT && action == GLFW_RELEASE)
    {
        g_LeftMouseButtonPressed = false;
    }
    if (button == GLFW_MOUSE_BUTTON_RIGHT && action == GLFW_PRESS)
    {
        glfwGetCursorPos(window, &g_LastCursorPosX, &g_LastCursorPosY);
        g_RightMouseButtonPressed = true;
    }
    if (button == GLFW_MOUSE_BUTTON_RIGHT && action == GLFW_RELEASE)
    {
        g_RightMouseButtonPressed = false;
    }
    if (button == GLFW_MOUSE_BUTTON_MIDDLE && action == GLFW_PRESS)
    {
        glfwGetCursorPos(window, &g_LastCursorPosX, &g_LastCursorPosY);
        g_MiddleMouseButtonPressed = true;
    }
    if (button == GLFW_MOUSE_BUTTON_MIDDLE && action == GLFW_RELEASE)
    {
        g_MiddleMouseButtonPressed = false;
    }
}

void CursorPosCallback(GLFWwindow *window, double xpos, double ypos)
{
    static double lastX = 0.0, lastY = 0.0;
    if (g_ResetMouse) // primeiro evento apos trocar de estado: sem "pulo" de camera
    {
        lastX = xpos;
        lastY = ypos;
        g_ResetMouse = false;
    }

    float dx = xpos - lastX;
    float dy = ypos - lastY;
    lastX = xpos;
    lastY = ypos;

    // Menus: o cursor e livre e so serve para apontar para os botoes
    if (g_Estado != EstadoJogo::Jogando)
    {
        if (MenuVisivel())
        {
            MenuUI *m = MenuAtual();
            int h = m->sobMouse(window, xpos, ypos);
            if (h >= 0)
                m->selecionado = h;
        }
        return;
    }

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
        float dx = xpos - g_LastCursorPosX;
        float dy = ypos - g_LastCursorPosY;

        g_ForearmAngleZ -= 0.01f * dx;
        g_ForearmAngleX += 0.01f * dy;

        g_LastCursorPosX = xpos;
        g_LastCursorPosY = ypos;
    }

    if (g_MiddleMouseButtonPressed)
    {
        float dx = xpos - g_LastCursorPosX;
        float dy = ypos - g_LastCursorPosY;

        g_TorsoPositionX += 0.01f * dx;
        g_TorsoPositionY -= 0.01f * dy;

        g_LastCursorPosX = xpos;
        g_LastCursorPosY = ypos;
    }
}

void ScrollCallback(GLFWwindow *window, double xoffset, double yoffset)
{
    g_CameraDistance -= 0.1f * yoffset;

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

void DesenharItemMao(const Item &item, const glm::mat4 &modelo)
{
    glm::vec3 c = corItem(item);
    glUniform1i(g_object_id_uniform, BACKPACK);
    glUniform3f(g_material_kd_uniform, c.x, c.y, c.z);
    glUniformMatrix4fv(g_model_uniform, 1, GL_FALSE, glm::value_ptr(modelo));
    DrawVirtualObject("box");
}

// ref = model_personagem (3ª pessoa) ou "base" da câmera (1ª pessoa)
void DesenharItemNaMao(const Item &item, bool primeiraPessoa, const glm::mat4 &ref, float anim)
{
    if (item.id == ITEM_KIT && !sistemaKits.formas.empty())
    {
        const float e = (primeiraPessoa ? KIT_1P_TAMANHO : KIT_3P_TAMANHO) / sistemaKits.maiorDim;
        glm::mat4 m;
        if (primeiraPessoa)
            m = ref * Matrix_Translate(KIT_1P_X, KIT_1P_Y + anim, KIT_1P_Z) *
                Matrix_Rotate_Z(KIT_1P_ROT_Z) * Matrix_Rotate_Y(KIT_1P_ROT_Y) * Matrix_Rotate_X(KIT_1P_ROT_X) *
                Matrix_Scale(e, e, e);
        else
            m = ref * Matrix_Translate(KIT_3P_X, KIT_3P_Y, KIT_3P_Z) *
                Matrix_Rotate_Z(KIT_3P_ROT_Z) * Matrix_Rotate_Y(KIT_3P_ROT_Y) * Matrix_Rotate_X(KIT_3P_ROT_X) *
                Matrix_Scale(e, e, e);
        m = m * Matrix_Translate(-sistemaKits.centro.x, -sistemaKits.centro.y, -sistemaKits.centro.z); // pivo no centro

        glUniform1i(g_object_id_uniform, MEDKIT);
        glUniformMatrix4fv(g_model_uniform, 1, GL_FALSE, glm::value_ptr(m));
        for (const std::string &nome : sistemaKits.formas)
            DrawVirtualObjectMaterials(nome.c_str());
        return;
    }

    if (item.id != ITEM_MACA)
    {
        // itens genéricos continuam como caixa colorida (transformações originais)
        if (primeiraPessoa)
            DesenharItemMao(item, ref * Matrix_Translate(-0.6f, -0.35f + anim, 1.3f) * Matrix_Rotate_Y(0.4f) *
                                      Matrix_Scale(0.35f, 0.35f, 0.35f) * Matrix_Translate(0.0f, -0.5f, 0.0f));
        else
            DesenharItemMao(item, ref * Matrix_Translate(MAO_3P_X, MAO_3P_Y, MAO_3P_Z) *
                                      Matrix_Scale(0.45f, 0.45f, 0.45f) * Matrix_Translate(0.0f, -0.5f, 0.0f));
        return;
    }

    const SceneObject &o = g_VirtualScene["apple_whole"];
    glm::vec3 centro = (o.bbox_min + o.bbox_max) * 0.5f;
    float altura = std::max(0.0001f, o.bbox_max.y - o.bbox_min.y);

    glm::mat4 m;
    if (primeiraPessoa)
    {
        float e = MACA_1P_TAMANHO / altura;
        m = ref * Matrix_Translate(MACA_1P_X, MACA_1P_Y + anim, MACA_1P_Z) *
            Matrix_Rotate_Z(MACA_1P_ROT_Z) * Matrix_Rotate_Y(MACA_1P_ROT_Y) * Matrix_Rotate_X(MACA_1P_ROT_X) *
            Matrix_Scale(e, e, e);
    }
    else
    {
        float e = MACA_3P_TAMANHO / altura;
        m = ref * Matrix_Translate(MACA_3P_X, MACA_3P_Y, MACA_3P_Z) *
            Matrix_Rotate_Z(MACA_3P_ROT_Z) * Matrix_Rotate_Y(MACA_3P_ROT_Y) * Matrix_Rotate_X(MACA_3P_ROT_X) *
            Matrix_Scale(e, e, e);
    }
    m = m * Matrix_Translate(-centro.x, -centro.y, -centro.z); // pivô no centro da maçã

    glUniform1i(g_object_id_uniform, APPLE);
    glUniformMatrix4fv(g_model_uniform, 1, GL_FALSE, glm::value_ptr(m));
    DrawVirtualObject("apple_whole");
}

// Consome um item da mão. Retorna 0 = nao e consumivel, 1 = consumido, 2 = nao deu (ex.: sem dano para curar)
static int ConsumirItem(const Item &it)
{
    if (it.ehComida())
    {
        vida.comer(it.valorFome);
        return 1;
    }
    if (it.ehCura())
    {
        if (!sistemaKits.precisaCura(vida))
        {
            MostrarMensagem("Voce nao esta ferido");
            return 2;
        }
        float curou = sistemaKits.aplicarCura(vida, it.valorCura);
        (void)curou;
        return 1;
    }
    return 0;
}

// Botao direito: come / usa o que esta na mao
bool ComerDaMao()
{
    if (maos.segurandoLivre())
    {
        int r = ConsumirItem(maos.maoDireita);
        if (r == 0)
            MostrarMensagem("Isso nao e comida nem kit");
        else if (r == 1)
            maos.maoDireita = Item();
        return true;
    }
    if (const Item *it = maos.itemAtual())
    {
        int r = ConsumirItem(*it);
        if (r == 1)
            maos.remover(maos.selecionado);
        if (r != 0)
            return true;
    }
    return false;
}

// Qual item do chao esta sendo mirado (o mais proximo entre maca e kit)
int AlvoMirado(int &idx)
{
    int m = sistemaMacas.mirada(player, g_CameraTheta);
    int k = sistemaKits.mirada(player, g_CameraTheta);
    auto d2 = [&](const glm::vec3 &p)
    {
        float dx = p.x - player.posX, dz = p.z - player.posZ;
        return dx * dx + dz * dz;
    };
    if (m >= 0 && (k < 0 || d2(sistemaMacas.macas[m].pos) <= d2(sistemaKits.kits[k].pos)))
    {
        idx = m;
        return 1;
    }
    if (k >= 0)
    {
        idx = k;
        return 2;
    }
    idx = -1;
    return 0;
}

void SoltarDaMao()
{
    Item it = maos.maoDireita;
    maos.maoDireita = Item();
    if (it.id == ITEM_KIT)
    {
        float kx = player.posX + sinf(g_CameraTheta) * 1.5f;
        float kz = player.posZ + cosf(g_CameraTheta) * 1.5f;
        sistemaKits.soltar(glm::vec3(kx, ChaoParaSoltar(kx, kz), kz), g_CameraTheta); // pivo do kit fica na base
        return;
    }
    float chaoMaca = -g_VirtualScene["apple_whole"].bbox_min.y * sistemaMacas.escala;
    float px = player.posX + sinf(g_CameraTheta) * 1.5f;
    float pz = player.posZ + cosf(g_CameraTheta) * 1.5f;
    glm::vec3 p(px, ChaoParaSoltar(px, pz) + chaoMaca, pz);
    sistemaMacas.soltar(it, p, g_CameraTheta);
}

// Há 3 mochilas no mapa, mas só uma é a "mochila" (a que a roda/HUD usam). Ao apertar E perto
// de outra mochila do chão, trocamos de lugar: a antiga vai para mochilasExtras (com seus itens).
void SelecionarMochilaPerto()
{
    if (mochila.estado == Backpack::Estado::Equipped)
        return;

    auto dist2 = [&](const Backpack &b)
    {
        float dx = player.posX - b.pos.x, dz = player.posZ - b.pos.z;
        return dx * dx + dz * dz;
    };

    int idx = -1;
    float melhor = 1e18f;
    for (size_t i = 0; i < mochilasExtras.size(); ++i)
    {
        if (!mochilasExtras[i].jogadorPerto(player.posX, player.posY, player.posZ))
            continue;
        float d = dist2(mochilasExtras[i]);
        if (d < melhor)
        {
            melhor = d;
            idx = (int)i;
        }
    }
    if (idx < 0)
        return;
    if (mochila.jogadorPerto(player.posX, player.posY, player.posZ) && dist2(mochila) <= melhor)
        return;
    std::swap(mochila, mochilasExtras[idx]);
}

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
        }
        return;
    }

    if (sel >= mochila.availableSlots)
        return;

    if (mochila.itens[sel].vazio())
    {
        if (maos.segurandoLivre())
        {
            Item it = maos.maoDireita;
            maos.maoDireita = Item();
            mochila.colocarNoSlot(sel, it);
            return;
        }
        if (maos.selecionado < 0 || maos.slots[maos.selecionado].vazio())
        {
            MostrarMensagem("Segure um item (tecla 1/2) para guardar");
            return;
        }
        Item it;
        maos.remover(maos.selecionado, &it);
        mochila.colocarNoSlot(sel, it);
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
    }
}

void KeyCallback(GLFWwindow *window, int key, int scancode, int action, int mod)
{
    // =======================
    // Não modifique esta chamada! Ela é utilizada para correção automatizada dos
    // laboratórios. Deve ser sempre o primeiro comando desta função KeyCallback().
    Correcao_KeyCallback(key, action, mod);
    // =======================

    // ESC agora pausa / retoma (sair do jogo fica nos menus)
    if (key == GLFW_KEY_ESCAPE && action == GLFW_PRESS)
    {
        TratarEsc(window);
        return;
    }

    // Fora do jogo (menu inicial, pausa, morte) o teclado so navega nos menus
    if (g_Estado != EstadoJogo::Jogando)
    {
        TeclaMenu(window, key, action);
        return;
    }

    float delta = 3.141592 / 16;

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

    if (key == GLFW_KEY_P && action == GLFW_PRESS)
    {
        g_UsePerspectiveProjection = true;
    }

    if (key == GLFW_KEY_O && action == GLFW_PRESS)
    {
        g_UsePerspectiveProjection = false;
    }

    if (key == GLFW_KEY_H && action == GLFW_PRESS)
    {
        g_ShowInfoText = !g_ShowInfoText;
    }

    if (key == GLFW_KEY_R && action == GLFW_PRESS)
    {
        LoadShadersFromFiles();
        fprintf(stdout, "Shaders recarregados!\n");
        fflush(stdout);
    }

    if (key == GLFW_KEY_C && action == GLFW_PRESS)
    {
        camera.isPrimeiraPessoa = !camera.isPrimeiraPessoa;
    }

    // F: com a roda aberta, fecha; senao pega o item (maca ou kit) mirado na mao direita;
    // se nao ha item mirado e a mochila esta ao alcance, abre a roda da mochila
    if (key == GLFW_KEY_F && action == GLFW_PRESS)
    {
        if (menuMochila.aberto)
            menuMochila.fechar();
        else if (!player.escalando)
        {
            int idx;
            int alvo = AlvoMirado(idx);
            if (alvo != 0)
            {
                if (maos.segurandoLivre())
                    MostrarMensagem("Mao direita ocupada (G para soltar)");
                else
                {
                    maos.pegar(alvo == 1 ? sistemaMacas.pegar(idx) : sistemaKits.pegar(idx));
                }
            }
            else if (player.isNoChao)
            {
                if (PertoDaFogueira())
                    IniciarVitoria(window); // chegou na fogueira: tela de vitoria
                else
                {
                    SelecionarMochilaPerto(); // se há outra mochila mais perto, ela vira a "mochila" atual
                    if (mochila.jogadorPerto(player.posX, player.posY, player.posZ))
                        menuMochila.abrir(true, mochila.availableSlots);
                }
            }
        }
    }

    // G: solta o item da mão; se a mão está vazia, solta a mochila (como antes)
    if (key == GLFW_KEY_G && action == GLFW_PRESS && !menuMochila.aberto)
    {
        if (maos.segurandoLivre())
            SoltarDaMao();
        else
        {
            float fx = player.posX + sinf(g_CameraTheta) * mochila.rangeToReleaseInGround;
            float fz = player.posZ + cosf(g_CameraTheta) * mochila.rangeToReleaseInGround;
            mochila.soltar(player.posX, ChaoParaSoltar(fx, fz), player.posZ, g_CameraTheta);
        }
    }

    // 1 / 2: guarda o item da mão no slot (se livre) ou alterna o item do slot
    for (int i = 0; i < HandItens::N; ++i)
        if (key == GLFW_KEY_1 + i && action == GLFW_PRESS)
        {
            if (maos.segurandoLivre())
            {
                int r = maos.guardarNoSlot(i);
                if (r == 2)
                    MostrarMensagem("Slot " + std::to_string(i + 1) + " ocupado");
            }
            else
                maos.alternar(i);
        }

    if (key == GLFW_KEY_1 + HandItens::N && action == GLFW_PRESS)
    {
        if (menuMochila.aberto)
            menuMochila.fechar();
        else if (mochila.estado == Backpack::Estado::Equipped && player.isNoChao && !player.escalando)
            menuMochila.abrir(false, mochila.availableSlots);
    }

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

    if (key == GLFW_KEY_K && action == GLFW_PRESS)
        vida.aplicarDano(10.0f);
    if (key == GLFW_KEY_L && action == GLFW_PRESS)
        vida.curarDano(10.0f);
    if (key == GLFW_KEY_N && action == GLFW_PRESS)
        vida.comer(10.0f);
    if (key == GLFW_KEY_V && action == GLFW_PRESS)
        vento.espera = vento.intervalo; // dispara uma rajada agora
}

void ErrorCallback(int error, const char *description)
{
    fprintf(stderr, "ERROR: GLFW: %s\n", description);
}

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

void TextRendering_ShowEulerAngles(GLFWwindow *window)
{
    if (!g_ShowInfoText)
        return;

    float pad = TextRendering_LineHeight(window);

    char buffer[80];
    snprintf(buffer, 80, "Euler Angles rotation matrix = Z(%.2f)*Y(%.2f)*X(%.2f)\n", g_AngleZ, g_AngleY, g_AngleX);

    TextRendering_PrintString(window, buffer, -1.0f + pad / 10, -1.0f + 2 * pad / 10, 1.0f);
}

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

void TextRendering_ShowFramesPerSecond(GLFWwindow *window)
{
    if (!g_ShowInfoText)
        return;

    static float old_seconds = (float)glfwGetTime();
    static int ellapsed_frames = 0;
    static char buffer[20] = "?? fps";
    static int numchars = 7;

    ellapsed_frames += 1;

    float seconds = (float)glfwGetTime();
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

        for (size_t f = 0; f < shapes[i].mesh.num_face_vertices.size(); f++)
        {
            size_t fnum = shapes[i].mesh.num_face_vertices[f];

            printf("  face[%ld].fnum = %ld\n", static_cast<long>(f),
                   static_cast<unsigned long>(fnum));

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