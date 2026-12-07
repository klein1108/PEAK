#ifndef GAME_UI_H
#define GAME_UI_H

// Estados do jogo + telas de menu (inicial, pausa e morte).
// Usa a mesma API de retangulos do HudVida (hud_vida.h) e o mesmo texto do HudItens.

#include <algorithm>
#include <cmath>
#include <string>
#include <utility>
#include <vector>

#include <glad/glad.h>
#include <GLFW/glfw3.h>

#include "hud_vida.h"

// ---- ajustes ----
#define TITULO_JOGO "PEAK"
#define SUBTITULO_JOGO "Sobreviva a montanha"
#define TEMPO_QUEDA_MORTE 0.9f // segundos que o corpo leva para tombar
#define TEMPO_MENU_MORTE 2.2f  // segundos ate o menu da morte aparecer
#define TEMPO_MENU_VITORIA 1.8f // segundos ate o menu da vitoria aparecer

// Funcoes de texto definidas em textrendering.cpp (coordenadas NDC, -1..1)
void TextRendering_PrintString(GLFWwindow *window, const std::string &str, float x, float y, float scale);
float TextRendering_LineHeight(GLFWwindow *window);
float TextRendering_CharWidth(GLFWwindow *window);

enum class EstadoJogo
{
    MenuInicial,
    Jogando,
    Pausado,
    Morto,
    Vitoria
};

enum class AcaoUI
{
    Nenhuma,
    NovoJogo,
    Continuar,
    TelaInicial,
    Sair
};

struct BotaoUI
{
    std::string texto;
    AcaoUI acao;
};

// Texto adiado: os retangulos sao desenhados primeiro (shader do HUD) e o texto depois.
struct UiTxt
{
    std::string t;
    float x, y, maxW, base;
};

// Texto centralizado em (cx, cy) px (origem embaixo-esquerda), encolhido para caber em maxW px.
inline void UiTextoCentrado(GLFWwindow *window, std::string txt, float cx, float cy, float maxW,
                            int fbw, int fbh, float base)
{
    if (txt.empty())
        return;
    float charW = TextRendering_CharWidth(window);
    float lh = TextRendering_LineHeight(window);
    float avail = maxW / fbw * 2.0f;
    float encaixa = avail / (txt.size() * charW);
    float escala = std::min(base, encaixa);
    if (escala < 0.6f)
    {
        escala = 0.6f;
        size_t maxChars = (size_t)std::max(2.0f, avail / (charW * escala));
        if (txt.size() > maxChars)
            txt = txt.substr(0, maxChars - 1) + ".";
    }
    float nx = cx / fbw * 2.0f - 1.0f - (txt.size() * charW * escala) * 0.5f;
    float ny = cy / fbh * 2.0f - 1.0f - lh * 0.3f * escala;
    TextRendering_PrintString(window, txt, nx, ny, escala);
}

// Lista de botoes (vertical ou horizontal), com selecao por teclado e por mouse.
class MenuUI
{
public:
    std::vector<BotaoUI> botoes;
    int selecionado = 0;
    int pressionado = -1; // botao em que o mouse foi apertado (o clique vale ao soltar)
    bool horizontal = false;
    float ancoraY = 0.0f; // centro do 1o botao (unidades de 1080p, relativo ao centro da tela, y para cima)
    float largura = 440.0f, altura = 72.0f, folga = 22.0f;

    void definir(std::vector<BotaoUI> b, float ancora, bool horiz = false, float larg = 440.0f)
    {
        botoes = std::move(b);
        ancoraY = ancora;
        horizontal = horiz;
        largura = larg;
        selecionado = 0;
        pressionado = -1;
    }

    void mover(int d)
    {
        int n = (int)botoes.size();
        if (n == 0)
            return;
        selecionado = ((selecionado + d) % n + n) % n;
    }

    AcaoUI acaoSelecionada() const
    {
        if (selecionado < 0 || selecionado >= (int)botoes.size())
            return AcaoUI::Nenhuma;
        return botoes[selecionado].acao;
    }

    struct Ret
    {
        float x, y, w, h;
    };

    // Retangulo do botao i em pixels do framebuffer (origem embaixo-esquerda)
    Ret ret(int i, int fbw, int fbh) const
    {
        const float s = fbh / 1080.0f;
        const float w = largura * s, h = altura * s, g = folga * s;
        float cx = fbw * 0.5f, cy = fbh * 0.5f + ancoraY * s;
        if (horizontal)
            cx += (i - (botoes.size() - 1) * 0.5f) * (w + g);
        else
            cy -= i * (h + g);
        return {cx - w * 0.5f, cy - h * 0.5f, w, h};
    }

    // mx, my em pixels do framebuffer, origem no canto superior esquerdo
    int botaoEm(double mx, double my, int fbw, int fbh) const
    {
        float y = fbh - (float)my;
        for (int i = 0; i < (int)botoes.size(); ++i)
        {
            Ret r = ret(i, fbw, fbh);
            if (mx >= r.x && mx <= r.x + r.w && y >= r.y && y <= r.y + r.h)
                return i;
        }
        return -1;
    }

    // Posicao do cursor vem em coordenadas de janela; converte para pixels do framebuffer.
    int sobMouse(GLFWwindow *window, double cx, double cy) const
    {
        int ww, wh, fbw, fbh;
        glfwGetWindowSize(window, &ww, &wh);
        glfwGetFramebufferSize(window, &fbw, &fbh);
        if (ww <= 0 || wh <= 0)
            return -1;
        return botaoEm(cx * fbw / ww, cy * fbh / wh, fbw, fbh);
    }

    void desenharFormas(HudVida &hud, int fbw, int fbh) const
    {
        const float s = fbh / 1080.0f;
        const float preto[3] = {0.05f, 0.04f, 0.08f};
        const float bege[3] = {0.93f, 0.90f, 0.78f};
        const float amarelo[3] = {1.0f, 0.85f, 0.15f};
        for (int i = 0; i < (int)botoes.size(); ++i)
        {
            Ret r = ret(i, fbw, fbh);
            bool sel = (i == selecionado);
            hud.retangulo(r.x, r.y - 5.0f * s, r.w, r.h, preto, 18.0f * s, 0.0f, preto, 0.45f);
            hud.retangulo(r.x, r.y, r.w, r.h, sel ? amarelo : bege, 18.0f * s, 4.0f * s, preto, 1.0f);
        }
    }

    void coletarTextos(std::vector<UiTxt> &out, int fbw, int fbh) const
    {
        for (int i = 0; i < (int)botoes.size(); ++i)
        {
            Ret r = ret(i, fbw, fbh);
            bool sel = (i == selecionado);
            out.push_back({botoes[i].texto, r.x + r.w * 0.5f, r.y + r.h * 0.5f, r.w * 0.85f, sel ? 2.0f : 1.7f});
        }
    }
};

class GameUI
{
public:
    MenuUI inicial, pausa, morte, vitoria;
    HudVida::Sprite fundoMenu; // imagem de fundo do menu inicial
    HudVida::Sprite logoMenu;  // logo do jogo (Peak_game_logo_black.svg rasterizado em data/logo_peak.png)

    // Filtragem suave (o padrao do sprite e pixel art); so afeta a textura informada
    static void suavizarTextura(GLuint id)
    {
        GLint ativa = GL_TEXTURE0;
        glGetIntegerv(GL_ACTIVE_TEXTURE, &ativa);
        glActiveTexture(GL_TEXTURE8);
        glBindTexture(GL_TEXTURE_2D, id);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
        glActiveTexture((GLenum)ativa);
    }

    // Chamar uma vez depois de hudVida.init() (precisa do contexto OpenGL).
    void carregarFundo(HudVida &hud)
    {
        fundoMenu = hud.carregarSprite("../../data/menuinicial.png");
        if (fundoMenu.ok())
            suavizarTextura(fundoMenu.id);

        logoMenu = hud.carregarSprite("../../data/logo_peak.png");
        if (logoMenu.ok())
            suavizarTextura(logoMenu.id);
    }

    GameUI()
    {
        inicial.definir({{"NOVO JOGO", AcaoUI::NovoJogo}, {"SAIR", AcaoUI::Sair}}, -40.0f);
        pausa.definir({{"CONTINUAR", AcaoUI::Continuar}, {"NOVO JOGO", AcaoUI::NovoJogo}, {"SAIR", AcaoUI::Sair}}, 40.0f);
        // Na morte o corpo fica no centro da tela, entao os botoes ficam embaixo, lado a lado
        morte.definir({{"REINICIAR", AcaoUI::NovoJogo}, {"TELA INICIAL", AcaoUI::TelaInicial}, {"SAIR", AcaoUI::Sair}},
                      -400.0f, true, 400.0f);
        // Vitoria: mesmas opcoes da morte (o personagem fica no centro, botoes embaixo)
        vitoria.definir({{"REINICIAR", AcaoUI::NovoJogo}, {"TELA INICIAL", AcaoUI::TelaInicial}, {"SAIR", AcaoUI::Sair}},
                        -400.0f, true, 400.0f);
    }

    MenuUI *menuDe(EstadoJogo e)
    {
        switch (e)
        {
        case EstadoJogo::MenuInicial:
            return &inicial;
        case EstadoJogo::Pausado:
            return &pausa;
        case EstadoJogo::Morto:
            return &morte;
        case EstadoJogo::Vitoria:
            return &vitoria;
        default:
            return nullptr;
        }
    }

    void limparSelecao()
    {
        for (MenuUI *m : {&inicial, &pausa, &morte, &vitoria})
        {
            m->selecionado = 0;
            m->pressionado = -1;
        }
    }

    // Chamar depois de desenhar a cena (e o HUD, se estiver jogando). Nao faz nada em EstadoJogo::Jogando.
    void desenhar(GLFWwindow *window, HudVida &hud, EstadoJogo estado, float tMorte, const std::string &causa)
    {
        if (estado == EstadoJogo::Jogando)
            return;

        int fbw, fbh;
        if (!hud.iniciarDesenho(window, fbw, fbh))
            return;
        const float s = fbh / 1080.0f;

        const float preto[3] = {0.05f, 0.04f, 0.08f};
        const float creme[3] = {0.80f, 0.74f, 0.58f};
        const float vermelho[3] = {0.45f, 0.05f, 0.05f};
        const float sangue[3] = {0.30f, 0.0f, 0.0f};

        std::vector<UiTxt> textos;

        // Retangulo/texto em unidades de 1080p relativas ao centro da tela (y para cima)
        auto caixa = [&](float ox, float oy, float w, float h, const float *cor, float raio, float borda, float alpha = 1.0f)
        {
            hud.retangulo(fbw * 0.5f + (ox - w * 0.5f) * s, fbh * 0.5f + (oy - h * 0.5f) * s, w * s, h * s,
                          cor, raio * s, borda * s, preto, alpha);
        };
        auto txt = [&](const std::string &t, float ox, float oy, float maxW, float base)
        {
            textos.push_back({t, fbw * 0.5f + ox * s, fbh * 0.5f + oy * s, maxW * s, base});
        };
        auto fundo = [&](const float *cor, float alpha)
        {
            hud.retangulo(0.0f, 0.0f, (float)fbw, (float)fbh, cor, 0.0f, 0.0f, preto, alpha);
        };

        MenuUI *menu = nullptr;

        if (estado == EstadoJogo::MenuInicial)
        {
            // A cena 3D nao e desenhada no menu inicial: o fundo e a imagem (ou preto, se nao carregou)
            if (fundoMenu.ok())
            {
                // "cover": caixa com a proporcao da imagem, grande o bastante para cobrir a tela
                // (o excesso fica fora da janela)
                float k = std::max(fbw / (float)fundoMenu.w, fbh / (float)fundoMenu.h);
                float bw = fundoMenu.w * k, bh = fundoMenu.h * k;
                hud.sprite(fundoMenu, (fbw - bw) * 0.5f, (fbh - bh) * 0.5f, bw, bh);
            }
            else
                fundo(preto, 1.0f);
            if (logoMenu.ok())
            {
                // logo colada direto sobre a imagem do menu (sem caixa, sem texto), mantendo a proporcao
                float lh = 200.0f; // altura em unidades de 1080p
                float lw = lh * logoMenu.w / (float)logoMenu.h;
                hud.sprite(logoMenu, fbw * 0.5f - lw * 0.5f * s, fbh * 0.5f + (280.0f - lh * 0.5f) * s,
                           lw * s, lh * s);
            }
            else
            {
                // sem a imagem da logo, usa o titulo em texto
                caixa(0, 250, 780, 220, creme, 30, 6, 0.96f);
                txt(TITULO_JOGO, 0, 280, 700, 5.0f);
                txt(SUBTITULO_JOGO, 0, 205, 640, 1.4f);
            }
            txt("W/S ou mouse: escolher   |   Enter ou clique: confirmar", 0, -470, 1300, 1.0f);
            menu = &inicial;
        }
        else if (estado == EstadoJogo::Pausado)
        {
            fundo(preto, 0.50f);
            caixa(0, 250, 560, 140, creme, 30, 6, 0.96f);
            txt("PAUSADO", 0, 250, 500, 4.0f);
            txt("Esc: continuar   |   W/S ou mouse: escolher   |   Enter ou clique: confirmar", 0, -470, 1500, 1.0f);
            menu = &pausa;
        }
        else if (estado == EstadoJogo::Vitoria)
        {
            // tMorte = segundos desde a vitoria. Leve brilho dourado, depois o titulo e os botoes
            const float dourado[3] = {0.95f, 0.75f, 0.20f};
            const float ouro[3] = {0.95f, 0.80f, 0.25f};
            float a = std::min(1.0f, std::max(0.0f, (tMorte - 0.2f) / 1.2f));
            fundo(dourado, 0.16f * a);
            if (tMorte >= 0.8f)
            {
                caixa(0, 330, 920, 180, ouro, 30, 6, 0.96f);
                txt("VOCE VENCEU", 0, 350, 860, 6.0f);
                txt("Voce chegou ao topo da montanha", 0, 280, 800, 1.3f);
            }
            if (tMorte >= TEMPO_MENU_VITORIA)
                menu = &vitoria;
        }
        else // Morto
        {
            float a = std::min(1.0f, std::max(0.0f, (tMorte - 0.3f) / 1.5f));
            fundo(sangue, 0.60f * a);
            if (tMorte >= 1.0f)
            {
                caixa(0, 330, 920, 180, vermelho, 30, 6, 0.95f);
                txt("VOCE MORREU", 0, 350, 860, 6.0f);
                txt(causa, 0, 280, 800, 1.3f);
            }
            if (tMorte >= TEMPO_MENU_MORTE)
                menu = &morte;
        }

        if (menu)
            menu->desenharFormas(hud, fbw, fbh);
        hud.finalizarDesenho();

        if (menu)
            menu->coletarTextos(textos, fbw, fbh);
        for (const UiTxt &t : textos)
            UiTextoCentrado(window, t.t, t.x, t.y, t.maxW, fbw, fbh, t.base);
    }
};

#endif // GAME_UI_H