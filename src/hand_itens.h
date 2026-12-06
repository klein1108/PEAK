#ifndef HAND_ITENS_H
#define HAND_ITENS_H

#include <glm/vec3.hpp>
#include <cmath>

#include "backpack.h" 

class HandItens
{
public:
  static const int N = 2;

  Item slots[N];
  int selecionado = -1; 
  Item maoDireita;

  float pesoTotal() const
  {
    float total = maoDireita.pesoKG;
    for (int i = 0; i < N; ++i)
      total += slots[i].pesoKG;
    return total;
  }

  bool segurandoLivre() const { return !maoDireita.vazio(); }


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
    selecionado = -1;
    return true;
  }

  int guardarNoSlot(int i)
  {
    if (i < 0 || i >= N || maoDireita.vazio())
      return 1;
    if (!slots[i].vazio())
      return 2;
    slots[i] = maoDireita;
    maoDireita = Item();
    selecionado = -1; 
    return 0;
  }

  void alternar(int i)
  {
    if (i < 0 || i >= N)
      return;
    selecionado = (selecionado == i) ? -1 : i;
  }

  const Item *itemAtual() const
  {
    if (selecionado < 0 || slots[selecionado].vazio())
      return nullptr;
    return &slots[selecionado];
  }


  int slotLivre() const
  {
    if (selecionado >= 0 && slots[selecionado].vazio())
      return selecionado;
    for (int i = 0; i < N; ++i)
      if (slots[i].vazio())
        return i;
    return -1;
  }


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