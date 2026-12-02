#ifndef HUD_ITENS_H
#define HUD_ITENS_H

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <vector>
#include <string>

#include "backpack.h"
#include "hand_itens.h"
#include "hud_vida.h"

// Funções de texto definidas em textrendering.cpp (coordenadas NDC, -1..1)
void TextRendering_PrintString(GLFWwindow *window, const std::string &str, float x, float y, float scale);
float TextRendering_LineHeight(GLFWwindow *window);
float TextRendering_CharWidth(GLFWwindow *window);

// Estado da "roda" da mochila (menu que abre ao interagir com ela).
// Com a roda aberta o mouse não gira a câmera: ele move um cursor virtual.
struct MenuMochila
{
  static const int kVestir = 100; // "slot" de baixo: vestir a mochila

  bool aberto = false;
  bool podeVestir = false;    // true quando a mochila está no chão
  float cx = 0.0f, cy = 0.0f; // cursor virtual, em px relativos ao centro (y para cima)
  int selecionado = -1;
  int numSlots = 4;

  // Posição (px, escala 1080p) do centro de cada tile em relação ao centro da roda.
  static void posSlot(int i, float &x, float &y)
  {
    static const float xs[4] = {-141.0f, -63.0f, 63.0f, 141.0f};
    static const float ys[4] = {51.0f, 136.0f, 136.0f, 51.0f};
    x = xs[i];
    y = ys[i];
  }
  static void posVestir(float &x, float &y)
  {
    x = 0.0f;
    y = -130.0f;
  }

  void abrir(bool vestir, int slots)
  {
    aberto = true;
    podeVestir = vestir;
    numSlots = std::min(slots, 4);
    cx = cy = 0.0f;
    selecionado = -1;
  }
  void fechar() { aberto = false; }

  // dx, dy em pixels de tela (y de tela cresce para baixo)
  void mover(float dx, float dy)
  {
    cx += dx;
    cy -= dy;
    float m = std::sqrt(cx * cx + cy * cy);
    const float maxR = 190.0f;
    if (m > maxR)
    {
      cx *= maxR / m;
      cy *= maxR / m;
      m = maxR;
    }
    selecionado = -1;
    if (m < 45.0f)
      return;
    float melhor = 1e9f;
    auto testa = [&](int id, float px, float py)
    {
      float d = (cx - px) * (cx - px) + (cy - py) * (cy - py);
      if (d < melhor)
      {
        melhor = d;
        selecionado = id;
      }
    };
    for (int i = 0; i < numSlots; ++i)
    {
      float px, py;
      posSlot(i, px, py);
      testa(i, px, py);
    }
    if (podeVestir)
    {
      float px, py;
      posVestir(px, py);
      testa(kVestir, px, py);
    }
  }
};

// HUD dos itens: barra de itens (mãos + mochila) no canto inferior direito e
// a roda da mochila no centro da tela. Os itens aparecem escritos (sem imagem).
class HudItens
{
public:
  void desenhar(GLFWwindow *window, HudVida &hud, const HandItens &maos,
                const Backpack &mochila, const MenuMochila &menu)
  {
    int fbw, fbh;
    if (!hud.iniciarDesenho(window, fbw, fbh))
      return;
    const float s = fbh / 1080.0f;

    const float preto[3] = {0.05f, 0.04f, 0.08f};
    const float bege[3] = {0.93f, 0.90f, 0.78f};
    const float branco[3] = {1.0f, 1.0f, 1.0f};
    const float amarelo[3] = {1.0f, 0.85f, 0.15f};

    // ---------- barra de itens ----------
    const float tam = 76.0f * s, tamSel = 92.0f * s, gap = 14.0f * s;
    const float margemD = 56.0f * s, baseY = 70.0f * s;
    const bool temMochila = (mochila.estado == Backpack::Estado::Equipped);
    int total = HandItens::N + (temMochila ? 1 : 0);

    float x = fbw - margemD;
    // desenhamos da direita para a esquerda
    struct Tile
    {
      float x, y, w;
      std::string texto;
      std::string numero;
    };
    std::vector<Tile> tiles;
    for (int k = total - 1; k >= 0; --k)
    {
      bool ehMochila = (k == HandItens::N);
      bool sel = !ehMochila && (maos.selecionado == k);
      float w = sel ? tamSel : tam;
      x -= w;
      float y = baseY + (tamSel - w) * 0.5f + 22.0f * s;
      std::string txt;
      if (ehMochila)
      {
        char b[32];
        std::snprintf(b, sizeof(b), "Mochila %d/%d", mochila.contagem(), mochila.availableSlots);
        txt = b;
      }
      else if (!maos.slots[k].vazio())
        txt = maos.slots[k].nome;
      hud.retangulo(x, y, w, w, sel ? branco : bege, 14.0f * s, 3.0f * s, preto, sel ? 1.0f : 0.78f);
      tiles.push_back({x, y, w, txt, std::to_string(k + 1)});
      x -= gap;
    }
    // Nome do item na mão (acima da barra)
    const Item *atual = maos.itemAtual();

    // ---------- roda da mochila ----------
    float cxR = fbw * 0.5f, cyR = fbh * 0.5f;
    struct TileRoda
    {
      float x, y, w;
      std::string texto;
    };
    std::vector<TileRoda> roda;
    if (menu.aberto)
    {
      hud.retangulo(0, 0, (float)fbw, (float)fbh, preto, 0.0f, 0.0f, preto, 0.38f);

      const float rt = 92.0f * s;
      auto tile = [&](int id, float ox, float oy, const std::string &txt)
      {
        bool sel = (menu.selecionado == id);
        float w = sel ? rt * 1.12f : rt;
        float tx = cxR + ox * s - w * 0.5f, ty = cyR + oy * s - w * 0.5f;
        hud.retangulo(tx - 5 * s, ty - 5 * s, w + 10 * s, w + 10 * s, preto, 18.0f * s, 0.0f, preto, 0.5f);
        hud.retangulo(tx, ty, w, w, sel ? amarelo : bege, 16.0f * s, 3.5f * s, preto, 1.0f);
        roda.push_back({tx, ty, w, txt});
      };
      for (int i = 0; i < menu.numSlots; ++i)
      {
        float px, py;
        MenuMochila::posSlot(i, px, py);
        tile(i, px, py, mochila.itens[i].vazio() ? "(vazio)" : mochila.itens[i].nome);
      }
      if (menu.podeVestir)
      {
        float px, py;
        MenuMochila::posVestir(px, py);
        tile(MenuMochila::kVestir, px, py, "Vestir");
      }
      // cursor virtual
      float r = 7.0f * s;
      hud.retangulo(cxR + menu.cx * s - r, cyR + menu.cy * s - r, 2 * r, 2 * r, branco, r, 2.0f * s, preto, 1.0f);
    }
    hud.finalizarDesenho();

    // ---------- textos (depois dos retângulos) ----------
    for (const Tile &t : tiles)
    {
      textoCentrado(window, t.texto, t.x + t.w * 0.5f, t.y + t.w * 0.5f, t.w * 0.9f, fbw, fbh);
      textoCentrado(window, t.numero, t.x + t.w * 0.5f, t.y - 20.0f * s, t.w, fbw, fbh);
    }
    if (atual)
      textoCentrado(window, atual->nome, fbw - margemD - (total * (tam + gap)) * 0.5f,
                    baseY + tamSel + 40.0f * s, 400.0f * s, fbw, fbh);

    if (menu.aberto)
    {
      for (const TileRoda &t : roda)
        textoCentrado(window, t.texto, t.x + t.w * 0.5f, t.y + t.w * 0.5f, t.w * 0.9f, fbw, fbh);
      textoCentrado(window, menu.podeVestir ? "MOCHILA (no chao)" : "MOCHILA",
                    cxR, cyR + 270.0f * s, 600.0f * s, fbw, fbh);
      textoCentrado(window, "[Mouse] escolher  [Clique] guardar/pegar  [1/2] trocar mao  [E] fechar",
                    cxR, cyR - 250.0f * s, 1200.0f * s, fbw, fbh);
    }
  }

private:
  // Escreve texto centralizado em (cx, cy) px; reduz a escala/corta para caber em maxW px.
  static void textoCentrado(GLFWwindow *window, std::string txt, float cx, float cy, float maxW, int fbw, int fbh)
  {
    if (txt.empty())
      return;
    float charW = TextRendering_CharWidth(window); // NDC, escala 1
    float lh = TextRendering_LineHeight(window);
    float avail = maxW / fbw * 2.0f;
    float escala = 1.0f;
    float larg = txt.size() * charW;
    if (larg > avail)
    {
      escala = avail / larg;
      if (escala < 0.6f)
      {
        escala = 0.6f;
        size_t maxChars = (size_t)std::max(2.0f, avail / (charW * escala));
        if (txt.size() > maxChars)
          txt = txt.substr(0, maxChars - 1) + ".";
      }
    }
    float nx = cx / fbw * 2.0f - 1.0f - (txt.size() * charW * escala) * 0.5f;
    float ny = cy / fbh * 2.0f - 1.0f - lh * 0.3f * escala;
    TextRendering_PrintString(window, txt, nx, ny, escala);
  }
};

#endif // HUD_ITENS_H