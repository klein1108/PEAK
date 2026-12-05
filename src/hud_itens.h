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

// HUD dos itens: barra de itens (mãos + mochila) no canto inferior direito,
// a roda da mochila no centro da tela, a dica "[Clique] Pegar ..." e as
// mensagens curtas. Os itens aparecem escritos (sem imagem).
//
// OBS: o texto (textrendering.cpp) é desenhado sem cor própria (escuro), por isso
// todos os painéis que levam texto usam fundos claros.
class HudItens
{
public:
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

    // Todos os textos são acumulados aqui e escritos depois dos retângulos.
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
    // desenhamos da direita para a esquerda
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
      if (itp)
      {
        glm::vec3 c = corItem(*itp);
        float cor[3] = {c.x, c.y, c.z};
        float r = 9.0f * s;
        hud.retangulo(x + w * 0.5f - r, y + w - 26.0f * s, 2 * r, 2 * r, cor, r, 2.5f * s, preto, 1.0f);
      }
      txtPx(txt, x + w * 0.5f, y + w * 0.42f, w * 0.9f);
      txtPx(std::to_string(k + 1), x + w * 0.5f, y - 20.0f * s, w);
      x -= gap;
    }

    // Nome do item na mão + atalhos (acima da barra)
    const Item *atual = maos.itemNaMao();
    if (atual)
    {
      float bx = fbw - margemD - (total * (tam + gap)) * 0.5f;
      txtPx(atual->nome, bx, baseY + tamSel + 40.0f * s, 400.0f * s);
      std::string atalhos = maos.segurandoLivre() ? "[1/2] Guardar   [G] Soltar" : "";
      if (atual->ehComida())
        atalhos += atalhos.empty() ? "[Botao dir.] Comer" : "   [Botao dir.] Comer";
      txtPx(atalhos, bx, baseY + tamSel + 66.0f * s, 520.0f * s, 0.8f);
    }

    // ---------- dica de interação (mirando num item do chão) ----------
    if (!menu.aberto && !dica.empty())
    {
      float w = 460.0f * s, h = 46.0f * s, cy = fbh * 0.30f;
      hud.retangulo(fbw * 0.5f - w * 0.5f, cy - h * 0.5f, w, h, claro, 14.0f * s, 3.0f * s, preto, 0.93f);
      txtPx(dica, fbw * 0.5f, cy, w * 0.92f);
    }

    // ---------- mensagem curta (topo da tela) ----------
    if (!mensagem.empty())
    {
      float w = 520.0f * s, h = 46.0f * s, cy = fbh - 110.0f * s;
      hud.retangulo(fbw * 0.5f - w * 0.5f, cy - h * 0.5f, w, h, amarelo, 14.0f * s, 3.0f * s, preto, 0.95f);
      txtPx(mensagem, fbw * 0.5f, cy, w * 0.92f);
    }

    // ---------- roda da mochila ----------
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

      // Disco de fundo + zona central (onde nada é selecionado)
      caixa(0, -4, 452, 452, preto, 226, 0, 0.35f);
      caixa(0, 0, 430, 430, creme, 215, 5, 0.93f);
      caixa(0, 0, 90, 90, claro, 45, 3, 0.55f);

      // Tiles dos slots
      auto tile = [&](int id, float ox, float oy, const std::string &nome, const std::string &sub,
                      const Item *it, int numero)
      {
        bool sel = (menu.selecionado == id);
        float w = sel ? 103.0f : 92.0f;
        caixa(ox, oy - 3, w + 12, w + 12, preto, 20, 0, 0.45f);
        caixa(ox, oy, w, w, sel ? amarelo : bege, 16, 3.5f);
        if (it && !it->vazio())
        {
          glm::vec3 c = corItem(*it);
          float cor[3] = {c.x, c.y, c.z};
          caixa(ox, oy + w * 0.28f, 18, 18, cor, 9, 2.5f);
        }
        if (numero > 0) // medalhão numerado no canto
        {
          caixa(ox - w * 0.5f + 4, oy + w * 0.5f - 4, 28, 28, branco, 14, 2.5f);
          txt(std::to_string(numero), ox - w * 0.5f + 4, oy + w * 0.5f - 4, 24);
        }
        txt(nome, ox, oy - 2, w * 0.9f);
        if (!sub.empty())
          txt(sub, ox, oy - w * 0.26f, w * 0.9f, 0.8f);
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

      // Título + resumo da mochila
      caixa(0, 300, 400, 80, amarelo, 24, 4);
      txt("MOCHILA", 0, 319, 360, 1.5f);
      char st[96];
      std::snprintf(st, sizeof(st), "%d/%d itens  |  %.1f kg%s", mochila.contagem(),
                    mochila.availableSlots, mochila.pesoItens(), menu.podeVestir ? "  |  no chao" : "");
      txt(st, 0, 283, 380, 0.85f);

      // Cartões laterais (esquerda: o que está na mão; direita: o que está selecionado)
      auto cartao = [&](float ox, float oy, const std::string &titulo)
      {
        const float w = 300.0f, h = 170.0f;
        caixa(ox, oy - 4, w + 10, h + 10, preto, 20, 0, 0.4f);
        caixa(ox, oy, w, h, claro, 16, 3.5f, 0.96f);
        caixa(ox, oy + h * 0.5f - 17, w, 34, amarelo, 14, 3.0f);
        txt(titulo, ox, oy + h * 0.5f - 17, w * 0.9f, 0.95f);
      };
      // 4 linhas de texto dentro do cartão
      auto linha = [&](float ox, float oy, int n, const std::string &t, float base = 1.0f)
      {
        static const float dy[4] = {22.0f, -8.0f, -34.0f, -60.0f};
        txt(t, ox, oy + dy[n], 270, base);
      };
      auto infoItem = [&](float ox, float oy, const Item &it)
      {
        char b[48];
        linha(ox, oy, 0, it.nome, 1.2f);
        std::snprintf(b, sizeof(b), "Peso: %.1f kg", it.pesoKG);
        linha(ox, oy, 1, b);
        if (it.ehComida())
          std::snprintf(b, sizeof(b), "Comida: -%.0f fome", it.valorFome);
        else
          std::snprintf(b, sizeof(b), "Item comum");
        linha(ox, oy, 2, b);
      };

      const float cartaoX = 375.0f;
      const Item *naMao = maos.itemNaMao();

      // Cartão da esquerda: mão
      cartao(-cartaoX, 0, "NA MAO");
      if (naMao)
      {
        infoItem(-cartaoX, 0, *naMao);
        linha(-cartaoX, 0, 3, "Mao " + std::to_string(maos.selecionado + 1), 0.85f);
      }
      else
      {
        linha(-cartaoX, 0, 0, "(mao vazia)", 1.2f);
        linha(-cartaoX, 0, 1, "Aperte 1 ou 2 para");
        linha(-cartaoX, 0, 2, "segurar um item");
      }

      // Cartão da direita: seleção
      cartao(cartaoX, 0, "SELECIONADO");
      int sel = menu.selecionado;
      if (sel == MenuMochila::kVestir)
      {
        linha(cartaoX, 0, 0, "Vestir mochila", 1.2f);
        linha(cartaoX, 0, 1, "Coloca nas costas");
        linha(cartaoX, 0, 3, "Clique para vestir", 0.85f);
      }
      else if (sel >= 0 && sel < menu.numSlots)
      {
        const Item &it = mochila.itens[sel];
        if (it.vazio())
        {
          linha(cartaoX, 0, 0, "Slot vazio", 1.2f);
          if (naMao)
          {
            linha(cartaoX, 0, 1, "Clique para guardar");
            linha(cartaoX, 0, 2, naMao->nome);
          }
          else
          {
            linha(cartaoX, 0, 1, "Segure um item");
            linha(cartaoX, 0, 2, "(tecla 1 ou 2)");
          }
        }
        else
        {
          infoItem(cartaoX, 0, it);
          linha(cartaoX, 0, 3, naMao && !maos.slotLivre() ? "Clique para trocar" : "Clique para pegar", 0.85f);
        }
      }
      else
      {
        linha(cartaoX, 0, 0, "Nada selecionado", 1.2f);
        linha(cartaoX, 0, 1, "Mova o mouse para");
        linha(cartaoX, 0, 2, "escolher um slot");
      }

      // Rodapé: teclas de atalho distribuídas em 4 blocos iguais
      struct Atalho
      {
        const char *tecla;
        const char *acao;
      };
      const Atalho atalhos[4] = {{"Mouse", "Escolher"}, {"Clique", "Guardar/Pegar"}, {"1 / 2", "Trocar mao"}, {"E", "Fechar"}};
      for (int i = 0; i < 4; ++i)
      {
        float gx = -345.0f + 230.0f * i, gy = -270.0f;
        caixa(gx, gy, 214, 48, claro, 14, 3, 0.95f);
        caixa(gx - 72, gy, 62, 32, amarelo, 10, 2.5f);
        txt(atalhos[i].tecla, gx - 72, gy, 54, 0.9f);
        txt(atalhos[i].acao, gx + 28, gy, 128, 0.9f);
      }

      // cursor virtual (por cima de tudo)
      float r = 7.0f * s;
      hud.retangulo(cxR + menu.cx * s - r, cyR + menu.cy * s - r, 2 * r, 2 * r, branco, r, 2.0f * s, preto, 1.0f);
    }
    hud.finalizarDesenho();

    // ---------- textos (depois dos retângulos) ----------
    for (const Txt &t : textos)
      textoCentrado(window, t.t, t.x, t.y, t.maxW, fbw, fbh, t.base);
  }

private:
  // Escreve texto centralizado em (cx, cy) px na escala "base"; reduz a escala/corta
  // para caber em maxW px.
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