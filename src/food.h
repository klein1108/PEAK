#ifndef FOOD_H
#define FOOD_H

#include <cmath>
#include <random>
#include <string>
#include <vector>

#include <glad/glad.h>
#include <glm/vec3.hpp>
#include <glm/mat4x4.hpp>
#include <glm/gtc/type_ptr.hpp>

#include "backpack.h"
#include "character.h"
#include "health.h"
#include "matrices.h"

enum IdItem
{
  ITEM_MACA = 1
};

inline Item criarMaca()
{
  return Item(ITEM_MACA, "Maca", 1.5f, TipoItem::Comida, 25.0f); // 1.5 kg (antes 0.5)
}

struct ItemMundo
{
  Item item;
  glm::vec3 pos = glm::vec3(0.0f);
  float anguloY = 0.0f;
};

struct SistemaMacas
{
  std::vector<ItemMundo> macas;
  float escala = 50.0f;
  float alcance = 4.5f;
  float cosMira = 0.80f;

  template <class Livre>
  void espalhar(int quantidade, float metadeX, float metadeZ,
                float distMinima, float chaoY, Livre livre,
                unsigned seed = std::random_device{}())
  {
    std::mt19937 rng(seed);
    std::uniform_real_distribution<float> distX(-metadeX, metadeX);
    std::uniform_real_distribution<float> distZ(-metadeZ, metadeZ);
    std::uniform_real_distribution<float> ang(0.0f, 6.2831853f);

    macas.clear();
    int criadas = 0, tentativas = 0;
    while (criadas < quantidade && tentativas < quantidade * 60)
    {
      ++tentativas;
      glm::vec3 p(distX(rng), chaoY, distZ(rng));
      if (!livre(p))
        continue;

      bool longe = true;
      for (const ItemMundo &o : macas)
      {
        float dx = o.pos.x - p.x, dz = o.pos.z - p.z;
        if (dx * dx + dz * dz < distMinima * distMinima)
        {
          longe = false;
          break;
        }
      }
      if (!longe)
        continue;

      ItemMundo m;
      m.item = criarMaca();
      m.pos = p;
      m.anguloY = ang(rng);
      macas.push_back(m);
      ++criadas;
    }
  }

  int mirada(const Player &player, float cameraTheta) const
  {
    if (player.escalando)
      return -1;

    float fx = std::sin(cameraTheta), fz = std::cos(cameraTheta);
    int melhor = -1;
    float melhorDist = 1e9f;

    for (size_t i = 0; i < macas.size(); ++i)
    {
      float dx = macas[i].pos.x - player.posX;
      float dz = macas[i].pos.z - player.posZ;
      float dist = std::sqrt(dx * dx + dz * dz);
      if (dist > alcance || std::fabs(player.posY - macas[i].pos.y) > 4.0f)
        continue;
      if (dist >= 1.2f && (dx * fx + dz * fz) / dist < cosMira)
        continue;
      if (dist < melhorDist)
      {
        melhorDist = dist;
        melhor = (int)i;
      }
    }
    return melhor;
  }

  void adicionar(const glm::vec3 &p, float anguloY)
  {
    ItemMundo m;
    m.item = criarMaca();
    m.pos = p;
    m.anguloY = anguloY;
    macas.push_back(m);
  }

  Item pegar(int indice)
  {
    Item it = macas[indice].item;
    macas.erase(macas.begin() + indice);
    return it;
  }

  void soltar(const Item &it, const glm::vec3 &p, float anguloY)
  {
    ItemMundo m;
    m.item = it;
    m.pos = p;
    m.anguloY = anguloY;
    macas.push_back(m);
  }

  template <class Notificar>
  bool comer(int indice, Health &vida, Notificar &&notificar)
  {
    if (indice < 0 || indice >= (int)macas.size())
      return false;

    vida.comer(macas[indice].item.valorFome);
    macas.erase(macas.begin() + indice);
    notificar("Comeu a maca");
    return true;
  }

  template <class DesenharObjeto>
  void desenhar(GLint modelUniform, GLint objectIdUniform, int appleObjectId,
                const char *nomeObjeto, DesenharObjeto &&desenharObjeto) const
  {
    glUniform1i(objectIdUniform, appleObjectId);
    for (const ItemMundo &m : macas)
    {
      glm::mat4 modelApple =
          Matrix_Translate(m.pos.x, m.pos.y, m.pos.z) *
          Matrix_Rotate_Y(m.anguloY) *
          Matrix_Scale(escala, escala, escala);
      glUniformMatrix4fv(modelUniform, 1, GL_FALSE, glm::value_ptr(modelApple));
      desenharObjeto(nomeObjeto);
    }
  }
};

#endif // FOOD_H