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
#define SKY 14
#define WATER 15
#define PALM_TRUNK 16
#define PALM_LEAF 17
#define MEDKIT 18
#define FOGUEIRA 19
#define SMOKE 20


uniform int object_id;

// Parâmetros da axis-aligned bounding box (AABB) do modelo
uniform vec4 bbox_min;
uniform vec4 bbox_max;

// Cor difusa (Kd) do material atual, usada pela mochila
uniform vec3 material_kd;

// Variável do Vento
uniform float wind_alpha;


uniform mat4 light_vp;
uniform sampler2D ShadowMap;

// Variável de tempo usada para simular ondas
uniform float time;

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

// SOL: direção fixa, do ponto em direção à luz (vem de trás e de cima do jogador no spawn)

const vec3 SUN_DIR   = normalize(vec3(0.3, 0.8, -1.0));
const vec3 SUN_COLOR = vec3(1.0, 0.95, 0.82);

//funções de ruído para as nuvens

float hash21(vec2 p) { return fract(sin(dot(p, vec2(127.1, 311.7))) * 43758.5453); }

float vnoise(vec2 p)
{
    vec2 i = floor(p), f = fract(p);
    f = f * f * (3.0 - 2.0 * f);
    return mix(mix(hash21(i), hash21(i + vec2(1, 0)), f.x),
               mix(hash21(i + vec2(0, 1)), hash21(i + vec2(1, 1)), f.x), f.y);
}

float fbm(vec2 p)
{
    return 0.5 * vnoise(p) + 0.25 * vnoise(p * 2.0) + 0.125 * vnoise(p * 4.0);
}

float ShadowFactor(vec4 pw, vec3 N)
{
    // desloca o ponto ao longo da normal: tira o "acne" sem precisar de bias grande
    vec4 pl = light_vp * vec4(pw.xyz + N * 0.35, 1.0);
    vec3 sc = pl.xyz / pl.w * 0.5 + 0.5;
    if (sc.x < 0.0 || sc.x > 1.0 || sc.y < 0.0 || sc.y > 1.0 || sc.z > 1.0)
        return 1.0;                                  // fora do mapa: iluminado

    float bias = 0.0003;
    vec2 texel = 1.0 / vec2(textureSize(ShadowMap, 0));
    float lit = 0.0;
    for (int i = -1; i <= 1; ++i)                    // PCF 3x3: borda suave
        for (int j = -1; j <= 1; ++j)
            lit += (sc.z - bias <= texture(ShadowMap, sc.xy + vec2(i, j) * texel).r) ? 1.0 : 0.0;
    return lit / 9.0;
}

void main()
{

    if (object_id == SMOKE)
    {
        // fumaca: disco com borda suave (texcoords 0..1 da face do quadrado); alpha vem de wind_alpha
        float d = length(texcoords * 2.0 - 1.0);
        float a = wind_alpha * (1.0 - smoothstep(0.30, 1.0, d));
        if (a < 0.003)
            discard;
        color = vec4(0.74, 0.74, 0.77, a);
        return;
    }

    if (object_id == WIND)
    {
        color = vec4(0.55, 0.65, 0.80, wind_alpha);
        return;
    }
        
    if (object_id == SKY)
    {
        // direção a partir do centro do cubo (o cubo do "box" vai de y=0 a y=1)
        vec3 d = normalize(position_model.xyz - vec3(0.0, 0.5, 0.0));

        vec3 horizon = vec3(0.78, 0.90, 1.00);
        vec3 zenith  = vec3(0.10, 0.38, 0.85);
        vec3 sky = mix(horizon, zenith, pow(clamp(d.y, 0.0, 1.0), 0.55));
        if (d.y < 0.0)
            sky = mix(horizon, vec3(0.62, 0.76, 0.92), clamp(-d.y * 3.0, 0.0, 1.0));

        // Sol: disco + brilho
        float s = max(dot(d, SUN_DIR), 0.0);
        sky += vec3(1.0, 0.90, 0.60) * (pow(s, 700.0) * 2.0 + pow(s, 14.0) * 0.30);

        // Nuvens estilo cartoon (bordas duras)
        vec2 cp = d.xz / (d.y + 0.30) * 1.6;
        float c = smoothstep(0.58, 0.64, fbm(cp));
        c *= smoothstep(0.02, 0.18, d.y);
        vec3 cloud = mix(vec3(1.0), vec3(0.82, 0.88, 0.97), smoothstep(0.64, 0.80, fbm(cp + 3.0)));
        sky = mix(sky, cloud, c);

        color = vec4(sky, 1.0);   // já em espaço de tela, sem gamma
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
    
        if (object_id == WATER)
    {
        // Ondulações: perturbam a normal com ondas em coordenadas de mundo
        float dx = 0.08 * (cos(p.x * 0.9 + time * 1.3) + cos((p.x + p.z) * 0.5 + time * 0.8));
        float dz = 0.08 * (cos(p.z * 1.1 - time * 1.1) + cos((p.x + p.z) * 0.5 + time * 0.8));
        vec3 Nw = normalize(vec3(-dx, 1.0, -dz));
        vec3 Vw = normalize((camera_position - p).xyz);
        vec3 Hw = normalize(SUN_DIR + Vw);

        float fres  = pow(1.0 - max(dot(Nw, Vw), 0.0), 3.0);
        float diffw = max(dot(Nw, SUN_DIR), 0.0);
        float specw = pow(max(dot(Nw, Hw), 0.0), 120.0);

        vec3 shallow = vec3(0.30, 0.80, 0.70);
        vec3 deep    = vec3(0.05, 0.35, 0.55);
        vec3 rgb = mix(shallow, deep, 0.35) * (0.55 + 0.45 * diffw);
        rgb = mix(rgb, vec3(0.78, 0.90, 1.00), fres * 0.6);   // reflexo do céu
        rgb += SUN_COLOR * specw * 1.5;                       // brilho do Sol

        float alpha = mix(0.55, 0.85, fres);                  // transparência
        color = vec4(pow(rgb, vec3(1.0 / 2.2)), alpha);
        return;
    }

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
    } else if (object_id == BACKPACK || object_id == MEDKIT || object_id == FOGUEIRA) {
        Kd0 = material_kd;
    } else if (object_id == APPLE) {
        U = texcoords.x;
        V = texcoords.y;
        Kd0 = texture(TextureImage6, vec2(U, V)).rgb;
    } else if (object_id == PALM_TRUNK) {
        float ring = step(0.5, fract(texcoords.y / 0.9));      // anéis do tronco
        Kd0 = mix(vec3(0.34, 0.21, 0.11), vec3(0.50, 0.33, 0.17), ring);
    } else if (object_id == PALM_LEAF) {
        float edge  = abs(texcoords.x - 0.5) * 2.0;             // 0 = nervura, 1 = borda
        float teeth = abs(sin(texcoords.y * 3.14159 * 14.0));   // folíolos
        if (edge > 0.25 + 0.75 * teeth)
            discard;                                            // recorta a folha em "penas"
        Kd0 = mix(vec3(0.10, 0.42, 0.14), vec3(0.42, 0.80, 0.22), edge);
        if (edge < 0.07)
            Kd0 = vec3(0.45, 0.38, 0.15);                       // nervura central
    }
    
    // --- Coeficientes especulares por objeto (ks = intensidade, shin = brilho) ---
    float ks = 0.0, shin = 16.0;
    if      (object_id == ROCK)  { ks = 0.06; shin = 12.0; }
    else if (object_id == WALL)  { ks = 0.04; shin = 10.0; }
    else if (object_id == PLANE) { ks = 0.03; shin = 8.0;  }
    else if (object_id == BOX)   { ks = 0.08; shin = 12.0; }
    else if (object_id == APPLE) { ks = 0.70; shin = 64.0; }
    else if (object_id == BACKPACK || object_id == MEDKIT || object_id == FOGUEIRA) { ks = 0.15; shin = 24.0; }
    else if (object_id == HAND || object_id == CHARACTER_BODY ||
             object_id == CHARACTER_HEAD || object_id == CHARACTER_CLOTHES ||
             object_id == CHARACTER_HAT) { ks = 0.15; shin = 24.0; }

    // --- Modelo de Blinn-Phong (luz direcional = Sol) ---
    vec3 N = normalize(n.xyz);

    if (object_id == PALM_LEAF && !gl_FrontFacing)
    N = -N;   // folha de dupla face: inverte a normal do lado de trás
    
    vec3 L = SUN_DIR;
    vec3 V2 = normalize((camera_position - p).xyz);
    vec3 H = normalize(L + V2);                       // vetor half-way

    // Ambiente: hemisférico (céu em cima, terra embaixo)
    vec3 ambient = mix(vec3(0.22, 0.17, 0.12), vec3(0.34, 0.44, 0.62), N.y * 0.5 + 0.5);

    float diff = max(dot(N, L), 0.0);
    float spec = (diff > 0.0) ? pow(max(dot(N, H), 0.0), shin) : 0.0;

    float sh = (diff > 0.0) ? ShadowFactor(p, N) : 1.0;
    color.rgb = Kd0 * ambient + sh * (Kd0 * SUN_COLOR * diff + SUN_COLOR * ks * spec);

    // Fogueira: as chamas (materiais flame_* e ember, Kd.r alto) brilham sem depender do sol,
    // com uma leve oscilacao no tempo. A madeira segue com a iluminacao normal.
    if (object_id == FOGUEIRA && material_kd.r > 0.85)
        color.rgb = Kd0 * (1.15 + 0.12 * sin(time * 9.0 + position_world.y * 3.0));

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