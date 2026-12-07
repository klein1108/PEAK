#ifndef HUD_ITENS_H
#define HUD_ITENS_H

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <vector>
#include <string>

#include "backpack.h"
#include "food.h"
#include "medkit.h"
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

class HudItens
{
public:
  // Sprites dos itens (pixel art). Itens sem sprite continuam com a bolinha colorida.
  HudVida::Sprite spriteMaca, spriteKit, spriteMochila;

  void carregarSprites(HudVida &hud)
  {
    spriteMaca = hud.carregarSprite("../../data/pixel_apple.png");
    spriteKit = hud.carregarSprite("../../data/pixel_medkit.png");
    spriteMochila = hud.carregarSprite("../../data/pixel_backpack.png");
  }

  const HudVida::Sprite *spriteDe(const Item &it) const
  {
    if (it.id == ITEM_MACA && spriteMaca.ok())
      return &spriteMaca;
    if (it.id == ITEM_KIT && spriteKit.ok())
      return &spriteKit;
    return nullptr;
  }

  void desenhar(GLFWwindow *window, HudVida &hud, const HandItens &maos,
                const Backpack &mochila, const MenuMochila &menu,
                const std::string &dica = "", const std::string &mensagem = "")
  {
    int fbw, fbh;
    if (!hud.iniciarDesenho(window, fbw, fbh))
      return;
    const float s = fbh / 1080.0f;

    const float preto[3] = {0.05f, 0.04f, 0.08f};
    const float bege[3] = {0.93f, 0.90f, 0.78f};
    const float creme[3] = {0.80f, 0.74f, 0.58f};
    const float claro[3] = {0.97f, 0.95f, 0.86f};
    const float branco[3] = {1.0f, 1.0f, 1.0f};
    const float amarelo[3] = {1.0f, 0.85f, 0.15f};

    struct Txt
    {
      std::string t;
      float x, y, maxW, base;
    };
    std::vector<Txt> textos;
    auto txtPx = [&](const std::string &t, float x, float y, float maxW, float base = 1.0f)
    {
      textos.push_back({t, x, y, maxW, base});
    };

    // ---------- barra de itens ----------
    const float tam = 76.0f * s, tamSel = 92.0f * s, gap = 14.0f * s;
    const float margemD = 56.0f * s, baseY = 70.0f * s;
    const bool temMochila = (mochila.estado == Backpack::Estado::Equipped);
    const int total = HandItens::N + (temMochila ? 1 : 0);

    float x = fbw - margemD;

    for (int k = total - 1; k >= 0; --k)
    {
      bool ehMochila = (k == HandItens::N);
      bool sel = !ehMochila && (maos.selecionado == k);
      float w = sel ? tamSel : tam;
      x -= w;
      float y = baseY + (tamSel - w) * 0.5f + 22.0f * s;
      std::string txt;
      const Item *itp = nullptr;
      if (ehMochila)
      {
        char b[32];
        std::snprintf(b, sizeof(b), "Mochila %d/%d", mochila.contagem(), mochila.availableSlots);
        txt = b;
      }
      else if (!maos.slots[k].vazio())
      {
        itp = &maos.slots[k];
        txt = itp->nome;
      }
      hud.retangulo(x, y, w, w, sel ? branco : bege, 14.0f * s, 3.0f * s, preto, sel ? 1.0f : 0.78f);
      const HudVida::Sprite *sp = itp ? spriteDe(*itp) : nullptr;
      if (ehMochila && spriteMochila.ok())
        sp = &spriteMochila; // slot da mochila vestida
      if (sp)
      {
        // sprite no alto do slot, nome embaixo
        hud.sprite(*sp, x + w * 0.12f, y + w * 0.30f, w * 0.76f, w * 0.62f);
      }
      else if (itp)
      {
        glm::vec3 c = corItem(*itp);
        float cor[3] = {c.x, c.y, c.z};
        float r = 9.0f * s;
        hud.retangulo(x + w * 0.5f - r, y + w - 26.0f * s, 2 * r, 2 * r, cor, r, 2.5f * s, preto, 1.0f);
      }
      if (sp)
        txtPx(txt, x + w * 0.5f, y + w * 0.17f, w * 0.9f, 0.75f);
      else
        txtPx(txt, x + w * 0.5f, y + w * 0.42f, w * 0.9f);
      txtPx(std::to_string(k + 1), x + w * 0.5f, y - 20.0f * s, w);
      x -= gap;
    }

    const Item *atual = maos.itemNaMao();
    if (atual)
    {
      float bx = fbw - margemD - (total * (tam + gap)) * 0.5f;
      txtPx(atual->nome, bx, baseY + tamSel + 40.0f * s, 400.0f * s);
      std::string atalhos = maos.segurandoLivre() ? "[1/2] Guardar   [G] Soltar" : "";
      if (atual->ehComida())
        atalhos += atalhos.empty() ? "[Botao dir.] Comer" : "   [Botao dir.] Comer";
      else if (atual->ehCura())
        atalhos += atalhos.empty() ? "[Botao dir.] Usar" : "   [Botao dir.] Usar";
      txtPx(atalhos, bx, baseY + tamSel + 66.0f * s, 520.0f * s, 0.8f);
    }

    if (!menu.aberto && !dica.empty())
    {
      float w = 460.0f * s, h = 46.0f * s, cy = fbh * 0.30f;
      hud.retangulo(fbw * 0.5f - w * 0.5f, cy - h * 0.5f, w, h, claro, 14.0f * s, 3.0f * s, preto, 0.93f);
      txtPx(dica, fbw * 0.5f, cy, w * 0.92f);
    }

    if (!mensagem.empty())
    {
      float w = 520.0f * s, h = 46.0f * s, cy = fbh - 110.0f * s;
      hud.retangulo(fbw * 0.5f - w * 0.5f, cy - h * 0.5f, w, h, amarelo, 14.0f * s, 3.0f * s, preto, 0.95f);
      txtPx(mensagem, fbw * 0.5f, cy, w * 0.92f);
    }

    const float cxR = fbw * 0.5f, cyR = fbh * 0.5f;
    if (menu.aberto)
    {
      hud.retangulo(0, 0, (float)fbw, (float)fbh, preto, 0.0f, 0.0f, preto, 0.38f);

      // Helpers em unidades de 1080p, relativas ao centro da roda (y para cima)
      auto caixa = [&](float ox, float oy, float w, float h, const float *cor,
                       float raio, float borda, float alpha = 1.0f)
      {
        hud.retangulo(cxR + (ox - w * 0.5f) * s, cyR + (oy - h * 0.5f) * s, w * s, h * s,
                      cor, raio * s, borda * s, preto, alpha);
      };
      auto txt = [&](const std::string &t, float ox, float oy, float maxW, float base = 1.0f)
      {
        txtPx(t, cxR + ox * s, cyR + oy * s, maxW * s, base);
      };

      caixa(0, -4, 452, 452, preto, 226, 0, 0.35f);
      caixa(0, 0, 430, 430, creme, 215, 5, 0.93f);
      caixa(0, 0, 90, 90, claro, 45, 3, 0.55f);

      auto tile = [&](int id, float ox, float oy, const std::string &nome, const std::string &sub,
                      const Item *it, int numero)
      {
        bool sel = (menu.selecionado == id);
        float w = sel ? 103.0f : 92.0f;
        caixa(ox, oy - 3, w + 12, w + 12, preto, 20, 0, 0.45f);
        caixa(ox, oy, w, w, sel ? amarelo : bege, 16, 3.5f);
        const HudVida::Sprite *sp = (it && !it->vazio()) ? spriteDe(*it) : nullptr;
        if (id == MenuMochila::kVestir && spriteMochila.ok())
          sp = &spriteMochila; // tile "Vestir" da roda (mochila no chao)
        if (sp)
        {
          hud.sprite(*sp, cxR + (ox - w * 0.36f) * s, cyR + (oy - w * 0.20f) * s, w * 0.72f * s, w * 0.58f * s);
        }
        else if (it && !it->vazio())
        {
          glm::vec3 c = corItem(*it);
          float cor[3] = {c.x, c.y, c.z};
          caixa(ox, oy + w * 0.28f, 18, 18, cor, 9, 2.5f);
        }
        if (numero > 0)
        {
          caixa(ox - w * 0.5f + 4, oy + w * 0.5f - 4, 28, 28, branco, 14, 2.5f);
          txt(std::to_string(numero), ox - w * 0.5f + 4, oy + w * 0.5f - 4, 24);
        }
        if (sp)
          txt(nome, ox, oy - w * 0.32f, w * 0.9f, 0.8f); // com sprite o peso fica so no cartao
        else
        {
          txt(nome, ox, oy - 2, w * 0.9f);
          if (!sub.empty())
            txt(sub, ox, oy - w * 0.26f, w * 0.9f, 0.8f);
        }
      };

      for (int i = 0; i < menu.numSlots; ++i)
      {
        float px, py;
        MenuMochila::posSlot(i, px, py);
        const Item &it = mochila.itens[i];
        char peso[24] = "";
        if (!it.vazio())
          std::snprintf(peso, sizeof(peso), "%.1f kg", it.pesoKG);
        tile(i, px, py, it.vazio() ? "(vazio)" : it.nome, peso, &it, i + 1);
      }
      if (menu.podeVestir)
      {
        float px, py;
        MenuMochila::posVestir(px, py);
        tile(MenuMochila::kVestir, px, py, "Vestir", "mochila", nullptr, 0);
      }

      caixa(0, 300, 400, 80, amarelo, 24, 4);
      txt("MOCHILA", 0, 319, 360, 1.5f);
      char st[96];
      std::snprintf(st, sizeof(st), "%d/%d itens  |  %.1f kg%s", mochila.contagem(),
                    mochila.availableSlots, mochila.pesoTotal(), menu.podeVestir ? "  |  no chao" : "");
      txt(st, 0, 283, 380, 0.85f);

      // Faixa de atalhos (so estes dois): escolher slot com o mouse e sair da mochila com F
      struct Atalho
      {
        const char *tecla;
        const char *acao;
      };
      const Atalho atalhos[2] = {{"Mouse", "Escolher"}, {"F", "Sair"}};
      for (int i = 0; i < 2; ++i)
      {
        float gx = -115.0f + 230.0f * i, gy = -270.0f;
        caixa(gx, gy, 214, 48, claro, 14, 3, 0.95f);
        caixa(gx - 72, gy, 62, 32, amarelo, 10, 2.5f);
        txt(atalhos[i].tecla, gx - 72, gy, 54, 0.9f);
        txt(atalhos[i].acao, gx + 28, gy, 128, 0.9f);
      }

      float r = 7.0f * s;
      hud.retangulo(cxR + menu.cx * s - r, cyR + menu.cy * s - r, 2 * r, 2 * r, branco, r, 2.0f * s, preto, 1.0f);
    }
    hud.finalizarDesenho();

    for (const Txt &t : textos)
      textoCentrado(window, t.t, t.x, t.y, t.maxW, fbw, fbh, t.base);
  }

private:
  static void textoCentrado(GLFWwindow *window, std::string txt, float cx, float cy, float maxW,
                            int fbw, int fbh, float base = 1.0f)
  {
    if (txt.empty())
      return;
    float charW = TextRendering_CharWidth(window); // NDC, escala 1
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
};

#endif // HUD_ITENS_H