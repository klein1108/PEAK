#ifndef HAND_ITENS_H
#define HAND_ITENS_H

#include <glm/vec3.hpp>
#include <cmath>

#include "backpack.h" // struct Item

// Itens que o jogador segura nas mãos (teclas 1 e 2, como no PEAK).
// Aumente N para 3 se quiser mais um slot de mão (a HUD acompanha).
class HandItens
{
public:
  static const int N = 2;

  Item slots[N];
  int selecionado = -1; // slot que está "na mão" agora (-1 = mãos vazias)

  // ===== Mão direita livre: item pego do chão com F (fora dos slots 1/2) =====
  Item maoDireita;

  bool segurandoLivre() const { return !maoDireita.vazio(); }

  // O que aparece na mão: primeiro o item pego com F; senão o slot selecionado.
  const Item *itemNaMao() const
  {
    if (!maoDireita.vazio())
      return &maoDireita;
    return itemAtual();
  }

  bool pegar(const Item &it)
  {
    if (segurandoLivre() || it.vazio())
      return false;
    maoDireita = it;
    selecionado = -1; // esconde o item de slot que estivesse na mão
    return true;
  }

  // 0 = guardou | 1 = mão vazia | 2 = slot ocupado (continua segurando)
  int guardarNoSlot(int i)
  {
    if (i < 0 || i >= N || maoDireita.vazio())
      return 1;
    if (!slots[i].vazio())
      return 2;
    slots[i] = maoDireita;
    maoDireita = Item();
    selecionado = -1; // mão fica vazia; apertar o número de novo tira o item
    return 0;
  }

  // Apertar a tecla do slot: segura aquele slot; apertar de novo guarda (mão vazia).
  void alternar(int i)
  {
    if (i < 0 || i >= N)
      return;
    selecionado = (selecionado == i) ? -1 : i;
  }

  // Item que está visível na mão (nullptr se a mão está vazia).
  const Item *itemAtual() const
  {
    if (selecionado < 0 || slots[selecionado].vazio())
      return nullptr;
    return &slots[selecionado];
  }

  // Slot livre onde um novo item deve entrar: o selecionado (se livre) ou o primeiro livre.
  int slotLivre() const
  {
    if (selecionado >= 0 && slots[selecionado].vazio())
      return selecionado;
    for (int i = 0; i < N; ++i)
      if (slots[i].vazio())
        return i;
    return -1;
  }

  // Coloca o item no slot livre e já o segura na mão.
  bool adicionar(const Item &it)
  {
    int i = slotLivre();
    if (i < 0 || it.vazio())
      return false;
    slots[i] = it;
    selecionado = i;
    return true;
  }

  bool remover(int i, Item *removido = nullptr)
  {
    if (i < 0 || i >= N || slots[i].vazio())
      return false;
    if (removido)
      *removido = slots[i];
    slots[i] = Item();
    return true;
  }
};

// Cor provisória do item (enquanto não há modelo 3D/imagem), derivada do id.
inline glm::vec3 corItem(const Item &it)
{
  float h = std::fmod(it.id * 0.37f, 1.0f) * 6.0f; // matiz
  float x = 1.0f - std::fabs(std::fmod(h, 2.0f) - 1.0f);
  glm::vec3 c;
  if (h < 1)
    c = {1, x, 0};
  else if (h < 2)
    c = {x, 1, 0};
  else if (h < 3)
    c = {0, 1, x};
  else if (h < 4)
    c = {0, x, 1};
  else if (h < 5)
    c = {x, 0, 1};
  else
    c = {1, 0, x};
  return 0.35f + 0.55f * c;
}

#endif // HAND_ITENS_H