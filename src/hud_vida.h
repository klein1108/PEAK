#ifndef HUD_VIDA_H
#define HUD_VIDA_H

#include <cmath>
#include <cstdio>

#include <cstdio>

#include <glad/glad.h>
#include <GLFW/glfw3.h>

#include <stb_image.h>

#include "health.h"

class HudVida
{
public:
  float corVida[3] = {0.66f, 0.92f, 0.10f};
  float corPeso[3] = {0.62f, 0.36f, 0.17f};
  float corFome[3] = {1.00f, 0.72f, 0.12f};
  float corDano[3] = {0.60f, 0.25f, 0.88f};

  void init()
  {
    GLuint vs = compilar(GL_VERTEX_SHADER, kVertex);
    GLuint fs = compilar(GL_FRAGMENT_SHADER, kFragment);
    prog = glCreateProgram();
    glAttachShader(prog, vs);
    glAttachShader(prog, fs);
    glLinkProgram(prog);

    GLint ok = 0;
    glGetProgramiv(prog, GL_LINK_STATUS, &ok);
    if (!ok)
    {
      char log[1024];
      glGetProgramInfoLog(prog, sizeof(log), nullptr, log);
      std::fprintf(stderr, "HudVida: erro ao linkar shader:\n%s\n", log);
    }
    glDeleteShader(vs);
    glDeleteShader(fs);

    uRect = glGetUniformLocation(prog, "uRect");
    uViewport = glGetUniformLocation(prog, "uViewport");
    uColor = glGetUniformLocation(prog, "uColor");
    uColor2 = glGetUniformLocation(prog, "uColor2");
    uMode = glGetUniformLocation(prog, "uMode");
    uRadius = glGetUniformLocation(prog, "uRadius");
    uBorder = glGetUniformLocation(prog, "uBorder");
    uBorderColor = glGetUniformLocation(prog, "uBorderColor");
    uClip = glGetUniformLocation(prog, "uClip");
    uClipRadius = glGetUniformLocation(prog, "uClipRadius");
    uStripe = glGetUniformLocation(prog, "uStripe");
    uSprite = glGetUniformLocation(prog, "uSprite");

    // O sampler dos sprites fica sempre na unidade de textura 8 (0..7 sao da cena 3D)
    glUseProgram(prog);
    glUniform1i(uSprite, 8);
    glUseProgram(0);

    // Quad unitário (triangle strip)
    const float v[] = {0.f, 0.f, 1.f, 0.f, 0.f, 1.f, 1.f, 1.f};
    glGenVertexArrays(1, &vao);
    glGenBuffers(1, &vbo);
    glBindVertexArray(vao);
    glBindBuffer(GL_ARRAY_BUFFER, vbo);
    glBufferData(GL_ARRAY_BUFFER, sizeof(v), v, GL_STATIC_DRAW);
    glVertexAttribPointer(0, 2, GL_FLOAT, GL_FALSE, 2 * sizeof(float), (void *)0);
    glEnableVertexAttribArray(0);
    glBindVertexArray(0);
    glBindBuffer(GL_ARRAY_BUFFER, 0);
  }

  // Chamar uma vez por frame, depois de desenhar a cena 3D.
  void desenhar(GLFWwindow *window, const Health &h, float deltaT)
  {
    int fbw = 0, fbh = 0;
    glfwGetFramebufferSize(window, &fbw, &fbh);
    if (fbw <= 0 || fbh <= 0 || prog == 0)
      return;

    // Suaviza as transições (as faixas crescem/encolhem em vez de pular)
    float a = 1.0f - std::exp(-10.0f * deltaT);
    if (!iniciado)
    {
      dPeso = h.penalidadePeso;
      dFome = h.penalidadeFome;
      dDano = h.penalidadeDano;
      dGasta = h.estaminaGasta;
      iniciado = true;
    }
    dPeso += (h.penalidadePeso - dPeso) * a;
    dFome += (h.penalidadeFome - dFome) * a;
    dDano += (h.penalidadeDano - dDano) * a;
    dGasta += (h.estaminaGasta - dGasta) * a;

    // ---- salva estado do OpenGL ----
    GLboolean depth = glIsEnabled(GL_DEPTH_TEST);
    GLboolean cull = glIsEnabled(GL_CULL_FACE);
    GLboolean blend = glIsEnabled(GL_BLEND);
    GLint progAnterior = 0;
    glGetIntegerv(GL_CURRENT_PROGRAM, &progAnterior);

    glDisable(GL_DEPTH_TEST);
    glDisable(GL_CULL_FACE);
    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);

    glUseProgram(prog);
    glUniform2f(uViewport, (float)fbw, (float)fbh);
    glBindVertexArray(vao);

    // ---- layout (em px; tudo escala com a altura da janela) ----
    const float s = fbh / 1080.0f;
    const float borda = 4.0f * s;
    const float raio = 14.0f * s;
    const float folga = 3.5f * s; // espaço entre a borda e o preenchimento

    // Barra no canto inferior ESQUERDO, menor (como no PEAK).
    const float vidaW = 420.0f * s, vidaH = 26.0f * s;
    const float iconeVida = 28.0f * s;

    const float vidaX = 48.0f * s;
    const float vidaY = 48.0f * s;

    // ---- barra de vida ----
    desenharMoldura(vidaX, vidaY, vidaW, vidaH, borda, raio);

    const float fx = vidaX + folga, fy = vidaY + folga;
    const float fw = vidaW - 2 * folga, fh = vidaH - 2 * folga;
    const float fr = raio - folga;

    // Escala as faixas se a soma passar de 100%
    float soma = dPeso + dFome + dDano;
    float esc = (soma > h.vidaBase) ? h.vidaBase / soma : 1.0f;
    float wPeso = fw * (dPeso * esc / h.vidaBase);
    float wFome = fw * (dFome * esc / h.vidaBase);
    float wDano = fw * (dDano * esc / h.vidaBase);
    // Estamina gasta = buraco vazio dentro da parte verde (entre o verde e as listras)
    float wGasta = fw * (dGasta / h.vidaBase);
    float wVerdeTotal = fw - wPeso - wFome - wDano; // verde + buraco
    wGasta = std::fmax(0.0f, std::fmin(wGasta, wVerdeTotal));
    float wVida = wVerdeTotal - wGasta;

    const float cinza[3] = {0.02f, 0.02f, 0.06f};
    float xAtual = fx;

    if (wVida > 0.5f)
      quad({fx, fy, wVida, fh}, 0, corVida, corVida, 0.0f, 2.0f * s, escuro(corVida, 0.35f), {fx, fy, fw, fh}, fr, 0.0f);
    xAtual += wVida + wGasta;

    struct Faixa
    {
      float w;
      const float *cor;
      int icone;
    };
    Faixa faixas[3] = {{wPeso, corPeso, 10}, {wFome, corFome, 11}, {wDano, corDano, 12}};
    for (const Faixa &f : faixas)
    {
      if (f.w > 0.5f)
      {
        float dark[3] = {f.cor[0] * 0.55f, f.cor[1] * 0.55f, f.cor[2] * 0.55f};
        quad({xAtual, fy, f.w, fh}, 1, f.cor, dark, 0.0f, 2.0f * s, escuro(f.cor, 0.30f), {fx, fy, fw, fh}, fr, 9.0f * s);

        // Ícone centralizado sobre a faixa
        if (f.w > 6.0f * s)
        {
          float ix = xAtual + f.w * 0.5f - iconeVida * 0.5f;
          ix = std::fmax(vidaX, std::fmin(ix, vidaX + vidaW - iconeVida));
          quad({ix, vidaY + vidaH + 5.0f * s, iconeVida, iconeVida}, f.icone, f.cor, f.cor, 0.0f, 0.0f, cinza, {0, 0, 0, 0}, 0.0f, 0.0f);
        }
      }
      xAtual += f.w;
    }

    // ---- restaura estado ----
    glBindVertexArray(0);
    glUseProgram(progAnterior);
    if (depth)
      glEnable(GL_DEPTH_TEST);
    if (cull)
      glEnable(GL_CULL_FACE);
    if (!blend)
      glDisable(GL_BLEND);
  }

  // Recomeca a animacao das faixas da barra (usado em "Novo jogo")
  void reiniciar() { iniciado = false; }

  // ---- Sprites (PNG com transparencia) ----
  struct Sprite
  {
    GLuint id = 0;
    int w = 0, h = 0;
    bool ok() const { return id != 0; }
  };

  // Carrega um PNG/JPG como textura RGBA (pixel art: ampliacao sem borrar). Devolve Sprite vazio se falhar.
  Sprite carregarSprite(const char *arquivo)
  {
    Sprite sp;
    int w = 0, h = 0, canais = 0;
    stbi_set_flip_vertically_on_load(true);
    unsigned char *dados = stbi_load(arquivo, &w, &h, &canais, 4);
    if (!dados)
    {
      std::fprintf(stderr, "AVISO: sprite \"%s\" nao carregou\n", arquivo);
      return sp;
    }
    GLint ativa = GL_TEXTURE0;
    glGetIntegerv(GL_ACTIVE_TEXTURE, &ativa);
    glGenTextures(1, &sp.id);
    glActiveTexture(GL_TEXTURE8);
    glBindTexture(GL_TEXTURE_2D, sp.id);
    glPixelStorei(GL_UNPACK_ALIGNMENT, 1);
    glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA8, w, h, 0, GL_RGBA, GL_UNSIGNED_BYTE, dados);
    glGenerateMipmap(GL_TEXTURE_2D);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR_MIPMAP_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_NEAREST);
    glActiveTexture((GLenum)ativa);
    stbi_image_free(dados);
    sp.w = w;
    sp.h = h;
    return sp;
  }

  // Desenha o sprite dentro da caixa (x, y, w, h) em px, mantendo a proporcao e centralizado.
  // Chamar entre iniciarDesenho() e finalizarDesenho().
  void sprite(const Sprite &sp, float x, float y, float w, float h, float alpha = 1.0f)
  {
    if (!sp.ok())
      return;
    float k = std::fmin(w / sp.w, h / sp.h);
    float dw = sp.w * k, dh = sp.h * k;
    const float branco[3] = {1.0f, 1.0f, 1.0f};
    glActiveTexture(GL_TEXTURE8);
    glBindTexture(GL_TEXTURE_2D, sp.id);
    quad({x + (w - dw) * 0.5f, y + (h - dh) * 0.5f, dw, dh}, 20, branco, branco, 0.0f, 0.0f, branco,
         {0, 0, 0, 0}, 0.0f, 0.0f, alpha);
  }

  // ---- API genérica de retângulos arredondados (usada por hud_itens.h) ----
  // iniciarDesenho() prepara o estado e devolve false se não der para desenhar;
  // depois chame retangulo() quantas vezes quiser e termine com finalizarDesenho().
  // Coordenadas em pixels, origem embaixo-esquerda.
  bool iniciarDesenho(GLFWwindow *window, int &fbw, int &fbh)
  {
    glfwGetFramebufferSize(window, &fbw, &fbh);
    if (fbw <= 0 || fbh <= 0 || prog == 0)
      return false;
    sDepth = glIsEnabled(GL_DEPTH_TEST);
    sCull = glIsEnabled(GL_CULL_FACE);
    sBlend = glIsEnabled(GL_BLEND);
    glGetIntegerv(GL_CURRENT_PROGRAM, &sProg);
    glGetIntegerv(GL_ACTIVE_TEXTURE, &sTex);
    glDisable(GL_DEPTH_TEST);
    glDisable(GL_CULL_FACE);
    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
    glUseProgram(prog);
    glUniform2f(uViewport, (float)fbw, (float)fbh);
    glBindVertexArray(vao);
    return true;
  }

  void retangulo(float x, float y, float w, float h, const float *cor, float raio,
                 float borda, const float *corBorda, float alpha = 1.0f)
  {
    quad({x, y, w, h}, 0, cor, cor, raio, borda, corBorda, {0, 0, 0, 0}, 0.0f, 0.0f, alpha);
  }

  void finalizarDesenho()
  {
    glActiveTexture((GLenum)sTex);
    glBindVertexArray(0);
    glUseProgram(sProg);
    if (sDepth)
      glEnable(GL_DEPTH_TEST);
    if (sCull)
      glEnable(GL_CULL_FACE);
    if (!sBlend)
      glDisable(GL_BLEND);
  }

private:
  GLboolean sDepth = GL_FALSE, sCull = GL_FALSE, sBlend = GL_FALSE;
  GLint sProg = 0;
  GLint sTex = GL_TEXTURE0;

  struct Rect
  {
    float x, y, w, h;
  };

  GLuint prog = 0, vao = 0, vbo = 0;
  GLint uRect = -1, uViewport = -1, uColor = -1, uColor2 = -1, uMode = -1, uRadius = -1,
        uBorder = -1, uBorderColor = -1, uClip = -1, uClipRadius = -1, uStripe = -1, uSprite = -1;

  bool iniciado = false;
  float dPeso = 0, dFome = 0, dDano = 0, dGasta = 0;

  // Devolve uma cor escurecida (usa buffer estático rotativo para poder
  // passar o resultado direto como argumento).
  const float *escuro(const float *c, float k)
  {
    static float buf[4][3];
    static int i = 0;
    i = (i + 1) & 3;
    buf[i][0] = c[0] * k;
    buf[i][1] = c[1] * k;
    buf[i][2] = c[2] * k;
    return buf[i];
  }

  void quad(Rect r, int modo, const float *cor, const float *cor2, float raio, float borda,
            const float *corBorda, Rect clip, float raioClip, float larguraListra, float alpha = 1.0f)
  {
    glUniform4f(uRect, r.x, r.y, r.w, r.h);
    glUniform4f(uColor, cor[0], cor[1], cor[2], alpha);
    glUniform4f(uColor2, cor2[0], cor2[1], cor2[2], alpha);
    glUniform1i(uMode, modo);
    glUniform1f(uRadius, raio);
    glUniform1f(uBorder, borda);
    glUniform4f(uBorderColor, corBorda[0], corBorda[1], corBorda[2], 1.0f);
    glUniform4f(uClip, clip.x, clip.y, clip.w, clip.h);
    glUniform1f(uClipRadius, raioClip);
    glUniform1f(uStripe, larguraListra > 0.0f ? larguraListra : 1.0f);
    glDrawArrays(GL_TRIANGLE_STRIP, 0, 4);
  }

  // Sombra escura + contorno branco + fundo escuro (a "pista" da barra)
  void desenharMoldura(float x, float y, float w, float h, float borda, float raio)
  {
    const float preto[3] = {0.0f, 0.0f, 0.0f};
    const float branco[3] = {1.0f, 1.0f, 1.0f};
    const float fundo[3] = {0.07f, 0.05f, 0.16f};
    const Rect nenhum = {0, 0, 0, 0};

    float sombra = borda * 0.8f;
    quad({x - borda - sombra, y - borda - sombra, w + 2 * (borda + sombra), h + 2 * (borda + sombra)},
         0, preto, preto, raio + borda + sombra, 0.0f, preto, nenhum, 0.0f, 0.0f, 0.55f);
    quad({x - borda, y - borda, w + 2 * borda, h + 2 * borda},
         0, branco, branco, raio + borda, 0.0f, preto, nenhum, 0.0f, 0.0f);
    quad({x, y, w, h}, 0, fundo, fundo, raio, 0.0f, preto, nenhum, 0.0f, 0.0f);
  }

  GLuint compilar(GLenum tipo, const char *src)
  {
    GLuint id = glCreateShader(tipo);
    glShaderSource(id, 1, &src, nullptr);
    glCompileShader(id);
    GLint ok = 0;
    glGetShaderiv(id, GL_COMPILE_STATUS, &ok);
    if (!ok)
    {
      char log[2048];
      glGetShaderInfoLog(id, sizeof(log), nullptr, log);
      std::fprintf(stderr, "HudVida: erro no shader (%s):\n%s\n",
                   tipo == GL_VERTEX_SHADER ? "vertex" : "fragment", log);
    }
    return id;
  }

  static constexpr const char *kVertex = R"GLSL(
#version 330 core
layout(location = 0) in vec2 aPos;
uniform vec4 uRect;      // x, y, w, h em pixels (origem embaixo-esquerda)
uniform vec2 uViewport;  // largura, altura do framebuffer
void main()
{
    vec2 p = uRect.xy + aPos * uRect.zw;
    gl_Position = vec4(p / uViewport * 2.0 - 1.0, 0.0, 1.0);
}
)GLSL";

  static constexpr const char *kFragment = R"GLSL(
#version 330 core
out vec4 FragColor;

uniform vec4  uRect;
uniform vec4  uColor;
uniform vec4  uColor2;
uniform int   uMode;        // 0 sólido, 1 listrado, 10 peso, 11 fome, 12 caveira, 13 raio, 20 sprite
uniform float uRadius;
uniform float uBorder;
uniform vec4  uBorderColor;
uniform vec4  uClip;        // retângulo de recorte (w == 0 desliga)
uniform float uClipRadius;
uniform float uStripe;      // largura de cada listra em px
uniform sampler2D uSprite;  // textura dos sprites (modo 20)

float dot2(vec2 v) { return dot(v, v); }

float sdRoundRect(vec2 p, vec2 hs, float r)
{
    vec2 q = abs(p) - hs + r;
    return length(max(q, 0.0)) + min(max(q.x, q.y), 0.0) - r;
}

float smin(float a, float b, float k)
{
    float h = max(k - abs(a - b), 0.0) / k;
    return min(a, b) - h * h * k * 0.25;
}

float sdSegment(vec2 p, vec2 a, vec2 b)
{
    vec2 pa = p - a, ba = b - a;
    float h = clamp(dot(pa, ba) / dot(ba, ba), 0.0, 1.0);
    return length(pa - ba * h);
}

float sdTrapezoid(vec2 p, float r1, float r2, float he)
{
    vec2 k1 = vec2(r2, he);
    vec2 k2 = vec2(r2 - r1, 2.0 * he);
    p.x = abs(p.x);
    vec2 ca = vec2(p.x - min(p.x, (p.y < 0.0) ? r1 : r2), abs(p.y) - he);
    vec2 cb = p - k1 + k2 * clamp(dot(k1 - p, k2) / dot2(k2), 0.0, 1.0);
    float s = (cb.x < 0.0 && ca.y < 0.0) ? -1.0 : 1.0;
    return s * sqrt(min(dot2(ca), dot2(cb)));
}

// Peso (estilo "kettlebell"): corpo trapezoidal + alça
float sdPeso(vec2 p)
{
    float corpo = sdTrapezoid(p - vec2(0.0, -0.25), 0.62, 0.37, 0.32) - 0.08;
    float alca  = abs(length(p - vec2(0.0, 0.28)) - 0.28) - 0.08;
    return min(corpo, alca);
}

// Estômago
float sdEstomago(vec2 p)
{
    float a = length(p - vec2(0.10, -0.20)) - 0.50;
    float b = length(p - vec2(-0.15, 0.30)) - 0.28;
    float e = sdSegment(p, vec2(-0.22, 0.72), vec2(-0.10, 0.30)) - 0.12;
    return smin(smin(a, b, 0.30), e, 0.15);
}

// Caveira
float sdCaveira(vec2 p)
{
    float craneo = length(p - vec2(0.0, 0.15)) - 0.60;
    float mandib = sdRoundRect(p - vec2(0.0, -0.45), vec2(0.30, 0.22), 0.08);
    float d = smin(craneo, mandib, 0.15);
    float olhoE = length(p - vec2(-0.27, 0.05)) - 0.17;
    float olhoD = length(p - vec2( 0.27, 0.05)) - 0.17;
    d = max(d, -olhoE);
    d = max(d, -olhoD);
    return d;
}

// Raio (estamina)
float sdRaio(vec2 p)
{
    vec2 v[6] = vec2[6](
        vec2( 0.20,  0.80), vec2(-0.36,  0.00), vec2(-0.02, 0.00),
        vec2(-0.20, -0.80), vec2( 0.36,  0.08), vec2( 0.02, 0.08));
    float d = dot2(p - v[0]);
    float s = 1.0;
    for (int i = 0, j = 5; i < 6; j = i, i++)
    {
        vec2 e = v[j] - v[i];
        vec2 w = p - v[i];
        vec2 b = w - e * clamp(dot(w, e) / dot(e, e), 0.0, 1.0);
        d = min(d, dot2(b));
        bvec3 c = bvec3(p.y >= v[i].y, p.y < v[j].y, e.x * w.y > e.y * w.x);
        if (all(c) || all(not(c))) s *= -1.0;
    }
    return s * sqrt(d);
}

void main()
{
    vec2 frag = gl_FragCoord.xy;

    // Recorte com cantos arredondados (usado nos preenchimentos das barras)
    if (uClip.z > 0.0)
    {
        vec2 c = uClip.xy + uClip.zw * 0.5;
        if (sdRoundRect(frag - c, uClip.zw * 0.5, uClipRadius) > 0.0)
            discard;
    }

    vec2 local = frag - uRect.xy;

    // Sprite (PNG com alpha): amostra a textura em todo o retangulo
    if (uMode == 20)
    {
        vec4 t = texture(uSprite, local / uRect.zw);
        if (t.a * uColor.a < 0.01) discard;
        FragColor = vec4(t.rgb * uColor.rgb, t.a * uColor.a);
        return;
    }

    if (uMode < 10)
    {
        vec2 c = uRect.zw * 0.5;
        float d = sdRoundRect(local - c, c, uRadius);
        float cov = 1.0 - smoothstep(-1.0, 0.0, d);
        if (cov <= 0.0) discard;

        vec4 col = uColor;
        if (uMode == 1)
        {
            float t = fract((local.x + local.y) / (uStripe * 2.0));
            col = mix(uColor, uColor2, step(0.5, t));
        }
        if (uBorder > 0.0)
            col.rgb = mix(uBorderColor.rgb, col.rgb, smoothstep(uBorder - 1.0, uBorder, -d));

        FragColor = vec4(col.rgb, col.a * cov);
    }
    else
    {
        vec2 p = (local / uRect.zw) * 2.0 - 1.0;
        float d = 1e3;
        if (uMode == 10)      d = sdPeso(p);
        else if (uMode == 11) d = sdEstomago(p);
        else if (uMode == 12) d = sdCaveira(p);
        else if (uMode == 13) d = sdRaio(p);

        float px = 2.0 / uRect.z;           // 1 pixel em unidades de p
        float contorno = 0.12;
        float cobertura = 1.0 - smoothstep(contorno - px, contorno, d);
        float miolo = 1.0 - smoothstep(-px, 0.0, d);
        if (cobertura <= 0.0) discard;

        vec3 rgb = mix(uBorderColor.rgb, uColor.rgb, miolo);
        FragColor = vec4(rgb, cobertura);
    }
}
)GLSL";
};

#endif // HUD_VIDA_H