#version 330 core

// Atributos de fragmentos recebidos como entrada ("in") pelo Fragment Shader.
// Neste exemplo, este atributo foi gerado pelo rasterizador como a
// interpolação da posição global e a normal de cada vértice, definidas em
// "shader_vertex.glsl" e "main.cpp".
in vec4 position_world;
in vec4 normal;

// Posição do vértice atual no sistema de coordenadas local do modelo.
in vec4 position_model;

// Coordenadas de textura obtidas do arquivo OBJ (se existirem!)
in vec2 texcoords;

// Matrizes computadas no código C++ e enviadas para a GPU
uniform mat4 model;
uniform mat4 view;
uniform mat4 projection;

// Identificador que define qual objeto está sendo desenhado no momento
#define BOX 7
#define SPHERE 0
#define BUNNY  1
#define PLANE  2
#define CHARACTER_BODY 3
#define CHARACTER_HEAD 4
#define CHARACTER_CLOTHES 5
#define CHARACTER_HAT 6
#define HAND 8
#define BACKPACK 9
#define ROCK 10
#define WALL 11
#define APPLE 12
#define WIND 13


uniform int object_id;

// Parâmetros da axis-aligned bounding box (AABB) do modelo
uniform vec4 bbox_min;
uniform vec4 bbox_max;

// Cor difusa (Kd) do material atual, usada pela mochila
uniform vec3 material_kd;

// Variável do Vento
uniform float wind_alpha;

// Variáveis para acesso das imagens de textura
uniform sampler2D TextureImage0;
uniform sampler2D TextureImage1;
uniform sampler2D TextureImage2;
uniform sampler2D TextureImage3;
uniform sampler2D TextureImage4;
uniform sampler2D TextureImage5;
uniform sampler2D TextureImage6;

// O valor de saída ("out") de um Fragment Shader é a cor final do fragmento.
out vec4 color;

// Constantes
#define M_PI   3.14159265358979323846
#define M_PI_2 1.57079632679489661923

void main()
{

    if (object_id == WIND)
    {
        color = vec4(0.55, 0.65, 0.80, wind_alpha);
        return;
    }

    // Obtemos a posição da câmera utilizando a inversa da matriz que define o
    // sistema de coordenadas da câmera.
    vec4 origin = vec4(0.0, 0.0, 0.0, 1.0);
    vec4 camera_position = inverse(view) * origin;

    // O fragmento atual é coberto por um ponto que percente à superfície de um
    // dos objetos virtuais da cena. Este ponto, p, possui uma posição no
    // sistema de coordenadas global (World coordinates). Esta posição é obtida
    // através da interpolação, feita pelo rasterizador, da posição de cada
    // vértice.
    vec4 p = position_world;

    // Normal do fragmento atual, interpolada pelo rasterizador a partir das
    // normais de cada vértice.
    vec4 n = normalize(normal);

    // Vetor que define o sentido da fonte de luz em relação ao ponto atual.
    vec4 l = normalize(vec4(0.3, 0.8, -1.0, 0.0));

    // Vetor que define o sentido da câmera em relação ao ponto atual.
    vec4 v = normalize(camera_position - p);

    // Coordenadas de textura U e V
    float U = 0.0;
    float V = 0.0;

	// Coeficiente de refletância difusa
	vec3 Kd0;

    if ( object_id == SPHERE )
    {
        // PREENCHA AQUI as coordenadas de textura da esfera, computadas com
        // projeção esférica EM COORDENADAS DO MODELO. Utilize como referência
        // o slides 134-150 do documento Aula_20_Mapeamento_de_Texturas.pdf.
        // A esfera que define a projeção deve estar centrada na posição
        // "bbox_center" definida abaixo.

        // Você deve utilizar:
        //   função 'length( )' : comprimento Euclidiano de um vetor
        //   função 'atan( , )' : arcotangente. Veja https://en.wikipedia.org/wiki/Atan2.
        //   função 'asin( )'   : seno inverso.
        //   constante M_PI
        //   variável position_model

        vec4 bbox_center = (bbox_min + bbox_max) / 2.0;
        vec4 d = position_model - bbox_center;

        float rho   = length(d);
        float theta = atan(d.x,d.z);
        float phi   = asin(d.y / rho);

        U = (theta + M_PI) / 2.0 / M_PI;
        V = (phi + M_PI_2) / M_PI;

		// Obtemos a refletância difusa a partir da leitura da imagem TextureImage0
		Kd0 = texture(TextureImage0, vec2(U,V)).rgb;
    } 
    else if ( object_id == WALL )
    {
        // Cinza escuro com variação da textura de rocha, projetada em coordenadas
        // de mundo para não esticar numa parede de 200 unidades de largura.
        vec2 uv;
        if (abs(n.z) > 0.5)      uv = p.xy / 12.0;  // faces da frente e de trás
        else if (abs(n.x) > 0.5) uv = p.zy / 12.0;  // faces laterais
        else                     uv = p.xz / 12.0;  // topo
        float detalhe = texture(TextureImage1, fract(uv)).r;
        Kd0 = vec3(0.15) * (0.5 + detalhe);
    }
    else if ( object_id == BUNNY )
    {
        // PREENCHA AQUI as coordenadas de textura do coelho, computadas com
        // projeção planar XY em COORDENADAS DO MODELO. Utilize como referência
        // o slides 99-104 do documento Aula_20_Mapeamento_de_Texturas.pdf,
        // e também use as variáveis min*/max* definidas abaixo para normalizar
        // as coordenadas de textura U e V dentro do intervalo [0,1]. Para
        // tanto, veja por exemplo o mapeamento da variável 'p_v' utilizando
        // 'h' no slides 158-160 do documento Aula_20_Mapeamento_de_Texturas.pdf.
        // Veja também a Questão 4 do Questionário 4 no Moodle.

        float minx = bbox_min.x;
        float maxx = bbox_max.x;

        float miny = bbox_min.y;
        float maxy = bbox_max.y;

        float minz = bbox_min.z;
        float maxz = bbox_max.z;

        U = (position_model.x - minx) / (maxx - minx);
        V = (position_model.y - miny) / (maxy - miny);

		// Obtemos a refletância difusa a partir da leitura da imagem TextureImage0
		Kd0 = texture(TextureImage0, vec2(U,V)).rgb;
    }
    else if ( object_id == ROCK )
    {
        vec3 nn = normalize(n.xyz);

        // Projeção em coordenadas de MUNDO (triplanar): não estica nem distorce,
        // mesmo com as escalas diferentes por eixo das suas rochas.
        const float TILE = 12.0;  // tamanho (em unidades do mundo) de uma repetição da textura
        vec3 w = pow(abs(nn), vec3(4.0));
        w /= (w.x + w.y + w.z);

        vec3 rockX = texture(TextureImage1, fract(p.zy / TILE)).rgb;
        vec3 rockY = texture(TextureImage1, fract(p.xz / TILE)).rgb;
        vec3 rockZ = texture(TextureImage1, fract(p.xy / TILE)).rgb;
        vec3 rock  = rockX * w.x + rockY * w.y + rockZ * w.z;

        vec3 grass = texture(TextureImage5, fract(p.xz / 8.0)).rgb;
        float g = dot(grass, vec3(0.33));          // brilho da grama (mantém o detalhe da textura)
        grass = vec3(1.0, 0.45, 0.08) * g * 1.8;   // laranja

        // Grama só onde a superfície aponta para cima; a luminância da rocha
        // "rasga" a borda para ela não ficar uma linha reta.
        float lum  = dot(rock, vec3(0.33));
        float topo = smoothstep(0.40, 0.65, nn.y + (lum - 0.3) * 0.5);
        Kd0 = mix(rock, grass, topo);
    }
    else if ( object_id == PLANE )
    {
        vec2 uv = fract(p.xz / 8.0);   // coordenadas de mundo: não estica no chão de 200x200
        vec3 grass = texture(TextureImage5, uv).rgb;
        float g = dot(grass, vec3(0.33));
        Kd0 = vec3(1.0, 0.45, 0.08) * g * 1.8;   // mesmo laranja das rochas
    }  else if ( object_id == CHARACTER_BODY ) {
        // Coordenadas de textura do personagem, obtidas do arquivo OBJ.
        U = texcoords.x;
        V = texcoords.y;

        // Obtemos a refletância difusa a partir da leitura da imagem TextureImage2
        Kd0 = texture(TextureImage2, vec2(U,V)).rgb;

    } else if ( object_id == CHARACTER_HEAD ) {
        U = texcoords.x;
        V = texcoords.y;
        Kd0 = texture(TextureImage4, vec2(U,V)).rgb;

    } else if ( object_id == CHARACTER_CLOTHES ) {
        U = texcoords.x;
        V = texcoords.y;
        Kd0 = texture(TextureImage3, vec2(U,V)).rgb;

    } else if ( object_id == CHARACTER_HAT ) {
        // Cor branca para o chapéu
        Kd0 = vec3(1.0, 1.0, 1.0);
    } else if ( object_id == BOX ) {
        // Coordenadas de textura geradas pela função BuildBoxAndAddToVirtualScene()
        U = texcoords.x;
        V = texcoords.y;

        // Reutiliza a textura de pedra (mesma do chão)
        Kd0 = texture(TextureImage1, vec2(U,V)).rgb;
    } else if (object_id == HAND) {
         Kd0 = texture(TextureImage2, vec2(0.5, 0.5)).rgb;
    } else if (object_id == BACKPACK) {
        Kd0 = material_kd;
    } else if (object_id == APPLE) {
        U = texcoords.x;
        V = texcoords.y;
        Kd0 = texture(TextureImage6, vec2(U, V)).rgb;
    }
    

    // Equação de Iluminação
    float lambert = max(0,dot(n,l));

    color.rgb = Kd0 * (lambert + 0.01);

    // NOTE: Se você quiser fazer o rendering de objetos transparentes, é
    // necessário:
    // 1) Habilitar a operação de "blending" de OpenGL logo antes de realizar o
    //    desenho dos objetos transparentes, com os comandos abaixo no código C++:
    //      glEnable(GL_BLEND);
    //      glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
    // 2) Realizar o desenho de todos objetos transparentes *após* ter desenhado
    //    todos os objetos opacos; e
    // 3) Realizar o desenho de objetos transparentes ordenados de acordo com
    //    suas distâncias para a câmera (desenhando primeiro objetos
    //    transparentes que estão mais longe da câmera).
    // Alpha default = 1 = 100% opaco = 0% transparente
    color.a = 1;

    // Cor final com correção gamma, considerando monitor sRGB.
    // Veja https://en.wikipedia.org/w/index.php?title=Gamma_correction&oldid=751281772#Windows.2C_Mac.2C_sRGB_and_TV.2Fvideo_standard_gammas
    color.rgb = pow(color.rgb, vec3(1.0,1.0,1.0)/2.2);
} 

